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

// A plugin under a fake DAW at 125 BPM, for the shared modules
struct Rig
{
    struct Host : juce::AudioPlayHead
    {
        double ppq = 0; bool playing = false;
        juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setIsPlaying (playing); i.setPpqPosition (ppq); i.setBpm (125.0); return i; }
    } host;
    struct AsVst3 { AsVst3() { juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_VST3); } } first;
    std::unique_ptr<NodalProcessor> own = std::make_unique<NodalProcessor>(); NodalProcessor& p = *own;   // on the heap: a Windows thread has 1 MB of stack
    juce::AudioBuffer<float> b { 2, 480 }; juce::MidiBuffer m;
    struct Note { double beat; int note, vel, ch; bool operator== (const Note&) const = default; };
    std::vector<Note> notes; float peak = 0;
    explicit Rig (const juce::MemoryBlock* project = nullptr)
    {
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
        p.setPlayHead (&host); p.setPlayConfigDetails (0, 2, 48000, 480); p.prepareToPlay (48000, 480);
        if (project) p.setStateInformation (project->getData(), (int) project->getSize());
        settle();
    }
    ~Rig() { p.setPlayHead (nullptr); }
    static void wait (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
    void settle() { for (int i = 0; i < 3; ++i) { p.processBlock (b, m); wait (50); } p.processBlock (b, m); }
    void set (const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); }
    float get (const juce::String& id) { return p.apvts.getRawParameterValue (id)->load(); }
    void play (double beats)
    {
        host.playing = true; const double to = host.ppq + beats - 1e-9;
        for (int i = 0; host.ppq < to; ++i)
        {
            m.clear(); p.processBlock (b, m);
            for (const auto md : m) { const auto x = md.getMessage(); if (x.isNoteOn()) notes.push_back ({ host.ppq + md.samplePosition * 125.0 / 60 / 48000, x.getNoteNumber(), x.getVelocity(), x.getChannel() }); }
            peak = std::max (peak, b.getMagnitude (0, 480)); host.ppq += 480 * 125.0 / 60 / 48000;
            if (i % 40 == 0) wait (5);
        }
    }
    void stop() { host.playing = false; m.clear(); p.processBlock (b, m); wait (40); }
    juce::MemoryBlock save() { juce::MemoryBlock s; p.getStateInformation (s); return s; }
};
static bool sameNotes (const std::vector<Rig::Note>& a, const std::vector<Rig::Note>& b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) if (std::abs (a[i].beat - b[i].beat) > 1e-6 || a[i].note != b[i].note || a[i].vel != b[i].vel || a[i].ch != b[i].ch) return false;
    return true;
}

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);   // so a crash shows how far it got
    juce::ScopedJuceInitialiser_GUI init;
    int failures = 0;
    auto check = [&] (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++failures; };

    auto own_p = std::make_unique<NodalProcessor>(); auto& p = *own_p;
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
    auto own_q = std::make_unique<NodalProcessor>(); auto& q = *own_q; q.setStateInformation (state.getData(), (int) state.getSize());
    check (std::abs (q.apvts.getRawParameterValue ("density")->load() - 0.8f) < 1e-3, "density survives save and restore");
    check ((int) q.apvts.getRawParameterValue ("seed")->load() == 4321, "seed survives save and restore");

    {   // Sample editor: edit a synth slice, play it, and keep the edit through save and restore
        auto own_e = std::make_unique<NodalProcessor>(); auto& e = *own_e;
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
        auto own_f = std::make_unique<NodalProcessor>(); auto& f = *own_f;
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
        auto own_e = std::make_unique<NodalProcessor>(); auto& e = *own_e;
        check (e.getBusCount (false) == 2 + nodal::numRoles && ! e.getBus (false, 1 + nodal::numRoles)->isEnabled(), "a main output, one per role, and a duck output that starts off");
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
        auto own_e = std::make_unique<NodalProcessor>(); auto& e = *own_e;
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
        auto own_e = std::make_unique<NodalProcessor>(); auto& e = *own_e;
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
        auto own_f = std::make_unique<NodalProcessor>(); auto& f = *own_f;
        f.setPlayConfigDetails (0, 2, 48000, 512);
        f.prepareToPlay (48000, 512);
        f.setStateInformation (st.getData(), (int) st.getSize());
        for (int i = 0; i < 6; ++i) f.processBlock (b, m);
        const auto fs = f.snapshot();
        check (fs.stepMods.size() > 0 && fs.stepMods[0].size() > 4 && fs.stepMods[0][0] == 1 && fs.stepMods[0][4] == 2, "step changes survive save and restore");
    }

    {   // As a VST3: the DAW alone starts and stops Nodal, at its tempo times Rate
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_VST3);
        auto own_h = std::make_unique<NodalProcessor>(); auto& h = *own_h;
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

    // ---------------- 0.10: the shared modules ----------------
    const juce::File refs (argc > 1 ? juce::String (argv[1]) : juce::String());
    {   // A project saved by 0.9 opens in 0.10 with its own settings and plays what it played before it was closed
        juce::MemoryBlock old; refs.getChildFile ("project_0_9.bin").loadFileAsData (old);
        Rig r (&old);
        check (std::abs (r.get ("density") - 0.8f) < 1e-3 && std::abs (r.get ("texture") - 0.7f) < 1e-3 && r.get ("swing") > 59.5f, "a 0.9 project keeps its macros and swing when reopened (0.9 reset them)");
        std::vector<Rig::Note> want; juce::StringArray lines; refs.getChildFile ("project_0_9_notes.txt").readLines (lines);
        for (auto& l : lines) { auto t = juce::StringArray::fromTokens (l, " ", ""); if (t.size() == 4) want.push_back ({ (t[0].getIntValue() * 480 + t[1].getIntValue()) * 125.0 / 60 / 48000, t[2].getIntValue(), t[3].getIntValue(), 10 }); }
        r.play (1600 * 480 * 125.0 / 60 / 48000);
        check (want.size() > 200 && sameNotes (r.notes, want), "and plays every note it played in 0.9");
    }
    {   // Everything changed live comes back with the project
        Rig r; r.set ("preset", 9); r.settle(); r.set ("density", 0.6f); r.settle();
        r.p.post ([] (nodal::Player& pl) {
            auto& E = pl.engine; pl.mutes[1] = true; E.salt = 3;
            nodal::LockState k; k.st = E.state (0).lanes[2]; E.locks[2] = k;
            const int n = E.lanes()[0].len; nodal::Override o; o.lane = 0; o.pp.assign ((size_t) n, 0); o.gf.assign ((size_t) n, 0); o.pp[0] = o.pp[(size_t) n / 2] = 1; E.overrides.push_back (o);
            E.forced.push_back ({ 4, 99 }); E.truncateStates (0); pl.invalidateFuture (true); });
        r.settle(); const auto project = r.save(); r.play (40);
        Rig again (&project); again.play (40);
        check (r.notes.size() > 40 && sameNotes (r.notes, again.notes), "lane mutes, locks, commits, Remix and Shuffle are saved, and the project plays the same when reopened");
    }
    {   // A commit made well into the song is still there after reopening, from the first bar
        Rig r; r.set ("preset", 9); r.settle(); r.set ("mutation", 0); r.settle(); r.play (16);
        r.p.post ([] (nodal::Player& pl) { auto& E = pl.engine; const int n = E.lanes()[0].len; nodal::Override o; o.bar = pl.nextEngineBar(); o.lane = 0; o.pp.assign ((size_t) n, 0); o.gf.assign ((size_t) n, 0); o.pp[0] = 1; E.overrides.push_back (o); pl.invalidateFuture (true); });
        r.play (4); r.notes.clear(); r.play (16); int before = 0; for (auto& n : r.notes) before += n.note == 36;
        const auto project = r.save(); Rig again (&project); again.play (16); int after = 0; for (auto& n : again.notes) after += n.note == 36;
        std::printf ("     kicks in 4 bars: %d before saving, %d after reopening\n", before, after);
        check (before > 0 && std::abs (after - before) <= 1, "a commit made mid-song survives reopening");
    }
    {   // Loops and jumps
        Rig r; r.set ("preset", 9); r.settle(); r.set ("density", 0.f); r.play (8); r.set ("density", 0.8f); r.play (8);
        r.host.ppq = 0; r.notes.clear(); r.play (15.5); Rig fresh; fresh.set ("preset", 9); fresh.settle(); fresh.set ("density", 0.8f); fresh.settle(); fresh.play (15.5);
        check (sameNotes (r.notes, fresh.notes), "looping back plays earlier bars with today's settings, as a fresh start would");
        Rig q; q.set ("density", 0.6f); q.settle(); q.p.storeScene (0); q.set ("mute_kick", 1); q.settle(); q.p.storeScene (1); q.set ("snapshot", 1); q.settle(); q.play (15.95); q.set ("snapshot", 2); q.play (0.03);
        q.host.ppq = 0; q.notes.clear(); q.play (8); int kicks = 0; for (auto& n : q.notes) kicks += n.note == 36;
        check (kicks == 0 && q.get ("mute_kick") > 0.5f, "a snapshot chosen just before a loop jumps back still applies");
        Rig h; h.set ("preset", 9); h.set ("density", 0.5f); h.settle(); h.p.storeScene (0); h.set ("preset", 20); h.settle(); h.p.storeScene (1); h.set ("snapshot", 1); h.settle(); h.set ("morphTo", 1);
        h.play (3); h.set ("hold", 1); h.play (0.5); h.set ("hold", 0); h.play (0.3); h.host.ppq = 0; h.notes.clear(); h.play (3.5);
        Rig plain; plain.set ("preset", 9); plain.set ("density", 0.5f); plain.settle(); plain.p.storeScene (0); plain.set ("snapshot", 1); plain.settle(); plain.play (3.5);
        check (sameNotes (h.notes, plain.notes), "Hold lets go when a one-bar loop jumps back");
        Rig late; late.set ("density", 0.6f); late.settle(); late.host.ppq = 4.015; late.play (3); bool early = false; for (auto& n : late.notes) early |= n.beat < 4.05;
        check (early, "a loop that wraps inside a block still plays beat 1");
        Rig pre; pre.host.ppq = -8; pre.play (16); check (! pre.notes.empty() && pre.notes.front().beat > -0.05, "a count-in before bar 1 is silent and safe");
    }
    {   // An offline bounce: the message thread gets no time at all while it runs
        auto bounce = [] (bool pump) {
            auto r = std::make_unique<Rig>(); r->set ("density", 0.5f); r->settle(); r->p.storeScene (0); r->set ("preset", 12); r->settle(); r->set ("density", 0.7f); r->settle(); r->p.storeScene (1);
            r->set ("snapshot", 1); r->settle(); auto* sn = r->p.apvts.getParameter ("snapshot"); auto* de = r->p.apvts.getParameter ("density"); auto* pr = r->p.apvts.getParameter ("preset");
            r->host.playing = true;
            for (int i = 0; i < 4000; ++i)
            {   // automation, as a host writes it
                if (i == 700) sn->setValue (sn->convertTo0to1 (2)); if (i == 1500) de->setValue (0.2f); if (i == 2400) pr->setValue (pr->convertTo0to1 (30)); if (i == 3200) de->setValue (0.9f);
                r->m.clear(); r->p.processBlock (r->b, r->m); for (const auto md : r->m) { const auto x = md.getMessage(); if (x.isNoteOn()) r->notes.push_back ({ r->host.ppq + md.samplePosition * 125.0 / 60 / 48000, x.getNoteNumber(), x.getVelocity(), x.getChannel() }); }
                r->host.ppq += 480 * 125.0 / 60 / 48000; if (pump && i % 5 == 0) Rig::wait (4);
            }
            return r->notes; };
        const auto live = bounce (true), off = bounce (false);
        std::printf ("     %d notes live, %d offline\n", (int) live.size(), (int) off.size());
        check (live.size() > 100 && sameNotes (live, off), "a faster-than-real-time bounce with snapshot, macro and preset automation plays the same notes");
    }
    {   // A project whose recording is missing keeps it
        Rig r; auto s = r.save(); auto xml = juce::AudioProcessor::getXmlFromBinary (s.getData(), (int) s.getSize()); auto* n = xml->getChildByName ("nodal");
        n->setAttribute ("recording", juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("not here.wav").getFullPathName()); n->createNewChildElement ("ChopperSession")->setAttribute ("mark", 7);
        juce::MemoryBlock e; juce::AudioProcessor::copyXmlToBinary (*xml, e); Rig q (&e); const auto t = q.save(); auto back = juce::AudioProcessor::getXmlFromBinary (t.getData(), (int) t.getSize()); auto* m = back->getChildByName ("nodal");
        check (m->getStringAttribute ("recording").endsWith ("not here.wav") && m->getChildByName ("ChopperSession") != nullptr && m->getChildByName ("ChopperSession")->getIntAttribute ("mark") == 7 && q.p.recordingStatus().contains ("Can't find"), "saving while the recording is missing doesn't lose it, and Nodal says so");
    }
    {   // Snapshots still work after a project is restored into a running plugin
        Rig r; r.set ("density", 0.6f); r.settle(); r.p.storeScene (0); r.set ("density", 0.2f); r.settle(); const auto s = r.save(); r.p.setStateInformation (s.getData(), (int) s.getSize()); r.settle();
        r.set ("snapshot", 1); r.settle(); check (std::abs (r.get ("density") - 0.6f) < 1e-3, "snapshots respond after restoring over the same preset");
    }
    {   // Snapshots land on the bar, and a bounce repeats them
        auto take = [&] (float when) {
            auto r = std::make_unique<Rig>(); r->set ("density", 0.5f); r->settle(); r->p.storeScene (0);
            r->set ("preset", 12); r->settle(); r->set ("density", 0.7f); r->set ("seed", 99); r->set ("mute_kick", 1); r->settle(); r->p.storeScene (1);
            r->set ("snapshot", 1); r->settle(); r->set ("changeAt", when); r->play (6); r->set ("snapshot", 2); r->play (34); return r; };
        const auto a = take (0), again = take (0), late = take (1);
        check (sameNotes (a->notes, again->notes), "the same performance gives the same notes twice");
        double lastKick = 0, lateKick = 0; for (auto& n : a->notes) if (n.note == 36) lastKick = n.beat; for (auto& n : late->notes) if (n.note == 36) lateKick = n.beat;
        check (lastKick > 6 && lastKick < 8 && a->get ("preset") == 12 && std::abs (a->get ("density") - 0.7f) < 1e-3 && a->get ("mute_kick") > 0.5f, "a snapshot lands on the next bar and the knobs follow");
        check (lateKick >= 12 && late->get ("preset") == 0, "On the next phrase, it waits for bar 17");
    }
    {   // Preset changes on the phrase keep the old preset's settings until they land
        Rig r; r.set ("density", 0.6f); r.set ("phraseLength", 1); r.set ("changeAt", 1); r.settle(); r.play (4); r.set ("preset", 5); r.play (4);
        check (r.p.snapshot().preset == 0 && std::abs (r.get ("density") - 0.6f) < 1e-3, "a preset waiting for the phrase changes nothing yet");
        r.play (28);
        check (r.p.snapshot().preset == 5 && r.get ("density") < 1e-3, "then lands, starting bare at Density 0 as presets do");
    }
    {   // Undo
        Rig r; r.set ("preset", 9); Rig::wait (400); r.settle(); r.set ("density", 0.7f); Rig::wait (400); r.settle();
        r.p.post ([] (nodal::Player& pl) { pl.setStepMod (0, 0, 1); }); r.p.markEdit ("Mute step"); r.settle(); Rig::wait (400);
        check (r.p.undoText() == "Undo Mute step", "undo names what it will undo");
        r.p.undo(); r.settle(); const auto s = r.p.snapshot();
        check (s.stepMods[0].empty() || s.stepMods[0][0] == 0, "undo puts a step back"); check (std::abs (r.get ("density") - 0.7f) < 1e-3, "and leaves the knobs from before it");
        r.p.undo(); r.settle(); check (r.get ("density") < 1e-3 && r.get ("preset") == 9, "undo again puts the knob back");
        r.p.undo(); r.settle(); check (r.get ("preset") == 0, "and then the preset");
        r.p.redo(); r.settle(); r.p.redo(); r.settle(); check (r.get ("preset") == 9 && std::abs (r.get ("density") - 0.7f) < 1e-3, "redo brings both back, macros included");
    }
    {   // MIDI: routes, the switches, and the clip you drag out
        Rig r; r.set ("preset", 9); r.settle(); r.set ("density", 0.6f); r.settle(); r.play (24); r.stop();
        const auto f = r.p.makeClip (4); juce::MidiFile mf; juce::FileInputStream in (f); const bool read = f.existsAsFile() && mf.readFrom (in);
        std::vector<std::pair<double, int>> clip, heard;
        if (read) for (int t = 0; t < mf.getNumTracks(); ++t) for (auto* e : *mf.getTrack (t)) if (e->message.isNoteOn()) clip.push_back ({ e->message.getTimeStamp() / mf.getTimeFormat(), e->message.getNoteNumber() });
        for (auto& n : r.notes) heard.push_back ({ n.beat, n.note });
        int found = 0; double base = 4;   // bars 2-5 of six
        for (; base <= 8; base += 4) { found = 0; for (auto& c : clip) for (auto& h : heard) if (h.second == c.second && std::abs (h.first - base - c.first) < 0.03) { ++found; break; } if (found == (int) clip.size()) break; }
        int inside = 0; for (auto& h : heard) inside += h.first >= base - 0.02 && h.first < base + 16 - 0.02;
        std::printf ("     clip %d notes, %d matched, %d heard in those bars\n", (int) clip.size(), found, inside);
        check (clip.size() > 20 && found == (int) clip.size() && std::abs (inside - (int) clip.size()) <= 1, "the dragged clip holds the notes that were heard, where they were heard");
        auto routes = r.p.routes(); routes[0].note = 60; routes[0].channel = 3; r.p.setRoutes (routes); const auto project = r.save();
        Rig q (&project); q.play (8); bool moved = false, old = false; for (auto& n : q.notes) { moved |= n.note == 60 && n.ch == 3; old |= n.note == 36; }
        check (moved && ! old, "a changed route is used, and saved with the project");
        q.set ("internal", 0); q.play (4); q.peak = 0; q.notes.clear(); q.play (8); check (q.peak < 1e-4f && ! q.notes.empty(), "with internal sounds off, only MIDI plays");
        q.set ("internal", 1); q.set ("midiOut", 0); q.play (1); q.notes.clear(); q.peak = 0; q.play (8); check (q.peak > 0.01f && q.notes.empty(), "with MIDI out off, only sound plays");
    }
    {   // MIDI learn
        Rig r; r.p.learn->learn ("density", selecta::MidiLearn::Mode::Knob);
        auto cc = [&] (int v) { r.m.clear(); r.m.addEvent (juce::MidiMessage::controllerEvent (1, 20, v), 0); r.p.processBlock (r.b, r.m); Rig::wait (40); };
        cc (0); cc (0); cc (64); cc (127); check (r.get ("density") > 0.98f, "a learned knob moves a macro");
    }
    {   // The duck output carries the kick while the kick is muted
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_VST3); auto own_d = std::make_unique<NodalProcessor>(); auto& d = *own_d; juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
        auto l = d.getBusesLayout(); for (int i = 1; i < l.outputBuses.size(); ++i) l.outputBuses.getReference (i) = juce::AudioChannelSet::disabled(); l.outputBuses.getReference (8) = juce::AudioChannelSet::stereo();
        const bool ok = d.setBusesLayout (l); Rig::Host h; d.setPlayHead (&h); d.setRateAndBufferSizeDetails (48000, 480); d.prepareToPlay (48000, 480);
        auto* mk = d.apvts.getParameter ("mute_kick"); mk->setValueNotifyingHost (1); juce::AudioBuffer<float> b (d.getTotalNumOutputChannels(), 480); juce::MidiBuffer m; h.playing = true; float peak = 0; bool kick = false;
        for (int i = 0; i < 400; ++i) { d.processBlock (b, m); h.ppq += 480 * 125.0 / 60 / 48000; peak = std::max (peak, d.getBusBuffer (b, false, 8).getMagnitude (0, 480)); for (const auto x : m) kick |= x.getMessage().isNoteOn() && x.getMessage().getNoteNumber() == 36; }
        d.setPlayHead (nullptr); check (ok && peak > 0.1f && ! kick, "the duck output still pulses with the kick muted");
    }
    {   // Club Pass, Start here and the floor meter
        Rig r; const auto picks = r.p.startPicks(); bool full = picks.size() == 8; for (auto& k : picks) full &= k.facts.hitsPerBar >= 8 && k.facts.hasKick;
        check (full, "Start here offers eight presets with a kick and at least 8 hits a bar"); for (auto& k : picks) std::printf ("     %-22s density %.0f%%  %.1f hits a bar  floor %d\n", k.facts.name.c_str(), k.density * 100, k.facts.hitsPerBar, k.facts.floorScore);
        r.p.startWith (picks[0].facts.index); r.settle(); check (r.get ("preset") == picks[0].facts.index && std::abs (r.get ("density") - picks[0].density) < 1e-3, "picking one brings its density with it");
        r.play (12); check (r.p.floorBar().serial >= 2 && r.p.floorBar().reading.hits > 0, "the floor meter reads the bars that played");
        r.set ("punch", 0.8f); r.set ("sub", 0.6f); r.set ("clubKey", 10); Rig::wait (300); for (int i = 0; i < 60 && r.p.clubBusy(); ++i) Rig::wait (50); Rig::wait (50); r.peak = 0; r.play (16);
        check (r.p.clubStatus().contains ("Hz") && r.peak > 0.05f && r.peak < 1.0f, "Club Pass runs in the background and the kit still plays without clipping"); std::printf ("     %s\n", r.p.clubStatus().toRawUTF8());
    }

    std::printf (failures ? "%d checks failed\n" : "All plugin checks pass\n", failures);
    return failures ? 1 : 0;
}
