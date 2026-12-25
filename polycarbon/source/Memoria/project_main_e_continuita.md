---
name: project-main-e-continuita
description: Regole decise da Marco il 13 dic 2026 su main (LIVE LOOP, SEQ, FREE), basso/drums/SERUM agganciati e gesti vietati con 5 lampi
metadata:
  type: project
---

Schema deciso da Marco (13 dic 2026), "spettacolo live che non si ferma":
- Le MAIN che registrano sono LIVE LOOP, SEQ e FREE (adesivo "ARP FREE" sul Korg, presa 13, il sequencer col click). ARP puro e HOLD non registrano.
- Basso, drums e SERUM devono seguire la logica della main a cui sono agganciati e NON suonare senza main (risposta "si"); cambiando main il basso continua (non si ferma).
- Un gesto che fermerebbe/sostituirebbe un suono che gira e' VIETATO con 5 lampeggi di tutte le spie. Si puo' sempre rientrare in una pagina per cambiare parametri. Il suono si ferma solo togliendo il jack per piu' di 5 s.
- FREE ripetuto NON diventa a strati (deciso: lasciare cosi'): vietato sostituire il giro che suona.
- ESP 1 nel basso: prima posizione = LIBERO (polifonico, dura quanto il tasto), poi i disegni a tasto sempre attivo.

**Fatto m216:** loop (off prima di on), basso LIBERO, divieto Shift in Play per SEQ e FREE con 5 lampi.
**Fatto m217:** basso e SERUM muti senza main (LIVE LOOP/SEQ/FREE inserito). Drums gia' del live loop.
**Da fare:** basso che registra dentro SEQ e FREE (oggi solo nel LIVE LOOP); serve un disegno (step del SEQ ha solo l'altezza, FreeTake solo note del synth). Blocco del SEQ gia' presente da m206.

**Why:** Marco suona dal vivo, niente deve fermarsi. **How to apply:** ogni nuova funzione va controllata contro "ferma il suono?": se si', 5 lampi (ledBlocked()).
