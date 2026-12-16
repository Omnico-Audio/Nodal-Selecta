// Plugin-level checks without a DAW: the processor builds, plays its internal clock, saves and restores state.
#include "PluginProcessor.h"
#include <cstdio>

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    int failures = 0;
    auto check = [&] (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++failures; };

    NodalProcessor p;
    p.setPlayConfigDetails (0, 2, 48000, 512);
    p.prepareToPlay (48000, 512);
    check (p.presets().size() == 52, "52 presets load from the embedded bank");

    if (auto* play = p.apvts.getParameter ("play")) play->setValueNotifyingHost (1.f);
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    double peak = 0; bool finite = true;
    for (int b = 0; b < 48000 * 8 / 512; ++b)
    {
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { const float x = buf.getSample (c, i); finite &= std::isfinite (x); peak = std::max (peak, (double) std::abs (x)); }
    }
    check (finite, "audio is finite");
    check (peak > 0.01 && peak < 1.0, "the internal clock plays the first preset without clipping");
    const auto snap = p.snapshot();
    check (snap.bars.size() >= 3, "scheduled bars reach the editor snapshot");

    if (auto* d = p.apvts.getParameter ("density")) d->setValueNotifyingHost (0.8f);
    if (auto* s = p.apvts.getParameter ("seed")) s->setValueNotifyingHost (s->convertTo0to1 (4321));
    juce::MemoryBlock state; p.getStateInformation (state);
    NodalProcessor q; q.setStateInformation (state.getData(), (int) state.getSize());
    check (std::abs (q.apvts.getRawParameterValue ("density")->load() - 0.8f) < 1e-3, "density survives save and restore");
    check ((int) q.apvts.getRawParameterValue ("seed")->load() == 4321, "seed survives save and restore");

    std::printf (failures ? "%d checks failed\n" : "All plugin checks pass\n", failures);
    return failures ? 1 : 0;
}
