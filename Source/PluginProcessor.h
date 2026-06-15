#pragma once

#include <JuceHeader.h>
#include "LoudnessMeter.h"
#include <atomic>

//==============================================================================
class LufsTargetAudioProcessor  : public juce::AudioProcessor
{
public:
    LufsTargetAudioProcessor();
    ~LufsTargetAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi()  const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int  getNumPrograms() override { return 1; }
    int  getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //--- shared parameter state ----------------------------------------------
    juce::AudioProcessorValueTreeState apvts;

    // Values read by the editor (atomic, lock-free).
    std::atomic<float> dispMomentary { -100.0f };
    std::atomic<float> dispShortTerm { -100.0f };
    std::atomic<float> dispIntegrated{ -100.0f };
    std::atomic<float> dispGainDb    { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    LoudnessMeter meter;          // measures the OUTPUT
    double currentSampleRate = 48000.0;

    // smoothed auto-gain (linear)
    juce::LinearSmoothedValue<float> autoGain { 1.0f };
    float appliedGainDb = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LufsTargetAudioProcessor)
};
