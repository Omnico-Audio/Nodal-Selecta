#include "Player.h"
#include <algorithm>
#include <cmath>

namespace nodal
{
static constexpr double DECLICK = 0.0015;

float Player::Comp::process (float x)
{
    const double a = std::abs (x);
    env = a > env ? ca * env + (1 - ca) * a : cr * env + (1 - cr) * a;
    if (thrDb != lastThr) { lastThr = thrDb; kneeStart = std::pow (10.0, (thrDb - knee / 2) / 20); }
    if (env < kneeStart) return x; // below the knee: no gain reduction, skip the maths
    const double lvl = 20 * std::log10 (env + 1e-9), over = lvl - thrDb;
    double gr = 0;
    if (over > knee / 2) gr = (1 / ratio - 1) * over;
    else if (over > -knee / 2) gr = (1 / ratio - 1) * (over + knee / 2) * (over + knee / 2) / (2 * knee);
    return (float) (x * std::pow (10.0, gr / 20));
}

Player::Player() { master.thrDb = -10; master.ratio = 3; master.att = 0.003; master.rel = 0.15; }

void Player::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    for (auto& b : busBuf) b.assign ((size_t) std::max (maxBlock, 64), 0.f);
    for (int r = 0; r < numRoles; ++r)
    {
        auto& b = buses[(size_t) r]; const auto& c = roleChain ((Role) r);
        b.filters.prepare ((Role) r, sr);
        b.comp.ratio = c.ratio; b.comp.att = c.attack; b.comp.rel = c.release; b.comp.prepare (sr);
        if (synth[(size_t) r].empty() || synth[(size_t) r][0]->sampleRate != sr) synth[(size_t) r] = makeSynthPool ((Role) r, sr);
    }
    master.prepare (sr);
    spanChanged();
    allNotesOff();
}

void Player::spanChanged()
{
    for (int r = 0; r < numRoles; ++r)
        for (auto* P : { &synth[(size_t) r], &rec[(size_t) r] })
            for (auto& s : *P) { if (! s->measured) measureForFit (*s, (Role) r); applySpan (*s, (Role) r, span); }
    updateComps();
}
// Each role's compressor sits 8 dB under its main slice's peak, so it takes a few dB off the loudest hits.
void Player::updateComps()
{
    for (int r = 0; r < numRoles; ++r)
    {
        auto& P = pool ((Role) r);
        if (! P.empty() && P[0]->measured) buses[(size_t) r].comp.thrDb = std::clamp (P[0]->fitPeakOutDb - 8, -60.0, -3.0);
    }
}

void Player::loadPresetNow (int index) { applyPresetLoad (index, 0); pending = -1; } // stopped: the preset lines up with the song from bar 1
void Player::queuePreset (int index) { pending = std::clamp (index, 0, (int) presets.size() - 1); }

void Player::applyPresetLoad (int index, int64_t atBar)
{
    if (presets.empty()) return;
    presetIndex = std::clamp (index, 0, (int) presets.size() - 1);
    const auto keep = engine.macros;
    engine.load (presets[(size_t) presetIndex]);
    engine.macros = keep; engine.macros.resetPresetStart();
    if (freezeOn) engine.bpm = freezeBpm;
    laneSnap = std::make_shared<const std::vector<Lane>> (engine.lanes());
    mutes.assign (engine.lanes().size(), false); solos.assign (engine.lanes().size(), false);
    stepMods.assign (engine.lanes().size(), {});
    eb0 = atBar;
}

void Player::setFreeze (bool on)
{
    if (on == freezeOn && ! holdOn) return;
    holdOn = false;
    if (on)
    {
        freezePool.clear();
        for (auto& h : history) if (h.preset == presetIndex && ! h.frozen) freezePool.push_back (h);
        if (freezePool.size() > 16) freezePool.erase (freezePool.begin(), freezePool.end() - 16);
        if (freezePool.empty()) return;
        freezeOn = true; freezePreset = presetIndex; freezeBpm = engine.bpm; freezeFrom = nextBar; freezeEnd = INT64_MAX;
        cutFreeze();
    }
    else
    {
        freezeOn = false; freezeEnd = nextBar - 1;   // the bar already scheduled finishes frozen
        if (freezePreset != presetIndex) { eb0 = nextBar; engine.reset(); engine.bpm = presets[(size_t) presetIndex].bpm; engine.swing = presets[(size_t) presetIndex].swing; }
        else engine.invalidateFrom (engineBarFor (nextBar));
    }
}
void Player::hold (const std::vector<PlayedBar>& bars)
{
    if (bars.empty()) { if (holdOn) { holdOn = false; freezeOn = false; freezeEnd = nextBar - 1; engine.invalidateFrom (nextEngineBar()); } return; }
    freezePool = bars; holdOn = true; freezeOn = true; freezePreset = presetIndex;
    freezeBpm = engine.bpm; freezeFrom = nextBar; freezeEnd = INT64_MAX;
    cutFreeze();
}
void Player::cutFreeze()
{
    const size_t n = holdOn ? freezePool.size() : std::min<size_t> ((size_t) freezeLen, freezePool.size());
    freezeBars.assign (freezePool.end() - (long) n, freezePool.end());
}

double Player::baseRate (const Slice& s, Role r) const
{
    const auto& S = sound[(size_t) r];
    double rate = std::pow (2.0, S.tune / 12);
    if (S.snap && s.f0 > 0) { const double m = 69 + 12 * std::log2 (s.f0 / 440); rate *= std::pow (2.0, (std::round (m) - m) / 12); }
    return rate;
}
double Player::heardSeconds (const Slice& s, Role r) const
{
    const double rate = baseRate (s, r), ms = sound[(size_t) r].relMs;
    if (ms <= 0) return s.nat / rate;
    return std::min ({ ms / 1000, relMaxSeconds (r), s.seconds() / rate });
}

void Player::queueBar (int64_t tb, double bpm)
{
    if (pending >= 0) { applyPresetLoad (pending, tb); pending = -1; }
    const bool isFrozen = ! freezeBars.empty() && tb >= freezeFrom && (freezeOn || tb <= freezeEnd);
    PlayedBar pb; pb.transportBar = tb; pb.preset = presetIndex;
    if (isFrozen)
    {
        const auto& src = freezeBars[(size_t) ((tb - freezeFrom) % (int64_t) freezeBars.size())];
        pb = src; pb.transportBar = tb; pb.frozen = true;
    }
    else
    {
        if (engineBarFor (tb) < 0) { eb0 = 0; engine.reset(); } // the song moved back before the preset's start bar
        const int eb = engineBarFor (tb);
        pb.engineBar = eb;
        pb.render = std::make_shared<const BarRender> (engine.render (eb));
        pb.lanes = laneSnap;
        pb.note = engine.state (eb).note;
    }
    history.push_back (pb); while (history.size() > 32) history.pop_front();
    if (onBarQueued) onBarQueued (pb);
    if (! pb.render || ! pb.lanes) return;

    const double ppqPerSec = bpm / 60, ppqPerTick = 1.0 / TPB;
    const auto& lanes = *pb.lanes;
    const bool live = ! pb.frozen || pb.preset == presetIndex;
    bool anySolo = false; if (live) for (bool s : solos) anySolo |= s;
    for (auto& e : pb.render->events)
    {
        if (e.lane >= (int) lanes.size()) continue;
        const Lane& L = lanes[(size_t) e.lane];
        if (live && e.lane < (int) mutes.size() && (mutes[(size_t) e.lane] || (anySolo && ! solos[(size_t) e.lane]))) continue;
        const uint8_t sm = live ? stepMod (e.lane, e.tick / L.res) : stepNone;
        if (sm == stepMute || sm == stepDelete) continue;
        auto& P = pool (L.role); if (P.empty()) continue;
        const bool fromRec = useRec && ! rec[(size_t) L.role].empty();
        SlicePtr sl = P[(size_t) std::min (e.sel, (int) P.size() - 1)];
        double rate = 1;
        if (e.pitch) { if (fromRec) sl = P[(size_t) std::min (std::abs (e.pitch) % (int) P.size(), (int) P.size() - 1)]; else rate = std::pow (2.0, e.pitch / 12.0); }
        const auto& S = sound[(size_t) L.role];
        double dr = S.drift > 0 ? (hashUnit ({ engine.seed, e.lane, tb, e.tick, 61 }) * 2 - 1) * S.drift : 0;
        if (L.role == Role::TomBell) dr = std::clamp (dr, -0.35, 0.35); // no melodies from bells (mapping rule)
        rate *= baseRate (*sl, L.role) * std::pow (2.0, dr / 12);
        double gain = std::pow (sm == stepGhost ? e.v * 0.4 : e.v, 1.6) * (fitOn ? sl->fitGain : 1.0) * sl->trimGain * std::pow (10.0, S.gainDb / 20);
        double off = std::min (e.startMs / 1000, sl->seconds() * 0.5);
        double dur = sl->seconds() - off;
        if (e.excerpt && L.role == Role::Texture) dur = std::min (dur, 4 * 60 / bpm * (1 + (e.v > 0.5 ? 1 : 0)));
        dur = std::min (dur, heardSeconds (*sl, L.role) * rate); // release, in buffer time
        const double base = tb * 4.0 + e.tick * ppqPerTick + (e.off / 1000 - sl->delay) * ppqPerSec;
        const int hits = e.hasRat ? e.rat.n : 1; const double stepSec = e.res * 60 / bpm / TPB;
        double tt = 0;
        for (int k = 0; k < hits; ++k)
        {
            Item it; it.ppq = base + tt * ppqPerSec; it.lane = e.lane; it.role = L.role; it.slice = sl; it.rate = rate; it.vel = sm == stepGhost ? e.v * 0.4 : e.v; it.bend = S.bend; it.bendSec = std::max (0.001, S.slopeMs / 1000);
            it.gain = gain * (e.hasRat ? 1 + (e.rat.velEnd - 1) * (k / (double) std::max (1, hits - 1)) : 1.0);
            it.startPos = off * sl->sampleRate; it.playLen = dur; it.texture = L.role == Role::Texture;
            queue.push_back (it);
            if (e.hasRat) tt += stepSec / hits * std::pow (1 + e.rat.pace, k);
        }
    }
    std::stable_sort (queue.begin(), queue.end(), [] (const Item& a, const Item& b) { return a.ppq < b.ppq; });
}

void Player::process (const Transport& t, float* left, float* right, int n)
{
    std::fill (left, left + n, 0.f); std::fill (right, right + n, 0.f);
    numHitsOut = 0;
    if (t.playing && ! presets.empty())
    {
        const double ppqPerSample = t.bpm / 60 / sr, ppq0 = t.ppq, ppq1 = ppq0 + n * ppqPerSample;
        if (! freezeOn) engine.bpm = t.bpm;
        if (! wasPlaying || std::abs (ppq0 - expectedPpq) > 1e-3)
        {   // started or jumped: reschedule from the bar we're in
            queue.clear();
            nextBar = (int64_t) std::floor (ppq0 / 4 + 1e-9);
            if (ppq0 - nextBar * 4.0 > 1e-6) ++nextBar; // a bar already under way plays from the next bar line
        }
        const double look = 0.06 * t.bpm / 60; // 60 ms ahead covers swing, nudges and onset compensation
        while (nextBar * 4.0 - look < ppq1) queueBar (nextBar++, t.bpm);
        size_t used = 0;
        for (; used < queue.size() && queue[used].ppq < ppq1; ++used)
            startVoice (queue[used], std::clamp ((int) std::floor ((queue[used].ppq - ppq0) / ppqPerSample), 0, n - 1));
        queue.erase (queue.begin(), queue.begin() + (long) used);
        expectedPpq = ppq1;
    }
    else if (wasPlaying) queue.clear();
    wasPlaying = t.playing;
    renderVoices (left, right, n);
    sampleClock += n;
}

void Player::setStepMod (int lane, int step, uint8_t mod)
{
    if (lane < 0 || step < 0 || step >= 64) return;
    if ((int) stepMods.size() <= lane) stepMods.resize ((size_t) lane + 1);
    auto& v = stepMods[(size_t) lane];
    if ((int) v.size() <= step) v.resize ((size_t) step + 1, stepNone);
    v[(size_t) step] = mod;
}

void Player::startVoice (const Item& it, int offset)
{
    if (it.lane >= 0 && it.slice)
    {
        lastHitId[(size_t) it.role] = it.slice->id; ++hitSerial[(size_t) it.role];
        if (numHitsOut < (int) hitsOut.size()) hitsOut[(size_t) numHitsOut++] = { it.role, offset, (float) it.vel, it.playLen / std::max (1e-6, it.rate) };
    }
    Voice* v = nullptr;
    for (auto& x : voices) if (! x.active) { v = &x; break; }
    if (! v) { v = &voices[0]; for (auto& x : voices) if (x.age < v->age) v = &x; }
    *v = Voice();
    v->active = true; v->lane = it.lane; v->role = it.role; v->slice = it.slice; v->pos = it.startPos; v->rate = it.rate;
    v->bendStart = it.bend; v->bendSec = it.bendSec; v->gain = it.gain; v->playLen = it.playLen / it.rate; v->delay = offset; v->age = ++ageCounter;
    if (it.texture) { duckTarget = 0.794; duckUntil = sampleClock + offset + (int64_t) (std::min (v->playLen, 2.0) * sr); }
}

void Player::renderVoices (float* L, float* R, int n)
{
    if ((int) busBuf[0].size() < n) for (auto& b : busBuf) b.assign ((size_t) n, 0.f); // host sent a bigger block than promised
    for (auto& b : busBuf) std::fill (b.begin(), b.begin() + n, 0.f);
    const double chokeCoef = std::exp (-1.0 / (0.008 * sr)), fadeLen = DECLICK;
    for (auto& v : voices)
    {
        if (! v.active) continue;
        const auto& d = v.slice->data; const double rsr = v.slice->sampleRate / sr;
        auto& out = busBuf[(size_t) v.role];
        for (int i = 0; i < n; ++i)
        {
            if (v.delay > 0) { --v.delay; continue; }
            if (! v.started)
            {   // choke: a new hit before 70% of the lane's last sound fades it (never a hard cut)
                v.started = true;
                for (auto& o : voices)
                    if (&o != &v && o.active && o.started && o.lane == v.lane && o.role == v.role && o.elapsed < 0.7 * o.playLen) o.choking = true;
            }
            const double tsec = v.elapsed;
            if (tsec >= v.playLen || v.pos >= (double) d.size() - 1) { v.active = false; break; }
            const double bend = v.bendStart != 0 && tsec < v.bendSec ? std::pow (2.0, v.bendStart / 12 * (1 - tsec / v.bendSec)) : 1.0;
            const size_t i0 = (size_t) v.pos; const double fr = v.pos - (double) i0;
            float s = (float) (d[i0] + (d[std::min (i0 + 1, d.size() - 1)] - d[i0]) * fr);
            double g = v.gain;
            const double toEnd = v.playLen - tsec; if (toEnd < fadeLen) g *= std::max (0.0, toEnd / fadeLen); // 1.5 ms de-click
            if (v.choking) { v.chokeGain *= chokeCoef; g *= v.chokeGain; if (v.chokeGain < 1e-4) { v.active = false; break; } }
            out[(size_t) i] += (float) (s * g);
            v.pos += v.rate * bend * rsr;
            v.elapsed += 1.0 / sr;
        }
    }
    const double duckDown = std::exp (-1.0 / (0.05 * sr)), duckUp = std::exp (-1.0 / (0.3 * sr));
    for (int i = 0; i < n; ++i)
    {
        if (sampleClock + i >= duckUntil) duckTarget = 1;
        duckGain = duckTarget < duckGain ? duckDown * duckGain + (1 - duckDown) * duckTarget : duckUp * duckGain + (1 - duckUp) * duckTarget;
        double kit = 0, tex = 0;
        for (int r = 0; r < numRoles; ++r)
        {
            float x = busBuf[(size_t) r][(size_t) i];
            if (fitOn) { x = buses[(size_t) r].filters.process (x); x = buses[(size_t) r].comp.process (x); }
            if (auto* so = separateOut[(size_t) r]) so[i] = x * 0.9f;
            if (r == (int) Role::Texture) tex += x; else kit += x;
        }
        const float m = master.process ((float) ((kit * duckGain + tex) * 0.9));
        L[i] += m; R[i] += m;
    }
}

void Player::audition (Role r, int rank)
{
    auto& P = pool (r); if (P.empty()) return;
    auto sl = P[(size_t) std::clamp (rank, 0, (int) P.size() - 1)];
    Item it; it.lane = -1 - (int) r; it.role = r; it.slice = sl; it.rate = baseRate (*sl, r); it.bend = sound[(size_t) r].bend; it.bendSec = std::max (0.001, sound[(size_t) r].slopeMs / 1000);
    it.gain = 0.9 * (fitOn ? sl->fitGain : 1.0) * sl->trimGain * std::pow (10.0, sound[(size_t) r].gainDb / 20); it.playLen = std::min (sl->seconds(), heardSeconds (*sl, r) * it.rate); it.texture = r == Role::Texture;
    startVoice (it, 0);
}

void Player::allNotesOff()
{
    for (auto& v : voices) v.active = false;
    queue.clear();
    for (auto& b : buses) b.filters.reset();
}
} // namespace nodal
