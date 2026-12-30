#pragma once
// Nodal Selecta player: schedules the engine's bars against a transport (host or internal), plays them through
// sample voices and the role channel strips, and handles Freeze, history and preset changes at bar lines.
// Plain C++17, single-threaded: the plugin calls everything from the audio thread (UI changes arrive as commands).

#include "Kit.h"
#include "NodalEngine.h"
#include "selecta/HostKit.h"
#include "selecta/Perform.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <vector>

namespace nodal
{
struct RoleSound
{
    double tune = 0, bend = 0, drift = 0, slopeMs = 70;   // slope: how long the bend takes to glide home
    double relMs = 0;       // 0 = the main slice's natural length
    double gainDb = 0;      // the role's level, on top of Fit to role
    bool snap = false;
};

struct PlayedBar
{
    int64_t transportBar = 0;
    int engineBar = 0;
    int preset = 0;
    bool frozen = false;
    std::shared_ptr<const BarRender> render;
    std::shared_ptr<const std::vector<Lane>> lanes;
    std::string note;       // what mutated this bar
};

class Player
{
public:
    Player();
    void prepare (double sampleRate, int maxBlock = 4096);

    // --- data ---
    std::vector<Preset> presets;
    Engine engine;
    std::array<Pool, numRoles> synth, rec;
    bool useRec = false;
    std::array<RoleSound, numRoles> sound;
    bool fitOn = true;
    double span = 24;
    std::vector<bool> mutes, solos;
    /** Per-step changes made on the grid, [lane][step of the bar grid]. Applied when bars are queued, so the
        engine (and its equivalence with the prototype) is untouched. Cleared when the preset changes. */
    enum StepMod : uint8_t { stepNone = 0, stepMute = 1, stepGhost = 2, stepDelete = 3 };
    std::vector<std::vector<uint8_t>> stepMods;
    void setStepMod (int lane, int step, uint8_t mod);
    uint8_t stepMod (int lane, int step) const
    {
        return lane >= 0 && lane < (int) stepMods.size() && step >= 0 && step < (int) stepMods[(size_t) lane].size() ? stepMods[(size_t) lane][(size_t) step] : (uint8_t) stepNone;
    }
    // last slice each role played, for the kit rows' hit lights
    std::array<int, numRoles> lastHitId {};
    std::array<uint32_t, numRoles> hitSerial {};
    /** Sequencer hits started during the last process() call, for MIDI out (no allocation: fixed size). */
    struct HitOut { Role role; int offset; float velocity; double seconds; int64_t tick; double offTicks; }; // tick: place on the grid; offTicks: swing, feel and rolls
    std::array<HitOut, 128> hitsOut {};
    int numHitsOut = 0;

    /** Kicks for the duck output, muted ones included. */
    std::array<HitOut, 32> kicksOut {};
    int numKicksOut = 0;
    std::array<bool, numRoles> internalOn { true, true, true, true, true, true, true };  // off: MIDI only

    // --- live performance (shared Perform layer). With nothing switched on, none of it touches a hit. ---
    selecta::MuteGroups roleMutes;        // group r = role r, group 7 = everything but the kick
    void setRoleMutes (uint8_t mask) { roleMutes.muted = mask; mutesDueAt = INT64_MAX; }
    /** The mute buttons change exactly at this song bar (a snapshot landing), not before. */
    void setRoleMutesAt (uint8_t mask, int64_t bar) { nextMutes = mask; mutesDueAt = bar * BAR; }
    /** The B side of the morph: the same generator with another snapshot's preset, seed and macros. */
    struct MorphTarget
    {
        bool on = false; int preset = 0, seed = 1234, salt = 0; Macros macros; double swing = 54; uint8_t muted = 0;
        std::array<double, numRoles> gainDb {};
    };
    void setMorphTarget (const MorphTarget& t);
    bool morphReady() const { return morphB.on; }
    float morph = 0;                      // 0 = what the knobs say, 1 = the snapshot
    selecta::HoldControl holdChange;      // held = all the way to B, back on the bar line
    /** Called just before each bar is worked out, with its song bar: the place for a change that lands on it. */
    std::function<void (int64_t)> beforeBar;

    // --- control (call at block start) ---
    void loadPresetNow (int index, bool keepMacros = false);       // when stopped
    void setPhraseLock (const selecta::PhraseLock& l) { engine.lock = engineB.lock = l; invalidateFuture (true); }
    void setOrigin (int64_t bar) { eb0 = engine.songBar0 = engineB.songBar0 = bar; }
    /** Takes effect at the next bar line, or at song bar `atBar` if that is later. keepMacros: a snapshot, undo or
        reopened project brings its own settings, so the preset's minimal start is skipped. */
    void queuePreset (int index, int64_t atBar = INT64_MIN, bool keepMacros = false);
    void cancelPendingPreset() { pending = -1; }
    int currentPreset() const { return presetIndex; }
    int pendingPreset() const { return pending; }
    void setFreeze (bool on);
    void setFreezeLength (int bars) { freezeLen = bars; if (freezeOn) cutFreeze(); }
    bool frozen() const { return freezeOn; }
    bool queuedPresetWaiting() const { return freezeOn && freezePreset != presetIndex; }
    void spanChanged();                   // recompute Fit gains after SPAN or kit changes
    Pool& pool (Role r) { return useRec && ! rec[(size_t) r].empty() ? rec[(size_t) r] : synth[(size_t) r]; }
    int engineBarFor (int64_t transportBar) const { return (int) (transportBar - eb0); }
    int nextEngineBar() const { return std::max (0, engineBarFor (nextBar)); }   // first bar not yet scheduled
    int64_t nextTransportBar() const { return nextBar; }
    /** After a macro/seed/lock change: bars from the next one re-render; `states` also replays evolving patterns. */
    void invalidateFuture (bool states) { stale = true; for (auto* e : { &engine, &engineB }) { if (states) e->truncateStates (nextEngineBar()); e->invalidateFrom (nextEngineBar()); } }
    /** Hold chosen bars on loop (history strip). Empty releases. Uses the same mechanism as Freeze. */
    void hold (const std::vector<PlayedBar>& bars);
    bool holding() const { return holdOn; }
    int64_t engineOrigin() const { return eb0; }

    // --- audio ---
    struct Transport { bool playing = false; double ppq = 0, bpm = 124; };
    void process (const Transport& t, float* left, float* right, int numSamples);
    /** Optional per-role outputs (mono, after the role's Fit chain, before the master compressor). A role with a
        buffer here is written to it every block; nullptr = not used. The main mix always has every role. */
    std::array<float*, numRoles> separateOut {};
    void allNotesOff();
    void audition (Role r, int rank);     // play one slice now, through its role strip

    // Called on the audio thread whenever a bar is scheduled (for the editor's grid and history).
    std::function<void (const PlayedBar&)> onBarQueued;
    std::deque<PlayedBar> history;        // last 32 scheduled bars

private:
    struct Item
    {
        double ppq = 0; int lane = 0; Role role = Role::Kick;
        SlicePtr slice; double rate = 1, bend = 0, bendSec = 0.07, vel = 0.8, gain = 1, startPos = 0, playLen = 0; bool texture = false;
        int64_t tick = 0; double offTicks = 0; bool silent = false;
        bool morphs = false; selecta::MorphHit mh; double gainStepDb = 0;   // from A's level to B's
        int side = 0;   // a hit in both patterns is queued as each plays it (its slice, roll and timing): 1 = A's, up to halfway, 2 = B's, after
    };
    struct Voice
    {
        bool active = false; int lane = 0; Role role = Role::Kick;
        SlicePtr slice; double pos = 0, rate = 1, bendStart = 1, bendSec = 0.07, t = 0, gain = 1, playLen = 0, endFade = 0, elapsed = 0;
        int delay = 0; double chokeGain = 1; bool choking = false; bool started = false; int64_t age = 0;
    };
    struct Comp
    {
        double thrDb = -20, ratio = 2, knee = 6, att = 0.005, rel = 0.1, env = 0, ca = 0, cr = 0, lastThr = 1e9, kneeStart = 0;
        void prepare (double sr) { ca = std::exp (-1.0 / (att * sr)); cr = std::exp (-1.0 / (rel * sr)); }
        float process (float x);
    };
    struct Bus { RoleFilters filters; Comp comp; };

    double sr = 44100;
    int presetIndex = 0, pending = -1; int64_t pendingAt = INT64_MIN; bool pendingKeep = false;
    uint8_t nextMutes = 0; int64_t mutesDueAt = INT64_MAX;
    Engine engineB; MorphTarget morphB; selecta::MorphPlan plan; std::vector<selecta::Hit> hitsA, hitsB;
    std::shared_ptr<const std::vector<Lane>> laneSnapB;
    selecta::KickGate kickGate; std::array<bool, 2> kickFromB {}; int64_t lastGateBar = INT64_MIN;
    int64_t eb0 = 0, nextBar = 0; bool stale = false;   // stale: bars already worked out were made with older settings
    double expectedPpq = -1;
    bool wasPlaying = false;
    std::vector<Item> queue;
    std::array<Voice, 96> voices;
    int64_t ageCounter = 0;
    std::array<Bus, numRoles> buses;
    std::array<std::vector<float>, numRoles> busBuf; // sized in prepare: no allocation while playing
    Comp master;
    double duckGain = 1, duckTarget = 1; int64_t duckUntil = 0, sampleClock = 0;
    std::shared_ptr<const std::vector<Lane>> laneSnap;
    // Freeze
    bool holdOn = false;
    bool freezeOn = false; int freezeLen = 4, freezePreset = 0; int64_t freezeFrom = 0, freezeEnd = INT64_MAX;
    std::vector<PlayedBar> freezePool, freezeBars;
    double freezeBpm = 124;

    void applyPresetLoad (int index, int64_t atBar, bool keepMacros = false);
    struct Side { const std::vector<Lane>* lanes; const std::vector<Event>* events; const std::vector<selecta::MorphHit>* morph; const std::vector<char>* skip; bool isB; };
    void queueEvents (const PlayedBar& pb, const Side& side, int64_t tb, double bpm);
    void cutFreeze();
    void queueBar (int64_t tb, double bpm);
    void startVoice (const Item& it, int offset);
    void renderVoices (float* l, float* r, int n);
    void updateComps();
    double heardSeconds (const Slice& s, Role r) const;
    double baseRate (const Slice& s, Role r) const;
};
} // namespace nodal
