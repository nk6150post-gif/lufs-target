#include "PluginEditor.h"

//==============================================================================
LufsTargetAudioProcessorEditor::LufsTargetAudioProcessorEditor (LufsTargetAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    auto setupSlider = [this] (juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        addAndMakeVisible (s);
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    };

    setupSlider (targetSlider,  targetLabel,  "Target LUFS");
    setupSlider (speedSlider,   speedLabel,   "Adapt (s)");
    setupSlider (maxGainSlider, maxGainLabel, "Max Gain dB");

    addAndMakeVisible (enableButton);

    targetAttach  = std::make_unique<SliderAttach>(proc.apvts, "target",  targetSlider);
    speedAttach   = std::make_unique<SliderAttach>(proc.apvts, "speed",   speedSlider);
    maxGainAttach = std::make_unique<SliderAttach>(proc.apvts, "maxgain", maxGainSlider);
    enableAttach  = std::make_unique<ButtonAttach>(proc.apvts, "enabled", enableButton);

    setSize (420, 320);
    startTimerHz (15);
}

//==============================================================================
static juce::String lufsStr (float v)
{
    if (! std::isfinite (v) || v <= -100.0f) return "-inf";
    return juce::String (v, 1) + " LUFS";
}

void LufsTargetAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1d1f24));

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (20.0f, juce::Font::bold));
    g.drawText ("LUFS Target", getLocalBounds().removeFromTop (34),
                juce::Justification::centred);

    // readouts
    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (40);
    auto readouts = area.removeFromTop (110);

    auto drawRead = [&] (juce::Rectangle<int> r, const juce::String& name, const juce::String& val)
    {
        g.setColour (juce::Colour (0xff2a2d34));
        g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (juce::Colours::grey);
        g.setFont (12.0f);
        g.drawText (name, r.removeFromTop (20), juce::Justification::centred);
        g.setColour (juce::Colours::aqua);
        g.setFont (juce::Font (18.0f, juce::Font::bold));
        g.drawText (val, r, juce::Justification::centred);
    };

    auto third = readouts.getWidth() / 3;
    drawRead (readouts.removeFromLeft (third).reduced (4), "Momentary",
              lufsStr (proc.dispMomentary.load()));
    drawRead (readouts.removeFromLeft (third).reduced (4), "Short-term",
              lufsStr (proc.dispShortTerm.load()));
    drawRead (readouts.reduced (4), "Integrated",
              lufsStr (proc.dispIntegrated.load()));

    // applied gain
    g.setColour (juce::Colours::orange);
    g.setFont (14.0f);
    g.drawText ("Applied gain: " + juce::String (proc.dispGainDb.load(), 2) + " dB",
                getLocalBounds().removeFromBottom (26),
                juce::Justification::centred);
}

void LufsTargetAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (40 + 110 + 10);   // title + readouts

    auto knobs = area.removeFromTop (140);
    auto third = knobs.getWidth() / 3;

    auto place = [] (juce::Rectangle<int> r, juce::Slider& s, juce::Label& l)
    {
        l.setBounds (r.removeFromTop (18));
        s.setBounds (r.reduced (4));
    };

    place (knobs.removeFromLeft (third), targetSlider,  targetLabel);
    place (knobs.removeFromLeft (third), speedSlider,   speedLabel);
    place (knobs,                        maxGainSlider, maxGainLabel);

    enableButton.setBounds (getLocalBounds().removeFromBottom (52).removeFromTop (26)
                              .withSizeKeepingCentre (120, 24));
}
