#include "PluginEditor.h"
NodalEditor::NodalEditor (NodalProcessor& p) : AudioProcessorEditor (p), proc (p) { setSize (1240, 860); startTimerHz (30); }
NodalEditor::~NodalEditor() = default;
void NodalEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff070807)); }
void NodalEditor::resized() {}
