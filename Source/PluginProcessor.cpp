#include "PluginProcessor.h"
#include "PluginEditor.h"

SprayFXAudioProcessor::SprayFXAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

SprayFXAudioProcessor::~SprayFXAudioProcessor() {}

void SprayFXAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(sampleRate, samplesPerBlock);
}

void SprayFXAudioProcessor::releaseResources() {}

bool SprayFXAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == layouts.getMainOutputChannelSet();
}

void SprayFXAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* data = buffer.getWritePointer(channel);

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            data[sample] *= outputGain;
    }
}

juce::AudioProcessorEditor* SprayFXAudioProcessor::createEditor()
{
    return new SprayFXAudioProcessorEditor(*this);
}

bool SprayFXAudioProcessor::hasEditor() const { return true; }
const juce::String SprayFXAudioProcessor::getName() const { return "SprayFX"; }
bool SprayFXAudioProcessor::acceptsMidi() const { return false; }
bool SprayFXAudioProcessor::producesMidi() const { return false; }
bool SprayFXAudioProcessor::isMidiEffect() const { return false; }
double SprayFXAudioProcessor::getTailLengthSeconds() const { return 2.0; }

int SprayFXAudioProcessor::getNumPrograms() { return 1; }
int SprayFXAudioProcessor::getCurrentProgram() { return 0; }
void SprayFXAudioProcessor::setCurrentProgram(int) {}
const juce::String SprayFXAudioProcessor::getProgramName(int) { return {}; }
void SprayFXAudioProcessor::changeProgramName(int, const juce::String&) {}

void SprayFXAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);
    stream.writeFloat(outputGain);
}

void SprayFXAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    outputGain = stream.readFloat();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SprayFXAudioProcessor();
}
