# PolyCarbon — milestone 1

Synth polifonico a 32 voci in stile MS-20 (VST3, JUCE 8 + CMake).

## Compilare su Windows

```
git clone --branch 8.0.6 --depth 1 https://github.com/juce-framework/JUCE juce
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target CarbonePoly_VST3
```

Il plugin esce in `build/CarbonePoly_artefacts/Release/VST3/PolyCarbon.vst3`
(copiarlo in `C:\Program Files\Common Files\VST3`).

## Test offline (opzionale)

```
cmake --build build --config Release --target CarbonePolyTest
build\CarbonePolyTest_artefacts\Release\CarbonePolyTest.exe
```

## MIDI Learn

Tasto destro su una manopola -> "MIDI Learn", poi muovi il controllo sul controller (CC 0-119, qualsiasi canale).
Le assegnazioni vengono salvate nel progetto/preset del plugin.
