#include "Club.h"
#include "selecta/ClubPass.h"
#include <algorithm>
#include <cmath>

namespace nodal
{
static selecta::SoundKind kindOf (Role r)
{
    using K = selecta::SoundKind;
    static constexpr K k[numRoles] { K::Kick, K::Snare, K::Hat, K::Rim, K::Tom, K::Shaker, K::Texture };
    return k[(int) r];
}

std::string finishSlice (Slice& s, Role r, const Club& c, const Slice* layer, double span)
{
    std::string text;
    if (s.dry) { s.data = *s.dry; s.nat = s.dryNat; s.f0 = s.dryF0; s.delay = onsetDelaySeconds (s.data, s.sampleRate); s.dry = nullptr; }
    if (c.shapes() && r != Role::Texture && ! s.data.empty())
    {
        s.dry = std::make_shared<const std::vector<float>> (s.data); s.dryNat = s.nat; s.dryF0 = s.f0;
        selecta::Audio a; a.sampleRate = s.sampleRate; a.ch.push_back (std::move (s.data));
        const bool body = r == Role::Kick || r == Role::Snare;
        if (layer != nullptr && body && c.layer > 0.001f)
        {
            selecta::Audio l; l.sampleRate = layer->sampleRate; l.ch.push_back (layer->dry ? *layer->dry : layer->data);
            selecta::addLayer (a, l, -24.f + 24.f * c.layer);
        }
        selecta::ClubSettings cs; cs.filter = cs.level = cs.glue = false; cs.punch = c.punch; cs.sub = c.sub; cs.key = c.key;
        const auto rep = selecta::clubPass (a, kindOf (r), cs);
        s.data = std::move (a.ch[0]);
        const double ratio = std::pow (2.0, rep.shiftSemitones / 12);
        s.nat = std::min (s.dryNat / ratio, s.seconds()); if (s.f0 > 0) s.f0 *= ratio;
        normalizePeak (s.data, kRoleDb[(int) r], (size_t) std::max (1.0, s.nat * s.sampleRate));
        s.delay = onsetDelaySeconds (s.data, s.sampleRate);
        if (rep.shiftSemitones != 0) text += "tuned " + std::string (rep.shiftSemitones > 0 ? "+" : "") + std::to_string (std::lround (rep.shiftSemitones * 100)) + " cents to " + selecta::keyName (c.key);
        if (rep.subHz > 0) text += (text.empty() ? "" : ", ") + std::string ("sub at ") + std::to_string (std::lround (rep.subHz)) + " Hz";
    }
    measureForFit (s, r);
    s.clubLevel = c.level && r != Role::Texture;
    if (s.clubLevel)
    {
        selecta::Audio a; a.sampleRate = s.sampleRate; a.ch.push_back (s.data);
        RoleFilters f; f.prepare (r, s.sampleRate);
        for (auto& x : a.ch[0]) x = f.process (x);
        s.loudDb = selecta::loudestWindowDb (a);
    }
    applySpan (s, r, span);
    return text;
}
double clubTargetDb (Role r, double span) { return selecta::levelTargetDb (kindOf (r), span); }
}
