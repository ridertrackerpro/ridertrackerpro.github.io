---
name: ableton-riferimento-e-polycarbon-fermo
description: "Dal 10 dic 2026 Marco vuole PolyCarbon lasciato com'e' (niente correzioni ai 4 bug) e un workflow di riferimento in Ableton Live 11 Suite con Serum e Max for Live"
metadata:
  node_type: memory
  type: project
  originSessionId: 369ff14e-2756-4485-a7b3-6d2d1de80527
  modified: 2026-12-11T12:35:07.717Z
---

Il 10 dic 2026 Marco ha detto: "tu lascia tutto com'e'" per PolyCarbon (non correggere ora i bug elencati: saturazione che entra da sola, delay in millisecondi, MORODER arpeggio/basso a velocita' doppia, sub a 0 dBFS). Modifichera' lui il tipo di arpeggio e di sequenza dal sequencer e mi dira' cosa ha cambiato: va memorizzato.

Mi ha chiesto di aprire Ableton Live 11 Suite su questo PC (installato in C:\ProgramData\Ableton e AppData\Roaming\Ableton\Live 11.3.10), creare una traccia nuova con Serum, Max for Live (sequencer, campionatore) e gli effetti di Ableton (reverb, delay), usare i campioni della libreria, e poi mappare i comandi del Korg MS-20ic.

**Why:** vuole un riferimento sonoro/di workflow in Ableton prima di toccare il codice, perche' dice che renderebbe piu' semplice correggere PolyCarbon.

**How to apply:** non modificare PolyCarbon senza richiesta esplicita nuova; usare il computer-use per Ableton (richiede il suo OK ad ogni app); non so pilotare i jack NRPN in Ableton. Vedi [[project-git-pagine]].

**11 dic 2026 - cambio di strada:** Marco aveva provato a far ricreare il synth su `madca` (Ableton 12, Serum, cervello JS + device Max, ramo GitHub `ableton`) ma la sessione di li' ha "fatto un disastro col MIDI". Decisione sua: si torna alla versione fatta su `marco` (set Live 11 `C:\Users\marco\Desktop\PolyCarbon_Ableton Project\PolyCarbon_Ableton.als`, Wavetable al posto di Serum, mappature CC via loopMIDI, copia nel repo al commit 5381c13) e si prosegue da qui. Il lavoro di `madca` resta nella storia del ramo `ableton` (ultimo commit utile 9337596; gli ultimi tre commit hanno tolto la cartella Ableton su richiesta di Marco): non usarlo senza una sua richiesta. Il ramo `pagine` e Drive non sono stati toccati.
