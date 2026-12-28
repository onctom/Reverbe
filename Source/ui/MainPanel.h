#pragma once

#include "PluginProcessor.h"
#include "ui/FootSwitch.h"
#include "ui/ModeSwitch.h"
#include "ui/ReverbKnob.h"
#include "ui/StatusLed.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace reverbe::ui
{
//==============================================================================
/** The complete 720 x 1040 pedal face, painted in high-resolution vectors. */
class MainPanel : public juce::Component,
                  private juce::Timer
{
public:
    explicit MainPanel (ReverbAudioProcessor& processorToControl);
    ~MainPanel() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    void paintBackdrop (juce::Graphics& g) const;
    void paintJacks (juce::Graphics& g) const;
    void paintEnclosure (juce::Graphics& g) const;
    void paintCyanBorder (juce::Graphics& g) const;
    void paintTopMark (juce::Graphics& g) const;
    void paintOrbit (juce::Graphics& g) const;
    void paintTitle (juce::Graphics& g) const;
    void paintSubtitle (juce::Graphics& g) const;
    void paintLegends (juce::Graphics& g) const;
    void paintLogo (juce::Graphics& g) const;

    ReverbAudioProcessor& processor;

    ReverbKnob amountKnob;
    ModeSwitch modeSwitch;
    FootSwitch footSwitch;
    StatusLed statusLed;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amountAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    std::atomic<float>* rawBypass = nullptr;
    bool lampStateKnown = false;
    bool lastBypassState = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};
} // namespace reverbe::ui
