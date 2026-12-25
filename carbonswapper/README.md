# Live Sample Swapper · Max for Live

Un browser di sample dentro la traccia. Scorri o cerchi, e il nuovo sample suona subito **al posto** dell'originale, **nello stesso punto**. Ne modelli lunghezza e fade sulla waveform, fai l'A/B a volume allineato e, quando ti convince, **Replace** sostituisce davvero tutte le clip.

Funziona con qualsiasi materiale: kick, snare, pad, pluck, FX, vocal chop.

---

## 1. Diagnosi: perché non bastava un "kick swapper"

| Problema dell'idea iniziale | Conseguenza | Soluzione adottata |
|---|---|---|
| Trigger in `js` / scheduler | Il `js` gira nel thread a bassa priorità e il trigger arriva in ritardo di 1 vettore o più, con jitter | Trigger e playback nello **stesso campione** dentro `gen~` |
| Solo transient detector | Sui pad e sui suoni lenti il trigger è impreciso e arriva in ritardo | Modalità **CLIPS**: le posizioni delle clip vengono lette dalla Live API e suonate in modo sample-accurate |
| `buffer~ replace` sul buffer in uso | Click o letture a metà durante il caricamento | **Doppio buffer A/B**: si carica sempre quello libero, con kill-fade di 3 ms |
| Preview ≠ risultato finale | Il risultato non corrisponde a ciò che hai sentito | Replace **renderizza** esattamente Start/Length/Fade/Pitch/Gain/Match Vol |
| Frecce della tastiera | Le frecce le intercetta Live | Finestra flottante **Keys** che porta il focus a Max |

## 2. Direzione di design

Il flusso è lineare, **Cerca → Ascolta → Modella → Conferma**, e ogni zona della device corrisponde a un passo:

```
┌ BROWSER ───────────────────┐┌ SAMPLE ───────────────────┐┌ ENGINE / AZIONI ──────────┐
│ [search……………] × Folder… ↑  ││ Pad 10            PREVIEW ││ Clips|Follow|Simpler Keys │
│ ▸ Kicks                 ▲  ││ ╭─────── waveform ──────╮ ││ Thr  Hold  Rel  Dry  ▮ ●  │
│ ▸ Pads                     ││ │ ▁▃▇█▇▅▃▂▁        ▕ fade │ ││ Loop|Sample|Track MatchVol│
│   Pad 2                    ││ ╰───────────────────────╯ ││ ▶  [A·ORIGINAL] Revert    │
│ ▌ Pad 10 (selezionato)  ▼  ││ WAV · 1.20 s · Stereo     ││            [ REPLACE ]    │
│ Drop folder…     12 / 84   ││ Full|Match|Set  1.00s  0st││ Replaced 7 clips          │
│                           ││                           ││ [Key Follow]  …/Pads      │
└────────────────────────────┘└───────────────────────────┘└───────────────────────────┘
```

- **Gerarchia**: il numero `12 / 84`, il nome del sample e lo stato (`PREVIEW / ORIGINAL / REPLACED`) sono gli elementi più visibili.
- **Un solo colore vivo, l'ambra**: lo usano solo la regione e i fade sulla waveform, lo stato e il pulsante REPLACE. Tutto il resto segue il tema di Live (`live.*`), così la device sembra nativa.
- **Le azioni distruttive** sono separate dalla navigazione: REPLACE e Revert stanno in basso a destra, lontani dalle frecce.

## 3. Architettura della patch

```
plugin~ 2 ──┬──────────────────────────────► *~ dry ─┐
            │                                        ├─► +~ ─► plugout~ 2
            └─► gen~ lss_engine ─► out1/2 ─► *~ wet ─┘        ▲
phasor~ 1966080 ticks @lock 1 ─► (in3)  │  out3 ─► live.meter~ │ line~ 15 ms (dry/wet, A/B)
                                        │  out4 ─► edge~ ─► LED│
                                        │  out5 ─► snapshot~ ─► js (Match Vol)
js lss.js ── param ──► gen~      buffer~ ---lssA / ---lssB (A/B) · ---lssR (render) · ---lssHits · ---lssP (analisi pitch) · ---lssO (originale per l'overlay)
   ▲  ├─► jsui lssList.js (lista)      ├─► jsui lssWave.js (waveform editabile)
   │  ├─► route … ─► comment / set dei controlli      └─► pattr lss_state (cartella + indice nel set)
   └── textedit (ricerca live) · live.drop · opendialog fold · live.text/tab/numbox/dial · key (Keys)
```

| Oggetto | Ruolo |
|---|---|
| `gen~` (codebox `lss_engine.genexpr`) | Trigger CLIPS (posizioni clip dal buffer hits, con semitoni per hit) o FOLLOW (detector con isteresi, Hold, Release). 4 voci con voice-stealing, kill-fade di 3 ms, inviluppo Start/Length/Fade In/Fade Out, MATCH, Match Vol (RMS) |
| `phasor~ … @lock 1` | Posizione del transport di Live come segnale (4096 beat per ciclo) per il trigger sample-accurate |
| `js lss.js` | Browser (cartelle, ricerca profonda, ordinamento naturale), indice con wrap-around, doppio buffer, Live API (clip, loop, tempo, Simpler), render e Replace, stato |
| `jsui lssList.js` | Lista con selezione, rotella, doppio click per entrare nelle cartelle |
| `jsui lssWave.js` | Waveform stile Simpler: trascini Start/End e le maniglie dei fade, Shift per la regolazione fine, doppio click per il reset |
| `buffer~ ---lss*` | `---` rende i nomi unici per ogni istanza, così puoi usare più device in un set |
| `pattr lss_state` (blob) | Ricorda cartella e indice dentro il Live set |
| `p lss_keys` + `pcontrol` + `key` | Finestra flottante per le frecce |

> Il `poly~` della richiesta iniziale è stato sostituito dalle 4 voci dentro `gen~`: si evitano gli stacchi netti allo stesso modo, ma il trigger è sample-accurate.

## 4. Modalità

**Engine**
- **Clips** (consigliata, tracce audio in Arrangement): il candidato parte esattamente all'inizio di ogni clip bersaglio. Si aggiorna da solo se sposti clip, loop o tempo.
- **Follow** (qualsiasi audio, anche Session o un instrument prima della device): detector di transienti. *Threshold* per la sensibilità, *Hold* contro i retrigger (utile su pad con tremolo), *Release* per il riconoscimento della fine della nota (usato da MATCH).
- **Simpler** (tracce MIDI): carica il candidato nel Simpler della traccia o nel pad selezionato del Drum Rack (`replace_sample`, Live 12.4+). Note, pitch e inviluppi restano quelli originali. Revert ripristina il sample originale.

**Length**: **Full** = sample intero · **Match** = stessa durata di ogni clip originale (in Follow: finché suona l'originale) · **Set** = durata in ms, oppure trascini la fine sulla waveform.

**Scope** (decide quali clip sono bersaglio, sia per la preview Clips che per Replace)
- **Loop**: le clip che iniziano dentro il loop di Live. Selezioni le battute 1–17 e premi `Cmd/Ctrl+L`.
- **Sample**: tutte le clip che usano lo stesso file (quello della clip selezionata, o il più usato).
- **Track**: tutte le clip audio della traccia, Session compresa.

**A/B**: **A · ORIGINAL** o **B · NEW**, con crossfade di 15 ms senza click. Le voci continuano a girare in silenzio, quindi il cambio è istantaneo anche a metà di una nota. Con **Match Vol** attivo i due livelli vengono allineati in RMS (±24 dB). Gain rifinisce a mano sopra il match.

**Key Follow** (Engine Clips): se l'originale cambia nota, il candidato la segue con la stessa distanza in semitoni. Due fonti, sommate tra loro:
- il **transpose delle clip** originali, sempre seguito: se una clip è a +2 st, il candidato su quella hit suona a +2 st;
- con **Key Follow** attivo, la **nota rilevata** in ogni file originale (algoritmo YIN, 50–1500 Hz, arrotondata al semitono) rispetto alla prima hit. Esempio: un pluck in La e poi in Mi diventa +7 st sul candidato.

Il Replace stampa queste trasposizioni nel render, un file per ogni combinazione di lunghezza e semitoni. Le nuove clip hanno transpose 0, così intonazione e durata restano identiche a quelle della preview.

**Replace**: renderizza un WAV (`<nome>_LSS_<ms>ms_<data>.wav`) accanto al file originale, cioè nella cartella del progetto, e ricrea ogni clip bersaglio nella stessa posizione mantenendo nome, colore e gain della clip (il transpose è stampato nel render). Il warping viene disattivato perché il file è già alla durata esatta in secondi. Ogni modifica è annullabile con `Cmd/Ctrl+Z` in Live.

### Strumenti di lavoro

- **★ Preferiti**: la stella in basso nel browser (o il tasto **F** nella finestra Keys) segna il sample selezionato. La stella in alto mostra solo i preferiti, cercando anche nelle sottocartelle. I preferiti sono salvati in `lss_favorites.json` accanto alla device e valgono in tutti i set.
- **● Già usato**: un pallino verde nella lista indica i sample che sono già su questa traccia, sia come file originale sia come render `_LSS_`. Il dato viene letto dalla traccia, quindi resta valido anche dopo aver riaperto il set.
- **↶ / ↷ Undo e Redo multilivello** (50 passi): ogni Replace è un passo. Undo ricrea le clip originali con file, posizione, nome, colore, gain, transpose, warp e marker. Redo riapplica i render. Anche `Cmd/Ctrl+Z` di Live continua a funzionare.
- **Preset Save / Load**: salva in un file `.json` Engine, Length, Start, Fade, Gain, Pitch, Dry, Threshold, Hold, Release, Scope, Match Vol, Key Follow e Auto. Al caricamento i valori passano dai controlli, quindi Live li registra come normali modifiche ai parametri.
- **Overlay**: sovrappone la waveform dell'originale (in blu) a quella del nuovo sullo stesso asse dei tempi, con la linea di fine della clip originale. È **spento di default** e si vede solo se lo attivi. In modalità A l'originale passa in primo piano.

## 5. Tastiera e focus in Live

Live intercetta le frecce per la navigazione, e `key` riceve i tasti solo quando una finestra Max ha il focus. Per questo:

1. Premi **Keys**: si apre una piccola finestra flottante "LIVE SAMPLE SWAPPER · KEYS" che resta sopra Live e prende il focus.
2. Con quella finestra attiva: **↑ ↓** scorri · **→ / Invio** entri nella cartella o fai l'audition · **←** sali di una cartella · **Spazio** A/B · **F** preferito.
3. Il trasporto di Live non riceve la barra spaziatrice finché la finestra Keys ha il focus. Clicca su Live per tornare ai comandi di Live.

Alternative senza finestra: i pulsanti **▲ ▼** si possono assegnare con **Key Map** (`Cmd/Ctrl+K`) a tasti non usati (per esempio `,` e `.`) oppure con **MIDI Map** a un controller. In questo modo le frecce di Live restano libere.

La **ricerca** filtra mentre scrivi: le parole sono in AND, cerca nelle sottocartelle (fino a 8 livelli) e trova anche nel nome della sottocartella ("warm pad" → `Pads/Warm/…`).

## 6. Installazione

1. Copia la cartella `Live Sample Swapper` in `User Library/Presets/Audio Effects/Max Audio Effect/`. Deve contenere `Live Sample Swapper.amxd`, `lss.js`, `lssList.js` e `lssWave.js`.
2. Trascina la device **alla fine della catena** della traccia, dopo un eventuale instrument.
3. Se Live non apre l'`.amxd`, usa il piano B: crea un *Max Audio Effect* vuoto → Edit → seleziona tutto e cancella → apri `LiveSampleSwapper.maxpat` in Max, *Select All*, *Copy*, e incolla nell'editor della device. Poi *Patcher Inspector → Open in Presentation* ✓ e salva l'.amxd nella stessa cartella dei `.js`.
4. Per distribuirla: nell'editor **Freeze Device**, che incorpora i `.js`.

Requisiti: **Live 12.2+** per Replace delle clip (`create_audio_clip`) e **Live 12.4+** per l'engine Simpler (`replace_sample`). Max 8.5+ (incluso in Live).

**Su Live 11 (o 12.0–12.1)** la device riconosce la versione da sola. Funzionano browser, ricerca, preview in posizione, waveform, A/B, Match Vol, Key Follow, preferiti e preset. **Replace** crea i WAV già pronti (lunghezza, fade e pitch applicati) accanto ai file originali, e la barra di stato dice quanti file ha creato: li trascini tu sulle clip. L'engine Simpler non è disponibile. Quando passi a Live 12.4, la sostituzione automatica si attiva senza bisogno di cambiare nulla.

## 7. Uso: il ciclo centrale

1. **Folder…** (o trascini una cartella su *Drop*) → scrivi `pad` nella ricerca.
2. Metti in loop il tratto (es. 1–17) e premi play. Con Engine **Clips** e Scope **Loop** senti i 7 pad del tratto già sostituiti dal primo risultato.
3. **↓** = prossimo candidato, subito in posizione. La waveform si aggiorna e puoi trascinare fine e fade mentre ascolti. Con **Match** prende la durata degli originali.
4. **Spazio / A·B** per confrontare, con **Match Vol** attivo.
5. **REPLACE** → "Replaced 7 clips". Se cambi idea: `Cmd+Z` in Live, oppure scegli un altro candidato e premi di nuovo Replace.

## 8. File

| File | Contenuto |
|---|---|
| `Live Sample Swapper.amxd` | Device pronta (Audio Effect, non frozen) |
| `LiveSampleSwapper.maxpat` | Stessa patch in JSON, da incollare o modificare |
| `lss.js` | Logica (browser, Live API, render, Replace) |
| `lssList.js`, `lssWave.js` | UI custom (lista e waveform) |
| `lss_engine.genexpr` | Codice del `gen~` (già incorporato nella patch) |
| `tools/gen_patch.py` | Rigenera la patch dal sorgente |
| `test/` | Test Node: logica JS con Live API simulata e simulazione campione per campione del motore gen~ |

## 9. Da verificare alla prima apertura in Live

Testato fuori da Max: la logica JS con mock completi e il motore gen~ trascritto in JS (trigger CLIPS al campione esatto, semitoni per hit, retrigger su loop, isteresi FOLLOW, kill in 3 ms, Match Vol). Key Follow è testato su toni sintetici: 220→330 Hz dà +7 st. Non ancora verificato in Max/Live, quindi va controllato al primo avvio:

- che il `gen~` compili (la finestra Max segnalerebbe eventuali errori di sintassi GenExpr);
- che `phasor~ 1966080 ticks @lock 1` segua la posizione di Live. In caso contrario si passa a `plugsync~`;
- il formato del file `.amxd` (se non si apre, usa il piano B al punto 6);
- i codici delle frecce dell'oggetto `key` sul tuo sistema (gestiti 28–31 e 63232–63235).
