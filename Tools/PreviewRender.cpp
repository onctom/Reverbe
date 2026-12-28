#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Version.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <iostream>

//==============================================================================
/** Renders the complete editor to a PNG without opening a window.

    Usage:
        ReverbPreview [output.png] [scale] [--spring|--hall|--plate]
                      [--amount 0..10] [--bypass]

    Examples:
        ReverbPreview Docs/screenshot.png 1.5
        ReverbPreview Docs/screenshot-spring.png 1.5 --spring --amount 7.5
        ReverbPreview Docs/screenshot-bypass.png 1.5 --bypass
*/
int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    auto outputPath = juce::String ("reverbe-preview.png");
    auto scale = 1.5f;
    auto mode = reverbe::Defaults::mode;
    auto amount = 6.2f;
    auto showBypass = false;
    auto positionalCount = 0;

    for (int i = 1; i < argc; ++i)
    {
        const juce::String argument (argv[i]);

        if (argument == "--spring")
            mode = 0;
        else if (argument == "--hall")
            mode = 1;
        else if (argument == "--plate")
            mode = 2;
        else if (argument == "--bypass")
            showBypass = true;
        else if (argument == "--amount" && i + 1 < argc)
            amount = juce::String (argv[++i]).getFloatValue();
        else if (positionalCount == 0)
        {
            outputPath = argument;
            ++positionalCount;
        }
        else if (positionalCount == 1)
        {
            scale = argument.getFloatValue();
            ++positionalCount;
        }
    }

    const auto workingDirectory = juce::File::getCurrentWorkingDirectory();
    const auto output = workingDirectory.getChildFile (outputPath);
    scale = juce::jlimit (0.5f, 3.0f, scale);

    reverbe::ReverbAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    auto& state = processor.getValueTreeState();

    auto setParameter = [&state] (const char* id, float plainValue)
    {
        if (auto* parameter = state.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
    };

    setParameter (reverbe::ParamID::amount, juce::jlimit (0.0f, 10.0f, amount));
    setParameter (reverbe::ParamID::mode, static_cast<float> (reverbe::Params::clampMode (mode)));
    setParameter (reverbe::ParamID::bypass, showBypass ? 1.0f : 0.0f);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    if (editor == nullptr)
    {
        std::cerr << "Could not create the editor\n";
        return 1;
    }

    // Render the full design canvas; the interactive plug-in still opens at
    // its reduced 450 x 650 default size.
    editor->setSize (reverbe::ui::layout::designWidth, reverbe::ui::layout::designHeight);

    // Let attachments and the lamp timer settle before taking the snapshot.
    if (auto* messageManager = juce::MessageManager::getInstanceWithoutCreating())
        messageManager->runDispatchLoopUntil (140);

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);

    output.getParentDirectory().createDirectory();
    output.deleteFile();

    juce::FileOutputStream stream (output);

    if (! stream.openedOk())
    {
        std::cerr << "Could not open " << output.getFullPathName() << " for writing\n";
        return 1;
    }

    juce::PNGImageFormat png;

    if (! png.writeImageToStream (image, stream))
    {
        std::cerr << "Could not encode the PNG\n";
        return 1;
    }

    std::cout << "Wrote " << output.getFullPathName()
              << " (" << image.getWidth() << " x " << image.getHeight() << ")\n";

    return 0;
}
