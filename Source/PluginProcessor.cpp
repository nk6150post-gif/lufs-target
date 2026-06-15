#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
LufsTargetAudioProcessor::LufsTargetAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout LufsTargetAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterFloat>(
        ParameterID { "target", 1 }, "Target LUFS",
        NormalisableRange<float> (-36.0f, -6.0f, 0.1f), -14.0f));

    layout.add (std::make_unique<AudioParameterFloat>(
        ParameterID { "speed", 1 }, "Adapt Speed",
        NormalisableRange<float> (0.1f, 10.0f, 0.1f), 2.0f));   // seconds

    layout.add (std::make_unique<AudioParameterFloat>(
        ParameterID { "maxgain", 1 }, "Max Gain",
        NormalisableRange<float> (0.0f, 24.0f, 0.1f), 12.0f));  // +/- dB clamp

    layout.add (std::make_unique<AudioParameterBool>(
        ParameterID { "enabled", 1 }, "Auto-Gain On", true));

    return layout;
}

//==============================================================================
void LufsTargetAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    meter.prepare (sampleRate, getTotalNumOutputChannels());
    autoGain.reset (sampleRate, 0.05);   // 50 ms internal de-zip
    autoGain.setCurrentAndTargetValue (1.0f);
}

bool LufsTargetAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (in != out) return false;
    if (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        return true;
    return false;
}

//==============================================================================
void LufsTargetAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh      = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    const float targetLufs = apvts.getRawParameterValue ("target")->load();
    const float speedSec    = apvts.getRawParameterValue ("speed")->load();
    const float maxGainDb   = apvts.getRawParameterValue ("maxgain")->load();
    const bool  enabled     = apvts.getRawParameterValue ("enabled")->load() > 0.5f;

    // --- decide auto-gain from current SHORT-TERM loudness (smooth, musical) ---
    const float measuredLufs = dispShortTerm.load();

    float desiredGainDb = 0.0f;
    if (enabled && std::isfinite (measuredLufs) && measuredLufs > -100.0f)
    {
        desiredGainDb = targetLufs - measuredLufs;
        desiredGainDb = juce::jlimit (-maxGainDb, maxGainDb, desiredGainDb);
    }

    // adapt-speed -> smoothing time
    autoGain.reset (currentSampleRate, juce::jmax (0.02, (double) speedSec));
    autoGain.setTargetValue (juce::Decibels::decibelsToGain (desiredGainDb));

    // apply gain sample-by-sample (smoothed)
    for (int n = 0; n < numSamples; ++n)
    {
        const float g = autoGain.getNextValue();
        for (int c = 0; c < numCh; ++c)
            buffer.setSample (c, n, buffer.getSample (c, n) * g);
    }

    appliedGainDb = juce::Decibels::gainToDecibels (autoGain.getCurrentValue());

    // --- measure the OUTPUT (post-gain) ---
    meter.process (buffer.getArrayOfReadPointers(), numCh, numSamples);

    dispMomentary.store  (meter.getMomentaryLufs());
    dispShortTerm.store  (meter.getShortTermLufs());
    dispIntegrated.store (meter.getIntegratedLufs());
    dispGainDb.store     (appliedGainDb);
}

//==============================================================================
juce::AudioProcessorEditor* LufsTargetAudioProcessor::createEditor()
{
    return new LufsTargetAudioProcessorEditor (*this);
}

void LufsTargetAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
        if (auto xml = state.createXml())
            copyXmlToBinary (*xml, destData);
}

void LufsTargetAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LufsTargetAudioProcessor();
}
