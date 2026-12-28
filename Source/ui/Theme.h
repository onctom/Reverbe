#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace reverbe::ui
{
//==============================================================================
/** Fixed 720 x 1040 design canvas. Every primitive and child uses these coordinates. */
namespace layout
{
inline constexpr int designWidth  = 720;
inline constexpr int designHeight = 1040;

inline constexpr float centreX = 360.0f;

inline const juce::Rectangle<float> body        { 92.0f, 32.0f, 536.0f, 968.0f };
inline const juce::Rectangle<float> face        { 110.0f, 52.0f, 500.0f, 928.0f };
inline const juce::Rectangle<float> cyanBorder  { 128.0f, 72.0f, 464.0f, 888.0f };

inline const juce::Point<float> knobCentre  { 498.0f, 226.0f };
inline const juce::Point<float> ledCentre   { 360.0f, 366.0f };
inline const juce::Point<float> orbitCentre { 360.0f, 397.0f };
inline const juce::Point<float> footCentre  { 360.0f, 728.0f };
inline const juce::Point<float> jackY       { 0.0f, 610.0f };

inline const juce::Rectangle<float> modeSwitchBounds { 132.0f, 132.0f, 232.0f, 204.0f };
inline const juce::Rectangle<float> knobBounds       { 380.0f, 108.0f, 236.0f, 236.0f };
inline const juce::Rectangle<float> ledBounds        { 318.0f, 324.0f, 84.0f, 84.0f };
inline const juce::Rectangle<float> footSwitchBounds { 278.0f, 646.0f, 164.0f, 164.0f };
inline const juce::Rectangle<float> titleBounds      { 160.0f, 430.0f, 400.0f, 86.0f };
inline const juce::Rectangle<float> subtitleBounds   { 190.0f, 529.0f, 340.0f, 22.0f };
inline const juce::Rectangle<float> logoBounds       { 278.0f, 782.0f, 164.0f, 164.0f };
inline const juce::Rectangle<float> reverbLabelBounds { 388.0f, 335.0f, 220.0f, 30.0f };
} // namespace layout

//==============================================================================
/** Warm powder-coated ivory, polished chrome and the cyan-blue screen print. */
namespace palette
{
inline const juce::Colour backdropTop    { 0xff12202a };
inline const juce::Colour backdropMid    { 0xff0a1015 };
inline const juce::Colour backdropBottom { 0xff030506 };
inline const juce::Colour backdropGlow   { 0xff314655 };

inline const juce::Colour panelLight     { 0xfffdfaf2 };
inline const juce::Colour panelMid       { 0xffece7db };
inline const juce::Colour panelShade     { 0xffd3ccbd };
inline const juce::Colour panelDeep      { 0xffb8b1a3 };
inline const juce::Colour panelEdge      { 0xff756f64 };
inline const juce::Colour panelCrease    { 0xff9d978a };

inline const juce::Colour accent          { 0xff16a6dc };
inline const juce::Colour accentBright    { 0xff45cff5 };
inline const juce::Colour accentLight     { 0xffa6ebff };
inline const juce::Colour accentDark      { 0xff0a74aa };
inline const juce::Colour accentDeep      { 0xff064166 };
inline const juce::Colour accentInk       { 0xff053a5c };

inline const juce::Colour ink             { 0xff243138 };
inline const juce::Colour inkSoft         { 0xff56656c };
inline const juce::Colour inkFaint        { 0xff8e9a9e };

inline const juce::Colour chromeLight     { 0xfff8f6f0 };
inline const juce::Colour chromeMid       { 0xffc9c5bb };
inline const juce::Colour chromeDark      { 0xff66635d };
inline const juce::Colour chromeDeep      { 0xff2d2c29 };
inline const juce::Colour knobBlack       { 0xff101113 };
inline const juce::Colour pointer         { 0xfff5f0e4 };

inline const juce::Colour ledOn           { 0xffff2d17 };
inline const juce::Colour ledOnHot        { 0xffffc8b8 };
inline const juce::Colour ledOff          { 0xff4b100c };
} // namespace palette

//==============================================================================
juce::Font labelFont (float height, bool semiBold = true, float tracking = 0.0f);
juce::Font logoFont (float height, float tracking = 0.0f);
juce::Font taglineFont (float height, float tracking = 0.0f);

const juce::Image& logoImage();

/** Draws text with explicit per-character tracking. */
void drawSpacedText (juce::Graphics& g,
                     const juce::String& text,
                     juce::Rectangle<float> area,
                     const juce::Font& font,
                     juce::Colour colour,
                     juce::Justification justification = juce::Justification::centred,
                     float tracking = 0.0f);

/** Draws a screen-printed legend with a soft edge and contact shadow. */
void drawPrintedText (juce::Graphics& g,
                      const juce::String& text,
                      juce::Rectangle<float> area,
                      float fontSize,
                      juce::Colour colour,
                      juce::Justification justification = juce::Justification::centred,
                      float tracking = 1.0f);

/** Builds a glyph outline path scaled into target. */
juce::Path makeTextPath (const juce::Font& font,
                         const juce::String& text,
                         juce::Rectangle<float> target,
                         float tracking = 0.0f);

/** Folder-shape helper used for the powder-coated enclosure. */
juce::Path makeRoundedPanel (juce::Rectangle<float> bounds, float cornerRadius);
} // namespace reverbe::ui
