#include "PluginProcessor.h"
#include "PluginEditor.h"

SprayFXAudioProcessorEditor::SprayFXAudioProcessorEditor(
    SprayFXAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p)
{
    setSize(850, 520);
}

SprayFXAudioProcessorEditor::~SprayFXAudioProcessorEditor() {}

void SprayFXAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto area = getLocalBounds();

    // Fundo principal
    g.fillAll(juce::Colour(0xff17191f));

    // Cabeçalho
    g.setColour(juce::Colour(0xff222630));
    g.fillRect(0, 0, getWidth(), 75);

    // Nome do plugin
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(30.0f, juce::Font::bold));
    g.drawText("SPRAY FX", 25, 15, 250, 45,
               juce::Justification::centredLeft);

    // Subtítulo
    g.setColour(juce::Colour(0xffa0a6b5));
    g.setFont(13.0f);
    g.drawText("CREATIVE AUDIO EFFECTS", 28, 52, 250, 18,
               juce::Justification::centredLeft);

    // Painel central
    g.setColour(juce::Colour(0xff252a35));
    g.fillRoundedRectangle(25.0f, 100.0f,
                           getWidth() - 50.0f, 260.0f, 14.0f);

    // Área de waveform
    g.setColour(juce::Colour(0xff171b24));
    g.fillRoundedRectangle(45.0f, 120.0f,
                           getWidth() - 90.0f, 150.0f, 10.0f);

    // Forma de onda decorativa
    g.setColour(juce::Colour(0xff42d6b5));

    juce::Path waveform;
    float centerY = 195.0f;

    waveform.startNewSubPath(55.0f, centerY);

    for (int x = 55; x < getWidth() - 55; x += 4)
    {
        float variation =
            std::sin(x * 0.08f) * 28.0f +
            std::sin(x * 0.19f) * 12.0f;

        waveform.lineTo(
            static_cast<float>(x),
            centerY + variation);
    }

    g.strokePath(waveform,
                 juce::PathStrokeType(2.0f));

    // Rodapé
    g.setColour(juce::Colour(0xffa0a6b5));
    g.setFont(13.0f);
    g.drawText("FUNK WAVE  |  SPRAY FX  |  VST3",
               25, 475, getWidth() - 50, 25,
               juce::Justification::centred);
}

void SprayFXAudioProcessorEditor::resized()
{
}
