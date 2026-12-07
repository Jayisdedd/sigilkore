# sigilkore

A bitcrush / distortion / glitch effect plugin (VST3 + Standalone) built with JUCE 8.

## Build

Requirements: CMake 3.22+, a C++17 compiler, git.
- Windows: Visual Studio 2022 (Desktop C++ workload)
- macOS: Xcode command line tools
- Linux: `sudo apt install libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libfreetype-dev libfontconfig1-dev libgl1-mesa-dev`

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

JUCE is downloaded automatically on first configure. The VST3 is copied into your
system VST3 folder after the build (`COPY_PLUGIN_AFTER_BUILD`). Otherwise look in
`build/Sigilkore_artefacts/Release/VST3/`.

## Knobs

| knob   | what it does                                              |
|--------|-----------------------------------------------------------|
| pain   | asymmetric saturation into a hard clip                    |
| rot    | bit depth (16 = clean, 1 = total ruin)                    |
| decay  | sample-rate reduction (/1 = off, /64 = aliasing mush)     |
| static | noise injected before the crusher so it crackles          |
| murk   | lowpass (400 hz - 20 khz); a 35 hz highpass is always on  |
| glitch | chance each ~70 ms slice gets frozen and repeated         |
| ghost  | dry/wet                                                   |
| void   | output level in dB                                        |

## Starting points

- screamy lead: pain 75%, rot 5, decay /6, static 20%, murk 8k, glitch 20%
- crushed 808: pain 90%, rot 4, decay /3, static 10%, murk 4k, glitch 0%
- dead radio vocal: pain 40%, rot 7, decay /12, static 35%, murk 3k, glitch 30%
