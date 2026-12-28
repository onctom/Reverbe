#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace reverbe::ui
{
//==============================================================================
/** Three-position Spring / Hall / Plate selector styled as a chrome slider switch. */
class ModeSwitch : public juce::Component,
                   public juce::SettableTooltipClient
{
public:
    ModeSwitch();
    ~ModeSwitch() override;

    /** Binds the switch to the host-exposed mode parameter. */
    void attachToParameter (juce::RangedAudioParameter& parameter);

    int getSelectedMode() const noexcept { return selectedMode; }

    juce::String getTooltip() override;
    void paint (juce::Graphics& g) override;

    void mouseMove (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;
    void mouseWheelMove (const juce::MouseEvent& event,
                         const juce::MouseWheelDetails& wheel) override;
    bool keyPressed (const juce::KeyPress& key) override;
    void focusGained (FocusChangeType cause) override;
    void focusLost (FocusChangeType cause) override;

private:
    int modeForY (float y) const noexcept;
    float yForMode (int mode) const noexcept;
    void applyMode (int newMode);
    void paintLabel (juce::Graphics& g, int mode, juce::Rectangle<float> area,
                     juce::Justification justification);

    std::unique_ptr<juce::ParameterAttachment> attachment;
    int selectedMode = 1;
    int hoveredMode = -1;
    bool pressed = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModeSwitch)
};
} // namespace reverbe::ui
