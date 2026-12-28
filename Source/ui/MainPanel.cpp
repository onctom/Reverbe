#include "ui/MainPanel.h"
#include "Parameters.h"
#include "ui/Theme.h"

#include <cmath>

namespace reverbe::ui
{
namespace
{
constexpr float kPi = juce::MathConstants<float>::pi;

void drawJack (juce::Graphics& g, bool isLeft, float centreY)
{
    const auto barrel = isLeft ? juce::Rectangle<float> (60.0f, centreY - 21.0f, 42.0f, 42.0f)
                               : juce::Rectangle<float> (618.0f, centreY - 21.0f, 42.0f, 42.0f);
    const auto cap = isLeft ? juce::Rectangle<float> (53.0f, centreY - 21.0f, 18.0f, 42.0f)
                            : juce::Rectangle<float> (649.0f, centreY - 21.0f, 18.0f, 42.0f);

    // Shadow on the backdrop.
    {
        juce::Path shadow;
        shadow.addRoundedRectangle (barrel.translated (0.0f, 8.0f), 15.0f);
        juce::DropShadow (juce::Colour (0x8c000000), 10, { 0, 3 }).drawForPath (g, shadow);
    }

    // Cylindrical barrel with a bright upper flank and a dark underside.
    {
        juce::Path barrelPath;
        barrelPath.addRoundedRectangle (barrel, 15.0f);

        juce::ColourGradient steel (palette::chromeLight, 0.0f, barrel.getY(),
                                    palette::chromeDeep, 0.0f, barrel.getBottom(), false);
        steel.addColour (0.16, juce::Colour (0xffe5e1d8));
        steel.addColour (0.38, juce::Colour (0xffaaa69d));
        steel.addColour (0.62, juce::Colour (0xff595650));
        steel.addColour (0.82, juce::Colour (0xff373531));
        steel.addColour (0.95, juce::Colour (0xff837f77));
        g.setGradientFill (steel);
        g.fillPath (barrelPath);
        g.setColour (juce::Colour (0xff272623));
        g.strokePath (barrelPath, juce::PathStrokeType (1.8f));

        // Machined highlight near the top edge.
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawHorizontalLine (static_cast<int> (barrel.getY() + 5.0f),
                              barrel.getX() + 12.0f, barrel.getRight() - 6.0f);
    }

    // End cap seen slightly from the front.
    {
        juce::Path capPath;
        capPath.addEllipse (cap);

        juce::ColourGradient endGradient (juce::Colour (0xfffffdf8), cap.getX(), cap.getY(),
                                          juce::Colour (0xff6b6861), cap.getRight(), cap.getBottom(), false);
        endGradient.addColour (0.42, juce::Colour (0xffcbc7be));
        endGradient.addColour (0.76, juce::Colour (0xff8c8880));
        g.setGradientFill (endGradient);
        g.fillPath (capPath);
        g.setColour (juce::Colour (0xff33312e));
        g.strokePath (capPath, juce::PathStrokeType (1.6f));

        // Jack socket.
        const auto hole = cap.reduced (4.0f, 8.0f).translated (isLeft ? 2.0f : -2.0f, 0.0f);
        g.setColour (juce::Colour (0xff0b0b0b));
        g.fillEllipse (hole);
        g.setColour (juce::Colour (0xffe7e3da).withAlpha (0.55f));
        g.drawEllipse (hole.expanded (1.4f), 1.0f);
        g.setColour (juce::Colour (0xff4a4741));
        g.drawEllipse (hole, 1.2f);
    }
}

void drawVerticalLegend (juce::Graphics& g, const juce::String& text, float centreX, float centreY)
{
    juce::Graphics::ScopedSaveState saved (g);
    g.addTransform (juce::AffineTransform::rotation (-kPi * 0.5f).translated (centreX, centreY));

    drawPrintedText (g,
                     text,
                     juce::Rectangle<float> (-54.0f, -14.0f, 108.0f, 28.0f),
                     20.5f,
                     palette::ink,
                     juce::Justification::centred,
                     2.4f);
}
} // namespace

//==============================================================================
MainPanel::MainPanel (ReverbAudioProcessor& processorToControl)
    : processor (processorToControl),
      amountKnob ("Reverb"),
      rawBypass (processorToControl.getValueTreeState().getRawParameterValue (ParamID::bypass))
{
    setOpaque (true);
    setWantsKeyboardFocus (false);

    amountKnob.setDoubleClickReturnValue (true, Defaults::amount);
    modeSwitch.setTitle ("Reverb type");

    addAndMakeVisible (amountKnob);
    addAndMakeVisible (modeSwitch);
    addAndMakeVisible (footSwitch);
    addAndMakeVisible (statusLed);

    auto& state = processor.getValueTreeState();

    amountAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        state, ParamID::amount, amountKnob);

    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        state, ParamID::bypass, footSwitch);

    modeSwitch.attachToParameter (*state.getParameter (ParamID::mode));

    lampStateKnown = false;
    startTimerHz (30);
}

MainPanel::~MainPanel()
{
    stopTimer();
}

void MainPanel::resized()
{
    amountKnob.setBounds (layout::knobBounds.toNearestInt());
    modeSwitch.setBounds (layout::modeSwitchBounds.toNearestInt());
    footSwitch.setBounds (layout::footSwitchBounds.toNearestInt());
    statusLed.setBounds (layout::ledBounds.toNearestInt());
}

void MainPanel::timerCallback()
{
    if (rawBypass == nullptr)
        return;

    const auto bypassed = rawBypass->load (std::memory_order_relaxed) > 0.5f;

    if (! lampStateKnown || bypassed != lastBypassState)
    {
        lampStateKnown = true;
        lastBypassState = bypassed;
        statusLed.setActive (! bypassed);
    }
}

//==============================================================================
void MainPanel::paint (juce::Graphics& g)
{
    paintBackdrop (g);
    // paintJacks (g);
    paintEnclosure (g);
    paintCyanBorder (g);
    paintTopMark (g);
    paintOrbit (g);
    paintTitle (g);
    paintSubtitle (g);
    paintLegends (g);
    paintLogo (g);
}

//==============================================================================
void MainPanel::paintBackdrop (juce::Graphics& g) const
{
    const auto width  = static_cast<float> (layout::designWidth);
    const auto height = static_cast<float> (layout::designHeight);

    g.fillAll (palette::backdropBottom);

    {
        juce::ColourGradient gradient (palette::backdropTop, 0.0f, 0.0f,
                                       palette::backdropBottom, 0.0f, height, false);
        gradient.addColour (0.38, juce::Colour (0xff111d26));
        gradient.addColour (0.68, juce::Colour (0xff070b0f));
        g.setGradientFill (gradient);
        g.fillRect (0.0f, 0.0f, width, height);
    }

    // Cool spotlight behind the upper half of the pedal.
    {
        juce::ColourGradient glow (palette::backdropGlow.withAlpha (0.62f),
                                   layout::centreX, 330.0f,
                                   palette::backdropBottom.withAlpha (0.0f),
                                   layout::centreX, 900.0f,
                                   true);
        glow.addColour (0.42, palette::backdropGlow.withAlpha (0.20f));
        g.setGradientFill (glow);
        g.fillRect (0.0f, 0.0f, width, height);
    }

    // Table top glow below the pedal.
    {
        juce::ColourGradient floor (juce::Colour (0xff1b2c37).withAlpha (0.72f),
                                    layout::centreX, 1010.0f,
                                    juce::Colour (0xff06090c).withAlpha (0.0f),
                                    layout::centreX, 1040.0f,
                                    true);
        g.setGradientFill (floor);
        g.fillEllipse (36.0f, 938.0f, 648.0f, 150.0f);
    }

    // Soft vignette on both sides and at the very top.
    {
        juce::ColourGradient left (juce::Colours::black.withAlpha (0.58f), 0.0f, 0.0f,
                                   juce::Colours::black.withAlpha (0.0f), 120.0f, 0.0f, false);
        g.setGradientFill (left);
        g.fillRect (0.0f, 0.0f, 120.0f, height);

        juce::ColourGradient right (juce::Colours::black.withAlpha (0.0f), width - 120.0f, 0.0f,
                                    juce::Colours::black.withAlpha (0.58f), width, 0.0f, false);
        g.setGradientFill (right);
        g.fillRect (width - 120.0f, 0.0f, 120.0f, height);
    }

    // A few barely visible dust motes catch the spotlight.
    {
        juce::Random rng (0x52564f4e);
        g.setColour (juce::Colours::white.withAlpha (0.07f));

        for (int i = 0; i < 48; ++i)
        {
            const auto x = rng.nextFloat() * width;
            const auto y = 440.0f + rng.nextFloat() * 560.0f;
            const auto diameter = 0.8f + rng.nextFloat() * 1.8f;
            g.fillEllipse (x, y, diameter, diameter);
        }
    }
}

void MainPanel::paintJacks (juce::Graphics& g) const
{
    drawJack (g, true, layout::jackY.y);
    drawJack (g, false, layout::jackY.y);
}

void MainPanel::paintEnclosure (juce::Graphics& g) const
{
    const auto bodyPath = makeRoundedPanel (layout::body, 48.0f);
    const auto facePath = makeRoundedPanel (layout::face, 34.0f);

    // ------------------------------------------------------------------
    // Floating shadow on the table
    // ------------------------------------------------------------------
    {
        auto shadowPath = makeRoundedPanel (layout::body.translated (11.0f, 16.0f), 52.0f);
        juce::DropShadow (juce::Colour (0xba000000), 34, { 0, 10 }).drawForPath (g, shadowPath);
    }

    // ------------------------------------------------------------------
    // Extruded metal side wall
    // ------------------------------------------------------------------
    {
        auto sidePath = makeRoundedPanel (layout::body.translated (0.0f, 11.0f), 48.0f);
        juce::ColourGradient side (juce::Colour (0xff8c877e), 0.0f, layout::body.getY(),
                                   juce::Colour (0xff272522), 0.0f, layout::body.getBottom() + 12.0f, false);
        side.addColour (0.55, juce::Colour (0xff5a564f));
        g.setGradientFill (side);
        g.fillPath (sidePath);
        g.setColour (juce::Colour (0xff1b1a18));
        g.strokePath (sidePath, juce::PathStrokeType (2.2f));

        auto midPath = makeRoundedPanel (layout::body.translated (0.0f, 5.5f), 48.0f);
        juce::ColourGradient mid (juce::Colour (0xffc6c1b6), 0.0f, layout::body.getY(),
                                  juce::Colour (0xff817c73), 0.0f, layout::body.getBottom(), false);
        g.setGradientFill (mid);
        g.fillPath (midPath);
    }

    // ------------------------------------------------------------------
    // Main powder-coated body
    // ------------------------------------------------------------------
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (bodyPath);

        juce::ColourGradient powder (juce::Colour (0xfffaf7ef), 0.0f, layout::body.getY(),
                                     juce::Colour (0xffccc6b8), 0.0f, layout::body.getBottom(), false);
        powder.addColour (0.24, palette::panelLight);
        powder.addColour (0.55, palette::panelMid);
        powder.addColour (0.86, palette::panelShade);
        g.setGradientFill (powder);
        g.fillRect (layout::body);

        // Broad top-left sheen.
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.46f), 230.0f, 80.0f,
                                    juce::Colours::white.withAlpha (0.0f), 560.0f, 440.0f, true);
        g.setGradientFill (sheen);
        g.fillRect (layout::body.getX(), layout::body.getY(), layout::body.getWidth(), 520.0f);

        // Darkening along both curved flanks gives the enclosure volume.
        juce::ColourGradient flank (juce::Colours::black.withAlpha (0.32f), layout::body.getX(), 0.0f,
                                    juce::Colours::black.withAlpha (0.0f), layout::body.getX() + 64.0f, 0.0f, false);
        g.setGradientFill (flank);
        g.fillRect (layout::body.getX(), layout::body.getY(), 70.0f, layout::body.getHeight());

        juce::ColourGradient rightFlank (juce::Colours::black.withAlpha (0.0f), layout::body.getRight() - 64.0f, 0.0f,
                                         juce::Colours::black.withAlpha (0.32f), layout::body.getRight(), 0.0f, false);
        g.setGradientFill (rightFlank);
        g.fillRect (layout::body.getRight() - 70.0f, layout::body.getY(), 70.0f, layout::body.getHeight());

        // Bottom bounce light and shade.
        juce::ColourGradient bottomShade (juce::Colours::black.withAlpha (0.0f), 0.0f, layout::body.getBottom() - 150.0f,
                                          juce::Colours::black.withAlpha (0.26f), 0.0f, layout::body.getBottom(), false);
        g.setGradientFill (bottomShade);
        g.fillRect (layout::body.getX(), layout::body.getBottom() - 150.0f, layout::body.getWidth(), 150.0f);
    }

    g.setColour (juce::Colour (0xff5f5b53));
    g.strokePath (bodyPath, juce::PathStrokeType (2.6f));

    g.setColour (juce::Colours::white.withAlpha (0.52f));
    auto bodyInner = makeRoundedPanel (layout::body.reduced (3.6f), 45.0f);
    g.strokePath (bodyInner, juce::PathStrokeType (1.3f));

    // ------------------------------------------------------------------
    // Raised, inset front plate
    // ------------------------------------------------------------------
    {
        auto plateShadow = makeRoundedPanel (layout::face.translated (0.0f, 2.0f), 34.0f);
        juce::DropShadow (juce::Colour (0x52000000), 7, { 0, 2 }).drawForPath (g, plateShadow);
    }

    {
        juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (facePath);

        juce::ColourGradient plate (juce::Colour (0xfffdfbf5), 0.0f, layout::face.getY(),
                                    juce::Colour (0xffe7e2d6), 0.0f, layout::face.getBottom(), false);
        plate.addColour (0.34, juce::Colour (0xfff7f4eb));
        plate.addColour (0.70, juce::Colour (0xffebe6da));
        g.setGradientFill (plate);
        g.fillRect (layout::face);

        juce::ColourGradient topSheen (juce::Colours::white.withAlpha (0.35f), 240.0f, 90.0f,
                                       juce::Colours::white.withAlpha (0.0f), 500.0f, 430.0f, true);
        g.setGradientFill (topSheen);
        g.fillRect (layout::face.getX(), layout::face.getY(), layout::face.getWidth(), 460.0f);

        // Edge shadow on the plate itself.
        juce::ColourGradient edgeShade (juce::Colours::black.withAlpha (0.12f), 0.0f, layout::face.getY(),
                                        juce::Colours::black.withAlpha (0.0f), 0.0f, layout::face.getY() + 42.0f, false);
        g.setGradientFill (edgeShade);
        g.fillRect (layout::face.getX(), layout::face.getY(), layout::face.getWidth(), 42.0f);
    }

    g.setColour (juce::Colour (0xff7d786e).withAlpha (0.72f));
    g.strokePath (facePath, juce::PathStrokeType (2.0f));
    g.setColour (juce::Colours::white.withAlpha (0.70f));
    g.strokePath (makeRoundedPanel (layout::face.reduced (2.2f), 32.0f), juce::PathStrokeType (1.2f));

    // ------------------------------------------------------------------
    // Powder-coat texture: fine dark and light grains inside the face plate
    // ------------------------------------------------------------------
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (facePath);

        juce::Random rng (0x0c70a5f1);

        for (int i = 0; i < 520; ++i)
        {
            const auto x = layout::face.getX() + rng.nextFloat() * layout::face.getWidth();
            const auto y = layout::face.getY() + rng.nextFloat() * layout::face.getHeight();
            const auto diameter = 0.55f + rng.nextFloat() * 1.35f;
            const auto light = rng.nextBool();

            g.setColour (light ? juce::Colours::white.withAlpha (0.05f + rng.nextFloat() * 0.07f)
                               : juce::Colours::black.withAlpha (0.025f + rng.nextFloat() * 0.045f));
            g.fillEllipse (x, y, diameter, diameter);
        }

        // A handful of hairline scuffs keep the finish from feeling synthetic.
        for (int i = 0; i < 14; ++i)
        {
            const auto x = 190.0f + rng.nextFloat() * 360.0f;
            const auto y = 100.0f + rng.nextFloat() * 860.0f;
            const auto length = 8.0f + rng.nextFloat() * 24.0f;
            const auto angle = (rng.nextFloat() - 0.5f) * 0.9f;

            g.setColour (juce::Colours::white.withAlpha (0.10f + rng.nextFloat() * 0.10f));
            g.drawLine (x, y, x + std::cos (angle) * length, y + std::sin (angle) * length, 0.8f);
        }
    }

    // Small contact shadow at the very bottom of the face plate.
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.drawHorizontalLine (static_cast<int> (layout::face.getBottom() - 3.0f),
                          layout::face.getX() + 38.0f, layout::face.getRight() - 38.0f);
}

void MainPanel::paintCyanBorder (juce::Graphics& g) const
{
    const auto borderPath = makeRoundedPanel (layout::cyanBorder, 25.0f);

    // Slightly debossed dark edge.
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.strokePath (borderPath, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded),
                      juce::AffineTransform::translation (0.0f, 1.8f));
    }

    g.setColour (palette::accentDeep.withAlpha (0.82f));
    g.strokePath (borderPath, juce::PathStrokeType (7.8f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));

    {
        juce::ColourGradient ink (palette::accentBright, 0.0f, layout::cyanBorder.getY(),
                                  palette::accentDark, 0.0f, layout::cyanBorder.getBottom(), false);
        ink.addColour (0.28, palette::accent);
        ink.addColour (0.72, palette::accent);
        g.setGradientFill (ink);
        g.strokePath (borderPath, juce::PathStrokeType (5.8f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
    }

    g.setColour (juce::Colours::white.withAlpha (0.36f));
    g.strokePath (borderPath, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded),
                  juce::AffineTransform::translation (-0.8f, -0.9f));
}

void MainPanel::paintTopMark (juce::Graphics& g) const
{
    drawPrintedText (g, "9V DC",
                     juce::Rectangle<float> (298.0f, 81.0f, 56.0f, 26.0f),
                     17.5f,
                     palette::ink,
                     juce::Justification::centredRight,
                     1.3f);

    // Centre-positive barrel connector symbol.
    const juce::Point<float> centre (371.0f, 94.5f);
    const auto radius = 8.4f;

    g.setColour (palette::ink);
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.7f);
    g.fillEllipse (centre.x - 3.5f, centre.y - 3.5f, 7.0f, 7.0f);
    g.drawLine (centre.x + 3.5f, centre.y, centre.x + 15.0f, centre.y, 1.8f);
    g.fillEllipse (centre.x + 13.4f, centre.y - 1.9f, 3.8f, 3.8f);

    // Little plus sign above the tip.
    g.drawLine (centre.x + 12.5f, centre.y - 8.8f, centre.x + 18.5f, centre.y - 8.8f, 1.5f);
    g.drawLine (centre.x + 15.5f, centre.y - 11.8f, centre.x + 15.5f, centre.y - 5.8f, 1.5f);
}

void MainPanel::paintOrbit (juce::Graphics& g) const
{
    const auto centre = layout::orbitCentre;
    const auto outer  = juce::Rectangle<float> (centre.x - 184.0f, centre.y - 27.0f, 368.0f, 54.0f);
    const auto inner  = juce::Rectangle<float> (centre.x - 132.0f, centre.y - 16.0f, 264.0f, 32.0f);

    // Soft cast shadow below the ring.
    {
        juce::Path shadow;
        shadow.addEllipse (outer.translated (0.0f, 4.5f));
        g.setColour (juce::Colours::black.withAlpha (0.26f));
        g.strokePath (shadow, juce::PathStrokeType (10.0f));
    }

    // Deep blue outer keyline.
    {
        juce::Path ring;
        ring.addEllipse (outer);
        g.setColour (palette::accentDeep);
        g.strokePath (ring, juce::PathStrokeType (13.0f));
    }

    // Main gradient ring.
    {
        juce::Path ring;
        ring.addEllipse (outer);

        juce::ColourGradient gradient (palette::accentBright, 0.0f, outer.getY(),
                                       palette::accentDark, 0.0f, outer.getBottom(), false);
        gradient.addColour (0.38, palette::accent);
        gradient.addColour (0.70, palette::accent);
        g.setGradientFill (gradient);
        g.strokePath (ring, juce::PathStrokeType (8.2f));
    }

    // Glossy top-left highlight along the thick ring.
    {
        juce::Path shine;
        shine.addEllipse (outer.reduced (1.2f));
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.64f), 0.0f, outer.getY(),
                                    juce::Colours::white.withAlpha (0.0f), 0.0f, outer.getCentreY() + 5.0f, false);
        g.setGradientFill (gloss);
        g.strokePath (shine, juce::PathStrokeType (2.0f));
    }

    // Thin inner orbit line.
    {
        juce::Path innerRing;
        innerRing.addEllipse (inner);
        g.setColour (palette::accentDeep.withAlpha (0.72f));
        g.strokePath (innerRing, juce::PathStrokeType (4.2f));
        g.setColour (palette::accentBright.withAlpha (0.86f));
        g.strokePath (innerRing, juce::PathStrokeType (2.0f));
    }

    // Two small sparks on the orbit add depth behind the jewel lamp.
    g.setColour (palette::accentLight.withAlpha (0.76f));
    g.fillEllipse (centre.x - 172.0f, centre.y - 4.5f, 7.0f, 7.0f);
    g.setColour (palette::accentDeep.withAlpha (0.78f));
    g.fillEllipse (centre.x + 164.0f, centre.y - 2.4f, 5.0f, 5.0f);
}

void MainPanel::paintTitle (juce::Graphics& g) const
{
    const auto font = labelFont (170.0f, true, 0.0f);
    const auto path = makeTextPath (font, "REVERBE", layout::titleBounds);

    // Soft drop shadow on the panel.
    {
        auto shadow = path;
        shadow.applyTransform (juce::AffineTransform::translation (2.0f, 13.0f));
        juce::DropShadow (juce::Colour (0x72000000), 9, { 0, 3 }).drawForPath (g, shadow);
    }

    // Extruded deep-blue side wall, drawn from back to front.
    for (int depth = 9; depth >= 1; --depth)
    {
        auto wall = path;
        wall.applyTransform (juce::AffineTransform::translation (0.0f, static_cast<float> (depth) * 0.88f));

        const auto shade = static_cast<float> (depth) / 9.0f;
        g.setColour (palette::accentDeep.darker (0.12f + 0.34f * shade));
        g.fillPath (wall);
        g.strokePath (wall, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }

    // Dark keyline around the face.
    g.setColour (juce::Colour (0xff03283f));
    g.strokePath (path, juce::PathStrokeType (6.2f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));

    // Cyan gradient face.
    {
        juce::ColourGradient face (juce::Colour (0xff5bd8f8), 0.0f, layout::titleBounds.getY(),
                                   juce::Colour (0xff075f98), 0.0f, layout::titleBounds.getBottom(), false);
        face.addColour (0.28, palette::accent);
        face.addColour (0.54, palette::accent);
        face.addColour (0.80, palette::accentDark);
        g.setGradientFill (face);
        g.fillPath (path);
    }

    // Glossy sweep over the upper half of the letters.
    {
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.42f), 0.0f, layout::titleBounds.getY(),
                                    juce::Colours::white.withAlpha (0.0f), 0.0f,
                                    layout::titleBounds.getCentreY() + 12.0f, false);
        g.setGradientFill (gloss);
        g.fillPath (path);
    }

    // Bright inner bevel and a faint dark lower edge.
    g.setColour (juce::Colours::white.withAlpha (0.38f));
    g.strokePath (path, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
    g.setColour (palette::accentInk.withAlpha (0.62f));
    g.strokePath (path, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));

    // A tiny top-left glint.
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (path);
        juce::ColourGradient glint (juce::Colours::white.withAlpha (0.34f), 185.0f, 432.0f,
                                    juce::Colours::white.withAlpha (0.0f), 300.0f, 482.0f, true);
        g.setGradientFill (glint);
        g.fillRect (layout::titleBounds);
    }
}

void MainPanel::paintSubtitle (juce::Graphics& g) const
{
    drawPrintedText (g, "STEREO REVERB",
                     layout::subtitleBounds,
                     19.0f,
                     palette::inkSoft,
                     juce::Justification::centred,
                     4.0f);
}

void MainPanel::paintLegends (juce::Graphics& g) const
{
    drawPrintedText (g, "REVERB",
                     layout::reverbLabelBounds,
                     22.5f,
                     palette::ink,
                     juce::Justification::centred,
                     3.2f);

    drawVerticalLegend (g, "OUTPUT", 153.0f, layout::jackY.y);
    drawVerticalLegend (g, "INPUT", 567.0f, layout::jackY.y);
}

void MainPanel::paintLogo (juce::Graphics& g) const
{
    const auto& image = logoImage();

    if (image.isValid())
    {
        g.drawImage (image, layout::logoBounds, juce::RectanglePlacement::centred, false);
    }
}
} // namespace reverbe::ui
