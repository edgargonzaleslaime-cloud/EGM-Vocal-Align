#include "PluginProcessor.h"
#include "PluginEditor.h"

VocalAlignerAudioProcessorEditor::VocalAlignerAudioProcessorEditor (VocalAlignerAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (840, 440);
    setLookAndFeel (&neonLookAndFeel);

    guideHistory.resize (130, 0.0f);
    dubHistory.resize (130, 0.0f);

    auto setupFader = [this](juce::Slider& slider, juce::Label& label, const juce::String& text)
    {
        slider.setSliderStyle (juce::Slider::LinearVertical);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 48, 18);
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff4a148c));
        addAndMakeVisible (slider);

        label.setText (text, juce::dontSendNotification);
        label.setFont (juce::Font (10.5f, juce::Font::bold));
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colour (0xffb388ff));
        addAndMakeVisible (label);
    };

    setupFader (inGainSlider,  inGainLabel,  "INPUT\nGAIN");
    setupFader (scGainSlider,  scGainLabel,  "SIDECHAIN\nLEVEL");
    setupFader (outGainSlider, outGainLabel, "OUTPUT\nGAIN");

    auto setupKnob = [this](juce::Slider& slider, juce::Label& label, const juce::String& name, const juce::String& text)
    {
        slider.setName (name);
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (slider);

        label.setText (text, juce::dontSendNotification);
        label.setFont (juce::Font (12.0f, juce::Font::bold));
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colour (0xffb388ff));
        addAndMakeVisible (label);
    };

    setupKnob (tightnessSlider, tightnessLabel, "TIGHTNESS", "TIGHTNESS");
    setupKnob (maxShiftSlider,  maxShiftLabel,  "MAX_SHIFT", "MAX SHIFT");

    inGainAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "IN_GAIN", inGainSlider);
    scGainAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SC_GAIN", scGainSlider);
    outGainAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "OUT_GAIN", outGainSlider);
    tightnessAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "TIGHTNESS", tightnessSlider);
    maxShiftAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "MAX_SHIFT", maxShiftSlider);

    startTimerHz (30);
}

VocalAlignerAudioProcessorEditor::~VocalAlignerAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void VocalAlignerAudioProcessorEditor::timerCallback()
{
    std::rotate (guideHistory.begin(), guideHistory.begin() + 1, guideHistory.end());
    std::rotate (dubHistory.begin(), dubHistory.begin() + 1, dubHistory.end());

    guideHistory.back() = audioProcessor.currentGuideLevel.load();
    dubHistory.back()   = audioProcessor.currentDubLevel.load();

    repaint();
}

void VocalAlignerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0b0812));

    auto bounds = getLocalBounds().toFloat().reduced (8.0f);
    g.setColour (juce::Colour (0xff130d21));
    g.fillRoundedRectangle (bounds, 12.0f);
    g.setColour (juce::Colour (0xffaa00ff));
    g.drawRoundedRectangle (bounds, 12.0f, 2.0f);

    g.setColour (juce::Colour (0xffe040fb));
    g.setFont (juce::Font (21.0f, juce::Font::bold));
    g.drawText ("EGM AUDIO TOOLS", 28, 18, 300, 30, juce::Justification::left);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (18.0f, juce::Font::plain));
    g.drawText ("VOCAL ALIGN   |   VST3", getWidth() - 320, 18, 290, 30, juce::Justification::right);

    juce::Rectangle<float> waveBox (210.0f, 65.0f, 450.0f, 285.0f);
    g.setColour (juce::Colour (0xff08050d));
    g.fillRoundedRectangle (waveBox, 8.0f);
    g.setColour (juce::Colour (0xff4a148c));
    g.drawRoundedRectangle (waveBox, 8.0f, 1.5f);

    float midY = waveBox.getCentreY();
    g.setColour (juce::Colour (0xff311b92));
    g.drawLine (waveBox.getX(), midY, waveBox.getRight(), midY, 1.0f);

    g.setColour (juce::Colour (0xffb388ff));
    g.setFont (11.0f);
    g.drawText ("GUIDE VOCAL (SIDECHAIN)", waveBox.getX() + 10, waveBox.getY() + 8, 200, 15, juce::Justification::left);
    g.drawText ("DUB VOCAL (SECONDARY)", waveBox.getX() + 10, midY + 8, 200, 15, juce::Justification::left);

    float stepX = waveBox.getWidth() / (float) guideHistory.size();
    for (size_t i = 0; i < guideHistory.size(); ++i)
    {
        float x = waveBox.getX() + i * stepX;

        float gHeight = juce::jlimit (2.0f, 110.0f, guideHistory[i] * 380.0f);
        g.setColour (juce::Colour (0xffb388ff));
        g.drawLine (x, waveBox.getY() + 72.0f - gHeight * 0.5f,
                    x, waveBox.getY() + 72.0f + gHeight * 0.5f, 2.5f);

        float dHeight = juce::jlimit (2.0f, 110.0f, dubHistory[i] * 380.0f);
        g.setColour (juce::Colour (0xffff4081));
        g.drawLine (x, midY + 72.0f - dHeight * 0.5f,
                    x, midY + 72.0f + dHeight * 0.5f, 2.5f);
    }

    float shiftMs = audioProcessor.currentShiftMs.load();
    juce::String statusText = "GUIDE ACTIVE   •   SIDECHAIN OK   •   REALTIME SHIFT: " + juce::String (shiftMs, 1) + " ms";
    g.setColour (juce::Colour (0xffea80fc));
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText (statusText, 210, 368, 450, 30, juce::Justification::centred);
}

void VocalAlignerAudioProcessorEditor::resized()
{
    int faderY = 105;
    int faderH = 260;
    inGainLabel.setBounds   (25, 68, 52, 30);
    inGainSlider.setBounds  (25, faderY, 52, faderH);

    scGainLabel.setBounds   (82, 68, 58, 30);
    scGainSlider.setBounds  (85, faderY, 52, faderH);

    outGainLabel.setBounds  (145, 68, 52, 30);
    outGainSlider.setBounds (145, faderY, 52, faderH);

    int knobX = 685;
    tightnessSlider.setBounds (knobX, 85, 125, 115);
    tightnessLabel.setBounds  (knobX, 200, 125, 20);

    maxShiftSlider.setBounds  (knobX, 240, 125, 115);
    maxShiftLabel.setBounds   (knobX, 355, 125, 20);
}