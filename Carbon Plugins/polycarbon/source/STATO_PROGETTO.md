# PolyCarbon - a che punto siamo (10 dic 2026)

Ramo di lavoro: `pagine`. Ultima versione consegnata su Drive: **m207**. In lavorazione: **m208** (DRUMS in una sola pagina, kit CR78), compilata in locale e non ancora su Drive.
Chi suona: Marco, sul PC `madca` (Win 11, Ableton 12, Serum, Korg MS-20ic collegato).
Chi sviluppa: PC `marco` (Win 10). Leggi anche `CLAUDE.md` (regole di lavoro, in italiano, risposte brevi).

## Dove vogliamo arrivare
Ricostruire in **Ableton** (con Serum + Max for Live + campionatore + batterie + effetti Ableton) lo stesso
strumento che PolyCarbon fa oggi, con i comandi del Korg mappati via MIDI CC, cosi' i bug di PolyCarbon
non contano piu'. Struttura decisa (tracce SEPARATE, per avere livelli ed effetti autonomi):
- **SYNTH**: Serum (oscillatori pilotabili) -> Arpeggiator/sequenza -> Saturator -> Delay (a TEMPO o in ms) -> Reverb
- **BASSO**: secondo Serum, stessa catena
- **SUB**: terzo Serum, deve arrivare sempre a 0 dBFS con volume regolabile
- **Batterie**: Drum Rack/campionatore (909, 808, 606)
- Ritorni: A Reverb, B Delay
- Prove via MIDI CC; il Korg si collega solo quando serve sentire il suono.

## Regola importante di Marco (10 dic)
**Lascia PolyCarbon com'e', non toccare il codice.** Sara' Marco a modificare tipo di arpeggio/sequenza e a dirlo,
e allora va memorizzato. Bug noti, NON corretti per sua scelta:
1. saturazione che entra da sola
2. delay in millisecondi, non a tempo
3. MORODER in arpeggio e basso a velocita' doppia (note piu' vicine)
4. sub che deve arrivare sempre a 0 dBFS con volume regolabile

## Fatto in PolyCarbon (m208, 11 dic 2026)
DRUMS in una sola pagina: si entra col jack WHEEL, ESP 1 sfoglia i kit 808, 909, 606, CR78, SAMPLER; i jack HPF MG e LPF MG sono liberi; kit CR78 sintetizzato (da ascoltare e rifinire). Dettagli nel manuale m208. Banco test: 32 FAIL baseline invariati.

## Fatto in PolyCarbon (m207)
MORODER del basso parte dal primo Do (C C G Bb); MORODER anche nell'ARP (tipo 21, ultima posizione ESP1 in ARP);
sincronia ARP libero/basso verificata (scarto 0 campioni); banco test = 32 FAIL baseline.

## Fatto in Ableton (su `marco`, Live 11, Wavetable al posto di Serum che qui manca)
Set: `Ableton/PolyCarbon_Ableton_live11.als` (apribile anche in Live 12). Tracce SYNTH, BASSO, SUB, 3 kit batteria, ritorni A/B.
SYNTH ha catena completa; BASSO ha Wavetable+Saturator+Delay (manca Reverb, da dare col ritorno A); SUB solo Wavetable.
Mappature MIDI gia' fatte sulla traccia SYNTH (canale 1):

| CC | Parametro Ableton |
|----|-------------------|
| 7 | Volume Wavetable |
| 5 | Glide (portamento) |
| 74 | Frequenza filtro (LPF cut) |
| 71 | Risonanza filtro (da verificare) |
| 73/75/70/72 | Amp env Attack/Decay/Sustain/Release |
| 102 | Drive Saturator (CC scelto da me) |
| 103 | Delay Time (L/R) |
| 104 | Delay Feedback |
| 105 | Delay Dry/Wet |
| 106 | Reverb Decay |
| 107 | Reverb Dry/Wet |

`Ableton/sendcc.py <cc>` manda un CC di prova su loopMIDI (non serve col Korg vero collegato).

## Mappa CC completa del Korg (da Source/PluginProcessor.cpp ~riga 71-80)
77 vco1wave, 14 vco1pw, 15 vco1scale, 82 vco2wave, 19 vco2pitch, 22 vco2scale, 5 porta, 18 tune, 12 fmmg, 93 fmeg1,
20 mixvco1, 21 mixvco2, 28 hpfcut, 29 hpfpeak, 30 hpfmodmg, 31 hpfmodeg2, 74 lpfcut, 71 lpfpeak, 85 lpfmodmg,
79 lpfmodeg2, 76 mgwave, 27 mgfreq, 24 eg1delay, 23 eg1attack, 26 eg1release, 73 eg2attack, 75 eg2decay,
70 eg2sustain, 72 eg2release, 7 volume. ESP: CC 11/88/89/90 (ESP1-4), 91 (ESP5 tempo). Jack patch: NRPN CC99/98/6.

## Da fare su `madca`
1. Aprire Ableton 12, caricare/rifare il set con **Serum** (SYNTH, BASSO, SUB) al posto di Wavetable.
2. Verificare se Max for Live e' disponibile (qui no): sequencer e campionatore.
3. Mappare i CC reali del Korg (completare VCO/HPF/mix/ESP), BASSO, SUB (0 dBFS, volume regolabile), batterie.
4. Delay: tempo sincronizzato (non solo ms). Saturazione solo quando la chiede Marco.
5. Pochi screenshot (costano crediti); aspettare i caricamenti di Ableton prima di cliccare.

## Aperti ma non urgenti
VST3 su Drive ancora vecchio; esempio Shift+portamento promesso a Marco (dopo i test); basso/mixer non nei preset.

## Cosa trova l'altro PC e dove
- **Codice + manuale + CLAUDE.md + set Ableton**: questo repo, ramo `pagine` (`git clone --branch pagine https://github.com/ridertrackerpro/PolyCarbon.git`).
- **Memoria di Claude** (regole e decisioni di Marco): cartella `Memoria/` del repo. La nuova sessione deve leggerla (copiare i file in `C:\Users\<utente>\.claude\projects\<cartella progetto>\memory\` se vuole averli come memoria automatica).
- **Programmi gia' compilati**: Google Drive, `G:\Il mio Drive`: `PolyCarbon.exe` (Standalone m207), `PolyCarbon.vst3` (m207, aggiornato 10 dic 12:30), `POLYCARBON_MANUALE_m207.md` (il manuale m208 e' solo nel repo finche' non si carica la nuova build).
- **JUCE 8.0.6** non e' nel repo (troppo grande): `git clone --branch 8.0.6 --depth 1 https://github.com/juce-framework/JUCE juce` dentro la cartella del progetto. Serve solo per ricompilare; per suonare/mappare basta l'exe su Drive.
- Per ricompilare: vedi `CLAUDE.md` (cmake --build build --config Release --target CarbonePoly_Standalone).

- Tabella jack (etichetta Korg -> presa -> funzione): `JACK_ETICHETTE.md`

## m211 — Drums per suono, SUB solo basso, HOME senza manopole del suono
DRUMS: ADSR, CUTOFF, HPF per l'ultimo tasto; effetti inseriti in DRUMS solo alla batteria. SUB solo sul basso. HOME: VOLUME = master di tutto, manopole del suono disattivate (restano mixer, scena, VALUE, ESP 1 sidechain, ESP 5 tempo). Dettagli nel manuale m211.

## m210 — SIDECHAIN in HOME
ESP 1 in HOME = soglia del sidechain (sinistra = scatta sempre, destra = spento); sorgente = campioni della batteria col nome "kick"; abbassa tutto il synth (non la batteria); attacco 0 ms, rilascio 100 ms, rapporto 10:1. Dettagli nel manuale m210. Da fare: filtro DJ su EG2 RELEASE, batteria divisa su ESP 2-4, pagine che ripartono dall'ultimo suono.

## m209 — HOME = regia
Mixer a 7 canali (fila in basso), scena 1-10 su LPF CUTOFF + Shift breve, tasti HOME (48-57 scene, 60-66 mute), Shift esclusivo in HOME, scena salva mixer/mute/basso. Da fare (m210): filtro DJ su EG2 RELEASE, batteria divisa su ESP 1-4, pagine che ripartono dall'ultimo suono.
