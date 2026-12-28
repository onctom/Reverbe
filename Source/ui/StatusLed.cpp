#include "ui/StatusLed.h"
#include "ui/Theme.h"

namespace reverbe::ui
{
StatusLed::StatusLed()
{
    setInterceptsMouseClicks (false, false);
    setOpaque (false);
    setName ("Status lamp");
    setDescription ("Glows red when the reverb is active, dark when bypassed");
}

void StatusLed::setActive (bool shouldBeActive)
{
    if (active == shouldBeActive)
        return;

    active = shouldBeActive;
    repaint();
}

void StatusLed::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto s = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 84.0f;

    // ------------------------------------------------------------------
    // Halo spilling onto the powder-coated panel
    // ------------------------------------------------------------------
    if (active)
    {
        const auto glowRadius = 41.0f * s;
        juce::ColourGradient glow (juce::Colour (0x80ff321a), centre.x, centre.y,
                                   juce::Colour (0x00ff321a), centre.x, centre.y + glowRadius, true);
        glow.addColour (0.35, juce::Colour (0x48ff321a));
        glow.addColour (0.70, juce::Colour (0x16ff321a));
        g.setGradientFill (glow);
        g.fillEllipse (centre.x - glowRadius, centre.y - glowRadius,
                       glowRadius * 2.0f, glowRadius * 2.0f);
    }
    else
    {
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.fillEllipse (centre.x - 26.0f * s, centre.y - 22.0f * s + 3.0f * s,
                       52.0f * s, 48.0f * s);
    }

    // ------------------------------------------------------------------
    // Chrome bezel
    // ------------------------------------------------------------------
    const auto bezelRadius = 21.5f * s;

    {
        juce::Path shadow;
        shadow.addEllipse (centre.x - bezelRadius + 0.8f * s, centre.y - bezelRadius + 3.0f * s,
                           bezelRadius * 2.0f, bezelRadius * 2.0f);
        juce::DropShadow (juce::Colour (0x98000000), 6, { 0, 2 }).drawForPath (g, shadow);
    }

    {
        juce::ColourGradient bezel (juce::Colour (0xfffffdf8),
                                    centre.x - bezelRadius * 0.40f, centre.y - bezelRadius * 0.52f,
                                    juce::Colour (0xff5b5852),
                                    centre.x + bezelRadius * 0.50f, centre.y + bezelRadius * 0.62f,
                                    true);
        bezel.addColour (0.28, juce::Colour (0xffdfdbd1));
        bezel.addColour (0.56, juce::Colour (0xffa29e95));
        bezel.addColour (0.82, juce::Colour (0xff7b7871));
        g.setGradientFill (bezel);
        g.fillEllipse (centre.x - bezelRadius, centre.y - bezelRadius,
                       bezelRadius * 2.0f, bezelRadius * 2.0f);
    }

    g.setColour (juce::Colour (0xff4e4b45));
    g.drawEllipse (centre.x - bezelRadius, centre.y - bezelRadius,
                   bezelRadius * 2.0f, bezelRadius * 2.0f, 1.5f * s);

    // Recessed dark seat around the lens.
    const auto seatRadius = 17.2f * s;
    g.setColour (juce::Colour (0xff242321));
    g.fillEllipse (centre.x - seatRadius, centre.y - seatRadius, seatRadius * 2.0f, seatRadius * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (0.42f));
    g.drawEllipse (centre.x - bezelRadius + 2.6f * s, centre.y - bezelRadius + 2.6f * s,
                   (bezelRadius - 2.6f * s) * 2.0f, (bezelRadius - 2.6f * s) * 2.0f, 1.0f * s);

    // ------------------------------------------------------------------
    // Red jewel lens
    // ------------------------------------------------------------------
    const auto lensRadius = 14.6f * s;

    if (active)
    {
        juce::ColourGradient lens (juce::Colour (0xfffff4e8),
                                   centre.x - lensRadius * 0.34f, centre.y - lensRadius * 0.42f,
                                   juce::Colour (0xff8f0700),
                                   centre.x + lensRadius * 0.46f, centre.y + lensRadius * 0.62f,
                                   true);
        lens.addColour (0.18, juce::Colour (0xffffa68e));
        lens.addColour (0.42, juce::Colour (0xffff3a1e));
        lens.addColour (0.72, juce::Colour (0xffdb1607));
        lens.addColour (0.90, juce::Colour (0xff650400));
        g.setGradientFill (lens);
        g.fillEllipse (centre.x - lensRadius, centre.y - lensRadius, lensRadius * 2.0f, lensRadius * 2.0f);

        // Hot centre.
        juce::ColourGradient hot (juce::Colour (0xc0ffd8c8), centre.x - 1.0f * s, centre.y - 1.0f * s,
                                  juce::Colour (0x00ffd8c8), centre.x, centre.y + lensRadius * 0.9f, true);
        g.setGradientFill (hot);
        g.fillEllipse (centre.x - lensRadius * 0.72f, centre.y - lensRadius * 0.72f,
                       lensRadius * 1.44f, lensRadius * 1.44f);
    }
    else
    {
        juce::ColourGradient lens (juce::Colour (0xff79271c),
                                   centre.x - lensRadius * 0.34f, centre.y - lensRadius * 0.42f,
                                   juce::Colour (0xff210504),
                                   centre.x + lensRadius * 0.46f, centre.y + lensRadius * 0.62f,
                                   true);
        lens.addColour (0.35, juce::Colour (0xff4c130e));
        lens.addColour (0.72, juce::Colour (0xff300907));
        g.setGradientFill (lens);
        g.fillEllipse (centre.x - lensRadius, centre.y - lensRadius, lensRadius * 2.0f, lensRadius * 2.0f);
    }

    // Dark rim around the lens and glossy reflection.
    g.setColour (juce::Colours::black.withAlpha (0.66f));
    g.drawEllipse (centre.x - lensRadius, centre.y - lensRadius,
                   lensRadius * 2.0f, lensRadius * 2.0f, 1.5f * s);

    g.setColour (juce::Colours::white.withAlpha (active ? 0.72f : 0.28f));
    g.fillEllipse (centre.x - lensRadius * 0.56f, centre.y - lensRadius * 0.66f,
                   lensRadius * 0.58f, lensRadius * 0.30f);

    // A thin bright arc on the lower-right rim adds the glassy thickness.
    {
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y,
                           lensRadius - 1.6f * s, lensRadius - 1.6f * s, 0.0f,
                           0.55f, 1.75f, true);
        g.setColour ((active ? palette::accentLight : juce::Colours::white).withAlpha (active ? 0.72f : 0.16f));
        g.strokePath (arc, juce::PathStrokeType (1.2f * s,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }
}
} // namespace reverbe::ui
