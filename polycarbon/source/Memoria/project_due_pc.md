---
name: project-due-pc
description: "Due PC distinti: sviluppo (Windows 10, utente marco) e PC dove Marco suona PolyCarbon (utente madca); Drive serve da trasferimento"
metadata:
  node_type: memory
  type: project
  originSessionId: 369ff14e-2756-4485-a7b3-6d2d1de80527
  modified: 2026-12-08T16:09:27.290Z
---

Marco lavora con me su un PC Windows 10 (utente `marco`, cartella C:\Users\marco\Desktop\CarbonePoly): qui si modifica, compila e si lancia il test bench. Il plugin NON lo usa su questo PC: suona su un altro PC (utente `madca`), dove scarica gli exe/vst3 da Google Drive (G:\Il mio Drive). Defender e hardware (Korg MS-20ic, MIDI-OX, loopMIDI, PadMIDI) sono sul PC `madca`: i log MIDI che incolla vengono da lì.

**Why:** Defender sul PC `madca` ha segnalato PolyCarbon.exe come "Comportamento sospetto" (8 dic 2026): non e' visibile nel registro Defender di questo PC. Il Get-MpThreatDetection locale mostra solo cio' che e' successo sul PC `marco`.

**How to apply:** non assumere che quello che vedo in Defender, nei driver MIDI o nella cartella Desktop locale sia lo stato del PC dove suona; per diagnosi sul PC `madca` servono suoi screenshot/log. Build solo Standalone su Drive, come da [[feedback-build-drive]].
