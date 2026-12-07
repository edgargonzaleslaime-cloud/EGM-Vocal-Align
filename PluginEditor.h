 #pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Estilo visual moderno con perillas metálicas y aro LED brillante
class ModernKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    juce::Colour accentColour { juce::Colours::cyan };

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (8.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto centre = bounds.getCentre();

        // Resplandor LED exterior
        g.setColour (accentColour.withAlpha (0.20f));
        g.fillEllipse (bounds.expanded (4.0f));

        // Cuerpo metálico oscuro
        juce::ColourGradient metalGrad (juce::Colour (0xff3a3d42), centre.x, bounds.getY(),
                                        juce::Colour (0xff16181b), centre.x, bounds.getBottom(), false);
        g.setGradientFill (metalGrad);
        g.fillEllipse (bounds);

        // Borde del anillo
        g.setColour (juce::Colour (0xff0d0e10));
        g.drawEllipse (bounds, 2.0f);

        // Arco iluminado de valor
        juce::Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f,
                                0.0f, rotaryStartAngle, toAngle, true);
        g.setColour (accentColour);
        g.strokePath (valueArc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Indicador de posición
        juce::Path pointer;
        auto pointerLength = radius * 0.45f;
        auto pointerThickness = 3.0f;
        pointer.addRoundedRectangle (-pointerThickness * 0.5f, -radius + 6.0f, pointerThickness, pointerLength, 1.5f);
        pointer.applyTransform (juce::AffineTransform::rotation (toAngle).translated (centre.x, centre.y));
        g.setColour (juce::Colours::white);
        g.fillPath (pointer);
    }
};

class EDGE_ClipperAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    EDGE_ClipperAudioProcessorEditor (EDGE_ClipperAudioProcessor&);
    ~EDGE_ClipperAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    juce::Colour getSkinColour (int skinIndex);

    EDGE_ClipperAudioProcessor& audioProcessor;
    ModernKnobLookAndFeel knobLookAndFeel;

    juce::Slider driveSlider, ceilingSlider, curveSlider, mixSlider, outputSlider;
    juce::Label driveLabel, ceilingLabel, curveLabel, mixLabel, outputLabel;
    juce::ComboBox modeBox, skinBox;
    juce::ToggleButton bypassButton { "BYPASS" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> driveAtt, ceilingAtt, curveAtt, mixAtt, outputAtt;
    std::unique_ptr<ComboAttachment> modeAtt, skinAtt;
    std::unique_ptr<ButtonAttachment> bypassAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EDGE_ClipperAudioProcessorEditor)
};