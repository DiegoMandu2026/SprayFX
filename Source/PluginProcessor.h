#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

class SprayFXAudioProcessor : public juce::AudioProcessor
{
public:
    SprayFXAudioProcessor();
    ~SprayFXAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(
        juce::AudioBuffer<float>& buffer,
        juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;

    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;

    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    static juce::AudioProcessorValueTreeState::ParameterLayout
    createParameterLayout();

    void pushWaveformSample(float value) noexcept;
    float getWaveformSample(int index) const noexcept;

private:
    float readParam(const char* parameterID) const noexcept;

    juce::Reverb reverb;
    juce::Reverb::Parameters reverbParams;

    juce::AudioBuffer<float> delayBuffer;

    int delayWritePosition = 0;
    double currentSampleRate = 44100.0;

    std::array<std::atomic<float>, 128> waveform {};
    std::atomic<int> waveformWrite { 0 };

    std::array<float, 2> filterState { 0.0f, 0.0f };
    std::array<float, 2> heldSample { 0.0f, 0.0f };

    int holdCounter = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        SprayFXAudioProcessor)
};
