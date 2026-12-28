#include "Parameters.h"

#include <cmath>
#include <memory>
#include <vector>

namespace reverbe::Params
{
juce::NormalisableRange<float> makeAmountRange()
{
    return juce::NormalisableRange<float> (knobMin, knobMax, 0.01f);
}

juce::StringArray makeModeChoices()
{
    juce::StringArray choices;

    for (const auto* name : modeNames)
        choices.add (name);

    return choices;
}

float amountToNormalised (float knobValue) noexcept
{
    return juce::jlimit (knobMin, knobMax, knobValue) / knobMax;
}

juce::String formatAmount (float knobValue)
{
    const auto percent = juce::roundToInt (amountToNormalised (knobValue) * 100.0f);
    return juce::String (percent) + " %";
}

juce::String formatMode (int modeIndex)
{
    return modeNames[static_cast<size_t> (clampMode (modeIndex))];
}

juce::String formatBypass (bool bypassed)
{
    return bypassed ? "Bypassed" : "Active";
}

int clampMode (int modeIndex) noexcept
{
    return juce::jlimit (0, numModes - 1, modeIndex);
}
} // namespace reverbe::Params

//==============================================================================
namespace reverbe
{
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.reserve (3);

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::amount, 1 },
        "Reverb",
        Params::makeAmountRange(),
        Defaults::amount,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int) { return Params::formatAmount (value); })));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamID::mode, 1 },
        "Mode",
        Params::makeModeChoices(),
        Defaults::mode,
        juce::AudioParameterChoiceAttributes()
            .withStringFromValueFunction ([] (int index, int) { return Params::formatMode (index); })));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::bypass, 1 },
        "Bypass",
        Defaults::bypass,
        juce::AudioParameterBoolAttributes()
            .withStringFromValueFunction ([] (bool value, int) { return Params::formatBypass (value); })));

    return { params.begin(), params.end() };
}
} // namespace reverbe
