// Plugin-level checks without a DAW: the processor builds, plays its internal clock, saves and restores state.
#include "PluginProcessor.h"
#include <cstdio>
#include <cmath>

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

    {   // Sample editor: edit a synth slice, play it, and keep the edit through save and restore
        NodalProcessor e;
        e.setPlayConfigDetails (0, 2, 48000, 512);
        e.prepareToPlay (48000, 512);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        for (int i = 0; i < 4; ++i) { e.processBlock (b, m); juce::MessageManager::getInstance()->runDispatchLoopUntil (40); }   // timer builds the synth kit
        check (e.openSliceEditor (1, 2, false), "the sample editor opens a synth slice");
        nodal::SliceEdit x = e.sliceEditor().edit;
        x.reverse = true; x.attackMs = 10; x.decayMs = 100; x.sustain = 0.3; x.filter = 1; x.freq = 400; x.trimDb = -3;
        e.setSliceEdit (x, true);
        bool finite = true; float peak = 0;
        auto* prm = e.apvts.getParameter ("play"); prm->setValueNotifyingHost (1.f);
        for (int i = 0; i < 400; ++i)
        {
            e.processBlock (b, m);
            for (int c = 0; c < 2; ++c) for (int k = 0; k < 512; ++k) { const float v = b.getSample (c, k); finite &= std::isfinite (v); peak = std::max (peak, std::abs (v)); }
        }
        check (finite && peak < 1.0f, "an edited slice plays cleanly");
        juce::MemoryBlock st; e.getStateInformation (st);
        NodalProcessor f;
        f.setPlayConfigDetails (0, 2, 48000, 512);
        f.prepareToPlay (48000, 512);
        f.setStateInformation (st.getData(), (int) st.getSize());
        for (int i = 0; i < 4; ++i) { f.processBlock (b, m); juce::MessageManager::getInstance()->runDispatchLoopUntil (40); }
        const bool reopened = f.openSliceEditor (1, 2, false);
        const auto& y = f.sliceEditor().edit;
        check (reopened && y.reverse && std::abs (y.attackMs - 10) < 1e-6 && y.filter == 1 && std::abs (y.trimDb + 3) < 1e-6, "slice edits survive save and restore");
        x = {}; e.setSliceEdit (x, false);
        check (e.sliceEditor().edit.isDefault(), "Reset returns the slice to as it was made");
    }

    {   // Separate outputs: each role on its own bus, alongside the full mix
        NodalProcessor e;
        check (e.getBusCount (false) == 1 + nodal::numRoles, "a main output plus one output per role");
        e.enableAllBuses();
        e.prepareToPlay (48000, 512);
        juce::AudioBuffer<float> b (e.getTotalNumOutputChannels(), 512); juce::MidiBuffer m;
        auto* prm = e.apvts.getParameter ("play"); prm->setValueNotifyingHost (1.f);
        std::array<float, nodal::numRoles> peak {}; float mainPeak = 0; bool finite = true;
        for (int i = 0; i < 800; ++i)
        {
            e.processBlock (b, m);
            mainPeak = std::max (mainPeak, e.getBusBuffer (b, false, 0).getMagnitude (0, 512));
            for (int r = 0; r < nodal::numRoles; ++r)
            {
                auto out = e.getBusBuffer (b, false, r + 1);
                for (int c = 0; c < out.getNumChannels(); ++c) for (int k = 0; k < 512; ++k) finite &= std::isfinite (out.getSample (c, k));
                peak[(size_t) r] = std::max (peak[(size_t) r], out.getMagnitude (0, 512));
            }
        }
        check (finite && mainPeak > 0.01f && peak[0] > 0.01f, "the main mix plays and the Kick output carries the kick");
    }

    {   // MIDI out: hits come out as balanced note-ons and note-offs on channel 10
        NodalProcessor e;
        e.setPlayConfigDetails (0, 2, 48000, 512);
        e.prepareToPlay (48000, 512);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        auto* prm = e.apvts.getParameter ("play"); prm->setValueNotifyingHost (1.f);
        int ons = 0, offs = 0; bool ch10 = true, kick = false;
        for (int i = 0; i < 800; ++i)
        {
            e.processBlock (b, m);
            for (const auto md : m)
            {
                const auto msg = md.getMessage();
                ch10 &= msg.getChannel() == 10;
                if (msg.isNoteOn()) { ++ons; kick |= msg.getNoteNumber() == 36; } else if (msg.isNoteOff()) ++offs;
            }
        }
        prm->setValueNotifyingHost (0.f);
        for (int i = 0; i < 4; ++i) { e.processBlock (b, m); for (const auto md : m) if (md.getMessage().isNoteOff()) ++offs; }
        check (ons > 10 && kick, "every hit goes out as a MIDI note, kick on C1 (36)");
        check (ch10 && ons == offs, "MIDI notes are on channel 10 and every note ends");
    }

    {   // Grid step changes: a muted step stays silent, and the change survives save and restore
        NodalProcessor e;
        e.setPlayConfigDetails (0, 2, 48000, 512);
        e.prepareToPlay (48000, 512);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        for (int i = 0; i < 4; ++i) e.processBlock (b, m);   // the first preset load clears step changes, as any preset change does
        e.post ([] (nodal::Player& pl) { pl.setStepMod (0, 0, nodal::Player::stepMute); pl.setStepMod (0, 4, nodal::Player::stepGhost); });
        auto* prm = e.apvts.getParameter ("play"); prm->setValueNotifyingHost (1.f);
        for (int i = 0; i < 20; ++i) e.processBlock (b, m);
        const auto sn = e.snapshot();
        check (sn.stepMods.size() > 0 && sn.stepMods[0].size() > 4 && sn.stepMods[0][0] == 1 && sn.stepMods[0][4] == 2, "step mute and ghost reach the editor");
        juce::MemoryBlock st; e.getStateInformation (st);
        NodalProcessor f;
        f.setPlayConfigDetails (0, 2, 48000, 512);
        f.prepareToPlay (48000, 512);
        f.setStateInformation (st.getData(), (int) st.getSize());
        for (int i = 0; i < 6; ++i) f.processBlock (b, m);
        const auto fs = f.snapshot();
        check (fs.stepMods.size() > 0 && fs.stepMods[0].size() > 4 && fs.stepMods[0][0] == 1 && fs.stepMods[0][4] == 2, "step changes survive save and restore");
    }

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
        set ("rate", 10.f); host.playing = true; host.ppq = 12; run (20);   // "1/3"
        const auto sn = h.snapshot();
        check (std::abs (sn.bpm - 40.0) < 1e-6, "Rate 1/3 plays at a third of the DAW's tempo");
        check (std::abs (sn.ppq - (host.ppq - 512 * 2.0 / 48000) / 3.0) < 1e-6, "Rate 1/3 scales the DAW's beat position, so it stays in phase");
        set ("rate", 0.f); run (5);   // "9/1"
        check (std::abs (h.snapshot().bpm - 1080.0) < 1e-6, "Rate 9/1 plays at nine times the DAW's tempo");
        set ("rate", 16.f); run (5);  // "1/9"
        check (std::abs (h.snapshot().bpm - 120.0 / 9) < 1e-6, "Rate 1/9 plays at a ninth of the DAW's tempo");
        h.setPlayHead (nullptr);
    }

    std::printf (failures ? "%d checks failed\n" : "All plugin checks pass\n", failures);
    return failures ? 1 : 0;
}
