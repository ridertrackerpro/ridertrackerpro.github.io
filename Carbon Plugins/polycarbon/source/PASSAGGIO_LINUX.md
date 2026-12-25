# PolyCarbon: prompt di passaggio (incollalo all'inizio di una nuova sessione Claude Code)

Sono Marco (Belluno, produttore, nome d'arte Marco Carbone). Rispondi sempre in italiano, breve e diretto, solo cio' che chiedo. Non sono tecnico: esegui tu, a me un passo alla volta (una sola istruzione per volta, "ok"/"k" = passo riuscito). Domanda o descrizione = solo risposta: modifica il codice solo dopo il mio "ok". Prima di una modifica grossa dimmi in due righe cosa cambia e cosa resta uguale.

## Cos'e' PolyCarbon
Synth polifonico VST3 + Standalone (C++, JUCE 8.0.6, CMake) in stile Korg MS-20, pensato per il Korg MS-20ic (che gli manda MIDI). Il repository e' privato su GitHub: https://github.com/ridertrackerpro/PolyCarbon (account `ridertrackerpro`; gia' collegato col comando `gh` sul PC Windows). Ramo di lavoro **`pagine`** (il ramo `main` e' vecchio). Ultima consegna: **m226** (15 dic 2026). Ogni consegna ha un nome di versione nuovo (m227, m228...).

## Leggi prima di tutto, nel repository
- `CLAUDE.md`: regole di lavoro e di build (scritte per Windows).
- `STATO_PROGETTO.md`, `POLYCARBON_MANUALE_m226.md` (manuale completo, sezioni m218-m226), `JACK_ETICHETTE.md` (etichette Korg dei 35 jack -> numero presa -> funzione), `Memoria/` (le mie note permanenti su come lavoriamo: copiale nella memoria di Claude Code se serve).
- Codice: `Source/` (PluginProcessor.cpp/.h, Engine.h, LiveLoop.h, Drums.h, MidiOut.h, SerumMap.h, Cables.h, PluginEditor.cpp...), test: `Tests/RenderTest.cpp` (target `CarbonePolyTest`; la suite dura ~5 minuti e ha 32 FAIL "storici" invariati da anni: sono la baseline, non errori nuovi).

## Regole fisse
- Jack del pannello patch: dire sempre il nome scritto sull'etichetta del Korg (ARP, SEQ, HOLD, LIVE LOOP, FREE, HOME...), mai solo il numero. Il jack RING dal 13 dic si chiama **BASS** (nel codice e nel manuale resta RING).
- Fai solo la modifica richiesta. Non cambiare la dimensione dei dati salvati nei preset senza dirmelo.
- "Builda" = compila **Standalone + VST3** e consegna: `PolyCarbon.exe` (root), cartella `PolyCarbon.vst3` e manuale `POLYCARBON_MANUALE_mXXX.md` (cancella i manuali vecchi) su Google Drive; **commit a ogni consegna**. Non modificare i sorgenti mentre gira una build di consegna. Controlla data e ora dei binari su Drive prima di dire "consegnato".
- Su Windows (PC `marco`): `cmake --build build --config Release --target CarbonePoly_Standalone` e `..._VST3`; mai rifare `cmake -B build` se CMakeLists e l'elenco file non cambiano; cancella .lib/.exp da `build\CarbonePoly_artefacts\Release\VST3`. **Su Linux la build di consegna VST3/exe Windows non e' possibile**: su Linux puoi leggere/modificare il codice, compilare e provare i test (`CarbonePolyTest`, serve JUCE 8.0.6 in `juce/`, non e' nel repo: `git clone --branch 8.0.6 --depth 1 https://github.com/juce-framework/JUCE juce`) e committare/pushare; le consegne Windows le fa il PC `marco`.
- Git: commit con autore Marco Carbone e trailer `Co-Authored-By: Claude`. Push su GitHub solo sul ramo `pagine`, repo privato; niente push senza che io lo chieda.
- Non mettere nome, progetto o email in servizi esterni. Non digitare mai password.

## Come PolyCarbon si lascia comandare via MIDI (verificato nel codice)
- **Shift** = Channel Pressure (>0 premuto, 0 rilasciato). **ESP 1-4** = CC 11, 88, 89, 90. **Tempo** = CC 91 (0 = segue Ableton, 1..127 = 57-183 BPM). **Preset** = Program Change.
- **Prese del pannello patch (35)**: NRPN, CC 99 = 4 (inserito) o 5 (tolto), CC 98 = presa, CC 6 = stessa presa. Tabella in `JACK_ETICHETTE.md` / `Source/Cables.h` (es. ARP 0, SEQ 1, SPLIT 2, HOLD 3, LIVE LOOP 6, BASS(RING) 8, HOME 9, LPF MG = SERUM 10, DRUMS 12, FREE 13, BOTH 16).
- Pagine: HOME, ARP, SEQ, FREE, LIVE LOOP, BASS/SERUM (stessa pagina, il jack inserito per ultimo decide), DRUMS. In HOME note C3..A3 = scena 1..10, C4..F#4 = mute dei 7 canali del mixer.
- MIDI OUT verso Ableton/Serum: 12 sorgenti (Live, Arp, Seq, Bass, Clock, Serum, Serum2..Serum7); SERUM 1..7 sui canali 1..7 della porta loopMIDI "PolyCarbon Serum". Nella pagina SERUM la manopola MASTER TUNE (CC 18) sceglie lo strumento 1..7. In HOME sei manopole sopra il mixer (FM MG/T.EXT, HPF MG/T.EXT, LPF MG/T.EXT, MG WAVE FORM, EG1 ATTACK, EG2 SUSTAIN LEVEL) = volume di SERUM 1..6. Mappa CC Korg -> Serum: `Source/SerumMap.h`.
- Sidechain (m226): HOME, ESP 1 = soglia (tutta a destra = spento). La cassa (BD sintetizzata + campioni con "kick" nel nome) abbassa tutti i suoni non-drums. Nelle DRUMS la manopola LPF PEAK = sidechain del suono dell'ultimo tasto. Uscita audio extra "Kick" del VST3 per il sidechain in Ableton.
- Regola "nessun suono si perde": i gesti che farebbero sparire un suono sono vietati con 5 lampi veloci di tutte le spie.

## Due PC (Windows) e un Linux
- `marco` (Win 10): sviluppo e build. `madca` (Win 11): dove suono, con Ableton 11/12, Serum, loopMIDI, Korg MS-20ic. Drive su `marco` = `G:\Il mio Drive`, su `madca` = `H:\`. Linux Mint (`mad@mad-HP-Pro3500-Series`, venv `~/fm1env`, Brave per il Web MIDI): usato per il firmware dell'FM-1.

## Aperto / da fare
- Da provare con Korg e Ableton veri: m226 (sidechain, uscita KICK), note ripetute in SERUM, disegni ESP 2 nel loop, volumi HOME.
- SEQ inserito sopra un'altra pagina resta in HOME (comportamento preesistente, da decidere con me).
- Volume in LIVE LOOP-SERUM: la manopola VOLUME manda CC 85 a Serum, non regola il volume interno: dire se vuole altro.
- Basso registrato dentro SEQ/FREE; nomi degli adesivi Korg; mascherina del pannello (`Mascherina/`); tempo 2 di SERUM (preset, macro rack); esempio Shift+portamento.

## NUOVO PROGETTO: far comandare PolyCarbon alla M-VAVE FM-1
La FM-1 NON e' un pedale: e' una mini groovebox/sintetizzatore tascabile (chip JieLi AC791N). Ho gia' un mio firmware custom, **LIVE DRUM by Marco Carbone** (8 tracce campionatore, sorgente `app.c` di ~1938 righe nel pacchetto `TR909-FM1-v33.zip` sul mio PC Linux Mint, non in questo repository), basato sul progetto pubblico GPL-3.0 `charlesvestal/fm1-loom` (sottomodulo `base` = fm1-base; toolchain Jieli + AC79 SDK; istruzioni in `BUILDING.md`). Build dispositivo: `python3 base/tools/build.py <progetto>` (output `.fwsc`); simulatore con `--host`. Installazione dal mio PC: `fm1_install.py ../tr909.fwsc --classic --yes` (FM-1 via USB finche' scrive "done"; se si blocca o appare "Felucca Update": scollega, ricollega e rilancia). Regole per quel lavoro: zip sempre con nuovo nome di versione (v34, v35...), CHIEDERMI prima di mandare uno zip, comando `unzip` insieme a quello di installazione con `--yes`, non cambiare la dimensione di `settings_t` senza dirmelo, fonti verificate (se non lo sai: "non lo so").
Obiettivo: far diventare la FM-1 un controller di PolyCarbon via USB MIDI (Shift, ESP 1-4, tempo, preset, jack come NRPN, scene in HOME), secondo la sezione "Come PolyCarbon si lascia comandare". Prima cosa da fare: verificare nel codice di fm1-base se puo' mandare note/CC MIDI in uscita via USB (so solo che riceve SysEx); poi chiedermi quali tasti e manopole devono comandare cosa e se il nuovo firmware sostituisce LIVE DRUM o ci convive come pagina in piu'. Non flashare nulla senza il mio ok. Sul PC Windows `marco` ci sono i backup dell'FM-1 in `Documents\M-Flasher\backups` (originale M-VAVE v15 e Felucca) e `M-Flasher.exe` in `Desktop\fm1`: non servono su Linux.

## Prima cosa da fare nella nuova sessione
1. `git clone https://github.com/ridertrackerpro/PolyCarbon.git` (serve `gh auth login` o un token: se manca, chiedimi di accedere io), `git checkout pagine`, leggi `CLAUDE.md`, `STATO_PROGETTO.md` e questo file.
2. Chiedimi cosa voglio fare.
