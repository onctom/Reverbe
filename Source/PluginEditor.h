#pragma once

#include "PluginProcessor.h"
#include "ui/MainPanel.h"
#include "ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace reverbe
{
//==============================================================================
/**
    Resizable editor that scales the 720 x 1040 pedal artwork as one piece.

    The default window is a reduced 450 x 650 px so the pedal stays comfortable
    on a laptop screen; it can be resized up to 900 x 1300 px while preserving
    the aspect ratio.
*/
class ReverbAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ReverbAudioProcessorEditor (ReverbAudioProcessor& processorToControl);
    ~ReverbAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    static constexpr int preferredWidth  = 450;
    static constexpr int preferredHeight = 650;
    static constexpr int minimumWidth    = 360;
    static constexpr int minimumHeight   = 520;
    static constexpr int maximumWidth    = 900;
    static constexpr int maximumHeight   = 1300;

    ReverbAudioProcessor& processorRef;
    ui::MainPanel mainPanel;
    juce::TooltipWindow tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbAudioProcessorEditor)
};
} // namespace reverbe
