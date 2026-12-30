#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class SprayFXAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SprayFXAudioProcessorEditor(SprayFXAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void addKnob(juce::Slider&, juce::Label&, const juce::String&, const juce::String&);
    SprayFXAudioProcessor& processor;
    juce::Slider mix,spray,rate,filter,crush,delay,feedback,reverb,stutter,drive;
    juce::Label labels[10];
    juce::ComboBox mode;
    juce::ToggleButton bypass { "BYPASS" };
    using SliderAttachment=juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> attachments[10];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SprayFXAudioProcessorEditor)
};
