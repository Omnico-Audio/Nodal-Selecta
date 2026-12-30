#include "PluginEditor.h"
#include "BinaryData.h"

using namespace nodal;
static juce::String U8 (const char* t) { return juce::String::fromUTF8 (t); }
static const juce::String DOT = U8 (" \xc2\xb7 ");

// Triangle tilt for a slice's rank in its pool: main slice upright, alternatives lean right/left by 14° steps
static float tiltDeg (int k) { return k <= 0 ? 0.f : (float) ((k % 2 ? 1 : -1) * ((k + 1) / 2) * 14); }
static juce::Path triangle (float cx, float cy, float d, float deg)
{
    juce::Path p;
    p.addTriangle (cx, cy - d * 0.46f, cx + d * 0.48f, cy + d * 0.42f, cx - d * 0.48f, cy + d * 0.42f);
    p.applyTransform (juce::AffineTransform::rotation (juce::degreesToRadians (deg), cx, cy));
    return p;
}
static const char* kResName (int res)
{
    switch (res) { case 840: return "1/4"; case 420: return "1/8"; case 210: return "1/16"; case 105: return "1/32"; case 280: return "1/8T";
                   case 140: return "1/16T"; case 168: return "1/16Q"; case 120: return "1/16S"; default: return ""; }
}
static juce::String clockText (double sec)   // m:ss.cc
{
    const int cs = (int) std::lround (std::max (0.0, sec) * 100);
    return juce::String (cs / 6000) + ":" + juce::String ((cs / 100) % 60).paddedLeft ('0', 2) + "." + juce::String (cs % 100).paddedLeft ('0', 2);
}
static juce::String fmtMs (double ms) { return ms < 1000 ? juce::String ((int) std::lround (ms)) + " ms" : juce::String (ms / 1000, ms < 9995 ? 2 : 1) + " s"; }

//==============================================================================
NodalLookAndFeel::NodalLookAndFeel()
{
    setDefaultSansSerifTypefaceName (NCol::mono());
    setColour (juce::ResizableWindow::backgroundColourId, NCol::bg);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0d0e0b));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff15292d));
    setColour (juce::PopupMenu::highlightedTextColourId, NCol::acc);
    setColour (juce::PopupMenu::textColourId, NCol::ink);
    setColour (juce::PopupMenu::headerTextColourId, NCol::mute);
    setColour (juce::ComboBox::textColourId, NCol::ink);
    setColour (juce::Label::textColourId, NCol::ink);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff111411));
    setColour (juce::TooltipWindow::textColourId, NCol::ink);
    setColour (juce::TooltipWindow::outlineColourId, NCol::beat);
    setColour (juce::Slider::textBoxTextColourId, NCol::ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0d0e0b));
    setColour (juce::TextEditor::textColourId, NCol::ink);
    setColour (juce::TextEditor::highlightColourId, juce::Colour (0xff15292d));
    setColour (juce::CaretComponent::caretColourId, NCol::acc);
}
void NodalLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool, bool)
{
    const float fl = (float) b.getProperties().getWithDefault ("flash", 0.0);
    if (fl > 0.01f)
    {   // a kit slice that just played: lights up in its role's colour
        g.setColour (juce::Colour ((juce::uint32) (juce::int64) b.getProperties()["flashCol"]).withAlpha (0.25f + 0.6f * fl));
        g.fillRect (b.getLocalBounds().toFloat().reduced (1.f, 3.f));
        if (! b.getToggleState()) return;
    }
    if ((bool) b.getProperties()["chip"] && b.getToggleState()) { g.setColour (NCol::acc); g.fillRect (b.getLocalBounds().toFloat().reduced (1.f, 3.f)); }
}
void NodalLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool down)
{
    const bool chip = b.getProperties()["chip"], bare = chip || (bool) b.getProperties()["bare"], on = b.getToggleState();
    juce::Colour c = on ? (chip ? juce::Colours::black : NCol::acc) : ((bool) b.getProperties()["hi"] ? NCol::ink : NCol::ink2);
    if (over && ! on) c = NCol::ink;
    if (down) c = NCol::acc;
    if (! b.isEnabled()) c = NCol::mute.withAlpha (0.55f);
    g.setColour (c);
    g.setFont (NCol::font ((float) b.getProperties().getWithDefault ("size", 12.f)));
    const auto t = b.getButtonText();
    auto r = b.getLocalBounds();
    if (chip && (int) b.getProperties().getWithDefault ("rank", -1) >= 0)
    {   // slice number with its triangle at the tilt it plays at
        const int rank = b.getProperties()["rank"];
        g.fillPath (triangle ((float) r.getX() + 9.f, (float) r.getCentreY(), 7.f, tiltDeg (rank)));
        r.removeFromLeft (14);
        g.drawText (t, r, juce::Justification::centredLeft);
        return;
    }
    g.drawFittedText (bare ? t : "[" + t + "]", r.reduced (1, 0), juce::Justification::centred, 1);
}
void NodalLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    g.setColour (box.isMouseOver (true) ? NCol::ink : NCol::mute);
    g.setFont (NCol::font (13.f));
    g.drawText (U8 ("\xe2\x96\xbe"), w - 14, 0, 14, h, juce::Justification::centredRight);
}
void NodalLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    l.setBounds (0, 0, box.getWidth() - 16, box.getHeight());
    l.setFont (NCol::font (13.f));
    l.setColour (juce::Label::textColourId, NCol::ink);
}
juce::Label* NodalLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::textColourId, NCol::ink);
    l->setFont (NCol::font ((float) s.getProperties().getWithDefault ("size", 13.f)));
    l->setJustificationType (juce::Justification::centredLeft);
    return l;
}

//==============================================================================
Encoder::Encoder (juce::RangedAudioParameter& p, juce::String l, bool bi, std::function<juce::String (float)> f, float r)
    : param (p), attach (p, [this] (float) { repaint(); }), label (std::move (l)), bipolar (bi), fmt (std::move (f)), reset (r)
{
    attach.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}
void Encoder::paint (juce::Graphics& g)
{
    const bool compact = small > 0;
    auto b = getLocalBounds();
    const float shown = displayValue ? displayValue() : param.convertFrom0to1 (param.getValue());
    g.setFont (NCol::font (compact ? 10.f : 11.f));
    g.setColour (NCol::mute);
    g.drawText (label, b.removeFromTop (compact ? 14 : 18), juce::Justification::centredLeft);
    g.setColour (compact ? NCol::ink2 : NCol::ink);
    g.setFont (NCol::font (compact ? 11.f : 15.f));
    g.drawText (fmt (param.convertFrom0to1 (param.getValue())), getLocalBounds().removeFromTop (compact ? 14 : 18), juce::Justification::centredRight);
    const float th = compact ? 4.f : 6.f, y = (float) getHeight() - (compact ? 6.f : 8.f);
    const auto tr = juce::Rectangle<float> (0, y - th / 2, (float) getWidth(), th);
    g.setColour (NCol::track); g.fillRoundedRectangle (tr, th / 2);
    for (float dt : detents)
    {   // notch marks above the track
        const float dx = param.convertTo0to1 (dt) * (float) getWidth();
        g.setColour (std::abs (dt) < 1e-3f ? NCol::mute : NCol::beat);
        g.fillRect (juce::Rectangle<float> (1.f, 3.f).withCentre ({ dx, tr.getY() - 3.f }));
    }
    const float pos = param.convertTo0to1 (shown) * (float) getWidth();
    const float a = bipolar ? juce::jmin (pos, getWidth() * 0.5f) : 0.f, e = bipolar ? juce::jmax (pos, getWidth() * 0.5f) : pos;
    g.setColour (NCol::acc); g.fillRoundedRectangle (juce::Rectangle<float> (a, tr.getY(), juce::jmax (0.f, e - a), th), th / 2);
    g.setColour (dragging ? NCol::acc : NCol::ink);
    g.fillRect (juce::Rectangle<float> (2.f, compact ? 10.f : 14.f).withCentre ({ juce::jlimit (1.f, getWidth() - 1.f, pos), tr.getCentreY() }));
}
void Encoder::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    startNorm = param.convertTo0to1 (displayValue ? displayValue() : param.convertFrom0to1 (param.getValue()));
    dragging = true; attach.beginGesture(); repaint();
}
void Encoder::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const float d = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY());
    const float n = juce::jlimit (0.f, 1.f, startNorm + d / 220.f * (e.mods.isShiftDown() ? 0.2f : 1.f));
    float v = param.convertFrom0to1 (n);
    for (float dt : detents) if (std::abs (v - dt) < detentWidth) { v = dt; break; }   // slight notch: sticks for a moment
    attach.setValueAsPartOfGesture (v);
}
void Encoder::mouseUp (const juce::MouseEvent&) { if (dragging) { dragging = false; attach.endGesture(); repaint(); } }
void Encoder::mouseDoubleClick (const juce::MouseEvent&) { attach.setValueAsCompleteGesture (reset); }
void Encoder::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const float n = juce::jlimit (0.f, 1.f, param.getValue() + (w.deltaY + w.deltaX) * 0.05f);
    attach.setValueAsCompleteGesture (param.convertFrom0to1 (n));
}

//==============================================================================
void GridView::paint (juce::Graphics& g)
{
    const int W = getWidth(), tx = labelW, tw = W - labelW;
    g.setFont (NCol::font (10.f));
    for (int i = 0; i < 16; ++i)
    {
        g.setColour (i % 4 ? NCol::mute : NCol::ink2);
        g.drawText (juce::String (i + 1), juce::Rectangle<float> (tx + (i + 0.5f) / 16 * tw - 12, 0, 24, (float) rulerH), juce::Justification::centred);
    }
    const auto* hb = ed.heard;
    if (! hb || ! hb->render || ! hb->lanes)
    {
        g.setColour (NCol::mute); g.setFont (NCol::font (12.f));
        g.drawText (ed.isStandalone() ? "Press [ PLAY ] or Space." : "Start your DAW's transport to play.", getLocalBounds().withTrimmedTop (rulerH), juce::Justification::centred);
        return;
    }
    const auto& lanes = *hb->lanes;
    const auto& R = *hb->render;
    const bool live = ! hb->frozen || hb->preset == ed.snap.preset;
    std::map<int, std::vector<const Event*>> evByLane;
    for (auto& e : R.events) evByLane[e.lane].push_back (&e);
    for (size_t i = 0; i < lanes.size() && i < R.cells.size(); ++i)
    {
        const auto& L = lanes[i]; const int role = (int) L.role;
        const float y = (float) (rulerH + (int) i * rowH), cy = y + rowH * 0.5f;
        const auto col = NCol::role (role);
        // label column
        g.setColour (col); g.fillRect (juce::Rectangle<float> (0, cy - 3, 6, 6));
        g.setColour (i == 0 ? NCol::ink : NCol::ink2); g.setFont (NCol::font (13.f, i == 0));
        g.drawText (roleName (L.role), 14, (int) y, 78, rowH, juce::Justification::centredLeft);
        const auto& ids = ed.snap.poolIds[(size_t) role]; const auto& names = ed.snap.poolNames[(size_t) role];
        g.setColour (NCol::mute); g.setFont (NCol::font (11.f));
        if (! ids.empty()) g.drawText ("s" + juce::String (ids[0]) + DOT + U8 (names[0].c_str()), 92, (int) y, 78, rowH, juce::Justification::centredLeft, true);
        const int spb = BAR / L.res;
        g.drawText (juce::String (kResName (L.res)) + (L.len != spb ? U8 ("\xc2\xb7") + juce::String (L.len) : juce::String()), 172, (int) y, 44, rowH, juce::Justification::centredLeft);
        static const char* btn[] = { "\xe2\x80\xb9", "\xe2\x80\xba", "Lock", "Mute", "Solo" };
        for (int k = 0; k < 5; ++k)
        {
            bool on = false;
            if (live && k == 2 && i < ed.snap.locks.size()) on = ed.snap.locks[i];
            if (live && k == 3 && i < ed.snap.mutes.size()) on = ed.snap.mutes[i];
            if (live && k == 4 && i < ed.snap.solos.size()) on = ed.snap.solos[i];
            g.setColour (on ? NCol::acc : NCol::ink2);
            g.drawText (U8 (btn[k]), laneButtonAt (k).translated (0, (int) y), juce::Justification::centred);
        }
        // steps
        const auto& lc = R.cells[i];
        const double heardSec = ed.heardSeconds (role), stepSec = L.res * 60.0 / juce::jmax (40.0, ed.snap.bpm) / TPB, ring = heardSec / stepSec;
        std::map<int, const Event*> evAt; for (auto* e : evByLane[(int) i]) evAt[e->tick / L.res] = e;
        const float stepW = (float) tw / lc.spb;
        for (int j = 0; j < (int) lc.cells.size(); ++j)
        {
            const auto& c = lc.cells[(size_t) j];
            const float x = tx + (j + 0.5f) * stepW;
            const uint8_t sm = live && i < ed.snap.stepMods.size() && j < (int) ed.snap.stepMods[i].size() ? ed.snap.stepMods[i][(size_t) j] : 0;
            if (sm != 0)
            {   // a step you changed: a small mark under it (x = muted, g = ghost, - = deleted)
                g.setColour (NCol::acc.withAlpha (0.8f)); g.setFont (NCol::font (9.f));
                g.drawText (sm == 1 ? "x" : sm == 2 ? "g" : "-", juce::Rectangle<float> (x - 6, cy + rowH * 0.5f - 11, 12, 10), juce::Justification::centred);
            }
            if (c.hit && sm == 3) continue;               // deleted: not drawn, not played
            if (c.hit && sm == 1)
            {   // muted: an outline, so you can see what would play
                const auto it = evAt.find (j);
                const float d = (float) std::round (9 + 10 * (it != evAt.end() ? it->second->v : 0.7));
                g.setColour (col.withAlpha (0.5f)); g.strokePath (triangle (x, cy, d, 0), juce::PathStrokeType (1.f));
                continue;
            }
            if (c.hit)
            {
                auto it = evAt.find (j);
                const double v = it != evAt.end() ? it->second->v : 0.7;
                const int rank = it != evAt.end() ? ed.rankFor (*it->second, role) : 0;
                const float d = (float) std::round (9 + 10 * v);
                int nxt = (int) lc.cells.size(); for (int k = j + 1; k < (int) lc.cells.size(); ++k) if (lc.cells[(size_t) k].hit) { nxt = k; break; }
                const double len = std::min ({ ring, (double) (nxt - j), lc.spb - j - 0.5 });
                if (len > 0.6)
                {   // dotted trail: how long the sound is heard
                    const float t0 = x + d * 0.5f + 4.f, t1 = x + (float) len * stepW - d * 0.5f;
                    for (float t = t0; t < t1; t += 5.f) { g.setColour (col.withAlpha (0.55f)); g.fillRect (juce::Rectangle<float> (t, cy - 1.f, 2.f, 2.f)); }
                }
                g.setColour (col.withAlpha (c.ghost || sm == 2 ? 0.5f : 1.f));
                g.fillPath (triangle (x, cy, sm == 2 ? d * 0.7f : d, tiltDeg (rank)));
            }
            else if (c.p > 0.02)
            {
                const float d = (float) std::round (3 + 5 * c.p);
                g.setColour (col.withAlpha (0.38f)); g.fillPath (triangle (x, cy, d, 0));
            }
            else
            {
                g.setColour (((j * L.res) % 840) == 0 ? NCol::beat : NCol::faint);
                g.fillRect (juce::Rectangle<float> (3, 3).withCentre ({ x, cy }));
            }
        }
    }
    if (overlayLane >= 0 && juce::Time::getMillisecondCounter() < overlayUntil && overlayLane < (int) lanes.size())
    {
        const float y = (float) (rulerH + overlayLane * rowH);
        const auto r = juce::Rectangle<float> ((float) getWidth() - 190, y + 6, 186, (float) rowH - 12);
        g.setColour (NCol::bg.withAlpha (0.9f)); g.fillRect (r);
        g.setColour (NCol::role ((int) lanes[(size_t) overlayLane].role)); g.drawRect (r, 1.f);
        g.setFont (NCol::font (12.f)); g.drawText (overlayText, r.reduced (8, 0), juce::Justification::centredRight);
    }
    if (selLane >= 0 && selLane < (int) R.cells.size() && selStep < R.cells[(size_t) selLane].spb)
    {
        const float w = (float) tw / (float) R.cells[(size_t) selLane].spb;
        g.setColour (NCol::acc.withAlpha (0.7f)); g.drawRect (juce::Rectangle<float> ((float) tx + (float) selStep * w + 1, (float) (rulerH + selLane * rowH + 3), w - 2, (float) rowH - 6), 1.f);
    }
    if (ed.snap.playing)
    {
        g.setColour (NCol::acc);
        g.fillRect (juce::Rectangle<float> ((float) tx + (float) ed.barFrac * tw, 2.f, 1.f, (float) getHeight() - 2));
    }
    if (ed.snap.waiting)
    {
        g.setColour (NCol::bg.withAlpha (0.45f)); g.fillRect (getLocalBounds().withTrimmedLeft (labelW));
    }
}
juce::String GridView::getTooltip()
{
    const auto m = getMouseXYRelative();
    if (m.y < rulerH) return {};
    if (m.x >= labelW) return "Click a step for its buttons below the grid, or right-click it: mute, ghost or delete it in every bar. Drag up or down to change this sound's release, scroll to bend it, double-click for the natural release.";
    if (m.x >= labelW - buttonsW)
    {
        static const char* t[] = { "Previous slice as the main sample", "Next slice as the main sample", "Lock: this lane stops mutating and keeps its current pattern",
                                   "Mute this lane", "Solo this lane" };
        for (int k = 0; k < kLaneButtons; ++k) if (m.x >= laneButtonAt (k).getX() && m.x < laneButtonAt (k).getRight()) return t[k];
    }
    return {};
}

juce::Rectangle<int> GridView::laneButtonAt (int k)
{
    static constexpr int x[] { 0, 15, 30, 61, 92 }, w[] { 14, 14, 30, 30, 30 };
    return { labelW - buttonsW + x[k], 0, w[k], rowH };
}
int GridView::stepModAt (int lane, int step) const
{
    return lane >= 0 && step >= 0 && lane < (int) ed.snap.stepMods.size() && step < (int) ed.snap.stepMods[(size_t) lane].size() ? ed.snap.stepMods[(size_t) lane][(size_t) step] : 0;
}
void GridView::selectStep (int lane, int step) { selLane = lane; selStep = step; ed.updateStepButtons(); repaint(); }
void GridView::applyStep (int what)
{
    const int lane = selLane, step = selStep;
    if (what <= 5 && lane < 0) return;
    if (what >= 1 && what <= 4)
    {
        const uint8_t mod = (uint8_t) (what == 4 || stepModAt (lane, step) == what ? 0 : what);
        ed.proc.post ([lane, step, mod] (nodal::Player& pl) { pl.setStepMod (lane, step, mod); });
    }
    else if (what == 5) ed.proc.post ([lane] (nodal::Player& pl) { if (lane < (int) pl.stepMods.size()) pl.stepMods[(size_t) lane].clear(); });
    else if (what == 6) ed.proc.post ([] (nodal::Player& pl) { for (auto& v : pl.stepMods) v.clear(); });
    static const char* names[] = { "", "Mute step", "Ghost step", "Delete step", "Clear step", "Clear lane", "Clear all steps" };
    ed.proc.markEdit (names[what]);
}
int GridView::laneAt (int y) const
{
    if (y < rulerH || ! ed.heard || ! ed.heard->lanes) return -1;
    const int lane = (y - rulerH) / rowH;
    return lane < (int) ed.heard->lanes->size() ? lane : -1;
}
int GridView::roleOfLane (int lane) const
{
    return lane >= 0 && ed.heard && ed.heard->lanes && lane < (int) ed.heard->lanes->size() ? (int) (*ed.heard->lanes)[(size_t) lane].role : -1;
}
void GridView::flash (int lane, const juce::String& text)
{
    overlayLane = lane; overlayText = text; overlayUntil = juce::Time::getMillisecondCounter() + 1400; repaint();
}
static juce::String releaseText (NodalView& ed, int role)
{
    const float ms = ed.param ("rel_" + NodalProcessor::roleKey (role));
    return "RELEASE " + (ms > 0 ? fmtMs (ms) : fmtMs (ed.heardSeconds (role) * 1000) + " natural");
}
void GridView::mouseMove (const juce::MouseEvent& e)
{
    setMouseCursor (e.x >= labelW && laneAt (e.y) >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
}
void GridView::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragParam) return;
    const float d = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / 220.f * (e.mods.isShiftDown() ? 0.2f : 1.f);
    dragParam->setValueNotifyingHost (juce::jlimit (0.f, 1.f, dragStart + d));
    const int lane = laneAt (e.getMouseDownY());
    flash (lane, releaseText (ed, roleOfLane (lane)));
}
void GridView::mouseUp (const juce::MouseEvent&)
{
    if (dragParam) { dragParam->endChangeGesture(); dragParam = nullptr; }
}
void GridView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int lane = laneAt (e.y), role = roleOfLane (lane);
    if (e.x < labelW || role < 0) return;
    auto* p = ed.proc.apvts.getParameter ("bend_" + NodalProcessor::roleKey (role));
    wheelAcc += (w.deltaY + w.deltaX) * (w.isReversed ? -1.f : 1.f) * 8.f;   // about one semitone per notch
    const int steps = (int) wheelAcc;
    if (steps == 0) return;
    wheelAcc -= (float) steps;
    const float now = juce::jlimit (-24.f, 24.f, p->convertFrom0to1 (p->getValue()) + (float) steps);
    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (now)); p->endChangeGesture();
    flash (lane, "BEND " + juce::String (now > 0 ? "+" : "") + juce::String ((int) now) + " st");
}
void GridView::mouseDown (const juce::MouseEvent& e)
{
    if (e.x >= labelW)
    {   // start a release drag on this lane's role
        const int lane = laneAt (e.y), role = roleOfLane (lane);
        if (role < 0) return;
        if (e.mods.isPopupMenu())
        {   // right-click a step: mute, ghost or delete it in every bar
            if (! ed.heard || ! ed.heard->render || lane >= (int) ed.heard->render->cells.size()) return;
            const int spb = ed.heard->render->cells[(size_t) lane].spb;
            const int step = juce::jlimit (0, spb - 1, (int) ((e.x - labelW) / ((getWidth() - labelW) / (float) spb)));
            const int cur = stepModAt (lane, step);
            selectStep (lane, step);
            juce::PopupMenu m;
            m.addSectionHeader (juce::String (roleName ((nodal::Role) role)).toUpperCase() + DOT + "STEP " + juce::String (step + 1));
            m.addItem (1, "Mute this step (every bar, shown as an outline)", true, cur == 1);
            m.addItem (2, "Ghost this step (plays quietly)", true, cur == 2);
            m.addItem (3, "Delete this step (hidden and silent)", true, cur == 3);
            m.addSeparator();
            m.addItem (4, "Clear this step", cur != 0);
            m.addItem (5, "Clear every step in this lane");
            m.addItem (6, "Clear every step change");
            m.addSeparator();
            m.addItem (7, "Natural release for " + juce::String (roleName ((nodal::Role) role)));
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, lane, role] (int r) {
                if (r >= 1 && r <= 6) applyStep (r);
                else if (r == 7)
                {
                    auto* p = ed.proc.apvts.getParameter ("rel_" + NodalProcessor::roleKey (role));
                    p->beginChangeGesture(); p->setValueNotifyingHost (0.f); p->endChangeGesture();
                    flash (lane, releaseText (ed, role));
                }
            });
            return;
        }
        if (e.getNumberOfClicks() > 1)
        {   // double-click: back to the natural release
            auto* p = ed.proc.apvts.getParameter ("rel_" + NodalProcessor::roleKey (role));
            p->beginChangeGesture(); p->setValueNotifyingHost (0.f); p->endChangeGesture();
            flash (lane, releaseText (ed, role));
            return;
        }
        if (ed.heard->render && lane < (int) ed.heard->render->cells.size())
        {
            const int spb = ed.heard->render->cells[(size_t) lane].spb;
            selectStep (lane, juce::jlimit (0, spb - 1, (int) ((e.x - labelW) / ((getWidth() - labelW) / (float) spb))));
        }
        dragParam = ed.proc.apvts.getParameter ("rel_" + NodalProcessor::roleKey (role));
        const float ms = dragParam->convertFrom0to1 (dragParam->getValue());
        dragStart = dragParam->convertTo0to1 (ms > 0 ? ms : (float) (ed.heardSeconds (role) * 1000));
        dragParam->beginChangeGesture();
        flash (lane, releaseText (ed, role));
        return;
    }
    if (e.y < rulerH) return;
    for (int k = 0; k < kLaneButtons; ++k)
        if (e.x >= laneButtonAt (k).getX() && e.x < laneButtonAt (k).getRight()) ed.laneButton ((e.y - rulerH) / rowH, k);
}

//==============================================================================
// The strip shows the bars as first played. Repeats of a freeze or hold aren't added: the looped bars are
// tinted instead, and the one playing now is outlined, so the strip loops with the music. Before Freeze is
// on, a faint bracket shows which bars 1x / 4x / 16x would catch.
std::vector<const nodal::PlayedBar*> HistoryView::strip() const
{
    std::vector<const nodal::PlayedBar*> v;
    for (auto& b : ed.snap.bars) if (! b.frozen) v.push_back (&b);
    if (v.size() > 32) v.erase (v.begin(), v.end() - 32);
    return v;
}
void HistoryView::paint (juce::Graphics& g)
{
    g.setColour (NCol::track); g.fillRect (getLocalBounds());
    const int n = 32; const float cw = getWidth() / (float) n, H = (float) getHeight();
    const auto bars = strip();
    const int count = (int) bars.size();
    // what is looping now: frozen repeats carry their source bar's engine bar and preset
    std::vector<std::pair<int, int>> looping;
    const nodal::PlayedBar* nowLoop = ed.heard && ed.heard->frozen ? ed.heard : nullptr;
    if (ed.snap.frozen || nowLoop)
        for (auto& b : ed.snap.bars) if (b.frozen) looping.push_back ({ b.engineBar, b.preset });
    auto isLooping = [&] (const nodal::PlayedBar& b) { for (auto& l : looping) if (l.first == b.engineBar && l.second == b.preset) return true; return false; };
    // the bars Freeze would catch (the last N heard)
    static const int lens[] = { 1, 4, 16 };
    const int N = lens[juce::jlimit (0, 2, (int) ed.param ("freezeLen"))];
    int heardIdx = -1;
    if (ed.heard && ! ed.heard->frozen) for (int k = 0; k < count; ++k) if (bars[(size_t) k]->transportBar == ed.heard->transportBar) heardIdx = k;
    const auto freezeCol = juce::Colour (0xff93b6dd);
    for (int k = 0; k < count; ++k)
    {
        const auto& b = *bars[(size_t) k];
        const float x = (n - count + k) * cw;
        const bool loopBar = ! looping.empty() && isLooping (b);
        if (loopBar) { g.setColour (freezeCol.withAlpha (0.16f)); g.fillRect (x + 1, 2.f, cw - 2, H - 4); g.setColour (freezeCol); g.fillRect (x + 1, 2.f, cw - 2, 2.f); }
        else if (looping.empty() && heardIdx >= 0 && k <= heardIdx && k > heardIdx - N)
        {   g.setColour (freezeCol.withAlpha (0.45f)); g.fillRect (x + 1, 2.f, cw - 2, 1.f); }
        if (selFrom >= 0 && b.transportBar >= selFrom && b.transportBar <= selTo) { g.setColour (NCol::acc.withAlpha (0.18f)); g.fillRect (x + 1, 2.f, cw - 2, H - 4); }
        const bool playingNow = nowLoop ? (b.engineBar == nowLoop->engineBar && b.preset == nowLoop->preset && loopBar)
                                        : (ed.heard && b.transportBar == ed.heard->transportBar);
        if (playingNow) { g.setColour (nowLoop ? freezeCol : NCol::acc); g.drawRect (x + 1, 2.f, cw - 2, H - 4, 1.f); }
        if (! b.render || ! b.lanes) continue;
        const float nl = (float) juce::jmax<size_t> (1, b.lanes->size());
        for (auto& e : b.render->events)
        {
            if (e.lane >= (int) b.lanes->size()) continue;
            g.setColour (NCol::role ((int) (*b.lanes)[(size_t) e.lane].role).withAlpha ((float) (0.35 + 0.65 * e.v)));
            g.fillRect (x + 2 + (e.tick / (float) BAR) * (cw - 4), 6 + (e.lane / nl) * (H - 12), juce::jmax (1.5f, cw / 18), juce::jmax (2.f, (H - 12) / nl - 2));
        }
    }
    g.setColour (NCol::beat);
    for (int k = 1; k < n; ++k) g.fillRect (k * cw, 4.f, 1.f, H - 8);
}
void HistoryView::mouseDown (const juce::MouseEvent& e)
{
    const int n = 32; const auto bars = strip();
    const int count = (int) bars.size();
    const int k = (int) (e.x / (getWidth() / (float) n)) - (n - count);
    if (k < 0 || k >= count) return;
    const auto tb = bars[(size_t) k]->transportBar;
    if (e.mods.isShiftDown() && selFrom >= 0) { selFrom = std::min (selFrom, tb); selTo = std::max (selTo, tb); }
    else selFrom = selTo = tb;
    ed.holdHistory (selFrom, selTo);
    repaint();
}

//==============================================================================
void NodalView::styleBig (juce::Slider& s, float size)
{
    s.setSliderStyle (juce::Slider::LinearBar);
    s.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 90, 28);
    s.getProperties().set ("size", size);
    s.setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setMouseDragSensitivity (300);
}

NodalView::NodalView (NodalProcessor& p) : proc (p), startTab (p), perform (p)
{
    setLookAndFeel (&lnf);
    tips = std::make_unique<juce::TooltipWindow> (this, 500);
    tips->setLookAndFeel (&lnf);
    auto& s = proc.apvts;
    for (auto* b : { &playB, &prevB, &nextB, &lockSeedB, &freezeB, &shuffleB, &remixB, &randomB, &fillB, &tempB, &releaseB, &commitB, &synthB, &recB, &fitB, &loadB }) addAndMakeVisible (*b);
    for (auto* b : { &shuffleB, &remixB, &fillB, &commitB, &loadB }) b->getProperties().set ("hi", true);
    playB.getProperties().set ("hi", true); playB.getProperties().set ("size", 13.f);
    playB.onClick = [this] { setParam ("play", param ("play") > 0.5f ? 0.f : 1.f); };
    // In a DAW: no Play or tempo of our own. The DAW starts and stops Nodal, and Rate sets its speed as a ratio
    // of the DAW's tempo. The Standalone keeps [ PLAY ] and its tempo.
    const auto names = NodalProcessor::rateNames();
    for (int i = 0; i < names.size(); ++i)
    {
        auto& b = rateB[(size_t) i]; b.setButtonText (names[i]); b.getProperties().set ("chip", true); b.getProperties().set ("size", 11.f);
        b.setTooltip ("Play at the DAW's tempo x " + names[i] + " (" + (NodalProcessor::rateMultiplier (i) >= 1 ? juce::String (juce::roundToInt (NodalProcessor::rateMultiplier (i))) + " times as fast" : "1/" + juce::String (juce::roundToInt (1 / NodalProcessor::rateMultiplier (i))) + " speed") + "), locked to the DAW's bars");
        b.onClick = [this, i] { setParam ("rate", (float) i); };
        addAndMakeVisible (b);
    }
    playB.setVisible (isStandalone());
    tempo.setVisible (isStandalone());
    refreshB.setTooltip ("Pick a fresh set of 8 sounds per role from the same recording. Set 1 is the analyser's best matches.");
    refreshB.onClick = [this] { proc.refreshSampleSet(); };
    recentB.setTooltip ("Recordings you've used, with their sample set and edits. Kept outside the project, so nothing is lost if the DAW quits before you save.");
    recentB.onClick = [this] {
        juce::PopupMenu m;
        const auto list = proc.recentRecordings();
        m.addSectionHeader ("RECENT RECORDINGS");
        const auto now = juce::Time::getCurrentTime();
        for (size_t i = 0; i < list.size(); ++i)
        {
            const auto& e = list[i];
            const auto ago = now - e.used;
            const juce::String when = ago.inMinutes() < 60 ? juce::String ((int) ago.inMinutes()) + " min ago" : ago.inHours() < 48 ? juce::String ((int) ago.inHours()) + " h ago" : juce::String ((int) ago.inDays()) + " days ago";
            const int secs = (int) std::lround (e.seconds);
            juce::String t = e.file.getFileName() + DOT + juce::String (secs / 60) + ":" + juce::String (secs % 60).paddedLeft ('0', 2) + DOT + when;
            if (e.batch > 0) t << DOT << "set " << (e.batch + 1);
            if (e.edits > 0) t << DOT << e.edits << " edited";
            if (! e.file.existsAsFile()) t << "  (file moved or deleted)";
            m.addItem ((int) i + 1, t, e.file.existsAsFile(), e.file == proc.currentRecording());
        }
        if (list.empty()) m.addItem (-1, "Nothing yet: drop or load a recording", false);
        else { m.addSeparator(); m.addItem (1000, "Clear this list"); }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&recentB), [this, list] (int r) {
            if (r == 1000) proc.clearRecent();
            else if (r > 0 && r <= (int) list.size()) proc.loadRecent (list[(size_t) r - 1].file);
        });
    };
    addAndMakeVisible (recentB);
    addAndMakeVisible (refreshB);
    prevB.onClick = [this] { stepPreset (-1); };
    nextB.onClick = [this] { stepPreset (1); };
    lockSeedB.onClick = [this] { seedLocked = ! seedLocked; lockSeedB.setToggleState (seedLocked, juce::dontSendNotification); };
    freezeB.onClick = [this] { setParam ("freeze", param ("freeze") > 0.5f ? 0.f : 1.f); };
    const char* fl[] = { "1x", "4x", "16x" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = flen[(size_t) i]; b.setButtonText (fl[i]); b.getProperties().set ("chip", true); addAndMakeVisible (b);
        b.onClick = [this, i] { setParam ("freezeLen", (float) i); };
    }
    shuffleB.onClick = [this] { proc.post ([] (Player& pl) { pl.engine.salt++; pl.invalidateFuture (false); }); proc.markEdit ("Shuffle"); };
    remixB.onClick = [this] { const int r = juce::Random::getSystemRandom().nextInt (1000000); proc.post ([r] (Player& pl) { pl.engine.forced.push_back ({ pl.nextEngineBar(), r }); pl.invalidateFuture (true); }); proc.markEdit ("Remix"); };
    randomB.onClick = [this] {
        if (! seedLocked) setParam ("seed", (float) juce::Random::getSystemRandom().nextInt (1000000));
        else { proc.post ([] (Player& pl) { pl.engine.salt++; pl.invalidateFuture (false); }); proc.markEdit ("Random"); }
    };
    fillB.onClick = [this] { proc.post ([] (Player& pl) { pl.engine.fillBar = pl.nextEngineBar(); pl.invalidateFuture (false); }); };
    tempB.onStateChange = [this] {
        const bool down = tempB.isDown();
        if (down == temp.on) return;
        temp.on = down;
        if (down) { temp.memory = param ("memory"); temp.mutation = param ("mutation"); setParam ("memory", -1); setParam ("mutation", 1);
                    proc.post ([] (Player& pl) { pl.engine.salt += 7777; pl.invalidateFuture (true); }); }
        else { setParam ("memory", temp.memory); setParam ("mutation", temp.mutation);
               proc.post ([] (Player& pl) { pl.engine.salt -= 7777; pl.invalidateFuture (true); }); }
    };
    releaseB.onClick = [this] {
        history.selFrom = history.selTo = -1;
        if (param ("freeze") > 0.5f) setParam ("freeze", 0);
        proc.post ([] (Player& pl) { pl.hold ({}); });
        showHint ("Released: the live pattern returns at the next bar.");
    };
    commitB.onClick = [this] {
        if (history.selFrom < 0 || history.selFrom != history.selTo) return;
        const nodal::PlayedBar* pb = nullptr;
        for (auto& b : snap.bars) if (b.transportBar == history.selFrom && b.preset == snap.preset) pb = &b;
        if (! pb || ! pb->render || ! pb->lanes) return;
        auto bar = *pb;
        proc.post ([bar] (Player& pl) {
            const int at = pl.nextEngineBar();
            const auto& lanes = *bar.lanes;
            for (size_t i = 0; i < lanes.size(); ++i)
            {
                const auto& L = lanes[i]; const int spb = BAR / L.res;
                if (L.len != spb || ! (L.g.t == "pat" || L.g.t == "prob" || L.g.t == "metric")) continue;
                Override o; o.bar = at; o.lane = (int) i; o.pp.assign ((size_t) spb, 0); o.gf.assign ((size_t) spb, 0);
                for (auto& e : bar.render->events) if (e.lane == (int) i) { const int st = e.tick / L.res; o.pp[(size_t) st] = 1; o.gf[(size_t) st] = e.v < 0.4 ? 1 : 0; }
                pl.engine.overrides.push_back (o);
            }
            pl.hold ({}); pl.invalidateFuture (true);
        });
        history.selFrom = history.selTo = -1;
        proc.markEdit ("Commit");
        showHint ("Committed: that bar is now the anchor, and mutation continues from it.");
    };
    synthB.onClick = [this] { setParam ("kitRec", 0); };
    recB.onClick = [this] { setParam ("kitRec", 1); };
    fitB.onClick = [this] { setParam ("fit", param ("fit") > 0.5f ? 0.f : 1.f); };
    loadB.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> ("Choose a long recording", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) {
            if (c.getResult().existsAsFile()) proc.loadNewRecording (c.getResult());
        });
    };
    fitB.setTooltip ("Filters each role toward its sound, sets levels to the spectral-slope targets with a -1 dBFS ceiling, and adds role-tuned compression.");
    tempB.setTooltip ("Hold to hear a fresh take; let go to return");
    remixB.setTooltip ("Mutate every free lane at the next bar");

    addAndMakeVisible (presetBox);
    buildPresetMenu();
    presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0) setParam ("preset", (float) (id - 1)); };

    styleBig (tempo, 22.f); addAndMakeVisible (tempo); tempo.setVisible (isStandalone());
    tempoA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, "tempo", tempo);
    styleBig (seed, 13.f); addAndMakeVisible (seed);
    seedA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, "seed", seed);

    struct M { const char* id; const char* label; bool bi; };
    const M ms[] = { { "density", "DENSITY", false }, { "complexity", "COMPLEXITY", false }, { "mutation", "MUTATION", false }, { "memory", "MEMORY", true },
                     { "variety", "VARIETY", false }, { "dynamics", "DYNAMICS", false }, { "feel", "FEEL", false }, { "ornament", "ORNAMENT", false }, { "texture", "TEXTURE", false } };
    const Macros start;
    const float resets[] = { (float) start.density, (float) start.complexity, (float) start.mutation, (float) start.memory, (float) start.variety,
                             (float) start.dynamics, (float) start.feel, (float) start.ornament, (float) start.texture };
    for (int i = 0; i < 9; ++i)
    {
        const bool mem = std::string (ms[i].id) == "memory";
        auto fmt = mem ? std::function<juce::String (float)> ([] (float v) { return std::abs (v) < 0.08f ? juce::String ("LOCKED") : v < 0 ? juce::String ((int) std::lround ((1 + v) * 100)) + "%" : "SHUF " + juce::String ((int) std::lround (v * 100)); })
                       : std::function<juce::String (float)> ([] (float v) { return juce::String ((int) std::lround (v * 100)) + "%"; });
        auto e = std::make_unique<Encoder> (*s.getParameter (ms[i].id), ms[i].label, ms[i].bi, fmt, resets[i]);
        addAndMakeVisible (*e); macros.push_back (std::move (e));
    }
    static const char* macroTips[] = {
        "DENSITY: how many hits play. At 0% you hear the preset's bare skeleton: its anchor hits and little else. Turning it up lets the optional hits in each pattern play more often, and above about 60% adds extra hits in the gaps.",
        "COMPLEXITY: where the hits fall. Low keeps them on the strong beats (1, 2, 3, 4), so the groove is plain and steady. High moves the chances toward off-beats and in-between 16ths, for more syncopation and push. A bar that gets too syncopated is re-rolled, so it never falls apart.",
        "MUTATION: how much the pattern changes over time. Every few bars (the preset sets how many, shown on the line under the preset name) some hits move, appear or drop out. 50% is the preset's own amount, 100% is double, 0% never changes. Mutations stay close to the preset's anchor pattern, and locked lanes never change.",
        "MEMORY: how much it repeats itself. Left (fresh): new variations keep coming. Centre (LOCKED): the current pattern loops exactly and mutation stops. Right (shuffle): bars you've already heard come back in a new order. LOOP sets how many bars it remembers.",
        "VARIETY: how often an alternative slice plays instead of the main one. Alternatives show as tilted triangles in the grid. At 0% every hit uses the main sample (the upright triangle).",
        "DYNAMICS: how much loudness varies between hits: accents on strong beats and quieter in-between hits. At 0% hits are close to the same level, at 100% the contrast is strongest.",
        "FEEL: human timing. Hits lean slightly ahead of or behind the grid (kicks and anchor hits stay put), and the swing gets a little stronger. At 0% the timing is exact. It's capped, so it stays tight at fast tempos.",
        "ORNAMENT: decoration. Adds ghost notes (very quiet extra hits), flams and ratchets (quick repeats of a hit). At 0% there's none.",
        "TEXTURE: how often the Texture sound plays. Texture is the long, atmospheric slice. It plays at most once every two bars and dips the rest of the kit slightly while it sounds." };
    for (int i = 0; i < 9; ++i) macros[(size_t) i]->setTooltip (macroTips[i]);
    auto sw = std::make_unique<Encoder> (*s.getParameter ("swing"), "SWING", false, [] (float v) { return juce::String ((int) v) + "%"; }, 54.f);
    sw->setTooltip ("SWING: delays every second 16th note. 50% is straight, around 58% is a classic shuffle. It's capped at fast tempos so it doesn't smear.");
    addAndMakeVisible (*sw); macros.push_back (std::move (sw));   // index 9: swing, in the top bar
    memLen.addItemList ({ "[loop 1]", "[loop 2]", "[loop 3]", "[loop 4]", "[loop 5]", "[loop 7]", "[loop 8]" }, 1);
    addAndMakeVisible (memLen);
    memLenA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, "memLen", memLen);

    spanEnc = std::make_unique<Encoder> (*s.getParameter ("span"), "SPAN", false, [] (float v) { return juce::String ((int) v) + " dB"; }, 24.f);
    spanEnc->small = 1; addAndMakeVisible (*spanEnc);
    spanEnc->setTooltip ("SPAN: with Fit to role on, how far apart the roles' levels sit, from the low, heavy sounds to the bright, small ones. Lower is flatter, so hats and shakers sit closer in level to the kick. 24 dB is the default.");
    memLen.setTooltip ("LOOP: how many bars Memory remembers and repeats (or reshuffles).");
    for (int r = 0; r < numRoles; ++r)
    {
        const juce::String k = NodalProcessor::roleKey (r);
        auto add = [&] (const juce::String& id, const char* lab, bool bi, std::function<juce::String (float)> f, float rs) {
            auto e = std::make_unique<Encoder> (*s.getParameter (id), lab, bi, f, rs); e->small = 1; addAndMakeVisible (*e); kitEnc.push_back (std::move (e)); return kitEnc.back().get(); };
        auto* tuneE = add ("tune_" + k, "TUNE", true, [] (float v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " st"; }, 0);
        auto* bendE = add ("bend_" + k, "BEND", true, [] (float v) { return (v > 0 ? "+" : "") + juce::String ((int) v) + " st"; }, 0);
        for (float o = -60; o <= 60; o += 12) { tuneE->detents.push_back (o); bendE->detents.push_back (o); }
        bendE->detentWidth = 1.f;
        add ("slope_" + k, "SLOPE", false, [] (float v) { return fmtMs (v); }, 70.f);
        add ("drift_" + k, "DRIFT", false, [] (float v) { return U8 ("\xc2\xb1") + juce::String (v, 1); }, 0);
        add ("gain_" + k, "GAIN", true, [] (float v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; }, 0);
        auto& sb = snapB[(size_t) r]; sb.setButtonText ("Snap"); addAndMakeVisible (sb);
        sb.setTooltip ("Snap pitched slices to the nearest semitone (uses the pitch the analyser measured)");
        sb.onClick = [this, k] { setParam ("snap_" + k, param ("snap_" + k) > 0.5f ? 0.f : 1.f); };
    }
    // hover descriptions
    playB.setTooltip ("Start and stop Nodal's own clock (Space)");
    prevB.setTooltip ("Previous preset (left arrow in the Standalone). It starts at the next bar, or the next phrase if Perform says so.");
    nextB.setTooltip ("Next preset (right arrow in the Standalone). It starts at the next bar.");
    presetBox.setTooltip ("52 presets in families. Each starts minimal (Density 0) so you can build it up.");
    lockSeedB.setTooltip ("Keep the seed: Random then reshuffles the dice but keeps the same patterns and walks");
    freezeB.setTooltip ("Loop the last 1, 4 or 16 bars you heard until pressed again. Preset changes wait until Freeze is off.");
    for (auto& b : flen) b.setTooltip ("How many bars Freeze holds");
    seed.setTooltip ("SEED: the number every random choice comes from. The same seed and settings always play the same way.");
    shuffleB.setTooltip ("Roll new dice for the chance-based hits, keeping the same patterns");
    randomB.setTooltip ("A new seed: new patterns, walks and dice (unless Lock seed is on)");
    fillB.setTooltip ("Play a fill on the next bar");
    releaseB.setTooltip ("Let go of the held bars: the live pattern comes back at the next bar");
    commitB.setTooltip ("Make the held bar the new anchor, and keep evolving from it");
    synthB.setTooltip ("Use the built-in synth sounds (6 per role)");
    recB.setTooltip ("Use the sounds sliced from your recording");
    loadB.setTooltip ("Choose a long recording to slice into a kit (or drop one on the window)");
    tabStartB.setTooltip ("Eight presets that groove straight away"); tabPerformB.setTooltip ("Snapshots, morph, phrase length, mutes and MIDI");
    tabMacrosB.setTooltip ("The pattern macros");
    tabKitB.setTooltip ("The sounds: kit, recording, and each role's pitch and release");
    for (auto& b : sizeB) b.setTooltip ("Window size (or drag the bottom-right corner)");
    for (auto& b : snapB) b.setTooltip ("Snap pitched slices to the nearest semitone, using the pitch the analyser measured");
    addAndMakeVisible (grid);
    addAndMakeVisible (history);
    sampleEd = std::make_unique<SampleEditorPanel> (*this);
    addChildComponent (*sampleEd);
    for (auto* b : { &tabStartB, &tabMacrosB, &tabPerformB, &tabKitB }) { b->getProperties().set ("chip", true); b->getProperties().set ("size", 13.f); addAndMakeVisible (*b); }
    tabMacrosB.onClick = [this] { showTab (0); };
    tabKitB.onClick = [this] { showTab (1); };
    tabStartB.onClick = [this] { showTab (2); };
    tabPerformB.onClick = [this] { showTab (3); };
    addChildComponent (startTab); addChildComponent (perform);
    startTab.onHint = perform.onHint = [this] (const juce::String& t) { showHint (t); };
    undoB.onClick = [this] { showHint (proc.undoText() + "."); proc.undo(); };
    redoB.onClick = [this] { showHint (proc.redoText() + "."); proc.redo(); };
    addAndMakeVisible (undoB); addAndMakeVisible (redoB);
    static const char* stepNames[] = { "Mute step", "Ghost", "Delete", "Clear step", "Clear lane", "Clear all" };
    static const char* stepTips[] = { "Silences this step in every bar. It stays visible as an outline.", "Plays this step quietly", "Hides and silences this step", "Puts this step back as it was", "Puts every step in this lane back", "Puts every step in the pattern back" };
    for (int i = 0; i < 6; ++i) { auto& b = stepB[(size_t) i]; b.setButtonText (stepNames[i]); b.setTooltip (stepTips[i]); b.onClick = [this, i] { grid.applyStep (i + 1); }; addChildComponent (b); }
    {
        auto pct = [] (float v) { return v < 0.005f ? juce::String ("off") : juce::String ((int) std::lround (v * 100)) + "%"; };
        const std::pair<const char*, const char*> ks[] { { "punch", "PUNCH" }, { "sub", "SUB UNDER KICK" }, { "layer", "SYNTH LAYER" } };
        const char* kt[] = { "PUNCH: a sharper attack on every sound but Texture.", "SUB: a short sine under the kick, tuned to it, or to the key if one is set.", "SYNTH LAYER: puts Nodal's own kick and snare under the ones from your recording, lined up to the hit." };
        for (int i = 0; i < 3; ++i) { auto e = std::make_unique<Encoder> (*s.getParameter (ks[i].first), ks[i].second, false, pct, 0.f); e->small = 1; e->setTooltip (kt[i]); addChildComponent (*e); clubEnc.push_back (std::move (e)); }
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter ("clubKey"))) clubKey.addItemList (c->choices, 1);
        clubKey.setTooltip ("Tunes the kick and toms to the nearest note of this key. Sounds with no clear pitch are left alone.");
        clubKeyA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, "clubKey", clubKey); addChildComponent (clubKey);
        clubLevelB.setTooltip ("With Fit to role on, levels each sound by its loudest moment instead of its average, so quiet recordings hit as hard as finished drums.");
        clubLevelB.onClick = [this] { setParam ("clubLevel", param ("clubLevel") > 0.5f ? 0.f : 1.f); }; addChildComponent (clubLevelB);
    }
    for (size_t i = 0; i < sizeB.size(); ++i)
    {
        auto& b = sizeB[i]; b.setButtonText (juce::String ((int) std::lround (kSizes[i] * 100)) + "%"); b.getProperties().set ("chip", true); addAndMakeVisible (b);
        b.onClick = [this, i] { if (onSize) onSize (kSizes[i]); };
    }
    // Inside a DAW, keys belong to the DAW: Space must start and stop the host, never the plugin. So no part of
    // the editor takes keyboard focus there (a clicked button would otherwise catch Space too). The Standalone
    // keeps its shortcuts.
    noKeyboardFocus (*this);
    setWantsKeyboardFocus (isStandalone());
    showTab (proc.uiTab);
    timerCallback();
    startTimerHz (30);
}
NodalView::~NodalView() { stopTimer(); if (tips) tips->setLookAndFeel (nullptr); setLookAndFeel (nullptr); }

void NodalView::setParam (const juce::String& id, float v)
{
    if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
}
void NodalView::buildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);
    juce::String bank;
    for (size_t i = 0; i < proc.presets().size(); ++i)
    {
        const auto& p = proc.presets()[i];
        if (U8 (p.bank.c_str()) != bank) { bank = U8 (p.bank.c_str()); presetBox.addSectionHeading (bank); }
        presetBox.addItem (U8 (p.name.c_str()), (int) i + 1);
    }
}
void NodalView::stepPreset (int d)
{
    const int n = (int) proc.presets().size(), cur = snap.pending >= 0 ? snap.pending : (int) param ("preset");
    setParam ("preset", (float) (((cur + d) % n + n) % n));
}
double NodalView::heardSeconds (int r) const
{
    const auto k = NodalProcessor::roleKey (r);
    const double rate = std::pow (2.0, param ("tune_" + k) / 12), ms = param ("rel_" + k);
    if (ms <= 0) return snap.mainSeconds[(size_t) r] / rate;
    return std::min (ms / 1000, relMaxSeconds ((Role) r));
}
int NodalView::rankFor (const Event& e, int role) const
{
    const int n = juce::jmax (1, (int) snap.poolIds[(size_t) role].size());
    int k = std::min (e.sel, n - 1);
    if (e.pitch && snap.useRec && snap.recReady) k = std::min (std::abs (e.pitch) % n, n - 1);
    return k;
}
void NodalView::laneButton (int lane, int which)
{
    if (snap.waiting || ! heard || ! heard->lanes || lane >= (int) heard->lanes->size()) return;
    const int role = (int) (*heard->lanes)[(size_t) lane].role;
    if (which <= 1)
    {
        const bool next = which == 1;
        proc.post ([role, next] (Player& pl) {
            auto& P = pl.pool ((Role) role); if (P.size() < 2) return;
            if (next) std::rotate (P.begin(), P.begin() + 1, P.end()); else std::rotate (P.rbegin(), P.rbegin() + 1, P.rend());
            pl.spanChanged(); pl.audition ((Role) role, 0);
        });
        return;
    }
    if (which == 2)
        proc.post ([lane] (Player& pl) {
            auto& E = pl.engine;
            if (E.locks.count (lane)) E.locks.erase (lane);
            else { const int b = pl.nextEngineBar(); LockState lk; lk.bar = b; lk.st = E.state (std::max (0, b - 1)).lanes[(size_t) lane]; E.locks[lane] = lk; }
            pl.invalidateFuture (true);
        });
    else
        proc.post ([lane, which] (Player& pl) {
            auto& v = which == 3 ? pl.mutes : pl.solos;
            if (lane < (int) v.size()) v[(size_t) lane] = ! v[(size_t) lane];
        });
    proc.markEdit (which == 2 ? "Lock lane" : which == 3 ? "Mute lane" : "Solo lane");
}
void NodalView::holdHistory (int64_t from, int64_t to)
{
    std::vector<PlayedBar> bars;
    for (auto& b : snap.bars) if (! b.frozen && b.transportBar >= from && b.transportBar <= to && b.preset == snap.preset && b.render) bars.push_back (b);
    if (bars.empty()) return;
    if (param ("freeze") > 0.5f) setParam ("freeze", 0);
    proc.post ([bars] (Player& pl) { pl.hold (bars); });
    showHint ("Holding " + juce::String ((int) bars.size()) + " bar" + (bars.size() > 1 ? "s" : "") + " on loop from the next bar." + (bars.size() == 1 ? " [Commit] makes it the new anchor." : ""));
}
void NodalView::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (auto& f : files) if (juce::File (f).existsAsFile()) { proc.loadNewRecording (juce::File (f)); break; }
    repaint();
}
bool NodalView::isStandalone() const { return proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone; }

void NodalView::noKeyboardFocus (juce::Component& c)
{
    for (auto* ch : c.getChildren())
    {
        ch->setWantsKeyboardFocus (false);
        ch->setMouseClickGrabsKeyboardFocus (false);
        noKeyboardFocus (*ch);
    }
}

bool NodalView::keyPressed (const juce::KeyPress& k)
{
    if (! isStandalone()) return false;   // let the DAW have every key
    if (k == juce::KeyPress::spaceKey) { playB.triggerClick(); return true; }
    if (k == juce::KeyPress::leftKey) { stepPreset (-1); return true; }
    if (k == juce::KeyPress::rightKey) { stepPreset (1); return true; }
    if (k.getTextCharacter() == 'f' || k.getTextCharacter() == 'F') { freezeB.triggerClick(); return true; }
    return false;
}

void NodalView::rebuildChips()
{
    for (auto& c : chips) removeChildComponent (c.get());
    chips.clear();
    for (int r = 0; r < numRoles; ++r)
    {
        const auto& ids = snap.poolIds[(size_t) r];
        for (size_t k = 0; k < ids.size(); ++k)
        {
            auto b = std::make_unique<juce::TextButton> (juce::String (ids[k]));
            b->getProperties().set ("chip", true); b->getProperties().set ("rank", (int) k); b->getProperties().set ("role", r);
            b->setToggleState (k == 0, juce::dontSendNotification);
            b->setTooltip ((k == 0 ? juce::String ("Main sample") : "Alternative, plays tilted " + juce::String (tiltDeg ((int) k), 0) + U8 ("\xc2\xb0")) + DOT + U8 (snap.poolNames[(size_t) r][k].c_str())
                           + ". Click to hear, right-click to make it the main sample.");
            const int role = r, rank = (int) k;
            b->onClick = [this, role, rank, btn = b.get()] {
                if (btn->getProperties()["right"]) { btn->getProperties().set ("right", false); return; }
                proc.post ([role, rank] (Player& pl) { pl.audition ((Role) role, rank); });
            };
            b->addMouseListener (this, false);
            addChildComponent (*b);
            b->setWantsKeyboardFocus (false); b->setMouseClickGrabsKeyboardFocus (false);
            chips.push_back (std::move (b));
        }
    }
    // a refresh or a kit switch can take away the slice being edited
    if (editingRole() >= 0)
    {
        const auto& v = proc.sliceEditor();
        const auto& ids = snap.poolIds[(size_t) v.role];
        if (v.rec != (snap.useRec && snap.recReady) || std::find (ids.begin(), ids.end(), v.id) == ids.end()) proc.closeSliceEditor();
    }
    updateKitVisibility();
    resized();
}

void NodalView::updateKitVisibility()
{
    const int er = editingRole();
    auto shown = [&] (int r) { return tab == 1 && (er < 0 || r == er); };
    for (int r = 0; r < numRoles; ++r)
    {
        for (int k = 0; k < 5; ++k) kitEnc[(size_t) (r * 5 + k)]->setVisible (shown (r));
        snapB[(size_t) r].setVisible (shown (r));
    }
    for (auto& c : chips) c->setVisible (shown ((int) c->getProperties()["role"]));
    if (sampleEd) sampleEd->setVisible (tab == 1 && er >= 0);
}

void NodalView::openSliceEditor (int role, int id)
{
    if (! proc.openSliceEditor (role, id, snap.useRec && snap.recReady)) return;
    sampleEd->opened();
    updateKitVisibility(); resized(); repaint();
    proc.auditionSlice (role, id);
}

void NodalView::closeSliceEditor()
{
    proc.closeSliceEditor();
    updateKitVisibility(); resized(); repaint();
}

void NodalView::mouseDoubleClick (const juce::MouseEvent& e)
{
    // double-click a slice number: open it in the sample editor
    auto* b = dynamic_cast<juce::TextButton*> (e.eventComponent);
    if (! b || ! (bool) b->getProperties()["chip"]) return;
    openSliceEditor ((int) b->getProperties()["role"], b->getButtonText().getIntValue());
}

void NodalView::showTab (int t)
{
    tab = juce::jlimit (0, 3, t);
    proc.uiTab = tab;
    const bool m = tab == 0;
    for (int i = 0; i < 10; ++i) macros[(size_t) i]->setVisible (m);
    memLen.setVisible (m);
    for (auto* b : { &synthB, &recB, &fitB, &loadB, &recentB, &refreshB }) b->setVisible (tab == 1);
    spanEnc->setVisible (tab == 1); clubKey.setVisible (tab == 1); clubLevelB.setVisible (tab == 1);
    for (auto& e : clubEnc) e->setVisible (tab == 1);
    startTab.setVisible (tab == 2); if (tab == 2) startTab.opened();
    perform.setVisible (tab == 3);
    updateKitVisibility();
    tabMacrosB.setToggleState (m, juce::dontSendNotification);
    tabKitB.setToggleState (tab == 1, juce::dontSendNotification);
    tabStartB.setToggleState (tab == 2, juce::dontSendNotification); tabPerformB.setToggleState (tab == 3, juce::dontSendNotification);
    setSize (NodalEditor::designW, contentHeight());
    if (onSize) onSize (proc.uiScale > 0 ? proc.uiScale : 1.f);   // the window grows or shrinks with the tab
    repaint();
}

void NodalView::timerCallback()
{
    snap = proc.snapshot();
    // kit hit lights: which slice each role just played
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        for (int r = 0; r < numRoles; ++r)
            if (snap.hitSerial[(size_t) r] != lastHitSerial[(size_t) r])
            {
                lastHitSerial[(size_t) r] = snap.hitSerial[(size_t) r];
                if (snap.playing) { hitAt[(size_t) r] = now; hitWhich[(size_t) r] = snap.hitId[(size_t) r]; }
            }
        for (auto& c : chips)
        {
            const int r = c->getProperties()["role"];
            const double age = now - hitAt[(size_t) r];
            const float fl = c->getButtonText().getIntValue() == hitWhich[(size_t) r] && age < 220 ? (float) (1 - age / 220) : 0.f;
            if (std::abs ((float) c->getProperties().getWithDefault ("flash", 0.0) - fl) > 0.01f)
            {
                c->getProperties().set ("flash", fl);
                c->getProperties().set ("flashCol", (juce::int64) NCol::role (r).getARGB());
                c->repaint();
            }
        }
    }
    for (size_t i = 0; i < sizeB.size(); ++i) sizeB[i].setToggleState (std::abs (proc.uiScale - kSizes[i]) < 0.01f, juce::dontSendNotification);
    heard = nullptr;
    if (! snap.bars.empty())
    {
        const int64_t tb = (int64_t) std::floor (snap.ppq / 4 + 1e-9);
        for (auto& b : snap.bars) if (b.transportBar == tb) heard = &b;
        if (! heard) heard = &snap.bars.back();
        barFrac = juce::jlimit (0.0, 1.0, snap.ppq / 4 - (double) tb);
    }
    const bool playing = param ("play") > 0.5f;
    playB.setButtonText (snap.playing && ! playing ? " HOST " : playing ? " STOP " : " PLAY ");
    playB.setToggleState (snap.playing, juce::dontSendNotification);
    freezeB.setToggleState (snap.frozen && param ("freeze") > 0.5f, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) flen[(size_t) i].setToggleState ((int) param ("freezeLen") == i, juce::dontSendNotification);
    fitB.setToggleState (param ("fit") > 0.5f, juce::dontSendNotification);
    for (size_t i = 0; i < rateB.size(); ++i) rateB[i].setToggleState ((int) param ("rate") == (int) i, juce::dontSendNotification);
    refreshB.setEnabled (proc.canRefreshSamples());
    synthB.setToggleState (! snap.useRec || ! snap.recReady, juce::dontSendNotification);
    recB.setToggleState (snap.useRec && snap.recReady, juce::dontSendNotification);
    recB.setEnabled (snap.recReady);
    for (int r = 0; r < numRoles; ++r) snapB[(size_t) r].setToggleState (param ("snap_" + NodalProcessor::roleKey (r)) > 0.5f, juce::dontSendNotification);
    const int shown = snap.pending >= 0 ? snap.pending : (int) param ("preset");
    if (shown != lastPreset) { lastPreset = shown; grid.selLane = -1; presetBox.setSelectedId (shown + 1, juce::dontSendNotification); history.selFrom = history.selTo = -1; }
    bool idsChanged = snap.useRec != lastRec;
    for (int r = 0; r < numRoles; ++r) idsChanged |= snap.poolIds[(size_t) r] != lastIds[(size_t) r];
    if (idsChanged) { lastIds = snap.poolIds; lastRec = snap.useRec; rebuildChips(); }
    updateStepButtons();
    undoB.setEnabled (proc.canUndo()); undoB.setTooltip (proc.undoText()); redoB.setEnabled (proc.canRedo()); redoB.setTooltip (proc.redoText());
    clubLevelB.setToggleState (param ("clubLevel") > 0.5f, juce::dontSendNotification);
    commitB.setEnabled (history.selFrom >= 0 && history.selFrom == history.selTo);
    releaseB.setEnabled (history.selFrom >= 0 || snap.frozen);
    repaint();
}

void NodalView::updateStepButtons()
{
    const bool on = grid.selLane >= 0;
    const int mod = grid.stepModAt (grid.selLane, grid.selStep);
    for (int i = 0; i < 6; ++i) { stepB[(size_t) i].setVisible (on); stepB[(size_t) i].setToggleState (i < 3 && mod == i + 1, juce::dontSendNotification); }
}
juce::String NodalView::statusText() const
{
    if (! proc.audioRunning()) return "Waiting for audio from the host. If this stays, check that your DAW's audio engine is on and the track is active." + DOT + proc.audioInfo();
    if (! heard || ! snap.playing) return (isStandalone() ? juce::String ("Press [ PLAY ].") : juce::String ("Start your DAW to play."))
                                          + (isStandalone() ? " Space plays, arrow keys change preset, F freezes." : "") + DOT + proc.audioInfo();
    juce::String s = "BAR " + juce::String (heard->engineBar + 1);
    if (proc.hostIsDriving()) s << "    " << juce::String (snap.bpm, snap.bpm < 100 ? 1 : 0) << " BPM (DAW x " << NodalProcessor::rateNames()[(int) param ("rate")] << ")";
    const int toNext = juce::jmax (1, snap.toMutation);
    s << "    " << (snap.frozen ? juce::String ("MUTATION paused") : "MUTATION IN " + juce::String (toNext));
    if (heard->render) s << "    SYNC " << juce::String (heard->render->sync, 2) << (heard->render->sync <= 0.25 ? " minimal" : heard->render->sync <= 0.45 ? " groove" : " high")
                         << "    HITS " << heard->render->onsets;
    if (snap.frozen) s << "    FROZEN";
    if (snap.waiting && snap.preset < (int) proc.presets().size()) s << DOT << "next: " << U8 (proc.presets()[(size_t) snap.preset].name.c_str()) << " when Freeze is off";
    else if (snap.pending >= 0 && snap.pending < (int) proc.presets().size()) s << DOT << (snap.barsToChange > 1 ? "in " + juce::String (snap.barsToChange) + " bars: " : juce::String ("next bar: ")) << U8 (proc.presets()[(size_t) snap.pending].name.c_str());
    else if (snap.sceneWaiting) s << DOT << (snap.barsToChange > 1 ? "snapshot in " + juce::String (snap.barsToChange) + " bars" : juce::String ("snapshot on the next bar"));
    if (heard->note.size() && ! snap.frozen) s << "    changed: " << U8 (heard->note.c_str());
    return s;
}

void NodalView::paint (juce::Graphics& g)
{
    g.fillAll (NCol::bg);
    const int X = 34;
    static const juce::Image logo = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (logo, juce::Rectangle<float> ((float) X, 22.f, 32.f, 32.f), juce::RectanglePlacement::centred);
    g.setColour (NCol::ink); g.setFont (NCol::font (15.f, true));
    g.drawText ("NODAL_SELECTA", X + 42, 22, 160, 32, juce::Justification::centredLeft);
    g.setColour (NCol::mute); g.setFont (NCol::font (11.f));
    g.drawText (juce::String (JucePlugin_VersionString).upToLastOccurrenceOf (".", false, false), X + 174, 22, 40, 32, juce::Justification::centredLeft);
    if (isStandalone()) g.drawText ("BPM", tempo.getRight() + 2, 22, 30, 32, juce::Justification::centredLeft);
    else g.drawText ("RATE", rateB[0].getX() - 40, 22, 36, 32, juce::Justification::centredRight);
    g.drawText ("SEED", seed.getX() - 40, 22, 38, 32, juce::Justification::centredRight);
    // preset family line
    if (shownPresetValid())
    {
        const auto& p = proc.presets()[(size_t) (snap.pending >= 0 ? snap.pending : juce::jlimit (0, (int) proc.presets().size() - 1, (int) param ("preset")))];
        g.drawText (U8 (p.bank.c_str()) + DOT + U8 (p.family.c_str()) + DOT + "mutates every " + juce::String (p.every) + " bar" + (p.every > 1 ? "s" : "") + " at " + juce::String ((int) std::lround (p.mut * 100)) + "%",
                    nextB.getRight() + 14, 56, shuffleB.getX() - nextB.getRight() - 24, 32, juce::Justification::centredLeft, true);
    }
    g.setFont (NCol::font (11.f)); g.setColour (NCol::mute);
    g.drawFittedText (statusText(), statusArea, juce::Justification::centredLeft, 1);
    if (grid.selLane >= 0) g.drawText ((heard && heard->lanes && grid.selLane < (int) heard->lanes->size() ? juce::String (roleName ((*heard->lanes)[(size_t) grid.selLane].role)).toUpperCase() : juce::String()) + " STEP " + juce::String (grid.selStep + 1), X, stepB[0].getY(), 150, 20, juce::Justification::centredLeft);
    else g.drawText (U8 ("triangle size = velocity \xc2\xb7 upright = main slice, tilted = alternative \xc2\xb7 faint = chance it plays \xc2\xb7 dotted trail = sound length \xc2\xb7 drag = release, scroll = bend, click = edit a step"),
                X, grid.getBottom() + 4, getWidth() - 2 * X, 18, juce::Justification::centredLeft);
    g.drawText (U8 ("HISTORY \xc2\xb7 LAST 32 BARS"), X, history.getY() - 26, 300, 24, juce::Justification::centredLeft);
    g.drawText (hint.isNotEmpty() ? hint : U8 ("Click a bar to hold it on loop, shift-click to hold a run, then Commit to keep evolving from it."), X, history.getBottom() + 4, getWidth() - 2 * X, 16, juce::Justification::centredLeft);
    // macros
    g.setColour (NCol::faint); g.fillRect (X, tabArea.getY() - 6, getWidth() - 2 * X, 1);
    g.setColour (NCol::mute); g.setFont (NCol::font (11.f));
    g.drawText ("SIZE", sizeB[0].getX() - 44, tabArea.getY(), 40, tabArea.getHeight(), juce::Justification::centredRight);
    if (tab != 1)
    {
        if (tab != 0) return;
        g.setColour (NCol::mute); g.drawText (U8 ("fresh \xc2\xb7 lock \xc2\xb7 shuf"), macros[3]->getX(), macros[3]->getBottom() + 2, 160, 16, juce::Justification::centredLeft);
        return;
    }
    // kit
    g.setColour (NCol::mute); g.setFont (NCol::font (11.f)); g.drawText ("KEY", clubKey.getX() - 34, clubArea.getY(), 30, clubArea.getHeight(), juce::Justification::centredRight);
    const int er = editingRole();
    if (er >= 0)
    {
        const int y = clubArea.getBottom() + 6;
        drawRoleMark (g, er, X, y + kitRowH / 2);
        g.setColour (NCol::ink); g.setFont (NCol::font (13.f));
        g.drawText (roleName ((Role) er), X + 14, y, 80, kitRowH, juce::Justification::centredLeft);
        g.setColour (NCol::faint); g.fillRect (X, y + kitRowH + 2, getWidth() - 2 * X, 1);
        g.setColour (NCol::mute); g.setFont (NCol::font (11.f));
        g.drawText (U8 ("double-click another number to edit it \xc2\xb7 drag the handles: attack, hold, decay and sustain, release \xc2\xb7 shift = fine, no snapping"),
                    X, getHeight() - 20, getWidth() - 2 * X, 16, juce::Justification::centredLeft);
        return;
    }
    g.setColour (dragOver ? NCol::acc : NCol::beat);
    const float dash[] = { 4.f, 3.f };
    juce::Path pth; pth.addRectangle (dropArea.toFloat()); juce::Path dashed; juce::PathStrokeType (1.f).createDashedStroke (dashed, pth, dash, 2); g.fillPath (dashed);
    g.setColour (NCol::ink); g.setFont (NCol::font (12.f));
    g.drawText ("[+] Drop a long recording", dropArea.reduced (14, 0), juce::Justification::centredLeft);
    g.setColour (NCol::mute);
    g.drawText (U8 ("\xc2\xb7 WAV, AIFF, FLAC, MP3 or OGG up to about 30 minutes, or use Load recording"), dropArea.reduced (14, 0).withTrimmedLeft (200), juce::Justification::centredLeft, true);
    const auto status = proc.recordingStatus(); const float prog = proc.recordingProgress();
    g.setFont (NCol::font (11.f));
    g.drawFittedText (proc.clubBusy() ? juce::String ("Finishing the kit...") : proc.clubStatus().isNotEmpty() && status.isEmpty() ? proc.clubStatus() : status.isNotEmpty() ? status : juce::String ("Synth kit: 6 variations per role, so Variety is audible before you load anything."),
                      X, dropArea.getBottom() + 4, getWidth() - 2 * X, 18, juce::Justification::centredLeft, 1);
    if (prog > 0 && prog < 1) { g.setColour (NCol::track); g.fillRect (dropArea.getX(), dropArea.getBottom() - 2, dropArea.getWidth(), 2); g.setColour (NCol::acc); g.fillRect (dropArea.getX(), dropArea.getBottom() - 2, (int) (dropArea.getWidth() * prog), 2); }
    for (int r = 0; r < numRoles; ++r)
    {
        const int y = poolsArea.getY() + r * kitRowH;
        drawRoleMark (g, r, X, y + kitRowH / 2);
        g.setColour (NCol::ink2); g.setFont (NCol::font (13.f));
        g.drawText (roleName ((Role) r), X + 14, y, 80, kitRowH, juce::Justification::centredLeft);
    }
    g.setColour (NCol::mute); g.setFont (NCol::font (11.f));
    g.drawText (U8 ("upright triangle = main sample, tilted = alternative \xc2\xb7 click = hear \xc2\xb7 right-click = make it the main sample \xc2\xb7 double-click = edit \xc2\xb7 drag the encoders, double-click to reset"),
                X, poolsArea.getBottom() + 2, getWidth() - 2 * X, 16, juce::Justification::centredLeft);
}

void NodalView::resized()
{
    const int X = 34, W = getWidth() - 2 * X;
    int x = X + 216;
    if (isStandalone())
    {
        playB.setBounds (x, 22, 82, 32); x += 92;
        tempo.setBounds (x, 22, 58, 32); x += 96;
    }
    else
    {
        x += 30;   // room for the RATE label
        for (auto& b : rateB) { b.setBounds (x, 22, 29, 32); x += 30; }
        x += 18;
    }
    juce::ignoreUnused (x);
    auto top = juce::Rectangle<int> (X, 22, W, 32);
    flen[2].setBounds (top.removeFromRight (34)); flen[1].setBounds (top.removeFromRight (28)); flen[0].setBounds (top.removeFromRight (28));
    freezeB.setBounds (top.removeFromRight (76)); top.removeFromRight (10);
    lockSeedB.setBounds (top.removeFromRight (96)); top.removeFromRight (6);
    seed.setBounds (top.removeFromRight (78));
    auto row2 = juce::Rectangle<int> (X, 56, W, 32);
    prevB.setBounds (row2.removeFromLeft (28)); presetBox.setBounds (row2.removeFromLeft (250)); nextB.setBounds (row2.removeFromLeft (28));
    tempB.setBounds (row2.removeFromRight (106)); fillB.setBounds (row2.removeFromRight (56)); randomB.setBounds (row2.removeFromRight (76));
    remixB.setBounds (row2.removeFromRight (66)); shuffleB.setBounds (row2.removeFromRight (82));
    statusArea = { X, 92, W, 18 };
    grid.setBounds (X, 116, W, GridView::rulerH + 6 * GridView::rowH + 4);
    history.setBounds (X, grid.getBottom() + 46, W - 180, 50);
    releaseB.setBounds (history.getRight() + 20, history.getY() - 28, 76, 26); commitB.setBounds (releaseB.getRight() + 4, history.getY() - 28, 76, 26);
    tabArea = { X, history.getBottom() + 30, W, 28 };
    {
        auto ta = tabArea;
        tabStartB.setBounds (ta.removeFromLeft (104)); ta.removeFromLeft (4); tabMacrosB.setBounds (ta.removeFromLeft (80)); ta.removeFromLeft (4);
        tabPerformB.setBounds (ta.removeFromLeft (88)); ta.removeFromLeft (4); tabKitB.setBounds (ta.removeFromLeft (56)); ta.removeFromLeft (30);
        undoB.setBounds (ta.removeFromLeft (56)); redoB.setBounds (ta.removeFromLeft (56));
        for (int i = (int) sizeB.size() - 1; i >= 0; --i) { sizeB[(size_t) i].setBounds (ta.removeFromRight (50)); ta.removeFromRight (2); }
    }
    const int panelY = tabArea.getBottom() + 18;
    startTab.setBounds (X, panelY, W, 170); perform.setBounds (X, panelY, W, PerformPanel::kHeight);
    { int sx = X + 150; static const int sw[] = { 88, 60, 68, 92, 92, 86 }; for (int i = 0; i < 6; ++i) { stepB[(size_t) i].setBounds (sx, grid.getBottom() + 3, sw[i], 20); sx += sw[i] + 4; } }
    macroArea = { X, panelY, W, 120 };
    const int gap = 28;
    for (int rowI = 0; rowI < 2; ++rowI)
    {
        const int n = 5, w = (W - gap * (n - 1)) / n, y = macroArea.getY() + rowI * 58;
        for (int k = 0; k < n; ++k) macros[(size_t) (rowI == 0 ? k : 5 + k)]->setBounds (X + k * (w + gap), y, w, 34);   // row 2: dynamics, feel, ornament, texture, swing
    }
    memLen.setBounds (macros[3]->getRight() - 84, macros[3]->getBottom() + 1, 84, 18);
    kitArea = { X, panelY, W, 28 };
    auto kh = kitArea;
    synthB.setBounds (kh.removeFromLeft (100)); recB.setBounds (kh.removeFromLeft (140)); loadB.setBounds (kh.removeFromLeft (150)); recentB.setBounds (kh.removeFromLeft (74)); refreshB.setBounds (kh.removeFromLeft (160));
    spanEnc->setBounds (kh.removeFromRight (160).withHeight (28)); kh.removeFromRight (16); fitB.setBounds (kh.removeFromRight (110));
    clubArea = { X, kitArea.getBottom() + 8, W, 30 };
    {
        auto ca = clubArea;
        for (auto& e : clubEnc) { e->setBounds (ca.removeFromLeft (220).withHeight (28)); ca.removeFromLeft (24); }
        ca.removeFromLeft (30); clubKey.setBounds (ca.removeFromLeft (110)); clubLevelB.setBounds (ca.removeFromRight (150));
    }
    dropArea = { X, clubArea.getBottom() + 6, W, 30 };
    poolsArea = { X, dropArea.getBottom() + 26, W, numRoles * kitRowH };
    const int chipsX = X + 100, encX = chipsX + 8 * 34 + 14, encW = (getWidth() - X - encX - 70 - 4 * 12) / 5;
    std::array<int, numRoles> perRole {};
    for (auto& c : chips)
    {
        int role = 0, seen = 0;
        for (int r = 0; r < numRoles; ++r) { const int n = (int) snap.poolIds[(size_t) r].size(); if (&c - &chips[0] < seen + n) { role = r; break; } seen += n; }
        const int k = perRole[(size_t) role]++;
        c->setBounds (chipsX + k * 34, rowY (role) + 3, 32, kitRowH - 6);
    }
    for (int r = 0; r < numRoles; ++r)
    {
        const int y = rowY (r) + 2;
        for (int k = 0; k < 5; ++k) kitEnc[(size_t) (r * 5 + k)]->setBounds (encX + k * (encW + 12), y, encW, 28);
        snapB[(size_t) r].setBounds (getWidth() - X - 62, y, 62, 28);
    }
    const int edTop = clubArea.getBottom() + 6 + kitRowH + 10;
    sampleEdArea = { X, edTop, W, getHeight() - edTop - 26 };
    if (sampleEd) sampleEd->setBounds (sampleEdArea);
}

int NodalView::rowY (int r) const
{
    const int er = editingRole();
    if (er >= 0) return clubArea.getBottom() + 6;   // only the edited role is shown, at the top
    return poolsArea.getY() + r * kitRowH;
}

void NodalView::mouseDown (const juce::MouseEvent& e)
{
    // right-click (or ctrl-click) a slice number: make it the main sample for its role
    auto* b = dynamic_cast<juce::TextButton*> (e.eventComponent);
    if (! b || ! (bool) b->getProperties()["chip"] || ! e.mods.isPopupMenu()) return;
    b->getProperties().set ("right", true);
    const int role = b->getProperties()["role"], rank = b->getProperties()["rank"];
    if (rank <= 0) return;
    proc.post ([role, rank] (Player& pl) {
        auto& P = pl.pool ((Role) role); if (rank >= (int) P.size()) return;
        auto sl = P[(size_t) rank]; P.erase (P.begin() + rank); P.insert (P.begin(), sl);
        pl.spanChanged(); pl.audition ((Role) role, 0);
    });
    showHint (juce::String (roleName ((Role) role)) + ": slice " + b->getButtonText() + " is now the main sample. It plays from the next hit.");
}

void NodalView::drawRoleMark (juce::Graphics& g, int r, int x, int cy) const
{
    // the role's square, which pulses each time the role plays
    const double age = juce::Time::getMillisecondCounterHiRes() - hitAt[(size_t) r];
    const float fl = age < 220 ? (float) (1 - age / 220) : 0.f;
    const float sz = 6.f + 5.f * fl;
    if (fl > 0) { g.setColour (NCol::role (r).withAlpha (0.25f * fl)); g.fillRect (juce::Rectangle<float> (sz + 8, sz + 8).withCentre ({ x + 3.f, (float) cy })); }
    g.setColour (NCol::role (r).brighter (0.5f * fl));
    g.fillRect (juce::Rectangle<float> (sz, sz).withCentre ({ x + 3.f, (float) cy }));
}

bool NodalView::shownPresetValid() const { return ! proc.presets().empty(); }

//==============================================================================
NodalEditor::NodalEditor (NodalProcessor& p) : AudioProcessorEditor (p), proc (p), view (p)
{
    addAndMakeVisible (view);
    view.onSize = [this] (float s) { applyScale (s); };
    float scale = proc.uiScale;
    if (scale <= 0.f)
    {   // first open: the Kit tab takes up at most 80% of the screen's height
        scale = 1.f;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.6f, 1.f, 0.8f * (float) d->userArea.getHeight() / (float) designH);
    }
    setResizable (true, true);
    applyScale (scale);
}
void NodalEditor::applyScale (float scale)
{
    const int h = view.contentHeight();
    getConstrainer()->setFixedAspectRatio ((double) designW / h);
    setResizeLimits ((int) (designW * 0.5f), (int) (h * 0.5f), (int) (designW * 1.6f), (int) (h * 1.6f));
    setSize (juce::roundToInt (designW * scale), juce::roundToInt (h * scale));
    resized();
}
void NodalEditor::resized()
{
    const float scale = (float) getWidth() / designW;
    proc.uiScale = scale;
    view.setTransform (juce::AffineTransform::scale (scale));
    view.setBounds (0, 0, designW, view.contentHeight());
}

//==============================================================================
EditKnob::EditKnob (juce::String l, juce::NormalisableRange<float> r, float rs, std::function<juce::String (float)> f, bool bi)
    : label (std::move (l)), range (r), reset (rs), fmt (std::move (f)), bipolar (bi)
{
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}
void EditKnob::paint (juce::Graphics& g)
{
    const float v = get ? get() : reset;
    auto b = getLocalBounds();
    g.setFont (NCol::font (10.f)); g.setColour (NCol::mute);
    g.drawText (label, b.removeFromTop (14), juce::Justification::centredLeft);
    g.setColour (NCol::ink2); g.setFont (NCol::font (11.f));
    g.drawText (fmt (v), getLocalBounds().removeFromTop (14), juce::Justification::centredRight);
    const float th = 4.f, y = (float) getHeight() - 6.f;
    const auto tr = juce::Rectangle<float> (0, y - th / 2, (float) getWidth(), th);
    g.setColour (NCol::track); g.fillRoundedRectangle (tr, th / 2);
    const float pos = range.convertTo0to1 (juce::jlimit (range.start, range.end, v)) * (float) getWidth();
    const float a = bipolar ? juce::jmin (pos, getWidth() * 0.5f) : 0.f, e = bipolar ? juce::jmax (pos, getWidth() * 0.5f) : pos;
    g.setColour (NCol::acc); g.fillRoundedRectangle (juce::Rectangle<float> (a, tr.getY(), juce::jmax (0.f, e - a), th), th / 2);
    g.setColour (dragging ? NCol::acc : NCol::ink);
    g.fillRect (juce::Rectangle<float> (2.f, 10.f).withCentre ({ juce::jlimit (1.f, getWidth() - 1.f, pos), tr.getCentreY() }));
}
void EditKnob::mouseDown (const juce::MouseEvent&) { startNorm = range.convertTo0to1 (juce::jlimit (range.start, range.end, get ? get() : reset)); dragging = true; repaint(); }
void EditKnob::mouseDrag (const juce::MouseEvent& e)
{
    const float d = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / 220.f * (e.mods.isShiftDown() ? 0.2f : 1.f);
    if (set) set (range.convertFrom0to1 (juce::jlimit (0.f, 1.f, startNorm + d)), false);
    repaint();
}
void EditKnob::mouseUp (const juce::MouseEvent&) { dragging = false; if (set) set (get ? get() : reset, true); repaint(); }
void EditKnob::mouseDoubleClick (const juce::MouseEvent&) { if (set) set (reset, true); repaint(); }
void EditKnob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const float n = juce::jlimit (0.f, 1.f, range.convertTo0to1 (get ? get() : reset) + (w.deltaY + w.deltaX) * 0.05f);
    if (set) set (range.convertFrom0to1 (n), true);
    repaint();
}

//==============================================================================
static juce::NormalisableRange<float> skewed (float lo, float hi, float centre) { juce::NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; }

SampleEditorPanel::SampleEditorPanel (NodalView& e) : ed (e)
{
    for (auto* b : { &prevHitB, &nextHitB, &reverseB, &resetB, &mainB, &playB, &closeB }) addAndMakeVisible (*b);
    for (auto* b : { &playB, &closeB }) b->getProperties().set ("hi", true);
    prevHitB.onClick = [this] { jumpHit (-1); };
    nextHitB.onClick = [this] { jumpHit (1); };
    prevHitB.setTooltip ("Move the start to the previous sound the analyser found");
    nextHitB.setTooltip ("Move the start to the next sound the analyser found");
    reverseB.onClick = [this] { live.reverse = ! live.reverse; apply (true); };
    resetB.setTooltip ("Back to the slice as the analyser made it");
    resetB.onClick = [this] { live = {}; apply (true); opened(); };
    mainB.onClick = [this] { const auto& v = ed.proc.sliceEditor(); ed.proc.makeMain (v.role, v.id); };
    playB.onClick = [this] { const auto& v = ed.proc.sliceEditor(); ed.proc.auditionSlice (v.role, v.id); };
    closeB.onClick = [this] { ed.closeSliceEditor(); };
    const char* fl[] = { "Off", "HP", "BP", "LP", "Peak" };
    for (int i = 0; i < 5; ++i)
    {
        auto& b = filterB[(size_t) i]; b.setButtonText (fl[i]); b.getProperties().set ("chip", true); b.getProperties().set ("size", 11.f); addAndMakeVisible (b);
        b.onClick = [this, i] { live.filter = i; apply (true); };
    }
    auto ms = [] (float v) { return fmtMs (v); };
    auto add = [this] (const char* l, juce::NormalisableRange<float> r, float rs, std::function<juce::String (float)> f, std::function<double& (nodal::SliceEdit&)> field, bool bi = false) {
        auto k = std::make_unique<EditKnob> (l, r, rs, std::move (f), bi);
        k->get = [this, field] { return (float) field (live); };
        k->set = [this, field] (float v, bool fin) { field (live) = v; apply (fin); };
        addAndMakeVisible (*k); knobs.push_back (std::move (k));
    };
    add ("ATTACK", skewed (0, 500, 40), 0, ms, [] (nodal::SliceEdit& x) -> double& { return x.attackMs; });
    add ("HOLD", skewed (0, 2000, 150), 0, ms, [] (nodal::SliceEdit& x) -> double& { return x.holdMs; });
    add ("DECAY", skewed (0, 4000, 300), 0, [] (float v) { return v <= 0 ? juce::String ("off") : fmtMs (v); }, [] (nodal::SliceEdit& x) -> double& { return x.decayMs; });
    add ("SUSTAIN", { 0, 1 }, 1, [] (float v) { return juce::String ((int) std::lround (v * 100)) + "%"; }, [] (nodal::SliceEdit& x) -> double& { return x.sustain; });
    {   // RELEASE: the role's release (shared by all its slices), the R of the envelope
        juce::NormalisableRange<float> rr (0, 10000); rr.setSkewForCentre (250);
        auto k = std::make_unique<EditKnob> ("RELEASE", rr, 0, [] (float v) { return fmtMs (v); });
        auto relId = [this] { return "rel_" + NodalProcessor::roleKey (std::max (0, ed.proc.sliceEditor().role)); };
        k->get = [this] { return (float) (ed.heardSeconds (std::max (0, ed.proc.sliceEditor().role)) * 1000); };
        k->set = [this, relId] (float v, bool fin) {
            if (auto* p = ed.proc.apvts.getParameter (relId()))
            {
                const float ms = juce::jlimit (0.f, (float) nodal::relMaxSeconds ((nodal::Role) ed.proc.sliceEditor().role) * 1000, v);
                p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (ms)); p->endChangeGesture();
            }
            if (fin) { const auto& sv = ed.proc.sliceEditor(); ed.proc.auditionSlice (sv.role, sv.id); }
            repaint();
        };
        addAndMakeVisible (*k); knobs.push_back (std::move (k));
    }
    add ("FREQ", skewed (20, 20000, 1000), 1000, [] (float v) { return v < 1000 ? juce::String ((int) v) + " Hz" : juce::String (v / 1000, 1) + " kHz"; }, [] (nodal::SliceEdit& x) -> double& { return x.freq; });
    add ("Q", skewed (0.2f, 18, 1.5f), 0.707f, [] (float v) { return juce::String (v, 2); }, [] (nodal::SliceEdit& x) -> double& { return x.q; });
    add ("GAIN", { -18, 18 }, 0, [] (float v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; }, [] (nodal::SliceEdit& x) -> double& { return x.filterDb; }, true);
    static const char* kt[] = {
        "ATTACK: fade the slice in over this time. 0 keeps its own attack.",
        "HOLD: stay at full level this long after the attack, before the decay starts",
        "DECAY: then fall to the sustain level over this time. Off keeps full level until the release.",
        "SUSTAIN: the level after the decay, until the role's release ends the sound",
        "RELEASE: how long each hit of this role sounds, ending with a short fade so it never clicks. It's shared by all of the role's slices (the R of the envelope), and also set by dragging a lane in the grid. Double-click for the natural length.",
        "FREQ: the filter's frequency",
        "Q: the filter's width. Low is gentle and wide, high is narrow and resonant.",
        "GAIN: for Peak, the boost or cut at FREQ. For HP, BP and LP, the level after the filter." };
    for (size_t i = 0; i < knobs.size(); ++i) knobs[i]->setTooltip (kt[i]);
    reverseB.setTooltip ("Play the slice backwards");
    mainB.setTooltip ("Make this slice the role's main sample");
    playB.setTooltip ("Hear the slice");
    for (auto& b : filterB) b.setTooltip ("Filter type: off, high-pass, band-pass, low-pass or peak");
    NodalView::noKeyboardFocus (*this);
    startTimerHz (20);
}

void SampleEditorPanel::opened()
{
    const auto& v = ed.proc.sliceEditor();
    live = v.edit;
    viewLen = juce::jlimit (0.25, 8.0, std::max (2.0, v.natSec * 1.5));
    viewStart = v.rec ? v.startSec() - viewLen * 0.2 : 0;
    const bool rec = v.rec;
    prevHitB.setEnabled (rec); nextHitB.setEnabled (rec);
    repaint();
}

void SampleEditorPanel::timerCallback()
{
    if (dirty && drag == Drag::none)
    {
        dirty = false;
        applyNow();
    }
    reverseB.setToggleState (live.reverse, juce::dontSendNotification);
    for (int i = 0; i < 5; ++i) filterB[(size_t) i].setToggleState (live.filter == i, juce::dontSendNotification);
    for (size_t i = 5; i < knobs.size(); ++i) knobs[i]->setAlpha (live.filter == 0 ? 0.35f : 1.f);
}
void SampleEditorPanel::applyNow()
{
    ed.proc.setSliceEdit (live, auditionWhenApplied);
    auditionWhenApplied = false;
    live = ed.proc.sliceEditor().edit;   // the processor may clamp the start
    repaint();
}

void SampleEditorPanel::resized()
{
    auto r = getLocalBounds();
    header = r.removeFromTop (24);
    {
        auto h = header;
        closeB.setBounds (h.removeFromRight (58)); playB.setBounds (h.removeFromRight (52)); mainB.setBounds (h.removeFromRight (94));
        resetB.setBounds (h.removeFromRight (62)); reverseB.setBounds (h.removeFromRight (80)); h.removeFromRight (10);
        nextHitB.setBounds (h.removeFromRight (64)); prevHitB.setBounds (h.removeFromRight (64));
    }
    r.removeFromTop (6);
    auto right = r.removeFromRight (300); r.removeFromRight (16);
    auto knobRow = r.removeFromBottom (32); r.removeFromBottom (8);
    wave = r;
    const int kw = (knobRow.getWidth() - 4 * 14) / 5;
    for (int i = 0; i < 5; ++i) knobs[(size_t) i]->setBounds (knobRow.getX() + i * (kw + 14), knobRow.getY(), kw, 32);
    auto chipsRow = right.removeFromTop (22);
    for (auto& b : filterB) { b.setBounds (chipsRow.removeFromLeft (52)); chipsRow.removeFromLeft (2); }
    right.removeFromTop (6);
    auto fk = right.removeFromBottom (32); right.removeFromBottom (8);
    plot = right;
    const int fw = (fk.getWidth() - 2 * 12) / 3;
    for (int i = 0; i < 3; ++i) knobs[(size_t) (5 + i)]->setBounds (fk.getX() + i * (fw + 12), fk.getY(), fw, 32);
}

float SampleEditorPanel::xOf (double sec) const { return (float) wave.getX() + (float) ((sec - viewStart) / viewLen) * (float) wave.getWidth(); }
double SampleEditorPanel::secOf (float x) const { return viewStart + (x - wave.getX()) / (double) wave.getWidth() * viewLen; }
double SampleEditorPanel::heardSec() const
{
    const auto& v = ed.proc.sliceEditor();
    return std::min (ed.heardSeconds (v.role) * std::pow (2.0, ed.param ("tune_" + NodalProcessor::roleKey (v.role)) / 12), v.context.size() / v.sr);
}

void SampleEditorPanel::paint (juce::Graphics& g)
{
    const auto& v = ed.proc.sliceEditor();
    if (! v.open) return;
    const auto col = NCol::role (v.role);
    g.setColour (col); g.fillRect (header.getX(), header.getCentreY() - 3, 6, 6);
    g.setColour (NCol::ink); g.setFont (NCol::font (12.f, true));
    const juce::String what = juce::String (roleName ((nodal::Role) v.role)).toUpperCase() + DOT + "SLICE " + juce::String (v.id);
    g.drawText (what, header.withTrimmedLeft (14), juce::Justification::centredLeft);
    g.setColour (NCol::mute); g.setFont (NCol::font (11.f));
    const int sx = header.getX() + 14 + (int) (what.length() * 7.6f) + 12;
    juce::String info = v.rec ? "start " + clockText (v.startSec())
                                 + (live.shift != 0 ? " (" + juce::String (live.shift > 0 ? "+" : "") + juce::String ((int) std::lround (live.shift * 1000)) + " ms)" : juce::String())
                              : juce::String ("synth sound");
    info << DOT << "drag the waveform to move the start, scroll to zoom";
    g.drawText (info, sx, header.getY(), prevHitB.getX() - sx - 8, header.getHeight(), juce::Justification::centredLeft, true);

    // ---- waveform ----
    g.setColour (NCol::track); g.fillRect (wave);
    const double start = v.rec ? v.contextStartSec + 0 : 0;
    const double sliceStart = v.rec ? v.analyserStartSec + live.shift : 0;
    const double heard = heardSec();
    // heard region and natural length
    g.setColour (col.withAlpha (0.10f));
    g.fillRect (juce::Rectangle<float> (xOf (sliceStart), (float) wave.getY(), xOf (sliceStart + heard) - xOf (sliceStart), (float) wave.getHeight()).getIntersection (wave.toFloat()));
    const float midY = (float) wave.getCentreY(), half = wave.getHeight() * 0.46f;
    float viewPeak = 0.05f;   // scale the drawing to the loudest point in view, so quiet recordings still show
    {
        const auto a0 = (int64_t) std::max (0.0, (viewStart - start) * v.sr), a1 = std::min ((int64_t) v.context.size(), (int64_t) ((viewStart + viewLen - start) * v.sr));
        for (int64_t i = a0; i < a1; ++i) viewPeak = std::max (viewPeak, std::abs (v.context[(size_t) i]));
    }
    for (int px = 0; px < wave.getWidth(); ++px)
    {
        const double t0 = secOf ((float) (wave.getX() + px)), t1 = secOf ((float) (wave.getX() + px + 1));
        const auto i0 = (int64_t) ((t0 - start) * v.sr), i1 = std::max (i0 + 1, (int64_t) ((t1 - start) * v.sr));
        if (i1 <= 0 || i0 >= (int64_t) v.context.size()) continue;
        float mx = 0;
        for (int64_t i = std::max<int64_t> (0, i0); i < std::min<int64_t> ((int64_t) v.context.size(), i1); ++i) mx = std::max (mx, std::abs (v.context[(size_t) i]));
        const double tt = t0 - sliceStart;
        const bool in = tt >= 0 && tt < heard;
        g.setColour (in ? col.withAlpha (0.9f) : NCol::mute.withAlpha (0.5f));
        const float hgt = std::min (1.f, mx / viewPeak) * half;
        g.fillRect ((float) (wave.getX() + px), midY - hgt, 1.f, std::max (1.f, hgt * 2));
    }
    // analyser hits
    g.setColour (NCol::beat);
    for (double h : v.hitsSec) { const float x = xOf (h); if (x >= wave.getX() && x <= wave.getRight()) g.fillRect (x, (float) wave.getBottom() - 8, 1.f, 8.f); }
    // start and natural end
    g.setColour (NCol::acc);
    g.fillRect (xOf (sliceStart), (float) wave.getY(), 1.5f, (float) wave.getHeight());
    g.setColour (NCol::ink2.withAlpha (0.6f));
    const float natX = xOf (sliceStart + v.natSec);
    for (float y = (float) wave.getY(); y < wave.getBottom(); y += 6) g.fillRect (natX, y, 1.f, 3.f);
    // envelope (and the role's release at the end)
    {
        juce::Path env;
        const float top = (float) wave.getY() + 6, bot = (float) wave.getBottom() - 4;
        auto yOf = [&] (double lvl) { return bot - (float) lvl * (bot - top); };
        const double a = live.attackMs / 1000, h = live.holdMs / 1000, d = live.decayMs / 1000;
        env.startNewSubPath (xOf (sliceStart), yOf (live.attackMs > 0 ? 0 : 1));
        env.lineTo (xOf (sliceStart + a), yOf (1));
        env.lineTo (xOf (sliceStart + a + h), yOf (1));
        const double sus = d > 0 ? live.sustain : 1.0;
        env.lineTo (xOf (sliceStart + a + h + d), yOf (sus));
        env.lineTo (xOf (sliceStart + heard), yOf (sus));
        env.lineTo (xOf (sliceStart + heard), yOf (0));
        g.setColour (NCol::ink.withAlpha (0.85f)); g.strokePath (env, juce::PathStrokeType (1.2f));
        auto handle = [&] (double t, double lvl, bool on) {
            g.setColour (on ? NCol::acc : NCol::ink);
            g.fillRect (juce::Rectangle<float> (7, 7).withCentre ({ xOf (sliceStart + t), yOf (lvl) }));
        };
        handle (a, 1, drag == Drag::attack); handle (a + h, 1, drag == Drag::hold); handle (a + h + d, sus, drag == Drag::decay);
        handle (heard, 0, drag == Drag::release);
        g.setFont (NCol::font (10.f)); g.setColour (NCol::mute);
        g.drawText ("RELEASE " + fmtMs (heard * 1000), juce::Rectangle<float> (xOf (sliceStart + heard) + 6, bot - 14, 120, 12), juce::Justification::centredLeft);
    }
    g.setColour (NCol::mute); g.setFont (NCol::font (10.f));
    g.drawText (juce::String (viewLen, viewLen < 1 ? 2 : 1) + " s", wave.reduced (6, 4), juce::Justification::topRight);

    // ---- filter response ----
    g.setColour (NCol::track); g.fillRect (plot);
    g.setColour (NCol::beat);
    const float zeroY = (float) plot.getY() + plot.getHeight() * 0.5f;
    g.fillRect ((float) plot.getX(), zeroY, (float) plot.getWidth(), 1.f);
    for (double f : { 100.0, 1000.0, 10000.0 })
    {
        const float x = plot.getX() + (float) (std::log (f / 20) / std::log (1000.0)) * plot.getWidth();
        g.fillRect (x, (float) plot.getY(), 1.f, (float) plot.getHeight());
    }
    nodal::Biquad b;
    if (nodal::editFilter (live, v.sr, b))
    {
        juce::Path resp;
        const float makeup = live.filter == 4 ? 1.f : (float) std::pow (10.0, live.filterDb / 20);
        for (int px = 0; px <= plot.getWidth(); px += 2)
        {
            const double f = 20 * std::pow (1000.0, px / (double) plot.getWidth());
            const double db = juce::jlimit (-30.0, 24.0, 20 * std::log10 (std::max (1e-6, b.magnitudeAt (f, v.sr) * makeup)));
            const float y = zeroY - (float) db / 30.f * plot.getHeight() * 0.5f;
            if (px == 0) resp.startNewSubPath ((float) plot.getX(), y); else resp.lineTo ((float) (plot.getX() + px), y);
        }
        g.setColour (col); g.strokePath (resp, juce::PathStrokeType (1.5f));
    }
    else { g.setColour (NCol::mute); g.drawText ("filter off", plot, juce::Justification::centred); }
    g.setColour (NCol::mute); g.setFont (NCol::font (9.f));
    g.drawText ("100", plot.getX() + (int) (plot.getWidth() * std::log (5.0) / std::log (1000.0)) + 2, plot.getBottom() - 12, 30, 12, juce::Justification::left);
    g.drawText ("1k", plot.getX() + (int) (plot.getWidth() * std::log (50.0) / std::log (1000.0)) + 2, plot.getBottom() - 12, 30, 12, juce::Justification::left);
    g.drawText ("10k", plot.getX() + (int) (plot.getWidth() * std::log (500.0) / std::log (1000.0)) + 2, plot.getBottom() - 12, 30, 12, juce::Justification::left);
}

SampleEditorPanel::Drag SampleEditorPanel::hitTest (juce::Point<float> p) const
{
    const auto& v = ed.proc.sliceEditor();
    const double s0 = v.rec ? v.analyserStartSec + live.shift : 0;
    const float top = (float) wave.getY() + 6, bot = (float) wave.getBottom() - 4;
    const double a = live.attackMs / 1000, h = live.holdMs / 1000, d = live.decayMs / 1000;
    const double sus = d > 0 ? live.sustain : 1.0;
    auto near = [&] (double t, double lvl) { return p.getDistanceFrom ({ xOf (s0 + t), bot - (float) lvl * (bot - top) }) < 9.f; };
    if (near (a + h + d, sus)) return Drag::decay;
    if (near (a + h, 1)) return Drag::hold;
    if (near (a, 1)) return Drag::attack;
    if (near (heardSec(), 0)) return Drag::release;
    return wave.contains (p.toInt()) && v.rec ? Drag::scrub : Drag::none;
}
void SampleEditorPanel::mouseMove (const juce::MouseEvent& e)
{
    const auto h = hitTest (e.position);
    setMouseCursor (h == Drag::scrub ? juce::MouseCursor::DraggingHandCursor : h == Drag::none ? juce::MouseCursor::NormalCursor : juce::MouseCursor::CrosshairCursor);
}
void SampleEditorPanel::mouseDown (const juce::MouseEvent& e)
{
    drag = hitTest (e.position);
    dragShift0 = live.shift; dragA0 = live.attackMs; dragH0 = live.holdMs; dragD0 = live.decayMs; dragS0 = live.sustain;
    if (drag == Drag::release)
        if (auto* p = ed.proc.apvts.getParameter ("rel_" + NodalProcessor::roleKey (ed.proc.sliceEditor().role))) p->beginChangeGesture();
    repaint();
}
void SampleEditorPanel::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Drag::none) return;
    const auto& v = ed.proc.sliceEditor();
    const double dt = e.getDistanceFromDragStartX() / (double) wave.getWidth() * viewLen * (e.mods.isShiftDown() ? 0.2 : 1.0);
    const float top = (float) wave.getY() + 6, bot = (float) wave.getBottom() - 4;
    switch (drag)
    {
        case Drag::scrub:
        {   // move the start through the recording: the start marker follows the mouse
            double shift = dragShift0 + dt;
            if (! e.mods.isShiftDown())
                for (double h : v.hitsSec)
                    if (std::abs (xOf (h) - xOf (v.analyserStartSec + shift)) < 6.f) { shift = h - v.analyserStartSec; break; }
            live.shift = juce::jlimit (v.contextStartSec - v.analyserStartSec, v.contextEndSec() - 0.05 - v.analyserStartSec, shift);
            break;
        }
        case Drag::attack: live.attackMs = juce::jlimit (0.0, 500.0, dragA0 + dt * 1000); break;
        case Drag::hold:   live.holdMs = juce::jlimit (0.0, 2000.0, dragH0 + dt * 1000); break;
        case Drag::decay:
            live.decayMs = juce::jlimit (0.0, 4000.0, dragD0 + dt * 1000);
            live.sustain = juce::jlimit (0.0, 1.0, (double) ((bot - e.position.y) / (bot - top)));
            if (live.decayMs > 0 && dragD0 == 0 && live.sustain > 0.98) live.sustain = 0.5;   // pulling out a decay starts it somewhere audible
            break;
        case Drag::release:
        {
            const double s0 = v.rec ? v.analyserStartSec + live.shift : 0;
            const double heardBuf = juce::jlimit (0.001, nodal::relMaxSeconds ((nodal::Role) v.role), secOf (e.position.x) - s0);
            const double rate = std::pow (2.0, ed.param ("tune_" + NodalProcessor::roleKey (v.role)) / 12);
            if (auto* p = ed.proc.apvts.getParameter ("rel_" + NodalProcessor::roleKey (v.role)))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) (heardBuf / rate * 1000)));
            break;
        }
        case Drag::none: break;
    }
    repaint();
}
void SampleEditorPanel::mouseUp (const juce::MouseEvent&)
{
    if (drag == Drag::release)
    {
        if (auto* p = ed.proc.apvts.getParameter ("rel_" + NodalProcessor::roleKey (ed.proc.sliceEditor().role))) p->endChangeGesture();
        ed.proc.auditionSlice (ed.proc.sliceEditor().role, ed.proc.sliceEditor().id);
    }
    else if (drag != Drag::none) apply (true);
    drag = Drag::none;
    repaint();
}
void SampleEditorPanel::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! wave.contains (e.getPosition())) return;
    const auto& v = ed.proc.sliceEditor();
    const double at = secOf (e.position.x);
    const double len = juce::jlimit (0.25, 8.0, viewLen * std::pow (0.8, (w.deltaY + w.deltaX) * (w.isReversed ? -1 : 1) * 4));
    viewStart = at - (at - viewStart) * len / viewLen;
    viewLen = len;
    const double lo = v.contextStartSec - 0.5, hi = v.contextEndSec() + 0.5 - viewLen;
    viewStart = juce::jlimit (lo, std::max (lo, hi), viewStart);
    repaint();
}
void SampleEditorPanel::jumpHit (int dir)
{
    const auto& v = ed.proc.sliceEditor();
    const double cur = v.analyserStartSec + live.shift;
    double best = cur;
    if (dir > 0) { for (double h : v.hitsSec) if (h > cur + 0.002) { best = h; break; } }
    else for (auto it = v.hitsSec.rbegin(); it != v.hitsSec.rend(); ++it) if (*it < cur - 0.002) { best = *it; break; }
    if (best == cur) return;
    live.shift = best - v.analyserStartSec;
    if (xOf (best) < wave.getX() + 20 || xOf (best) > wave.getRight() - 40) viewStart = best - viewLen * 0.2;
    apply (true);
}
