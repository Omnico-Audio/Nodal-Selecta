// The shared modules must not change how Nodal plays. This plays every preset through the whole plugin, as a DAW would,
// with nothing new switched on, and compares every MIDI note with a recording of Nodal 0.9.
//   ns_unchanged <reference file>            check
//   ns_unchanged <reference file> record     write it (only ever from the version being preserved)
//   ns_unchanged <file> audio                write notes and audio hashes, to compare two builds on one computer
#include "PluginProcessor.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

struct Host : juce::AudioPlayHead
{
    double ppq = 0; bool playing = false;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setIsPlaying (playing); i.setPpqPosition (ppq); i.setBpm (125.0); return i; }
};
static uint32_t fnv (uint32_t h, uint32_t v) { for (int k = 0; k < 4; ++k) { h ^= (v >> (8 * k)) & 255; h *= 0x01000193u; } return h; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const std::string mode = argc > 2 ? argv[2] : "check";
    std::ostringstream out;
    int notes = 0;
    for (int preset = 0; preset < 52; ++preset)
        for (int busy = 0; busy < 2; ++busy)
        {
            juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_VST3);
            NodalProcessor p;
            juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
            Host host; p.setPlayHead (&host);
            p.setPlayConfigDetails (0, 2, 48000, 480);
            p.prepareToPlay (48000, 480);
            juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m;
            auto set = [&] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
            set ("preset", (float) preset); p.processBlock (b, m);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (70);           // the preset's minimal start arrives
            if (busy) { set ("density", .6f); set ("complexity", .6f); set ("mutation", .9f); set ("memory", -.7f); set ("variety", .4f); set ("ornament", .5f); set ("texture", .5f); set ("seed", 777); }
            p.processBlock (b, m);
            host.playing = true;
            uint32_t hn = 0x811c9dc5u, ha = hn; int n = 0;
            for (int i = 0; i < 1920; ++i)   // 19.2 s = 10 bars
            {
                p.processBlock (b, m); host.ppq += 480 * 125.0 / 60 / 48000;
                for (const auto md : m) { const auto x = md.getMessage(); if (x.isNoteOn()) { ++n; hn = fnv (fnv (fnv (hn, (uint32_t) x.getNoteNumber()), (uint32_t) x.getVelocity()), (uint32_t) x.getChannel()); } }
                if (mode == "audio") for (int c = 0; c < 2; ++c) for (int k = 0; k < 480; ++k) { uint32_t w; const float v = b.getSample (c, k); std::memcpy (&w, &v, 4); ha = fnv (ha, w); }
            }
            notes += n;
            out << preset << ' ' << busy << ' ' << n << ' ' << hn; if (mode == "audio") out << ' ' << ha; out << '\n';
            p.setPlayHead (nullptr);
        }
    if (mode != "check") { std::ofstream (argv[1], std::ios::binary) << out.str(); std::printf ("wrote %d notes\n", notes); return 0; }
    std::ifstream f (argv[1]); std::istringstream mine (out.str()); std::string a, c; int bad = 0, total = 0;
    while (std::getline (mine, a)) { std::getline (f, c); if (! c.empty() && c.back() == '\r') c.pop_back(); ++total; if (a != c) { ++bad; std::printf ("DIFFERS  now: %s   0.9: %s\n", a.c_str(), c.c_str()); } }
    std::printf ("%d of %d runs play the same notes as Nodal 0.9 (%d notes)\n", total - bad, total, notes);
    return bad ? 1 : 0;
}
