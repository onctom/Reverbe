#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace reverbe::ui
{
//==============================================================================
/** Heavy chrome footswitch: hex nut, washer and domed actuator. Click to toggle bypass. */
class FootSwitch : public juce::Button
{
public:
    FootSwitch();

    void paintButton (juce::Graphics& g,
                      bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;
};
} // namespace reverbe::ui
