# AGENTS.md — Cockamps Vocal Channel Strip VST3

---

## READ THIS FIRST

Read this entire file before touching any code. After every change rebuild and reinstall:
```bash
rm -rf build && ./build-linux.sh && cp -r build/**/CockVoice.vst3 ~/.vst3/
```
Do not ask for confirmation on routine tasks. Only pause for irreversible changes
(plugin IDs, parameter tree restructure, deleting state serialisation).

---

## What this plugin is

A VST3 vocal channel strip for Linux (x86_64) and Windows (x64).
No macOS. No AU. No AAX.

Modelled on the character of a Lundahl transformer input stage into a tube gain stage —
warm, even harmonic saturation, musical broad-strokes EQ, gentle program-dependent
compression, fixed air band, and stereo width. Each stage is independently switchable.
Medium colour by default — character you can dial in, transparent when everything is
at noon and saturation is low.

**Signal chain (fixed order):**
```
Input Gain → Tube Saturation → EQ → Compressor → Air Band → Stereo Width → Output
```

**Framework**: JUCE 7.0.9. Do not upgrade without instruction.
**Build**: CMake 3.22+ via `build-linux.sh`. Never use Projucer.

---

## Plugin Identity — NEVER CHANGE THESE

- **Plugin name**: CockVoice
- **PLUGIN_MANUFACTURER_CODE**: Ystu
- **PLUGIN_CODE**: Cvvs
- **Manufacturer**: Cockamps Audio

---

## Directory map

```
CockVoiceVST/
├── AGENTS.md
├── CMakeLists.txt
├── README.md
├── build-linux.sh
├── build-windows.ps1
├── .github/workflows/build.yml
└── Source/
    ├── VoiceEngine.h / .cpp     ← all DSP stages
    ├── PluginProcessor.h / .cpp ← owns engine + all parameters
    ├── PluginEditor.h / .cpp    ← UI
    └── CockVoiceBG.png          ← background image (1408x768)
```

---

## Parameters — complete list

### Global
| APVTS ID      | Label       | Range          | Default | Notes                          |
|---------------|-------------|----------------|---------|--------------------------------|
| `inputGain`   | INPUT       | -20 to +20 dB  | 0.0     | Drives saturation stage        |
| `outputGain`  | OUTPUT      | -20 to +20 dB  | 0.0     | Final level trim               |
| `bypass`      | POWER       | bool           | false   | Master bypass                  |

### Saturation
| APVTS ID      | Label       | Range          | Default | Notes                          |
|---------------|-------------|----------------|---------|--------------------------------|
| `satEnabled`  | SAT ON      | bool           | true    | Saturation stage on/off        |
| `satDrive`    | DRIVE       | 0.0–1.0        | 0.30    | Saturation amount              |

### EQ
| APVTS ID      | Label       | Range          | Default | Notes                          |
|---------------|-------------|----------------|---------|--------------------------------|
| `eqEnabled`   | EQ ON       | bool           | true    | EQ stage on/off                |
| `lowGain`     | LOW         | -12 to +12 dB  | 0.0     | Low shelf at 200Hz             |
| `midGain`     | MID         | -12 to +12 dB  | 0.0     | Mid bell at 1kHz               |
| `midFreq`     | MID FREQ    | 200–8000 Hz    | 1000.0  | Mid bell centre frequency      |
| `highGain`    | HIGH        | -12 to +12 dB  | 0.0     | High shelf at 8kHz             |

### Compressor
| APVTS ID      | Label       | Range          | Default | Notes                          |
|---------------|-------------|----------------|---------|--------------------------------|
| `compEnabled` | COMP ON     | bool           | true    | Compressor stage on/off        |
| `compThresh`  | THRESH      | -40 to 0 dB    | -18.0   | Threshold                      |
| `compRatio`   | RATIO       | 1.0–8.0        | 2.5     | Compression ratio              |
| `compAttack`  | ATTACK      | 1–100 ms       | 10.0    | Attack time                    |
| `compRelease` | RELEASE     | 10–500 ms      | 100.0   | Release time (program dependent at fast settings) |

### Air + Width
| APVTS ID      | Label       | Range          | Default | Notes                          |
|---------------|-------------|----------------|---------|--------------------------------|
| `airEnabled`  | AIR ON      | bool           | true    | Air band on/off                |
| `airAmount`   | AIR         | 0.0–1.0        | 0.30    | Fixed ~16kHz shelf lift amount |
| `widthEnabled`| WIDTH ON    | bool           | true    | Stereo width on/off            |
| `width`       | WIDTH       | 0.0–2.0        | 1.0     | 0=mono, 1=unchanged, 2=wide    |

---

## processBlock() — exact flow

```cpp
void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (apvts.getRawParameterValue("bypass")->load() > 0.5f)
        return;

    updateEngineParams();
    voiceEngine.process(buffer);
}
```

---

## updateEngineParams()

```cpp
void updateEngineParams()
{
    voiceEngine.inputGainDb  = apvts.getRawParameterValue("inputGain")->load();
    voiceEngine.outputGainDb = apvts.getRawParameterValue("outputGain")->load();

    voiceEngine.satEnabled   = apvts.getRawParameterValue("satEnabled")->load() > 0.5f;
    voiceEngine.satDrive     = apvts.getRawParameterValue("satDrive")->load();

    voiceEngine.eqEnabled    = apvts.getRawParameterValue("eqEnabled")->load() > 0.5f;
    voiceEngine.lowGainDb    = apvts.getRawParameterValue("lowGain")->load();
    voiceEngine.midGainDb    = apvts.getRawParameterValue("midGain")->load();
    voiceEngine.midFreq      = apvts.getRawParameterValue("midFreq")->load();
    voiceEngine.highGainDb   = apvts.getRawParameterValue("highGain")->load();

    voiceEngine.compEnabled  = apvts.getRawParameterValue("compEnabled")->load() > 0.5f;
    voiceEngine.compThreshDb = apvts.getRawParameterValue("compThresh")->load();
    voiceEngine.compRatio    = apvts.getRawParameterValue("compRatio")->load();
    voiceEngine.compAttackMs = apvts.getRawParameterValue("compAttack")->load();
    voiceEngine.compReleaseMs = apvts.getRawParameterValue("compRelease")->load();

    voiceEngine.airEnabled   = apvts.getRawParameterValue("airEnabled")->load() > 0.5f;
    voiceEngine.airAmount    = apvts.getRawParameterValue("airAmount")->load();

    voiceEngine.widthEnabled = apvts.getRawParameterValue("widthEnabled")->load() > 0.5f;
    voiceEngine.width        = apvts.getRawParameterValue("width")->load();
}
```

---

## DSP: VoiceEngine

### VoiceEngine.h — complete

```cpp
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
    bool  compEnabled   = true;
    float compThreshDb  = -18.0f;
    float compRatio     = 2.5f;
    float compAttackMs  = 10.0f;
    float compReleaseMs = 100.0f;

    // Air
    bool  airEnabled = true;
    float airAmount  = 0.30f;

    // Width
    bool  widthEnabled = true;
    float width        = 1.0f;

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
    BiquadState airState[2];

    // Saturation bias state — DC offset filter to remove bias artefact
    float satDcState[2] = {};

    // Compressor state
    float compEnvDb[2]      = {};   // RMS envelope in dB per channel
    float compGainDb[2]     = {};   // current gain reduction in dB per channel
    float compRmsState[2]   = {};   // RMS detector state
};
```

### VoiceEngine.cpp — complete

```cpp
#include "VoiceEngine.h"
#include <cmath>

static float dbToLinear(float db) noexcept
{
    return std::pow(10.0f, db / 20.0f);
}

static float linearToDb(float lin) noexcept
{
    return 20.0f * std::log10(juce::jmax(lin, 1e-6f));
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
        airState[ch]       = {};
        satDcState[ch]     = 0.0f;
        compEnvDb[ch]      = -60.0f;
        compGainDb[ch]     = 0.0f;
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
    BiquadCoeffs lowCoeffs, midCoeffs, highCoeffs, airCoeffs;
    if (eqEnabled)
    {
        makeLowShelf (200.0f,   lowGainDb,  lowCoeffs);
        makePeakEQ   (midFreq,  midGainDb,  0.7f, midCoeffs);
        makeHighShelf(8000.0f,  highGainDb, highCoeffs);
    }

    // Air band — fixed 16kHz high shelf, amount scales gain 0-6dB
    if (airEnabled)
        makeHighShelf(16000.0f, airAmount * 6.0f, airCoeffs);

    // Compressor time constants
    const float compAttackCoeff  = std::exp(-1.0f / (compAttackMs  * 0.001f * (float)sampleRate));
    const float compReleaseCoeff = std::exp(-1.0f / (compReleaseMs * 0.001f * (float)sampleRate));

    // Saturation — asymmetric waveshaper operating point offset
    // Generates 2nd harmonic (even) by shifting centre point before tanh
    // drive=0: transparent, drive=1: obvious tube colour
    const float driveAmt   = satDrive * 3.0f;         // max 3x drive
    const float biasOffset = satDrive * 0.25f;         // operating point shift — generates 2nd harmonic
    const float tanhOffset = std::tanh(biasOffset * driveAmt);
    const float satBlend   = satDrive * 0.6f;          // wet/dry blend — never fully replaces signal

    for (int n = 0; n < numSamples; ++n)
    {
        // Stereo width uses mid/side — collect both channels first
        float samples[2] = { 0.0f, 0.0f };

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
            // RMS detection, soft knee, program-dependent release
            if (compEnabled)
            {
                // RMS envelope follower
                compRmsState[ch] = compAttackCoeff * compRmsState[ch]
                                 + (1.0f - compAttackCoeff) * x * x;
                const float rmsLin = std::sqrt(juce::jmax(compRmsState[ch], 1e-10f));
                const float rmsDb  = linearToDb(rmsLin);

                // Soft knee gain computer
                const float kneeDb     = 6.0f;  // fixed soft knee width
                const float halfKnee   = kneeDb * 0.5f;
                const float overThresh = rmsDb - compThreshDb;

                float gainReductionDb = 0.0f;
                if (overThresh > halfKnee)
                {
                    // Above knee — full ratio
                    gainReductionDb = (overThresh - halfKnee) * (1.0f - 1.0f / compRatio);
                }
                else if (overThresh > -halfKnee)
                {
                    // In knee — gradual onset
                    const float t = (overThresh + halfKnee) / kneeDb;
                    gainReductionDb = t * t * (1.0f - 1.0f / compRatio) * halfKnee;
                }

                // Program-dependent release — faster on quiet passages
                // When signal drops well below threshold, release speeds up
                float releaseCoeff = compReleaseCoeff;
                if (rmsDb < compThreshDb - 12.0f)
                    releaseCoeff = compReleaseCoeff * 0.3f;  // 3x faster release on quiet passages

                // Smooth gain reduction
                const float targetGainDb = -gainReductionDb;
                if (targetGainDb < compGainDb[ch])
                    compGainDb[ch] = compAttackCoeff  * compGainDb[ch] + (1.0f - compAttackCoeff)  * targetGainDb;
                else
                    compGainDb[ch] = releaseCoeff     * compGainDb[ch] + (1.0f - releaseCoeff)     * targetGainDb;

                x *= dbToLinear(compGainDb[ch]);
            }

            // --- Air band ---
            if (airEnabled)
                x = processBiquad(x, airState[ch], airCoeffs);

            // --- Output gain ---
            x *= outputGainLin;

            samples[ch] = x;
        }

        // --- Stereo width (mid/side) ---
        if (widthEnabled && numChannels == 2)
        {
            const float mid  = (samples[0] + samples[1]) * 0.5f;
            const float side = (samples[0] - samples[1]) * 0.5f * width;
            samples[0] = mid + side;
            samples[1] = mid - side;
        }

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample(ch, n, samples[ch]);
    }
}
```

---

## Key DSP notes

### Saturation — why it generates 2nd harmonic
The `biasOffset` shifts the input signal's operating point before the `tanh` waveshaper.
A centred tanh produces only odd harmonics (3rd, 5th). Shifting the centre point off-zero
breaks the symmetry and generates even harmonics (2nd, 4th). This is directly analogous
to how tube bias works — the bias voltage sets the operating point on the tube's transfer
curve and a slightly off-centre operating point produces even harmonic richness.
The `satBlend` ensures the dry signal always contributes — even at full drive the
effect is a colour, not a clipper.

### Compressor — program dependent release
At normal settings the release follows `compReleaseMs`. When the signal drops more than
12dB below threshold the release coefficient speeds up by 3x — this means the compressor
recovers quickly on breaths and quiet passages and doesn't pump. Gentle by design.
Ratio default of 2.5:1 with a 6dB soft knee means the onset is gradual — you won't
hear it clamp unless you push the threshold very low.

### Stereo width — mid/side
Width=0 is mono (side channel zeroed). Width=1 is unchanged (side * 1.0).
Width=2 doubles the side channel — maximum width. Never exceeds 2.0.
Only processes when numChannels == 2.

### EQ — musical Q values
Low shelf at 200Hz with S=1 slope — broad, musical, like a console EQ.
Mid bell at default Q=0.7 — wide, program EQ character, not surgical.
High shelf at 8kHz — gentle, broad.
Air band fixed at 16kHz — the Neve-style presence lift.

---

## UI

### Window size
```cpp
static constexpr float kUiScale = 0.6f;
setSize((int)std::round(1408.0f * kUiScale), (int)std::round(768.0f * kUiScale));
// = 845 x 461
```

### Layout — two rows

**Row 1 — Saturation + EQ (y=280):**
Input x=150, Drive x=280, Low x=430, Mid x=580, Mid Freq x=730, High x=880, Output x=1030

**Row 2 — Comp + Air + Width (y=430):**
Thresh x=280, Ratio x=430, Attack x=580, Release x=730, Air x=880, Width x=1030

**Toggle buttons (y=520, height=30):**
SAT ON x=240, EQ ON x=390, COMP ON x=540, AIR ON x=690, WIDTH ON x=840

**Power toggle:**
Invisible, x=1310, y=685, width=50, height=60

### Knob size
```cpp
const int knobDiameter = scale(80.0f);
const int knobHeight   = knobDiameter + scale(20.0f);
```

### paint() — background image only
```cpp
void paint(juce::Graphics& g)
{
    auto image = juce::ImageCache::getFromMemory(
        BinaryData::CockVoiceBG_png, BinaryData::CockVoiceBG_pngSize);
    g.drawImage(image, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}
```
No LED. No switch drawing. Background only.

### Power toggle
Use `InvisibleToggleLAF` — draws nothing.

---

## CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.22)
project(CockVoice VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)

if(NOT DEFINED JUCE_PATH)
    set(JUCE_PATH "${CMAKE_SOURCE_DIR}/../JUCE")
endif()
add_subdirectory(${JUCE_PATH} JUCE EXCLUDE_FROM_ALL)

juce_add_plugin(CockVoice
    PLUGIN_MANUFACTURER_CODE Ystu
    PLUGIN_CODE             Cvvs
    FORMATS                 VST3
    PRODUCT_NAME            "CockVoice"
    COMPANY_NAME            "Cockamps Audio"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_add_binary_data(CockVoiceData
    SOURCES Source/CockVoiceBG.png
)

target_sources(CockVoice PRIVATE
    Source/VoiceEngine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(CockVoice PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

if(UNIX AND NOT APPLE)
    target_compile_options(CockVoice PRIVATE -fvisibility=hidden)
endif()

if(WIN32)
    target_compile_definitions(CockVoice PUBLIC NOMINMAX)
endif()

target_link_libraries(CockVoice PRIVATE
    CockVoiceData
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
```

---

## build-linux.sh

```bash
#!/bin/bash
set -e
JUCE_PATH=$(realpath ../JUCE)
if [ ! -d "$JUCE_PATH" ]; then
    echo "ERROR: JUCE not found at $JUCE_PATH"
    echo "Run: git clone --branch 7.0.9 --depth 1 https://github.com/juce-framework/JUCE.git ../JUCE"
    exit 1
fi
rm -rf build
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH="$JUCE_PATH"
cmake --build build --parallel $(nproc)
echo "Build complete."
```

---

## GitHub Actions — .github/workflows/build.yml

```yaml
name: Build

on:
  push:
    branches: [ main, master ]
    tags: [ 'v*' ]
  pull_request:
    branches: [ main, master ]

jobs:
  build-linux:
    runs-on: ubuntu-22.04
    steps:
      - uses: actions/checkout@v4
      - name: Install dependencies
        run: |
          sudo apt-get update
          sudo apt-get install -y build-essential cmake ninja-build pkg-config \
            libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev \
            libfreetype6-dev libasound2-dev libfontconfig1-dev libgl1-mesa-dev
      - name: Clone JUCE
        run: git clone --branch 7.0.9 --depth 1 https://github.com/juce-framework/JUCE.git ../JUCE
      - name: Build
        run: |
          cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH=$(realpath ../JUCE)
          cmake --build build --parallel
      - name: Upload artifact
        uses: actions/upload-artifact@v4
        with:
          name: CockVoice-Linux-VST3
          path: build/**/*.vst3

  build-windows:
    runs-on: windows-2022
    steps:
      - uses: actions/checkout@v4
      - name: Clone JUCE
        run: git clone --branch 7.0.9 --depth 1 https://github.com/juce-framework/JUCE.git ..\JUCE
      - name: Build
        run: |
          cmake -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_PATH="..\JUCE"
          cmake --build build --config Release --parallel
      - name: Upload artifact
        uses: actions/upload-artifact@v4
        with:
          name: CockVoice-Windows-VST3
          path: build/**/*.vst3

  release:
    if: startsWith(github.ref, 'refs/tags/v')
    needs: [build-linux, build-windows]
    runs-on: ubuntu-22.04
    steps:
      - uses: actions/download-artifact@v4
        with:
          name: CockVoice-Linux-VST3
          path: artifacts/linux
      - uses: actions/download-artifact@v4
        with:
          name: CockVoice-Windows-VST3
          path: artifacts/windows
      - name: Create Release
        uses: softprops/action-gh-release@v2
        with:
          files: |
            artifacts/linux/**/*.vst3
            artifacts/windows/**/*.vst3
        env:
          GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
```

Note: all actions are @v4 and release action is @v2 — fixes the retry failures seen in previous plugins.

---

## Hard rules — never break these

| Rule | Consequence |
|---|---|
| Keep `-fvisibility=hidden` in Linux CMake block | Symbol collisions crash Reaper |
| Keep `NOMINMAX` in Windows CMake block | Breaks std::min/max on MSVC |
| Keep `FORMATS VST3` only | AU breaks Linux/Windows build |
| Never change `PLUGIN_CODE Cvvs` or `PLUGIN_MANUFACTURER_CODE Ystu` | Breaks all existing Reaper sessions |
| Never call makeLowShelf/makeHighShelf/makePeakEQ inside sample loop | CPU kill |
| Saturation DC blocking filter must stay — removing it causes DC offset in output | |
| Width processing only when numChannels == 2 | Mono crash |
| Never use std::cout or printf | Use DBG() only |
| getRawParameterValue()->load() only on audio thread | |
| paint() draws background image only | |

---

## Glossary

| Term | Meaning |
|---|---|
| Input | Gain before saturation — drives the tube stage harder |
| Drive | Saturation amount — how far the operating point is pushed |
| Low | Low shelf at 200Hz — add/remove body |
| Mid | Bell EQ at variable frequency — presence or mud control |
| Mid Freq | Centre frequency of the mid bell 200Hz–8kHz |
| High | High shelf at 8kHz — air and brightness |
| Thresh | Compressor threshold — signal level where compression begins |
| Ratio | Compression ratio — 1:1 transparent, 8:1 heavy |
| Attack | How fast the compressor clamps down |
| Release | How fast the compressor recovers — program dependent at fast settings |
| Air | Fixed 16kHz shelf lift — open, airy presence like a Neve console |
| Width | Mid/side stereo width — 0=mono, 1=unchanged, 2=wide |
| Output | Final gain trim after all processing |
| bypass | Master power switch — true = fully bypassed |
