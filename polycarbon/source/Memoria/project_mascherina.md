---
name: project-mascherina-pannello
description: "Mascherina MS-20ic: misure di Marco ancora da arrivare + proposta etichette colorate (fogli ETICHETTE_1-4), manca l'abbinamento foro-adesivo dei jack"
metadata:
  node_type: memory
  type: project
  originSessionId: 369ff14e-2756-4485-a7b3-6d2d1de80527
  modified: 2026-12-11T22:38:07.590Z
---

11 dic 2026: m209 consegnata (HOME = regia). Marco vuole una mascherina da stampare con tutti i fori (36 pot, 35 jack, 5 led) e 31 rettangoli (16 sezioni + 15 riquadri), con le etichette PolyCarbon gia' stampate (NON adesivi da attaccare dopo).

**Misure (aperto):** cartella `Mascherina/` (fori.py, rett.py, genera.py, FOGLIO1-4 PNG). Il disegno NON e' in scala. Marco misura col calibro e mi da: A,B (pannello), D,G,L (diametri), X/Y di ogni foro dal bordo sinistro/alto, per le sezioni solo L e H, per i riquadri a,b,L,H dalla sezione. Mascherina = unico rettangolo fino al bordo, nessun bordo interno.

**Etichette colorate (proposta, commit 2a6e863 e 181e1cd, non pushati):** `Mascherina/etichette.py` genera `ETICHETTE_1_regole.png` (colori, tasti HOME), `ETICHETTE_2_pannello.png` (pannello a sezioni pastello per funzione del synth + tabella ESP per pagina), `ETICHETTE_3_jack.png` (35 adesivi per famiglia), `ETICHETTE_4_patch.png` (zona patch con scritta sopra il foro). Regola: colore = pagina (HOME oro, ARP/SPLIT blu, SEQ verde, FREE viola, LIVE LOOP rosso, BASSO/RING arancio, SUB marrone, DRUMS azzurro, EFFETTI magenta, MODIFICATORI grigio-blu, LIBERO bianco). Sfondi pastello diversi dai colori pagina, contrasti verificati WCAG. Manopole: nome Korg + riquadro "HOME: MIX ARP" ecc.; EG2 HOLD = VALUE; ESP1-4 anello a spicchi + tabella per pagina; ESP5 = TEMPO.

**Bloccato su:** manca l'abbinamento foro del Korg -> adesivo PolyCarbon dei 35 jack (il codice ha solo l'ordine delle prese del controller `kPhysToFunc`, non la posizione fisica; non indovinare). Serve una foto della zona patch con gli adesivi leggibili, oppure lista "foro 37-71 = adesivo". Poi chiamare `patch(mapping)` in etichette.py (mapping = {numero foro: nome adesivo}) e rifare il foglio 4 definitivo. Da verificare: ESP in FREE/LIVE LOOP (assunte uguali ad ARP), FOLLOW tolto dal m199 ma con presa.

**Why:** Marco non legge file speciali (solo PNG); precisione al mm; stampato gia' con le diciture.

**How to apply:** consegnare sempre PNG; prova su carta prima del materiale vero; le etichette HOME restano in `SCHEMA_ETICHETTE_m209.md`. Quando Marco richiama il discorso, chiedere/usare la foto per il mapping dei jack.

**Nota 12 dic:** sul Korg di Marco la manopola ESP 5 e' gia' scritta TEMPO (non THRESHOLD LEVEL): nessun conflitto di nome col SIDECHAIN, che sta su ESP 1. Chiamarla sempre TEMPO.

**13 dic (m214):** il jack LPF MG (foro 11 del Korg, ex DRUMS 808) ora e' la pagina SERUM: sul faceplate l'adesivo resta scritto **LPF MG** (nome Korg), famiglia BASSO (arancio), descrizione "pagina SERUM (MIDI)", come RING. HPF MG resta l'unico LIBERO. Foglio ETICHETTE_3 e 2 gia' rigenerati; il foglio 4 attende sempre l'abbinamento foro-adesivo. Da stampare: riga "SERUM / LPF MG" accanto a RING.
