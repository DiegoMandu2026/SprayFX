#include "PluginProcessor.h"
#include "PluginEditor.h"

SprayFXAudioProcessor::SprayFXAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "SPRAYFX_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
SprayFXAudioProcessor::createParameterLayout()
{
    using FloatParam = juce::AudioParameterFloat;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<FloatParam>(
        "MIX", "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back(std::make_unique<FloatParam>(
        "SPRAY", "Spray",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f));

    params.push_back(std::make_unique<FloatParam>(
        "RATE", "Rate",
        juce::NormalisableRange<float>(1.0f, 32.0f, 1.0f), 8.0f));

    params.push_back(std::make_unique<FloatParam>(
        "FILTER", "Filter",
        juce::NormalisableRange<float>(200.0f, 18000.0f, 1.0f, 0.35f), 12000.0f));

    params.push_back(std::make_unique<FloatParam>(
        "CRUSH", "Crush",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<FloatParam>(
        "DELAY", "Delay",
        juce::NormalisableRange<float>(1.0f, 1200.0f, 1.0f), 280.0f));

    params.push_back(std::make_unique<FloatParam>(
        "FEEDBACK", "Feedback",
        juce::NormalisableRange<float>(0.0f, 90.0f, 0.1f), 25.0f));

    params.push_back(std::make_unique<FloatParam>(
        "REVERB", "Reverb",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 15.0f));

    params.push_back(std::make_unique<FloatParam>(
        "STUTTER", "Stutter",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<FloatParam>(
        "DRIVE", "Drive",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "MODE", "Mode",
        juce::StringArray { "Clean", "Gate", "Ring", "Tape" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "BYPASS", "Bypass", false));

    return { params.begin(), params.end() };
}

float SprayFXAudioProcessor::readParam(
    const char* parameterID) const noexcept
{
    return parameters.getRawParameterValue(parameterID)->load();
}

void SprayFXAudioProcessor::prepareToPlay(
    double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    currentSampleRate = sampleRate;

    delayBuffer.setSize(
        2,
        juce::jmax(2, (int)(sampleRate * 3.0) + 1));

    delayBuffer.clear();

    delayWritePosition = 0;

    filterState = { 0.0f, 0.0f };
    heldSample = { 0.0f, 0.0f };
    holdCounter = 0;

    reverb.reset();

    reverbParams.roomSize = 0.65f;
    reverbParams.damping = 0.45f;
    reverbParams.wetLevel = 0.0f;
    reverbParams.dryLevel = 1.0f;
    reverbParams.width = 1.0f;

    reverb.setParameters(reverbParams);

    for (auto& sample : waveform)
        sample.store(0.0f);

    waveformWrite.store(0);
}

void SprayFXAudioProcessor::releaseResources()
{
    reverb.reset();
}

bool SprayFXAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    return input == output &&
        (output == juce::AudioChannelSet::mono() ||
         output == juce::AudioChannelSet::stereo());
}

void SprayFXAudioProcessor::pushWaveformSample(float value) noexcept
{
    const int index =
        waveformWrite.fetch_add(1, std::memory_order_relaxed)
        % (int)waveform.size();

    waveform[(size_t)index].store(
        value, std::memory_order_relaxed);
}

float SprayFXAudioProcessor::getWaveformSample(int index) const noexcept
{
    const int safeIndex =
        juce::jlimit(0, (int)waveform.size() - 1, index);

    return waveform[(size_t)safeIndex].load(
        std::memory_order_relaxed);
}

void SprayFXAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    const int channels = juce::jmin(buffer.getNumChannels(), 2);
    const int samples = buffer.getNumSamples();

    if (readParam("BYPASS") >= 0.5f)
        return;

    const float mix = readParam("MIX") * 0.01f;
    const float spray = readParam("SPRAY") * 0.01f;
    const float rate = readParam("RATE");
    const float cutoff = readParam("FILTER");
    const float crush = readParam("CRUSH") * 0.01f;
    const float delayMs = readParam("DELAY");
    const float feedback = readParam("FEEDBACK") * 0.01f;
    const float reverbAmount = readParam("REVERB") * 0.01f;
    const float stutter = readParam("STUTTER") * 0.01f;
    const float drive = readParam("DRIVE") * 0.01f;

    const int mode = (int)readParam("MODE");

    const int delaySamples = juce::jlimit(
        1,
        delayBuffer.getNumSamples() - 1,
        (int)(currentSampleRate * delayMs * 0.001));

    const float safeCutoff = juce::jlimit(
        20.0f,
        (float)(currentSampleRate * 0.45),
        cutoff);

    const float alpha = 1.0f - std::exp(
        -juce::MathConstants<float>::twoPi *
        safeCutoff / (float)currentSampleRate);

    const int holdLength = juce::jmax(
        1, (int)(currentSampleRate / (rate * 4.0f)));

    const float gateThreshold = 0.5f - spray * 0.48f;

    for (int sample = 0; sample < samples; ++sample)
    {
        float inputPeak = 0.0f;

        if (stutter > 0.001f && holdCounter <= 0)
        {
            for (int channel = 0; channel < channels; ++channel)
                heldSample[(size_t)channel] =
                    buffer.getSample(channel, sample);

            holdCounter = holdLength;
        }

        for (int channel = 0; channel < channels; ++channel)
        {
            const float dry = buffer.getSample(channel, sample);

            inputPeak = juce::jmax(inputPeak, std::abs(dry));

            float processed = dry;

            filterState[(size_t)channel] +=
                alpha * (processed - filterState[(size_t)channel]);

            processed = filterState[(size_t)channel];

            if (crush > 0.001f)
            {
                const float levels = 256.0f - crush * 250.0f;

                processed =
                    std::round(processed * levels) / levels;
            }

            if (drive > 0.001f)
            {
                processed = std::tanh(
                    processed * (1.0f + drive * 18.0f));
            }

            if (mode == 1)
            {
                const float phase = std::fmod(
                    (float)holdCounter / (float)holdLength, 1.0f);

                if (phase > gateThreshold)
                    processed *= (1.0f - spray);
            }
            else if (mode == 2)
            {
                const float oscillator = std::sin(
                    juce::MathConstants<float>::twoPi *
                    (35.0f + rate * 22.0f) *
                    (float)(delayWritePosition + sample) /
                    (float)currentSampleRate);

                processed *=
                    (1.0f - spray) + spray * oscillator;
            }
            else if (mode == 3)
            {
                processed = std::tanh(
                    processed * (1.0f + spray * 7.0f));
            }

            if (stutter > 0.001f)
            {
                processed =
                    processed * (1.0f - stutter) +
                    heldSample[(size_t)channel] * stutter;
            }

            const int readPosition =
                (delayWritePosition - delaySamples +
                 delayBuffer.getNumSamples()) %
                delayBuffer.getNumSamples();

            const float delayed =
                delayBuffer.getSample(channel, readPosition);

            delayBuffer.setSample(
                channel,
                delayWritePosition,
                juce::jlimit(
                    -1.0f,
                    1.0f,
                    processed + delayed * feedback));

            const float withDelay = processed + delayed * 0.5f;

            const float output =
                dry * (1.0f - mix) + withDelay * mix;

            buffer.setSample(channel, sample, output);
        }

        if (holdCounter > 0)
            --holdCounter;

        delayWritePosition =
            (delayWritePosition + 1) %
            delayBuffer.getNumSamples();

        pushWaveformSample(inputPeak);
    }

    if (reverbAmount > 0.001f)
    {
        reverbParams.wetLevel = reverbAmount * 0.65f;
        reverbParams.dryLevel = 1.0f - reverbAmount * 0.35f;

        reverb.setParameters(reverbParams);

        if (channels > 1)
        {
            reverb.processStereo(
                buffer.getWritePointer(0),
                buffer.getWritePointer(1),
                samples);
        }
        else
        {
            reverb.processMono(
                buffer.getWritePointer(0),
                samples);
        }
    }
}

juce::AudioProcessorEditor*
SprayFXAudioProcessor::createEditor()
{
    return new SprayFXAudioProcessorEditor(*this);
}

bool SprayFXAudioProcessor::hasEditor() const
{
    return true;
}

const juce::String SprayFXAudioProcessor::getName() const
{
    return "SprayFX";
}

bool SprayFXAudioProcessor::acceptsMidi() const { return false; }
bool SprayFXAudioProcessor::producesMidi() const { return false; }
bool SprayFXAudioProcessor::isMidiEffect() const { return false; }

double SprayFXAudioProcessor::getTailLengthSeconds() const
{
    return 8.0;
}

int SprayFXAudioProcessor::getNumPrograms() { return 1; }
int SprayFXAudioProcessor::getCurrentProgram() { return 0; }
void SprayFXAudioProcessor::setCurrentProgram(int) {}

const juce::String
SprayFXAudioProcessor::getProgramName(int)
{
    return {};
}

void SprayFXAudioProcessor::changeProgramName(
    int, const juce::String&)
{
}

void SprayFXAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    const auto state = parameters.copyState();

    std::unique_ptr<juce::XmlElement> xml(state.createXml());

    copyXmlToBinary(*xml, destData);
}

void SprayFXAudioProcessor::setStateInformation(
    const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(
        getXmlFromBinary(data, sizeInBytes));

    if (xml != nullptr &&
        xml->hasTagName(parameters.state.getType()))
    {
        parameters.replaceState(
            juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SprayFXAudioProcessor();
}
