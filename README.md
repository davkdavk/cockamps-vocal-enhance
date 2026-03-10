# CockVoice VST3

Vocal channel strip VST3 for Linux (x86_64) and Windows (x64).
Modelled on a transformer input into tube gain stage with musical EQ,
gentle program-dependent compression, air band, and stereo width.

## Signal Chain

```
Input Gain -> Tube Saturation -> EQ -> Compressor -> Air Band -> Stereo Width -> Output
```

## Controls

| Control | What it does |
|---------|---------------|
| INPUT | Gain before saturation (drives tube stage) |
| DRIVE | Saturation amount |
| LOW | Low shelf at 200 Hz |
| MID | Bell EQ at variable frequency |
| MID FREQ | Centre frequency of mid bell |
| HIGH | High shelf at 8 kHz |
| THRESH | Compressor threshold |
| RATIO | Compressor ratio |
| ATTACK | Compressor attack time |
| RELEASE | Compressor release time |
| AIR | Fixed 16 kHz shelf lift |
| WIDTH | Stereo width (0 mono, 1 unchanged, 2 wide) |
| SAT ON | Saturation on/off |
| EQ ON | EQ on/off |
| COMP ON | Compressor on/off |
| AIR ON | Air band on/off |
| WIDTH ON | Width on/off |
| POWER | Master bypass |

## Formats

- VST3 (Linux x86_64)
- VST3 (Windows x64)

No macOS. No AU. No AAX.

## Build (Linux)

```bash
git clone --branch 7.0.9 --depth 1 https://github.com/juce-framework/JUCE.git ../JUCE
chmod +x build-linux.sh
./build-linux.sh
cp -r build/**/CockVoice.vst3 ~/.vst3/
```

## Build (Windows)

```powershell
git clone --branch 7.0.9 --depth 1 https://github.com/juce-framework/JUCE.git ..\JUCE
.\build-windows.ps1
```
