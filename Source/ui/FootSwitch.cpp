#include "ui/FootSwitch.h"
#include "ui/Theme.h"

#include <cmath>

namespace reverbe::ui
{
FootSwitch::FootSwitch()
    : juce::Button ("Activate / Bypass")
{
    setClickingTogglesState (true);
    setTriggeredOnMouseDown (false);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setName ("Activate");
    setTitle ("Activate / Bypass footswitch");
    setDescription ("Toggles the reverb effect. The red lamp shows when the effect is active.");
    setTooltip ("Activate / Bypass\nClick to toggle the effect. The lamp glows when active.");
}

void FootSwitch::paintButton (juce::Graphics& g,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto s = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 164.0f;
    const auto pressOffset = shouldDrawButtonAsDown ? 1.6f * s : 0.0f;

    // ------------------------------------------------------------------
    // Soft floor shadow
    // ------------------------------------------------------------------
    {
        juce::Path shadow;
        shadow.addEllipse (centre.x - 63.0f * s, centre.y - 53.0f * s,
                           126.0f * s, 118.0f * s);
        juce::DropShadow (juce::Colour (0xa0000000), 12, { 0, 3 }).drawForPath (g, shadow);
    }

    // ------------------------------------------------------------------
    // Hex nut
    // ------------------------------------------------------------------
    const auto hexCentre = centre.translated (0.0f, 1.0f * s + pressOffset);
    const auto hexRadius = 67.0f * s;

    juce::Path hexagon;
    juce::Path facetLines;

    for (int i = 0; i < 6; ++i)
    {
        const auto angle = juce::degreesToRadians (30.0f + 60.0f * static_cast<float> (i));
        const juce::Point<float> point (hexCentre.x + std::cos (angle) * hexRadius,
                                        hexCentre.y + std::sin (angle) * hexRadius);

        if (i == 0)
            hexagon.startNewSubPath (point);
        else
            hexagon.lineTo (point);

        facetLines.startNewSubPath (hexCentre);
        facetLines.lineTo (point);
    }

    hexagon.closeSubPath();

    {
        juce::ColourGradient nut (juce::Colour (0xfffffdf8),
                                  hexCentre.x - hexRadius * 0.42f, hexCentre.y - hexRadius * 0.86f,
                                  juce::Colour (0xff716e67),
                                  hexCentre.x + hexRadius * 0.55f, hexCentre.y + hexRadius * 0.92f,
                                  false);
        nut.addColour (0.28, juce::Colour (0xffdedad0));
        nut.addColour (0.58, juce::Colour (0xffb2aea4));
        nut.addColour (0.82, juce::Colour (0xff8b877f));
        g.setGradientFill (nut);
        g.fillPath (hexagon);
    }

    // Facet creases and machined edges.
    g.setColour (juce::Colours::black.withAlpha (0.13f));
    g.strokePath (facetLines, juce::PathStrokeType (1.4f * s));

    g.setColour (juce::Colour (0xff4d4a44).withAlpha (0.95f));
    g.strokePath (hexagon, juce::PathStrokeType (2.6f * s,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

    g.setColour (juce::Colours::white.withAlpha (0.50f));
    g.strokePath (hexagon, juce::PathStrokeType (1.1f * s,
                                                 juce::PathStrokeType::mitered,
                                                 juce::PathStrokeType::butt));

    // ------------------------------------------------------------------
    // Round washer
    // ------------------------------------------------------------------
    const auto washerCentre = hexCentre.translated (0.0f, -1.0f * s);
    const auto washerRadius = 55.0f * s;

    {
        juce::Path washerShadow;
        washerShadow.addEllipse (washerCentre.x - washerRadius * 1.02f,
                                 washerCentre.y - washerRadius * 0.96f + 3.0f * s,
                                 washerRadius * 2.04f, washerRadius * 2.04f);
        g.setColour (juce::Colour (0x6a000000));
        g.fillPath (washerShadow);
    }

    {
        juce::ColourGradient washer (juce::Colour (0xfffffdf8),
                                     washerCentre.x - washerRadius * 0.42f,
                                     washerCentre.y - washerRadius * 0.52f,
                                     juce::Colour (0xff615e58),
                                     washerCentre.x + washerRadius * 0.55f,
                                     washerCentre.y + washerRadius * 0.62f,
                                     true);
        washer.addColour (0.32, juce::Colour (0xffe1ddd3));
        washer.addColour (0.57, juce::Colour (0xffa29f95));
        washer.addColour (0.82, juce::Colour (0xff7e7b74));
        g.setGradientFill (washer);
        g.fillEllipse (washerCentre.x - washerRadius, washerCentre.y - washerRadius,
                       washerRadius * 2.0f, washerRadius * 2.0f);
    }

    g.setColour (juce::Colour (0xff4f4c46));
    g.drawEllipse (washerCentre.x - washerRadius, washerCentre.y - washerRadius,
                   washerRadius * 2.0f, washerRadius * 2.0f, 2.2f * s);

    // Bright ring and dark inner shadow.
    g.setColour (juce::Colours::white.withAlpha (0.58f));
    g.drawEllipse (washerCentre.x - washerRadius + 4.0f * s,
                   washerCentre.y - washerRadius + 4.0f * s,
                   (washerRadius - 4.0f * s) * 2.0f,
                   (washerRadius - 4.0f * s) * 2.0f, 1.2f * s);
    g.setColour (juce::Colours::black.withAlpha (0.50f));
    g.drawEllipse (washerCentre.x - 43.5f * s, washerCentre.y - 43.5f * s,
                   87.0f * s, 87.0f * s, 2.6f * s);

    // ------------------------------------------------------------------
    // Actuator cap
    // ------------------------------------------------------------------
    const auto capCentre = washerCentre.translated (0.0f, pressOffset);
    const auto capRadius = 38.0f * s;

    {
        juce::ColourGradient bushing (juce::Colour (0xffd7d3ca),
                                      capCentre.x - capRadius * 0.5f, capCentre.y - capRadius,
                                      juce::Colour (0xff393834),
                                      capCentre.x + capRadius * 0.5f, capCentre.y + capRadius,
                                      true);
        bushing.addColour (0.40, juce::Colour (0xffa19d94));
        bushing.addColour (0.72, juce::Colour (0xff5a5752));
        g.setGradientFill (bushing);
        g.fillEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                       capRadius * 2.0f, capRadius * 2.0f);
    }

    g.setColour (juce::Colour (0xff2c2b28));
    g.drawEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                   capRadius * 2.0f, capRadius * 2.0f, 1.8f * s);

    const auto domeRadius = 31.5f * s;

    {
        juce::ColourGradient dome (juce::Colour (0xfffffff9),
                                   capCentre.x - domeRadius * 0.42f, capCentre.y - domeRadius * 0.50f,
                                   juce::Colour (0xff89867e),
                                   capCentre.x + domeRadius * 0.52f, capCentre.y + domeRadius * 0.58f,
                                   true);
        dome.addColour (0.30, juce::Colour (0xffebe7de));
        dome.addColour (0.55, juce::Colour (0xffb9b5ab));
        dome.addColour (0.80, juce::Colour (0xff969289));
        g.setGradientFill (dome);
        g.fillEllipse (capCentre.x - domeRadius, capCentre.y - domeRadius,
                       domeRadius * 2.0f, domeRadius * 2.0f);
    }

    // Concentric machining rings on the cap.
    for (int i = 1; i <= 3; ++i)
    {
        const auto ringRadius = domeRadius * (0.28f + 0.19f * static_cast<float> (i));
        g.setColour (juce::Colours::black.withAlpha (0.13f));
        g.drawEllipse (capCentre.x - ringRadius, capCentre.y - ringRadius,
                       ringRadius * 2.0f, ringRadius * 2.0f, 1.0f * s);
        g.setColour (juce::Colours::white.withAlpha (0.34f));
        g.drawEllipse (capCentre.x - ringRadius + 1.1f * s, capCentre.y - ringRadius + 1.1f * s,
                       (ringRadius - 1.1f * s) * 2.0f, (ringRadius - 1.1f * s) * 2.0f, 0.8f * s);
    }

    // Curved highlight across the dome.
    {
        juce::Path highlight;
        highlight.addCentredArc (capCentre.x, capCentre.y,
                                 domeRadius * 0.72f, domeRadius * 0.72f, 0.0f,
                                 -2.78f, -1.92f, true);
        g.setColour (juce::Colours::white.withAlpha (0.80f));
        g.strokePath (highlight, juce::PathStrokeType (3.2f * s,
                                                       juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
    }

    // Hover / focus ring around the washer.
    if (shouldDrawButtonAsHighlighted || hasKeyboardFocus (false))
    {
        g.setColour (palette::accent.withAlpha (shouldDrawButtonAsHighlighted ? 0.88f : 0.65f));
        g.drawEllipse (washerCentre.x - 61.0f * s, washerCentre.y - 61.0f * s,
                       122.0f * s, 122.0f * s, 2.4f * s);
    }
}
} // namespace reverbe::ui
