#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"

using namespace nodal;
using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
const char* kRoleKeys[] = { "kick", "snare", "hat", "rim", "bell", "shaker", "texture" };
const int kMemLens[] = { 1, 2, 3, 4, 5, 7, 8 };
const int kFreezeLens[] = { 1, 4, 16 };
const chopper::SoundType kTemplate[] = { chopper::SoundType::LowHit, chopper::SoundType::MidHit, chopper::SoundType::HighHit, chopper::SoundType::Click,
                                         chopper::SoundType::TonalHit, chopper::SoundType::Shaker, chopper::SoundType::Texture };
float val (const APVTS& s, const char* id) { return s.getRawParameterValue (id)->load(); }
float val (const APVTS& s, const juce::String& id) { return s.getRawParameterValue (id)->load(); }
}

juce::String NodalProcessor::roleKey (int r) { return kRoleKeys[r]; }

APVTS::ParameterLayout NodalProcessor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout L;
    auto f = [&] (const char* id, const char* name, float lo, float hi, float def, float step = 0.f) { L.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, step), def)); };
    auto b = [&] (const String& id, const String& name, bool def) { L.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    const Macros M;
    f ("density", "Density", 0, 1, (float) M.density);
    f ("complexity", "Complexity", 0, 1, (float) M.complexity);
    f ("mutation", "Mutation", 0, 1, (float) M.mutation);
    f ("memory", "Memory", -1, 1, (float) M.memory);
    f ("variety", "Variety", 0, 1, (float) M.variety);
    f ("dynamics", "Dynamics", 0, 1, (float) M.dynamics);
    f ("feel", "Feel", 0, 1, (float) M.feel);
    f ("ornament", "Ornament", 0, 1, (float) M.ornament);
    f ("texture", "Texture", 0, 1, (float) M.texture);
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { "memLen", 1 }, "Memory loop", StringArray { "1 bar", "2 bars", "3 bars", "4 bars", "5 bars", "7 bars", "8 bars" }, 3));
    L.add (std::make_unique<AudioParameterInt> (ParameterID { "preset", 1 }, "Preset", 0, 51, 0));
    L.add (std::make_unique<AudioParameterInt> (ParameterID { "seed", 1 }, "Seed", 0, 999999, 1234));
    f ("tempo", "Tempo (Standalone)", 60, 180, 124, 1);
    f ("swing", "Swing", 50, 66, 54, 1);
    b ("play", "Play (internal clock)", false);
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { "rate", 1 }, "Rate (x DAW tempo)", NodalProcessor::rateNames(), 8));
    b ("freeze", "Freeze", false);
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { "freezeLen", 1 }, "Freeze length", StringArray { "1x", "4x", "16x" }, 1));
    b ("fit", "Fit to role", true);
    f ("span", "Level span", 0, 60, 24, 1);
    b ("kitRec", "Kit from recording", false);
    for (int r = 0; r < numRoles; ++r)
    {
        const String k = kRoleKeys[r], n = roleName ((Role) r);
        L.add (std::make_unique<AudioParameterFloat> (ParameterID { "tune_" + k, 1 }, n + " tune", NormalisableRange<float> (-60, 60, 0.1f), 0.f));
        L.add (std::make_unique<AudioParameterFloat> (ParameterID { "bend_" + k, 1 }, n + " bend", NormalisableRange<float> (-60, 60, 1), 0.f));
        {   NormalisableRange<float> sl (5, 4000, 1); sl.setSkewForCentre (200);
            L.add (std::make_unique<AudioParameterFloat> (ParameterID { "slope_" + k, 1 }, n + " bend slope", sl, 70.f)); }
        L.add (std::make_unique<AudioParameterFloat> (ParameterID { "drift_" + k, 1 }, n + " drift", NormalisableRange<float> (0, 12, 0.1f), 0.f));
        NormalisableRange<float> rel (0, (float) relMaxSeconds ((Role) r) * 1000, 0.1f); rel.setSkewForCentre (250);
        L.add (std::make_unique<AudioParameterFloat> (ParameterID { "rel_" + k, 1 }, n + " release (0 = natural)", rel, 0.f));
        L.add (std::make_unique<AudioParameterFloat> (ParameterID { "gain_" + k, 1 }, n + " gain", NormalisableRange<float> (-24, 12, 0.1f), 0.f));
        b ("snap_" + k, n + " snap", false);
    }
    return L;
}

NodalProcessor::NodalProcessor()
    : AudioProcessor (makeBuses()),
      apvts (*this, nullptr, "params", createLayout())
{
    formats.registerBasicFormats();
    presetList = loadPresets (std::string (BinaryData::presets_json, (size_t) BinaryData::presets_jsonSize));
    player.presets = presetList;
    player.loadPresetNow (0);
    player.onBarQueued = [this] (const PlayedBar& b)
    {
        const juce::SpinLock::ScopedLockType l (snapLock);
        // Repeats of a frozen or held loop are kept apart, so a long freeze doesn't push the bars it loops
        // out of the history
        auto& q = b.frozen ? recentFrozen : recent;
        q.push_back (b); while (q.size() > (b.frozen ? 6u : 40u)) q.pop_front();
    };
    startTimerHz (30);
}
NodalProcessor::~NodalProcessor()
{
    stopTimer();
    if (analysisThread) analysisThread->stopThread (4000);
}

// Main output: the full mix. Plus one output per role (Kick, Snare, ...) for separate tracks in the DAW. The
// Standalone has the main output only.
juce::AudioProcessor::BusesProperties NodalProcessor::makeBuses()
{
    BusesProperties b;
    b = b.withOutput ("Main", juce::AudioChannelSet::stereo(), true);
    if (juce::PluginHostType::getPluginLoadedAs() != wrapperType_Standalone)
        for (int r = 0; r < numRoles; ++r) b = b.withOutput (roleName ((Role) r), juce::AudioChannelSet::stereo(), true);
    return b;
}

bool NodalProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto& o = l.getMainOutputChannelSet();
    if (! (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono())) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i)
    {
        const auto& a = l.outputBuses.getReference (i);
        if (! (a.isDisabled() || a == juce::AudioChannelSet::stereo() || a == juce::AudioChannelSet::mono())) return false;
    }
    return true;
}

void NodalProcessor::prepareToPlay (double sr, int block)
{
    sampleRate = sr;
    player.prepare (sr, std::max (block, 512));
    for (auto& v : roleScratch) v.assign ((size_t) std::max (block, 512), 0.f);
    synthStretch.fill (0);   // the timer rebuilds the synth kit on the message thread, with any edits
    prepared = true;
}

void NodalProcessor::post (std::function<void (Player&)> fn)
{
    const std::lock_guard<std::mutex> l (cmdLock);
    commands.push_back (std::move (fn));
}

void NodalProcessor::applyParams()
{
    auto& s = apvts;
    Macros m;
    m.density = val (s, "density"); m.complexity = val (s, "complexity"); m.mutation = val (s, "mutation"); m.memory = val (s, "memory");
    if (std::abs (m.memory) < 0.08) m.memory = 0; // centre detent: locked
    m.variety = val (s, "variety"); m.dynamics = val (s, "dynamics"); m.feel = val (s, "feel"); m.ornament = val (s, "ornament"); m.texture = val (s, "texture");
    m.memLen = kMemLens[juce::jlimit (0, 6, (int) val (s, "memLen"))];
    auto& E = player.engine;
    const bool statesChange = m.mutation != applied.mutation || m.memory != applied.memory || m.memLen != applied.memLen;
    if (m.density != applied.density || m.complexity != applied.complexity || m.variety != applied.variety || m.dynamics != applied.dynamics
        || m.feel != applied.feel || m.ornament != applied.ornament || m.texture != applied.texture || statesChange)
    { E.macros = m; applied = m; player.invalidateFuture (statesChange); }

    const int seed = (int) val (s, "seed");
    if (seed != appliedSeed) { appliedSeed = seed; E.seed = seed; E.truncateStates (0); player.invalidateFuture (false); }

    const int preset = (int) val (s, "preset");
    if (preset != appliedPreset)
    {
        appliedPreset = preset;
        if (wasPlayingFlag) player.queuePreset (preset); else player.loadPresetNow (preset);
        E.macros = applied;
        presetLoadedFlag = preset;
    }
    if ((double) val (s, "swing") != E.swing && ! player.frozen()) { E.swing = val (s, "swing"); player.invalidateFuture (false); }

    const int fl = kFreezeLens[juce::jlimit (0, 2, (int) val (s, "freezeLen"))];
    if (fl != appliedFreezeLen) { appliedFreezeLen = fl; player.setFreezeLength (fl); }
    const bool fz = val (s, "freeze") > 0.5f;
    if (fz != appliedFreeze) { appliedFreeze = fz; player.setFreeze (fz); if (fz && ! player.frozen()) freezeRefused = true; }

    const bool fit = val (s, "fit") > 0.5f; const double span = val (s, "span");
    const bool rec = val (s, "kitRec") > 0.5f;
    if (fit != appliedFit || span != appliedSpan || rec != appliedRec)
    { player.fitOn = fit; player.span = span; player.useRec = rec; appliedFit = fit; appliedSpan = span; appliedRec = rec; player.spanChanged(); poolsDirty = true; }

    for (int r = 0; r < numRoles; ++r)
    {
        const juce::String k = kRoleKeys[r];
        auto& S = player.sound[(size_t) r];
        S.tune = val (s, "tune_" + k); S.bend = val (s, "bend_" + k); S.drift = val (s, "drift_" + k); S.slopeMs = val (s, "slope_" + k);
        S.relMs = val (s, "rel_" + k); S.gainDb = val (s, "gain_" + k); S.snap = val (s, "snap_" + k) > 0.5f;
    }
}

void NodalProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    {
        std::unique_lock<std::mutex> l (cmdLock, std::try_to_lock);
        if (l.owns_lock() && ! commands.empty())
        {
            auto run = std::move (commands); commands.clear(); l.unlock();
            for (auto& c : run) c (player);
            poolsDirty = true;
        }
    }
    applyParams();
    if (stepModsPending.load() && player.currentPreset() == restoredStepPreset && player.pendingPreset() < 0)
    {
        player.stepMods = restoredStepMods; stepModsPending = false; poolsDirty = true;
    }

    Player::Transport t;
    // In a DAW, Nodal always follows the DAW's transport, at the DAW's tempo times the Rate ratio. Scaling the
    // DAW's beat position (rather than counting our own) keeps it phase-locked: at 1/3 a Nodal bar lines up
    // with every third DAW bar from the start of the song. Only the Standalone has its own clock.
    bool hostPlaying = false;
    const double mult = rateMultiplier ((int) val (apvts, "rate"));
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            hostPlaying = pos->getIsPlaying();
            if (hostPlaying) { t.playing = true; t.ppq = pos->getPpqPosition().orFallback (0.0) * mult; t.bpm = pos->getBpm().orFallback (124.0) * mult; }
        }
    if (! hostPlaying)
    {
        const bool ownClock = wrapperType == wrapperType_Standalone || wrapperType == wrapperType_Undefined;   // Undefined: tests and tools
        const bool play = ownClock && val (apvts, "play") > 0.5f;
        t.bpm = val (apvts, "tempo");
        if (play && ! internalWasPlaying) internalPpq = 0;
        t.playing = play; t.ppq = internalPpq;
        if (play) internalPpq += n * t.bpm / 60.0 / sampleRate;
        internalWasPlaying = play;
    }
    wasPlayingFlag = t.playing;
    hostDriving.store (hostPlaying, std::memory_order_relaxed);
    lastBlockSize.store (n, std::memory_order_relaxed);

    auto mainBus = getBusBuffer (buffer, false, 0);
    auto* L = mainBus.getWritePointer (0);
    auto* R = mainBus.getNumChannels() > 1 ? mainBus.getWritePointer (1) : nullptr;
    // separate role outputs that the host has switched on
    for (int r = 0; r < numRoles; ++r)
    {
        const int bus = r + 1;
        const bool on = bus < getBusCount (false) && getBus (false, bus)->isEnabled() && getBus (false, bus)->getNumberOfChannels() > 0;
        if (on && (int) roleScratch[(size_t) r].size() < n) roleScratch[(size_t) r].assign ((size_t) n, 0.f);   // only if the host sends a bigger block than promised
        player.separateOut[(size_t) r] = on ? roleScratch[(size_t) r].data() : nullptr;
        if (on) std::fill (roleScratch[(size_t) r].begin(), roleScratch[(size_t) r].begin() + n, 0.f);
    }
    if (R) player.process (t, L, R, n);
    else { scratch.resize ((size_t) n); player.process (t, L, scratch.data(), n); }
    for (int r = 0; r < numRoles; ++r)
        if (player.separateOut[(size_t) r] != nullptr)
        {
            auto out = getBusBuffer (buffer, false, r + 1);
            for (int c = 0; c < out.getNumChannels(); ++c) juce::FloatVectorOperations::copy (out.getWritePointer (c), player.separateOut[(size_t) r], n);
        }

    // MIDI out: each hit as a note on channel 10 (General MIDI drums), lasting as long as the sound, up to 250 ms
    midi.clear();
    for (int k = 0; k < numNoteOffs;)
        if (noteOffs[(size_t) k].at < midiClock + n || ! t.playing)
        {
            midi.addEvent (juce::MidiMessage::noteOff (10, noteOffs[(size_t) k].note), (int) juce::jlimit<int64_t> (0, n - 1, noteOffs[(size_t) k].at - midiClock));
            noteOffs[(size_t) k] = noteOffs[(size_t) --numNoteOffs];
        }
        else ++k;
    for (int h = 0; h < player.numHitsOut; ++h)
    {
        const auto& hit = player.hitsOut[(size_t) h];
        const int note = midiNoteFor ((int) hit.role);
        for (int k = 0; k < numNoteOffs; ++k)   // the same note still held: end it first
            if (noteOffs[(size_t) k].note == note) { midi.addEvent (juce::MidiMessage::noteOff (10, note), hit.offset); noteOffs[(size_t) k] = noteOffs[(size_t) --numNoteOffs]; break; }
        midi.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) juce::jlimit (1, 127, (int) std::lround (hit.velocity * 127))), hit.offset);
        const int64_t off = midiClock + hit.offset + std::max<int64_t> (1, (int64_t) (std::min (0.25, hit.seconds) * sampleRate));
        if (numNoteOffs < (int) noteOffs.size()) noteOffs[(size_t) numNoteOffs++] = { note, off };
    }
    midiClock += n;

    const juce::SpinLock::ScopedTryLockType l (snapLock);
    if (l.isLocked())
    {
        audioSnap.ppq = t.ppq; audioSnap.playing = t.playing; audioSnap.bpm = t.bpm;
        audioSnap.hitId = player.lastHitId; audioSnap.hitSerial = player.hitSerial;
        audioSnap.preset = player.currentPreset(); audioSnap.pending = player.pendingPreset();
        audioSnap.frozen = player.frozen(); audioSnap.waiting = player.queuedPresetWaiting();
        audioSnap.origin = player.engineOrigin(); audioSnap.every = player.engine.preset().every;
        if (poolsDirty) { poolsDirty = false; fillPoolSnapshot(); }
    }
    blocksProcessed.fetch_add (1, std::memory_order_relaxed);
}

void NodalProcessor::fillPoolSnapshot()
{
    for (int r = 0; r < numRoles; ++r)
    {
        auto& P = player.pool ((Role) r);
        audioSnap.poolIds[(size_t) r].clear(); audioSnap.poolNames[(size_t) r].clear();
        for (auto& sl : P) { audioSnap.poolIds[(size_t) r].push_back (sl->id); audioSnap.poolNames[(size_t) r].push_back (sl->name); }
        if (! P.empty()) { audioSnap.mainSeconds[(size_t) r] = P[0]->nat; audioSnap.mainFitDb[(size_t) r] = P[0]->fitTargetDb; }
    }
    audioSnap.useRec = player.useRec; audioSnap.recReady = ! player.rec[0].empty();
    audioSnap.mutes = player.mutes; audioSnap.solos = player.solos; audioSnap.stepMods = player.stepMods;
    audioSnap.locks.assign (player.engine.lanes().size(), false);
    for (auto& [i, lk] : player.engine.locks) if (i < (int) audioSnap.locks.size()) audioSnap.locks[(size_t) i] = true;
}

NodalProcessor::Snapshot NodalProcessor::snapshot()
{
    const juce::SpinLock::ScopedLockType l (snapLock);
    Snapshot s = audioSnap;
    s.bars.assign (recent.begin(), recent.end());
    for (auto& b : recentFrozen) if (s.bars.empty() || b.transportBar > s.bars.front().transportBar) s.bars.push_back (b);
    std::stable_sort (s.bars.begin(), s.bars.end(), [] (const nodal::PlayedBar& a, const nodal::PlayedBar& b) { return a.transportBar < b.transportBar; });
    return s;
}

void NodalProcessor::timerCallback()
{
    if (recentDirty && recFile.existsAsFile() && session && juce::Time::getMillisecondCounter() - recentWrittenAt > 1000)
    {
        recentDirty = false; recentWrittenAt = juce::Time::getMillisecondCounter();
        touchRecent (recFile, (double) session->getResult().totalSamples / std::max (1.0, session->getResult().sampleRate));
    }

    // Is the host calling processBlock? Some hosts open the editor before audio starts, or not at all while
    // the audio engine is off. Then the editor still needs the kit to show, so fill it from here.
    const auto blocks = blocksProcessed.load (std::memory_order_relaxed);
    if (blocks != lastBlocksSeen) { lastBlocksSeen = blocks; audioSeenTicks = 0; }
    else if (++audioSeenTicks == 15 || (audioSeenTicks > 15 && poolsDirty))
    {
        const juce::SpinLock::ScopedLockType l (snapLock);
        fillPoolSnapshot(); poolsDirty = false;
    }
    // A preset was loaded on the audio thread: show its minimal start and its swing
    const int p = presetLoadedFlag.exchange (-1);
    if (p >= 0 && p < (int) presetList.size())
    {
        const Macros start;
        auto set = [this] (const char* id, float v) { if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
        set ("density", (float) start.density); set ("complexity", (float) start.complexity); set ("ornament", (float) start.ornament);
        set ("texture", (float) start.texture); set ("variety", (float) start.variety);
        if (! val (apvts, "freeze")) set ("swing", (float) presetList[(size_t) p].swing);
    }
    if (freezeRefused.exchange (false)) if (auto* prm = apvts.getParameter ("freeze")) prm->setValueNotifyingHost (0.f);

    // Synth sounds whose release runs past their natural length get a longer decay
    if (prepared)
        for (int r = 0; r < numRoles; ++r)
        {
            const juce::String k = kRoleKeys[r];
            const double ms = val (apvts, "rel_" + k), tune = val (apvts, "tune_" + k);
            const double want = ms <= 0 ? 1.0 : std::max (1.0, std::min (relMaxSeconds ((Role) r), ms / 1000) * std::pow (2.0, tune / 12) / kSynthNatural[r] * 1.05);
            if (std::abs (want - synthStretch[(size_t) r]) / synthStretch[(size_t) r] > 0.04)
            {
                synthStretch[(size_t) r] = want;
                auto fresh = makeSynthPool ((Role) r, sampleRate, want);
                const double span = val (apvts, "span");
                for (auto& sl : fresh)
                {
                    sl->raw = std::make_shared<const std::vector<float>> (sl->data);
                    sl->baseNat = sl->nat;
                    const auto e = findEdit (false, r, sl->id);
                    if (! e.isDefault()) { sl->edit = e; bakeSlice (*sl, *sl->raw, sl->baseNat, (Role) r); }
                    measureForFit (*sl, (Role) r); applySpan (*sl, (Role) r, span);
                }
                { const std::lock_guard<std::mutex> l (mtLock); mtSynth[(size_t) r] = fresh; }
                post ([r, fresh] (Player& pl) mutable {
                    auto& cur = pl.synth[(size_t) r]; Pool next;
                    for (auto& sl : cur) for (auto& f : fresh) if (f->id == sl->id) next.push_back (f);
                    if (next.size() == cur.size()) cur = std::move (next);
                    pl.spanChanged();
                });
            }
        }
}

// ---------------------------------------------------------------------------
// Recordings: analysed on a background thread with the Sample Chopper engine (one kit slot per role,
// 8 ranked alternatives each), then sliced with up to 3.5 s (Texture 10 s) of source for long releases.
namespace
{
struct Progress : chopper::ProgressSink
{
    std::atomic<float>& p; std::function<bool()> cancelled;
    Progress (std::atomic<float>& pp, std::function<bool()> c) : p (pp), cancelled (std::move (c)) {}
    void setProgress (float v, const char*) override { p = v; }
    bool shouldCancel() const override { return cancelled(); }
};
juce::String mmss (double s) { const int t = (int) std::lround (s); return juce::String (t / 60) + ":" + juce::String (t % 60).paddedLeft ('0', 2); }
}

void NodalProcessor::loadRecording (const juce::File& file, juce::ValueTree saved, bool selectKit)
{
    if (analysisThread) analysisThread->stopThread (4000);
    recProgress = 0; setStatus ("Analysing " + file.getFileName() + "...");
    struct T : juce::Thread
    {
        NodalProcessor& o; juce::File f; juce::ValueTree saved; bool selectKit;
        T (NodalProcessor& p, juce::File file, juce::ValueTree sv, bool sel) : juce::Thread ("Nodal analysis"), o (p), f (std::move (file)), saved (sv), selectKit (sel) {}
        void run() override
        {
            auto s = std::make_unique<chopper::ChopperSession>();
            s->setRoleTemplate (std::vector<chopper::SoundType> (std::begin (kTemplate), std::end (kTemplate)));
            chopper::AnalysisSettings st; st.numSlots = numRoles; st.alternativesPerSlot = kCandidates;
            Progress prog (o.recProgress, [this] { return threadShouldExit(); });
            juce::String err;
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            // Known already? (saved with the project, or analysed before and cached) Then no re-analysis.
            if (! saved.isValid()) saved = o.readCachedAnalysis (f);
            const bool known = saved.isValid() && s->fromValueTree (saved) && s->hasResult() && ! s->getResult().kit.empty();
            if (! known)
            {
                s = std::make_unique<chopper::ChopperSession>();
                s->setRoleTemplate (std::vector<chopper::SoundType> (std::begin (kTemplate), std::end (kTemplate)));
                if (! s->analyse (f, st, &prog, err)) { o.setStatus ("Couldn't analyse " + f.getFileName() + (err.isNotEmpty() ? ": " + err : juce::String())); return; }
                o.writeCachedAnalysis (f, *s);
            }
            if (threadShouldExit()) return;
            o.buildRecordingPools (*s, f);
            const auto& res = s->getResult();
            juce::String counts;
            static const char* nm[] = { "Kick", "Snare", "Hat", "Rim", "Tom/Bell", "Shaker", "Tone", "Texture" };
            for (int k = 0; k < chopper::numSoundTypes; ++k) counts << (k ? ", " : "") << nm[k] << " " << res.typeCounts[(size_t) k];
            o.setStatus (f.getFileName() + " · " + mmss ((double) res.totalSamples / res.sampleRate) + " · " + juce::String ((int) res.slices.size())
                         + (known ? juce::String (" sounds, reloaded without analysing again") : " sounds found in " + juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / 1000, 1) + " s")
                         + " · " + counts + ". Tone sounds are left out.");
            const double secs = (double) res.totalSamples / res.sampleRate;
            juce::MessageManager::callAsync ([&o = o, ss = std::shared_ptr<chopper::ChopperSession> (std::move (s)), f = f, sel = selectKit, secs]() mutable {
                o.session = ss; o.recFile = f;
                if (sel) if (auto* prm = o.apvts.getParameter ("kitRec")) prm->setValueNotifyingHost (1.f);
                o.touchRecent (f, secs);
            });
        }
    };
    analysisThread = std::make_unique<T> (*this, file, saved, selectKit);
    analysisThread->startThread();
}

void NodalProcessor::refreshSampleSet()
{
    if (! session || ! recFile.existsAsFile() || (analysisThread && analysisThread->isThreadRunning())) return;
    ++recBatch;
    for (auto& o : savedRecOrder) o.clear();
    setStatus ("Picking a fresh sample set from " + recFile.getFileName() + "...");
    struct T : juce::Thread
    {
        NodalProcessor& o; std::shared_ptr<chopper::ChopperSession> s; juce::File f;
        T (NodalProcessor& p, std::shared_ptr<chopper::ChopperSession> ss, juce::File file) : juce::Thread ("Nodal refresh"), o (p), s (std::move (ss)), f (std::move (file)) {}
        void run() override
        {
            const auto info = o.buildRecordingPools (*s, f);
            o.recentDirty = true;
            o.setStatus (f.getFileName() + juce::String::fromUTF8 (" \xc2\xb7 sample set ") + juce::String (o.recBatch + 1) + juce::String::fromUTF8 (" \xc2\xb7 ") + info);
        }
    };
    analysisThread = std::make_unique<T> (*this, session, recFile);
    analysisThread->startThread();
}

juce::String NodalProcessor::buildRecordingPools (chopper::ChopperSession& s, const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (! reader) return "couldn't open the recording";
    juce::StringArray few;
    const auto& res = s.getResult();
    const double sr = reader->sampleRate;
    std::array<Pool, numRoles> pools;
    const double span = val (apvts, "span");
    juce::AudioBuffer<float> buf;
    for (int r = 0; r < numRoles && r < (int) res.kit.size(); ++r)
    {
        const auto& slot = res.kit[(size_t) r];
        // Set 1 is the analyser's 8 best matches. Each refresh draws 8 at random from its top matches, favouring
        // better ones, and keeps them in ranked order. Ids are the ranks, so "14" is the 14th-best match.
        std::vector<int> picks;
        const int nc = (int) slot.candidates.size();
        if (recBatch == 0 || nc <= 8) for (int k = 0; k < std::min (nc, 8); ++k) picks.push_back (k);
        else
        {   // slices you have edited stay in the set
            for (int k = 0; k < nc && (int) picks.size() < 8; ++k) if (! findEdit (true, r, k + 1).isDefault()) picks.push_back (k);
            juce::Random rng ((juce::int64) recBatch * 7919 + r * 104729 + 17);
            std::vector<std::pair<double, int>> keyed;
            for (int k = 0; k < nc; ++k) keyed.push_back ({ std::pow (rng.nextDouble(), 1.0 / (1.0 + (nc - k) * 2.0 / nc)), k });   // weighted draw
            std::sort (keyed.begin(), keyed.end(), [] (auto& a, auto& b) { return a.first > b.first; });
            for (auto& kv : keyed)
                if ((int) picks.size() < 8 && std::find (picks.begin(), picks.end(), kv.second) == picks.end()) picks.push_back (kv.second);
            std::sort (picks.begin(), picks.end());
        }
        if (nc <= 8 && recBatch > 0) few.add (juce::String (roleName ((Role) r)) + " " + juce::String (nc));
        for (int pick : picks)
        {
            const int idx = slot.candidates[(size_t) pick];
            auto csl = res.slices[(size_t) idx];
            chopper::Engine::trimTail (csl, sr);
            const auto e = findEdit (true, r, pick + 1);
            const int64_t start = juce::jlimit<int64_t> (0, reader->lengthInSamples - 1, csl.startSample + (int64_t) std::llround (e.shift * sr));
            const int len = (int) std::min<int64_t> ((int64_t) (relMaxSeconds ((Role) r) * sr), reader->lengthInSamples - start);
            if (len <= 16) continue;
            buf.setSize ((int) reader->numChannels, len, false, false, true);
            reader->read (&buf, 0, len, start, true, true);
            std::vector<float> mono ((size_t) len, 0.f);
            for (int c = 0; c < buf.getNumChannels(); ++c) { auto* d = buf.getReadPointer (c); for (int i = 0; i < len; ++i) mono[(size_t) i] += d[i] / (float) buf.getNumChannels(); }
            auto sl = std::make_shared<Slice>();
            sl->id = pick + 1; sl->sampleRate = sr; sl->edit = e;
            sl->srcStartSec = (double) csl.startSample / sr;
            sl->baseNat = std::min ((double) csl.lengthSamples(), (double) len) / sr;
            bakeSlice (*sl, mono, sl->baseNat, (Role) r);
            sl->f0 = csl.features.pitchStrength >= 0.35f ? csl.features.pitchHz : 0;
            sl->name = (mmss ((double) start / sr) + " · " + juce::String ((int) std::lround (sl->nat * 1000)) + " ms").toStdString();
            measureForFit (*sl, (Role) r); applySpan (*sl, (Role) r, span);
            pools[(size_t) r].push_back (sl);
        }
        reorder (pools[(size_t) r], savedRecOrder[(size_t) r]);
    }
    { const std::lock_guard<std::mutex> l (mtLock); mtRec = pools; }
    post ([pools] (Player& pl) mutable { pl.rec = std::move (pools); pl.spanChanged(); });
    return few.isEmpty() ? juce::String ("every role has fresh picks")
                         : "these roles have 8 or fewer matches, so they keep the same sounds: " + few.joinIntoString (", ");
}

SliceEdit NodalProcessor::findEdit (bool rec, int role, int id)
{
    const std::lock_guard<std::mutex> l (mtLock);
    auto it = sliceEdits.find (editKey (rec, role, id));
    return it != sliceEdits.end() ? it->second : SliceEdit();
}
SlicePtr NodalProcessor::findMt (bool rec, int role, int id)
{
    const std::lock_guard<std::mutex> l (mtLock);
    for (auto& sl : (rec ? mtRec : mtSynth)[(size_t) role]) if (sl->id == id) return sl;
    return nullptr;
}

bool NodalProcessor::openSliceEditor (int role, int id, bool rec)
{
    auto base = findMt (rec, role, id);
    if (! base) return false;
    SliceEditorView v;
    v.open = true; v.rec = rec; v.role = role; v.id = id; v.edit = base->edit; v.natSec = base->baseNat;
    v.name = juce::String::fromUTF8 (base->name.c_str());
    if (rec)
    {
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (recFile));
        if (! reader) return false;
        v.sr = reader->sampleRate;
        v.analyserStartSec = base->srcStartSec;
        const auto from = (int64_t) std::max (0.0, (base->srcStartSec - 8) * v.sr);
        const auto to = std::min<int64_t> (reader->lengthInSamples, (int64_t) ((base->srcStartSec + 8 + relMaxSeconds ((Role) role)) * v.sr));
        const int len = (int) std::max<int64_t> (0, to - from);
        juce::AudioBuffer<float> buf ((int) reader->numChannels, len);
        reader->read (&buf, 0, len, from, true, true);
        v.context.assign ((size_t) len, 0.f);
        for (int c = 0; c < buf.getNumChannels(); ++c) { auto* d = buf.getReadPointer (c); for (int i = 0; i < len; ++i) v.context[(size_t) i] += d[i] / (float) buf.getNumChannels(); }
        v.contextStartSec = (double) from / v.sr;
        if (session)
            for (auto& sl : session->getResult().slices)
                if (sl.startSample >= from && sl.startSample < to) v.hitsSec.push_back ((double) sl.startSample / v.sr);
        std::sort (v.hitsSec.begin(), v.hitsSec.end());
    }
    else
    {
        if (! base->raw) return false;
        v.sr = base->sampleRate; v.context = *base->raw; v.contextStartSec = 0; v.analyserStartSec = 0;
    }
    sliceEd = std::move (v);
    return true;
}

void NodalProcessor::setSliceEdit (const SliceEdit& e, bool audition)
{
    auto& v = sliceEd;
    if (! v.open) return;
    auto base = findMt (v.rec, v.role, v.id);
    if (! base) return;
    v.edit = e;
    if (! v.rec) v.edit.shift = 0;
    const double maxShift = v.contextEndSec() - 0.02 - v.analyserStartSec, minShift = v.contextStartSec - v.analyserStartSec;
    v.edit.shift = juce::jlimit (minShift, std::max (minShift, maxShift), v.edit.shift);
    const auto from = (size_t) std::max<int64_t> (0, (int64_t) std::llround ((v.startSec() - v.contextStartSec) * v.sr));
    std::vector<float> src (v.context.begin() + (std::ptrdiff_t) std::min (from, v.context.size()), v.context.end());
    if (src.size() < 16) return;
    auto sl = std::make_shared<Slice> (*base);
    sl->edit = v.edit;
    bakeSlice (*sl, src, v.natSec, (Role) v.role);
    measureForFit (*sl, (Role) v.role); applySpan (*sl, (Role) v.role, val (apvts, "span"));
    if (v.rec) sl->name = (mmss (v.startSec()) + " · " + juce::String ((int) std::lround (sl->nat * 1000)) + " ms").toStdString();
    {
        const std::lock_guard<std::mutex> l (mtLock);
        auto& P = (v.rec ? mtRec : mtSynth)[(size_t) v.role];
        for (auto& x : P) if (x->id == v.id) x = sl;
        if (v.edit.isDefault()) sliceEdits.erase (editKey (v.rec, v.role, v.id)); else sliceEdits[editKey (v.rec, v.role, v.id)] = v.edit;
    }
    if (v.rec) recentDirty = true;
    const int role = v.role, id = v.id; const bool rec = v.rec;
    post ([sl, role, id, rec, audition] (Player& pl) {
        auto& P = (rec ? pl.rec : pl.synth)[(size_t) role];
        for (size_t i = 0; i < P.size(); ++i)
            if (P[i]->id == id) { P[i] = sl; pl.spanChanged(); if (audition && pl.useRec == rec) pl.audition ((Role) role, (int) i); break; }
    });
}

void NodalProcessor::auditionSlice (int role, int id)
{
    post ([role, id] (Player& pl) { auto& P = pl.pool ((Role) role); for (size_t i = 0; i < P.size(); ++i) if (P[i]->id == id) { pl.audition ((Role) role, (int) i); break; } });
}

void NodalProcessor::makeMain (int role, int id)
{
    post ([role, id] (Player& pl) {
        auto& P = pl.pool ((Role) role);
        for (size_t i = 1; i < P.size(); ++i)
            if (P[i]->id == id) { auto sl = P[i]; P.erase (P.begin() + (std::ptrdiff_t) i); P.insert (P.begin(), sl); pl.spanChanged(); pl.audition ((Role) role, 0); break; }
    });
}

void NodalProcessor::reorder (Pool& p, const std::vector<int>& ids)
{
    if (ids.empty()) return;
    Pool out;
    for (int id : ids) for (auto& s : p) if (s->id == id) out.push_back (s);
    for (auto& s : p) if (std::find (out.begin(), out.end(), s) == out.end()) out.push_back (s);
    p = std::move (out);
}

// ---------------------------------------------------------------------------
juce::AudioProcessorEditor* NodalProcessor::createEditor() { return new NodalEditor (*this); }

void NodalProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    juce::ValueTree extra ("nodal");
    extra.setProperty ("uiScale", uiScale, nullptr);
    extra.setProperty ("uiTab", uiTab, nullptr);
    extra.setProperty ("recording", recFile.getFullPathName(), nullptr);
    extra.setProperty ("recBatch", recBatch, nullptr);
    {   // step changes on the grid, for the preset they were made on
        const auto ss = snapshot();
        juce::ValueTree st ("steps"); st.setProperty ("preset", ss.preset, nullptr);
        for (size_t i = 0; i < ss.stepMods.size(); ++i)
        {
            juce::String row; for (auto m : ss.stepMods[i]) row << (int) m;
            st.setProperty (juce::Identifier ("l" + juce::String ((int) i)), row, nullptr);
        }
        extra.appendChild (st, nullptr);
    }
    { const std::lock_guard<std::mutex> l (mtLock); extra.appendChild (editsToTree (sliceEdits, false), nullptr); }
    const auto snap = snapshot();
    for (int r = 0; r < numRoles; ++r)
    {
        juce::StringArray ids; for (int id : snap.poolIds[(size_t) r]) ids.add (juce::String (id));
        extra.setProperty (juce::Identifier ("order_" + roleKey (r)), ids.joinIntoString (","), nullptr);
    }
    extra.setProperty ("orderIsRec", snap.useRec, nullptr);
    if (session) extra.addChild (session->toValueTree(), -1, nullptr);
    state.appendChild (extra, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void NodalProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (! xml) return;
    auto state = juce::ValueTree::fromXml (*xml);
    auto extra = state.getChildWithName ("nodal");
    if (extra.isValid()) { uiScale = (float) extra.getProperty ("uiScale", uiScale); uiTab = (int) extra.getProperty ("uiTab", uiTab); recBatch = (int) extra.getProperty ("recBatch", 0); }
    if (extra.isValid()) state.removeChild (extra, nullptr);
    apvts.replaceState (state);
    if (! extra.isValid()) return;
    {
        const std::lock_guard<std::mutex> l (mtLock);
        sliceEdits.clear();
        editsFromTree (extra.getChildWithName ("edits"), sliceEdits);
    }
    synthStretch.fill (0);   // rebuild the synth kit with the restored edits
    if (auto st = extra.getChildWithName ("steps"); st.isValid())
    {
        std::vector<std::vector<uint8_t>> mods;
        for (int i = 0; i < 32; ++i)
        {
            const auto row = st.getProperty (juce::Identifier ("l" + juce::String (i))).toString();
            if (row.isEmpty() && i >= (int) mods.size() + 8) break;
            std::vector<uint8_t> v; for (auto ch : row) v.push_back ((uint8_t) juce::jlimit (0, 3, (int) (ch - '0')));
            mods.push_back (v);
        }
        restoredStepMods = mods; restoredStepPreset = st["preset"]; stepModsPending = true;
    }
    const bool orderIsRec = extra["orderIsRec"];
    for (int r = 0; r < numRoles; ++r)
    {
        std::vector<int> ids;
        for (auto& t : juce::StringArray::fromTokens (extra[juce::Identifier ("order_" + roleKey (r))].toString(), ",", "")) if (t.isNotEmpty()) ids.push_back (t.getIntValue());
        (orderIsRec ? savedRecOrder : savedSynthOrder)[(size_t) r] = ids;
    }
    post ([o = savedSynthOrder] (Player& pl) { for (int r = 0; r < numRoles; ++r) reorder (pl.synth[(size_t) r], o[(size_t) r]); pl.spanChanged(); });
    const juce::File f (extra["recording"].toString());
    if (f.existsAsFile()) loadRecording (f, extra.getChildWithName ("ChopperSession").createCopy(), false);   // the recording must stay where it is
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NodalProcessor(); }

int NodalProcessor::midiNoteFor (int role)
{
    // General MIDI drums: kick C1, snare D1, closed hat F#1, side stick C#1, low-mid tom B1, shaker, crash
    static const int notes[] = { 36, 38, 42, 37, 47, 82, 49 };
    return notes[juce::jlimit (0, nodal::numRoles - 1, role)];
}

juce::StringArray NodalProcessor::rateNames()
{
    return { "9/1", "8/1", "7/1", "6/1", "5/1", "4/1", "3/1", "2/1", "1/1", "1/2", "1/3", "1/4", "1/5", "1/6", "1/7", "1/8", "1/9" };
}
double NodalProcessor::rateMultiplier (int index)
{
    index = juce::jlimit (0, 16, index);
    return index <= 8 ? (double) (9 - index) : 1.0 / (index - 7);   // 9/1 ... 1/1 ... 1/9
}

juce::String NodalProcessor::audioInfo() const
{
    const juce::PluginHostType host;
    juce::String name = host.getHostDescription();
    if (name == "Unknown") name = juce::AudioProcessor::getWrapperTypeDescription (wrapperType);
    const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    return name + dot + juce::String (sampleRate / 1000.0, 1) + " kHz" + dot + "block " + juce::String (lastBlockSize.load())
         + dot + juce::String ((juce::int64) blocksProcessed.load()) + " blocks";
}

// ---------------------------------------------------------------------------
// Recent recordings. Each analysis is cached (gzipped) by file path, size and date, so loading a recording
// again is instant. The list also keeps each recording's sample set and slice edits, updated as you work,
// so after a crash, Recent brings back the same kit even if the project was never saved.
juce::File NodalProcessor::cacheDir()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Omnico Audio").getChildFile ("Nodal Selecta");
    d.createDirectory();
    return d;
}
juce::String NodalProcessor::cacheKey (const juce::File& f)
{
    return juce::String::toHexString ((f.getFullPathName() + "|" + juce::String (f.getSize()) + "|" + juce::String (f.getLastModificationTime().toMilliseconds())).hashCode64());
}
juce::ValueTree NodalProcessor::readCachedAnalysis (const juce::File& f)
{
    const auto file = cacheDir().getChildFile ("analyses").getChildFile (cacheKey (f) + ".nodal");
    if (! file.existsAsFile()) return {};
    juce::FileInputStream in (file);
    if (! in.openedOk()) return {};
    juce::GZIPDecompressorInputStream gz (in);
    auto t = juce::ValueTree::readFromStream (gz);
    return t.hasType ("ChopperSession") ? t : juce::ValueTree();
}
void NodalProcessor::writeCachedAnalysis (const juce::File& f, const chopper::ChopperSession& s)
{
    auto dir = cacheDir().getChildFile ("analyses"); dir.createDirectory();
    const auto file = dir.getChildFile (cacheKey (f) + ".nodal");
    juce::TemporaryFile tmp (file);
    {
        juce::FileOutputStream out (tmp.getFile());
        if (! out.openedOk()) return;
        juce::GZIPCompressorOutputStream gz (out, 6);
        s.toValueTree().writeToStream (gz);
    }
    tmp.overwriteTargetFileWithTemporary();
    // keep the cache small: the newest 24 analyses
    auto all = dir.findChildFiles (juce::File::findFiles, false, "*.nodal");
    std::sort (all.begin(), all.end(), [] (const juce::File& a, const juce::File& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
    for (int i = 24; i < all.size(); ++i) all.getReference (i).deleteFile();
}

juce::ValueTree NodalProcessor::editsToTree (const std::map<std::string, nodal::SliceEdit>& m, bool recOnly)
{
    juce::ValueTree eds ("edits");
    for (auto& [k, e] : m)
    {
        if (recOnly && k.rfind ("rec_", 0) != 0) continue;
        juce::ValueTree t ("e");
        t.setProperty ("key", juce::String (k), nullptr); t.setProperty ("shift", e.shift, nullptr);
        t.setProperty ("a", e.attackMs, nullptr); t.setProperty ("h", e.holdMs, nullptr); t.setProperty ("d", e.decayMs, nullptr); t.setProperty ("s", e.sustain, nullptr);
        t.setProperty ("rev", e.reverse, nullptr); t.setProperty ("trim", e.trimDb, nullptr);
        t.setProperty ("ft", e.filter, nullptr); t.setProperty ("ff", e.freq, nullptr); t.setProperty ("fq", e.q, nullptr); t.setProperty ("fg", e.filterDb, nullptr);
        eds.appendChild (t, nullptr);
    }
    return eds;
}
void NodalProcessor::editsFromTree (const juce::ValueTree& eds, std::map<std::string, nodal::SliceEdit>& m)
{
    for (auto t : eds)
    {
        nodal::SliceEdit e;
        e.shift = t["shift"]; e.attackMs = t["a"]; e.holdMs = t["h"]; e.decayMs = t["d"]; e.sustain = t.getProperty ("s", 1.0);
        e.reverse = t["rev"]; e.trimDb = t["trim"]; e.filter = t["ft"]; e.freq = t.getProperty ("ff", 1000.0); e.q = t.getProperty ("fq", 0.707); e.filterDb = t["fg"];
        m[t["key"].toString().toStdString()] = e;
    }
}

void NodalProcessor::touchRecent (const juce::File& f, double seconds)
{
    const std::lock_guard<std::mutex> cl (cacheLock);
    const auto listFile = cacheDir().getChildFile ("recent.xml");
    juce::ValueTree list ("recent");
    if (auto xml = juce::XmlDocument::parse (listFile)) list = juce::ValueTree::fromXml (*xml);
    for (int i = list.getNumChildren(); --i >= 0;) if (list.getChild (i)["path"].toString() == f.getFullPathName()) list.removeChild (i, nullptr);
    juce::ValueTree r ("r");
    r.setProperty ("path", f.getFullPathName(), nullptr);
    r.setProperty ("seconds", seconds, nullptr);
    r.setProperty ("used", juce::Time::getCurrentTime().toMilliseconds(), nullptr);
    r.setProperty ("batch", recBatch, nullptr);
    { const std::lock_guard<std::mutex> l (mtLock); r.appendChild (editsToTree (sliceEdits, true), nullptr); }
    list.addChild (r, 0, nullptr);
    while (list.getNumChildren() > 12) list.removeChild (list.getNumChildren() - 1, nullptr);
    if (auto xml = list.createXml()) xml->writeTo (listFile);
}

std::vector<NodalProcessor::RecentEntry> NodalProcessor::recentRecordings()
{
    const std::lock_guard<std::mutex> cl (cacheLock);
    std::vector<RecentEntry> out;
    if (auto xml = juce::XmlDocument::parse (cacheDir().getChildFile ("recent.xml")))
        for (auto r : juce::ValueTree::fromXml (*xml))
        {
            RecentEntry e; e.file = juce::File (r["path"].toString()); e.seconds = r["seconds"];
            e.used = juce::Time ((juce::int64) r["used"]); e.batch = r["batch"]; e.edits = r.getChildWithName ("edits").getNumChildren();
            out.push_back (e);
        }
    return out;
}

void NodalProcessor::loadRecent (const juce::File& f)
{
    juce::ValueTree entry;
    {
        const std::lock_guard<std::mutex> cl (cacheLock);
        if (auto xml = juce::XmlDocument::parse (cacheDir().getChildFile ("recent.xml")))
            for (auto r : juce::ValueTree::fromXml (*xml)) if (r["path"].toString() == f.getFullPathName()) entry = r.createCopy();
    }
    recBatch = entry.isValid() ? (int) entry["batch"] : 0;
    for (auto& o : savedRecOrder) o.clear();
    {
        const std::lock_guard<std::mutex> l (mtLock);
        for (auto it = sliceEdits.begin(); it != sliceEdits.end();) it = it->first.rfind ("rec_", 0) == 0 ? sliceEdits.erase (it) : std::next (it);
        if (entry.isValid()) editsFromTree (entry.getChildWithName ("edits"), sliceEdits);
    }
    if (sliceEd.rec) sliceEd.open = false;
    loadRecording (f);
}

void NodalProcessor::clearRecent()
{
    const std::lock_guard<std::mutex> cl (cacheLock);
    cacheDir().getChildFile ("recent.xml").deleteFile();
}
