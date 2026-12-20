// Plugin-level checks without a DAW: the processor builds, plays its internal clock, saves and restores state.
#include "PluginProcessor.h"
#include <cstdio>

struct FakeHost : juce::AudioPlayHead
{
    bool playing = false; double ppq = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i; i.setIsPlaying (playing); i.setPpqPosition (ppq); i.setBpm (120.0); return i;
    }
};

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

    {   // As a VST3: the DAW alone starts and stops Nodal, at its tempo times Rate
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_VST3);
        NodalProcessor h;
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
        FakeHost host;
        h.setPlayHead (&host);
        h.setPlayConfigDetails (0, 2, 48000, 512);
        h.prepareToPlay (48000, 512);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        auto run = [&] (int blocks) { for (int i = 0; i < blocks; ++i) { h.processBlock (b, m); if (host.playing) host.ppq += 512 * 2.0 / 48000; } };
        auto set = [&] (const char* id, float v) { auto* prm = h.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
        set ("play", 1.f); run (40);
        check (! h.snapshot().playing, "a VST3 never runs its own clock, even with the play parameter on");
        host.playing = true; host.ppq = 0; run (200);
        check (h.snapshot().playing && h.hostIsDriving(), "the DAW starts it");
        check (std::abs (h.snapshot().bpm - 120.0) < 1e-6, "Rate 1/1 plays at the DAW's tempo");
        host.playing = false; run (10);
        check (! h.snapshot().playing, "the DAW stops it");
        set ("rate", 4.f); host.playing = true; host.ppq = 12; run (20);   // "1/3"
        const auto sn = h.snapshot();
        check (std::abs (sn.bpm - 40.0) < 1e-6, "Rate 1/3 plays at a third of the DAW's tempo");
        check (std::abs (sn.ppq - (host.ppq - 512 * 2.0 / 48000) / 3.0) < 1e-6, "Rate 1/3 scales the DAW's beat position, so it stays in phase");
        set ("rate", 0.f); run (5);   // "1/0.25"
        check (std::abs (h.snapshot().bpm - 480.0) < 1e-6, "Rate 1/0.25 plays at four times the DAW's tempo");
        h.setPlayHead (nullptr);
    }

    std::printf (failures ? "%d checks failed\n" : "All plugin checks pass\n", failures);
    return failures ? 1 : 0;
}
