// The processor's side of the shared Selecta modules: scenes and morph, undo, live edits, MIDI routes and drag-out,
// Club Pass and the Start here list. PluginProcessor.cpp holds the audio block and the original Nodal.
#include "PluginProcessor.h"

using namespace nodal;

namespace
{
const char* kRoleKeys[] = { "kick", "snare", "hat", "rim", "bell", "shaker", "texture" };
const char* kMacroIds[] = { "density", "complexity", "mutation", "memory", "variety", "dynamics", "feel", "ornament", "texture" };
const int kMemLens[] = { 1, 2, 3, 4, 5, 7, 8 };
const int kPhrases[] = { 0, 8, 16, 32 };
template <typename T> juce::String join (const std::vector<T>& v) { juce::String s; for (size_t i = 0; i < v.size(); ++i) s << (i ? " " : "") << (T) v[i]; return s; }
template <typename T> std::vector<T> split (const juce::var& v)
{
    std::vector<T> o;
    for (auto& t : juce::StringArray::fromTokens (v.toString(), " ", "")) if (t.isNotEmpty()) o.push_back ((T) t.getDoubleValue());
    return o;
}
}

// ---- scenes, morph, phrase ----------------------------------------------------------------------------------------
selecta::PhraseLock NodalProcessor::phraseLock() const
{
    selecta::PhraseLock l; l.bars = kPhrases[appliedPhrase];
    l.landing = appliedLanding ? selecta::Landing::Cadence : selecta::Landing::Cut;
    return l;
}
int64_t NodalProcessor::changeBar() const
{
    if (apvts.getRawParameterValue ("changeAt")->load() < 0.5f) return INT64_MIN;
    return phraseLock().next (player.nextTransportBar() * BAR, selecta::Quantize::Phrase) / BAR;
}

NodalProcessor::Scene NodalProcessor::readScene (int salt) const
{
    auto v = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
    Scene k; k.filled = true; k.salt = salt;
    k.preset = (int) v ("preset"); k.seed = (int) v ("seed"); k.memLen = juce::jlimit (0, 6, (int) v ("memLen")); k.swing = v ("swing");
    for (int i = 0; i < 9; ++i) k.macros[(size_t) i] = v (kMacroIds[i]);
    for (int r = 0; r < numRoles; ++r)
    {
        k.gain[(size_t) r] = v (juce::String ("gain_") + kRoleKeys[r]);
        if (v (juce::String ("mute_") + kRoleKeys[r]) > 0.5f) k.mutes |= (uint8_t) (1u << r);
    }
    if (v ("mute_tops") > 0.5f) k.mutes |= 0x80;
    return k;
}
Macros NodalProcessor::macrosOf (const Scene& k)
{
    Macros m;
    double* to[] = { &m.density, &m.complexity, &m.mutation, &m.memory, &m.variety, &m.dynamics, &m.feel, &m.ornament, &m.texture };
    for (int i = 0; i < 9; ++i) *to[i] = k.macros[(size_t) i];
    if (std::abs (m.memory) < 0.08) m.memory = 0; // centre detent: locked
    m.memLen = kMemLens[k.memLen];
    return m;
}

void NodalProcessor::storeScene (int slot)
{
    if (slot < 0 || slot >= 8) return;
    const auto live = snapshot().live;
    sceneBank[(size_t) slot] = readScene (live ? live->salt : 0);
    liveScenes.publish (std::make_unique<Scenes> (sceneBank));
}
void NodalProcessor::playScene (const Scene& k) { post ([this, k] (Player&) { requestScene (k); }); }

// Audio thread from here
void NodalProcessor::requestScene (const Scene& k)
{
    if (! wasPlayingFlag) { sceneWaiting = false; landScene (k, 0, false); return; }
    waitingScene = k; sceneWaiting = true; sceneDue = changeBar();
}
void NodalProcessor::landScene (const Scene& k, int64_t bar, bool playing)
{
    auto& E = player.engine;
    player.cancelPendingPreset(); presetResetWaiting = false;
    E.macros = applied = macrosOf (k);
    if (k.preset != player.currentPreset()) { if (playing) player.queuePreset (k.preset, bar, true); else player.loadPresetNow (k.preset, true); }
    appliedPreset = k.preset;
    if (k.seed != E.seed) E.truncateStates (0);
    E.seed = appliedSeed = k.seed; E.salt = k.salt; E.swing = k.swing;
    appliedMutes = k.mutes;
    if (playing) player.setRoleMutesAt (k.mutes, bar); else player.setRoleMutes (k.mutes);
    for (int r = 0; r < numRoles; ++r) player.sound[(size_t) r].gainDb = k.gain[(size_t) r];
    player.invalidateFuture (true);
    poolsDirty = true;
    land (k);
}
void NodalProcessor::land (const Scene& k)
{
    const juce::SpinLock::ScopedLockType l (snapLock);
    held = k; atLanding = readScene (k.salt); ++syncAsked;
}
// Until the knobs have caught up, a landed scene plays, except where a control has moved since: automation in a bounce,
// where the message thread may be far behind, still counts.
NodalProcessor::Scene NodalProcessor::follow (const Scene& held, const Scene& then, const Scene& now)
{
    Scene k = held;
    const auto take = [] (auto& to, const auto& was, const auto& is) { if (is != was) to = is; };
    take (k.preset, then.preset, now.preset); take (k.seed, then.seed, now.seed); take (k.memLen, then.memLen, now.memLen); take (k.swing, then.swing, now.swing); take (k.mutes, then.mutes, now.mutes);
    for (size_t i = 0; i < 9; ++i) take (k.macros[i], then.macros[i], now.macros[i]);
    for (size_t i = 0; i < (size_t) numRoles; ++i) take (k.gain[i], then.gain[i], now.gain[i]);
    return k;
}
void NodalProcessor::updateMorphTarget()
{
    Player::MorphTarget t;
    if (scenesNow != nullptr && morphTo >= 0 && morphTo < 8 && (*scenesNow)[(size_t) morphTo].filled)
    {
        const auto& k = (*scenesNow)[(size_t) morphTo];
        t.on = true; t.preset = k.preset; t.seed = k.seed; t.salt = k.salt; t.macros = macrosOf (k); t.swing = k.swing; t.muted = k.mutes;
        for (int r = 0; r < numRoles; ++r) t.gainDb[(size_t) r] = k.gain[(size_t) r];
    }
    player.setMorphTarget (t);
}
// Message thread again

juce::String NodalProcessor::morphTargetText() const
{
    const int t = juce::jlimit (0, 7, (int) apvts.getRawParameterValue ("morphTo")->load());
    if (! sceneBank[(size_t) t].filled) return "Snapshot " + juce::String (t + 1) + " is empty. Turn on Store, then click " + juce::String (t + 1) + ", to give Morph and Hold somewhere to go.";
    return "Morph and Hold go to snapshot " + juce::String (t + 1) + " (" + juce::String::fromUTF8 (presetList[(size_t) sceneBank[(size_t) t].preset].name.c_str()) + ").";
}

// ---- undo ----------------------------------------------------------------------------------------------------------
NodalProcessor::EditState NodalProcessor::captureEdit()
{
    EditState e; e.live = snapshot().live;
    for (auto& id : undoIds) e.values.push_back (apvts.getParameter (id)->getValue());
    return e;
}
void NodalProcessor::adoptEdit (const EditState& e)
{
    editAt = 0;
    auto* preset = apvts.getParameter ("preset");
    const int to = (int) std::lround (preset->convertFrom0to1 (e.values[(size_t) undoIds.indexOf ("preset")]));
    if (to != (int) std::lround (preset->convertFrom0to1 (preset->getValue()))) keepPreset = to;
    if (e.live) liveIn.publish (std::make_unique<std::shared_ptr<const LiveEdits>> (std::make_shared<const LiveEdits> (*e.live)));
    for (int i = 0; i < undoIds.size(); ++i)
        if (auto* p = apvts.getParameter (undoIds[i]); std::abs (p->getValue() - e.values[(size_t) i]) > 1e-6f) p->setValueNotifyingHost (e.values[(size_t) i]);
}
void NodalProcessor::markEdit (const juce::String& what) { editName = what; editAt = juce::jmax (1u, juce::Time::getMillisecondCounter()); }
void NodalProcessor::undo()
{
    if (! history) return;
    if (editAt != 0) { editAt = 0; history->commit (captureEdit(), editName.toStdString()); }   // an edit still settling is undone, not skipped
    if (history->canUndo()) adoptEdit (*history->undo());
}
void NodalProcessor::redo() { if (history && history->canRedo()) adoptEdit (*history->redo()); }
void NodalProcessor::audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int) { if (juce::MessageManager::existsAndIsCurrentThread()) ++gesturesOpen; }
void NodalProcessor::audioProcessorParameterChangeGestureEnd (juce::AudioProcessor*, int i)
{
    if (! juce::MessageManager::existsAndIsCurrentThread()) return;
    gesturesOpen = std::max (0, gesturesOpen - 1);
    if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (getParameters()[i]); p != nullptr && undoIds.contains (p->paramID)) markEdit (p->getName (64));
}

// ---- live edits in the project ---------------------------------------------------------------------------------------
juce::ValueTree NodalProcessor::liveToTree (const LiveEdits& v)
{
    juce::ValueTree t ("steps");   // the name 0.9 used, so either version reads the other's step changes
    t.setProperty ("preset", v.preset, nullptr).setProperty ("salt", v.salt, nullptr).setProperty ("origin", (juce::int64) v.origin, nullptr);
    for (size_t i = 0; i < v.stepMods.size(); ++i)
    {
        juce::String row; for (auto m : v.stepMods[i]) row << (int) m;
        t.setProperty (juce::Identifier ("l" + juce::String ((int) i)), row, nullptr);
    }
    auto flags = [] (const std::vector<bool>& b) { juce::String s; for (bool x : b) s << (x ? "1" : "0"); return s; };
    t.setProperty ("mutes", flags (v.mutes), nullptr).setProperty ("solos", flags (v.solos), nullptr);
    for (auto& [lane, k] : v.locks)
    {
        const auto& s = k.st;
        juce::ValueTree c ("lock"); c.setProperty ("lane", lane, nullptr).setProperty ("len", s.len, nullptr).setProperty ("rot", s.rot, nullptr).setProperty ("k", s.k, nullptr)
            .setProperty ("clave", s.clave, nullptr).setProperty ("walk", s.walk, nullptr).setProperty ("hasPP", s.hasPP, nullptr).setProperty ("pp", join (s.pp), nullptr)
            .setProperty ("anchor", join (s.anchor), nullptr).setProperty ("gf", join (s.gf), nullptr).setProperty ("ca", join (s.ca), nullptr);
        t.appendChild (c, nullptr);
    }
    std::map<int, const Override*> last; for (auto& o : v.overrides) last[o.lane] = &o;
    for (auto& [lane, o] : last)
    {
        juce::ValueTree c ("commit"); c.setProperty ("lane", lane, nullptr).setProperty ("pp", join (o->pp), nullptr).setProperty ("gf", join (o->gf), nullptr);
        t.appendChild (c, nullptr);
    }
    for (auto& f : v.forced)
    {
        juce::ValueTree c ("remix"); c.setProperty ("bar", f.bar, nullptr).setProperty ("salt", f.salt, nullptr);
        t.appendChild (c, nullptr);
    }
    return t;
}
std::shared_ptr<const NodalProcessor::LiveEdits> NodalProcessor::liveFromTree (const juce::ValueTree& t)
{
    auto v = std::make_shared<LiveEdits>();
    v->preset = t["preset"]; v->salt = t["salt"]; v->origin = (juce::int64) t["origin"];
    for (int i = 0; i < 32; ++i)
    {
        const auto row = t[juce::Identifier ("l" + juce::String (i))].toString();
        std::vector<uint8_t> r; for (auto ch : row) r.push_back ((uint8_t) juce::jlimit (0, 3, (int) (ch - '0')));
        v->stepMods.push_back (r);
    }
    for (auto ch : t["mutes"].toString()) v->mutes.push_back (ch == '1');
    for (auto ch : t["solos"].toString()) v->solos.push_back (ch == '1');
    // A lock or a commit holds from the first bar of a reopened project
    for (auto c : t)
    {
        const int lane = c["lane"];
        if (c.hasType ("lock") && lane >= 0)
        {
            LockState k; auto& s = k.st; s.len = c["len"]; s.rot = c["rot"]; s.k = c["k"]; s.clave = juce::jlimit (0, 3, (int) c["clave"]); s.walk = c["walk"]; s.hasPP = c["hasPP"];
            s.pp = split<double> (c["pp"]); s.anchor = split<double> (c["anchor"]); s.gf = split<int> (c["gf"]); s.ca = split<int> (c["ca"]);
            if (s.gf.size() == s.pp.size()) v->locks[lane] = k;
        }
        else if (c.hasType ("commit") && lane >= 0)
        {
            Override o; o.lane = lane; o.pp = split<double> (c["pp"]); o.gf = split<int> (c["gf"]);
            if (! o.pp.empty() && o.gf.size() == o.pp.size()) v->overrides.push_back (o);
        }
        else if (c.hasType ("remix")) if (const int bar = c["bar"]; bar >= 0) v->forced.push_back ({ bar, c["salt"] });
    }
    return v;
}

// ---- MIDI ------------------------------------------------------------------------------------------------------------
const std::array<selecta::Role, numRoles>& NodalProcessor::sharedRoles()
{
    using R = selecta::Role;
    static const std::array<R, numRoles> r { R::Kick, R::Snare, R::ClosedHat, R::Rim, R::Tom, R::Shaker, R::Texture };
    return r;
}
NodalProcessor::Routes NodalProcessor::defaultRoutes()
{
    Routes r {};
    for (int i = 0; i < numRoles; ++i) r[(size_t) i].note = midiNoteFor (i);
    return r;
}
void NodalProcessor::setRoutes (const Routes& r) { routing = r; liveRoutes.publish (std::make_unique<Routes> (r)); }
juce::StringArray NodalProcessor::learnable()
{
    juce::StringArray ids;
    for (auto* m : kMacroIds) ids.add (m);
    ids.addArray ({ "swing", "morph", "hold", "latch", "snapshot", "freeze" });
    for (auto* k : kRoleKeys) ids.add (juce::String ("mute_") + k);
    ids.add ("mute_tops");
    for (auto* k : kRoleKeys) ids.add (juce::String ("gain_") + k);
    ids.addArray ({ "punch", "sub", "layer" });
    return ids;
}
juce::File NodalProcessor::makeClip (int bars)
{
    capture.drain();
    auto take = capture.lastBars (bars);
    if (take.bars == 0) return {};
    // Nodal may run at a multiple of the DAW's tempo (Rate); the clip is written in the DAW's time
    const double slow = 1.0 / rateMultiplier (hostIsDriving() ? (int) apvts.getRawParameterValue ("rate")->load() : 8);
    for (auto& h : take.hits) { const double at = h.time() * slow; h.tick = (int64_t) std::llround (at); h.offset = 0; h.length = std::max (1, (int) std::lround (h.length * slow)); }
    selecta::ClipOptions o; const auto s = snapshot();
    o.name = "Nodal"; o.bpm = juce::jlimit (20.0, 400.0, s.bpm * slow); o.lengthTicks = std::max<int64_t> (1, (int64_t) std::llround ((double) take.bars * BAR * slow));
    const auto name = "Nodal " + juce::String::fromUTF8 (presetList[(size_t) juce::jlimit (0, (int) presetList.size() - 1, s.preset)].name.c_str()) + " " + juce::String (take.bars) + (take.bars == 1 ? " bar" : " bars");
    return selecta::host::writeClipFile (selecta::writeMidiClip (take.hits, std::span<const selecta::LaneRoute> (routing.data(), (size_t) numRoles), o), name, "Nodal Selecta MIDI");
}

// ---- Club Pass -------------------------------------------------------------------------------------------------------
Club NodalProcessor::clubSettings() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    Club c; c.punch = v ("punch"); c.sub = v ("sub"); c.layer = v ("layer"); c.key = (int) v ("clubKey") - 1; c.level = v ("clubLevel") > 0.5f;
    return c;
}
SlicePtr NodalProcessor::layerFor (int role) { const std::lock_guard<std::mutex> l (mtLock); auto& P = mtSynth[(size_t) role]; return P.empty() ? nullptr : P[0]; }
void NodalProcessor::finish (Slice& s, int role, bool rec)
{
    const auto layer = rec ? layerFor (role) : nullptr;
    finishSlice (s, (Role) role, clubSettings(), layer.get(), apvts.getRawParameterValue ("span")->load());
}
void NodalProcessor::startClubPass (const Club& c)
{
    struct T : juce::Thread
    {
        NodalProcessor& o; Club c;
        T (NodalProcessor& p, Club k) : juce::Thread ("Nodal club pass"), o (p), c (k) {}
        void run() override
        {
            juce::StringArray said;
            for (const bool rec : { false, true })
                for (int r = 0; r < numRoles; ++r)
                {
                    if (threadShouldExit()) return;
                    if ((Role) r == Role::Texture) continue;       // textures are left as recorded
                    Pool from; { const std::lock_guard<std::mutex> l (o.mtLock); from = (rec ? o.mtRec : o.mtSynth)[(size_t) r]; }
                    const auto layer = rec ? o.layerFor (r) : nullptr;
                    std::vector<std::pair<SlicePtr, SlicePtr>> swaps;
                    for (size_t i = 0; i < from.size(); ++i)
                    {
                        if (threadShouldExit()) return;
                        auto s = std::make_shared<Slice> (*from[i]);
                        const auto text = finishSlice (*s, (Role) r, c, layer.get(), o.apvts.getRawParameterValue ("span")->load());
                        if (i == 0 && ! text.empty() && rec == (o.apvts.getRawParameterValue ("kitRec")->load() > 0.5f)) said.add (juce::String (roleName ((Role) r)) + " " + juce::String (text));
                        swaps.push_back ({ from[i], s });
                    }
                    auto swap = [swaps] (Pool& P) { for (auto& x : P) for (auto& [a, b] : swaps) if (x == a) { x = b; break; } };
                    { const std::lock_guard<std::mutex> l (o.mtLock); swap ((rec ? o.mtRec : o.mtSynth)[(size_t) r]); }
                    o.post ([swap, rec, r] (Player& pl) { swap ((rec ? pl.rec : pl.synth)[(size_t) r]); pl.spanChanged(); });
                }
            const std::lock_guard<std::mutex> l (o.statusLock);
            o.clubText = said.joinIntoString (". ");
        }
    };
    clubDone = c;
    clubThread = std::make_unique<T> (*this, c);
    clubThread->startThread();
}

// ---- Start here --------------------------------------------------------------------------------------------------------
const std::vector<NodalProcessor::StartPick>& NodalProcessor::startPicks()
{
    if (! picks.empty()) return picks;
    std::vector<StartPick> all; std::vector<selecta::PresetFacts> facts;
    for (int i = 0; i < (int) presetList.size(); ++i)
    {
        StartPick best;
        for (const float density : { 0.f, 0.15f, 0.3f, 0.45f, 0.6f })
        {
            Engine e; e.load (presetList[(size_t) i]); e.macros.resetPresetStart(); e.macros.density = density;
            std::vector<selecta::Hit> hits; std::set<int> lanes; auto& f = best.facts; f = {};
            constexpr int bars = 8;
            for (int b = 0; b < bars; ++b)
                for (auto& ev : e.render (b).events)
                {
                    const int role = (int) e.lanes()[(size_t) ev.lane].role;
                    hits.push_back ({ (int64_t) b * BAR + ev.tick, 0, role, (float) (ev.v * 127), 100 }); lanes.insert (ev.lane);
                    f.hasKick |= role == 0; f.hasBackbeat |= role == 1;
                }
            f.index = i; f.name = presetList[(size_t) i].name; f.family = presetList[(size_t) i].bank; f.bpm = presetList[(size_t) i].bpm;
            f.hitsPerBar = (double) hits.size() / bars; f.lanesUsed = (int) lanes.size(); f.floorScore = selecta::readFloor (hits, sharedRoles(), bars).score;
            best.density = density;
            if (f.hitsPerBar >= selecta::kStartMinHits + 2) break;
        }
        all.push_back (best); facts.push_back (best.facts);
    }
    for (int i : selecta::startHere (facts, 8)) picks.push_back (all[(size_t) i]);
    return picks;
}
void NodalProcessor::startWith (int preset)
{
    for (auto& p : startPicks())
        if (p.facts.index == preset)
        {
            const Macros m; Scene k = readScene (0);
            k.preset = preset; k.swing = (float) presetList[(size_t) preset].swing; k.mutes = 0; k.memLen = 3;
            k.macros = { p.density, (float) m.complexity, (float) m.mutation, (float) m.memory, (float) m.variety, (float) m.dynamics, (float) m.feel, (float) m.ornament, (float) m.texture };
            playScene (k); markEdit ("Start here");
        }
}
