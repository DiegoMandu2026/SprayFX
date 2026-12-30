#include "PluginEditor.h"

SprayFXAudioProcessorEditor::SprayFXAudioProcessorEditor(SprayFXAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(900,590);
    juce::Slider* s[] = {&mix,&spray,&rate,&filter,&crush,&delay,&feedback,&reverb,&stutter,&drive};
    const char* ids[] = {"MIX","SPRAY","RATE","FILTER","CRUSH","DELAY","FEEDBACK","REVERB","STUTTER","DRIVE"};
    const char* names[] = {"MIX","SPRAY","RATE","FILTER","CRUSH","DELAY","FEEDBACK","REVERB","STUTTER","DRIVE"};
    const char* units[] = {" %"," %"," steps"," Hz"," %"," ms"," %"," %"," %"," %"};
    for (int i=0;i<10;++i) { addKnob(*s[i],labels[i],names[i],units[i]); attachments[i]=std::make_unique<SliderAttachment>(processor.parameters,ids[i],*s[i]); }
    mode.addItemList({"CLEAN","GATE","RING","TAPE"},1); addAndMakeVisible(mode);
    modeAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"MODE",mode);
    addAndMakeVisible(bypass); bypassAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"BYPASS",bypass);
    startTimerHz(30);
}
void SprayFXAudioProcessorEditor::addKnob(juce::Slider& s,juce::Label& l,const juce::String& name,const juce::String& unit)
{
    addAndMakeVisible(s); s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,76,20); s.setTextValueSuffix(unit);
    s.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff42dfbd));
    s.setColour(juce::Slider::thumbColourId,juce::Colours::white);
    addAndMakeVisible(l); l.setText(name,juce::dontSendNotification); l.setJustificationType(juce::Justification::centred);
    l.setColour(juce::Label::textColourId,juce::Colour(0xffc4cbd5)); l.setFont(juce::Font(13.0f,juce::Font::bold));
}
void SprayFXAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff11151d)); g.setColour(juce::Colour(0xff1b222d)); g.fillRoundedRectangle(18,18,864,554,16);
    g.setColour(juce::Colour(0xff42dfbd)); g.setFont(juce::Font(29.0f,juce::Font::bold)); g.drawText("SPRAY FX",38,28,250,38,juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffa0adba)); g.setFont(12.0f); g.drawText("FUNK WAVE  /  CREATIVE MULTI EFFECT",40,65,350,20,juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xff0d1219)); g.fillRoundedRectangle(38,98,824,112,9);
    juce::Path wave; const float mid=153.0f;
    for(int i=0;i<128;++i){float y=mid-juce::jlimit(0.0f,1.0f,processor.getWaveformSample(i))*48.0f;if(i==0)wave.startNewSubPath(44,y);else wave.lineTo(44+i*6.45f,y);}
    g.setColour(juce::Colour(0xff42dfbd)); g.strokePath(wave,juce::PathStrokeType(2.0f));
    g.setColour(juce::Colour(0xff637080)); g.setFont(10.0f); g.drawText("INPUT ACTIVITY",48,190,150,14,juce::Justification::centredLeft);
    g.drawText("MODE",690,230,70,18,juce::Justification::centredLeft);
}
void SprayFXAudioProcessorEditor::resized()
{
    juce::Slider* s[]={&mix,&spray,&rate,&filter,&crush,&delay,&feedback,&reverb,&stutter,&drive};
    for(int i=0;i<10;++i){int row=i/5,col=i%5,x=42+col*168,y=row==0?235:390;labels[i].setBounds(x,y,160,22);s[i]->setBounds(x+15,y+22,130,row==0?123:125);}
    mode.setBounds(690,225,150,28); bypass.setBounds(790,35,75,24);
}
void SprayFXAudioProcessorEditor::timerCallback(){repaint(35,95,830,120);}
