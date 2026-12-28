#include "dsp/ReverbEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace reverbe::dsp
{
namespace
{
constexpr float kPi    = juce::MathConstants<float>::pi;
constexpr float kTwoPi = juce::MathConstants<float>::twoPi;

constexpr float kFeedbackCeiling = 0.985f;
constexpr float kInputScale      = 1.60f;
constexpr float kMaxPreDelayMs   = 30.0f;
constexpr int   kStereoSpread    = 23;

// Tank lengths at 44.1 kHz. They are scaled to the actual sample rate in prepare().
constexpr int kCombTunings[3][ReverbEngine::numCombs]
{
    { 941, 1009, 1063, 1117, 1181, 1237, 1291, 1361 }, // Spring: shorter, tighter
    { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 }, // Hall: long and wide
    { 1049, 1103, 1151, 1201, 1249, 1301, 1361, 1423 }  // Plate: short and dense
};

constexpr int kAllpassTunings[ReverbEngine::numAllpasses] { 556, 441, 341, 225 };

inline float clampUnit (float value) noexcept
{
    return juce::jlimit (0.0f, 1.0f, value);
}

inline float onePoleCoefficient (float frequencyHz, double sr) noexcept
{
    const auto clampedHz = juce::jlimit (5.0f, static_cast<float> (sr) * 0.45f, frequencyHz);
    return 1.0f - std::exp (-kTwoPi * clampedHz / static_cast<float> (sr));
}

/** Transparent below the knee, then smoothly saturating towards 1.0. */
inline float softLimit (float x) noexcept
{
    constexpr float knee = 0.94f;
    constexpr float room = 1.0f - knee;

    const auto magnitude = std::abs (x);

    if (magnitude <= knee)
        return x;

    const auto limited = knee + room * std::tanh ((magnitude - knee) / room);
    return std::copysign (limited, x);
}
} // namespace

//==============================================================================
void ReverbEngine::DelayLine::allocate (int numSamples)
{
    data.assign (static_cast<size_t> (juce::jmax (8, numSamples)), 0.0f);
    writeIndex = 0;
}

void ReverbEngine::DelayLine::clear() noexcept
{
    std::fill (data.begin(), data.end(), 0.0f);
    writeIndex = 0;
}

void ReverbEngine::DelayLine::push (float sample) noexcept
{
    data[static_cast<size_t> (writeIndex)] = sample;

    if (++writeIndex >= static_cast<int> (data.size()))
        writeIndex = 0;
}

float ReverbEngine::DelayLine::read (float delayInSamples) const noexcept
{
    const auto dataSize = static_cast<int> (data.size());
    const auto size = static_cast<double> (dataSize);
    const auto delay = static_cast<double> (juce::jlimit (1.0f, static_cast<float> (dataSize) - 2.0f, delayInSamples));

    // Use double precision here: with float the fractional delay can wrap to
    // exactly "size" and index past the end of the buffer.
    auto position = std::fmod (static_cast<double> (writeIndex) - delay, size);

    if (position < 0.0)
        position += size;

    if (position >= size)
        position -= size;

    const auto index0 = static_cast<int> (position) % dataSize;
    const auto index1 = (index0 + 1) % dataSize;
    const auto fraction = static_cast<float> (position - static_cast<double> (static_cast<int> (position)));

    const auto a = data[static_cast<size_t> (index0)];
    const auto b = data[static_cast<size_t> (index1)];
    return a + (b - a) * fraction;
}


//==============================================================================
ReverbEngine::ModeTargets ReverbEngine::targetsForMode (int modeIndex) noexcept
{
    ModeTargets spec;

    switch (modeIndex)
    {
        case 0: // Spring
            spec.rt60             = 1.85f;
            spec.damping          = 0.50f;
            spec.preDelayMs       = 2.0f;
            spec.inputHpHz        = 175.0f;
            spec.inputLpHz        = 5200.0f;
            spec.outputHpHz       = 185.0f;
            spec.outputLpHz       = 5600.0f;
            spec.modulationMs     = 0.52f;
            spec.modulationRateHz = 0.61f;
            spec.outputGain       = 1.08f;
            spec.allpassCoeff     = 0.58f;
            break;

        case 2: // Plate
            spec.rt60             = 2.55f;
            spec.damping          = 0.19f;
            spec.preDelayMs       = 8.0f;
            spec.inputHpHz        = 95.0f;
            spec.inputLpHz        = 12000.0f;
            spec.outputHpHz       = 95.0f;
            spec.outputLpHz       = 11000.0f;
            spec.modulationMs     = 0.22f;
            spec.modulationRateHz = 0.53f;
            spec.outputGain       = 1.02f;
            spec.allpassCoeff     = 0.70f;
            break;

        case 1: // Hall
        default:
            spec.rt60             = 4.80f;
            spec.damping          = 0.32f;
            spec.preDelayMs       = 24.0f;
            spec.inputHpHz        = 70.0f;
            spec.inputLpHz        = 9500.0f;
            spec.outputHpHz       = 65.0f;
            spec.outputLpHz       = 8200.0f;
            spec.modulationMs     = 0.35f;
            spec.modulationRateHz = 0.37f;
            spec.outputGain       = 1.00f;
            spec.allpassCoeff     = 0.62f;
            break;
    }

    return spec;
}

//==============================================================================
void ReverbEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    juce::ignoreUnused (maximumBlockSize);

    sampleRate = juce::jlimit (8000.0, 384000.0, newSampleRate);
    const auto scale = static_cast<float> (sampleRate / 44100.0);
    const auto sr    = static_cast<float> (sampleRate);

    const auto maxCombTuning = static_cast<float> (kCombTunings[1][numCombs - 1]);
    const auto combBufferSize = static_cast<int> (std::ceil (maxCombTuning * scale + kStereoSpread
                                                             + 0.004f * sr + 64.0f));
    const auto allpassBufferSize = static_cast<int> (std::ceil (static_cast<float> (kAllpassTunings[0]) * scale
                                                                + kStereoSpread + 32.0f));
    const auto preDelayBufferSize = static_cast<int> (std::ceil ((kMaxPreDelayMs * 0.001f + 0.005f) * sr));

    for (int channel = 0; channel < maxChannels; ++channel)
    {
        auto& state = channels[static_cast<size_t> (channel)];

        for (int i = 0; i < numCombs; ++i)
            state.combs[static_cast<size_t> (i)].line.allocate (combBufferSize);

        for (int i = 0; i < numAllpasses; ++i)
            state.allpasses[static_cast<size_t> (i)].line.allocate (allpassBufferSize);

        state.preDelayLine.allocate (preDelayBufferSize);

        for (int i = 0; i < numAllpasses; ++i)
        {
            auto& allpass = state.allpasses[static_cast<size_t> (i)];
            allpass.delaySamples = static_cast<float> (kAllpassTunings[i]) * scale
                                   + (channel == 1 ? static_cast<float> (kStereoSpread) : 0.0f);
        }
    }

    // A 30 ms time constant suits every mode-change smoothing update.
    modeSmoothingCoeff = 1.0f - std::exp (-1.0f / (0.030f * sr));

    amountSmoothed.reset (sampleRate, 0.025);
    bypassSmoothed.reset (sampleRate, 0.010);
    amountSmoothed.setCurrentAndTargetValue (0.5f);
    bypassSmoothed.setCurrentAndTargetValue (0.0f);

    activeMode = -1;
    updateModeTargets (1);

    prepared = true;
    resetDspState();
}

//==============================================================================
void ReverbEngine::resetDspState() noexcept
{
    for (auto& channel : channels)
    {
        for (auto& comb : channel.combs)
        {
            comb.line.clear();
            comb.lowpassState = 0.0f;
            comb.baseDelay = comb.baseDelayTarget;
            comb.feedback = comb.feedbackTarget;
            comb.modulationPhase = 0.0;
        }

        for (auto& allpass : channel.allpasses)
            allpass.line.clear();

        channel.preDelayLine.clear();
        channel.inputHighpassState = 0.0f;
        channel.inputLowpassState = 0.0f;
        channel.outputHighpassState = 0.0f;
        channel.outputLowpassState = 0.0f;
        channel.dcInput = 0.0f;
        channel.dcOutput = 0.0f;
        channel.modulationPhase = 0.0;
    }

    channels[1].modulationPhase = 0.27;

    dampingCurrent        = dampingTarget;
    preDelayCurrent       = preDelayTarget;
    inputHpCurrent        = inputHpTarget;
    inputLpCurrent        = inputLpTarget;
    outputHpCurrent       = outputHpTarget;
    outputLpCurrent       = outputLpTarget;
    modulationDepthCurrent = modulationDepthTarget;
    outputGainCurrent     = outputGainTarget;
    allpassCoeffCurrent   = allpassCoeffTarget;

    amountSmoothed.setCurrentAndTargetValue (amountSmoothed.getTargetValue());
    bypassSmoothed.setCurrentAndTargetValue (bypassSmoothed.getTargetValue());
}

void ReverbEngine::reset()
{
    if (prepared)
        resetDspState();
}

//==============================================================================
void ReverbEngine::updateModeTargets (int newMode) noexcept
{
    activeMode = juce::jlimit (0, numModes - 1, newMode);

    const auto spec  = targetsForMode (activeMode);
    const auto scale = static_cast<float> (sampleRate / 44100.0);
    const auto sr    = static_cast<float> (sampleRate);

    dampingTarget        = spec.damping;
    preDelayTarget       = spec.preDelayMs * 0.001f * sr;
    inputHpTarget        = onePoleCoefficient (spec.inputHpHz, sampleRate);
    inputLpTarget        = onePoleCoefficient (spec.inputLpHz, sampleRate);
    outputHpTarget       = onePoleCoefficient (spec.outputHpHz, sampleRate);
    outputLpTarget       = onePoleCoefficient (spec.outputLpHz, sampleRate);
    modulationDepthTarget = spec.modulationMs * 0.001f * sr;
    modulationRateHz     = spec.modulationRateHz;
    outputGainTarget     = spec.outputGain;
    allpassCoeffTarget   = spec.allpassCoeff;

    for (int channel = 0; channel < maxChannels; ++channel)
    {
        auto& state = channels[static_cast<size_t> (channel)];
        const auto spread = channel == 1 ? static_cast<float> (kStereoSpread) : 0.0f;

        for (int i = 0; i < numCombs; ++i)
        {
            auto& comb = state.combs[static_cast<size_t> (i)];
            comb.baseDelayTarget = static_cast<float> (kCombTunings[activeMode][i]) * scale + spread;

            const auto delaySeconds = comb.baseDelayTarget / sr;
            const auto feedback = std::pow (10.0, -3.0 * static_cast<double> (delaySeconds)
                                                  / static_cast<double> (spec.rt60));
            comb.feedbackTarget = static_cast<float> (juce::jlimit (0.0, static_cast<double> (kFeedbackCeiling),
                                                                    feedback));
        }
    }
}

void ReverbEngine::setParameters (const EngineParams& newParams) noexcept
{
    if (! prepared)
        return;

    amountSmoothed.setTargetValue (clampUnit (newParams.amount));
    bypassSmoothed.setTargetValue (newParams.bypassed ? 1.0f : 0.0f);

    const auto newMode = juce::jlimit (0, numModes - 1, newParams.mode);

    if (newMode != activeMode)
        updateModeTargets (newMode);
}

//==============================================================================
void ReverbEngine::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (! prepared || buffer.getNumSamples() == 0 || buffer.getNumChannels() == 0)
        return;

    const auto numSamples  = buffer.getNumSamples();
    const auto numChannels = juce::jmin (buffer.getNumChannels(), maxChannels);
    const auto sr          = static_cast<float> (sampleRate);

    const auto dcCoefficient = std::exp (-kTwoPi * 10.0f / sr);
    const auto smooth = modeSmoothingCoeff;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto amount = amountSmoothed.getNextValue();
        const auto bypass = bypassSmoothed.getNextValue();

        // Reverb amount behaves like a wet level control while the dry signal
        // stays present, which keeps the pedal natural at every setting.
        const auto wetMix  = amount * std::sqrt (amount) * 1.35f;
        const auto dryGain = 1.0f - 0.30f * amount;

        dampingCurrent        += smooth * (dampingTarget - dampingCurrent);
        preDelayCurrent       += smooth * (preDelayTarget - preDelayCurrent);
        inputHpCurrent        += smooth * (inputHpTarget - inputHpCurrent);
        inputLpCurrent        += smooth * (inputLpTarget - inputLpCurrent);
        outputHpCurrent       += smooth * (outputHpTarget - outputHpCurrent);
        outputLpCurrent       += smooth * (outputLpTarget - outputLpCurrent);
        modulationDepthCurrent += smooth * (modulationDepthTarget - modulationDepthCurrent);
        outputGainCurrent     += smooth * (outputGainTarget - outputGainCurrent);
        allpassCoeffCurrent   += smooth * (allpassCoeffTarget - allpassCoeffCurrent);

        const auto phaseIncrement = static_cast<double> (modulationRateHz) / sampleRate;
        const auto preDelaySamples = preDelayCurrent + 1.0f;

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto& state = channels[static_cast<size_t> (channel)];
            const auto dry = buffer.getSample (channel, sample);

            // Input conditioning: remove DC, trim lows and highs according to mode.
            const auto dcBlocked = dry - state.dcInput + dcCoefficient * state.dcOutput;
            state.dcInput = dry;
            state.dcOutput = dcBlocked;

            state.inputHighpassState += inputHpCurrent * (dcBlocked - state.inputHighpassState);
            auto input = dcBlocked - state.inputHighpassState;

            state.inputLowpassState += inputLpCurrent * (input - state.inputLowpassState);
            input = state.inputLowpassState;

            // Pre-delay gives the ear a moment of dry direct sound before the tail.
            auto diffused = state.preDelayLine.read (preDelaySamples);
            state.preDelayLine.push (input);

            // Schroeder allpass chain: smears transients into a dense wash.
            for (int i = 0; i < numAllpasses; ++i)
            {
                auto& allpass = state.allpasses[static_cast<size_t> (i)];
                const auto delayed = allpass.line.read (allpass.delaySamples);
                const auto output = -allpassCoeffCurrent * diffused + delayed;
                allpass.line.push (diffused + allpassCoeffCurrent * output);
                diffused = output;
            }

            const auto combInput = diffused * kInputScale;
            auto combSum = 0.0f;

            // Parallel damped comb filters. Each comb has its own tuned delay and
            // feedback, and a slow, shallow modulation keeps the tail alive.
            for (int i = 0; i < numCombs; ++i)
            {
                auto& comb = state.combs[static_cast<size_t> (i)];

                comb.baseDelay += smooth * (comb.baseDelayTarget - comb.baseDelay);
                comb.feedback  += smooth * (comb.feedbackTarget - comb.feedback);

                const auto lfo = std::sin (kTwoPi * (static_cast<float> (comb.modulationPhase)
                                                     + 0.37f * static_cast<float> (i)));
                const auto readDelay = comb.baseDelay + modulationDepthCurrent * lfo;

                const auto delayed = comb.line.read (readDelay);

                // One-pole lowpass inside the feedback loop: high frequencies die first.
                comb.lowpassState = delayed * (1.0f - dampingCurrent)
                                    + comb.lowpassState * dampingCurrent;

                const auto output = delayed;
                comb.line.push (combInput + comb.lowpassState * comb.feedback);
                combSum += output;

                comb.modulationPhase += phaseIncrement;

                if (comb.modulationPhase >= 1.0)
                    comb.modulationPhase -= 1.0;
            }

            auto wet = combSum * (1.0f / static_cast<float> (numCombs));

            // Output colour: finish the mode's tone shaping before the wet gain.
            state.outputHighpassState += outputHpCurrent * (wet - state.outputHighpassState);
            wet -= state.outputHighpassState;

            state.outputLowpassState += outputLpCurrent * (wet - state.outputLowpassState);
            wet = state.outputLowpassState * outputGainCurrent;

            const auto active = softLimit (dry * dryGain + wet * wetMix);
            const auto output = active + (dry - active) * bypass;
            buffer.setSample (channel, sample, output);
        }
    }
}
} // namespace reverbe::dsp
