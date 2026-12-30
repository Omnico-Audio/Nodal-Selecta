#pragma once
// Nodal Selecta kit: slices, the synth kit, role channel strips and Fit-to-role levels. Plain C++17, no JUCE.
// Mirrors prototype/app.js (synth kit, ROLE_CHAIN, fitGain, release limits).

#include "NodalEngine.h"
#include <array>
#include <memory>
#include <string>
#include <vector>

namespace nodal
{
/** What the sample editor changes on one slice. Defaults leave the slice as the analyser (or synth) made it. */
struct SliceEdit
{
    double shift = 0;                         // seconds the start moves through the recording (recordings only)
    double attackMs = 0, holdMs = 0, decayMs = 0, sustain = 1;   // envelope; decay 0 = no decay stage
    bool reverse = false;
    double trimDb = 0;                        // on top of Fit to role
    int filter = 0;                           // 0 off, 1 high-pass, 2 band-pass, 3 low-pass, 4 peak
    double freq = 1000, q = 0.707, filterDb = 0;   // filterDb: peak boost/cut, or output gain for the others
    bool isDefault() const
    {
        return shift == 0 && attackMs == 0 && holdMs == 0 && decayMs == 0 && sustain == 1 && ! reverse && trimDb == 0 && filter == 0;
    }
    /** Envelope level at t seconds after the start (the role's release ends the sound separately). */
    double envAt (double t) const;
};

/** One playable sound. `data` may run past the natural length (up to 3.5 s, Texture 10 s) for long releases. */
struct Slice
{
    int id = 1;                       // stable number shown in the UI
    std::string name;
    std::vector<float> data;          // mono
    double sampleRate = 44100;
    double nat = 0.1;                 // natural length in seconds (buffer time)
    double delay = 0;                 // perceived-onset delay, seconds (<= 30 ms)
    double f0 = 0;                    // measured pitch of pitched slices, 0 = none
    double stretch = 1;               // synth only: decay stretch factor
    // Fit-to-role measurements (after the role filters), and the gain they give at the current span
    std::array<float, 6> bandShare {};
    float bodyRmsDb = -120, peakDb = -120;
    bool measured = false;
    double fitGain = 1, fitTargetDb = 0, fitPeakOutDb = -120;
    bool ceilingLimited = false;
    // sample editor
    SliceEdit edit;
    double trimGain = 1;                                  // from edit.trimDb, applied at playback with or without Fit
    std::shared_ptr<const std::vector<float>> raw;        // synth: the unedited sound
    double srcStartSec = -1;                              // recording: where the analyser put the slice (-1 = synth)
    double baseNat = 0;                                   // natural length before editing
    // Club Pass (Club.h)
    std::shared_ptr<const std::vector<float>> dry;        // the sound before Club Pass, when it is on
    double dryNat = 0, dryF0 = 0, loudDb = -100;
    bool clubLevel = false;
    double seconds() const { return data.size() / sampleRate; }
};
using SlicePtr = std::shared_ptr<Slice>;
using Pool = std::vector<SlicePtr>;   // ranked: [0] is the main slice

// ---- role channel strips ----
struct RoleChain
{
    double hp = 20, lp = 0;            // lp 0 = none
    double shelfHz = 0, shelfDb = 0;   // low shelf
    double peakHz = 0, peakDb = 0, peakQ = 1;
    double ratio = 2, attack = 0.005, release = 0.1;
    double trimDb = 0;
    const char* why = "";
};
const RoleChain& roleChain (Role r);
double relMaxSeconds (Role r);        // 3.5 s, Texture 10 s

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    enum class Type { HighPass, LowPass, LowShelf, Peaking, BandPass };
    double magnitudeAt (double freq, double sr) const;    // |H| at freq, for drawing a response curve
    void set (Type t, double freq, double sr, double q = 0.70710678, double gainDb = 0);
    void reset() { z1 = z2 = 0; }
    float process (float x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float) y; }
};
/** The filters of a role's strip, in series. */
struct RoleFilters
{
    std::vector<Biquad> f;
    void prepare (Role r, double sr);
    float process (float x) { for (auto& b : f) x = b.process (x); return x; }
    void reset() { for (auto& b : f) b.reset(); }
};

/** Measure a slice through its role filters (spectral-slope inputs). Call once per slice. */
void measureForFit (Slice& s, Role r);
/** Gain to the spectral-slope target at this span (spec default 45 dB; Nodal uses 24), with trims and a -1 dBFS ceiling. */
void applySpan (Slice& s, Role r, double spanDb);

double clubTargetDb (Role r, double spanDb);   // Club.cpp

// ---- synth kit ----
constexpr double kSynthNatural[numRoles] = { 0.5, 0.35, 0.18, 0.08, 0.9, 0.22, 2.6 };
Pool makeSynthPool (Role r, double sampleRate, double stretch = 1);
double onsetDelaySeconds (const std::vector<float>& d, double sr);
void normalizePeak (std::vector<float>& d, double db, size_t n = 0);
extern const double kRoleDb[numRoles]; // peak normalisation per role before fitting

/** Build `out`'s audio from `src` (audio starting at the slice's start, unedited) and `out.edit`: peak
    normalise for the role, reverse, filter, envelope. Sets data, nat, delay and trimGain, and clears the fit
    measurement. `natSec` is the unedited natural length. Call measureForFit and applySpan afterwards. */
void bakeSlice (Slice& out, const std::vector<float>& src, double natSec, Role r);
/** The editor's filter as a biquad (nullopt-like: returns false when the filter is off). */
bool editFilter (const SliceEdit& e, double sr, Biquad& b);
} // namespace nodal
