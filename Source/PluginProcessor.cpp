#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Version.h"

namespace reverbe
{
namespace
{
float floatValue (const std::atomic<float>* pointer, float fallback) noexcept
{
    return pointer != nullptr ? pointer->load() : fallback;
}
} // namespace

//==============================================================================
ReverbAudioProcessor::ReverbAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    cacheRawParameterPointers();

    bypassParameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (ParamID::bypass));
    jassert (bypassParameter != nullptr);
}

ReverbAudioProcessor::~ReverbAudioProcessor() = default;

//==============================================================================
void ReverbAudioProcessor::cacheRawParameterPointers()
{
    raw.amount = apvts.getRawParameterValue (ParamID::amount);
    raw.mode   = apvts.getRawParameterValue (ParamID::mode);
    raw.bypass = apvts.getRawParameterValue (ParamID::bypass);
}

dsp::EngineParams ReverbAudioProcessor::readEngineParams() const
{
    dsp::EngineParams params;

    params.amount   = Params::amountToNormalised (floatValue (raw.amount, Defaults::amount));
    params.mode     = Params::clampMode (juce::roundToInt (floatValue (raw.mode, static_cast<float> (Defaults::mode))));
    params.bypassed = floatValue (raw.bypass, Defaults::bypass ? 1.0f : 0.0f) > 0.5f;

    return params;
}

//==============================================================================
void ReverbAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

void ReverbAudioProcessor::releaseResources()
{
    engine.reset();
}

bool ReverbAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input  = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    if (input != output)
        return false;

    return input == juce::AudioChannelSet::mono()
           || input == juce::AudioChannelSet::stereo();
}

//==============================================================================
void ReverbAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto totalInputChannels  = getTotalNumInputChannels();
    const auto totalOutputChannels = getTotalNumOutputChannels();
    const auto numSamples = buffer.getNumSamples();

    for (int channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        buffer.clear (channel, 0, numSamples);

    if (totalOutputChannels > dsp::ReverbEngine::maxChannels)
    {
        for (int channel = dsp::ReverbEngine::maxChannels; channel < totalOutputChannels; ++channel)
            buffer.clear (channel, 0, numSamples);
    }

    engine.setParameters (readEngineParams());
    engine.process (buffer);
}

//==============================================================================
juce::AudioProcessorEditor* ReverbAudioProcessor::createEditor()
{
    return new ReverbAudioProcessorEditor (*this);
}

bool ReverbAudioProcessor::hasEditor() const                  { return true; }
const juce::String ReverbAudioProcessor::getName() const      { return productName; }
bool ReverbAudioProcessor::acceptsMidi() const                { return false; }
bool ReverbAudioProcessor::producesMidi() const               { return false; }
bool ReverbAudioProcessor::isMidiEffect() const               { return false; }
double ReverbAudioProcessor::getTailLengthSeconds() const     { return 8.0; }

int ReverbAudioProcessor::getNumPrograms()                    { return 1; }
int ReverbAudioProcessor::getCurrentProgram()                 { return 0; }
void ReverbAudioProcessor::setCurrentProgram (int)            {}
const juce::String ReverbAudioProcessor::getProgramName (int) { return "Init"; }
void ReverbAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void ReverbAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("pluginVersion", versionString, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ReverbAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorParameter* ReverbAudioProcessor::getBypassParameter() const
{
    return bypassParameter;
}
} // namespace reverbe

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new reverbe::ReverbAudioProcessor();
}
