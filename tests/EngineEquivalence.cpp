// Checks the C++ engine against the prototype: every bar of every preset, under four settings,
// must produce the same events (lane, tick, timing, velocity, slice, pitch, ratchet), syncopation and hit count.
// Fingerprints come from tools/export_reference.js. Usage: EngineEquivalence <repo root> [preset config bar]
#include "NodalEngine.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

using namespace nodal;

static std::string readFile (const std::string& p)
{
    std::ifstream f (p, std::ios::binary);
    if (! f) { std::fprintf (stderr, "cannot read %s\n", p.c_str()); std::exit (2); }
    std::stringstream ss; ss << f.rdbuf(); return ss.str();
}
static long long q (double x) { return (long long) std::floor (x * 1e6 + 0.5); }
static std::string barString (const BarRender& r)
{
    std::string s;
    for (size_t i = 0; i < r.events.size(); ++i)
    {
        const auto& e = r.events[i];
        char buf[200];
        std::snprintf (buf, sizeof buf, "%s%d,%d,%lld,%lld,%d,%d,%d,%lld", i ? ";" : "", e.lane, e.tick, q (e.off), q (e.v), e.sel, e.pitch, e.hasRat ? e.rat.n : 0, q (e.startMs));
        s += buf;
    }
    s += "|" + std::to_string (q (r.sync)) + "|" + std::to_string (r.onsets);
    return s;
}
static std::string fnv (const std::string& s)
{
    uint32_t h = 0x811c9dc5u;
    for (unsigned char c : s) { h ^= c; h *= 0x01000193u; }
    char buf[9]; std::snprintf (buf, sizeof buf, "%08x", h); return buf;
}
// Keep in step with CONFIGS in tools/export_reference.js
static void configure (Engine& E, const Preset& p, int ci)
{
    E.load (p);
    E.macros = Macros();
    switch (ci)
    {
        case 0: E.seed = 1234; break;
        case 1: E.seed = 1234; E.macros.density = 0.5; E.macros.complexity = 0.5; E.macros.mutation = 0.5; E.macros.memory = -0.5; E.macros.ornament = 0.5; E.macros.texture = 0.5; E.macros.variety = 0.35; break;
        case 2: E.seed = 99; E.salt = 1; E.fillBar = 5;
                E.macros.density = 1; E.macros.complexity = 0.9; E.macros.mutation = 1; E.macros.memory = -1; E.macros.ornament = 0.8; E.macros.texture = 0.8; E.macros.variety = 0.5; E.macros.dynamics = 0.8; E.macros.feel = 0.8; break;
        case 3: E.seed = 7; E.macros.density = 0.7; E.macros.memory = 0.6; E.macros.memLen = 3; E.macros.mutation = 0.9;
                E.forced.push_back ({ 8, 123 });
                if (1 < (int) E.lanes().size()) { LockState lk; lk.bar = 4; lk.st = E.state (3).lanes[1]; E.locks[1] = lk; E.truncateStates (4); }
                break;
    }
    if (ci != 2) { E.salt = 0; E.fillBar = -1; }
}

int main (int argc, char** argv)
{
    const std::string root = argc > 1 ? argv[1] : ".";
    const auto presets = loadPresets (readFile (root + "/presets/presets.json"));
    if (argc > 4)
    {
        Engine E; configure (E, presets[(size_t) std::atoi (argv[2])], std::atoi (argv[3]));
        const int b = std::atoi (argv[4]);
        for (int k = 0; k <= b; ++k) E.render (k);
        std::printf ("%s\n", barString (E.render (b)).c_str());
        return 0;
    }
    const auto ref = json::parse (readFile (root + "/tests/reference/fingerprints.json"));
    const int bars = (int) ref.num ("bars"), configs = (int) ref.num ("configs");
    if (ref["presets"].size() != presets.size()) { std::printf ("preset count differs: %zu vs %zu\n", ref["presets"].size(), presets.size()); return 1; }
    int bad = 0, total = 0, badRuns = 0;
    for (size_t pi = 0; pi < presets.size(); ++pi)
        for (int ci = 0; ci < configs; ++ci)
        {
            Engine E; configure (E, presets[pi], ci);
            int firstBad = -1, runBad = 0;
            for (int b = 0; b < bars; ++b)
            {
                ++total;
                if (fnv (barString (E.render (b))) != ref["presets"][pi]["fingerprints"][(size_t) ci][(size_t) b].s) { ++bad; ++runBad; if (firstBad < 0) firstBad = b; }
            }
            if (runBad) { ++badRuns; std::printf ("MISMATCH %-30s config %d: %d of %d bars differ, first at bar %d\n", presets[pi].name.c_str(), ci, runBad, bars, firstBad); }
        }
    std::printf ("%d of %d bars match the prototype (%zu presets x %d settings x %d bars)\n", total - bad, total, presets.size(), configs, bars);
    return bad ? 1 : 0;
}
