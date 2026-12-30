```cpp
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
    void releaseResources() override {}

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(
        juce::AudioBuffer<float>&,
        juce::MidiBuffer&
    ) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SprayFX"; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }

    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}

    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;

    static juce::AudioProcessorValueTreeState::ParameterLayout
    createParameterLayout();

    void pushWaveformSample(float value) noexcept;
    float getWaveformSample(int index) const noexcept;

private:
    // CORREÇÃO: usar juce::Reverb
    juce::Reverb reverb;
    juce::Reverb::Parameters reverbParams;

    juce::AudioBuffer<float> delayBuffer;

    int delayWritePosition = 0;
    double currentSampleRate = 44100.0;

    std::array<std::atomic<float>, 128> waveform {};
    std::atomic<int> waveformWrite { 0 };

    juce::Random random;

    float readParam(const char* id) const noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        SprayFXAudioProcessor
    )
};
```
