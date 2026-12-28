#include "ui/ModeSwitch.h"
#include "Parameters.h"
#include "ui/Theme.h"

#include <cmath>

namespace reverbe::ui
{
namespace
{
constexpr float kSlotCentreX = 62.0f;
constexpr float kSlotTop      = 32.0f;
constexpr float kSlotBottom   = 166.0f;
constexpr float kTopModeY     = 51.0f;
constexpr float kMiddleModeY  = 99.0f;
constexpr float kBottomModeY  = 147.0f;

const std::array<juce::Rectangle<float>, reverbe::Params::numModes>& labelBounds()
{
    static const std::array<juce::Rectangle<float>, reverbe::Params::numModes> bounds
    {
        juce::Rectangle<float> { 2.0f, 0.0f, 120.0f, 25.0f },   // SPRING
        juce::Rectangle<float> { 88.0f, 86.0f, 136.0f, 27.0f }, // HALL
        juce::Rectangle<float> { 2.0f, 179.0f, 120.0f, 25.0f }  // PLATE
    };
    return bounds;
}
} // namespace

ModeSwitch::ModeSwitch()
{
    setOpaque (false);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setName ("Mode");
    setTitle ("Reverb type");
    setDescription ("Spring, Hall or Plate reverb selector");
    setTooltip ("Mode");
}

ModeSwitch::~ModeSwitch() = default;

void ModeSwitch::attachToParameter (juce::RangedAudioParameter& parameter)
{
    attachment = std::make_unique<juce::ParameterAttachment> (
        parameter,
        [this] (float newValue)
        {
            // ParameterAttachment reports the denormalised choice value, i.e. the
            // mode index itself (0, 1 or 2).
            const auto newMode = Params::clampMode (juce::roundToInt (newValue));

            if (newMode != selectedMode)
            {
                selectedMode = newMode;
                repaint();
            }
        });

    attachment->sendInitialUpdate();
}

juce::String ModeSwitch::getTooltip()
{
    const auto index = static_cast<size_t> (Params::clampMode (selectedMode));
    return "Mode: " + Params::formatMode (selectedMode) + "\n"
           + Params::modeDescriptions[index]
           + "\nClick, drag, or use the mouse wheel.";
}

float ModeSwitch::yForMode (int mode) const noexcept
{
    switch (Params::clampMode (mode))
    {
        case 0:  return kTopModeY;
        case 2:  return kBottomModeY;
        case 1:
        default: return kMiddleModeY;
    }
}

int ModeSwitch::modeForY (float y) const noexcept
{
    // Split the slot into three generous, equal-height targets.
    if (y < 70.0f)
        return 0;

    if (y < 122.0f)
        return 1;

    return 2;
}

void ModeSwitch::applyMode (int newMode)
{
    newMode = Params::clampMode (newMode);

    if (newMode == selectedMode)
        return;

    if (attachment != nullptr)
        attachment->setValueAsCompleteGesture (static_cast<float> (newMode));
    else
    {
        selectedMode = newMode;
        repaint();
    }
}

void ModeSwitch::mouseMove (const juce::MouseEvent& event)
{
    if (event.x >= 20 && event.x <= 212 && event.y >= 24 && event.y <= 174)
    {
        const auto newHover = modeForY (event.position.y);

        if (newHover != hoveredMode)
        {
            hoveredMode = newHover;
            repaint();
        }
    }
    else if (hoveredMode != -1)
    {
        hoveredMode = -1;
        repaint();
    }
}

void ModeSwitch::mouseExit (const juce::MouseEvent&)
{
    if (hoveredMode != -1)
    {
        hoveredMode = -1;
        repaint();
    }
}

void ModeSwitch::mouseDown (const juce::MouseEvent& event)
{
    pressed = true;
    hoveredMode = modeForY (event.position.y);
    repaint();
}

void ModeSwitch::mouseUp (const juce::MouseEvent& event)
{
    pressed = false;
    applyMode (modeForY (event.position.y));
    repaint();
}

void ModeSwitch::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (std::abs (wheel.deltaY) < 0.001f)
        return;

    applyMode (selectedMode + (wheel.deltaY > 0.0f ? -1 : 1));
}

bool ModeSwitch::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::upKey || key == juce::KeyPress::leftKey)
    {
        applyMode (selectedMode - 1);
        return true;
    }

    if (key == juce::KeyPress::downKey || key == juce::KeyPress::rightKey)
    {
        applyMode (selectedMode + 1);
        return true;
    }

    if (key == juce::KeyPress::spaceKey || key == juce::KeyPress::returnKey)
    {
        applyMode ((selectedMode + 1) % Params::numModes);
        return true;
    }

    return false;
}

void ModeSwitch::focusGained (FocusChangeType) { repaint(); }
void ModeSwitch::focusLost (FocusChangeType)   { repaint(); }

void ModeSwitch::paintLabel (juce::Graphics& g, int mode, juce::Rectangle<float> area,
                             juce::Justification justification)
{
    const auto selected = mode == selectedMode;
    const auto hovered = mode == hoveredMode && ! pressed;

    auto colour = selected ? palette::accentInk
                           : palette::ink.withAlpha (hovered ? 0.82f : 0.62f);

    drawPrintedText (g, Params::modeLabels[static_cast<size_t> (mode)],
                     area, 21.5f, colour, justification, 1.8f);

    // A short cyan underline matches the accent colour and highlights the active mode.
    if (selected)
    {
        const auto font = labelFont (21.5f, true, 0.0f);
        const auto text = juce::String (Params::modeLabels[static_cast<size_t> (mode)]);
        const auto glyphWidth = juce::GlyphArrangement::getStringWidth (font, text)
                                + 1.8f * static_cast<float> (juce::jmax (0, text.length() - 1));
        auto lineX = area.getX();

        if (justification.testFlags (juce::Justification::horizontallyCentred))
            lineX = area.getCentreX() - glyphWidth * 0.5f;
        else if (justification.testFlags (juce::Justification::right))
            lineX = area.getRight() - glyphWidth;

        g.setColour (palette::accent);
        g.fillRoundedRectangle (lineX, area.getBottom() - 1.5f, glyphWidth, 2.4f, 1.2f);
    }
}

void ModeSwitch::paint (juce::Graphics& g)
{
    // ------------------------------------------------------------------
    // Recessed switch slot
    // ------------------------------------------------------------------
    const juce::Rectangle<float> slot (kSlotCentreX - 18.0f, kSlotTop, 36.0f, kSlotBottom - kSlotTop);
    const auto slotRadius = slot.getWidth() * 0.5f;

    {
        juce::Path shadow;
        shadow.addRoundedRectangle (slot.translated (0.0f, 2.5f), slotRadius);
        juce::DropShadow (juce::Colour (0x50000000), 5, { 0, 1 }).drawForPath (g, shadow);
    }

    {
        juce::ColourGradient recess (juce::Colour (0xff020304), slot.getX(), slot.getY(),
                                     juce::Colour (0xff4b5458), slot.getX(), slot.getBottom(), false);
        recess.addColour (0.18, juce::Colour (0xff161b1e));
        recess.addColour (0.80, juce::Colour (0xff252c30));
        g.setGradientFill (recess);
        g.fillRoundedRectangle (slot, slotRadius);
    }

    // Outer rim and inner bevel.
    g.setColour (palette::panelShade.darker (0.18f));
    g.drawRoundedRectangle (slot.expanded (1.4f), slotRadius + 1.4f, 2.2f);
    g.setColour (palette::panelLight.withAlpha (0.75f));
    g.drawRoundedRectangle (slot.expanded (3.0f).withTrimmedTop (2.0f), slotRadius + 3.0f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.68f));
    g.drawRoundedRectangle (slot.reduced (0.8f), slotRadius - 0.8f, 2.0f);

    // Three small detent marks inside the slot.
    for (int mode = 0; mode < Params::numModes; ++mode)
    {
        const auto y = yForMode (mode);
        const auto active = mode == selectedMode;
        g.setColour ((active ? palette::accentBright : juce::Colours::white).withAlpha (active ? 0.72f : 0.20f));
        g.fillRoundedRectangle (kSlotCentreX - (active ? 11.0f : 7.0f), y + 16.0f,
                                active ? 22.0f : 14.0f, 1.6f, 0.8f);
    }

    // Hover hint behind the chrome bat.
    if (hoveredMode != -1)
    {
        const auto hoverY = yForMode (hoveredMode);
        g.setColour (palette::accent.withAlpha (pressed ? 0.26f : 0.16f));
        g.fillEllipse (kSlotCentreX - 22.0f, hoverY - 22.0f, 44.0f, 44.0f);
    }

    // ------------------------------------------------------------------
    // Chrome toggle bat
    // ------------------------------------------------------------------
    const auto batY = yForMode (selectedMode);
    const auto batRadius = 16.0f * (pressed ? 0.96f : 1.0f);

    {
        juce::Path batShadow;
        batShadow.addEllipse (kSlotCentreX - batRadius + 1.0f, batY - batRadius + 4.0f,
                              batRadius * 2.0f, batRadius * 2.0f);
        juce::DropShadow (juce::Colour (0xc0000000), 6, { 0, 2 }).drawForPath (g, batShadow);
    }

    {
        juce::ColourGradient chrome (juce::Colour (0xfffffdf7),
                                     kSlotCentreX - batRadius * 0.44f, batY - batRadius * 0.55f,
                                     juce::Colour (0xff3e3d39),
                                     kSlotCentreX + batRadius * 0.55f, batY + batRadius * 0.66f,
                                     true);
        chrome.addColour (0.26, juce::Colour (0xffe3e0d7));
        chrome.addColour (0.53, juce::Colour (0xffa09c93));
        chrome.addColour (0.78, juce::Colour (0xff62605b));
        g.setGradientFill (chrome);
        g.fillEllipse (kSlotCentreX - batRadius, batY - batRadius, batRadius * 2.0f, batRadius * 2.0f);
    }

    g.setColour (juce::Colour (0xff262522));
    g.drawEllipse (kSlotCentreX - batRadius, batY - batRadius, batRadius * 2.0f, batRadius * 2.0f, 1.7f);

    // Specular highlight on the bat.
    g.setColour (juce::Colours::white.withAlpha (0.68f));
    g.fillEllipse (kSlotCentreX - batRadius * 0.52f, batY - batRadius * 0.62f,
                   batRadius * 0.54f, batRadius * 0.30f);
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.drawEllipse (kSlotCentreX - batRadius * 0.66f, batY - batRadius * 0.68f,
                   batRadius * 1.34f, batRadius * 1.34f, 1.0f);

    // ------------------------------------------------------------------
    // Mode legends
    // ------------------------------------------------------------------
    paintLabel (g, 0, labelBounds()[0], juce::Justification::centred);
    paintLabel (g, 1, labelBounds()[1], juce::Justification::centredLeft);
    paintLabel (g, 2, labelBounds()[2], juce::Justification::centred);

    // Keyboard focus ring.
    if (hasKeyboardFocus (false))
    {
        g.setColour (palette::accent.withAlpha (0.80f));
        g.drawRoundedRectangle (juce::Rectangle<float> (22.0f, 22.0f, 196.0f, 154.0f), 26.0f, 2.0f);
    }
}
} // namespace reverbe::ui
