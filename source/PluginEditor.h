#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class NeonVioletLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeonVioletLookAndFeel()
    {
        setColour (juce::Slider::thumbColourId, juce::Colour (0xffea80fc));
        setColour (juce::Slider::trackColourId, juce::Colour (0xffaa00ff));
        setColour (juce::Slider::backgroundColourId, juce::Colour (0xff1f1433));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider& slider) override
    {
        float r  = (float) juce::jmin (width / 2, height / 2) - 6.0f;
        float cx = (float) x + (float) width * 0.5f;
        float cy = (float) y + (float) height * 0.5f;
        float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        g.setColour (juce::Colour (0xff161122));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

        juce::Path arcoBase;
        arcoBase.addCentredArc (cx, cy, r, r, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff311b92));
        g.strokePath (arcoBase, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path arcoActivo;
        arcoActivo.addCentredArc (cx, cy, r, r, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (0xffea80fc));
        g.strokePath (arcoActivo, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        juce::String valText = juce::String (slider.getValue(), 0) + (slider.getName() == "TIGHTNESS" ? "%" : "ms");
        g.drawText (valText, x, y, width, height, juce::Justification::centred);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        juce::ignoreUnused (minSliderPos, maxSliderPos, style, slider);
        float trackWidth = 6.0f;
        float centerX = (float) x + (float) width * 0.5f;

        g.setColour (juce::Colour (0xff1f1433));
        g.fillRoundedRectangle (centerX - trackWidth * 0.5f, (float) y, trackWidth, (float) height, 3.0f);

        g.setColour (juce::Colour (0xffaa00ff));
        g.fillRoundedRectangle (centerX - trackWidth * 0.5f, sliderPos, trackWidth, (float) (y + height) - sliderPos, 3.0f);

        float thumbW = 24.0f;
        float thumbH = 12.0f;
        g.setColour (juce::Colour (0xff26193d));
        g.fillRoundedRectangle (centerX - thumbW * 0.5f, sliderPos - thumbH * 0.5f, thumbW, thumbH, 3.0f);
        g.setColour (juce::Colour (0xffea80fc));
        g.drawRoundedRectangle (centerX - thumbW * 0.5f, sliderPos - thumbH * 0.5f, thumbW, thumbH, 3.0f, 1.5f);
    }
};

class PluginEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    PluginProcessor& processorRef;
    NeonVioletLookAndFeel neonLookAndFeel;

    juce::Slider inGainSlider, scGainSlider, outGainSlider;
    juce::Label  inGainLabel, scGainLabel, outGainLabel;

    juce::Slider tightnessSlider, maxShiftSlider;
    juce::Label  tightnessLabel, maxShiftLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inGainAttachment, scGainAttachment, outGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tightnessAttachment, maxShiftAttachment;

    std::vector<float> guideHistory;
    std::vector<float> dubHistory;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};