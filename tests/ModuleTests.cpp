// The shared Selecta modules inside Nodal's engine and player, without JUCE.
#include "Club.h"
#include "Player.h"
#include "selecta/ClubPass.h"
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
using namespace nodal;

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++failures; }
static std::vector<double> print (const BarRender& r) { std::vector<double> v; for (auto& e : r.events) for (double x : { (double) e.lane, (double) e.tick, e.v, e.off }) v.push_back (x); return v; }
struct Note { int64_t tick; Role role; float vel; bool operator== (const Note&) const = default; };

int main (int, char** argv)
{
    std::ifstream f (std::string (argv[1]) + "/presets/presets.json"); std::stringstream ss; ss << f.rdbuf();
    const auto presets = loadPresets (ss.str());

    // ---- Phrase Lock on the engine ----
    int wandered = 0, moved = 0, mutated = 0, differs = 0;
    for (auto& p : presets)
    {
        Engine e; e.load (p); e.macros.mutation = 0.9; e.macros.memory = -0.7; e.macros.density = 0.5; e.lock.bars = 8;
        std::vector<LaneState> before;
        for (int b = 0; b < 48; ++b)
        {
            const auto st = e.state (b).lanes;
            if (b > 0)
            {
                bool changed = false;
                for (size_t i = 0; i < st.size(); ++i) changed |= st[i].hasPP && e.lanes()[i].g.t != "ca" && st[i].pp != before[i].pp;
                if (changed) { ++mutated; if (b % 8 != 0) ++wandered; }
            }
            before = st;
            const auto r = e.render (b);
            if (b % 8 == 0) for (auto& c : r.cells) if (c.pos0 != 0 && e.lanes()[(size_t) c.lane].len > 1 && e.lanes()[(size_t) c.lane].lens.empty()) ++moved;
        }
        Engine again; again.load (p); again.macros = e.macros; again.lock = e.lock; again.render (40);   // jumped straight there
        if (print (again.render (40)) != print (e.render (40))) ++differs;
    }
    check (mutated > 100 && wandered == 0, "Phrase Lock: patterns still mutate, and only on the phrase line (cellular lanes keep their own generations)");
    check (moved == 0, "Phrase Lock: every lane starts from its first step on the phrase line");
    check (differs == 0, "Phrase Lock: jumping to a bar gives what playing there gives");
    {
        Engine e; e.load (presets[9]); e.lock.bars = 8; e.songBar0 = 3;   // loaded on song bar 4
        check (e.barsToMutation (0) == 5 && e.barsToMutation (4) == 1 && e.barsToMutation (5) == 8, "Phrase Lock follows the song's bars, not the bar the preset was loaded on");
    }

    // ---- morph and mutes on the player ----
    auto play = [&] (std::function<void (Player&)> setup, int blocks, std::function<void (Player&, int)> each = {})
    {
        Player pl; pl.presets = presets; pl.prepare (48000, 512); pl.loadPresetNow (9); pl.engine.macros.density = 0.5; pl.engine.macros.ornament = 0.3;
        for (int r = 0; r < numRoles; ++r) { pl.synth[(size_t) r] = makeSynthPool ((Role) r, 48000, 1); for (auto& s : pl.synth[(size_t) r]) { measureForFit (*s, (Role) r); applySpan (*s, (Role) r, 24); } }
        pl.spanChanged(); setup (pl);
        std::vector<Note> out; std::vector<float> l (512), r (512); double ppq = 0;
        for (int i = 0; i < blocks; ++i)
        {
            if (each) each (pl, i);
            pl.process ({ true, ppq, 125 }, l.data(), r.data(), 512); ppq += 512 * 125.0 / 60 / 48000;
            for (int h = 0; h < pl.numHitsOut; ++h) out.push_back ({ pl.hitsOut[(size_t) h].tick, pl.hitsOut[(size_t) h].role, pl.hitsOut[(size_t) h].velocity });
        }
        return out;
    };
    Player::MorphTarget t; t.on = true; t.preset = 20; t.seed = 77; t.macros.density = 0.6; t.swing = presets[20].swing;
    const int N = 1800; // 10 bars
    const auto a = play ([] (Player&) {}, N);
    auto count = [] (const std::vector<Note>& v, Role r) { int n = 0; for (auto& x : v) n += x.role == r; return n; };
    auto kicks = [] (const std::vector<Note>& v) { std::vector<int64_t> k; for (auto& x : v) if (x.role == Role::Kick) k.push_back (x.tick); return k; };
    auto same = [] (const std::vector<Note>& x, const std::vector<Note>& y) { if (x.size() != y.size()) return false; for (size_t i = 0; i < x.size(); ++i) if (x[i].tick != y[i].tick || x[i].role != y[i].role || std::abs (x[i].vel - y[i].vel) > 1e-4) return false; return true; };
    check (same (a, play ([&] (Player& p) { p.setMorphTarget (t); }, N)), "Morph at 0% is the live pattern, untouched");
    const auto b = play ([&] (Player& p) { p.setMorphTarget (t); p.morph = 1; }, N);
    const auto justB = play ([&] (Player& p) { p.loadPresetNow (20); p.engine.seed = 77; p.engine.macros = t.macros; p.engine.swing = t.swing; }, N);
    auto sorted = [] (std::vector<Note> v) { std::sort (v.begin(), v.end(), [] (auto& x, auto& y) { return std::tie (x.tick, x.role, x.vel) < std::tie (y.tick, y.role, y.vel); }); return v; };
    check (same (sorted (b), sorted (justB)), "Morph at 100% is the other snapshot, hit for hit");
    const auto m3 = kicks (play ([&] (Player& p) { p.setMorphTarget (t); p.morph = 0.3f; }, N)), m7 = kicks (play ([&] (Player& p) { p.setMorphTarget (t); p.morph = 0.7f; }, N));
    check (m3 == kicks (a) && m7 == kicks (justB), "Halfway, the kick is always one pattern's or the other's, never both or none");
    const auto held = play ([&] (Player& p) { p.setMorphTarget (t); }, N, [] (Player& p, int i) { const int64_t now = (int64_t) (i * 512 * 125.0 / 60 / 48000 * TPB); if (i == 400) p.holdChange.press (now, {}); if (i == 600) p.holdChange.release (now, {}); });
    bool returns = true; std::vector<Note> tail, tailA; for (auto& n : held) if (n.tick >= 5 * BAR) tail.push_back (n); for (auto& n : a) if (n.tick >= 5 * BAR) tailA.push_back (n);
    returns = same (tail, tailA) && ! same (held, a);
    check (returns, "Hold to change goes to the snapshot and comes back exactly to where the pattern would have been");

    int duckKicks = 0;
    const auto noKick = play ([] (Player& p) { p.setRoleMutes (1); }, N, [&] (Player& p, int) { duckKicks += p.numKicksOut; });
    check (count (noKick, Role::Kick) == 0 && noKick.size() + (size_t) count (a, Role::Kick) == a.size(), "A role mute takes out that role and nothing else");
    check (duckKicks >= count (a, Role::Kick) - 1 && duckKicks > 0, "The duck output still gets every kick while the kick is muted");
    const auto only = play ([] (Player& p) { p.setRoleMutes (0x80); }, N);
    check (count (only, Role::Kick) == count (a, Role::Kick) && (int) only.size() == count (a, Role::Kick), "Kick only leaves just the kick");
    const auto later = play ([] (Player& p) { p.setRoleMutesAt (1, 4); }, N);
    bool exact = true; for (auto& n : later) exact &= n.role != Role::Kick || n.tick < 4 * BAR; for (auto& n : a) if (n.role == Role::Kick && n.tick < 4 * BAR) exact &= std::find (later.begin(), later.end(), n) != later.end();
    check (exact, "A snapshot's mutes land exactly on its bar");

    // ---- Club Pass on slices ----
    int changed = 0, bad = 0;
    for (int r = 0; r < numRoles; ++r)
        for (auto& s : makeSynthPool ((Role) r, 48000, 1))
        {
            auto plain = std::make_shared<Slice> (*s), club = std::make_shared<Slice> (*s);
            measureForFit (*plain, (Role) r); applySpan (*plain, (Role) r, 24);
            finishSlice (*club, (Role) r, {}, nullptr, 24);
            if (club->data != plain->data || club->fitGain != plain->fitGain) ++changed;
            Club c; c.punch = 1; c.sub = 1; c.key = 9; c.level = true;
            finishSlice (*club, (Role) r, c, nullptr, 24);
            for (float x : club->data) if (! std::isfinite (x) || std::abs (x) > 1.01f) { ++bad; break; }
            finishSlice (*club, (Role) r, {}, nullptr, 24);
            if (club->data != plain->data || club->fitGain != plain->fitGain || club->nat != plain->nat) ++changed;
        }
    check (changed == 0, "Club Pass off, or turned back off, leaves every sound exactly as it was");
    check (bad == 0, "Club Pass at full stays finite and under full scale");
    {
        auto k = makeSynthPool (Role::Kick, 48000, 1)[4]; Club c; c.key = 1;
        finishSlice (*k, Role::Kick, c, nullptr, 24);
        selecta::Audio x; x.sampleRate = 48000; x.ch.push_back (k->data); double conf = 0; const double hz = selecta::detectPitch (x, 35, 160, conf);
        std::printf ("     kick measures %.1f Hz after tuning to C# minor, %.2f semitones off\n", hz, selecta::semitonesToKey (hz, 1));
        check (hz > 0 && std::abs (selecta::semitonesToKey (hz, 1)) < 0.35, "Tune to key puts the kick on a note of the key");
    }
    std::printf (failures ? "%d checks failed\n" : "All module checks pass\n", failures);
    return failures ? 1 : 0;
}
