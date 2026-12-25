---
name: feedback-commit-ogni-consegna
description: "Ogni modifica/consegna va salvata con un commit git sul ramo corrente, per poter tornare a una versione buona"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 369ff14e-2756-4485-a7b3-6d2d1de80527
  modified: 2026-12-08T17:14:02.056Z
---

Marco vuole un commit su git per ogni consegna (e ogni cambiamento importante), cosi' se qualcosa non va si torna alla versione giusta guardando i commit, senza riscrivere il codice.

**Why:** l'8 dic 2026 un'aggiunta (pad MIDI come jack virtuali) ha rotto la logica dei jack e non c'era un commit pulito di prima: l'ultimo era m194 e tutto il lavoro di quel giorno era solo nella cartella. Si e' dovuto spegnere la funzione a mano invece di tornare indietro con git.

**How to apply:** prima di una modifica grossa o di una build consegnata, controllare `git status` e fare un commit (ramo `pagine`, messaggio in italiano, con la riga Co-Authored-By richiesta). Se Marco dice che qualcosa non va, cercare nel log l'ultima versione giusta e confrontare (`git diff`) invece di riscrivere. Vedi [[project-git-pagine]] e [[feedback-build-drive]].
