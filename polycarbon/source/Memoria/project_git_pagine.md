---
name: project-git-pagine
description: "Git locale + repo GitHub privato di PolyCarbon, ramo 'pagine' per il refactor a pagine; specifica delle pagine decisa il 7 dic 2026"
metadata:
  node_type: memory
  type: project
  originSessionId: 369ff14e-2756-4485-a7b3-6d2d1de80527
  modified: 2026-12-07T18:25:42.463Z
---

Repo git locale in CarbonePoly (main = m190, commit iniziale) e remoto privato https://github.com/ridertrackerpro/PolyCarbon (gh installato, login fatto il 7 dic 2026). Refactor su ramo `pagine`; ogni consegna = commit (m191, ...). Esclusi da git: build, juce, zip.

Specifica pagine: vedi sezione "SPECIFICA PAGINE" in POLYCARBON_MANUALE. Ogni pagina (ARP, SPLIT, SEQ, FREE, LIVE LOOP, DRUMS, FOLLOW) e' autonoma, l'ultimo jack di pagina inserito comanda, effetti per pagina (jack effetto appartiene alla pagina attiva al momento dell'inserimento), DRUMS: rev/delay solo per colpo, drive e sat globali; il suono si spegne solo con jack staccato >3 s.

SPLIT (priorita' alta, deciso 7 dic): funziona solo in ARP e SEQ (pagina a cui e' agganciato, l'ultima inserita); basso a mano senza effetti, sub solo distorsione. Altre pagine possibili in futuro (da proporre, non ora).

**Why:** Marco non si trova con i flag a coppie (bug SEQ->LIVE LOOP); vuole lavorare "a pagine".
**How to apply:** git add/commit a ogni consegna; PowerShell: gh in `C:\Program Files\GitHub CLI\gh.exe`. Vedi [[feedback-build-drive]].
