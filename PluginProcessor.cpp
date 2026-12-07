#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

EDGE_ClipperAudioProcessor::EDGE_ClipperAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout()),
      waveformBuffer (512, 0.0f)
{
}

EDGE_ClipperAudioProcessor::~EDGE_ClipperAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout EDGE_ClipperAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("DRIVE",   "Drive",   0.0f,  24.0f,  0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("CEILING", "Ceiling", -12.0f, 0.0f,  -0.3f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("CURVE",   "Curve",   0.0f,  100.0f, 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("MIX",     "Mix",     0.0f,  100.0f, 100.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("OUTPUT",  "Output",  -12.0f, 12.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice>("MODE",    "Mode",    juce::StringArray { "Soft", "Hard" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterBool>  ("BYPASS",  "Bypass",  false));
    params.push_back (std::make_unique<juce::AudioParameterChoice>("SKIN",    "Skin",    juce::StringArray { "Cyan", "Magenta", "Green", "Amber", "Purple" }, 0));

    return { params.begin(), params.end() };
}

void EDGE_ClipperAudioProcessor::prepareToPlay (double, int) {}
void EDGE_ClipperAudioProcessor::releaseResources() {}

void EDGE_ClipperAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    bool isBypassed = apvts.getRawParameterValue ("BYPASS")->load() > 0.5f;
    if (isBypassed) return;

    float driveDb   = apvts.getRawParameterValue ("DRIVE")->load();
    float ceilingDb = apvts.getRawParameterValue ("CEILING")->load();
    float curve     = apvts.getRawParameterValue ("CURVE")->load() * 0.01f;
    float mix       = apvts.getRawParameterValue ("MIX")->load() * 0.01f;
    float outputDb  = apvts.getRawParameterValue ("OUTPUT")->load();
    int mode        = (int) apvts.getRawParameterValue ("MODE")->load();

    float driveLin   = juce::Decibels::decibelsToGain (driveDb);
    float ceilingLin = juce::Decibels::decibelsToGain (ceilingDb);
    float outputLin  = juce::Decibels::decibelsToGain (outputDb);

    float maxSample = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer (channel);

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            float dry = channelData[sample];
            float driven = (dry * driveLin) / ceilingLin;

            float softClip = std::tanh (driven);
            float hardClip = juce::jlimit (-1.0f, 1.0f, driven);
            float clipped  = (mode == 1) ? hardClip : (softClip * (1.0f - curve) + hardClip * curve);

            float wet = clipped * ceilingLin * outputLin;
            float out = dry * (1.0f - mix) + wet * mix;

            channelData[sample] = out;

            if (channel == 0)
            {
                maxSample = std::max (maxSample, std::abs (out));
                if (sample % 4 == 0)
                {
                    int idx = writeIndex.load();
                    waveformBuffer[idx] = out;
                    writeIndex.store ((idx + 1) % (int) waveformBuffer.size());
                }
            }
        }
    }

    currentOutputLevel.store (juce::Decibels::gainToDecibels (maxSample, -60.0f));
}

juce::AudioProcessorEditor* EDGE_ClipperAudioProcessor::createEditor()
{
    return new EDGE_ClipperAudioProcessorEditor (*this);
}

void EDGE_ClipperAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void EDGE_ClipperAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EDGE_ClipperAudioProcessor();
}