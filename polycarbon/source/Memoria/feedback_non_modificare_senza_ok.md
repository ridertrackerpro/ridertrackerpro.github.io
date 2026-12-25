---
name: non-modificare-senza-ok
description: Se Marco fa una domanda o descrive un workflow, rispondere soltanto; mai modificare codice finche' non dice "ok, facciamo la modifica"
metadata:
  type: feedback
---

Quando Marco fa una domanda ("dimmi se e' cosi'") o descrive come vuole lavorare, devo solo rispondere: e' cosi' o no, come funziona adesso, cosa servirebbe modificare. Niente modifiche al codice, niente preparare modifiche "in background", niente test o build, finche' non dice esplicitamente ok.

**Why:** il 12 dic 2026, dopo la descrizione del suo workflow, ho iniziato a modificare il codice (suono INIT, chiusura strato) senza permesso; lui si e' arrabbiato ("non e' che stai modificando il codice senza il mio permesso?"). Vuole anche risposte nette, mai "non lo so": se serve, verificare leggendo il codice, ma senza scrivere.

**How to apply:** domanda o descrizione = solo risposta (lettura del codice ammessa). Proporre le modifiche in elenco e aspettare "ok". Le modifiche non richieste gia' fatte vanno dichiarate subito. Vedi [[feedback_build_drive]] per la consegna.
