#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class LufsTargetAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit LufsTargetAudioProcessorEditor (LufsTargetAudioProcessor&);
    ~LufsTargetAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }

    LufsTargetAudioProcessor& proc;

    juce::Slider targetSlider, speedSlider, maxGainSlider;
    juce::ToggleButton enableButton { "Auto-Gain" };
    juce::Label targetLabel, speedLabel, maxGainLabel;

    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttach> targetAttach, speedAttach, maxGainAttach;
    std::unique_ptr<ButtonAttach> enableAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LufsTargetAudioProcessorEditor)
};
