# Jack del pannello patch: etichetta Korg -> numero presa -> funzione

Fonte: `Source/PluginEditor.cpp` (nomi, ~riga 577) e `Source/Cables.h` (`kPhysToFunc`). Aggiornato a m213 (nessun jack cambiato).
Il numero presa e' l'ID NRPN mandato dal controller (CC99 = 4 inserito / 5 tolto, CC98 = numero presa, CC6 = stesso numero). Presa 0 = prima in ordine.
I nomi DRUMS/LIVE LOOP/HOME sono quelli attuali (la copia vecchia m111 ha etichette superate: non usarla).

| Presa (NRPN) | Etichetta sul Korg | N. funzione interna |
|---|---|---|
| 0 | ARP | 2 |
| 1 | SEQ | 4 |
| 2 | SPLIT | 26 |
| 3 | HOLD | 32 |
| 4 | SUB | 24 |
| 5 | OCT | 0 |
| 6 | LIVE LOOP | 25 |
| 7 | FOLLOW | 5 |
| 8 | RING | 9 |
| 9 | HOME | nessuna (EMPTY) |
| 10 | LPF MG = SERUM (m214, ex DRUMS 808) | 9 (stessa pagina di RING: basso verso MIDI OUT "SERUM PAGE", muto in PolyCarbon) |
| 11 | HPF MG (libero dal m208, ex DRUMS 606) | nessuna (EMPTY) |
| 12 | DRUMS (WHEEL) | 27 |
| 13 | FREE | 11 |
| 14 | KICK LFO | 18 |
| 15 | WIDER | 19 |
| 16 | BOTH | 12 |
| 17 | PING PONG | 22 |
| 18 | UNISON | 14 |
| 19 | DETUNE | 16 |
| 20 | WHITE | 23 |
| 21 | REV FREEZE | 1 |
| 22 | DLY FREEZE | 6 |
| 23 | DLY DARK | 15 |
| 24 | DLY FB | 8 |
| 25 | DRIVE | 3 |
| 26 | DRIVE TONE | 30 |
| 27 | DRIVE MIX | 31 |
| 28 | SAT | 7 |
| 29 | REV | 29 |
| 30 | REV L | 20 |
| 31 | REV DARK | 28 |
| 32 | DLY | 33 |
| 33 | DLY TIME | 10 |
| 34 | EFX D/W | 34 |

Note: HOME = presa senza funzione propria (EMPTY): serve a uscire dal live loop e a tornare a suonare il synth. Funzioni senza presa: EG2 REL e funzioni storiche non piu' raggiungibili da cavo. Dal m208 la batteria e' una sola pagina: DRUMS = WHEEL; i kit (808, 909, 606, CR78, SAMPLER) si sfogliano con ESP 1. HPF MG e LPF MG sono liberi.
