#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Player.h"
#include "juce/ChopperSession.h"
#include <functional>
#include <mutex>
#include <map>

/** Nodal Selecta: the stochastic minimal drum sequencer as a plugin.
    The Player runs on the audio thread. The editor never touches it directly: it sends commands, which run
    at the start of the next block, and reads scheduled bars from a small snapshot ring. */
class NodalProcessor : public juce::AudioProcessor, private juce::Timer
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
    int uiTab = 0;         // editor tab: 0 macros, 1 kit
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
    static int midiNoteFor (int role);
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
    // step changes restored from a project wait here until the player has loaded that preset (audio thread reads)
    std::vector<std::vector<uint8_t>> restoredStepMods; int restoredStepPreset = -1; std::atomic<bool> stepModsPending { false };
    struct NoteOff { int note; int64_t at; };
    std::array<NoteOff, 64> noteOffs {}; int numNoteOffs = 0; int64_t midiClock = 0; bool midiWasPlaying = false;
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
    std::atomic<int> presetLoadedFlag { -1 };                      // audio thread -> timer: reset the start macros

    // recording analysis
    juce::AudioFormatManager formats;
    std::unique_ptr<juce::Thread> analysisThread;
    std::shared_ptr<chopper::ChopperSession> session;
    juce::File recFile;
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
