#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class NodalEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit NodalEditor (NodalProcessor&);
    ~NodalEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(); }
    NodalProcessor& proc;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NodalEditor)
};
