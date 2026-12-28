#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <vector>

namespace reverbe::dsp
{
//==============================================================================
/** Plain snapshot of the pedal controls in DSP units. */
struct EngineParams
{
    float amount   = 0.5f;  // 0 = dry only, 1 = full reverb amount
    int   mode     = 1;     // 0 = Spring, 1 = Hall, 2 = Plate
    bool  bypassed = false; // true = true bypass (dry only)
};

//==============================================================================
/**
    Stereo algorithmic reverb built around damped parallel comb filters and
    input diffusion allpasses.

    Three distinct voicings share the same topology:

    - Spring: short tank-style decay, mid-forward band limiting, lively
      modulation and a dispersed input.
    - Hall: long concert-hall decay, gentle damping, wide stereo tank and a
      noticeable pre-delay.
    - Plate: bright, dense decay with fast input diffusion, short pre-delay and
      a polished high end.

    Every audible mode change, amount change and bypass change is smoothed, so
    the pedal can be switched live without clicks. In bypass the processor
    returns the dry input bit-for-bit.
*/
class ReverbEngine
{
public:
    static constexpr int maxChannels   = 2;
    static constexpr int numCombs      = 8;
    static constexpr int numAllpasses  = 4;
    static constexpr int numModes      = 3;

    ReverbEngine() = default;

    /** Allocates all delay lines and resets the state. Real-time safe afterwards. */
    void prepare (double newSampleRate, int maximumBlockSize);

    /** Clears the reverb tanks and snaps all smoothed values to their targets. */
    void reset();

    /** Sets target control values. Changes are smoothed internally. */
    void setParameters (const EngineParams& newParams) noexcept;

    /** Processes the buffer in place. Supports mono and stereo buffers. */
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    double getSampleRate() const noexcept { return sampleRate; }
    bool isPrepared() const noexcept      { return prepared; }
private:
    //==========================================================================
    struct DelayLine
    {
        std::vector<float> data;
        int writeIndex = 0;

        void allocate (int numSamples);
        void clear() noexcept;
        void push (float sample) noexcept;
        float read (float delayInSamples) const noexcept;
    };

    struct CombFilter
    {
        DelayLine line;
        float baseDelay       = 64.0f;
        float baseDelayTarget = 64.0f;
        float feedback        = 0.0f;
        float feedbackTarget  = 0.0f;
        float lowpassState    = 0.0f;
        double modulationPhase = 0.0;
    };

    struct AllpassFilter
    {
        DelayLine line;
        float delaySamples = 64.0f;
    };

    struct ChannelState
    {
        std::array<CombFilter, numCombs> combs;
        std::array<AllpassFilter, numAllpasses> allpasses;
        DelayLine preDelayLine;

        float inputHighpassState = 0.0f;
        float inputLowpassState  = 0.0f;
        float outputHighpassState = 0.0f;
        float outputLowpassState  = 0.0f;
        float dcInput = 0.0f;
        float dcOutput = 0.0f;
        double modulationPhase = 0.0;
    };

    struct ModeTargets
    {
        float rt60            = 4.6f;
        float damping         = 0.32f;
        float preDelayMs      = 24.0f;
        float inputHpHz       = 70.0f;
        float inputLpHz       = 9500.0f;
        float outputHpHz      = 65.0f;
        float outputLpHz      = 8200.0f;
        float modulationMs    = 0.35f;
        float modulationRateHz = 0.37f;
        float outputGain      = 1.0f;
        float allpassCoeff    = 0.62f;
    };

    void updateModeTargets (int newMode) noexcept;
    void resetDspState() noexcept;
    static ModeTargets targetsForMode (int modeIndex) noexcept;

    double sampleRate = 48000.0;
    bool prepared = false;
    int activeMode = 0;
    int activeChannels = 0;

    std::array<ChannelState, maxChannels> channels {};

    // Per-mode smoothed values.
    float dampingCurrent       = 0.32f;
    float dampingTarget        = 0.32f;
    float preDelayCurrent      = 0.0f;
    float preDelayTarget       = 0.0f;
    float inputHpCurrent       = 0.0f;
    float inputHpTarget        = 0.0f;
    float inputLpCurrent       = 0.0f;
    float inputLpTarget        = 0.0f;
    float outputHpCurrent      = 0.0f;
    float outputHpTarget       = 0.0f;
    float outputLpCurrent      = 0.0f;
    float outputLpTarget       = 0.0f;
    float modulationDepthCurrent = 0.0f;
    float modulationDepthTarget  = 0.0f;
    float outputGainCurrent    = 1.0f;
    float outputGainTarget     = 1.0f;
    float allpassCoeffCurrent  = 0.62f;
    float allpassCoeffTarget   = 0.62f;
    float modulationRateHz     = 0.37f;

    /** One-pole coefficient used for all mode-change smoothing (about 30 ms). */
    float modeSmoothingCoeff = 0.001f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> amountSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassSmoothed;

    JUCE_LEAK_DETECTOR (ReverbEngine)
};
} // namespace reverbe::dsp
