#include "ui/ReverbKnob.h"
#include "ui/Theme.h"

#include <cmath>

namespace reverbe::ui
{
namespace
{
constexpr float kDesignSize = 236.0f;
constexpr float kMinAngleDegrees = -135.0f;
constexpr float kSweepDegrees = 270.0f;
} // namespace

ReverbKnob::ReverbKnob (const juce::String& displayName)
    : name (displayName)
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                         juce::MathConstants<float>::pi * 2.75f,
                         true);
    setMouseDragSensitivity (250);
    setVelocityBasedMode (false);
    setScrollWheelEnabled (true);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    setName (displayName);
    setTitle (displayName);
    setDescription (displayName + " rotary control");
}

float ReverbKnob::knobAngle() noexcept
{
    const auto proportion = static_cast<float> (valueToProportionOfLength (getValue()));
    return juce::jmap (juce::jlimit (0.0f, 1.0f, proportion), -0.75f, 0.75f)
           * juce::MathConstants<float>::pi;
}

juce::String ReverbKnob::getTooltip()
{
    return name + ": " + getTextFromValue (getValue());
}

void ReverbKnob::mouseEnter (const juce::MouseEvent& event)
{
    juce::Slider::mouseEnter (event);
    hovered = true;
    repaint();
}

void ReverbKnob::mouseExit (const juce::MouseEvent& event)
{
    juce::Slider::mouseExit (event);
    hovered = false;
    repaint();
}

void ReverbKnob::focusGained (FocusChangeType cause)
{
    juce::Slider::focusGained (cause);
    repaint();
}

void ReverbKnob::focusLost (FocusChangeType cause)
{
    juce::Slider::focusLost (cause);
    repaint();
}

void ReverbKnob::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto s = juce::jmin (bounds.getWidth(), bounds.getHeight()) / kDesignSize;
    const auto angle = knobAngle();
    const auto proportion = juce::jlimit (0.0f, 1.0f,
                                          static_cast<float> (valueToProportionOfLength (getValue())));
    const auto highlighted = hovered || isMouseOverOrDragging() || hasKeyboardFocus (false);

    // ------------------------------------------------------------------
    // Engraved scale ring around the knob
    // ------------------------------------------------------------------
    {
        constexpr int numTicks = 11;
        const auto tickRadius = 104.0f * s;

        for (int i = 0; i < numTicks; ++i)
        {
            const auto tickProportion = static_cast<float> (i) / static_cast<float> (numTicks - 1);
            const auto tickAngle = juce::degreesToRadians (kMinAngleDegrees + kSweepDegrees * tickProportion);
            const auto dirX = std::sin (tickAngle);
            const auto dirY = -std::cos (tickAngle);
            const auto inner = tickRadius - (i % 5 == 0 ? 10.0f : 6.0f) * s;
            const auto outer = tickRadius;
            const auto active = tickProportion <= proportion + 0.002f;

            g.setColour ((active ? palette::accentDark : palette::ink).withAlpha (active ? 0.88f : 0.36f));
            g.drawLine (centre.x + dirX * inner, centre.y + dirY * inner,
                        centre.x + dirX * outer, centre.y + dirY * outer,
                        (i % 5 == 0 ? 2.1f : 1.4f) * s);
        }
    }

    const auto skirtRadius = 76.0f * s;
    const auto capRadius = 60.0f * s;

    // ------------------------------------------------------------------
    // Contact shadow under the knob
    // ------------------------------------------------------------------
    {
        juce::Path shadow;
        shadow.addEllipse (centre.x - skirtRadius * 0.94f + 2.0f * s,
                           centre.y - skirtRadius * 0.90f + 9.0f * s,
                           skirtRadius * 1.92f,
                           skirtRadius * 1.92f);
        juce::DropShadow (juce::Colour (0xa8000000), 14, { 0, 2 }).drawForPath (g, shadow);
    }

    // ------------------------------------------------------------------
    // Fluted skirt
    // ------------------------------------------------------------------
    const auto skirtCentre = centre.translated (0.0f, 2.5f * s);

    {
        juce::ColourGradient skirt (juce::Colour (0xff56595d),
                                    skirtCentre.x - skirtRadius * 0.48f,
                                    skirtCentre.y - skirtRadius * 0.58f,
                                    juce::Colour (0xff050506),
                                    skirtCentre.x + skirtRadius * 0.86f,
                                    skirtCentre.y + skirtRadius * 0.92f,
                                    true);
        skirt.addColour (0.36, juce::Colour (0xff2d2f32));
        skirt.addColour (0.72, juce::Colour (0xff121315));
        g.setGradientFill (skirt);
        g.fillEllipse (skirtCentre.x - skirtRadius, skirtCentre.y - skirtRadius,
                       skirtRadius * 2.0f, skirtRadius * 2.0f);
    }

    {
        constexpr int numRidges = 88;

        for (int i = 0; i < numRidges; ++i)
        {
            const auto ridgeAngle = juce::MathConstants<float>::twoPi * static_cast<float> (i)
                                        / static_cast<float> (numRidges)
                                    + angle * 0.45f;
            const auto dirX = std::sin (ridgeAngle);
            const auto dirY = -std::cos (ridgeAngle);
            const auto lightFromTopLeft = 0.58f - 0.42f * dirX - 0.16f * dirY;
            const auto inner = skirtRadius * 0.86f;
            const auto outer = skirtRadius * 0.994f;

            g.setColour ((i % 2 == 0)
                             ? juce::Colours::white.withAlpha (0.115f * juce::jlimit (0.0f, 1.0f, lightFromTopLeft))
                             : juce::Colours::black.withAlpha (0.46f));
            g.drawLine (skirtCentre.x + dirX * inner, skirtCentre.y + dirY * inner,
                        skirtCentre.x + dirX * outer, skirtCentre.y + dirY * outer,
                        1.1f * s);
        }

        juce::Path rimLight;
        rimLight.addCentredArc (skirtCentre.x, skirtCentre.y,
                                skirtRadius - 1.2f * s, skirtRadius - 1.2f * s, 0.0f,
                                -2.66f, -1.16f, true);
        g.setColour (juce::Colours::white.withAlpha (0.30f));
        g.strokePath (rimLight, juce::PathStrokeType (1.7f * s,
                                                      juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));

        juce::Path lowerShade;
        lowerShade.addCentredArc (skirtCentre.x, skirtCentre.y,
                                  skirtRadius - 1.4f * s, skirtRadius - 1.4f * s, 0.0f,
                                  0.72f, 2.46f, true);
        g.setColour (juce::Colours::black.withAlpha (0.70f));
        g.strokePath (lowerShade, juce::PathStrokeType (2.2f * s,
                                                        juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
    }

    // ------------------------------------------------------------------
    // Raised top cap
    // ------------------------------------------------------------------
    const auto capCentre = centre.translated (0.0f, -4.5f * s);

    {
        juce::Path capShadow;
        capShadow.addEllipse (capCentre.x - capRadius * 1.03f,
                              capCentre.y - capRadius * 0.96f + 6.0f * s,
                              capRadius * 2.06f,
                              capRadius * 2.06f);
        g.setColour (juce::Colour (0x86000000));
        g.fillPath (capShadow);
    }

    {
        juce::ColourGradient cap (juce::Colour (0xff64676c),
                                  capCentre.x - capRadius * 0.38f,
                                  capCentre.y - capRadius * 0.48f,
                                  juce::Colour (0xff050506),
                                  capCentre.x + capRadius * 0.56f,
                                  capCentre.y + capRadius * 0.64f,
                                  true);
        cap.addColour (0.20, juce::Colour (0xff3e4145));
        cap.addColour (0.50, juce::Colour (0xff1c1e21));
        cap.addColour (0.82, juce::Colour (0xff0b0c0e));
        g.setGradientFill (cap);
        g.fillEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                       capRadius * 2.0f, capRadius * 2.0f);
    }

    // Lathe-turned grooves.
    for (int i = 1; i <= 5; ++i)
    {
        const auto radius = capRadius * (0.24f + 0.13f * static_cast<float> (i));
        g.setColour (juce::Colours::black.withAlpha (0.19f));
        g.drawEllipse (capCentre.x - radius, capCentre.y - radius, radius * 2.0f, radius * 2.0f, 1.0f * s);
        g.setColour (juce::Colours::white.withAlpha (0.035f));
        g.drawEllipse (capCentre.x - radius + 1.0f * s, capCentre.y - radius + 1.0f * s,
                       (radius - 1.0f * s) * 2.0f, (radius - 1.0f * s) * 2.0f, 0.8f * s);
    }

    // Specular sheen on the upper-left shoulder.
    {
        juce::Path sheen;
        sheen.addCentredArc (capCentre.x, capCentre.y,
                             capRadius * 0.82f, capRadius * 0.82f, 0.0f,
                             -2.84f, -1.88f, true);
        g.setColour (juce::Colours::white.withAlpha (0.36f));
        g.strokePath (sheen, juce::PathStrokeType (3.0f * s,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // Cap bevels.
    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.drawEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                   capRadius * 2.0f, capRadius * 2.0f, 1.4f * s);
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawEllipse (capCentre.x - capRadius + 1.6f * s, capCentre.y - capRadius + 1.6f * s,
                   (capRadius - 1.6f * s) * 2.0f, (capRadius - 1.6f * s) * 2.0f, 1.0f * s);

    // ------------------------------------------------------------------
    // Pointer
    // ------------------------------------------------------------------
    {
        const auto inner = capRadius * 0.17f;
        const auto outer = highlighted ? capRadius * 0.87f : capRadius * 0.83f;
        const auto dirX = std::sin (angle);
        const auto dirY = -std::cos (angle);

        const juce::Point<float> from (capCentre.x + dirX * inner, capCentre.y + dirY * inner);
        const juce::Point<float> to   (capCentre.x + dirX * outer, capCentre.y + dirY * outer);

        g.setColour (juce::Colour (0xc0000000));
        g.drawLine ({ from.translated (1.3f * s, 2.2f * s), to.translated (1.3f * s, 2.2f * s) },
                    5.8f * s);

        g.setColour (palette::pointer.withAlpha (0.28f));
        g.drawLine ({ from, to }, 6.4f * s);

        g.setColour (highlighted ? juce::Colour (0xfffffbf1) : palette::pointer);
        g.drawLine ({ from, to }, 3.8f * s);
    }

    // Hover / keyboard focus halo.
    if (highlighted)
    {
        const auto haloRadius = skirtRadius + 9.0f * s;
        juce::Path halo;
        halo.addCentredArc (centre.x, centre.y, haloRadius, haloRadius, 0.0f,
                            1.05f, 5.24f, true);
        g.setColour (palette::accent.withAlpha (0.68f));
        g.strokePath (halo, juce::PathStrokeType (2.2f * s,
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }
}
} // namespace reverbe::ui
