#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "Panels.h"

// Matrix Pastel with the aquamarine accent (board N, MinMatrixAqua) — the prototype's look.
namespace NCol
{
const juce::Colour bg { 0xff070807 }, ink { 0xffe8e6da }, ink2 { 0xffbdbbaf }, mute { 0xff8c8d80 }, faint { 0xff1a1b17 },
                   beat { 0xff34362e }, track { 0xff171814 }, acc { 0xff7fd1c1 };
inline juce::Colour role (int r)
{
    static const juce::Colour c[] { juce::Colour (0xfff09a86), juce::Colour (0xffebb487), juce::Colour (0xff93d8ca), juce::Colour (0xffd9c27a),
                                    juce::Colour (0xff93b6dd), juce::Colour (0xffaecda4), juce::Colour (0xffdda7b8) };
    return c[juce::jlimit (0, 6, r)];
}
inline juce::String mono() { return juce::Font::getDefaultMonospacedFontName(); }
inline juce::Font font (float size, bool bold = false) { return juce::Font (juce::FontOptions (mono(), size, bold ? juce::Font::bold : juce::Font::plain)); }
}

class NodalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NodalLookAndFeel();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return NCol::font (13.f); }
    juce::Font getPopupMenuFont() override { return NCol::font (13.f); }
    juce::Font getLabelFont (juce::Label& l) override { return NCol::font (l.getFont().getHeight()); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override {}
};

/** An encoder bound to a parameter: drag from anywhere (right or up = more, shift = fine), no jump to the
    click point, double-click resets. Draws a label, its value and the slim track of the prototype. */
class Encoder : public juce::Component, public juce::SettableTooltipClient
{
public:
    Encoder (juce::RangedAudioParameter& p, juce::String label, bool bipolar, std::function<juce::String (float)> fmt, float resetValue);
    std::vector<float> detents;     // values (e.g. octaves) that the drag sticks to, drawn as small notches
    float detentWidth = 0.6f;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::function<float()> displayValue;   // optional: what the track should show (e.g. a natural release)
    float small = 0;                       // 1 = compact kit encoder
private:
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attach;
    juce::String label; bool bipolar; std::function<juce::String (float)> fmt; float reset;
    float startNorm = 0; bool dragging = false;
};

class NodalView;

class GridView : public juce::Component, public juce::TooltipClient
{
public:
    explicit GridView (NodalView& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    // On a lane's steps: drag up/down (or right/left) = that role's release, scroll = its bend
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::String getTooltip() override;           // depends on where the mouse is
    static constexpr int labelW = 340, rowH = 36, rulerH = 18;
    static constexpr int kLaneButtons = 5, buttonsW = 122;
    static juce::Rectangle<int> laneButtonAt (int k);   // inside a row
    int selLane = -1, selStep = -1;                     // the step the buttons under the grid act on
    void selectStep (int lane, int step);
    void applyStep (int what);                          // 1 mute, 2 ghost, 3 delete, 4 clear, 5 clear lane, 6 clear all
    int stepModAt (int lane, int step) const;
private:
    NodalView& ed;
    int laneAt (int y) const;                       // lane index under y, or -1
    int roleOfLane (int lane) const;                // -1 if no such lane
    void flash (int lane, const juce::String& text);
    juce::RangedAudioParameter* dragParam = nullptr;
    float dragStart = 0, wheelAcc = 0;
    int overlayLane = -1; juce::String overlayText; juce::uint32 overlayUntil = 0;
};

class HistoryView : public juce::Component
{
public:
    explicit HistoryView (NodalView& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::vector<const nodal::PlayedBar*> strip() const;   // the bars shown, oldest first (no freeze repeats)
    int64_t selFrom = -1, selTo = -1;
private:
    NodalView& ed;
};

/** A drag value for things that aren't plugin parameters (the sample editor's per-slice settings). */
class EditKnob : public juce::Component, public juce::SettableTooltipClient
{
public:
    EditKnob (juce::String label, juce::NormalisableRange<float> range, float resetValue, std::function<juce::String (float)> fmt, bool bipolar = false);
    std::function<float()> get;
    std::function<void (float, bool finished)> set;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    juce::String label; juce::NormalisableRange<float> range; float reset; std::function<juce::String (float)> fmt; bool bipolar;
    float startNorm = 0; bool dragging = false;
};

/** The sample editor: one slice at a time, opened by double-clicking its number on the Kit tab. A zoomable
    view of the recording around the slice (drag to move its start, scroll to zoom), envelope handles, filter,
    reverse and gain trim. Changes rebuild the slice and swap it into the kit. */
class SampleEditorPanel : public juce::Component, private juce::Timer
{
public:
    explicit SampleEditorPanel (NodalView&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void opened();                                   // a new slice was opened: reset the view
private:
    NodalView& ed;
    juce::TextButton prevHitB { juce::String::fromUTF8 ("\xe2\x80\xb9 hit") }, nextHitB { juce::String::fromUTF8 ("hit \xe2\x80\xba") }, reverseB { "Reverse" },
        resetB { "Reset" }, mainB { "Make main" }, playB { "Play" }, closeB { "Close" };
    std::array<juce::TextButton, 5> filterB;
    std::vector<std::unique_ptr<EditKnob>> knobs;
    juce::Rectangle<int> header, wave, plot;
    double viewStart = 0, viewLen = 2;               // seconds, in recording time
    enum class Drag { none, scrub, attack, hold, decay, release } drag = Drag::none;
    double dragShift0 = 0, dragA0 = 0, dragH0 = 0, dragD0 = 0, dragS0 = 1;
    nodal::SliceEdit live;                           // what is drawn while dragging
    bool dirty = false, auditionWhenApplied = false; // apply() waits for the timer, so knob drags stay light
    void timerCallback() override;
    void apply (bool audition) { dirty = true; auditionWhenApplied |= audition; }
    void applyNow();
    float xOf (double sec) const;
    double secOf (float x) const;
    Drag hitTest (juce::Point<float>) const;
    double heardSec() const;
    void jumpHit (int dir);
};

class NodalView : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit NodalView (NodalProcessor&);
    ~NodalView() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;
    void tick() { timerCallback(); }       // for the snapshot tool
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool shownPresetValid() const;
    void openSliceEditor (int role, int id);
    void closeSliceEditor();
    int editingRole() const { return proc.sliceEditor().open ? proc.sliceEditor().role : -1; }
    void updateKitVisibility();
    void drawRoleMark (juce::Graphics&, int role, int x, int cy) const;
    std::array<uint32_t, nodal::numRoles> lastHitSerial {}; std::array<double, nodal::numRoles> hitAt {}; std::array<int, nodal::numRoles> hitWhich {};
    int rowY (int role) const;

    NodalProcessor& proc;
    NodalProcessor::Snapshot snap;
    const nodal::PlayedBar* heard = nullptr; // the bar under the playhead
    double barFrac = 0;
    float param (const juce::String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void setParam (const juce::String& id, float v);
    double heardSeconds (int role) const;   // release as heard, for trails and readouts
    int rankFor (const nodal::Event& e, int role) const;
    void laneButton (int lane, int which);
    void holdHistory (int64_t from, int64_t to);
    void showHint (const juce::String& s) { hint = s; repaint(); }
    void showTab (int t);                        // 0 = macros, 1 = kit, 2 = start here, 3 = perform
    bool isStandalone() const;
    static void noKeyboardFocus (juce::Component&);
    std::function<void (float)> onSize;          // set by the editor window: resize to this scale
    int contentHeight() const { return tab == 1 ? kitH : tab == 3 ? performH : macrosH; }
    void updateStepButtons();
    static constexpr int macrosH = 664, kitH = 910, performH = 526 + PerformPanel::kHeight + 14;
    static constexpr float kSizes[] = { 0.6f, 0.75f, 0.9f, 1.0f, 1.25f };
    static constexpr int kitRowH = 32;

private:
    NodalLookAndFeel lnf;
    std::unique_ptr<juce::TooltipWindow> tips;     // hover descriptions (none show without one)
    GridView grid { *this };
    HistoryView history { *this };
    juce::TextButton recentB { "Recent" }, refreshB { "Refresh sample set" }, playB { "PLAY" }, prevB { juce::String::fromUTF8 ("\xe2\x80\xb9") }, nextB { juce::String::fromUTF8 ("\xe2\x80\xba") }, lockSeedB { "Lock seed" },
        freezeB { "Freeze" }, shuffleB { "Shuffle" }, remixB { "Remix" }, randomB { "Random" }, fillB { "Fill" }, tempB { "Hold: temp" },
        releaseB { "Release" }, commitB { "Commit" }, synthB { "Synth kit" }, recB { "From recording" }, fitB { "Fit to role" }, loadB { "+ Load recording" };
    std::array<juce::TextButton, 3> flen;
    juce::TextButton tabStartB { "START HERE" }, tabMacrosB { "MACROS" }, tabPerformB { "PERFORM" }, tabKitB { "KIT" }, undoB { "Undo" }, redoB { "Redo" };
    std::array<juce::TextButton, 6> stepB;       // everything the step menu does, in view
    StartPanel startTab; PerformPanel perform;
    std::vector<std::unique_ptr<Encoder>> clubEnc; juce::ComboBox clubKey; juce::TextButton clubLevelB { "Level by the hit" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> clubKeyA;
    std::array<juce::TextButton, 5> sizeB;
    std::array<juce::TextButton, 17> rateB;
    int tab = 0;
    juce::ComboBox presetBox;
    juce::Slider tempo, seed, swing;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tempoA, seedA, swingA;
    std::vector<std::unique_ptr<Encoder>> macros, kitEnc;
    std::unique_ptr<Encoder> spanEnc;
    juce::ComboBox memLen;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> memLenA;
    std::array<juce::TextButton, nodal::numRoles> snapB;
    std::vector<std::unique_ptr<juce::TextButton>> chips;
    std::unique_ptr<SampleEditorPanel> sampleEd;
    juce::Rectangle<int> sampleEdArea;
    std::unique_ptr<juce::FileChooser> chooser;
    bool seedLocked = false, dragOver = false;
    juce::String hint;
    struct Temp { bool on = false; float memory = 0, mutation = 0; } temp;
    int lastPreset = -1; std::array<std::vector<int>, nodal::numRoles> lastIds; bool lastRec = false;

    juce::Rectangle<int> statusArea, tabArea, kitArea, clubArea, dropArea, poolsArea, macroArea;
    void timerCallback() override;
    void buildPresetMenu();
    void rebuildChips();
    void stepPreset (int d);
    juce::String statusText() const;
    static void styleBig (juce::Slider& s, float size);
};

// The plugin window. It hosts the view at its design size (1240 x 870) and scales it to the window, so the
// whole editor fits on smaller screens. It opens at a scale that fits the screen it is on, and remembers the
// size while the plugin stays loaded.
class NodalEditor : public juce::AudioProcessorEditor
{
public:
    explicit NodalEditor (NodalProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (NCol::bg); }
    void tick() { view.tick(); }
    void showTab (int t) { view.showTab (t); }
    void openSliceEditor (int role, int id) { view.openSliceEditor (role, id); }
    static constexpr int designW = 1240, designH = 910;   // the Kit tab; the Macros tab is shorter
    void applyScale (float scale);
private:
    NodalProcessor& proc;
    NodalView view;
};

