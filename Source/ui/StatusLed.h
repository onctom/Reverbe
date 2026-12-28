#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace reverbe::ui
{
//==============================================================================
/** Red jewel lamp with a chrome bezel. Glows when the pedal is active. */
class StatusLed : public juce::Component
{
public:
    StatusLed();

    /** Lights or dims the lamp. Repaints only when the state changes. */
    void setActive (bool shouldBeActive);

    bool isActive() const noexcept { return active; }

    void paint (juce::Graphics& g) override;

private:
    bool active = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StatusLed)
};
} // namespace reverbe::ui
