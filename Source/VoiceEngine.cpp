#include "VoiceEngine.h"
#include <cmath>

static float dbToLinear(float db) noexcept
{
    return std::pow(10.0f, db / 20.0f);
}

void VoiceEngine::prepare(double newSampleRate, int, int newNumChannels)
{
    sampleRate  = newSampleRate;
    numChannels = juce::jmin(2, newNumChannels);
    reset();
}

void VoiceEngine::reset()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        lowShelfState[ch]  = {};
        midBellState[ch]   = {};
        highShelfState[ch] = {};
        satDcState[ch]     = 0.0f;
        compRmsState[ch]   = 0.0f;
    }
}

// --- Biquad filter builders ---

void VoiceEngine::makeLowShelf(float freq, float gainDb, BiquadCoeffs& c) const noexcept
{
    const float A     = std::pow(10.0f, gainDb / 40.0f);
    const float omega = 2.0f * juce::MathConstants<float>::pi * freq / (float)sampleRate;
    const float sinO  = std::sin(omega);
    const float cosO  = std::cos(omega);
    const float beta  = std::sqrt(A) / 1.0f;  // S=1 shelf slope

    const float b0 =  A * ((A + 1) - (A - 1) * cosO + beta * sinO);
    const float b1 =  2.0f * A * ((A - 1) - (A + 1) * cosO);
    const float b2 =  A * ((A + 1) - (A - 1) * cosO - beta * sinO);
    const float a0 =       (A + 1) + (A - 1) * cosO + beta * sinO;
    const float a1 = -2.0f *       ((A - 1) + (A + 1) * cosO);
    const float a2 =               (A + 1) + (A - 1) * cosO - beta * sinO;

    c.b0 = b0/a0; c.b1 = b1/a0; c.b2 = b2/a0;
    c.a1 = a1/a0; c.a2 = a2/a0;
}

void VoiceEngine::makeHighShelf(float freq, float gainDb, BiquadCoeffs& c) const noexcept
{
    const float A     = std::pow(10.0f, gainDb / 40.0f);
    const float omega = 2.0f * juce::MathConstants<float>::pi * freq / (float)sampleRate;
    const float sinO  = std::sin(omega);
    const float cosO  = std::cos(omega);
    const float beta  = std::sqrt(A) / 1.0f;

    const float b0 =  A * ((A + 1) + (A - 1) * cosO + beta * sinO);
    const float b1 = -2.0f * A * ((A - 1) + (A + 1) * cosO);
    const float b2 =  A * ((A + 1) + (A - 1) * cosO - beta * sinO);
    const float a0 =       (A + 1) - (A - 1) * cosO + beta * sinO;
    const float a1 =  2.0f *       ((A - 1) - (A + 1) * cosO);
    const float a2 =               (A + 1) - (A - 1) * cosO - beta * sinO;

    c.b0 = b0/a0; c.b1 = b1/a0; c.b2 = b2/a0;
    c.a1 = a1/a0; c.a2 = a2/a0;
}

void VoiceEngine::makePeakEQ(float freq, float gainDb, float q, BiquadCoeffs& c) const noexcept
{
    const float A     = std::pow(10.0f, gainDb / 40.0f);
    const float omega = 2.0f * juce::MathConstants<float>::pi * freq / (float)sampleRate;
    const float sinO  = std::sin(omega);
    const float cosO  = std::cos(omega);
    const float alpha = sinO / (2.0f * q);

    const float b0 =  1.0f + alpha * A;
    const float b1 = -2.0f * cosO;
    const float b2 =  1.0f - alpha * A;
    const float a0 =  1.0f + alpha / A;
    const float a1 = -2.0f * cosO;
    const float a2 =  1.0f - alpha / A;

    c.b0 = b0/a0; c.b1 = b1/a0; c.b2 = b2/a0;
    c.a1 = a1/a0; c.a2 = a2/a0;
}

float VoiceEngine::processBiquad(float x, BiquadState& s, const BiquadCoeffs& c) const noexcept
{
    const float y = c.b0 * x + s.s1;
    s.s1 = c.b1 * x - c.a1 * y + s.s2;
    s.s2 = c.b2 * x - c.a2 * y;
    return y;
}

// --- Main process ---

void VoiceEngine::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();

    // --- Calculate coefficients once per block ---

    // Input/output gain
    const float inputGainLin  = dbToLinear(inputGainDb);
    const float outputGainLin = dbToLinear(outputGainDb);

    // EQ coefficients
    BiquadCoeffs lowCoeffs, midCoeffs, highCoeffs;
    if (eqEnabled)
    {
        makeLowShelf (200.0f,   lowGainDb,  lowCoeffs);
        makePeakEQ   (midFreq,  midGainDb,  0.7f, midCoeffs);
        makeHighShelf(8000.0f,  highGainDb, highCoeffs);
    }

    // Saturation — asymmetric waveshaper operating point offset
    // Generates 2nd harmonic (even) by shifting centre point before tanh
    // drive=0: transparent, drive=1: obvious tube colour
    const float driveAmt   = satDrive * 3.0f;         // max 3x drive
    const float biasOffset = satDrive * 0.25f;         // operating point shift — generates 2nd harmonic
    const float tanhOffset = std::tanh(biasOffset * driveAmt);
    const float satBlend   = satDrive * 0.6f;          // wet/dry blend — never fully replaces signal

    for (int n = 0; n < numSamples; ++n)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float x = buffer.getSample(ch, n);

            // --- Input gain ---
            x *= inputGainLin;

            // --- Tube saturation ---
            // Asymmetric waveshaper: bias offset before tanh generates even harmonics
            // Subtracting tanhOffset removes DC component introduced by the offset
            if (satEnabled)
            {
                float driven = (x + biasOffset) * (1.0f + driveAmt);
                float shaped = std::tanh(driven) - tanhOffset;
                shaped /= (1.0f + driveAmt);  // normalise gain
                x = x * (1.0f - satBlend) + shaped * satBlend;

                // DC blocking filter on saturation output
                float dcOut = x - satDcState[ch];
                satDcState[ch] = x - dcOut * 0.9999f;
                x = dcOut;
            }

            // --- EQ ---
            if (eqEnabled)
            {
                x = processBiquad(x, lowShelfState[ch],  lowCoeffs);
                x = processBiquad(x, midBellState[ch],   midCoeffs);
                x = processBiquad(x, highShelfState[ch], highCoeffs);
            }

            // --- Compressor ---
            if (compEnabled && comp > 0.001f)
            {
                // RMS envelope follower — attack fast, release program dependent
                const float attackCoeff  = std::exp(-1.0f / (0.010f * (float)sampleRate));
                const float releaseCoeff = std::exp(-1.0f / (0.150f * (float)sampleRate));

                const float x2   = x * x;
                const float coeff = (x2 > compRmsState[ch]) ? attackCoeff : releaseCoeff;
                compRmsState[ch] = coeff * compRmsState[ch] + (1.0f - coeff) * x2;

                const float env = std::sqrt(compRmsState[ch] + 1e-8f);

                // Gain — comp=0 transparent, comp=1 heavy
                // env > threshold: apply gain reduction proportional to comp amount
                const float threshold = 0.25f - comp * 0.15f;  // threshold drops as comp increases
                const float gainReduction = 1.0f / juce::jmax(env / juce::jmax(threshold, 0.01f), 1.0f);
                const float smoothGain = 1.0f - comp * (1.0f - gainReduction) * 0.7f;

                x *= smoothGain;
            }

            // --- Output gain ---
            x *= outputGainLin;

            buffer.setSample(ch, n, x);
        }
    }
}
