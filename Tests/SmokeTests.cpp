#include "Parameters.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Version.h"
#include "dsp/ReverbEngine.h"
#include "ui/Theme.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
int currentTestFailures = 0;

void reportFailure (const char* expression, const char* file, int line, const juce::String& detail = {})
{
    ++currentTestFailures;
    std::cerr << "  FAIL " << file << ":" << line << "  " << expression;

    if (detail.isNotEmpty())
        std::cerr << "  [" << detail << "]";

    std::cerr << "\n";
}

#define CHECK(expression) \
    do { if (! (expression)) reportFailure (#expression, __FILE__, __LINE__); } while (false)

#define CHECK_NEAR(actual, expected, tolerance) \
    do { \
        const auto actualValue_ = static_cast<double> (actual); \
        const auto expectedValue_ = static_cast<double> (expected); \
        if (! (std::abs (actualValue_ - expectedValue_) <= static_cast<double> (tolerance))) \
            reportFailure (#actual " ~= " #expected, __FILE__, __LINE__, \
                           juce::String (actualValue_, 6) + " vs " + juce::String (expectedValue_, 6)); \
    } while (false)

constexpr double kPi = juce::MathConstants<double>::pi;

juce::RangedAudioParameter* parameterFor (juce::AudioProcessorValueTreeState& state, const char* id)
{
    return state.getParameter (id);
}

void setPlainValue (juce::AudioProcessorValueTreeState& state, const char* id, float plainValue)
{
    if (auto* parameter = parameterFor (state, id))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
}

float plainValue (juce::AudioProcessorValueTreeState& state, const char* id)
{
    if (auto* parameter = parameterFor (state, id))
        return parameter->convertFrom0to1 (parameter->getValue());

    return std::numeric_limits<float>::quiet_NaN();
}

void fillSine (juce::AudioBuffer<float>& buffer, double sampleRate, double frequency,
               float amplitude, double startSample = 0.0)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const auto phase = 2.0 * kPi * frequency
                               * (startSample + static_cast<double> (i)) / sampleRate;
            buffer.setSample (channel, i, amplitude * static_cast<float> (std::sin (phase)));
        }
    }
}

float worstDifference (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    auto worst = 0.0f;

    for (int channel = 0; channel < juce::jmin (a.getNumChannels(), b.getNumChannels()); ++channel)
        for (int i = 0; i < juce::jmin (a.getNumSamples(), b.getNumSamples()); ++i)
            worst = juce::jmax (worst, std::abs (a.getSample (channel, i) - b.getSample (channel, i)));

    return worst;
}

std::vector<float> renderImpulseResponse (int mode, double sampleRate, double seconds, float amount = 1.0f)
{
    reverbe::dsp::ReverbEngine engine;
    engine.prepare (sampleRate, 512);

    reverbe::dsp::EngineParams params;
    params.amount = amount;
    params.mode = mode;
    params.bypassed = false;
    engine.setParameters (params);
    engine.reset();

    const auto numSamples = static_cast<int> (std::round (sampleRate * seconds));
    juce::AudioBuffer<float> buffer (2, numSamples);
    buffer.clear();
    buffer.setSample (0, 0, 0.5f);
    buffer.setSample (1, 0, 0.5f);

    engine.process (buffer);

    std::vector<float> response (static_cast<size_t> (numSamples));

    for (int i = 0; i < numSamples; ++i)
        response[static_cast<size_t> (i)] = buffer.getSample (0, i);

    return response;
}

float rmsInRange (const std::vector<float>& samples, double sampleRate, double startSeconds, double endSeconds)
{
    const auto first = juce::jlimit (0, static_cast<int> (samples.size()) - 1,
                                     static_cast<int> (std::round (sampleRate * startSeconds)));
    const auto last = juce::jlimit (first, static_cast<int> (samples.size()),
                                    static_cast<int> (std::round (sampleRate * endSeconds)));

    if (last <= first)
        return 0.0f;

    double sum = 0.0;

    for (int i = first; i < last; ++i)
    {
        const auto value = static_cast<double> (samples[static_cast<size_t> (i)]);
        sum += value * value;
    }

    return static_cast<float> (std::sqrt (sum / static_cast<double> (last - first)));
}

float meanAbsoluteDifference (const std::vector<float>& a, const std::vector<float>& b)
{
    const auto count = juce::jmin (a.size(), b.size());

    if (count == 0)
        return 0.0f;

    double sum = 0.0;

    for (size_t i = 0; i < count; ++i)
        sum += std::abs (static_cast<double> (a[i]) - static_cast<double> (b[i]));

    return static_cast<float> (sum / static_cast<double> (count));
}

//==============================================================================
void testMetadataParametersAndEditor()
{
    reverbe::ReverbAudioProcessor processor;
    auto& state = processor.getValueTreeState();

    CHECK (processor.getName() == "Reverbe");
    CHECK (juce::String (reverbe::companyName) == "oncTom");
    CHECK (processor.hasEditor());
    CHECK (! processor.acceptsMidi());
    CHECK (! processor.producesMidi());
    CHECK (! processor.isMidiEffect());
    CHECK (processor.getNumPrograms() == 1);
    CHECK (processor.getTailLengthSeconds() > 4.0);

    const std::vector<juce::String> expectedIds {
        reverbe::ParamID::amount, reverbe::ParamID::mode, reverbe::ParamID::bypass
    };

    CHECK (processor.getParameters().size() == static_cast<int> (expectedIds.size()));

    for (const auto& id : expectedIds)
    {
        auto* parameter = parameterFor (state, id.toRawUTF8());
        CHECK (parameter != nullptr);

        if (parameter != nullptr)
            CHECK (parameter->getParameterID() == id);
    }

    auto* amount = parameterFor (state, reverbe::ParamID::amount);
    auto* mode = parameterFor (state, reverbe::ParamID::mode);
    auto* bypass = parameterFor (state, reverbe::ParamID::bypass);

    CHECK (amount != nullptr && amount->getName (64) == "Reverb");
    CHECK (mode != nullptr && mode->getName (64) == "Mode");
    CHECK (bypass != nullptr && bypass->getName (64) == "Bypass");

    if (amount != nullptr)
    {
        CHECK_NEAR (amount->getValue(), 0.5, 1.0e-4);
        CHECK_NEAR (plainValue (state, reverbe::ParamID::amount), reverbe::Defaults::amount, 1.0e-4f);
        CHECK_NEAR (amount->convertTo0to1 (10.0f), 1.0, 1.0e-6);
        CHECK_NEAR (amount->convertTo0to1 (0.0f), 0.0, 1.0e-6);
        CHECK (amount->getText (amount->convertTo0to1 (5.5f), 32) == "55 %");
    }

    if (mode != nullptr)
    {
        CHECK_NEAR (mode->getValue(), 0.5, 1.0e-4); // Hall, the middle position
        CHECK (mode->getText (0.0f, 32) == "Spring");
        CHECK (mode->getText (0.5f, 32) == "Hall");
        CHECK (mode->getText (1.0f, 32) == "Plate");
    }

    if (bypass != nullptr)
    {
        CHECK_NEAR (bypass->getValue(), 0.0, 1.0e-4);
        CHECK (bypass->getText (0.0f, 32) == "Active");
        CHECK (bypass->getText (1.0f, 32) == "Bypassed");
    }

    CHECK (reverbe::Params::formatAmount (5.5f) == "55 %");
    CHECK (reverbe::Params::formatAmount (10.0f) == "100 %");
    CHECK (reverbe::Params::formatMode (0) == "Spring");
    CHECK (reverbe::Params::formatMode (1) == "Hall");
    CHECK (reverbe::Params::formatMode (2) == "Plate");
    CHECK (reverbe::Params::formatBypass (true) == "Bypassed");
    CHECK (reverbe::Params::formatBypass (false) == "Active");

    // The editor must open at the reduced 450 x 650 size, not the full design canvas.
    processor.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    CHECK (editor != nullptr);

    if (editor != nullptr)
    {
        CHECK (editor->getWidth() == 450);
        CHECK (editor->getHeight() == 650);
        CHECK_NEAR (static_cast<double> (editor->getWidth()) / editor->getHeight(), 720.0 / 1040.0, 1.0e-6);

        if (auto* constrainer = editor->getConstrainer())
        {
            CHECK (constrainer->getMinimumWidth() == 360);
            CHECK (constrainer->getMinimumHeight() == 520);
            CHECK (constrainer->getMaximumWidth() == 900);
            CHECK (constrainer->getMaximumHeight() == 1300);
            CHECK (constrainer->getFixedAspectRatio() > 0.69);
            CHECK (constrainer->getFixedAspectRatio() < 0.70);
        }

        editor->setSize (900, 1300);
        CHECK (editor->getWidth() == 900);
        CHECK (editor->getHeight() == 1300);

        editor->setSize (360, 520);
        CHECK (editor->getWidth() == 360);
        CHECK (editor->getHeight() == 520);
    }

    CHECK (reverbe::ui::layout::designWidth == 720);
    CHECK (reverbe::ui::layout::designHeight == 1040);
    CHECK (reverbe::ui::logoImage().isValid());
}

void testStateRoundTrip()
{
    reverbe::ReverbAudioProcessor source;
    auto& sourceState = source.getValueTreeState();

    setPlainValue (sourceState, reverbe::ParamID::amount, 8.2f);
    setPlainValue (sourceState, reverbe::ParamID::mode, 2.0f);
    setPlainValue (sourceState, reverbe::ParamID::bypass, 1.0f);

    juce::MemoryBlock stateData;
    source.getStateInformation (stateData);
    CHECK (stateData.getSize() > 0);

    reverbe::ReverbAudioProcessor destination;
    auto& destinationState = destination.getValueTreeState();
    destination.setStateInformation (stateData.getData(), static_cast<int> (stateData.getSize()));

    CHECK_NEAR (plainValue (destinationState, reverbe::ParamID::amount), 8.2f, 1.0e-3f);
    CHECK_NEAR (plainValue (destinationState, reverbe::ParamID::mode), 2.0f, 1.0e-3f);
    CHECK_NEAR (plainValue (destinationState, reverbe::ParamID::bypass), 1.0f, 1.0e-3f);

    // Invalid state data must be ignored safely.
    const auto before = plainValue (destinationState, reverbe::ParamID::amount);
    const char garbage[] { "not xml" };
    destination.setStateInformation (garbage, static_cast<int> (sizeof (garbage)));
    CHECK_NEAR (plainValue (destinationState, reverbe::ParamID::amount), before, 1.0e-6f);
}

void testBusesAndHostBypass()
{
    reverbe::ReverbAudioProcessor processor;
    auto& state = processor.getValueTreeState();

    auto makeLayout = [] (juce::AudioChannelSet input, juce::AudioChannelSet output)
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (input);
        layout.outputBuses.add (output);
        return layout;
    };

    CHECK (processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::mono(),
                                                         juce::AudioChannelSet::mono())));
    CHECK (processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::stereo(),
                                                         juce::AudioChannelSet::stereo())));
    CHECK (! processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::stereo(),
                                                            juce::AudioChannelSet::mono())));
    CHECK (! processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::mono(),
                                                            juce::AudioChannelSet::stereo())));
    CHECK (! processor.isBusesLayoutSupported (makeLayout (juce::AudioChannelSet::create5point1(),
                                                            juce::AudioChannelSet::create5point1())));

    processor.prepareToPlay (48000.0, 512);
    setPlainValue (state, reverbe::ParamID::amount, 10.0f);
    setPlainValue (state, reverbe::ParamID::mode, 1.0f);

    auto* hostBypass = processor.getBypassParameter();
    CHECK (hostBypass != nullptr);

    if (hostBypass == nullptr)
        return;

    hostBypass->setValueNotifyingHost (1.0f);
    CHECK (state.getRawParameterValue (reverbe::ParamID::bypass)->load() > 0.5f);

    juce::MidiBuffer midi;

    // Let the 10 ms bypass crossfade finish.
    for (int i = 0; i < 3; ++i)
    {
        juce::AudioBuffer<float> settle (2, 512);
        settle.clear();
        processor.processBlock (settle, midi);
    }

    juce::AudioBuffer<float> buffer (2, 4096);
    fillSine (buffer, 48000.0, 330.0, 0.25f, 2000.0);
    juce::AudioBuffer<float> original;
    original.makeCopyOf (buffer);

    processor.processBlock (buffer, midi);
    CHECK_NEAR (worstDifference (buffer, original), 0.0f, 1.0e-7f);

    // Leaving host bypass restores the wet signal.
    hostBypass->setValueNotifyingHost (0.0f);
    CHECK (state.getRawParameterValue (reverbe::ParamID::bypass)->load() < 0.5f);

    juce::AudioBuffer<float> tail (2, 96000);
    fillSine (tail, 48000.0, 440.0, 0.1f, 2000.0);
    processor.processBlock (tail, midi);

    juce::AudioBuffer<float> dryReference;
    dryReference.makeCopyOf (tail);
    fillSine (dryReference, 48000.0, 440.0, 0.1f, 2000.0);
    CHECK (worstDifference (tail, dryReference) > 0.001f);
}

void testBypassAndZeroAmountTransparency()
{
    // 1. Bypass at the engine level: after reset the output is the untouched dry input.
    {
        reverbe::dsp::ReverbEngine engine;
        engine.prepare (48000.0, 512);

        reverbe::dsp::EngineParams params;
        params.amount = 1.0f;
        params.mode = 1;
        params.bypassed = true;
        engine.setParameters (params);
        engine.reset();

        juce::AudioBuffer<float> buffer (2, 4096);

        for (int channel = 0; channel < 2; ++channel)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                buffer.setSample (channel, i, 0.7f * std::sin (0.037f * static_cast<float> (i) + 0.3f * channel));

        juce::AudioBuffer<float> original;
        original.makeCopyOf (buffer);

        engine.process (buffer);
        CHECK_NEAR (worstDifference (buffer, original), 0.0f, 1.0e-7f);
    }

    // 2. Zero reverb amount is also fully transparent below the safety knee.
    {
        reverbe::dsp::ReverbEngine engine;
        engine.prepare (48000.0, 512);

        reverbe::dsp::EngineParams params;
        params.amount = 0.0f;
        params.mode = 2;
        params.bypassed = false;
        engine.setParameters (params);
        engine.reset();

        juce::AudioBuffer<float> buffer (2, 4096);
        fillSine (buffer, 48000.0, 523.25, 0.6f);

        juce::AudioBuffer<float> original;
        original.makeCopyOf (buffer);

        engine.process (buffer);
        CHECK_NEAR (worstDifference (buffer, original), 0.0f, 1.0e-7f);
    }

    // 3. Un-bypassing mid-stream is smooth: no huge step when the wet path returns.
    {
        reverbe::dsp::ReverbEngine engine;
        engine.prepare (48000.0, 512);

        reverbe::dsp::EngineParams params;
        params.amount = 0.8f;
        params.mode = 1;
        params.bypassed = true;
        engine.setParameters (params);
        engine.reset();

        juce::AudioBuffer<float> first (2, 4800);
        fillSine (first, 48000.0, 440.0, 0.2f);
        engine.process (first);

        params.bypassed = false;
        engine.setParameters (params);

        juce::AudioBuffer<float> second (2, 4096);
        fillSine (second, 48000.0, 440.0, 0.2f, 4800.0);
        engine.process (second);

        auto maxJump = 0.0f;

        for (int i = 1; i < second.getNumSamples(); ++i)
            maxJump = juce::jmax (maxJump, std::abs (second.getSample (0, i) - second.getSample (0, i - 1)));

        CHECK (maxJump < 0.25f); // the 440 Hz sine itself steps by about 0.012 per sample
        CHECK (second.getMagnitude (0, second.getNumSamples()) > 0.05f);
    }
}

void testImpulseTailAndStereoWidth()
{
    constexpr double sampleRate = 48000.0;
    const auto response = renderImpulseResponse (1, sampleRate, 3.0, 1.0f);

    CHECK (response.size() == 144000);
    CHECK (response[0] > 0.25f); // the dry impulse passes through at the full amount setting

    // There is a clear, finite reverb tail well after the impulse.
    const auto earlyTail = rmsInRange (response, sampleRate, 0.10, 0.50);
    const auto laterTail = rmsInRange (response, sampleRate, 0.60, 1.20);
    CHECK (earlyTail > 0.0018f);
    CHECK (laterTail > 0.0005f);
    CHECK (laterTail < earlyTail); // the tail decays

    bool allFinite = true;
    auto peak = 0.0f;

    for (const auto sample : response)
    {
        allFinite = allFinite && std::isfinite (sample);
        peak = juce::jmax (peak, std::abs (sample));
    }

    CHECK (allFinite);
    CHECK (peak <= 1.0001f);
    CHECK (peak > 0.3f);

    // Left and right channels must not be identical: the tank is genuinely stereo.
    reverbe::dsp::ReverbEngine engine;
    engine.prepare (sampleRate, 512);
    reverbe::dsp::EngineParams params;
    params.amount = 1.0f;
    params.mode = 1;
    engine.setParameters (params);
    engine.reset();

    juce::AudioBuffer<float> stereoBuffer (2, 24000);
    stereoBuffer.clear();
    stereoBuffer.setSample (0, 0, 0.5f);
    stereoBuffer.setSample (1, 0, 0.5f);
    engine.process (stereoBuffer);

    auto stereoDifference = 0.0f;

    for (int i = 1; i < stereoBuffer.getNumSamples(); ++i)
        stereoDifference += std::abs (stereoBuffer.getSample (0, i) - stereoBuffer.getSample (1, i));

    CHECK (stereoDifference > 0.1f);
}

void testModesAreDistinct()
{
    constexpr double sampleRate = 48000.0;
    const auto spring = renderImpulseResponse (0, sampleRate, 3.0, 1.0f);
    const auto hall   = renderImpulseResponse (1, sampleRate, 3.0, 1.0f);
    const auto plate  = renderImpulseResponse (2, sampleRate, 3.0, 1.0f);

    // Each voicing produces a clearly different impulse response.
    CHECK (meanAbsoluteDifference (spring, hall) > 0.0003f);
    CHECK (meanAbsoluteDifference (hall, plate) > 0.0003f);
    CHECK (meanAbsoluteDifference (spring, plate) > 0.0002f);

    // Hall is the longest tail, and its late energy outlasts the shorter Spring tank.
    const auto springLate = rmsInRange (spring, sampleRate, 1.0, 2.0);
    const auto hallLate   = rmsInRange (hall, sampleRate, 1.0, 2.0);
    const auto plateLate  = rmsInRange (plate, sampleRate, 1.0, 2.0);
    CHECK (hallLate > springLate * 1.5f);
    CHECK (hallLate > plateLate * 1.25f);
    CHECK (plateLate > 0.00002f);
    CHECK (springLate > 0.0f);

    // Every mode stays finite and bounded.
    for (const auto* mode : { &spring, &hall, &plate })
    {
        bool finite = true;

        for (const auto sample : *mode)
            finite = finite && std::isfinite (sample);

        CHECK (finite);
    }
}

void testTailDecay()
{
    constexpr double sampleRate = 48000.0;
    const auto hall = renderImpulseResponse (1, sampleRate, 9.0, 1.0f);

    const auto early = rmsInRange (hall, sampleRate, 0.10, 0.30);
    const auto late  = rmsInRange (hall, sampleRate, 8.00, 8.80);

    CHECK (early > 0.001f);
    CHECK (late < early * 0.02f); // more than 34 dB of decay after 8 seconds

    const auto spring = renderImpulseResponse (0, sampleRate, 5.0, 1.0f);
    const auto springEnd = rmsInRange (spring, sampleRate, 4.20, 4.80);
    const auto springStart = rmsInRange (spring, sampleRate, 0.10, 0.30);
    CHECK (springEnd < springStart * 0.01f);
}

void testStabilityAcrossSampleRates()
{
    for (const auto sampleRate : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        for (int mode = 0; mode < reverbe::dsp::ReverbEngine::numModes; ++mode)
        {
            reverbe::dsp::ReverbEngine engine;
            engine.prepare (sampleRate, 512);

            reverbe::dsp::EngineParams params;
            params.amount = 1.0f;
            params.mode = mode;
            params.bypassed = false;
            engine.setParameters (params);
            engine.reset();

            const auto blockSize = 1024;
            const auto numBlocks = static_cast<int> (std::round (sampleRate * 0.35 / blockSize));
            bool finite = true;
            auto peak = 0.0f;

            for (int block = 0; block < numBlocks; ++block)
            {
                juce::AudioBuffer<float> buffer (2, blockSize);

                for (int channel = 0; channel < 2; ++channel)
                {
                    for (int i = 0; i < blockSize; ++i)
                    {
                        const auto n = static_cast<float> (block * blockSize + i);
                        const auto value = 0.34f * std::sin (0.071f * n + 0.4f * static_cast<float> (channel))
                                           + 0.22f * std::sin (0.173f * n + 0.9f)
                                           + 0.12f * std::sin (0.011f * n);
                        buffer.setSample (channel, i, value);
                    }
                }

                // Exercise live mode changes while running.
                if (block == numBlocks / 3)
                {
                    params.mode = (mode + 1) % reverbe::dsp::ReverbEngine::numModes;
                    engine.setParameters (params);
                }
                else if (block == (2 * numBlocks) / 3)
                {
                    params.mode = (mode + 2) % reverbe::dsp::ReverbEngine::numModes;
                    engine.setParameters (params);
                }

                engine.process (buffer);

                for (int channel = 0; channel < 2; ++channel)
                {
                    for (int i = 0; i < blockSize; ++i)
                    {
                        const auto sample = buffer.getSample (channel, i);
                        finite = finite && std::isfinite (sample);
                        peak = juce::jmax (peak, std::abs (sample));
                    }
                }
            }

            CHECK (finite);
            CHECK (peak <= 1.0001f);
            CHECK (peak > 0.05f);
            CHECK (engine.isPrepared());
            CHECK_NEAR (engine.getSampleRate(), sampleRate, 1.0e-6);
        }
    }
}

void testAmountControlAndBypassInProcessor()
{
    // A processor-level sanity check: amount 0 is dry, amount 10 produces a tail.
    reverbe::ReverbAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    auto& state = processor.getValueTreeState();
    setPlainValue (state, reverbe::ParamID::mode, 1.0f);
    setPlainValue (state, reverbe::ParamID::amount, 0.0f);

    juce::MidiBuffer midi;
    {
        juce::AudioBuffer<float> settle (2, 2048);
        settle.clear();
        processor.processBlock (settle, midi);
    }

    juce::AudioBuffer<float> dryTest (2, 4096);
    fillSine (dryTest, 48000.0, 262.0, 0.4f);
    juce::AudioBuffer<float> original;
    original.makeCopyOf (dryTest);
    processor.processBlock (dryTest, midi);
    CHECK_NEAR (worstDifference (dryTest, original), 0.0f, 1.0e-7f);

    setPlainValue (state, reverbe::ParamID::amount, 10.0f);
    {
        juce::AudioBuffer<float> settle (2, 2048);
        settle.clear();
        processor.processBlock (settle, midi);
    }

    juce::AudioBuffer<float> wetTest (2, 48000);
    wetTest.clear();
    wetTest.setSample (0, 0, 0.4f);
    wetTest.setSample (1, 0, 0.4f);
    processor.processBlock (wetTest, midi);

    double tailEnergy = 0.0;

    for (int i = 2400; i < 24000; ++i)
    {
        const auto sample = static_cast<double> (wetTest.getSample (0, i));
        tailEnergy += sample * sample;
    }

    CHECK (tailEnergy > 1.0e-4);

    // No reverb must ever come out when the pedal is bypassed.
    auto* hostBypass = processor.getBypassParameter();
    CHECK (hostBypass != nullptr);

    if (hostBypass != nullptr)
    {
        hostBypass->setValueNotifyingHost (1.0f);

        for (int i = 0; i < 3; ++i)
        {
            juce::AudioBuffer<float> settle (2, 2048);
            settle.clear();
            processor.processBlock (settle, midi);
        }

        juce::AudioBuffer<float> bypassed (2, 4096);
        fillSine (bypassed, 48000.0, 1000.0, 0.2f);
        juce::AudioBuffer<float> reference;
        reference.makeCopyOf (bypassed);
        processor.processBlock (bypassed, midi);
        CHECK_NEAR (worstDifference (bypassed, reference), 0.0f, 1.0e-7f);
    }
}

void testMonoProcessingAndSilence()
{
    // Mono buffers must work and must stay silent for silent input.
    reverbe::dsp::ReverbEngine engine;
    engine.prepare (48000.0, 512);

    reverbe::dsp::EngineParams params;
    params.amount = 1.0f;
    params.mode = 1;
    engine.setParameters (params);
    engine.reset();

    juce::AudioBuffer<float> silence (1, 4096);
    silence.clear();
    engine.process (silence);
    CHECK_NEAR (silence.getMagnitude (0, silence.getNumSamples()), 0.0f, 1.0e-7f);

    juce::AudioBuffer<float> mono (1, 48000);
    mono.clear();
    mono.setSample (0, 0, 0.5f);
    engine.process (mono);

    double tailEnergy = 0.0;

    for (int i = 2400; i < 24000; ++i)
    {
        const auto sample = static_cast<double> (mono.getSample (0, i));
        tailEnergy += sample * sample;
    }

    CHECK (tailEnergy > 1.0e-4);

    bool finite = true;
    auto peak = 0.0f;

    for (int i = 0; i < mono.getNumSamples(); ++i)
    {
        const auto sample = mono.getSample (0, i);
        finite = finite && std::isfinite (sample);
        peak = juce::jmax (peak, std::abs (sample));
    }

    CHECK (finite);
    CHECK (peak <= 1.0001f);
}
} // namespace

//==============================================================================
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    const std::vector<std::pair<juce::String, std::function<void()>>> tests {
        { "Metadata, parameters and reduced editor size", testMetadataParametersAndEditor },
        { "APVTS state round trip", testStateRoundTrip },
        { "Buses and host bypass parameter", testBusesAndHostBypass },
        { "Bypass and zero-amount transparency", testBypassAndZeroAmountTransparency },
        { "Impulse tail, decay and stereo width", testImpulseTailAndStereoWidth },
        { "Spring, Hall and Plate are distinct", testModesAreDistinct },
        { "Long tail decay", testTailDecay },
        { "Stability across sample rates and mode switches", testStabilityAcrossSampleRates },
        { "Amount control and bypass in the processor", testAmountControlAndBypassInProcessor },
        { "Mono processing and silence", testMonoProcessingAndSilence }
    };

    std::cout << "Reverbe " << reverbe::versionString << " smoke tests\n";
    std::cout << "----------------------------------------\n";

    auto failedTests = 0;

    for (const auto& [name, function] : tests)
    {
        currentTestFailures = 0;
        function();

        if (currentTestFailures == 0)
        {
            std::cout << "PASS  " << name << "\n";
        }
        else
        {
            ++failedTests;
            std::cout << "FAIL  " << name << " (" << currentTestFailures << " failure(s))\n";
        }
    }

    std::cout << "----------------------------------------\n";

    if (failedTests > 0)
    {
        std::cout << failedTests << " test(s) failed\n";
        return 1;
    }

    std::cout << "All " << tests.size() << " tests passed\n";
    return 0;
}
