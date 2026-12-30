#include "NodalEngine.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>

namespace nodal
{
namespace P_ { enum { FIRE = 1, VEL = 2, TIME = 3, RAT = 4, SEL = 5, MUT = 6, MISC = 7, PITCH = 8, MEM = 9, PINK = 10, CHAOS = 11, SYNC = 12 }; }
using namespace P_;

static const char* kRoleNames[] = { "Kick", "Snare", "Hat", "Rim", "Tom/Bell", "Shaker", "Texture" };
const char* roleName (Role r) { return kRoleNames[(int) r]; }
Role roleFromName (const std::string& s)
{
    for (int i = 0; i < numRoles; ++i) if (s == kRoleNames[i]) return (Role) i;
    return Role::Kick;
}

template <typename T> static T clampv (T x, T a, T b) { return std::max (a, std::min (b, x)); }
static int64_t imod (int64_t a, int64_t n) { return ((a % n) + n) % n; }

// ---------------------------------------------------------------------------
uint32_t mix (uint32_t h)
{
    h ^= h >> 16; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16;
    return h;
}
double hashUnit (std::initializer_list<int64_t> xs)
{
    uint32_t h = 0x811c9dc5u;
    for (auto x : xs) h = mix (h ^ (uint32_t) x) + 0x9e3779b9u; // JS: (mix(h ^ (x|0)) + 0x9e3779b9) | 0
    return mix (h) / 4294967296.0;
}
double gaussian (std::initializer_list<int64_t> xs)
{
    std::vector<int64_t> a (xs); a.push_back (1);
    std::vector<int64_t> b (xs); b.push_back (2);
    auto h = [] (const std::vector<int64_t>& v) { uint32_t s = 0x811c9dc5u; for (auto x : v) s = mix (s ^ (uint32_t) x) + 0x9e3779b9u; return mix (s) / 4294967296.0; };
    const double u = std::max (1e-9, h (a)), v = h (b);
    return std::sqrt (-2 * std::log (u)) * std::cos (6.2831853 * v);
}
double jsRound (double x) { return std::floor (x + 0.5); }
double weight (int t)
{
    t = (int) imod (t, BAR);
    if (t == 0) return 1;
    if (t % 1680 == 0) return 0.8;
    if (t % 840 == 0) return 0.6;
    if (t % 420 == 0) return 0.4;
    if (t % 210 == 0) return 0.2;
    return 0.1;
}
std::vector<int> bjorklund (int k, int n)
{
    if (k <= 0) return std::vector<int> ((size_t) n, 0);
    if (k >= n) return std::vector<int> ((size_t) n, 1);
    std::vector<int> counts, rem { k };
    int div = n - k, lv = 0;
    for (;;) { counts.push_back (div / rem[(size_t) lv]); rem.push_back (div % rem[(size_t) lv]); div = rem[(size_t) lv]; ++lv; if (rem[(size_t) lv] <= 1) break; }
    counts.push_back (div);
    std::vector<int> out;
    std::function<void (int)> build = [&] (int l) {
        if (l == -1) out.push_back (0); else if (l == -2) out.push_back (1);
        else { for (int i = 0; i < counts[(size_t) l]; ++i) build (l - 1); if (rem[(size_t) l] != 0) build (l - 2); }
    };
    build (lv);
    const auto it = std::find (out.begin(), out.end(), 1);
    std::rotate (out.begin(), it, out.end());
    return out;
}
static std::vector<int> rotateVec (std::vector<int> a, int r)
{
    const int n = (int) a.size(); if (! n) return a;
    r = (int) imod (r, n);
    std::rotate (a.begin(), a.begin() + r, a.end());
    return a;
}
static void patToPP (const std::string& s, std::vector<double>& pp, std::vector<int>& gf)
{
    pp.clear(); gf.clear();
    for (char c : s)
    {
        if (c == 'x') { pp.push_back (1); gf.push_back (0); }
        else if (c == 'o') { pp.push_back (1); gf.push_back (1); }
        else if (c == '?') { pp.push_back (0.5); gf.push_back (0); }
        else if (c >= '1' && c <= '9') { pp.push_back ((c - '0') / 10.0); gf.push_back (0); }
        else { pp.push_back (0); gf.push_back (0); }
    }
}
static const char* kClaves[] = { "x..x..x...x.x...", "x..x...x..x.x...", "x..x..x...x..x..", "x..x..x...x...x." };
static const char* kClaveNames[] = { "son", "rumba", "bossa", "gahu" };

// ---------------------------------------------------------------------------
std::vector<Preset> loadPresets (const std::string& text)
{
    using json::Value;
    const Value root = json::parse (text);
    auto ints = [] (const Value& v) { std::vector<int> o; for (auto& x : v.a) o.push_back ((int) x.n); return o; };
    auto truthy = [] (const Value& v) { return (v.type == Value::Type::Bool && v.b) || (v.isNumber() && v.n != 0) || (v.isString() && ! v.s.empty()); };
    std::vector<Preset> out;
    for (auto& pv : root.a)
    {
        Preset p;
        p.name = pv.str ("name"); p.bank = pv.str ("bank"); p.family = pv.str ("family");
        p.bpm = pv.num ("bpm", 124); p.swing = pv.num ("swing", 54); p.every = (int) pv.num ("every", 4); p.mut = pv.num ("mut", 0.2);
        int idx = 0;
        for (auto& lv : pv["lanes"].a)
        {
            Lane l; l.i = idx++;
            l.role = roleFromName (lv.str ("role")); l.res = (int) lv.num ("res", 210); l.len = (int) lv.num ("len", 16);
            const Value& g = lv["g"];
            l.g.t = g.str ("t"); l.g.s = g.str ("s"); l.g.learn = g.str ("learn"); l.g.init = g.str ("init"); l.g.xor_ = g.str ("xor"); l.g.id = g.str ("id");
            for (auto& x : g["v"].a) l.g.v.push_back (x.n);
            l.g.taps = ints (g["taps"]);
            if (g["slots"].isString()) l.g.slotsMetric = true; else l.g.slots = ints (g["slots"]);
            l.g.d = g.num ("d"); l.g.sync = g.num ("sync"); l.g.p = g.num ("p"); l.g.p0 = g.num ("p0"); l.g.a = g.num ("a"); l.g.tau = g.num ("tau", 1);
            l.g.rate = g.num ("rate"); l.g.temp = g.num ("temp"); l.g.take = g.num ("take");
            l.g.len = (int) g.num ("len"); l.g.rule = (int) g.num ("rule"); l.g.every = (int) g.num ("every", 1); l.g.max = (int) g.num ("max");
            l.g.gap = (int) g.num ("gap"); l.g.of = (int) g.num ("of"); l.g.phrase = (int) g.num ("phrase", 4);
            const Value& vel = lv["vel"]; if (vel.size() >= 2) { l.vel0 = vel[0].n; l.vel1 = vel[1].n; }
            l.acc = ints (lv["acc"]); l.jit = lv.num ("jit"); l.drift = lv.str ("drift"); l.rat = lv.num ("rat");
            const Value& pf = lv["pf"]; l.pfCeil = pf.size() >= 2 ? pf[1].n : 1;
            l.sel = lv.str ("sel", "auto");
            l.anchor = truthy (lv["anchor"]); l.lockDown = truthy (lv["lockDown"]); l.akufen = truthy (lv["akufen"]); l.excerpt = truthy (lv["excerpt"]);
            l.drunk = truthy (lv["drunk"]); l.clave = truthy (lv["clave"]); l.morphDuck = truthy (lv["morphDuck"]);
            l.ghost = lv.num ("ghost"); l.nudge = lv.num ("nudge"); l.chaos = lv.num ("chaos"); l.velMul = lv.num ("velMul"); l.maxDrift = lv.num ("maxDrift");
            l.mem = lv.has ("mem") ? lv.num ("mem") : -1;
            l.phase = (int) lv.num ("phase"); l.rotEvery = (int) lv.num ("rotEvery"); l.morph = (int) lv.num ("morph"); l.lensEvery = (int) lv.num ("lensEvery", 1);
            l.lens = ints (lv["lens"]); l.fill = ints (lv["fill"]); l.pitch = ints (lv["pitch"]); l.repSteps = ints (lv["repSteps"]);
            for (auto& c : lv["cond"].a) l.cond.push_back ({ (int) c[0].n, (int) c[1].n, (int) c[2].n });
            for (auto& c : lv["notPrevStep"].a) l.notPrevStep.push_back ({ (int) c[0].n, (int) c[1].n });
            l.fillPat = lv.str ("fillPat");
            if (lv["rep"].isObject()) { l.hasRep = true; l.rep = { (int) lv["rep"].num ("n"), lv["rep"].num ("pace"), lv["rep"].num ("velEnd", 1) }; }
            if (lv["rotWalk"].isObject()) { l.hasRotWalk = true; l.rwMu = lv["rotWalk"].num ("mu"); l.rwSigma = lv["rotWalk"].num ("sigma"); l.rwTheta = lv["rotWalk"].num ("theta"); }
            if (lv["kWalk"].isObject()) { l.hasKWalk = true; l.kLo = (int) lv["kWalk"].num ("lo"); l.kHi = (int) lv["kWalk"].num ("hi"); }
            if (lv["swingT"].size() == 3) { l.hasSwingT = true; for (int k = 0; k < 3; ++k) l.swingT[(size_t) k] = lv["swingT"][(size_t) k].n; }
            if (lv["khali"].isObject()) { l.hasKhali = true; l.khaliBar = (int) lv["khali"].num ("bar"); l.khaliOf = (int) lv["khali"].num ("of", 4); l.khaliMult = lv["khali"].num ("mult", 1); }
            p.lanes.push_back (std::move (l));
        }
        out.push_back (std::move (p));
    }
    return out;
}

// ---------------------------------------------------------------------------
void Engine::load (const Preset& p)
{
    P = p; L = p.lanes;
    for (size_t i = 0; i < L.size(); ++i) L[i].i = (int) i;
    bpm = p.bpm; swing = p.swing;
    locks.clear(); overrides.clear(); forced.clear();
    reset();
}
void Engine::reset() { S.clear(); cache.clear(); memo.clear(); }
void Engine::invalidateFrom (int b)
{
    for (auto it = cache.lower_bound (b); it != cache.end();) it = cache.erase (it);
    memo.clear();
}
double Engine::swingCap() const { return bpm < 100 ? 66 : bpm <= 135 ? 62 : 58; }
double Engine::swingEff() const { return std::min (swing + (macros.feel - 0.5) * 8, swingCap()); }
double Engine::mutEff() const
{
    const double m = macros.memory; const double lockF = (m > -0.08 && m < 0.08) ? 0 : 1; // centre detent = locked
    return clampv (P.mut * macros.mutation * 2, 0.0, 1.0) * lockF;
}

// ---------------- state ----------------
LaneState Engine::initLane (const Lane& l) const
{
    LaneState st; st.len = l.len;
    const auto& g = l.g;
    if (g.t == "pat") { patToPP (g.s, st.pp, st.gf); st.hasPP = true; }
    else if (g.t == "prob") { st.pp = g.v; st.gf.assign (g.v.size(), 0); st.hasPP = true; }
    else if (g.t == "metric")
    {
        for (int i = 0; i < l.len; ++i)
        {
            const double w = weight (i * l.res), base = (1 - g.sync) * w + g.sync * (1 - w) * 0.8;
            st.pp.push_back (clampv (g.d * 1.7 * base + (w >= 0.6 ? 0.25 * (1 - g.sync) : 0.0), 0.0, 1.0)); st.gf.push_back (0);
        }
        st.hasPP = true;
    }
    else if (g.t == "ca")
    {
        if (g.init == "seed") for (int i = 0; i < l.len; ++i) st.ca.push_back (hashUnit ({ seed, l.i, i, MISC }) < 0.4 ? 1 : 0);
        else { std::vector<double> pp; std::vector<int> gf; patToPP (g.init, pp, gf); for (double x : pp) st.ca.push_back (x > 0 ? 1 : 0); }
        st.pp.assign (st.ca.begin(), st.ca.end()); st.gf.assign (st.pp.size(), 0); st.hasPP = true;
    }
    if (l.clave) st.clave = 0;
    if (l.hasKWalk) st.k = (int) std::count_if (st.pp.begin(), st.pp.end(), [] (double x) { return x > 0.5; });
    if (st.hasPP) st.anchor = st.pp;
    return st;
}
const State& Engine::state (int b)
{
    if (S.empty())
    {
        State s0;
        for (auto& l : L) s0.lanes.push_back (initLane (l));
        for (auto& l : L)
            if (l.g.t == "reg" && ! s0.reg (l.g.id))
            {
                std::vector<int> r;
                for (int i = 0; i < l.g.len; ++i) r.push_back (hashUnit ({ seed, (int) (unsigned char) l.g.id[0], i, MISC }) < 0.45 ? 1 : 0);
                if (std::none_of (r.begin(), r.end(), [] (int x) { return x; })) r[0] = 1;
                s0.regs.emplace_back (l.g.id, r);
            }
        // a reopened project's commits and locks hold from its first bar
        for (auto& o : overrides) if (o.bar <= 0) { auto& st = s0.lanes[(size_t) o.lane]; st.pp = o.pp; st.gf = o.gf; st.anchor = o.pp; st.rot = 0; st.hasPP = true; }
        for (auto& [i, k] : locks) if (k.bar <= 0 && i < (int) s0.lanes.size()) s0.lanes[(size_t) i] = k.st;
        S.push_back (std::move (s0));
    }
    while ((int) S.size() <= b) { auto nx = step (S.back(), (int) S.size()); S.push_back (std::move (nx)); }
    return S[(size_t) b];
}
bool Engine::mutable_ (const Lane& l) const { return (l.g.t == "pat" || l.g.t == "prob" || l.g.t == "metric") && ! l.anchor && l.lens.empty(); }

State Engine::step (const State& prev, int b)
{
    State s; s.lanes = prev.lanes; s.regs = prev.regs;
    const int every = std::max (1, P.every); const double mut = mutEff();
    // Normally one chance to mutate every few bars. With Phrase Lock, the chances that fell inside the last phrase
    // are all taken on its line, each with its own dice, so the pattern evolves as much but changes only there.
    std::vector<int> edges;
    if (! lock.on()) edges.push_back (b);
    else if (selecta::floorMod (b + songBar0, lock.bars) == 0)
        for (int vb = std::max (1, b - lock.bars + 1); vb <= b; ++vb) if ((b - vb) % every == 0) edges.push_back (vb);
    if (edges.empty()) edges.push_back (b);
    const bool mayChange = lock.on() ? selecta::floorMod (b + songBar0, lock.bars) == 0 : b % every == 0;
    for (size_t pass = 0; pass < edges.size(); ++pass)
    {
    const int now = b; const bool last = pass + 1 == edges.size(), phraseEdge = mayChange;
    { const int b = edges[pass];   // the bar whose dice this chance uses
    for (auto& l : L)
    {
        const int i = l.i; auto& st = s.lanes[(size_t) i];
        auto lk = locks.find (i);
        if (lk != locks.end() && now >= lk->second.bar) { st = lk->second.st; continue; }
        if (l.hasRotWalk && phraseEdge)
        {
            st.walk = st.walk + l.rwTheta * (l.rwMu - st.walk) + l.rwSigma * gaussian ({ seed, i, b, MISC }) * mut * 2;
            const int r = (int) jsRound (st.walk); if (r != st.rot) { st.rot = r; s.changed.emplace_back (i, "rotate"); }
        }
        if (l.hasKWalk && phraseEdge && hashUnit ({ seed, i, b, MUT, 3 }) < mut + 0.2)
        {
            const int k = clampv (st.k + (hashUnit ({ seed, i, b, MUT, 4 }) < 0.5 ? -1 : 1), l.kLo, l.kHi);
            if (k != st.k)
            {
                st.k = k; auto bits = rotateVec (bjorklund (k, l.len), -4);
                st.pp.assign (bits.begin(), bits.end()); st.gf.assign (st.pp.size(), 0);
                s.changed.emplace_back (i, "pulses " + std::to_string (k));
            }
        }
        if (last && l.g.t == "ca" && now % l.g.every == 0)
        {
            const int n = (int) st.ca.size(), rule = l.g.rule; std::vector<int> nx;
            for (int j = 0; j < n; ++j) { const int c = (st.ca[(size_t) ((j - 1 + n) % n)] << 2) | (st.ca[(size_t) j] << 1) | st.ca[(size_t) ((j + 1) % n)]; nx.push_back ((rule >> c) & 1); }
            const bool stuck = std::all_of (nx.begin(), nx.end(), [] (int x) { return x == 0; }) || std::all_of (nx.begin(), nx.end(), [] (int x) { return x == 1; }) || nx == st.ca;
            if (stuck && rule != 184) for (int j = 0; j < n; ++j) nx[(size_t) j] = hashUnit ({ seed, i, b, j, MISC }) < 0.35 ? 1 : 0;
            st.ca = nx;
            std::vector<int> pp = nx;
            if (! l.g.xor_.empty()) { std::vector<double> m; std::vector<int> gf; patToPP (l.g.xor_, m, gf); for (size_t j = 0; j < pp.size(); ++j) pp[j] ^= (j < m.size() && m[j] > 0) ? 1 : 0; }
            st.pp.assign (pp.begin(), pp.end()); st.gf.assign (pp.size(), 0);
            s.changed.emplace_back (i, "generation");
        }
        if (l.clave && phraseEdge && hashUnit ({ seed, i, b, MUT, 5 }) < mut)
        {
            const int c = clampv (st.clave + (hashUnit ({ seed, i, b, MUT, 6 }) < 0.5 ? -1 : 1), 0, 3);
            if (c != st.clave) { st.clave = c; std::vector<int> gf; patToPP (kClaves[c], st.pp, gf); s.changed.emplace_back (i, std::string (kClaveNames[c]) + " clave"); }
        }
    }
    if (phraseEdge)
        for (auto& [id, bits] : s.regs)
        {
            const int code = (int) (unsigned char) id[0];
            if (hashUnit ({ seed, code, b, MUT }) < mut)
            {
                auto r = bits; const int j = (int) std::floor (hashUnit ({ seed, code, b, MUT, 1 }) * (double) r.size()); r[(size_t) j] ^= 1;
                if (std::none_of (r.begin(), r.end(), [] (int x) { return x; })) r[(size_t) j] = 1;
                bits = r;
                for (auto& l : L) if (l.g.t == "reg" && l.g.id == id) s.changed.emplace_back (l.i, "register bit");
            }
        }
    // anchored mutation: 1-2 lanes, small edit, bounded drift from the anchor
    const Forced* fz = nullptr; if (last) for (auto& f : forced) if (f.bar == now) { fz = &f; break; }
    if ((b > 0 && phraseEdge && hashUnit ({ seed, b, MUT }) < mut) || fz)
    {
        std::vector<const Lane*> cand;
        for (auto& l : L) if (mutable_ (l) && ! locks.count (l.i)) cand.push_back (&l);
        if (! cand.empty())
        {
            const size_t n = fz ? cand.size() : (hashUnit ({ seed, b, MUT, 2 }) < 0.35 ? 2u : 1u);
            std::vector<const Lane*> pick = cand;
            if (! fz)
            {
                std::stable_sort (pick.begin(), pick.end(), [&] (const Lane* a, const Lane* c) { return hashUnit ({ seed, b, a->i, MUT }) < hashUnit ({ seed, b, c->i, MUT }); });
                if (pick.size() > n) pick.resize (n);
            }
            for (auto* l : pick)
            {
                const int reps = fz ? 3 : 1;
                for (int r = 0; r < reps; ++r)
                {
                    auto res = mutateLane (*l, s.lanes[(size_t) l->i], b, (fz ? fz->salt : 0) + r);
                    if (! res.empty()) s.changed.emplace_back (l->i, res);
                }
            }
        }
    }
    }
    }
    for (auto& o : overrides)
        if (o.bar == b)
        {
            auto& st = s.lanes[(size_t) o.lane]; st.pp = o.pp; st.gf = o.gf; st.anchor = o.pp; st.rot = 0; st.hasPP = true;
            s.changed.emplace_back (o.lane, "committed");
        }
    for (size_t k = 0; k < s.changed.size(); ++k)
        s.note += (k ? " · " : "") + std::string (roleName (L[(size_t) s.changed[k].first].role)) + ": " + s.changed[k].second;
    return s;
}
double Engine::drift (const std::vector<double>& pp, const std::vector<double>& anchor)
{
    double d = 0;
    for (size_t j = 0; j < pp.size(); ++j)
    {
        const double an = j < anchor.size() ? anchor[j] : 0;
        const bool a = an >= 0.5, c = pp[j] >= 0.5;
        if (a != c) d += 1; else if (std::abs (pp[j] - an) > 0.15) d += 0.5;
    }
    return d;
}
std::string Engine::mutateLane (const Lane& l, LaneState& st, int b, int salt_)
{
    const double limit = l.maxDrift != 0 ? l.maxDrift : (isOrnament (l.role) ? 5 : 3);
    const int n = (int) st.pp.size();
    if (! n) return {};
    auto r = [&] (int k) { return hashUnit ({ seed, l.i, b, MUT, 10 + k + salt_ * 17 }); };
    if (drift (st.pp, st.anchor) > 0.75 * limit)
    {
        std::vector<int> diff;
        for (int j = 0; j < n; ++j) if (std::abs (st.pp[(size_t) j] - (j < (int) st.anchor.size() ? st.anchor[(size_t) j] : 0)) > 0.15) diff.push_back (j);
        if (! diff.empty())
        {
            const int j = diff[(size_t) std::floor (r (1) * (double) diff.size())];
            st.pp[(size_t) j] = st.anchor[(size_t) j]; st.gf[(size_t) j] = 0; return "back toward anchor";
        }
    }
    for (int tries = 0; tries < 8; ++tries)
    {
        const double op = r (2 + tries * 3); const int j = (int) std::floor (r (3 + tries * 3) * n); const double w = weight (j * l.res);
        auto pp = st.pp; auto gf = st.gf; std::string name;
        if (op < 0.3 && pp[(size_t) j] > 0.5 && w < 0.6)
        {
            const int k = (j + (r (4 + tries) < 0.5 ? -1 : 1) + n) % n;
            if (pp[(size_t) k] > 0.2 || weight (k * l.res) >= 1) continue;
            pp[(size_t) k] = pp[(size_t) j]; pp[(size_t) j] = 0; name = "shifted a hit";
        }
        else if (op < 0.55 && pp[(size_t) j] < 0.1 && w <= 0.4) { pp[(size_t) j] = 0.35 + r (5) * 0.2; gf[(size_t) j] = 1; name = "added a ghost"; }
        else if (op < 0.75 && pp[(size_t) j] > 0 && w <= 0.4) { pp[(size_t) j] = 0; gf[(size_t) j] = 0; name = "removed a weak hit"; }
        else if (pp[(size_t) j] > 0 && w < 1) { pp[(size_t) j] = clampv (pp[(size_t) j] + (r (6) < 0.5 ? -0.25 : 0.25), 0.1, 1.0); name = "changed a chance"; }
        else continue;
        if (drift (pp, st.anchor) > limit) continue;
        st.pp = pp; st.gf = gf; return name;
    }
    return {};
}

// ---------------- rendering ----------------
std::pair<int64_t, int64_t> Engine::memKey (const Lane& l, int b, int64_t g) const
{
    const double m = macros.memory; const int Lm = macros.memLen;
    double amt = m <= 0 ? 1 + m : 1;
    if (! isOrnament (l.role)) amt = 0.5 + 0.5 * amt;
    if (locks.count (l.i)) amt = 1;
    const int64_t first = (int64_t) b * BAR / l.res;
    if (l.mem >= 0 && hashUnit ({ seed, l.i, g, MEM, 3 }) < l.mem) return { -7, g % l.len };
    if (hashUnit ({ seed, l.i, b, g, MEM }) < amt)
    {
        int64_t lb = imod (b, Lm);
        if (m > 0 && hashUnit ({ seed, b, MEM, 5 }) < m) lb = (int64_t) std::floor (hashUnit ({ seed, b, MEM, 6 }) * Lm);
        return { lb + 1000, g - first };
    }
    return { (int64_t) b + (int64_t) salt * 100003, g };
}
double Engine::ppAt (const Lane& l, const LaneState& st, const State& s, int pos) const
{
    if (l.g.t == "reg")
    {
        auto* r = s.reg (l.g.id); if (! r || r->empty()) return 0;
        const int n = (int) r->size();
        for (int t : l.g.taps) if ((*r)[(size_t) ((pos + t) % n)]) return l.g.p;
        return 0;
    }
    if (! st.hasPP || st.pp.empty()) return 0;
    const int n = (int) st.pp.size();
    return st.pp[(size_t) imod (pos - st.rot, n)];
}
int Engine::texFire (const Lane& l, int b)
{
    const int64_t key = (int64_t) l.i * 100000000LL + b + 50000000LL;
    if (auto it = memo.find (key); it != memo.end()) return it->second;
    int out = -1;
    if (b >= 0)
    {
        const auto& g = l.g;
        const double rate = g.rate * (l.role == Role::Texture ? macros.texture * 2 : 1);
        const double p = 1 - std::exp (-rate); const int gap = std::max (g.gap, l.role == Role::Texture ? 2 : 0);
        if (hashUnit ({ seed, l.i, b, FIRE, 99 }) < p)
        {
            bool ok = true;
            for (int k = 1; k <= gap; ++k) if (texFire (l, b - k) >= 0) { ok = false; break; }
            if (ok)
            {
                const int spb = BAR / l.res;
                if (g.slotsMetric)
                {
                    int best = 0; double bw = -1;
                    for (int j = 0; j < spb; ++j) { const double w = weight (j * l.res) + hashUnit ({ seed, l.i, b, j, MISC }); if (w > bw) { bw = w; best = j; } }
                    out = best;
                }
                else if (! g.slots.empty()) out = g.slots[(size_t) std::floor (hashUnit ({ seed, l.i, b, MISC, 2 }) * (double) g.slots.size())] % spb;
            }
        }
    }
    memo[key] = out;
    return out;
}
const BarRender& Engine::render (int b)
{
    if (auto it = cache.find (b); it != cache.end()) return it->second;
    if (b > 0 && ! cache.count (b - 1)) // bars render in order, so history-dependent rules stay deterministic
    {
        int k = b - 1; while (k > 0 && ! cache.count (k - 1)) --k;
        for (; k < b; ++k) render (k);
    }
    const double prevSync = (b > 0 && cache.count (b - 1)) ? cache[b - 1].sync : 0;
    BarRender best; bool have = false;
    for (int tryN = 0; tryN < 4; ++tryN)
    {
        BarRender r = renderTry (b, tryN);
        if (! have || r.sync < best.sync) { best = r; have = true; }
        if (r.sync <= 0.6 && ! (r.sync > 0.45 && prevSync > 0.45)) { best = std::move (r); break; }
        best.rerolls = tryN + 1;
    }
    best.bar = b;
    return cache[b] = std::move (best);
}
int64_t Engine::lanePosition (const Lane& l, int b, int s, int64_t g, int len) const
{
    if (! lock.on()) return g % len;
    return selecta::floorMod (lock.localPosition<int64_t> ((b + songBar0) * BAR + (int64_t) s * l.res, (int64_t) len * l.res) / l.res, len);
}
BarRender Engine::renderTry (int b, int tryN)
{
    // Counters that turn over every so many bars (rotations, length cycles, fills, answers) follow the phrase when locked
    const int64_t songBar = b + songBar0;
    const int B = lock.on() ? (int) selecta::floorMod (songBar, lock.bars) : b;
    const State& S0 = state (b);
    const auto& M = macros;
    BarRender out;
    const double sw = swingEff();
    std::vector<std::map<int, bool>> fired (L.size());
    const bool isFill = b == fillBar;
    bool texUsed = false;
    if (auto it = cache.find (b - 1); it != cache.end())
        for (auto& e : it->second.events) if (L[(size_t) e.lane].role == Role::Texture) { texUsed = true; break; } // at most one Texture per 2 bars
    const double tickMs = 60000.0 / bpm / TPB, cap = std::min (20.0, 0.15 * 210 * tickMs);
    for (auto& l : L)
    {
        const LaneState& st = S0.lanes[(size_t) l.i];
        const int spb = BAR / l.res; const int64_t first = (int64_t) b * BAR / l.res;
        LaneCells lc; lc.lane = l.i; lc.spb = spb;
        int len = l.len; if (! l.lens.empty()) len = l.lens[(size_t) ((B / l.lensEvery) % (int) l.lens.size())];
        int64_t phaseRot = 0; int phaseOff = 0;
        if (l.phase) { const int64_t tot = (int64_t) B * l.phase; phaseRot = tot / l.res; phaseOff = (int) (tot % l.res); }
        const int rotE = l.rotEvery ? B / l.rotEvery : 0;
        const double morph = l.morph ? 0.5 - 0.5 * std::cos (6.2831853 * B / l.morph) : 1;
        bool prevHit = false; std::vector<int> hawk; int64_t drunkPos = -1; int clusters = 0;
        for (int s = 0; s < spb; ++s)
        {
            const int64_t g = first + s; const int tick = s * l.res; const double w = weight (tick);
            int64_t pos = ! l.lens.empty() ? s % len : lanePosition (l, b, s, g, len);
            if (l.drunk)
            {
                if (drunkPos < 0) drunkPos = lanePosition (l, b, s, g, len);
                else { const double r = hashUnit ({ seed, l.i, b, s, MISC }); drunkPos = (drunkPos + (r < 0.05 ? 0 : r < 0.15 ? 2 : 1)) % len; }
                pos = drunkPos;
            }
            pos = imod (pos - phaseRot - rotE, len);
            const auto [kb, ks] = memKey (l, b, g);
            auto rr = [&] (int p, int x = 0) { return hashUnit ({ seed, l.i, kb, ks, p, x, tryN * 7919 }); };
            double p = 0; bool ghost = false;
            const auto& gt = l.g.t;
            if (gt == "pat" || gt == "prob" || gt == "metric" || gt == "ca" || gt == "reg")
            {
                const int ppLen = (int) st.pp.size();
                p = ppAt (l, st, S0, (int) (! l.lens.empty() && ppLen ? pos % ppLen : pos));
                if (! st.gf.empty()) ghost = st.gf[(size_t) imod (pos - st.rot, (int64_t) st.gf.size())] != 0;
                if (! l.lens.empty() && pos >= len) p = 0;
            }
            else if (gt == "markov")
            {
                const auto& learn = l.g.learn; const bool lp = ! learn.empty() && learn[(size_t) (pos % (int64_t) learn.size())] == 'x';
                p = (lp ? 0.8 : 0.1 * w + 0.04) * (prevHit ? 0.45 : 1) * (0.6 + 0.4 * l.g.temp);
            }
            else if (gt == "hawkes")
            {
                double lam = l.g.p0 * (0.7 + 0.6 * w); for (int h : hawk) lam += l.g.a * std::exp (-(s - h) / l.g.tau);
                p = clusters >= l.g.max ? 0 : clampv (lam, 0.0, 0.9);
            }
            else if (gt == "pois") p = texFire (l, b) == s ? 1 : 0;
            else if (gt == "not")
            {
                const auto& o = L[(size_t) l.g.of]; const auto& os = S0.lanes[(size_t) o.i];
                const double op = ppAt (o, os, S0, (int) lanePosition (o, b, s, g, o.len)); const bool of = fired[(size_t) o.i].count (tick) > 0;
                p = op < 0.5 ? 1 : (! of ? l.g.take : 0);
            }
            else if (gt == "alt") p = fired[(size_t) l.g.of].count (tick) ? 0 : 1;
            else if (gt == "tihai")
            {
                const int ph = l.g.phrase; const int64_t T = lock.on() ? songBar : b; const int k = (int) (T / ph);
                auto on = [&] (int q) { return hashUnit ({ seed, l.i, q, MISC, 41 }) < l.g.p; };
                static const int strokes[] = { 4, 5, 6, 9, 10, 11, 14, 15 };
                if ((T + 1) % ph == 0 && on (k)) p = std::find (std::begin (strokes), std::end (strokes), s) != std::end (strokes) ? 1 : 0;
                if (T % ph == 0 && T > 0 && on (k - 1) && s == 0) p = 1;
            }
            // conditions, fills, khali
            for (auto& c : l.cond) if (c[0] == pos && B % c[2] != c[1] - 1) p = 0;
            if (l.hasKhali && B % l.khaliOf == l.khaliBar && s > 0) p *= l.khaliMult;
            const int fillMax = l.fill.empty() ? 1 : *std::max_element (l.fill.begin(), l.fill.end());
            if (! l.fill.empty() && (std::find (l.fill.begin(), l.fill.end(), (B % fillMax) + 1) != l.fill.end() || isFill))
            {
                if (! l.fillPat.empty()) { std::vector<double> fpp; std::vector<int> fgf; patToPP (l.fillPat, fpp, fgf); p = fpp[(size_t) (pos % (int64_t) fpp.size())]; ghost = fgf[(size_t) (pos % (int64_t) fgf.size())] != 0; }
                else if (w <= 0.4) p = std::max (p, 0.35);
            }
            else if (isFill && w <= 0.4 && (l.role == Role::Snare || l.role == Role::Rim || l.role == Role::TomBell || l.role == Role::Hat)) p = std::max (p, 0.3);
            if (l.morphDuck) p *= (1 - morph * 0.9);
            if (l.chaos != 0) p = clampv (p + l.chaos * (hashUnit ({ seed, l.i, b, CHAOS }) - 0.5) * (p > 0 ? 1 : 0.6), 0.0, 1.0);
            // macros on non-anchor lanes
            const bool anchor = l.anchor && l.role != Role::Texture;
            if (! anchor && gt != "pois" && gt != "tihai" && gt != "not" && gt != "alt")
            {
                const double d = M.density, c = M.complexity;
                if ((p > 0 && p < 1) || (p == 1 && w < 0.6)) p = d < 0.5 ? p * (0.15 + 1.7 * d) : p + (1 - p) * (d - 0.5) * 0.8;
                if (p == 0 && d > 0.6 && w <= 0.4 && gt != "reg") p = (d - 0.6) * 0.35 * (c > 0.5 ? 1 - w : w + 0.2);
                if (p > 0) p *= 1 + (c - 0.5) * (w <= 0.2 ? 0.8 : w >= 0.6 ? -0.5 : 0.0);
                if (l.ghost != 0 && p == 0) p = l.ghost * (1 - w) * M.ornament * 2;
                p = std::min (clampv (p, 0.0, 1.0), l.pfCeil > 0 ? std::max (l.pfCeil, 0.05) : 1.0);
            }
            if (l.role == Role::Texture && gt != "pois") p *= M.texture * 2;
            // rulebook guards
            if (l.role == Role::Kick && s == 0 && p > 0 && (l.anchor || l.lockDown)) p = l.anchor ? 1 : std::max (p, 0.97);
            for (auto& np : l.notPrevStep) if (pos == np[0] && fired[(size_t) l.i].count (np[1] * l.res)) p = 0;
            bool hit = rr (FIRE) < p;
            if (hit && l.role == Role::Texture) { if (texUsed) hit = false; else texUsed = true; }
            lc.cells.push_back ({ clampv (p, 0.0, 1.0), hit, ghost });
            prevHit = hit;
            if (! hit) continue;
            if (gt == "hawkes") { hawk.push_back (s); clusters = (int) std::count_if (hawk.begin(), hawk.end(), [s] (int h) { return s - h < 4; }); }
            fired[(size_t) l.i][tick] = true;
            // velocity: metric shape + spread + accents
            const double kExp = isOrnament (l.role) ? 0.6 : 1.0, dyn = M.dynamics * 2;
            double v = l.vel0 * (0.72 + 0.28 * std::pow (w, kExp) * dyn);
            v += std::min (l.vel1, 0.12) * dyn * (rr (VEL) * 2 - 1);
            if (std::find (l.acc.begin(), l.acc.end(), (int) pos) != l.acc.end()) v += 0.12 * dyn;
            if (ghost) v *= 0.45;
            if (l.velMul != 0) v *= l.velMul;
            if (gt == "tihai") v = (s >= 14 || s == 0) ? 0.95 : 0.7;
            v = clampv (v, 0.05, 1.0);
            // timing (ms offsets) — anchors never jitter
            double off = 0;
            if (l.role != Role::Kick && tick % 420 == 210 && l.res <= 210) off += (sw / 100 - 0.5) * 420 * tickMs;
            if (l.hasSwingT && (l.res == 280 || l.res == 140))
            {
                auto tw = l.swingT;
                if (tw[0] + tw[1] + tw[2] == 100) tw = { 0, tw[0], tw[0] + tw[1] };
                const int j = (int) (g % 3); const double even = j * 100.0 / 3, uneven = tw[(size_t) j];
                off += ((uneven - even) * morph / 100) * 3 * l.res * tickMs;
            }
            if (l.nudge != 0) off += l.nudge;
            off += phaseOff * tickMs;
            if (! (l.anchor || l.role == Role::Kick))
            {
                const double feel = M.feel * 2, jit = std::min (l.jit, 15.0);
                double dr = 0;
                if (l.drift == "pink" || l.drift == "brown")
                {
                    const int o0 = l.drift == "brown" ? 3 : 0;
                    for (int k = o0; k < o0 + 5; ++k) dr += hashUnit ({ seed, l.i, (int64_t) ((int32_t) g >> k), k, PINK }) - 0.5;
                    dr = dr / 2.5 * std::min (jit, 4.0);
                }
                const double wj = ((l.drift == "white" || l.drift.empty()) ? std::min (jit, 2.0) : std::min (jit, 2.0) * 0.5) * (rr (TIME) * 2 - 1);
                off += clampv ((dr + wj) * feel, -cap, cap);
            }
            // ratchets / rolls
            Event e;
            const double rp = l.rat * M.ornament * 2;
            const bool repOk = l.repSteps.empty() || std::find (l.repSteps.begin(), l.repSteps.end(), (int) pos) != l.repSteps.end();
            if (l.hasRep && repOk && rr (RAT) < (! l.repSteps.empty() ? 0.6 : std::max (rp, 0.08) * 1.5)) { e.hasRat = true; e.rat = l.rep; }
            else if (rp > 0 && rr (RAT) < rp && w < 0.6) { e.hasRat = true; e.rat = { 2 + (rr (RAT, 1) < 0.3 ? 1 : 0), 0, 0.6 }; }
            e.lane = l.i; e.tick = tick; e.off = off; e.v = v; e.res = l.res;
            e.sel = selectSlice (l, w, v, g, kb, ks, tryN);
            e.pitch = l.pitch.empty() ? 0 : l.pitch[(size_t) std::floor (hashUnit ({ seed, l.i, tick, PITCH }) * (double) l.pitch.size())];
            e.startMs = l.akufen ? rr (MISC, 3) * 40 : 0;
            e.excerpt = l.excerpt;
            out.events.push_back (e);
        }
        lc.len = len; lc.pos0 = (int) lanePosition (l, b, 0, first, len);
        out.cells.push_back (std::move (lc));
    }
    // syncopation (Longuet-Higgins & Lee style) on a 16-step grid, Texture excluded
    static const int W[16] = { 0, -4, -3, -4, -2, -4, -3, -4, -1, -4, -3, -4, -2, -4, -3, -4 };
    int on[16] = {}; int count = 0;
    for (auto& e : out.events) { if (L[(size_t) e.lane].role == Role::Texture) continue; on[(int) jsRound (e.tick / 210.0) % 16] = 1; ++count; }
    double syn = 0; int n = 0;
    for (int i = 0; i < 16; ++i)
        if (on[i])
        {
            ++n; int j = (i + 1) % 16; while (W[j] <= W[i] && j != i) j = (j + 1) % 16;
            if (j != i && ! on[j]) syn += W[j] - W[i];
        }
    out.sync = n ? syn / (4.0 * n) : 0;
    out.onsets = count;
    return out;
}
int Engine::selectSlice (const Lane& l, double w, double v, int64_t g, int64_t kb, int64_t ks, int tryN) const
{
    auto rr = [&] (int p, int x = 0) { return hashUnit ({ seed, l.i, kb, ks, p, x, tryN * 7919 }); };
    double variety = l.akufen ? 1 : std::min (macros.variety, 0.5);
    if (l.sel == "fixed" || (l.anchor && l.role != Role::Hat)) variety = std::min (variety, 0.05);
    if (rr (SEL) >= variety) return 0;
    const double r = rr (SEL, 1);
    if (l.sel == "round_robin") return 1 + (int) (g % 6);
    if (l.sel == "by_velocity") return 1 + (int) std::floor ((1 - v) * 6);
    if (l.sel == "random_weighted" || l.akufen) return 1 + (int) std::floor (r * r * 7);
    return w > 0.5 ? 1 : 2 + (int) std::floor (r * 6);
}
} // namespace nodal
