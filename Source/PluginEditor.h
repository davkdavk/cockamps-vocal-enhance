#pragma once

#include <JuceHeader.h>
#include <memory>

#include "PluginProcessor.h"

class VoiceLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void setUiScale(float newScale) { uiScale = newScale; }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool isHovered, bool isDown) override;

private:
    float uiScale = 1.0f;
};

class InvisibleToggleLAF final : public juce::LookAndFeel_V4
{
public:
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override {}
};

class KnobRow final : public juce::Component
{
public:
    KnobRow(juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
            const juce::String& labelText, VoiceLookAndFeel& laf);

    void setLabelHeight(int newHeight) { labelHeight = newHeight; }

    void resized() override;

private:
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    int labelHeight = 20;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KnobRow)
};

class CockVoiceAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit CockVoiceAudioProcessorEditor(CockVoiceAudioProcessor& processor);
    ~CockVoiceAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    CockVoiceAudioProcessor& processor;
    VoiceLookAndFeel laf;
    InvisibleToggleLAF invisibleLaf;

    KnobRow knobInput { processor.apvts, "inputGain", "INPUT", laf };
    KnobRow knobDrive { processor.apvts, "satDrive", "DRIVE", laf };
    KnobRow knobLow { processor.apvts, "lowGain", "LOW", laf };
    KnobRow knobMid { processor.apvts, "midGain", "MID", laf };
    KnobRow knobMidFreq { processor.apvts, "midFreq", "MID SHIFT", laf };
    KnobRow knobHigh { processor.apvts, "highGain", "HIGH", laf };
    KnobRow knobOutput { processor.apvts, "outputGain", "OUTPUT", laf };

    KnobRow knobComp { processor.apvts, "comp", "COMP", laf };

    juce::ToggleButton satToggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> satAttachment;

    juce::ToggleButton eqToggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> eqAttachment;

    juce::ToggleButton compToggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> compAttachment;


    juce::ToggleButton powerToggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CockVoiceAudioProcessorEditor)
};
