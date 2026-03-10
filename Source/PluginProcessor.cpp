#include "PluginProcessor.h"
#include "PluginEditor.h"

CockVoiceAudioProcessor::CockVoiceAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
}

void CockVoiceAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    voiceEngine.prepare(sampleRate, samplesPerBlock, getTotalNumInputChannels());
}

void CockVoiceAudioProcessor::releaseResources()
{
}

bool CockVoiceAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn.isDisabled() || mainOut.isDisabled())
        return false;

    if (mainIn != mainOut)
        return false;

    return mainIn == juce::AudioChannelSet::mono() || mainIn == juce::AudioChannelSet::stereo();
}

void CockVoiceAudioProcessor::updateEngineParams()
{
    voiceEngine.inputGainDb  = apvts.getRawParameterValue("inputGain")->load();
    voiceEngine.outputGainDb = apvts.getRawParameterValue("outputGain")->load();

    voiceEngine.satEnabled   = apvts.getRawParameterValue("satEnabled")->load() > 0.5f;
    voiceEngine.satDrive     = apvts.getRawParameterValue("satDrive")->load();

    voiceEngine.eqEnabled    = apvts.getRawParameterValue("eqEnabled")->load() > 0.5f;
    voiceEngine.lowGainDb    = apvts.getRawParameterValue("lowGain")->load();
    voiceEngine.midGainDb    = apvts.getRawParameterValue("midGain")->load();
    voiceEngine.midFreq      = apvts.getRawParameterValue("midFreq")->load();
    voiceEngine.highGainDb   = apvts.getRawParameterValue("highGain")->load();

    voiceEngine.compEnabled  = apvts.getRawParameterValue("compEnabled")->load() > 0.5f;
    voiceEngine.comp = apvts.getRawParameterValue("comp")->load();

}

void CockVoiceAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (apvts.getRawParameterValue("bypass")->load() > 0.5f)
        return;

    updateEngineParams();
    voiceEngine.process(buffer);
}

void CockVoiceAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&)
{
}

juce::AudioProcessorEditor* CockVoiceAudioProcessor::createEditor()
{
    return new CockVoiceAudioProcessorEditor(*this);
}

void CockVoiceAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState().createXml())
        copyXmlToBinary(*state, destData);
}

void CockVoiceAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary(data, sizeInBytes))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorValueTreeState::ParameterLayout CockVoiceAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "inputGain", "INPUT",
        juce::NormalisableRange<float>(-20.0f, 20.0f, 0.01f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "outputGain", "OUTPUT",
        juce::NormalisableRange<float>(-20.0f, 20.0f, 0.01f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "bypass", "POWER", false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "satEnabled", "SAT ON", true));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "satDrive", "DRIVE",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.30f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "eqEnabled", "EQ ON", true));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "lowGain", "LOW",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.01f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "midGain", "MID",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.01f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "midFreq", "MID FREQ",
        juce::NormalisableRange<float>(200.0f, 8000.0f, 1.0f), 1000.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "highGain", "HIGH",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.01f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "compEnabled", "COMP ON", true));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "comp", "COMP",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.30f));

    return layout;
}
