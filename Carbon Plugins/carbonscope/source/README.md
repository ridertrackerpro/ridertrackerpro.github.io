# CarbonScope (VST3 + Standalone)

Analizzatore di spettro a 1/3 d'ottava con struttura e comandi dell'Audioscope 2813-E.

## Build (Windows, Visual Studio 2026, Git e CMake installati)

    cmake -B build -G "Visual Studio 18 2026" -A x64
    cmake --build build --config Release --target CarbonScope_VST3
    cmake --build build --config Release --target CarbonScope_Standalone

JUCE 8.0.10 viene scaricato da GitHub alla prima configurazione. Per usare una copia locale: `-DJUCE_DIR=<cartella JUCE>`.
VST3 prodotto in `build\CarbonScope_artefacts\Release\VST3\CarbonScope.vst3` (da copiare in `C:\Program Files\Common Files\VST3`, PowerShell da amministratore).

Test del motore (senza JUCE): `cmake --build build --config Release --target CarbonScopeEngineTest` e poi eseguire il programma.

## Documentato dal manuale 2813-E (Rel. 1.0)
- 32 colonne x 12 LED: 31 bande da 1/3 d'ottava (20 Hz..20 kHz) + colonna W.B., etichette come da manuale.
- Scale 1 dB/LED (-8..+3), 2 dB/LED (-16..+6), 3 dB/LED (-24..+9) e AUTO; LED della scala attiva acceso.
- Tabella dei due tasti scala e dei due tasti integrazione (Hold / Slow 4 s / Fast 1 s / Fast+ 0,25 s).
- Hold: congela l'immagine; in Hold si puo' cambiare scala.
- Selettore a 6 posizioni (Micro, Pink-Noise, Line L, Line R, L+R, L-R); attenuatore 0/-10/-20/-30 dB.
- Filtri a 2 poli, reiezione 20 dB sulle ottave adiacenti, incrocio -5 dB (Q derivato da questi dati).
- LED con soglie nette (nessuna sfumatura fra LED successivi).

## Scelte progettuali CarbonScope (NON caratteristiche dell'originale)
- Rivelatore RMS predefinito, selezionabile Peak: parametro host `Detector (RMS/Peak)`.
- Riferimento 0 dB = -18 dBFS (RMS), modificabile: parametro host `Reference 0 dB (dBFS)`.
  Sono impostazioni interne: nessun controllo sul pannello, si raggiungono dalla lista parametri dell'host.
- MICRO = somma mono (L+R)/2 dell'ingresso host; LINE L+R = somma, LINE L-R = differenza.
- Legge delle manopole di guadagno: ore 12 = 0 dB, minimo = -inf, massimo = +12 dB.
- Pink noise interno: livello tale che ogni banda legga 0 dB sul display (la colonna WB legge di piu').
- AUTO: sceglie la scala piu' fine che contiene il massimo delle 31 bande (il manuale non descrive il ritorno a scale piu' fini).
- Stato iniziale: scala AUTO, integrazione FAST+ (0,25 s), selettore LINE L+R. "Switch 1" = tasto di sinistra.
- Etichette dei dB a sinistra: mostrano il valore dei LED della scala attiva (`kShowRowLabels` in PluginEditor.cpp).
- Il plugin non modifica l'audio (passa inalterato).

## Pannello
`Resources/panel_clean.png` e` il PNG fornito con area LED, etichette e spie in alto cancellate (le ridisegna il codice).
`tools/make_assets.py` rigenera gli asset dal PNG originale.
