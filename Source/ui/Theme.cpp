#include "ui/Theme.h"

#include "ReverbeAssets.h"

#include <array>
#include <cmath>

namespace reverbe::ui
{
namespace
{
juce::Typeface::Ptr makeTypeface (const void* data, int size)
{
    if (data == nullptr || size <= 0)
        return {};

    return juce::Typeface::createSystemTypefaceFor (data, static_cast<size_t> (size));
}

const juce::Typeface::Ptr& mediumTypeface()
{
    static const auto typeface = makeTypeface (ReverbeAssets::BarlowCondensedMedium_ttf,
                                               ReverbeAssets::BarlowCondensedMedium_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& semiBoldTypeface()
{
    static const auto typeface = makeTypeface (ReverbeAssets::BarlowCondensedSemiBold_ttf,
                                               ReverbeAssets::BarlowCondensedSemiBold_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& quicksandBoldTypeface()
{
    static const auto typeface = makeTypeface (ReverbeAssets::Quicksand_Bold_ttf,
                                               ReverbeAssets::Quicksand_Bold_ttfSize);
    return typeface;
}

const juce::Typeface::Ptr& quicksandMediumTypeface()
{
    static const auto typeface = makeTypeface (ReverbeAssets::Quicksand_Medium_ttf,
                                               ReverbeAssets::Quicksand_Medium_ttfSize);
    return typeface;
}
} // namespace

//==============================================================================
juce::Font labelFont (float height, bool semiBold, float tracking)
{
    const auto& typeface = semiBold ? semiBoldTypeface() : mediumTypeface();
    return juce::Font (juce::FontOptions (typeface).withHeight (height))
        .withExtraKerningFactor (tracking);
}

juce::Font logoFont (float height, float tracking)
{
    return juce::Font (juce::FontOptions (quicksandBoldTypeface()).withHeight (height))
        .withExtraKerningFactor (tracking);
}

juce::Font taglineFont (float height, float tracking)
{
    return juce::Font (juce::FontOptions (quicksandMediumTypeface()).withHeight (height))
        .withExtraKerningFactor (tracking);
}

const juce::Image& logoImage()
{
    static const auto image = []
    {
        return juce::ImageFileFormat::loadFrom (ReverbeAssets::onctom_logo_png,
                                                static_cast<size_t> (ReverbeAssets::onctom_logo_pngSize));
    }();

    return image;
}

//==============================================================================
void drawSpacedText (juce::Graphics& g,
                     const juce::String& text,
                     juce::Rectangle<float> area,
                     const juce::Font& font,
                     juce::Colour colour,
                     juce::Justification justification,
                     float tracking)
{
    if (text.isEmpty())
        return;

    g.setFont (font);
    g.setColour (colour);

    std::array<std::pair<juce::String, float>, 64> characters;
    auto characterCount = 0;
    auto totalWidth = 0.0f;

    for (int i = 0; i < text.length() && characterCount < static_cast<int> (characters.size()); ++i)
    {
        const auto character = text.substring (i, i + 1);
        const auto width = juce::GlyphArrangement::getStringWidth (font, character);
        characters[static_cast<size_t> (characterCount++)] = { character, width };
        totalWidth += width + tracking;
    }

    totalWidth = juce::jmax (0.0f, totalWidth - tracking);

    auto drawX = area.getX();

    if (justification.testFlags (juce::Justification::horizontallyCentred))
        drawX = area.getCentreX() - totalWidth * 0.5f;
    else if (justification.testFlags (juce::Justification::right))
        drawX = area.getRight() - totalWidth;

    for (int i = 0; i < characterCount; ++i)
    {
        const auto& entry = characters[static_cast<size_t> (i)];

        g.drawText (entry.first,
                    juce::Rectangle<float> (drawX, area.getY(), entry.second + 4.0f, area.getHeight()),
                    juce::Justification::centredLeft,
                    false);

        drawX += entry.second + tracking;
    }
}

void drawPrintedText (juce::Graphics& g,
                      const juce::String& text,
                      juce::Rectangle<float> area,
                      float fontSize,
                      juce::Colour colour,
                      juce::Justification justification,
                      float tracking)
{
    const auto font = labelFont (fontSize, true, 0.0f);

    drawSpacedText (g, text, area.translated (0.0f, 1.2f), font,
                    juce::Colours::black.withAlpha (0.30f), justification, tracking);
    drawSpacedText (g, text, area.translated (0.0f, 0.5f), font,
                    colour.darker (0.45f).withAlpha (0.48f), justification, tracking);
    drawSpacedText (g, text, area, font, colour, justification, tracking);
}

juce::Path makeTextPath (const juce::Font& font,
                         const juce::String& text,
                         juce::Rectangle<float> target,
                         float tracking)
{
    juce::GlyphArrangement glyphs;

    if (std::abs (tracking) < 0.001f)
    {
        glyphs.addLineOfText (font, text, 0.0f, 0.0f);
    }
    else
    {
        auto drawX = 0.0f;

        for (int i = 0; i < text.length(); ++i)
        {
            const auto character = text.substring (i, i + 1);
            glyphs.addLineOfText (font, character, drawX, 0.0f);
            drawX += juce::GlyphArrangement::getStringWidth (font, character) + tracking;
        }
    }

    juce::Path path;
    glyphs.createPath (path);

    const auto source = path.getBounds();

    if (source.getWidth() <= 0.0f || source.getHeight() <= 0.0f)
        return path;

    const auto scaleX = target.getWidth() / source.getWidth();
    const auto scaleY = target.getHeight() / source.getHeight();

    const auto transform = juce::AffineTransform::scale (scaleX, scaleY)
                               .translated (target.getX() - source.getX() * scaleX,
                                            target.getY() - source.getY() * scaleY);
    path.applyTransform (transform);
    return path;
}

juce::Path makeRoundedPanel (juce::Rectangle<float> bounds, float cornerRadius)
{
    juce::Path path;
    path.addRoundedRectangle (bounds, cornerRadius);
    return path;
}
} // namespace reverbe::ui
