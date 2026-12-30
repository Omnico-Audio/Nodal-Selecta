#include "Panels.h"

using namespace nodal;
using selecta::ui::colour;

namespace
{
const char* kRoleKeys[] = { "kick", "snare", "hat", "rim", "bell", "shaker", "texture" };
const int kClipBars[] = { 1, 4, 8, 16 };
struct Velocity { const char* name; int fixed; float scale; };
const Velocity kVelocities[] = { { "As played", 0, 1.f }, { "Softer", 0, 0.75f }, { "Harder", 0, 1.25f }, { "Always 100", 100, 1.f }, { "Always 127", 127, 1.f } };
void paintLabel (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r) { g.drawText (t, r, juce::Justification::centredLeft); }
}

//==============================================================================
StartPanel::StartPanel (NodalProcessor& p) : proc (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (list);
    list.onPick = [this] (int i) { proc.startWith (i); if (onHint) onHint ("Loaded with Density already up. Undo brings back what you had."); };
}
void StartPanel::opened()
{
    if (filled) return;
    filled = true;
    std::vector<selecta::PresetFacts> facts; std::vector<int> order;
    for (auto& p : proc.startPicks()) { facts.push_back (p.facts); order.push_back (p.facts.index); }
    list.set (facts, order);
}
void StartPanel::resized() { list.setBounds (getLocalBounds().withTrimmedTop (30).withHeight (26)); }
void StartPanel::paint (juce::Graphics& g)
{
    g.setFont (selecta::ui::mono (12)); g.setColour (colour (look.theme.secondary));
    paintLabel (g, "Pick one and press play. These open with enough hits to groove. Every preset in the menu above opens bare, at Density 0, for you to build up.", { 0, 0, getWidth(), 22 });
    const char* steps[] = { "1  Turn DENSITY and COMPLEXITY on the Macros tab until it moves.",
                            "2  Let it run. It mutates every few bars, and MEMORY decides how much comes back.",
                            "3  Heard something good? Freeze it, or click a bar in the history and Commit it. Then drag the MIDI out from the Perform tab." };
    auto r = getLocalBounds().withTrimmedTop (66);
    for (auto* t : steps) paintLabel (g, t, r.removeFromTop (22));
}

//==============================================================================
PerformPanel::PerformPanel (NodalProcessor& p) : proc (p), row (p.apvts, p.learn.get())
{
    setLookAndFeel (&look);
    auto& s = proc.apvts;
    addAndMakeVisible (row);
    row.onStore = [this] (int i) { proc.storeScene (i); hint ("Snapshot " + juce::String (i + 1) + " saved: preset, seed, macros, swing, role mutes and role levels."); };
    row.isFilled = [this] (int i) { return proc.scenes()[(size_t) i].filled; };

    for (int i = 0; i < 8; ++i) morphTo.addItem ("Snapshot " + juce::String (i + 1), i + 1);
    morphTo.setTooltip ("Where Morph and Hold to change go. Morph starts from what the knobs say now.");
    morphToA = std::make_unique<A::ComboBoxAttachment> (s, "morphTo", morphTo);
    duckSignal.addItemList ({ "Key (sidechain input)", "Envelope (modulation)" }, 1);
    duckSignal.setTooltip ("What the Duck output carries, made from the kick even when it's muted. Turn that output on in your DAW and send it to the sidechain input on your bass's compressor.");
    duckA = std::make_unique<A::ComboBoxAttachment> (s, "duckSignal", duckSignal);
    addAndMakeVisible (morphTo); addAndMakeVisible (duckSignal);

    for (int r = 0; r <= numRoles; ++r)
    {
        auto& b = mutes[(size_t) r]; const bool tops = r == numRoles;
        b.setButtonText (tops ? juce::String ("Kick only") : juce::String (roleName ((Role) r)));
        b.setTooltip (tops ? "Mutes everything but the kick. Your other mutes are kept." : "Mutes every " + juce::String (roleName ((Role) r)) + " lane at once, straight away. It stays muted when the preset changes.");
        b.setClickingTogglesState (true); addAndMakeVisible (b);
        buttonA.push_back (std::make_unique<A::ButtonAttachment> (s, tops ? juce::String ("mute_tops") : juce::String ("mute_") + kRoleKeys[r], b));
    }
    learnB.setTooltip ("Pick a control, then move a knob or press a pad on your controller."); learnB.onClick = [this] { showLearnMenu(); }; addAndMakeVisible (learnB);
    midiB.setClickingTogglesState (true); midiB.setTooltip ("Sends every hit as a MIDI note, to record or to play other gear."); addAndMakeVisible (midiB);
    soundB.setClickingTogglesState (true); soundB.setTooltip ("Turn off to use Nodal only as a sequencer for other instruments."); addAndMakeVisible (soundB);
    buttonA.push_back (std::make_unique<A::ButtonAttachment> (s, "midiOut", midiB));
    buttonA.push_back (std::make_unique<A::ButtonAttachment> (s, "internal", soundB));

    for (int i = 0; i < 4; ++i)
    {
        auto& b = drag[(size_t) i]; const int bars = kClipBars[i];
        b.setButtonText (juce::String (bars) + (bars == 1 ? " bar" : " bars"));
        b.setTooltip ("Drag onto a MIDI track: the last bars exactly as you heard them, swing and feel included.");
        b.makeFile = [this, bars] { const auto f = proc.makeClip (bars); if (! f.existsAsFile()) hint ("Nothing to drag yet. Let at least one full bar play first."); return f; };
        b.onClick = [this] { hint ("Drag it onto a track in your DAW, rather than clicking."); };
        addAndMakeVisible (b);
    }
    addAndMakeVisible (floor);

    device.setTextWhenNothingSelected ("Set for...");
    device.addItem ("Nodal's own notes", 100);
    for (int d = 0; d < (int) selecta::Device::Count; ++d) device.addItem (selecta::deviceName ((selecta::Device) d), d + 1);
    device.setTooltip ("Fills in the notes below for a drum machine. Nothing changes until you pick one."); addAndMakeVisible (device);
    device.onChange = [this]
    {
        const int id = device.getSelectedId(); if (id == 0) return;
        auto r = proc.routes();
        if (id == 100) { const auto own = NodalProcessor::defaultRoutes(); for (int i = 0; i < numRoles; ++i) { r[(size_t) i].note = own[(size_t) i].note; r[(size_t) i].channel = own[(size_t) i].channel; r[(size_t) i].send = true; } hint ("Back to the notes Nodal has always sent."); }
        else
        {
            const auto rep = selecta::applyDevice ((selecta::Device) (id - 1), NodalProcessor::sharedRoles(), std::span<selecta::LaneRoute> (r.data(), (size_t) numRoles));
            juce::String t = selecta::deviceSetup ((selecta::Device) (id - 1));
            for (int l : rep.unrouted) t << "  " << roleName ((Role) l) << " has no slot there, so its MIDI is off.";
            hint (t);
        }
        proc.setRoutes (r); routesToControls();
    };
    for (int r = 0; r < numRoles; ++r)
    {
        auto& c = routes[(size_t) r];
        for (int n = 0; n < 128; ++n) c.note.addItem (juce::String (n) + " " + juce::MidiMessage::getMidiNoteName (n, true, true, 3), n + 1);
        for (int n = 1; n <= 16; ++n) c.channel.addItem (juce::String (n), n);
        for (int n = 0; n < 5; ++n) c.velocity.addItem (kVelocities[n].name, n + 1);
        c.send.setClickingTogglesState (true); c.sound.setClickingTogglesState (true);
        c.send.setTooltip ("Send this role as MIDI"); c.sound.setTooltip ("Play this role's sound in Nodal"); c.note.setTooltip ("The note this role sends"); c.channel.setTooltip ("The MIDI channel this role sends on"); c.velocity.setTooltip ("How hard its notes are sent");
        const auto changed = [this, r]
        {
            if (filling) return;
            auto all = proc.routes(); auto& to = all[(size_t) r]; auto& k = routes[(size_t) r];
            to.send = k.send.getToggleState(); to.internal = k.sound.getToggleState(); to.note = k.note.getSelectedId() - 1; to.channel = k.channel.getSelectedId();
            const auto& v = kVelocities[juce::jlimit (0, 4, k.velocity.getSelectedId() - 1)]; to.fixedVelocity = v.fixed; to.velocityScale = v.scale;
            proc.setRoutes (all);
            device.setSelectedId (0, juce::dontSendNotification);
        };
        c.send.onClick = changed; c.sound.onClick = changed; c.note.onChange = changed; c.channel.onChange = changed; c.velocity.onChange = changed;
        for (auto* x : std::initializer_list<juce::Component*> { &c.send, &c.sound, &c.note, &c.channel, &c.velocity }) addAndMakeVisible (x);
    }
    routesToControls();
    startTimerHz (15);
}
PerformPanel::~PerformPanel() { stopTimer(); setLookAndFeel (nullptr); }

void PerformPanel::routesToControls()
{
    const juce::ScopedValueSetter<bool> guard (filling, true);
    for (int r = 0; r < numRoles; ++r)
    {
        const auto& f = proc.routes()[(size_t) r]; auto& c = routes[(size_t) r]; const auto no = juce::dontSendNotification;
        c.send.setToggleState (f.send, no); c.sound.setToggleState (f.internal, no); c.note.setSelectedId (f.note + 1, no); c.channel.setSelectedId (f.channel, no);
        int v = 1; for (int i = 0; i < 5; ++i) if (kVelocities[i].fixed == f.fixedVelocity && std::abs (kVelocities[i].scale - f.velocityScale) < 0.01f) v = i + 1;
        c.velocity.setSelectedId (v, no);
    }
}
void PerformPanel::showLearnMenu()
{
    using Mode = selecta::MidiLearn::Mode;
    juce::PopupMenu m, forget; const auto ids = NodalProcessor::learnable();
    const auto bound = proc.learn->toState();
    for (int i = 0; i < ids.size(); ++i)
    {
        const auto name = proc.apvts.getParameter (ids[i])->getName (64);
        juce::String at; for (auto c : bound) if (c["id"].toString() == ids[i]) at = ((bool) c["note"] ? "  (note " : "  (CC ") + c["num"].toString() + ")";
        m.addItem (i + 1, name + at);
        if (at.isNotEmpty()) forget.addItem (1000 + i, name + at);
    }
    m.addSeparator(); m.addSubMenu ("Forget", forget, forget.getNumItems() > 0);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&learnB), [this, ids] (int r)
    {
        if (r >= 1000) { proc.learn->forget (ids[r - 1000]); return; }
        if (r <= 0) return;
        const auto id = ids[r - 1];
        const bool toggle = id.startsWith ("mute_") || id == "latch" || id == "freeze";
        proc.learn->learn (id, toggle ? Mode::Toggle : id == "hold" ? Mode::Momentary : Mode::Knob);
        hint ("Now move a knob, fader or pad for " + proc.apvts.getParameter (id)->getName (64) + ".");
    });
}
void PerformPanel::timerCallback()
{
    const auto f = proc.floorBar();
    if (f.serial != seenFloor) { seenFloor = f.serial; floor.setBar (f.bar, f.bars, f.reading); }
    const auto waiting = proc.learn->learning();
    learnB.setButtonText (waiting.isNotEmpty() ? "Move a knob or pad..." : "Learn a control");
    learnB.setToggleState (waiting.isNotEmpty(), juce::dontSendNotification);
    repaint (targetText);
}
void PerformPanel::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (selecta::ui::PerformRow::kHeight);
    auto right = top.removeFromRight (320); top.removeFromRight (22);
    row.setBounds (top); floor.setBounds (right.withTrimmedBottom (4));
    r.removeFromTop (6);
    auto line = r.removeFromTop (26);
    morphLabel = line.removeFromLeft (92); morphTo.setBounds (line.removeFromLeft (150)); line.removeFromLeft (12); targetText = line;
    r.removeFromTop (8);
    line = r.removeFromTop (26); muteLabel = line.removeFromLeft (92);
    for (auto& b : mutes) { b.setBounds (line.removeFromLeft (92)); line.removeFromLeft (4); }
    learnB.setBounds (line.removeFromRight (190));
    r.removeFromTop (8);
    line = r.removeFromTop (26); dragLabel = line.removeFromLeft (92);
    for (auto& b : drag) { b.setBounds (line.removeFromLeft (92)); line.removeFromLeft (4); }
    duckSignal.setBounds (line.removeFromRight (190));
    r.removeFromTop (8);
    line = r.removeFromTop (26); midiLabel = line.removeFromLeft (92);
    midiB.setBounds (line.removeFromLeft (92)); line.removeFromLeft (4); soundB.setBounds (line.removeFromLeft (140)); line.removeFromLeft (12); device.setBounds (line.removeFromLeft (190));
    r.removeFromTop (6); routeArea = r;
    const int w = r.getWidth() / numRoles;
    for (int i = 0; i < numRoles; ++i)
    {
        auto c = r.withX (r.getX() + i * w).withWidth (w - 12).withTrimmedTop (20); auto& k = routes[(size_t) i];
        auto a = c.removeFromTop (24); k.send.setBounds (a.removeFromLeft (a.getWidth() / 2)); k.sound.setBounds (a);
        a = c.removeFromTop (24); k.note.setBounds (a.removeFromLeft (a.getWidth() * 3 / 5)); k.channel.setBounds (a);
        k.velocity.setBounds (c.removeFromTop (24));
    }
}
void PerformPanel::paint (juce::Graphics& g)
{
    g.setFont (selecta::ui::mono (12)); g.setColour (colour (look.theme.hint));
    paintLabel (g, "MORPH TO", morphLabel); paintLabel (g, "MUTE", muteLabel); paintLabel (g, "DRAG MIDI", dragLabel); paintLabel (g, "MIDI", midiLabel);
    g.drawText ("DUCK OUTPUT", duckSignal.getX() - 110, duckSignal.getY(), 100, duckSignal.getHeight(), juce::Justification::centredRight);
    g.setColour (colour (look.theme.secondary)); paintLabel (g, proc.morphTargetText(), targetText);
    const int w = routeArea.getWidth() / numRoles;
    for (int i = 0; i < numRoles; ++i) paintLabel (g, juce::String (roleName ((Role) i)).toUpperCase(), { routeArea.getX() + i * w, routeArea.getY(), w - 12, 20 });
}
