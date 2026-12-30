#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class SprayFXAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SprayFXAudioProcessorEditor(SprayFXAudioProcessor&);
    ~SprayFXAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    SprayFXAudioProcessor& audioProcessor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SprayFXAudioProcessorEditor)
};
