---
name: feedback-build-drive
description: "Quando Marco dice \"builda\": compila Standalone+VST3 e mette exe, vst3 e manuale aggiornato su Google Drive (G:), sostituendo i vecchi"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 369ff14e-2756-4485-a7b3-6d2d1de80527
  modified: 2026-12-07T16:36:44.854Z
---

Ad ogni "builda": compilare Standalone e VST3 e copiare su `G:\Il mio Drive`: `PolyCarbon.exe` (root), `PolyCarbon.vst3` (cartella intera, anch'essa in root: Marco vuole TUTTO nella home di Drive, mai in sottocartelle) e il manuale `POLYCARBON_MANUALE_mXXX.md` (root), sostituendo i vecchi.

**Why:** richiesta esplicita di Marco il 7 dic 2026; sostituisce la regola "solo Standalone" e "manuale solo su richiesta".
**How to apply:** Drive e' montato su G:\ (copia diretta, il connettore Drive non puo' modificare file altrui). cmake sta in `C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe` (non nel PATH). Rimuovere .lib/.exp dal VST3. Non toccato: `MyPlugins\PolyCarbon.exe` (vecchio, 26 nov) - chiedere se sostituirlo.

