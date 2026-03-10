#include "PluginEditor.h"

static constexpr float kUiScale = 0.6f;

static juce::Colour colourFromHex(juce::uint32 value)
{
    return juce::Colour((juce::uint32) value);
}

void VoiceLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                        juce::Slider&)
{
    const auto bounds = juce::Rectangle<float>((float) x, (float) y, (float) width, (float) height);
    const float inset = 6.0f * uiScale;
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f - inset;
    const auto centre = bounds.getCentre();

    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const auto body = juce::Colour(0xCC1A1208);
    const auto accent = colourFromHex(0xFFE8B85A);

    g.setColour(body);
    g.fillEllipse(centre.getX() - radius, centre.getY() - radius,
                  radius * 2.0f, radius * 2.0f);

    g.setColour(colourFromHex(0xFF5A4820));
    g.drawEllipse(centre.getX() - radius, centre.getY() - radius,
                  radius * 2.0f, radius * 2.0f, 1.5f * uiScale);

    const float arcRadius = radius + inset;
    juce::Path arc;
    arc.addArc(centre.getX() - arcRadius, centre.getY() - arcRadius,
               arcRadius * 2.0f, arcRadius * 2.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(colourFromHex(0xFF2A1E10));
    g.strokePath(arc, juce::PathStrokeType(2.5f * uiScale));

    juce::Path arcValue;
    arcValue.addArc(centre.getX() - arcRadius, centre.getY() - arcRadius,
                    arcRadius * 2.0f, arcRadius * 2.0f, rotaryStartAngle, angle, true);
    g.setColour(accent);
    g.strokePath(arcValue, juce::PathStrokeType(3.0f * uiScale));

    const float pointerAngle = angle - (juce::MathConstants<float>::pi * 0.5f);
    juce::Line<float> pointer(centre.getX(), centre.getY(),
                               centre.getX() + radius * std::cos(pointerAngle),
                               centre.getY() + radius * std::sin(pointerAngle));
    g.setColour(colourFromHex(0xFFFFD87F));
    g.drawLine(pointer, 2.0f * uiScale);
}

void VoiceLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                        bool isHovered, bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
    const auto base = colourFromHex(0xFF1E160A);
    const auto border = colourFromHex(0xFF5A4820);
    const auto accent = colourFromHex(0xFFE8B85A);

    g.setColour(base);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(border);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    if (button.getToggleState())
    {
        g.setColour(accent.withAlpha(isHovered ? 0.9f : 0.75f));
        g.fillRoundedRectangle(bounds.reduced(4.0f), 3.0f);
    }

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font("Courier New", 14.0f * uiScale, juce::Font::bold));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds(),
                     juce::Justification::centred, 1);
}

KnobRow::KnobRow(juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                 const juce::String& labelText, VoiceLookAndFeel& laf)
{
    slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f,
                               true);
    slider.setLookAndFeel(&laf);

    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colours::white);
    label.setFont(juce::Font("Courier New", 9.0f, juce::Font::bold));

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);

    addAndMakeVisible(slider);
    addAndMakeVisible(label);
}

void KnobRow::resized()
{
    auto bounds = getLocalBounds();
    auto labelArea = bounds.removeFromBottom(labelHeight).translated(0, -5);
    label.setBounds(labelArea);
    slider.setBounds(bounds);
}

CockVoiceAudioProcessorEditor::CockVoiceAudioProcessorEditor(CockVoiceAudioProcessor& proc)
    : AudioProcessorEditor(&proc)
    , processor(proc)
{
    laf.setUiScale(kUiScale);
    setSize((int) std::round(1408.0f * kUiScale), (int) std::round(768.0f * kUiScale));

    satToggle.setButtonText("SAT ON");
    satToggle.setLookAndFeel(&laf);
    satToggle.setColour(juce::ToggleButton::textColourId, juce::Colours::white);
    satAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, "satEnabled", satToggle);

    eqToggle.setButtonText("EQ ON");
    eqToggle.setLookAndFeel(&laf);
    eqToggle.setColour(juce::ToggleButton::textColourId, juce::Colours::white);
    eqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, "eqEnabled", eqToggle);

    compToggle.setButtonText("COMP ON");
    compToggle.setLookAndFeel(&laf);
    compToggle.setColour(juce::ToggleButton::textColourId, juce::Colours::white);
    compAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, "compEnabled", compToggle);

    powerToggle.setLookAndFeel(&invisibleLaf);
    powerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, "bypass", powerToggle);

    const int labelHeight = (int) std::round(20.0f * kUiScale);
    knobInput.setLabelHeight(labelHeight);
    knobDrive.setLabelHeight(labelHeight);
    knobLow.setLabelHeight(labelHeight);
    knobMid.setLabelHeight(labelHeight);
    knobMidFreq.setLabelHeight(labelHeight);
    knobHigh.setLabelHeight(labelHeight);
    knobOutput.setLabelHeight(labelHeight);
    knobComp.setLabelHeight(labelHeight);

    addAndMakeVisible(knobInput);
    addAndMakeVisible(knobDrive);
    addAndMakeVisible(knobLow);
    addAndMakeVisible(knobMid);
    addAndMakeVisible(knobMidFreq);
    addAndMakeVisible(knobHigh);
    addAndMakeVisible(knobOutput);
    addAndMakeVisible(knobComp);

    addAndMakeVisible(satToggle);
    addAndMakeVisible(eqToggle);
    addAndMakeVisible(compToggle);
    addAndMakeVisible(powerToggle);
}

CockVoiceAudioProcessorEditor::~CockVoiceAudioProcessorEditor()
{
    satToggle.setLookAndFeel(nullptr);
    eqToggle.setLookAndFeel(nullptr);
    compToggle.setLookAndFeel(nullptr);
    powerToggle.setLookAndFeel(nullptr);
}

void CockVoiceAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto image = juce::ImageCache::getFromMemory(
        BinaryData::CockVoiceBG_png, BinaryData::CockVoiceBG_pngSize);
    g.drawImage(image, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}

void CockVoiceAudioProcessorEditor::resized()
{
    auto scale = [](float value) { return (int) std::round(value * kUiScale); };
    const int knobDiameter = scale(90.0f);
    const int knobHeight   = knobDiameter + scale(20.0f);
    const int knobRow1Y   = scale(270.0f);
    const int knobRow2Y   = scale(390.0f);
    const int toggleY     = scale(520.0f);
    const int toggleShiftX = scale(180.0f);
    const int knobSpacing = scale(200.0f);

    const int col1 = scale(520.0f) - toggleShiftX;
    const int col2 = col1 + knobSpacing;
    const int col3 = col2 + knobSpacing;
    const int col4 = col3 + knobSpacing;

    knobInput.setBounds   (col1, knobRow1Y, knobDiameter, knobHeight);
    knobDrive.setBounds   (col2, knobRow1Y, knobDiameter, knobHeight);
    knobLow.setBounds     (col3, knobRow1Y, knobDiameter, knobHeight);
    knobMid.setBounds     (col4, knobRow1Y, knobDiameter, knobHeight);

    knobMidFreq.setBounds (col1, knobRow2Y, knobDiameter, knobHeight);
    knobHigh.setBounds    (col2, knobRow2Y, knobDiameter, knobHeight);
    knobComp.setBounds    (col3, knobRow2Y, knobDiameter, knobHeight);
    knobOutput.setBounds  (col4, knobRow2Y, knobDiameter, knobHeight);

    satToggle.setBounds  (scale(520.0f) - toggleShiftX, toggleY, scale(120.0f), scale(30.0f));
    eqToggle.setBounds   (scale(920.0f) - toggleShiftX, toggleY, scale(120.0f), scale(30.0f));
    compToggle.setBounds (scale(720.0f) - toggleShiftX, toggleY, scale(120.0f), scale(30.0f));

    powerToggle.setBounds(scale(1310.0f), scale(685.0f), scale(50.0f), scale(60.0f));
}
