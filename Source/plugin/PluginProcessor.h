#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Player.h"
#include "Club.h"
#include "selecta/FirstSession.h"
#include "selecta/FloorMeter.h"
#include "selecta/LiveState.h"
#include "selecta_juce/HostKit.h"
#include "juce/ChopperSession.h"
#include <functional>
#include <mutex>
#include <map>
#include <set>

/** Nodal Selecta: the stochastic minimal drum sequencer as a plugin.
    The Player runs on the audio thread. The editor never touches it directly: it sends commands, which run
    at the start of the next block, and reads scheduled bars from a small snapshot ring. */
class NodalProcessor : public juce::AudioProcessor, private juce::Timer, private juce::AudioProcessorListener
{
public:
    NodalProcessor();
    ~NodalProcessor() override;

    // ---- AudioProcessor ----
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    float uiScale = 0.f;   // editor window scale, saved with the session (0 = fit the screen)
    int uiTab = 0;         // editor tab: 0 macros, 1 kit, 2 start here, 3 perform
    bool audioRunning() const { return audioSeenTicks < 20; }
    bool hostIsDriving() const { return hostDriving.load (std::memory_order_relaxed); }   // a playing DAW is driving Nodal
    static juce::StringArray rateNames();                           // "9/1" ... "1/1" ... "1/9"
    static double rateMultiplier (int index);                       // 9 ... 1 ... 1/9
    /** A recording chosen by the user (drop or Load). If it was used before, it comes back with its sample set
        and edits, without re-analysing. */
    void loadNewRecording (const juce::File& f) { loadRecent (f); }
    void refreshSampleSet();                                        // pick another 8 per role from the same recording
    bool canRefreshSamples() const { return session != nullptr; }
    juce::File currentRecording() const { return recFile; }
    static constexpr int kCandidates = 32;                          // matches the analyser ranks per role
    juce::String audioInfo() const;                                 // host, sample rate, block size, blocks so far
    bool acceptsMidi() const override { return true; }   // instruments need a MIDI input for Live and others to list them; notes are ignored for now
    bool producesMidi() const override { return true; }    // every hit also goes out as a MIDI note (GM drum map), to record or drive other instruments
    static int midiNoteFor (int role);                              // the note each role has always sent; now the default route
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- shared with the editor ----
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::String roleKey (int role);                       // "kick", "snare", ...
    const std::vector<nodal::Preset>& presets() const { return presetList; }

    /** Runs `fn` on the audio thread at the start of the next block (or right away if audio isn't running). */
    void post (std::function<void (nodal::Player&)> fn);

    // ---- a scene: everything one of the 8 snapshots brings back ----
    struct Scene
    {
        bool filled = false;
        int preset = 0, seed = 1234, salt = 0, memLen = 3;
        std::array<float, 9> macros {};                            // in the order of kMacroIds
        float swing = 54;
        uint8_t mutes = 0;                                         // roles 0-6, and 7 = all but the kick
        std::array<float, nodal::numRoles> gain {};
    };
    using Scenes = std::array<Scene, 8>;
    void storeScene (int slot);
    const Scenes& scenes() const { return sceneBank; }
    /** Brings a scene in as a snapshot would: at the next bar or phrase while playing, at once when stopped. */
    void playScene (const Scene&);
    juce::String morphTargetText() const;                          // what the morph and Hold go to, or how to set it up

    // ---- changes made while playing that aren't parameters. Saved with the project, and undoable. ----
    struct LiveEdits
    {
        int preset = 0, salt = 0; int64_t origin = 0;
        std::vector<std::vector<uint8_t>> stepMods;
        std::vector<bool> mutes, solos;
        std::map<int, nodal::LockState> locks;
        std::vector<nodal::Override> overrides;                    // Commit
        std::vector<nodal::Forced> forced;                         // Remix
    };

    // ---- undo (message thread) ----
    struct EditState { std::vector<float> values; std::shared_ptr<const LiveEdits> live; };
    void markEdit (const juce::String& what);                      // call after a change that isn't a parameter gesture
    void undo();
    void redo();
    juce::String undoText() const { return history ? juce::String (history->undoText()) : juce::String(); }
    juce::String redoText() const { return history ? juce::String (history->redoText()) : juce::String(); }
    bool canUndo() const { return history && history->canUndo(); }
    bool canRedo() const { return history && history->canRedo(); }

    // ---- MIDI: routes per role, drag-out, controller learn ----
    using Routes = std::array<selecta::LaneRoute, selecta::kMaxLanes>;
    static Routes defaultRoutes();                                 // the notes Nodal has always sent
    static const std::array<selecta::Role, nodal::numRoles>& sharedRoles();
    const Routes& routes() const { return routing; }
    void setRoutes (const Routes&);
    juce::File makeClip (int bars);                                // the last bars as played, as a MIDI file (invalid if nothing played)
    std::unique_ptr<selecta::host::LearnBridge> learn;
    static juce::StringArray learnable();

    // ---- floor meter ----
    struct FloorBar { selecta::FloorReading reading; int bar = 0, bars = 16; uint32_t serial = 0; };
    FloorBar floorBar() const { const juce::SpinLock::ScopedLockType l (snapLock); return floor; }

    // ---- start here ----
    struct StartPick { selecta::PresetFacts facts; float density = 0; };
    const std::vector<StartPick>& startPicks();                    // each preset at the lowest density where it already grooves
    void startWith (int preset);

    // ---- club pass ----
    nodal::Club clubSettings() const;
    juce::String clubStatus() const { const std::lock_guard<std::mutex> l (statusLock); return clubText; }
    bool clubBusy() const { return clubThread != nullptr && clubThread->isThreadRunning(); }

    struct Snapshot
    {
        std::vector<nodal::PlayedBar> bars;       // recent scheduled bars, oldest first
        double ppq = 0; bool playing = false; double bpm = 124;
        int preset = 0, pending = -1; bool frozen = false, waiting = false;
        int64_t origin = 0; int every = 4;
        std::array<std::vector<int>, nodal::numRoles> poolIds;     // slice ids in rank order (main first)
        std::array<std::vector<std::string>, nodal::numRoles> poolNames;
        std::array<double, nodal::numRoles> mainSeconds {}, mainRate {}, mainFitDb {};
        bool recReady = false, useRec = false;
        std::vector<bool> mutes, solos, locks;
        std::array<int, nodal::numRoles> hitId {}; std::array<uint32_t, nodal::numRoles> hitSerial {};
        std::vector<std::vector<uint8_t>> stepMods;
        std::shared_ptr<const LiveEdits> live;
        int toMutation = 1; bool sceneWaiting = false; int barsToChange = 0;
    };
    Snapshot snapshot();

    // ---- sample editor (message thread only) ----
    struct SliceEditorView
    {
        bool open = false, rec = false; int role = -1, id = -1;
        std::vector<float> context; double contextStartSec = 0, sr = 44100;   // audio around the slice (recordings: +-8 s)
        double analyserStartSec = 0, natSec = 0;  // where the analyser put it, and its unedited length
        nodal::SliceEdit edit;
        std::vector<double> hitsSec;              // starts of the analyser's sounds inside the context
        juce::String name;
        double contextEndSec() const { return contextStartSec + context.size() / sr; }
        double startSec() const { return analyserStartSec + edit.shift; }
    };
    bool openSliceEditor (int role, int id, bool rec);
    void closeSliceEditor() { sliceEd.open = false; }
    const SliceEditorView& sliceEditor() const { return sliceEd; }
    void setSliceEdit (const nodal::SliceEdit& e, bool audition);   // rebuilds the slice and swaps it in
    void auditionSlice (int role, int id);
    void makeMain (int role, int id);

    // ---- recordings ----
    /** Analyses on a background thread, unless the analysis is already known: saved with the project
        (`saved`), or in the cache of recent recordings. `selectKit` switches the kit to From recording. */
    void loadRecording (const juce::File& file, juce::ValueTree saved = {}, bool selectKit = true);

    // ---- recent recordings: kept outside the project, so a crash before saving loses nothing ----
    struct RecentEntry { juce::File file; double seconds = 0; juce::Time used; int batch = 0; int edits = 0; };
    std::vector<RecentEntry> recentRecordings();
    void loadRecent (const juce::File& f);                          // same kit, sample set and edits as last time
    void clearRecent();
    juce::String recordingStatus() const { const std::lock_guard<std::mutex> l (statusLock); return recStatus; }
    float recordingProgress() const { return recProgress.load(); }

private:
    std::vector<nodal::Preset> presetList;
    nodal::Player player;
    double sampleRate = 44100;
    bool prepared = false;

    std::mutex cmdLock;
    std::vector<std::function<void (nodal::Player&)>> commands;
    juce::SpinLock snapLock;
    std::deque<nodal::PlayedBar> recent, recentFrozen;   // played bars, and the latest repeats of a freeze or hold
    void fillPoolSnapshot();                                       // call with snapLock held
    // Live edits from a project or an undo wait here until the player has loaded their preset
    selecta::LiveState<std::shared_ptr<const LiveEdits>> liveIn;
    std::shared_ptr<const LiveEdits> liveWaiting, liveSeen;        // audio thread
    static juce::ValueTree liveToTree (const LiveEdits&);
    static std::shared_ptr<const LiveEdits> liveFromTree (const juce::ValueTree&);

    // Scenes. Landing happens on the audio thread, exactly on its bar, so a bounce repeats it. The knobs follow on the
    // message thread; until they have, the audio thread plays from `held` instead of the parameters.
    Scenes sceneBank; selecta::LiveState<Scenes> liveScenes; const Scenes* scenesNow = nullptr;
    Scene readScene (int salt) const;
    static nodal::Macros macrosOf (const Scene&);
    void requestScene (const Scene&);
    void landScene (const Scene&, int64_t bar, bool playing);
    void updateMorphTarget();
    Scene waitingScene, held; bool sceneWaiting = false; int64_t sceneDue = 0; int askedSnapshot = -1, morphTo = -1;
    std::atomic<uint32_t> syncAsked { 0 }, syncDone { 0 };
    Scene atLanding;                                               // what the parameters said then: one that moves since is the user or the DAW
    static Scene follow (const Scene& held, const Scene& then, const Scene& now);
    void land (const Scene&);
    std::atomic<int> keepSnapshot { -1 };                          // a snapshot number restored with a project: already in the knobs
    std::atomic<int> keepPreset { -1 };                            // a preset arriving with its own settings (project, undo)
    bool presetResetWaiting = false;
    int appliedMutes = 0, appliedPhrase = 0, appliedLanding = 0;
    int64_t changeBar() const;                                     // where a preset or scene asked for now should land

    // Undo
    std::unique_ptr<selecta::UndoHistory<EditState>> history;
    juce::StringArray undoIds; juce::String editName; juce::uint32 editAt = 0; int gesturesOpen = 0;
    EditState captureEdit(); void adoptEdit (const EditState&);
    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged (juce::AudioProcessor*, const juce::AudioProcessorListener::ChangeDetails&) override {}
    void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int) override;
    void audioProcessorParameterChangeGestureEnd (juce::AudioProcessor*, int) override;

    // MIDI and duck
    Routes routing = defaultRoutes(); selecta::LiveState<Routes> liveRoutes;
    selecta::SelectaOut midiOut; std::vector<selecta::LaneHit> laneHits;
    selecta::MidiCapture capture; double expectedPpq = 0; bool capturePlaying = false;
    selecta::DuckSource duck; std::vector<float> duckBuf;
    std::vector<selecta::Hit> barHits; int64_t meterBar = 0; FloorBar floor;
    selecta::PhraseLock phraseLock() const;
    std::vector<StartPick> picks;

    // Club Pass runs on its own thread; a slice changed meanwhile keeps the newer version
    std::unique_ptr<juce::Thread> clubThread; nodal::Club clubDone, clubSeen; juce::uint32 clubSeenAt = 0; juce::String clubText;
    nodal::SlicePtr layerFor (int role); void finish (nodal::Slice&, int role, bool rec); void startClubPass (const nodal::Club&);
    int recBatch = 0;      // which sample set: 0 = the best 8, then fresh draws
    std::atomic<bool> hostDriving { false }; std::atomic<int> lastBlockSize { 0 };
    std::atomic<int64_t> blocksProcessed { 0 }; int64_t lastBlocksSeen = -1; int audioSeenTicks = 1000;
    Snapshot audioSnap;                                            // written by the audio thread under snapLock

    // last values applied to the player, so changes are noticed once per block
    nodal::Macros applied; int appliedSeed = -1, appliedPreset = -1; bool appliedFreeze = false; int appliedFreezeLen = 4;
    double appliedSpan = -1; bool appliedFit = true, appliedRec = false;
    double internalPpq = 0; bool internalWasPlaying = false, wasPlayingFlag = false, poolsDirty = true;
    std::atomic<bool> freezeRefused { false };                     // Freeze pressed with nothing played yet
    std::array<double, nodal::numRoles> synthStretch { 1, 1, 1, 1, 1, 1, 1 };
    std::vector<float> scratch;
    std::array<std::vector<float>, nodal::numRoles> roleScratch;   // per-role outputs, sized in prepareToPlay
    static BusesProperties makeBuses();

    // recording analysis
    juce::AudioFormatManager formats;
    std::unique_ptr<juce::Thread> analysisThread;
    std::shared_ptr<chopper::ChopperSession> session;
    juce::File recFile; juce::ValueTree recSaved;                  // recSaved: a project's analysis, kept until the recording has loaded
    std::shared_ptr<const LiveEdits> liveRestored; int64_t liveRestoredAt = 0;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);
    mutable std::mutex statusLock;
    juce::String recStatus;
    std::atomic<float> recProgress { 0.f };
    std::array<std::vector<int>, nodal::numRoles> savedSynthOrder, savedRecOrder;

    // sample editor: copies of the pools for the message thread (slices are immutable once made), and the edits
    std::mutex mtLock;
    std::array<nodal::Pool, nodal::numRoles> mtRec, mtSynth;
    std::map<std::string, nodal::SliceEdit> sliceEdits;          // "rec_kick_14" -> edit
    SliceEditorView sliceEd;
    static std::string editKey (bool rec, int role, int id) { return (rec ? "rec_" : "syn_") + roleKey (role).toStdString() + "_" + std::to_string (id); }
    nodal::SliceEdit findEdit (bool rec, int role, int id);
    nodal::SlicePtr findMt (bool rec, int role, int id);

    // recent recordings cache (~/Library/Application Support/Omnico Audio/Nodal Selecta on a Mac)
    std::mutex cacheLock;
    std::atomic<bool> recentDirty { false };
    juce::uint32 recentWrittenAt = 0;
    static juce::File cacheDir();
    static juce::String cacheKey (const juce::File& f);
    juce::ValueTree readCachedAnalysis (const juce::File& f);
    void writeCachedAnalysis (const juce::File& f, const chopper::ChopperSession& s);
    void touchRecent (const juce::File& f, double seconds);         // move to the top, store the set and edits
    static juce::ValueTree editsToTree (const std::map<std::string, nodal::SliceEdit>&, bool recOnly);
    static void editsFromTree (const juce::ValueTree&, std::map<std::string, nodal::SliceEdit>&);

    void timerCallback() override;
    void applyParams();
    juce::String buildRecordingPools (chopper::ChopperSession& s, const juce::File& file);
    void setStatus (const juce::String& s) { const std::lock_guard<std::mutex> l (statusLock); recStatus = s; }
    static void reorder (nodal::Pool& p, const std::vector<int>& ids);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NodalProcessor)
};
