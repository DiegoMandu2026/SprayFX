#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

SprayFXAudioProcessor::SprayFXAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "SPRAYFX_STATE", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout SprayFXAudioProcessor::createParameterLayout()
{
    using Float = juce::AudioParameterFloat;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back(std::make_unique<Float>("MIX", "Mix", juce::NormalisableRange<float>(0,100,0.1f),100));
    p.push_back(std::make_unique<Float>("SPRAY", "Spray", juce::NormalisableRange<float>(0,100,0.1f),35));
    p.push_back(std::make_unique<Float>("RATE", "Rate", juce::NormalisableRange<float>(1,32,1),8));
    p.push_back(std::make_unique<Float>("FILTER", "Filter", juce::NormalisableRange<float>(200,18000,1,0.35f),12000));
    p.push_back(std::make_unique<Float>("CRUSH", "Crush", juce::NormalisableRange<float>(0,100,0.1f),0));
    p.push_back(std::make_unique<Float>("DELAY", "Delay", juce::NormalisableRange<float>(1,1200,1),280));
    p.push_back(std::make_unique<Float>("FEEDBACK", "Feedback", juce::NormalisableRange<float>(0,90,0.1f),25));
    p.push_back(std::make_unique<Float>("REVERB", "Reverb", juce::NormalisableRange<float>(0,100,0.1f),15));
    p.push_back(std::make_unique<Float>("STUTTER", "Stutter", juce::NormalisableRange<float>(0,100,0.1f),0));
    p.push_back(std::make_unique<Float>("DRIVE", "Drive", juce::NormalisableRange<float>(0,100,0.1f),0));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("MODE", "Mode", juce::StringArray{"Clean","Gate","Ring","Tape"},0));
    p.push_back(std::make_unique<juce::AudioParameterBool>("BYPASS", "Bypass", false));
    return { p.begin(), p.end() };
}

float SprayFXAudioProcessor::param(const char* id) const noexcept { return parameters.getRawParameterValue(id)->load(); }
void SprayFXAudioProcessor::prepareToPlay(double sr, int block)
{
    sampleRateHz = sr;
    delayBuffer.setSize(2, (int)(sr * 3.0) + block + 1);
    delayBuffer.clear(); delayWritePosition = 0; filterState = {}; heldSample = {}; holdCounter = 0;
    reverb.reset(); reverbParams.roomSize = 0.65f; reverbParams.damping = 0.45f;
    reverbParams.wetLevel = 0.0f; reverbParams.dryLevel = 1.0f; reverbParams.width = 1.0f;
    reverb.setParameters(reverbParams);
    for (auto& v : waveform) v.store(0.0f);
}
void SprayFXAudioProcessor::releaseResources() { reverb.reset(); }
bool SprayFXAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}
void SprayFXAudioProcessor::pushWaveformSample(float v) noexcept
{
    int i = waveformWrite.fetch_add(1, std::memory_order_relaxed) % (int)waveform.size();
    waveform[(size_t)i].store(v, std::memory_order_relaxed);
}
float SprayFXAudioProcessor::getWaveformSample(int i) const noexcept
{
    return waveform[(size_t)juce::jlimit(0, (int)waveform.size()-1, i)].load(std::memory_order_relaxed);
}

void SprayFXAudioProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals; juce::ignoreUnused(midi);
    const int chs = b.getNumChannels(), n = b.getNumSamples();
    if (param("BYPASS") > 0.5f) return;
    const float mix = param("MIX") * .01f, spray = param("SPRAY") * .01f;
    const float rate = param("RATE"), cutoff = param("FILTER"), crush = param("CRUSH") * .01f;
    const float delayMs = param("DELAY"), fb = param("FEEDBACK") * .01f;
    const float rev = param("REVERB") * .01f, stutter = param("STUTTER") * .01f;
    const float drive = param("DRIVE") * .01f; const int mode = (int)param("MODE");
    const int delayLen = juce::jlimit(1, delayBuffer.getNumSamples()-1, (int)(sampleRateHz * delayMs * .001));
    const float alpha = 1.0f - std::exp(-juce::MathConstants<float>::twoPi * cutoff / (float)sampleRateHz);
    const int holdLen = juce::jmax(1, (int)(sampleRateHz / (rate * 4.0f)));
    for (int i=0; i<n; ++i)
    {
        float peak = 0.0f;
        if (stutter > 0.001f && holdCounter <= 0)
        {
            for (int c=0; c<chs; ++c) heldSample[(size_t)c] = b.getSample(c,i);
            holdCounter = holdLen;
        }
        for (int c=0; c<chs; ++c)
        {
            const float dry = b.getSample(c,i); peak = juce::jmax(peak,std::abs(dry));
            float x = dry;
            filterState[(size_t)c] += alpha * (x-filterState[(size_t)c]); x = filterState[(size_t)c];
            if (crush > .001f) { float levels = 256.0f - crush*250.0f; x = std::round(x*levels)/levels; }
            if (drive > .001f) x = std::tanh(x*(1.0f+drive*18.0f));
            if (mode == 1) { float phase = std::fmod((float)(i + holdCounter)/(float)holdLen,1.0f); if (phase > (0.5f-spray*.48f)) x *= (1.0f-spray); }
            else if (mode == 2) { float osc = std::sin(juce::MathConstants<float>::twoPi*(35.0f+rate*22.0f)*(float)(delayWritePosition+i)/(float)sampleRateHz); x *= (1.0f-spray)+spray*osc; }
            else if (mode == 3) x = std::tanh(x*(1.0f+spray*7.0f));
            if (stutter > .001f) x = x*(1.0f-stutter) + heldSample[(size_t)c]*stutter;
            int rp = (delayWritePosition-delayLen+delayBuffer.getNumSamples())%delayBuffer.getNumSamples();
            float delayed = delayBuffer.getSample(c,rp);
            delayBuffer.setSample(c,delayWritePosition,juce::jlimit(-1.0f,1.0f,x+delayed*fb));
            float wet = x + delayed*0.5f;
            b.setSample(c,i,dry*(1.0f-mix)+wet*mix);
        }
        if (holdCounter>0) --holdCounter;
        delayWritePosition = (delayWritePosition+1)%delayBuffer.getNumSamples();
        pushWaveformSample(peak);
    }
    if (rev > .001f)
    {
        reverbParams.wetLevel = rev*.65f; reverbParams.dryLevel = 1.0f-rev*.35f;
        reverb.setParameters(reverbParams);
        if (chs == 2) reverb.processStereo(b.getWritePointer(0),b.getWritePointer(1),n);
        else reverb.processMono(b.getWritePointer(0),n);
    }
}
void SprayFXAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state=parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml,dest);
}
void SprayFXAudioProcessor::setStateInformation(const void* data,int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size));
    if (xml && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* SprayFXAudioProcessor::createEditor() { return new SprayFXAudioProcessorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SprayFXAudioProcessor(); }
