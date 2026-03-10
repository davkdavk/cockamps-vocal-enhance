#pragma once
#include <JuceHeader.h>

class VoiceEngine
{
public:
    void prepare(double newSampleRate, int maxBlockSize, int newNumChannels);
    void reset();
    void process(juce::AudioBuffer<float>& buffer);

    // Global
    float inputGainDb  = 0.0f;
    float outputGainDb = 0.0f;

    // Saturation
    bool  satEnabled = true;
    float satDrive   = 0.30f;

    // EQ
    bool  eqEnabled  = true;
    float lowGainDb  = 0.0f;
    float midGainDb  = 0.0f;
    float midFreq    = 1000.0f;
    float highGainDb = 0.0f;

    // Compressor
    bool  compEnabled = true;
    float comp = 0.30f;

private:
    struct BiquadState { float s1 = 0.0f, s2 = 0.0f; };
    struct BiquadCoeffs { float b0=0,b1=0,b2=0,a1=0,a2=0; };

    void makeLowShelf (float freq, float gainDb, BiquadCoeffs& c) const noexcept;
    void makeHighShelf(float freq, float gainDb, BiquadCoeffs& c) const noexcept;
    void makePeakEQ   (float freq, float gainDb, float q, BiquadCoeffs& c) const noexcept;
    float processBiquad(float x, BiquadState& s, const BiquadCoeffs& c) const noexcept;

    double sampleRate  = 48000.0;
    int    numChannels = 2;

    // EQ filter states — per channel
    BiquadState lowShelfState[2];
    BiquadState midBellState[2];
    BiquadState highShelfState[2];

    // Saturation bias state — DC offset filter to remove bias artefact
    float satDcState[2] = {};

    // Compressor state
    float compRmsState[2]   = {};   // RMS detector state
};
