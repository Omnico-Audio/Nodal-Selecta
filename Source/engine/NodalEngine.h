#pragma once
// Nodal Selecta generator engine: a line-by-line port of prototype/engine.js.
// Plain C++17, no JUCE. Every random decision hashes (seed, lane, bar, step, purpose), so a bar renders
// the same however playback reaches it. tests/EngineEquivalence.cpp checks this port against the prototype.

#include "Json.h"
#include "selecta/PhraseLock.h"
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace nodal
{
constexpr int TPB = 840, BAR = 3360;
enum class Role { Kick, Snare, Hat, Rim, TomBell, Shaker, Texture };
constexpr int numRoles = 7;
const char* roleName (Role r);
Role roleFromName (const std::string& s);
inline bool isOrnament (Role r) { return r == Role::Hat || r == Role::Shaker || r == Role::Texture; }

// ---- hashing (identical bit for bit to the prototype) ----
uint32_t mix (uint32_t h);
double hashUnit (std::initializer_list<int64_t> xs);     // R(...xs) in engine.js
double gaussian (std::initializer_list<int64_t> xs);     // gauss(...xs)
double jsRound (double x);                               // Math.round: halves round up
double weight (int tick);                                // metric weight of a tick in the bar
std::vector<int> bjorklund (int k, int n);

// ---- preset data ----
struct Generator
{
    std::string t;                       // pat prob metric reg ca hawkes pois markov not tihai alt
    std::string s, learn, init, xor_, id; // pattern strings, register id
    std::vector<double> v;               // prob map
    std::vector<int> taps, slots;
    bool slotsMetric = false;
    double d = 0, sync = 0, p = 0, p0 = 0, a = 0, tau = 1, rate = 0, temp = 0, take = 0;
    int len = 0, rule = 0, every = 1, max = 0, gap = 0, of = 0, phrase = 4;
};
struct Rep { int n = 0; double pace = 0, velEnd = 1; };
struct Lane
{
    int i = 0;
    Role role = Role::Kick;
    int res = 210, len = 16;
    Generator g;
    double vel0 = 0.8, vel1 = 0.1;
    std::vector<int> acc;
    double jit = 0;
    std::string drift;                   // "", pink, brown, white
    double rat = 0, pfCeil = 1;
    std::string sel = "auto";
    bool anchor = false, lockDown = false, akufen = false, excerpt = false, drunk = false, clave = false, morphDuck = false;
    double ghost = 0, nudge = 0, chaos = 0, velMul = 0, maxDrift = 0, mem = -1; // mem < 0 = none
    int phase = 0, rotEvery = 0, morph = 0, lensEvery = 1;
    std::vector<int> lens, fill, pitch, repSteps;
    std::vector<std::array<int, 3>> cond;
    std::vector<std::array<int, 2>> notPrevStep;
    std::string fillPat;
    bool hasRep = false; Rep rep;
    bool hasRotWalk = false; double rwMu = 0, rwSigma = 0, rwTheta = 0;
    bool hasKWalk = false; int kLo = 0, kHi = 0;
    bool hasSwingT = false; std::array<double, 3> swingT {};
    bool hasKhali = false; int khaliBar = 0, khaliOf = 4; double khaliMult = 1;
};
struct Preset
{
    std::string name, bank, family;
    double bpm = 124, swing = 54, mut = 0.2;
    int every = 4;
    std::vector<Lane> lanes;
};
std::vector<Preset> loadPresets (const std::string& jsonText);

// ---- macros ----
struct Macros
{
    double density = 0, complexity = 0.25, mutation = 0.5, memory = -0.25, dynamics = 0.5, feel = 0.5, ornament = 0, texture = 0.25, variety = 0;
    int memLen = 4;
    void resetPresetStart() { density = 0; complexity = 0.25; ornament = 0; texture = 0.25; variety = 0; } // every preset starts minimal
};

// ---- output ----
struct Event
{
    int lane = 0, tick = 0, res = 210, sel = 0, pitch = 0;
    double off = 0, v = 0, startMs = 0;   // off: timing offset in ms
    bool hasRat = false; Rep rat;
    bool excerpt = false;
};
struct Cell { double p = 0; bool hit = false, ghost = false; };
struct LaneCells { int lane = 0, spb = 16, len = 16, pos0 = 0; std::vector<Cell> cells; };
struct BarRender
{
    int bar = 0, onsets = 0, rerolls = 0;
    double sync = 0;
    std::vector<Event> events;
    std::vector<LaneCells> cells;
};

// ---- evolving state ----
struct LaneState
{
    int len = 0, rot = 0, k = 0, clave = 0;
    double walk = 0;
    bool hasPP = false;
    std::vector<double> pp, anchor;
    std::vector<int> gf, ca;
};
struct State
{
    std::vector<LaneState> lanes;
    std::vector<std::pair<std::string, std::vector<int>>> regs; // insertion order, like JS object keys
    std::vector<std::pair<int, std::string>> changed;
    std::string note;
    const std::vector<int>* reg (const std::string& id) const { for (auto& [k, v] : regs) if (k == id) return &v; return nullptr; }
};
struct Override { int bar = 0, lane = 0; std::vector<double> pp; std::vector<int> gf; };
struct Forced { int bar = 0, salt = 0; };
struct LockState { int bar = 0; LaneState st; };

class Engine
{
public:
    int seed = 1234, salt = 0, fillBar = -1;
    double bpm = 124, swing = 54;
    Macros macros;
    std::map<int, LockState> locks;
    std::vector<Override> overrides;
    std::vector<Forced> forced;
    /** Phrase Lock (shared). Off by default, and then every bar is exactly the prototype's. On, mutations wait for the
        phrase line (as many as would have happened along the way), and uneven lanes come back together there. */
    selecta::PhraseLock lock { 0 };
    int64_t songBar0 = 0;                // song bar where engine bar 0 sits, so phrases follow the song

    void load (const Preset& p);
    void reset();
    void invalidateFrom (int bar);
    void truncateStates (int bar) { if ((int) S.size() > bar) S.resize ((size_t) std::max (0, bar)); }
    double swingCap() const;
    double swingEff() const;
    double mutEff() const;
    /** Bars until the pattern may next mutate, counting this one's remainder (1..). */
    int barsToMutation (int bar) const { const int64_t n = lock.on() ? lock.bars : std::max (1, P.every), at = lock.on() ? bar + songBar0 : bar; return (int) (n - selecta::floorMod (at, n)); }

    const Preset& preset() const { return P; }
    const std::vector<Lane>& lanes() const { return L; }
    const State& state (int bar);
    const BarRender& render (int bar);

private:
    Preset P;
    std::vector<Lane> L;
    std::vector<State> S;
    std::map<int, BarRender> cache;
    std::unordered_map<int64_t, int> memo;

    LaneState initLane (const Lane& l) const;
    State step (const State& prev, int b);
    bool mutable_ (const Lane& l) const;
    static double drift (const std::vector<double>& pp, const std::vector<double>& anchor);
    std::string mutateLane (const Lane& l, LaneState& st, int b, int salt);
    std::pair<int64_t, int64_t> memKey (const Lane& l, int b, int64_t g) const;
    double ppAt (const Lane& l, const LaneState& st, const State& s, int pos) const;
    /** Where a lane loops to at this step: its own running count, or its place in the locked phrase. */
    int64_t lanePosition (const Lane& l, int b, int s, int64_t g, int len) const;
    int texFire (const Lane& l, int b);
    BarRender renderTry (int b, int tryN);
    int selectSlice (const Lane& l, double w, double v, int64_t g, int64_t kb, int64_t ks, int tryN) const;
};
} // namespace nodal
