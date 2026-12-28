#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace reverbe::ui
{
//==============================================================================
/** Fluted bakelite knob with a chrome-like pointer, rendered entirely in vectors. */
class ReverbKnob : public juce::Slider
{
public:
    explicit ReverbKnob (const juce::String& displayName);

    juce::String getTooltip() override;
    void paint (juce::Graphics& g) override;

    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void focusGained (FocusChangeType cause) override;
    void focusLost (FocusChangeType cause) override;

private:
    float knobAngle() noexcept;

    juce::String name;
    bool hovered = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbKnob)
};
} // namespace reverbe::ui
