#pragma once
// Club Pass (shared) on Nodal's slices. Nodal already has its own role filters, compressors and Fit to role, so only the
// parts it lacks are used: tuning to a key, a sub and punch, a layer from the synth kit, and levelling by the loudest
// moment. All off by default, and then a slice is left bit for bit as it was.
#include "Kit.h"
#include <string>

namespace nodal
{
struct Club
{
    float punch = 0, sub = 0, layer = 0;   // 0..1
    int key = -1;                          // -1 off, 0-11 minor, 12-23 major (selecta::keyName)
    bool level = false;                    // Fit to role levels by the loudest 30 ms instead of the body's average
    bool shapes() const { return punch > 0.001f || sub > 0.001f || layer > 0.001f || key >= 0; }
    bool operator== (const Club&) const = default;
};
/** Finishes a slice for the kit: Club Pass, then the Fit to role measurements and level. Safe to call again with other
    settings: it always starts from the sound before Club Pass. `layer` = the synth sound to put under it, or null.
    Returns what it did in plain words, or an empty string. */
std::string finishSlice (Slice& s, Role r, const Club& c, const Slice* layer, double span);
}
