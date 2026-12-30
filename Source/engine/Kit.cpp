#include "Kit.h"
#include "../chopper/core/LevelMatcher.h"
#include <algorithm>
#include <cmath>

namespace nodal
{
static constexpr double PI = 3.14159265358979323846;

// Filters push each sound toward its role, never below the Sample Chopper spec's rumble high-pass.
static const RoleChain kChains[numRoles] = {
    { 25,   3000,  80, 3,   0, 0, 1,     4,   0.012, 0.12, 0,  "rumble cut at 25 Hz, highs rolled off above 3 kHz, +3 dB low shelf at 80 Hz" },
    { 90,   11000, 0, 0,    220, 2, 1,   4,   0.006, 0.10, 0,  "cut below 90 Hz, +2 dB body at 220 Hz, highs above 11 kHz softened" },
    { 2200, 0,     0, 0,    0, 0, 1,     2,   0.002, 0.06, 0,  "everything under 2.2 kHz removed (spec minimum 300 Hz), so only the sizzle is left" },
    { 250,  9000,  0, 0,    1600, 3, 1.2, 3,  0.003, 0.07, 0,  "cut below 250 Hz, +3 dB click at 1.6 kHz, highs above 9 kHz softened" },
    { 60,   9000,  0, 0,    0, 0, 1,     2.5, 0.008, 0.15, -3, "cut below 60 Hz, highs above 9 kHz softened, 3 dB down" },
    { 1200, 14000, 0, 0,    0, 0, 1,     2,   0.004, 0.08, 0,  "cut below 1.2 kHz (spec minimum 150 Hz), air above 14 kHz trimmed" },
    { 80,   6000,  0, 0,    0, 0, 1,     3,   0.03,  0.30, -8, "cut below 80 Hz and above 6 kHz, and 8 dB down, so it sits behind the kit" },
};
const RoleChain& roleChain (Role r) { return kChains[(int) r]; }
double relMaxSeconds (Role r) { return r == Role::Texture ? 10.0 : 3.5; }
const double kRoleDb[numRoles] = { -2, -6, -11, -9, -9, -13, -15 };

void Biquad::set (Type t, double f, double sr, double q, double gainDb)
{
    f = std::min (f, sr * 0.45);
    const double w = 2 * PI * f / sr, cw = std::cos (w), sw = std::sin (w);
    double B0, B1, B2, A0, A1, A2;
    if (t == Type::HighPass || t == Type::LowPass || t == Type::BandPass)
    {
        const double alpha = sw / (2 * q);
        if (t == Type::BandPass) { B0 = alpha; B1 = 0; B2 = -alpha; }
        else if (t == Type::LowPass) { B0 = (1 - cw) / 2; B1 = 1 - cw; B2 = (1 - cw) / 2; }
        else { B0 = (1 + cw) / 2; B1 = -(1 + cw); B2 = (1 + cw) / 2; }
        A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha;
    }
    else if (t == Type::LowShelf)
    {
        const double A = std::pow (10, gainDb / 40), alpha = sw / 2 * std::sqrt (2.0), sa = 2 * std::sqrt (A) * alpha; // shelf slope 1
        B0 = A * ((A + 1) - (A - 1) * cw + sa); B1 = 2 * A * ((A - 1) - (A + 1) * cw); B2 = A * ((A + 1) - (A - 1) * cw - sa);
        A0 = (A + 1) + (A - 1) * cw + sa; A1 = -2 * ((A - 1) + (A + 1) * cw); A2 = (A + 1) + (A - 1) * cw - sa;
    }
    else
    {
        const double A = std::pow (10, gainDb / 40), alpha = sw / (2 * q);
        B0 = 1 + alpha * A; B1 = -2 * cw; B2 = 1 - alpha * A; A0 = 1 + alpha / A; A1 = -2 * cw; A2 = 1 - alpha / A;
    }
    b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
}
double Biquad::magnitudeAt (double f, double sr) const
{
    const double w = 2 * PI * f / sr;
    const double cr = std::cos (w), ci = -std::sin (w), c2r = std::cos (2 * w), c2i = -std::sin (2 * w);   // z^-1, z^-2
    const double nr = b0 + b1 * cr + b2 * c2r, ni = b1 * ci + b2 * c2i;
    const double dr = 1 + a1 * cr + a2 * c2r, di = a1 * ci + a2 * c2i;
    return std::sqrt ((nr * nr + ni * ni) / std::max (1e-18, dr * dr + di * di));
}

double SliceEdit::envAt (double t) const
{
    const double a = attackMs / 1000, h = holdMs / 1000, d = decayMs / 1000;
    if (t < a) return t / a;
    if (t < a + h || d <= 0) return 1;
    if (t < a + h + d) return 1 + (sustain - 1) * (t - a - h) / d;
    return sustain;
}

bool editFilter (const SliceEdit& e, double sr, Biquad& b)
{
    if (e.filter <= 0) return false;
    using T = Biquad::Type;
    const T t = e.filter == 1 ? T::HighPass : e.filter == 2 ? T::BandPass : e.filter == 3 ? T::LowPass : T::Peaking;
    b.set (t, std::clamp (e.freq, 20.0, 20000.0), sr, std::clamp (e.q, 0.2, 18.0), e.filter == 4 ? e.filterDb : 0);
    return true;
}

void bakeSlice (Slice& out, const std::vector<float>& src, double natSec, Role r)
{
    const auto& e = out.edit;
    const double sr = out.sampleRate;
    std::vector<float> d (src.begin(), src.begin() + (std::ptrdiff_t) std::min (src.size(), (size_t) (relMaxSeconds (r) * sr)));
    const size_t natN = std::min (d.size(), (size_t) std::max (1.0, natSec * sr));
    normalizePeak (d, kRoleDb[(int) r], natN);
    if (e.reverse)
    {   // the natural part, played backwards (the recording after it would not make sense reversed)
        d.resize (natN);
        std::reverse (d.begin(), d.end());
    }
    Biquad b;
    if (editFilter (e, sr, b))
    {
        const float makeup = e.filter == 4 ? 1.f : (float) std::pow (10.0, e.filterDb / 20);
        for (auto& x : d) x = b.process (x) * makeup;
    }
    if (e.attackMs > 0 || e.decayMs > 0)
        for (size_t i = 0; i < d.size(); ++i) d[i] *= (float) e.envAt (i / sr);
    out.data = std::move (d);
    out.nat = std::min ((double) natN, (double) out.data.size()) / sr;
    out.delay = onsetDelaySeconds (out.data, sr);
    out.trimGain = std::pow (10.0, e.trimDb / 20);
    out.measured = false; out.dry = nullptr;
}

void RoleFilters::prepare (Role r, double sr)
{
    const auto& c = roleChain (r);
    f.clear();
    Biquad b;
    b.set (Biquad::Type::HighPass, c.hp, sr); f.push_back (b);
    if (c.lp > 0) { b.set (Biquad::Type::LowPass, c.lp, sr); f.push_back (b); }
    if (c.shelfHz > 0) { b.set (Biquad::Type::LowShelf, c.shelfHz, sr, 0.707, c.shelfDb); f.push_back (b); }
    if (c.peakHz > 0) { b.set (Biquad::Type::Peaking, c.peakHz, sr, c.peakQ, c.peakDb); f.push_back (b); }
}

void measureForFit (Slice& s, Role r)
{
    const size_t n = std::max<size_t> (256, std::min (s.data.size(), (size_t) std::lround (s.nat * s.sampleRate)));
    std::vector<float> y (n, 0.f);
    RoleFilters rf; rf.prepare (r, s.sampleRate);
    for (size_t i = 0; i < n; ++i) y[i] = rf.process (i < s.data.size() ? s.data[i] : 0.f);
    chopper::LevelSettings ls; ls.rumbleFilter = false; // the role filters already did this
    const float* ch[] = { y.data() };
    const auto rep = chopper::LevelMatcher::analyse (ch, 1, (int) n, s.sampleRate, ls);
    for (int k = 0; k < 6; ++k) s.bandShare[(size_t) k] = rep.bandShare[(size_t) k];
    s.bodyRmsDb = rep.bodyRmsDb; s.peakDb = rep.peakDb; s.measured = true;
}
void applySpan (Slice& s, Role r, double span)
{
    if (! s.measured) { s.fitGain = 1; return; }
    double target = 0;
    for (int k = 0; k < 6; ++k) target += s.bandShare[(size_t) k] * (-14.0 + chopper::LevelMatcher::bandOffsetDb (k, (float) span));
    target += roleChain (r).trimDb;
    double g = target - s.bodyRmsDb;
    if (s.clubLevel && s.loudDb > -90) { target = clubTargetDb (r, span) + roleChain (r).trimDb; g = target - s.loudDb; }
    s.ceilingLimited = s.peakDb + g > -1.0;
    if (s.ceilingLimited) g = -1.0 - s.peakDb;
    s.fitTargetDb = target; s.fitGain = std::pow (10.0, g / 20); s.fitPeakOutDb = s.peakDb + g;
}

// ---- synth kit (same recipes as the prototype) ----
namespace
{
struct Lcg { uint32_t s; explicit Lcg (uint32_t seed) : s (seed) {} double operator()() { s = s * 1664525u + 1013904223u; return s / 4294967296.0 * 2 - 1; } };
double sgn (double x) { return x > 0 ? 1 : x < 0 ? -1 : 0; }
std::vector<float> synthOne (Role r, int v, double L, double sr)
{
    const double secs = kSynthNatural[(int) r] * L;
    const size_t n = (size_t) std::floor (sr * secs);
    std::vector<float> d (n);
    const double TAU = 6.2832;
    switch (r)
    {
        case Role::Kick: { double ph = 0; const double f0 = 44 + v * 5, f1 = 150 + v * 22, dk = (0.16 + v * 0.03) * L;
            for (size_t i = 0; i < n; ++i) { const double t = i / sr, f = f0 + (f1 - f0) * std::exp (-t / 0.03); ph += TAU * f / sr; d[i] = (float) (std::sin (ph) * std::exp (-t / dk) + (t < 0.004 ? (1 - t / 0.004) * 0.4 : 0)); } break; }
        case Role::Snare: { Lcg rnd (11u + (uint32_t) v); double lp = 0, hp = 0, prev = 0;
            for (size_t i = 0; i < n; ++i) { const double t = i / sr, w = rnd(); lp += (w - lp) * (0.35 + v * 0.06); hp = lp - prev; prev = lp;
                d[i] = (float) (hp * 1.6 * std::exp (-t / ((0.09 + v * 0.015) * L)) + std::sin (TAU * (178 + v * 14) * t) * 0.7 * std::exp (-t / (0.05 * L))); } break; }
        case Role::Hat: { Lcg rnd (23u + (uint32_t) v); double a = 0, b = 0; const double dk = (0.022 + v * 0.011) * L;
            for (size_t i = 0; i < n; ++i) { const double t = i / sr, w = rnd(); const double h1 = w - a; a = w; const double h2 = h1 - b; b = h1;
                const double met = sgn (std::sin (TAU * 3270 * t)) * sgn (std::sin (TAU * (5120 + v * 300) * t)); d[i] = (float) ((h2 * 0.8 + met * 0.25) * std::exp (-t / dk)); } break; }
        case Role::Rim: { Lcg rnd (31u + (uint32_t) v);
            for (size_t i = 0; i < n; ++i) { const double t = i / sr; d[i] = (float) (std::sin (TAU * (1650 + v * 140) * t) * std::exp (-t / (0.012 * L)) + std::sin (TAU * (520 + v * 40) * t) * 0.5 * std::exp (-t / (0.018 * L)) + rnd() * 0.5 * std::exp (-t / 0.002)); } break; }
        case Role::TomBell: { const double f = 290 + v * 45; const double P[4][3] = { { 1, 1, 0.35 }, { 2.76, 0.55, 0.18 }, { 5.4, 0.3, 0.09 }, { 8.93, 0.14, 0.05 } };
            for (size_t i = 0; i < n; ++i) { const double t = i / sr; double s = 0; for (auto& p : P) s += p[1] * std::sin (TAU * f * p[0] * t) * std::exp (-t / (p[2] * L)); d[i] = (float) (s * std::min (1.0, t / 0.0015)); } break; }
        case Role::Shaker: { Lcg rnd (41u + (uint32_t) v); double a = 0; const double at = 0.012 + v * 0.004, dk = (0.05 + v * 0.012) * L;
            for (size_t i = 0; i < n; ++i) { const double t = i / sr, w = rnd(); const double h = w - a; a = w * 0.6;
                d[i] = (float) (h * std::min (1.0, t / at) * std::exp (-std::max (0.0, t - at) / dk) * (0.7 + 0.3 * std::sin (TAU * 38 * t))); } break; }
        case Role::Texture: { Lcg rnd (53u + (uint32_t) v); double lp = 0; const double hold = 0.9 + 1.2 * (L - 1);
            for (size_t i = 0; i < n; ++i) { const double t = i / sr, w = rnd(); const double c = 0.02 + 0.06 * (0.5 + 0.5 * std::sin (TAU * (0.6 + v * 0.15) * t)); lp += (w - lp) * c;
                d[i] = (float) (lp * 3 * std::min (1.0, t / 0.7) * std::exp (-std::max (0.0, t - hold) / (0.6 * L))); } break; }
    }
    return d;
}
} // namespace

void normalizePeak (std::vector<float>& d, double db, size_t n)
{
    float m = 1e-9f; const size_t e = n ? std::min (n, d.size()) : d.size();
    for (size_t i = 0; i < e; ++i) m = std::max (m, std::abs (d[i]));
    const float g = (float) (std::pow (10.0, db / 20) / m);
    for (auto& x : d) x *= g;
}
double onsetDelaySeconds (const std::vector<float>& d, double sr)
{
    float pk = 0; for (size_t i = 0; i < std::min (d.size(), (size_t) (sr * 0.25)); ++i) pk = std::max (pk, std::abs (d[i]));
    size_t s = 0; while (s < d.size() && std::abs (d[s]) < pk * 0.05f) ++s;
    size_t e = s; while (e < d.size() && std::abs (d[e]) < pk * 0.5f) ++e;
    return std::min (0.03, (e - s) / sr);
}
Pool makeSynthPool (Role r, double sr, double stretch)
{
    Pool p;
    for (int v = 0; v < 6; ++v)
    {
        auto s = std::make_shared<Slice>();
        s->id = v + 1; s->name = "synth " + std::to_string (v + 1);
        s->data = synthOne (r, v, stretch, sr); s->sampleRate = sr; s->nat = kSynthNatural[(int) r]; s->stretch = stretch;
        normalizePeak (s->data, kRoleDb[(int) r] - v * 0.6);
        s->delay = onsetDelaySeconds (s->data, sr);
        p.push_back (s);
    }
    return p;
}
} // namespace nodal
