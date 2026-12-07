#include "PluginProcessor.h"
#include "PluginEditor.h"

EDGE_ClipperAudioProcessorEditor::EDGE_ClipperAudioProcessorEditor (EDGE_ClipperAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto setupKnob = [this](juce::Slider& s, juce::Label& l, const juce::String& name)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 18);
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s.setLookAndFeel (&knobLookAndFeel);
        addAndMakeVisible (s);

        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        addAndMakeVisible (l);
    };

    setupKnob (driveSlider,   driveLabel,   "DRIVE");
    setupKnob (ceilingSlider, ceilingLabel, "CEILING");
    setupKnob (curveSlider,   curveLabel,   "CURVE");
    setupKnob (mixSlider,     mixLabel,     "MIX");
    setupKnob (outputSlider,  outputLabel,  "OUTPUT");

    modeBox.addItemList ({ "Soft", "Hard" }, 1);
    addAndMakeVisible (modeBox);

    skinBox.addItemList ({ "Skin: Cyan", "Skin: Magenta", "Skin: Green", "Skin: Amber", "Skin: Purple" }, 1);
    addAndMakeVisible (skinBox);

    addAndMakeVisible (bypassButton);

    driveAtt   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "DRIVE",   driveSlider);
    ceilingAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "CEILING", ceilingSlider);
    curveAtt   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "CURVE",   curveSlider);
    mixAtt     = std::make_unique<SliderAttachment> (audioProcessor.apvts, "MIX",     mixSlider);
    outputAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "OUTPUT",  outputSlider);
    modeAtt    = std::make_unique<ComboAttachment>  (audioProcessor.apvts, "MODE",    modeBox);
    skinAtt    = std::make_unique<ComboAttachment>  (audioProcessor.apvts, "SKIN",    skinBox);
    bypassAtt  = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "BYPASS",  bypassButton);

    setSize (680, 380);
    startTimerHz (30);
}

EDGE_ClipperAudioProcessorEditor::~EDGE_ClipperAudioProcessorEditor()
{
    driveSlider.setLookAndFeel (nullptr);
    ceilingSlider.setLookAndFeel (nullptr);
    curveSlider.setLookAndFeel (nullptr);
    mixSlider.setLookAndFeel (nullptr);
    outputSlider.setLookAndFeel (nullptr);
}

juce::Colour EDGE_ClipperAudioProcessorEditor::getSkinColour (int skinIndex)
{
    switch (skinIndex)
    {
        case 0:  return juce::Colour (0xff00e5ff); // Cyan
        case 1:  return juce::Colour (0xffff2a85); // Magenta
        case 2:  return juce::Colour (0xff39ff14); // Green
        case 3:  return juce::Colour (0xffffaa00); // Amber
        case 4:  return juce::Colour (0xff9d4edd); // Purple
        default: return juce::Colour (0xff00e5ff);
    }
}

void EDGE_ClipperAudioProcessorEditor::timerCallback()
{
    int skinIdx = (int) audioProcessor.apvts.getRawParameterValue ("SKIN")->load();
    knobLookAndFeel.accentColour = getSkinColour (skinIdx);
    repaint();
}

void EDGE_ClipperAudioProcessorEditor::paint (juce::Graphics& g)
{
    int skinIdx = (int) audioProcessor.apvts.getRawParameterValue ("SKIN")->load();
    juce::Colour accent = getSkinColour (skinIdx);

    // Fondo metálico oscuro
    g.fillAll (juce::Colour (0xff141619));

    // Marco exterior con brillo sutil de la skin activa
    auto bounds = getLocalBounds().toFloat().reduced (6.0f);
    g.setColour (juce::Colour (0xff1e2126));
    g.fillRoundedRectangle (bounds, 12.0f);
    g.setColour (accent.withAlpha (0.5f));
    g.drawRoundedRectangle (bounds, 12.0f, 1.5f);

    // Título y subtítulo
    g.setColour (accent);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("EDGE CLIPPER", 24, 16, 300, 28, juce::Justification::left);

    g.setColour (juce::Colours::lightgrey.withAlpha (0.7f));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("PRECISION AUDIO CLIPPING", 24, 42, 300, 16, juce::Justification::left);

    // Pantalla de forma de onda (Visualizer)
    juce::Rectangle<float> waveBox (160.0f, 225.0f, 320.0f, 125.0f);
    g.setColour (juce::Colour (0xff0b0c0e));
    g.fillRoundedRectangle (waveBox, 8.0f);
    g.setColour (accent.withAlpha (0.4f));
    g.drawRoundedRectangle (waveBox, 8.0f, 1.0f);

    // Dibujar onda en tiempo real
    juce::Path wavePath;
    auto& buf = audioProcessor.waveformBuffer;
    int readPos = audioProcessor.writeIndex.load();
    for (int i = 0; i < (int) buf.size(); ++i)
    {
        float sample = buf[(readPos + i) % (int) buf.size()];
        float x = waveBox.getX() + (i / (float) buf.size()) * waveBox.getWidth();
        float y = waveBox.getCentreY() - juce::jlimit (-1.0f, 1.0f, sample) * (waveBox.getHeight() * 0.45f);
        if (i == 0) wavePath.startNewSubPath (x, y);
        else        wavePath.lineTo (x, y);
    }
    g.setColour (accent);
    g.strokePath (wavePath, juce::PathStrokeType (2.0f));

    // Medidor de salida vertical (derecha)
    juce::Rectangle<float> meterBox (620.0f, 80.0f, 24.0f, 270.0f);
    g.setColour (juce::Colour (0xff0b0c0e));
    g.fillRoundedRectangle (meterBox, 4.0f);

    float levelDb = audioProcessor.currentOutputLevel.load();
    float normLevel = juce::jmap (juce::jlimit (-60.0f, 0.0f, levelDb), -60.0f, 0.0f, 0.0f, 1.0f);
    auto filledMeter = meterBox.removeFromBottom (meterBox.getHeight() * normLevel);
    g.setColour (accent);
    g.fillRoundedRectangle (filledMeter, 4.0f);
}

void EDGE_ClipperAudioProcessorEditor::resized()
{
    // Selector de Skin arriba a la derecha
    skinBox.setBounds (490, 20, 150, 28);

    // Fila superior de 4 perillas principales
    int knobSize = 105;
    int startX = 35;
    int spacing = 135;
    int knobY = 85;

    driveSlider.setBounds   (startX,               knobY, knobSize, knobSize);
    ceilingSlider.setBounds (startX + spacing,     knobY, knobSize, knobSize);
    curveSlider.setBounds   (startX + spacing * 2, knobY, knobSize, knobSize);
    mixSlider.setBounds     (startX + spacing * 3, knobY, knobSize, knobSize);

    driveLabel.setBounds    (startX,               knobY - 20, knobSize, 18);
    ceilingLabel.setBounds  (startX + spacing,     knobY - 20, knobSize, 18);
    curveLabel.setBounds    (startX + spacing * 2, knobY - 20, knobSize, 18);
    mixLabel.setBounds      (startX + spacing * 3, knobY - 20, knobSize, 18);

    // Sección inferior izquierda: Mode y Bypass
    modeBox.setBounds      (35, 235, 105, 30);
    bypassButton.setBounds (35, 290, 105, 30);

    // Sección inferior derecha: Perilla Output
    outputLabel.setBounds  (500, 210, 95, 18);
    outputSlider.setBounds (500, 230, 95, 95);
}