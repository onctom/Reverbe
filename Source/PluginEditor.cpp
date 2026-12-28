#include "PluginEditor.h"

namespace reverbe
{
ReverbAudioProcessorEditor::ReverbAudioProcessorEditor (ReverbAudioProcessor& processorToControl)
    : AudioProcessorEditor (&processorToControl),
      processorRef (processorToControl),
      mainPanel (processorToControl),
      tooltipWindow (this, 650)
{
    setOpaque (true);
    setWantsKeyboardFocus (false);

    addAndMakeVisible (mainPanel);

    setResizable (true, true);
    setResizeLimits (minimumWidth, minimumHeight, maximumWidth, maximumHeight);

    if (auto* boundsConstrainer = getConstrainer())
        boundsConstrainer->setFixedAspectRatio (static_cast<double> (ui::layout::designWidth)
                                                / static_cast<double> (ui::layout::designHeight));

    // Reduced default size: the artwork still scales cleanly if the host or
    // the user enlarges the window later.
    setSize (preferredWidth, preferredHeight);
}

ReverbAudioProcessorEditor::~ReverbAudioProcessorEditor() = default;

void ReverbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff030506));
}

void ReverbAudioProcessorEditor::resized()
{
    const auto width  = static_cast<float> (getWidth());
    const auto height = static_cast<float> (getHeight());

    const auto scale = juce::jmin (width / static_cast<float> (ui::layout::designWidth),
                                   height / static_cast<float> (ui::layout::designHeight));
    const auto offsetX = (width - static_cast<float> (ui::layout::designWidth) * scale) * 0.5f;
    const auto offsetY = (height - static_cast<float> (ui::layout::designHeight) * scale) * 0.5f;

    mainPanel.setBounds (0, 0, ui::layout::designWidth, ui::layout::designHeight);
    mainPanel.setTransform (juce::AffineTransform::scale (scale).translated (offsetX, offsetY));
}
} // namespace reverbe
