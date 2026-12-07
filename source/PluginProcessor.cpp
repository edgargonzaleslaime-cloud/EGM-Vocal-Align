#include "PluginProcessor.h"
#include "PluginEditor.h"

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
        .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameters())
{
}

PluginProcessor::~PluginProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("TIGHTNESS", "Tightness", 0.0f, 100.0f, 85.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("MAX_SHIFT", "Max Shift (ms)", 5.0f, 50.0f, 25.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("IN_GAIN", "Input Gain", -24.0f, 12.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("SC_GAIN", "Sidechain Gain", -24.0f, 12.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("OUT_GAIN", "Output Gain", -24.0f, 12.0f, 0.0f));

    return { params.begin(), params.end() };
}

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    currentSampleRate = sampleRate;
    int bufferSize = static_cast<int>(sampleRate * 0.2);
    delayBuffer.setSize (2, bufferSize);
    delayBuffer.clear();
    writePosition = 0;

    setLatencySamples (static_cast<int>(sampleRate * 0.025));
}

void PluginProcessor::releaseResources() {}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto mainInputOutput = getBusBuffer (buffer, true, 0);
    auto sidechainInput  = getBusBuffer (buffer, true, 1);

    float tightness  = apvts.getRawParameterValue ("TIGHTNESS")->load() / 100.0f;
    float maxShiftMs = apvts.getRawParameterValue ("MAX_SHIFT")->load();

    float inGain  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("IN_GAIN")->load());
    float scGain  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("SC_GAIN")->load());
    float outGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("OUT_GAIN")->load());
    
    int maxShiftSamples   = static_cast<int>((maxShiftMs / 1000.0) * currentSampleRate);
    int lookaheadSamples  = static_cast<int>(0.025 * currentSampleRate);
    int delayBufferLength = delayBuffer.getNumSamples();

    float attackCoeff  = std::exp (-1.0f / (0.005f * static_cast<float>(currentSampleRate)));
    float releaseCoeff = std::exp (-1.0f / (0.050f * static_cast<float>(currentSampleRate)));

    for (int sample = 0; sample < mainInputOutput.getNumSamples(); ++sample)
    {
        float dubSample   = mainInputOutput.getSample (0, sample) * inGain;
        float guideSample = (sidechainInput.getNumChannels() > 0) ? (sidechainInput.getSample (0, sample) * scGain) : 0.0f;

        float absDub   = std::abs (dubSample);
        float absGuide = std::abs (guideSample);

        dubEnv = (absDub > dubEnv) ? attackCoeff * dubEnv + (1.0f - attackCoeff) * absDub
                                   : releaseCoeff * dubEnv + (1.0f - releaseCoeff) * absDub;

        guideEnv = (absGuide > guideEnv) ? attackCoeff * guideEnv + (1.0f - attackCoeff) * absGuide
                                         : releaseCoeff * guideEnv + (1.0f - releaseCoeff) * absGuide;

        float envDiff = (guideEnv - dubEnv) * tightness;
        float targetOffset = juce::jlimit (-static_cast<float>(maxShiftSamples), 
                                            static_cast<float>(maxShiftSamples), 
                                            envDiff * static_cast<float>(maxShiftSamples) * 4.0f);

        currentDelaySamples = currentDelaySamples * 0.995f + targetOffset * 0.005f;

        for (int ch = 0; ch < mainInputOutput.getNumChannels(); ++ch)
        {
            float in = mainInputOutput.getSample (ch, sample) * inGain;
            delayBuffer.setSample (ch, writePosition, in);

            float readPos = static_cast<float>(writePosition - lookaheadSamples) - currentDelaySamples;
            while (readPos < 0.0f) readPos += static_cast<float>(delayBufferLength);
            while (readPos >= static_cast<float>(delayBufferLength)) readPos -= static_cast<float>(delayBufferLength);

            int index1 = static_cast<int>(readPos);
            int index2 = (index1 + 1) % delayBufferLength;
            float frac = readPos - static_cast<float>(index1);

            float outSample = delayBuffer.getSample (ch, index1) * (1.0f - frac) +
                              delayBuffer.getSample (ch, index2) * frac;

            mainInputOutput.setSample (ch, sample, outSample * outGain);
        }

        writePosition = (writePosition + 1) % delayBufferLength;
    }

    currentGuideLevel.store (guideEnv);
    currentDubLevel.store (dubEnv);
    currentShiftMs.store ((currentDelaySamples / static_cast<float>(currentSampleRate)) * 1000.0f);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
