# PolyCarbon (JUCE 8.0.6 + CMake) - istruzioni per Claude Code

Cartella progetto: C:\Users\marco\Desktop\CarbonePoly (JUCE nella stessa cartella). Generatore: "Visual Studio 18 2026", x64, Windows 10. Shell: PowerShell.
Rispondi sempre in italiano, breve e diretto.

## Quando Marco dice "builda"
1. Se arriva uno zip nuovo nella cartella (CarbonePoly_mXXX.zip): Expand-Archive -Force .\CarbonePoly_mXXX.zip -DestinationPath .
2. Compila SOLO lo Standalone: cmake --build build --config Release --target CarbonePoly_Standalone
3. Non rifare mai "cmake -B build" (configure) se CMakeLists.txt e l'elenco dei file non sono cambiati.
4. Non compilare il VST3 finche' Marco non lo chiede. Quando lo chiede:
   - cmake --build build --config Release --target CarbonePoly_VST3
   - cancella .lib e .exp da build\CarbonePoly_artefacts\Release\VST3 (serve solo PolyCarbon.vst3)
   - copia PolyCarbon.vst3 in "C:\Program Files\Common Files\VST3" con -Recurse -Force (serve PowerShell come amministratore e Ableton chiuso)
   - controlla la data della DLL in Contents\x86_64-win: se e' vecchia la build non ha ricompilato.
5. Se la build da' errori: leggili, correggi il codice e ricompila, senza chiedere a Marco di incollare nulla.

## Regole di lavoro
- Cambiare il nome della versione ad ogni consegna (m186, m187...).
- Jack del pannello patch: dire sempre il nome dell'etichetta scritta sul Korg (ARP, SPLIT, HOLD, FREE, HOME...), mai solo il numero.
- Fai solo la modifica richiesta. Se tocca altro, dillo prima.
- Prima di una modifica grossa dire in due righe cosa cambia e cosa resta uguale.

## Consegna su Drive (regola del 7 dic 2026)
Ogni volta che Marco dice builda: compila Standalone + VST3 e copia su G:\Il mio Drive: PolyCarbon.exe (root), PolyCarbon.vst3 (cartella, anch'essa in root) e il manuale aggiornato POLYCARBON_MANUALE_mXXX.md (root), sostituendo i vecchi se presenti (cancella i manuali con versione precedente).
