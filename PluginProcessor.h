pragma once
#include <JuceHeader.h>
#include <vector>

class EDGE_ClipperAudioProcessor : public juce::AudioProcessor
{
public:
    EDGE_ClipperAudioProcessor();
    ~EDGE_ClipperAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "EDGE Clipper"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> currentOutputLevel { -60.0f };
    
    // Buffer circular para dibujar la onda en tiempo real
    std::vector<float> waveformBuffer;
    std::atomic<int> writeIndex { 0 };

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
     (EDGE_ClipperAudioProcessor)
};