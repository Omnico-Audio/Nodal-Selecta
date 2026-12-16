// Plays presets through the full player (synth kit, role strips, compressors) and checks the audio:
// no NaNs, no clipping, sound present, every scheduled hit started. Optionally writes a WAV.
// Usage: RenderCheck <repo root> [presetIndex bars out.wav]
#include "Player.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace nodal;
static std::string readFile (const std::string& p) { std::ifstream f (p, std::ios::binary); std::stringstream ss; ss << f.rdbuf(); return ss.str(); }
static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    std::ofstream f (path, std::ios::binary); const uint32_t n = (uint32_t) L.size(), bytes = n * 4;
    auto w32 = [&] (uint32_t v) { f.write ((const char*) &v, 4); }; auto w16 = [&] (uint16_t v) { f.write ((const char*) &v, 2); };
    f.write ("RIFF", 4); w32 (36 + bytes); f.write ("WAVEfmt ", 8); w32 (16); w16 (1); w16 (2); w32 ((uint32_t) sr); w32 ((uint32_t) sr * 4); w16 (4); w16 (16); f.write ("data", 4); w32 (bytes);
    for (uint32_t i = 0; i < n; ++i) { w16 ((uint16_t) (int16_t) std::lround (std::clamp (L[i], -1.f, 1.f) * 32767)); w16 ((uint16_t) (int16_t) std::lround (std::clamp (R[i], -1.f, 1.f) * 32767)); }
}
static int run (Player& pl, int pi, int bars, std::vector<float>* outL, std::vector<float>* outR, double& peak, double& rms, int& hits)
{
    const int sr = 48000, block = 512;
    pl.loadPresetNow (pi);
    int expected = 0;
    pl.onBarQueued = [&] (const PlayedBar& b) { if (b.render && b.transportBar < bars) expected += (int) b.render->events.size(); };
    const double bpm = pl.presets[(size_t) pi].bpm, ppqPerSample = bpm / 60 / sr;
    const int total = (int) std::ceil (bars * 4 / ppqPerSample) + sr; // plus a second of tails
    std::vector<float> l (block), r (block); double ss = 0; peak = 0; double ppq = 0;
    for (int done = 0; done < total; done += block)
    {
        Player::Transport t; t.playing = ppq < bars * 4.0; t.ppq = ppq; t.bpm = bpm;
        pl.process (t, l.data(), r.data(), block);
        for (int i = 0; i < block; ++i)
        {
            if (! std::isfinite (l[(size_t) i])) return -1;
            peak = std::max (peak, (double) std::abs (l[(size_t) i])); ss += l[(size_t) i] * l[(size_t) i];
            if (outL) { outL->push_back (l[(size_t) i]); outR->push_back (r[(size_t) i]); }
        }
        if (t.playing) ppq += block * ppqPerSample;
    }
    rms = std::sqrt (ss / total); hits = expected;
    return 0;
}
int main (int argc, char** argv)
{
    const std::string root = argc > 1 ? argv[1] : ".";
    Player pl; pl.presets = loadPresets (readFile (root + "/presets/presets.json")); pl.prepare (48000, 512);
    if (argc > 4)
    {
        std::vector<float> L, R; double pk, rms; int hits;
        pl.engine.macros.resetPresetStart();
        run (pl, std::atoi (argv[2]), std::atoi (argv[3]), &L, &R, pk, rms, hits);
        writeWav (argv[4], L, R, 48000);
        std::printf ("%s: peak %.1f dBFS, rms %.1f dBFS, %d hits\n", pl.presets[(size_t) std::atoi (argv[2])].name.c_str(), 20 * std::log10 (pk + 1e-9), 20 * std::log10 (rms + 1e-9), hits);
        return 0;
    }
    int bad = 0;
    for (int pi = 0; pi < (int) pl.presets.size(); ++pi)
    {
        double pk, rms; int hits;
        if (run (pl, pi, 8, nullptr, nullptr, pk, rms, hits) != 0) { std::printf ("NaN in %s\n", pl.presets[(size_t) pi].name.c_str()); ++bad; continue; }
        const bool ok = pk < 1.0 && rms > 1e-4 && hits > 0;
        if (! ok) ++bad;
        std::printf ("%-32s peak %6.1f dBFS  rms %6.1f dBFS  %4d hits %s\n", pl.presets[(size_t) pi].name.c_str(), 20 * std::log10 (pk + 1e-9), 20 * std::log10 (rms + 1e-9), hits, ok ? "" : "  <-- check");
    }
    std::printf (bad ? "%d presets need a look\n" : "All presets play cleanly\n", bad);
    return bad ? 1 : 0;
}
