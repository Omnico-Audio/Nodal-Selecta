#pragma once
// The two tabs built from the shared Selecta parts: Start here and Perform.
#include "PluginProcessor.h"
#include "selecta_juce/Controls.h"

/** Eight presets, each opening at the lowest Density where it already grooves. The preset menu still opens every preset
    at Density 0, bare, as Nodal always has. */
class StartPanel : public juce::Component
{
public:
    explicit StartPanel (NodalProcessor&);
    ~StartPanel() override { setLookAndFeel (nullptr); }
    void opened();                                  // works the list out the first time
    void resized() override;
    void paint (juce::Graphics&) override;
    std::function<void (const juce::String&)> onHint;
private:
    NodalProcessor& proc;
    selecta::ui::Look look { selecta::themeFor ("Nodal") };
    selecta::ui::StartHereList list;
    bool filled = false;
};

/** Snapshots, morph, phrase length, role mutes, the floor meter, MIDI routes and drag-out. */
class PerformPanel : public juce::Component, private juce::Timer
{
public:
    explicit PerformPanel (NodalProcessor&);
    ~PerformPanel() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    std::function<void (const juce::String&)> onHint;
    static constexpr int kHeight = 396;
private:
    void timerCallback() override;
    void showLearnMenu();
    void routesToControls();
    void hint (const juce::String& s) { if (onHint) onHint (s); }
    NodalProcessor& proc;
    selecta::ui::Look look { selecta::themeFor ("Nodal") };
    selecta::ui::PerformRow row;
    juce::ComboBox morphTo, device, duckSignal;
    std::array<juce::TextButton, nodal::numRoles + 1> mutes;
    juce::TextButton learnB { "Learn a control" }, midiB { "MIDI out" }, soundB { "Internal sounds" };
    std::array<selecta::host::DragOutButton, 4> drag;
    selecta::ui::FloorView floor;
    struct RouteCol { juce::TextButton send { "MIDI" }, sound { "Sound" }; juce::ComboBox note, channel, velocity; };
    std::array<RouteCol, nodal::numRoles> routes;
    using A = juce::AudioProcessorValueTreeState;
    std::unique_ptr<A::ComboBoxAttachment> morphToA, duckA;
    std::vector<std::unique_ptr<A::ButtonAttachment>> buttonA;
    uint32_t seenFloor = 0; bool filling = false;
    juce::Rectangle<int> muteLabel, morphLabel, midiLabel, dragLabel, routeArea, targetText;
};
