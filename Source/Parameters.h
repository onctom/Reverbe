#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>

namespace reverbe
{
//==============================================================================
/** Parameter identifiers shared by the processor, the editor, the DSP and the tests. */
namespace ParamID
{
inline constexpr const char* amount = "amount";
inline constexpr const char* mode   = "mode";
inline constexpr const char* bypass = "bypass";
} // namespace ParamID

//==============================================================================
/** Factory defaults. Hall is the middle position of the mode switch. */
namespace Defaults
{
inline constexpr float amount = 5.0f;  // 50 %
inline constexpr int   mode   = 1;     // Hall
inline constexpr bool  bypass = false; // effect active
} // namespace Defaults

//==============================================================================
/** Front-panel ranges, mode names and formatting helpers. */
namespace Params
{
inline constexpr int numModes = 3;

inline constexpr float knobMin = 0.0f;
inline constexpr float knobMax = 10.0f;

/** Mode switch order, from top to bottom on the pedal. */
inline constexpr std::array<const char*, numModes> modeNames { "Spring", "Hall", "Plate" };

/** Upper-case labels printed on the enclosure. */
inline constexpr std::array<const char*, numModes> modeLabels { "SPRING", "HALL", "PLATE" };

/** Short descriptions used in tooltips and documentation. */
inline constexpr std::array<const char*, numModes> modeDescriptions
{
    "Spring - lively, mid-forward tank style",
    "Hall - long, lush concert space",
    "Plate - bright, dense studio plate"
};

juce::NormalisableRange<float> makeAmountRange();
juce::StringArray makeModeChoices();

/** 0..10 knob travel to a 0..1 reverb amount. */
float amountToNormalised (float knobValue) noexcept;

/** Display formatting for host automation and tooltips. */
juce::String formatAmount (float knobValue);
juce::String formatMode (int modeIndex);
juce::String formatBypass (bool bypassed);

int clampMode (int modeIndex) noexcept;
} // namespace Params

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
} // namespace reverbe
