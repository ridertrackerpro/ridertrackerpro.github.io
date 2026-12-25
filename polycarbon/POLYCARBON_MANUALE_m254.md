
## m134 — REV FREEZE e DLY FREEZE a strati
- Staccando e riattaccando il jack REV FREEZE (MG TRI) o DLY FREEZE (MG SQR) il riverbero/delay congelato prima NON sparisce: resta e si sfuma in 15 s, mentre il nuovo strato parte da volume 0 (VALUE lo alza) e si somma.
- Fino a 4 strati per ciascuno; se sono pieni viene riciclato il più debole tra quelli già staccati.
- Anche stacco/riattacco rapidissimo (stesso istante) crea un nuovo strato.

## m135 — correzione freeze a strati
- Jack REV FREEZE / DLY FREEZE staccato e riattaccato entro 5 s: i freeze di prima restano congelati e si accavallano ai nuovi. Oltre 5 s senza jack tutti sfumano in 15 s.

## m137 — attesa dopo lo stacco: 5 secondi su tutti i jack
- Staccato un jack, la funzione resta attiva col suo valore per 5 secondi (prima 3); riattaccato nello stesso slot entro 5 s riprende il controllo di VALUE. Vale anche per REV FREEZE e DLY FREEZE (strati congelati finché il jack manca meno di 5 s, poi sfumano in 15 s).

## m138 — LIVE LOOP (jack ex OCT UP)
- Etichetta: OCT UP diventa **LIVE LOOP** (la funzione OCT UP, +1 ottava a entrambi i VCO, non esiste più).
- Inserisci il jack: la PRIMA nota che premi fa partire la registrazione (nessun click, nessun tempo). Suoni con le durate che dai tu.
- **Shift PREMUTO** (alla pressione) chiude: il giro dura dalla prima nota allo Shift e parte subito in loop. Bip acuto alla chiusura.
- Le note suonate dal vivo non vengono mai assorbite: suonano come sempre sopra il loop e non vengono registrate dopo la chiusura.
- Shift tenuto 1 secondo (senza muovere manopole) = cancella il giro (bip basso); la nota dopo ne inizia uno nuovo.
- Togliendo il jack (dopo i 5 s di attesa) il loop si ferma. Massimo 60 s di registrazione, poi si chiude da sola.
- Inserire o togliere il jack non ferma niente d'altro: arpeggio, REV FREEZE, DLY FREEZE e le note tenute continuano.
- Il loop suona con il motore normale (segue manopole ed effetti). Non viene salvato nei preset.
- Durante la registrazione, premere Shift chiude il giro: per cambiare VCO sulle manopole doppie aspetta la chiusura.

## m140 — LIVE LOOP: jack tolto = si spegne
- Togliendo il jack LIVE LOOP, dopo i 5 s di attesa il giro si spegne del tutto (come ogni altra funzione: dopo i 5 s tutto quello che dipende da quel jack si spegne; i freeze sfumano in 15 s). Rientrando entro 5 s non cambia niente.
- Staccare e riattaccare SPLIT (o altri jack) NON ferma il loop: le sue voci sono risparmiate dal reset della performance. Arpeggio e accordi ripartono da zero cambiando modalità, come prima.
- Shift tenuto 1 s (senza muovere manopole, jack inserito) cancella il giro; la nota dopo ne inizia uno nuovo.

## m141 — LIVE LOOP come looper a strati
- Dopo aver chiuso il primo giro con Shift: stacca e riattacca il jack LIVE LOOP entro 5 secondi e parte subito (senza aspettare il giro dopo) un nuovo strato. Registra esattamente un giro intero, allineato al loop, e si chiude da solo: niente Shift. Bip breve alla chiusura dello strato.
- Fino a 4 strati in totale (primo compreso). Al quinto si ricicla il più vecchio dopo il primo.
- Staccare/riattaccare SPLIT non tocca il loop. Jack LIVE LOOP staccato oltre 5 s: tutti gli strati si spengono. Shift tenuto 1 s (jack inserito, senza muovere manopole) cancella tutto.

## m142 — LIVE LOOP senza bip
- Il LIVE LOOP non emette più nessun bip (chiusura, strato chiuso, cancellazione): è completamente silenzioso, nessun click e nessun bip. Il feedback resta solo quello che senti: il loop che parte.

## m143 — LIVE LOOP: riscontri con le spie del Korg
- Spia VOLUME sempre accesa con il LIVE LOOP attivo.
- In attesa della prima nota: TRIG fissa.
- In registrazione: TRIG fissa + MG che lampeggia piano (2 volte al secondo circa).
- Giro che suona: MG lampo a ogni ripartenza del giro.
- Durante la registrazione di uno strato: TRIG fissa. EG accesa con 2 o più strati, PEAK accesa con 3 o più.
- Se SEQ o FREE sono attivi, le spie restano quelle loro.

## m144 — DRUMS (606 / 808 / 909) nel LIVE LOOP
- Jack: **HPF MG = DRUMS 606** (stile TR-606 / Behringer RD-6), **LPF MG = DRUMS 808**, **WHEEL = DRUMS 909**. LPF EG2 resta EMPTY (libero). Servono insieme al jack **LIVE LOOP**; senza LIVE LOOP la batteria e' inattiva. Se ne inserisci piu' d'uno vince 909 > 808 > 606.
- Tasti (12 note ripetute su tutta la tastiera, da Do): cassa, tom basso, rullante, tom alto, clap, hi-hat chiuso, hi-hat aperto, piatto; poi cassa, tom basso, rullante, clap. L'hi-hat chiuso spegne quello aperto. Velocita' alta = accento.
- I colpi si registrano nel LIVE LOOP (anche per primi, senza synth) fino a 20 strati (riattacco del jack LIVE LOOP entro 5 s = nuovo strato). Cambiando kit il giro suona col kit nuovo.
- Manopole: ATTACK / DECAY / SUSTAIN / RELEASE di EG2 (la durata la decidono le manopole: sustain alto = il suono resta, release lungo = si spegne piano), LPF CUTOFF (da 0,7 in su tutto aperto), TUNE = intonazione +-12 semitoni sulla batteria. VALUE = volume dell'ultimo suono suonato. Passano da phaser, delay, riverbero, drive e volume.
- Jack DRUMS tolto oltre 5 s: i colpi escono dal giro e la batteria si ferma. Il resto (synth in loop, freeze, note tenute) continua.
- Suoni sintetizzati (nessun campione): approssimano 606/808/909, non sono confrontati a orecchio con le macchine. Funzione per WAV al posto della sintesi presente nel codice ma non ancora collegata a una cartella.
- Adesivi: LPF MG -> DRUMS 808; HPF MG -> DRUMS 606; WHEEL -> DRUMS 909; LPF EG2 -> EMPTY. Le funzioni vecchie su queste prese (HPF MG, LPF MG, WHEEL sul vibrato) non ci sono piu'.

## m145 — LIVE LOOP: Shift breve = toglie l'ultimo strato
- Con il giro che suona, un Shift BREVE (premi e rilascia, senza muovere manopole o tasti) toglie l'ultimo strato; piu' Shift brevi di fila tolgono uno strato alla volta, fino al primo; tolto anche il primo il giro e' vuoto e riparti con la prima nota.
- Vale per gli strati di note del synth e di batteria (stessa lista di strati, anche misti). Durante la registrazione di uno strato lo Shift breve annulla lo strato in corso.
- Il primo Shift che chiude la registrazione e fa partire il loop non toglie niente al rilascio. Shift tenuto 1 s = cancella tutto (come prima).

## m146 — DRUMS: mute con Shift breve
- Con DRUMS + LIVE LOOP inseriti: Shift sotto i 250 ms = mute della batteria (il giro e la registrazione continuano, i tasti non suonano ma i colpi si registrano); un altro Shift breve = smute. Il synth e le altre note non cambiano.
- Shift da 250 ms a 1 s senza muovere nulla = toglie l'ultimo strato; Shift tenuto 1 s = cancella tutto; Shift con manopola o tasto mosso = cambio valori dei parametri (VCO1), come prima.
- Senza DRUMS inserito, Shift breve toglie l'ultimo strato (come m145). Mute azzerato quando si toglie DRUMS o LIVE LOOP.

## m147 — Mute della batteria solo FUORI dal live loop
- Dentro il live loop (registrazione, nessun altro jack inserito dopo) non si muta niente: Shift da solo sotto 1 s = toglie l'ultimo strato, Shift tenuto 1 s = cancella tutto.
- Si ESCE dal live loop inserendo un altro jack qualsiasi, in qualsiasi slot (anche uno EMPTY). Non contano i jack DRUMS 606/808/909 e LIVE LOOP. Riattaccare SPLIT o ARP vale come uscita.
- Fuori dal live loop: Shift sotto 250 ms = mute / smute della batteria (giro e registrazione continuano); Shift da 250 ms a 1 s = toglie l'ultimo strato; Shift tenuto 1 s = cancella tutto; Shift con manopola o tasto mosso = cambio parametri (VCO1).
- Si RIENTRA staccando e riattaccando il jack LIVE LOOP entro 5 s (nuovo strato, mute tolto). Jack tolto oltre 5 s = quella funzione si ferma.

## m148 — Gesti Shift separati: dentro il live loop / fuori
- DENTRO il live loop: Shift breve = toglie l'ultimo strato (uno alla volta), Shift tenuto 1 s = cancella tutta la sequenza; nessun mute.
- FUORI (inserito un altro jack, anche EMPTY; non contano DRUMS 606/808/909 e LIVE LOOP): Shift sotto 250 ms = mute / smute della batteria; qualsiasi altro Shift non fa niente (non toglie strati, non cancella).
- Per correggere: stacca e riattacca il jack LIVE LOOP entro 5 s (rientro, parte un nuovo strato): primo Shift breve = annulla quel nuovo strato, i successivi tolgono gli strati registrati prima. Shift con manopola o tasto mosso = cambio parametri VCO1, come sempre.

## m149 — DRUMS: campioni veri (37 per kit) e PITCH
- Cartelle in Documenti\PolyCarbon\Drums: 606, 808, 909. Dentro ognuna fino a 37 file (WAV, AIF, AIFF, FLAC): in ordine di nome (natural sort: usa 01, 02 ... 37 davanti) il primo file sul primo tasto (C3, nota 48), l'ultimo sull'ultimo (C6, nota 84). Se i file sono meno, i tasti oltre restano muti. Una cartella vuota = quel kit suona dalla sintesi (606/808/909 sintetizzati, approssimati). Si caricano all'apertura del plugin (dopo aver aggiunto file, richiudi e riapri).
- Il kit lo sceglie il jack: DRUMS 606 (HPF MG), DRUMS 808 (LPF MG), DRUMS 909 (WHEEL), sempre con LIVE LOOP. Se piu' d'uno: 909 > 808 > 606.
- PITCH: DENTRO il live loop con DRUMS la manopola PITCH del VCO2 (sotto la forma d'onda) regola solo il tono dei suoni di batteria, +-12 semitoni (campione letto piu' veloce / piu' lento, come un campionatore). Fuori dal live loop (altro jack inserito) torna a regolare il VCO2; la batteria tiene l'ultimo tono. Con Shift la manopola fa il suo lavoro di sempre. TUNE non agisce piu' sulla batteria.
- ATTACK / DECAY / SUSTAIN / RELEASE, CUTOFF, VALUE (volume dell'ultimo suono) valgono anche sui campioni; il release sui campioni puo' solo accorciare.

## m150 - Pagina DRUMS (7a scheda)
- In alto 606 / 808 / 909; per ogni kit 37 quadratini (C3..C6) dove trascini i file WAV/AIF/FLAC dal PC (piu' file insieme = riempiono i quadratini di seguito).
- Clic = ascolta, doppio clic = scegli file, clic destro = svuota. I campioni suonano a pitch 0 (come caricati); il pitch si cambia solo con la manopola PITCH del VCO2 dentro il live loop.
- Preset batteria: menu + SAVE / SAVE AS / DEL; SET AS DEFAULT = kit richiamato a ogni avvio. File in %APPDATA%\PolyCarbon\drumkits. Il kit e' salvato anche nello stato del plugin.
- Senza default: cartelle Documents\PolyCarbon\Drums\606 | 808 | 909 (max 37 file, in ordine).

## m151 - LIVE LOOP armato con Shift
- Jack LIVE LOOP inserito: le note si suonano e si preascoltano liberamente (batteria compresa), senza registrare.
- Shift BREVE (sotto 2 s) = ARMA (1 lampo di tutte le spie). La PRIMA nota dopo l'armo fa partire la registrazione; Shift la chiude e parte il giro.
- A giro che suona: suoni pure sopra senza registrare; Shift breve = arma, la prima nota fa partire lo strato, che registra un giro intero e si chiude da solo (niente Shift alla fine). Shift breve ancora = disarma. Stacco/riattacco del jack LIVE LOOP entro 5 s = armo.
- Shift tenuto 2 s (rilascio fra 2 e 4 s) = toglie l'ultimo strato (2 lampi). Tenuto 4 s o piu' = cancella tutto (4 lampi).
- Spie: armato = TRIG fissa da fermo, TRIG che lampeggia a giro che suona; strato in registrazione = TRIG fissa.
- Invariato: fuori dal live loop (altro jack inserito) Shift sotto 250 ms = mute/smute batteria; Shift + manopola/tasto resta il cambio parametro.

## m152 - Uscita dal live loop con DRUMS
- Inserendo un altro jack (qualsiasi, anche EMPTY) si esce dal live loop: la tastiera torna a suonare il SYNTH anche con il jack DRUMS inserito. Il giro di batteria registrato continua a suonare.
- Fuori dal live loop la manopola VALUE non regola piu' il volume dei suoni di batteria (resta dell'altro jack).
- Si rientra staccando e riattaccando il jack LIVE LOOP entro 5 s (arma un nuovo strato).

## m153 - Autoquantizzazione in ottavi nel LIVE LOOP
- Alla chiusura del giro (Shift) il giro viene diviso in N ottavi uguali: N e' scelto per mettere gli attacchi in griglia al meglio (preferiti multipli di 8, poi 4, poi 2; ottavo fra 0,15 e 0,6 s). Non conta dove premi Shift.
- Gli attacchi si agganciano all'ottavo piu' vicino; le durate si arrotondano agli ottavi (minimo un ottavo). Vale anche per la batteria.
- Gli strati sovrapposti usano la stessa griglia del primo giro (posizione assoluta nel giro), quindi restano allineati anche se il primo tasto dello strato non e' sul battere.
- Sempre attiva, nessun comando.

## m154 - Tempo nel LIVE LOOP (manopola TEMPO, lampo senza click)
- Shift breve arma: parte un lampo della spia MG a ogni quarto, al tempo della manopola TEMPO (ESP 5; con sync host, il tempo dell'host). Giri la manopola finche' il lampo e' del tempo che vuoi. Nessun click.
- La PRIMA nota blocca il tempo, diventa il battere 1 e il lampo riparte da li'.
- Chiudendo con Shift il giro dura un numero intero di quarti (arrotondato al piu' vicino, non conta dove premi Shift) e le note si agganciano agli ottavi di quel tempo (batteria compresa). Gli strati usano la stessa griglia.
- A giro che suona la spia MG lampeggia a ogni quarto del giro (guida per gli strati).
- Se il tempo non e' noto la griglia si cerca da sola sulle note (m153).
- Durata massima della registrazione del giro: 10 minuti (prima 60 s). Oltre si chiude da sola.

## m155 - Livello uniforme dei campioni batteria
- Ogni campione caricato (drag and drop, cartelle, preset) viene portato a picco 0,9 al caricamento: un file registrato basso suona forte quanto uno forte. Il file su disco non viene modificato.
- Il volume del singolo suono si regola sempre con VALUE (ultimo suono suonato).

## m156 - Volume generale della batteria sulla manopola VOL/LVL
- Dentro il live loop con un jack DRUMS inserito, la manopola VOL/LVL (volume della MS-20) regola il volume generale della batteria: a meta' corsa = livello di base, tutta a sinistra = silenzio, tutta a destra = il doppio. Il volume del synth non si muove.
- Appena esci (altro jack inserito) la manopola torna al volume del synth: il volume del synth riparte dal valore che aveva prima, si muove solo quando giri la manopola.
- Il volume generale della batteria resta fino alla chiusura del plugin (non e' salvato nei preset). Il volume dei singoli suoni resta su VALUE.

## m157 - Effetti della batteria: ogni colpo ricorda i suoi
- La batteria ha una catena di effetti propria (phaser, flanger, riverbero con amount/decay/damp, WIDER), separata da quella del synth.
- Dentro il live loop: inserendo/togliendo i jack degli effetti mentre suoni i colpi, ogni colpo registrato si porta dietro gli effetti attivi quando l'hai suonato e li rimette quando torna nel giro.
- Fuori dal live loop (altro jack inserito) gli effetti nuovi e quelli girati dopo toccano solo il synth: la batteria registrata mantiene quelli con cui e' stata registrata.
- Nota: gli effetti cambiano al momento di ogni colpo; le code di colpi vicini prendono quelli dell'ultimo colpo. Distorsione e delay non hanno mai toccato la batteria.

## m158 - Saturazione, delay e riverbero sui colpi di batteria
- La catena effetti della batteria ora comprende anche SATURATORE (jack SAT) e DELAY (jack DLY, DLY TIME, DLY FB, DLY DARK, PING PONG, EFX D/W), oltre a riverbero (REV, REV L, REV DARK), phaser, flanger e WIDER.
- Flusso: dentro il live loop provi i colpi, dai gli effetti inserendo/togliendo i jack, Shift arma, registri, Shift chiude. Il colpo registrato tiene i suoi effetti. Il colpo successivo suonato asciutto (togli i jack) resta asciutto, e cosi' via. Fuori dal live loop gli effetti toccano solo il synth.
- Dentro il live loop i jack degli effetti (SAT, REV, REV L, REV DARK, DLY, DLY TIME, DLY FB, DLY DARK, PING PONG, EFX D/W, WIDER) NON sono piu' un'uscita: si possono inserire senza lasciare il live loop. Ogni altro jack (anche EMPTY) resta l'uscita.
- VALUE: dopo aver inserito un jack effetto regola quell'effetto; appena suoni un colpo torna al volume dell'ultimo suono di batteria.
- Freeze (REV FREEZE, DLY FREEZE) e DRIVE non agiscono sulla batteria.

## m159 - Inserire FREE non ferma l'arpeggio
- Inserendo (o togliendo) il jack FREE l'arpeggio in corso, i tasti tenuti e il latch non si fermano piu': prima il passaggio azzerava tutto il synth. Il giro del live loop e la batteria non erano toccati.
- Restano come prima i reset quando cambia la modalita' di gioco (ARP, CHORD ecc.) o con il jack SEQ.

## m160 - Synth sopra la batteria nel live loop
- Con un jack DRUMS inserito e il giro che suona, staccando e riattaccando il jack LIVE LOOP (entro 5 s) i tasti suonano il SYNTH invece dei colpi, e Shift arma lo strato come sempre; la batteria registrata continua a girare. Per tornare ai colpi si stacca e riattacca un jack DRUMS (606, 808 o 909).
- Mentre suoni il synth le manopole VOL/LVL, PITCH del VCO2 e VALUE tornano alle loro funzioni normali; con i colpi regolano la batteria.
- Un nuovo strato di batteria si arma con Shift (il riattacco di LIVE LOOP serve ora per passare ai tasti synth).

## m161 - Quantizzazione in sedicesimi (LIVE LOOP)
Le note registrate nel live loop si agganciano ai SEDICESIMI (prima ottavi). Con tempo bloccato (manopola TEMPO) la griglia e' beat/4; senza tempo il giro e' diviso in N sedicesimi scelti per mettere meglio in griglia gli attacchi (preferendo multipli di 16, 8, 4).

## m162 - Mute dei suoni di batteria con il PORTAMENTO
Solo dentro LIVE LOOP + DRUMS: PORTAMENTO tutto a sinistra = ogni tasto muta quel suono di batteria nel giro (non suona e non registra); PORTAMENTO tutto a destra = ogni tasto lo riattiva; in mezzo la tastiera suona normale. Fuori (altro jack inserito, synth sui tasti) il PORTAMENTO fa il suo lavoro di sempre. Cancellando il giro i suoni tornano tutti attivi.

## m163 - Quantizzazione di nuovo in OTTAVI
Tornata la griglia a ottavi (i sedicesimi erano troppo sensibili). Resta il mute dei suoni di batteria con il PORTAMENTO (m162).

## m164 - Nessun armo automatico al riattacco
Stacco e riattacco del jack LIVE LOOP (per passare dai drums al synth) non arma piu la registrazione: si arma sempre con Shift breve, poi il primo tasto fa partire lo strato.

## m165 - FREE insieme al LIVE LOOP
- Con FREE (o SEQ) inserito lo Shift e' del loro sequencer: non muta piu la batteria del live loop.
- Con il giro che suona, FREE usa il tempo bloccato del live loop e i suoi click partono sulla fase del giro (il battere e' l'inizio del giro).

## m166 - VALUE resta sull'effetto
Dentro LIVE LOOP + DRUMS, con un jack effetto inserito (SAT, REV, REV L, REV DARK, DLY, DLY TIME, DLY FB, DLY DARK, PING PONG, EFX D/W, WIDER) la manopola VALUE regola l'effetto anche dopo aver suonato un colpo. Tolti tutti i jack effetto, VALUE torna al volume dell'ultimo suono.

## m167 - VALUE non regola piu il volume dei suoni di batteria
Il volume dei suoni di batteria si regola solo con VOL/LVL (master drums). VALUE serve solo agli effetti dei jack.

## m168 - Volume senza salti all'uscita dal live loop
Dopo aver usato VOL/LVL come master drums, uscendo dal live loop il volume del synth non salta: la manopola riprende a regolarlo solo dopo aver raggiunto (o superato) il valore attuale.

## m169 - Effetti staccati a fine registrazione
Quando si chiude una registrazione nel live loop gli effetti dei jack restano accesi com'erano (dal m251; prima si staccavano e si azzeravano, strati vecchi compresi).

## m170 - Effetti della batteria colpo per colpo
Ogni colpo di batteria porta le sue mandate (riverbero, delay, saturazione, phaser, flanger, wider). Un colpo secco (es. la cassa del giro) non spegne piu' gli effetti degli altri colpi: niente piu' riverbero corto e distorto. I parametri di ogni effetto (decadimento, tempo delay...) cambiano solo con i colpi che lo usano.

## m171 - VOL/LVL regola solo l'ultimo suono di batteria
Dentro LIVE LOOP + DRUMS la manopola VOL/LVL regola il volume del solo suono che hai suonato per ultimo (gli altri restano come sono); VALUE resta solo per gli effetti dei jack. Non esiste piu' il volume generale della batteria dalla manopola. Fuori dal loop il volume del synth riparte solo quando la manopola lo raggiunge.

## m172 - Spia del primo quarto nel LIVE LOOP
Quando il giro suona (e mentre registri), la spia MG lampeggia a ogni quarto e la spia EG lampeggia solo sul primo quarto della battuta (il battere, come in FREE; il giro parte sempre dal battere). Con 2 o piu' strati si accende la PEAK (prima EG con 2 e PEAK con 3). Con FREE inserito e ancora senza click si vedono le spie del giro. Verificato: i click di FREE sono sugli ottavi del giro e il click alto cade sull'inizio del giro.

## m173 - Spia EG anche da armato
Con il live loop armato (prima della prima nota) MG lampeggia a ogni quarto e EG ogni 4 quarti, come durante la registrazione e il giro.

## m174 - FREE agganciato al giro del LIVE LOOP
Quando FREE registra con il giro del live loop che suona: la registrazione dura un numero intero di giri (arrotondato al piu' vicino, massimo 32 quarti), riparte quando il giro e' di nuovo dove e' iniziata la registrazione e resta agganciato alla stessa fase del giro, giro dopo giro. FREE segue sempre il tempo bloccato del live loop. Senza giro che suona FREE funziona come prima.

## m175
- Spie MG/EG/PEAK: se cambiano nello stesso istante (nota sul battere) i messaggi alle spie, uno ogni ~10 ms, vengono distribuiti a cavallo dell istante giusto invece di mandare PEAK subito e MG/EG dopo (~20 ms di ritardo). Il live loop non cambia.

## m176
- Passando da FREE ad ARP (o viceversa) il jack tolto non tiene piu i tasti per i 5 s di attesa: prima ARP sembrava muto e i tasti pilotavano ancora FREE.

## m177
- Attesa dopo lo stacco di un jack ridotta da 5 a 2 secondi (live loop resta a 5).

## m178
- ARP e FREE si sovrappongono: nulla si spegne togliendo/mettendo jack (solo dopo 2 s senza cavo). ARP inserito dopo FREE (senza FOLLOW) prende i tasti, il giro di FREE continua; tolto ARP i tasti tornano a FREE.
- Cambio modo (ARP dentro/fuori) non taglia piu il suono di FREE.
- Tolto lo spegnimento immediato di m176.

## m179
- Attesa dopo lo stacco di un jack: 3 secondi per tutti (live loop compreso).
- Pagina FREE: inserire un altro jack (esclusi effetti, ARP, FOLLOW, HOLD) = si esce; FREE continua a suonare ma tasti, Shift e spie non sono piu suoi. Staccare e riattaccare il jack FREE entro 3 s = si rientra.

## m180
- FREE registra accordi: note diverse nello stesso ottavo restano tutte e suonano insieme (prima restava solo l ultima). Il legato taglia le note al gruppo successivo.
- ARP inserito dopo FREE non ruba i tasti mentre FREE conta o registra.
- Con ARP + SPLIT un tocco di Shift non spegne piu la batteria del live loop (lo Shift e dello split).

## m181
- Tolto il mute della batteria con Shift (il mute resta sui tasti della pagina drums, con PORTAMENTO).

## m182
- LIVE LOOP inserito dopo ARP o SPLIT: si entra nel loop, i tasti suonano un suono normale; ARP/SPLIT restano inseriti ma non comandano i tasti finche non li riattacchi.

## m183
- Dentro la pagina DRUMS (live loop + 606/808/909) ATTACK, DECAY, SUSTAIN, RELEASE e CUTOFF (senza Shift) regolano solo la batteria, il synth non cambia. Con Shift restano del VCO1. Tolti i jack DRUMS tornano al synth.

## m184
- Tempo master: il giro del live loop segue la manopola TEMPO (o l'host) in diretta; ARP, ARP+SPLIT, SEQ, FREE e il clock MIDI vanno sul suo tempo e sulla sua fase. DLY TIME resta manuale.
- ARP/SPLIT in HOLD continuano a suonare sotto live loop e SEQ; i tasti suonano il suono normale (il basso a mano resta).
- SEQ e FREE possono girare insieme: comanda (tasti, Shift, ESP) l'ultimo inserito; riattaccando il jack si rientra.
- HOME (il jack che era EMPTY, ora etichettato HOME): inserito riporta tasti, Shift, VALUE e manopole su ARP/SPLIT; le altre pagine restano in sottofondo; tolto non fa nulla.

## m185
- HOME ora e' la pagina libera: tutte le pagine (ARP, SPLIT, SEQ, FREE, live loop e drums) restano in sottofondo e i tasti suonano il synth senza arpeggi. Per cambiare le note di ARP/SPLIT: stacca e riattacca il loro jack entro 3 s.

## m186
- Sync con Ableton (VST3, Arp Sync = Host): il giro del live loop nasce sulla griglia dell'host (ottavo piu' vicino alla prima nota), resta in fase, tace con Stop e riparte con Play anche da un'altra posizione, segue i cambi di tempo; SEQ tace con Stop e riparte con Play in fase; ARP resta suonabile con Ableton fermo (tempo manopola TEMPO).
- Tutti i parametri del suono sono parametri dell'host, quindi automatizzabili da Ableton. Stato dei jack e VALUE non lo sono.

## m187 — Preset completo
- Il preset (salvato con nome, richiamabile da lista o Program Change) ora contiene anche: giro del live loop con tutti gli strati, drum kit, freeze del riverbero e del delay (REV/DLY FREEZE).
- Al richiamo tutto torna esattamente com'era ma resta FERMO e muto: uno Shift breve (sotto mezzo secondo) fa ripartire tutto insieme dall'inizio del giro. Quel Shift non fa altro.
- I preset vecchi (senza questi dati) si richiamano come prima.
- Nota: il gesto Shift + tasto per salvare/richiamare i preset non e' collegato nel codice (i test PRESET erano gia' tra i 32 falliti): i preset si usano da lista/Program Change.

## m188 — Cambio preset a tempo dal Korg
- Shift tenuto + manopola PORTAMENTO = sceglie il preset (posizione della manopola sulla lista in ordine alfabetico). Rilasciando Shift il preset e' "in arrivo": scatta alla fine del giro del live loop (alla battuta di Ableton se in sync, subito se non gira nulla) e parte da solo, in fase. La manopola da sola resta portamento.
- Spia TRIG: numero del preset (1 = primo della lista): decine = lampi lunghi, unita' = lampi corti (11 = 1 lungo + 1 corto). Parte dopo mezzo secondo fermo sulla scelta e a ogni richiamo.
- Schermo: schema dei jack con i nomi del Korg: rosso = inserito nel preset e non ancora inserito, verde = inserito, grigio = non usato. Appare mentre scegli, mentre aspetta la fine del giro e 10 s dopo un richiamo.
- Salvataggio: dalla schermata (SAVE / SAVE AS). Consiglio nomi che iniziano con il numero (01 ..., 02 ...) cosi l'ordine non cambia.

## m189 — Pagine: chi comanda
- SEQ inserito, poi LIVE LOOP (anche con DRUMS 606/808/909): Shift e tasti sono del LIVE LOOP (Shift arma, la batteria si registra). SEQ continua a girare in sottofondo. Prima Shift restava di SEQ e il loop non si armava.
- Ultimo jack inserito tra ARP/SPLIT, SEQ, FREE, LIVE LOOP = pagina che comanda (tasti, Shift, VALUE, ESP). Le altre restano in sottofondo, nulla si interrompe.
- Jack della pagina attiva staccato oltre 3 s: il comando torna all'ultima pagina ancora inserita (LIVE LOOP e FREE senza nuovo strato). Combinazioni invariate (SEQ con ARP/SPLIT, FOLLOW, ARP dopo FREE).
- Test: tabella OWNERS (tutte le coppie ordinate) + 7 test PAGINE; suite 32 FAIL baseline. Stack del test aumentato in CMakeLists (Windows).
- Da fare: congelare la configurazione per pagina (ARP/SPLIT/HOLD, poi SEQ/FREE, LIVE LOOP, manopole/VALUE). Altri jack (RING, DRIVE...) fanno ancora uscire da LIVE LOOP/FREE: da decidere.

## m190 — Spie e Shift per pagina
- SEQ poi LIVE LOOP: anche le spie del Korg (metronomo MG/EG/PEAK) sono del loop; prima restavano quelle di SEQ.
- LIVE LOOP con DRUMS, Shift tenuto: si ragiona per pagine. Pagina DRUMS (ultimo jack DRUMS inserito, tasti sui colpi): Shift 2 s toglie l'ultimo strato di batteria, Shift 4 s cancella solo la batteria; il synth resta. Pagina synth (tasti sul synth, dopo stacco/riattacco di LIVE LOOP): Shift 2 s / 4 s tocca solo il synth; la batteria resta. Se non resta nulla il loop torna vuoto.

## SPECIFICA PAGINE (decisa il 7 dic 2026, da realizzare a passi)
- Pagine autonome: ARP, SPLIT, SEQ, FREE, LIVE LOOP, DRUMS (606/808/909, pagina del LIVE LOOP), FOLLOW. HOME = nessuna pagina (tasti sul synth normale).
- Pagina attiva = ultima in cui e' stato inserito un jack (nuovo, oppure staccato e riattaccato altrove). Comanda tasti, Shift, VALUE, ESP, manopole con tutte le sue funzioni.
- Le altre pagine restano com'erano e continuano a suonare. Si spegne solo cio' il cui jack resta staccato piu' di 3 s.
- EFFETTI: ogni pagina ha i suoi effetti, indipendenti (arpeggio, sequencer, free, live loop). Si cambiano solo dentro la pagina. Un effetto agisce solo sui suoni di quella pagina.
- DRUMS: riverbero e delay NON globali, solo per singolo colpo mentre si registra. DRIVE e SAT (saturazione) possono essere globali sulla batteria.
- Jack che non sono di pagina (RING, DRIVE, ecc.) non cambiano pagina: l'uscita da una pagina e' solo un altro jack di pagina o HOME. (Ipotesi mia da confermare.)
- Piano a passi: 1) pagina attiva unica + test coppie; 2) catena effetti per pagina nel motore (bus separati); 3) configurazione congelata per pagina (ARP/SPLIT/HOLD, SEQ, FREE, LIVE LOOP, DRUMS, FOLLOW); 4) manopole/VALUE per pagina con aggancio.

- SPLIT (priorita'): funziona SOLO nelle pagine ARP e SEQ (appartiene a quella inserita per ultima). Il basso a mano resta senza effetti, il sub solo distorsione. Altre pagine (FREE, LIVE LOOP) possibili in futuro, non ora.

## m191 — Effetti per pagina (prima parte del refactor a pagine)
- Ogni pagina (normale/HOME, ARP, SEQ, FREE, LIVE LOOP) ha la sua catena di effetti: saturatore, DRIVE, delay, DLY FREEZE, REV, REV FREEZE, WIDER, EFX D/W, phaser, flanger. Un effetto inserito in una pagina vale solo per quella pagina (il jack appartiene alla pagina attiva quando lo inserisci); passando a un'altra pagina quello della pagina di prima resta e continua a suonare, e nella nuova ne metti altri.
- I suoni vanno nella catena della pagina da cui nascono (arpeggio, sequenza, FREE, giro del live loop; i tasti dal vivo = pagina che comanda).
- EFX D/W vale solo per gli effetti della sua pagina e non tocca le DRUMS.
- Il basso a mano dello split e il sub non prendono MAI delay ne' riverbero: solo saturazione e distorsione.
- FREE ora ha il suo tag note (prima condivideva quello di SEQ).
- (Le voci "non ancora fatto" di m191 sono chiuse in m192.)
- Test: EFFETTI PER PAGINA (5 controlli); suite 32 FAIL baseline invariati.

## m192 — Pagine: DRUMS, preset, HOLD/OCT, VALUE
- DRUMS: DRIVE e SAT inseriti nella pagina LIVE LOOP sono GLOBALI su tutta la batteria (si sentono finche' il jack e' inserito; tolto il jack, oltre 3 s, la batteria torna secca). Il SAT non si azzera piu' alla chiusura di una registrazione. Riverbero e delay restano solo per colpo (registrati col colpo).
- Preset: salvano a quale pagina appartiene ogni jack (effetti, HOLD, OCT, SPLIT) e i freeze di riverbero e delay di TUTTE le pagine, non piu' solo della pagina normale. Preset vecchi: tutto nella pagina normale come prima.
- HOLD: appartiene alla pagina in cui lo inserisci. In ARP tiene l'arpeggio; in SEQ tiene il sequencer in modalita' arpeggio; in HOME/FREE/LIVE LOOP tiene solo le note di quella pagina e NON tiene l'arpeggio di un'altra pagina.
- OCT (trasposizione): vale solo nella pagina in cui e' stata inserita.
- SPLIT (jack): lo stato di appartenenza viene registrato come per gli altri jack, ma lo split resta quello di ARP (basso a mano + arpeggio) e quello di SEQ (pattern split). Non e' stato inventato uno split per altre pagine.
- VALUE comanda l'ultimo jack con valore inserito NELLA PAGINA che comanda. Cambiando pagina o riattaccando un jack che ha gia' un valore, la manopola non fa salti: riprende il valore passandoci sopra (o attraversandolo).
- Limite noto: i jack che non sono di pagina (RING, DRIVE...) fanno ancora uscire da LIVE LOOP/FREE come prima (ipotesi da confermare). Lo Shift+tasto per i preset non e' collegato (come in m191).
- Test nuovi: SAT batteria globale, PRESET PAGINE, HOLD PER PAGINA, VALUE PER PAGINA, aggancio del cavo rientrato; suite 32 FAIL baseline invariati.

## m193 — Pagine = synth autonomi, delay a tempo
- Ogni pagina (HOME, ARP/SPLIT, SEQ, FREE, LIVE LOOP) ha il suo set di controlli: forme d'onda e scale, mixer, pitch, tune, GROWL, portamento, filtri HPF/LPF e risonanze (anche VCO1), inviluppi EG1/EG2, MG, modulazioni, volume, attacco VCO2, phaser, KICK PUNCH. Le voci di una pagina suonano sempre coi controlli della propria pagina; muovere un controllo in una pagina non cambia le altre.
- Prima entrata in una pagina: parte con i valori correnti, poi e' indipendente. Rientrando tornano i suoi valori. Le manopole fisiche si riagganciano passando sul valore (nessun salto), anche il volume.
- I jack che cambiano il suono (RING, UNISON, DETUNE, KICK LFO, WHITE, SUB, LPF MOD) valgono solo per la pagina in cui sono stati inseriti. ESP, tempo e effetti dei jack invariati. Le drums usano i controlli della pagina LIVE LOOP.
- Il preset salva i controlli di tutte le pagine (i vecchi si richiamano come prima).
- ARP dopo SEQ e LIVE LOOP: ora arpeggia (SEQ e loop in sottofondo).
- SEQ agganciato al giro del LIVE LOOP: lo step 0 e' l'inizio del giro.
- DELAY A TEMPO: la ripetizione e' un quarto del tempo generale (ESP 5 / Ableton); DLY TIME sceglie la divisione: 1/16, 1/8, 1/4 (a riposo), 1/2, 1 battuta. Le spie BPM non lampeggiano piu' per il DLY TIME.
- HOLD in HOME tiene la nota suonata, non arpeggia.
- Non verificato sul Korg; un controllo nuovo non e' per pagina finche' non e' nell'elenco (initPageParams).

## m194-m199 — ARP, batterie autonome, effetti, FOLLOW tolto
- m194: ARP inserito dopo SEQ comanda i tasti e arpeggia.
- m195-m196: le batterie (TR606, TR808, TR909, SAMPLER) sono autonome e fanno da pagina LIVE LOOP da sole. Shift agisce alla pressione. Kit SAMPLER. Ogni colpo registrato suona col suo kit. Pad MIDI: 12 tasti = jack virtuali (solo inserimento, mai stacco; i tasti spenti lasciano tutto ai jack veri).
- m197: gli effetti valgono in tutte le pagine finche' il jack e' inserito. Una pagina nuova parte dal suono di HOME. Manopola HPF anche sulle batterie (passa-alto). Effetti per suono di batteria regolabili dopo la registrazione. Un suono senza effetti suoi non eredita quelli del tasto scelto prima.
- m198: con ARP/SPLIT in HOLD, inserire SEQ non azzera piu' basso e arpeggio.
- m199: tolto FOLLOW. L'arpeggio in HOLD torna alle note dei tasti tenuti.

## m200-m202 — Pagina BASSO (jack RING)
- RING non e' piu' un ring modulator: e' la pagina BASSO (pagina 5, due oscillatori, suo suono, tag voce 204). Basso a tempo con l'arpeggio, HOLD, disegni di note e ritmo, gate. Il sub segue il basso.
- Inserito da zero parte continuo, nota fissa, ritmo pieno; riattaccato entro 5 s non cambia niente.
- ETICHETTE DELLE ESP nella pagina BASSO (RING): ESP 1 = NOTE, ESP 2 = RITMO, ESP 3 = DIV, ESP 4 = GATE, ESP 5 = TEMPO.
- ESP 1 NOTE (9 disegni): FISSO, OTTAVA, OTTAVA SOTTO, QUINTA, QUINTA-OTTAVA, 303, MINORE (0,3,7,12), TECHNO (0,0,3,0), MORODER (I Feel Love, corretto in m207: C C G Bb = fondamentale, fondamentale, quinta sotto, settima minore sotto; si trasporta col tasto).
- ESP 2 RITMO (8 ritmi): PIENO, CONTRATTEMPO, SINCOPE, QUARTI, GALOPPO, ROLLING, OFFBEAT 16, RADO.
- ESP 3 DIV: continuo, 1/4, 1/8, 1/16. A 1/8 si prendono i sedicesimi pari, a 1/4 quelli 0, 4, 8, 12 (CONTRATTEMPO e OFFBEAT 16 tacciono a 1/4; OFFBEAT 16 anche a 1/8).
- ESP 4 GATE: lunghezza della nota. ESP 5 TEMPO come sempre.

## m203 — Attesa dopo lo stacco: 5 secondi
- Dopo lo stacco di un jack la funzione dura ancora 5 secondi (prima 3) per TUTTE le funzioni. Riattaccato entro 5 s non cambia niente; oltre, e' una funzione nuova. (REV FREEZE e DLY FREEZE: sfumano subito in 15 s, senza i 5 s.)

## m204 — Fade out di 10 secondi
- Fine di BASSO, ARPEGGIO, SEQ, FREE e LIVE LOOP: le note che suonano sfumano in 10 secondi invece di tagliarsi di netto. HOME e i tasti normali non si toccano. Passati i 5 s di attesa la funzione e' finita; la coda sfuma per conto suo e una nuova funzione e' un'altra cosa.

## m205 — MIXER in HOME
- In HOME le ESP sono i volumi delle pagine. ETICHETTE: ESP 1 = ARP (ARP/SPLIT), ESP 2 = SEQ+FREE, ESP 3 = LOOP (LIVE LOOP), ESP 4 = BASSO (RING e anche il basso dello SPLIT, sub compreso), ESP 5 = DRUMS (batterie).
- Il PORTAMENTO in HOME e' il TEMPO (etichetta: "HOME = TEMPO"). Fuori da HOME ESP 5 resta il tempo.
- Le manopole agiscono solo dopo l'aggancio: portale sul valore attuale (all'avvio i volumi sono a fondo, 1) e solo allora cambiano. All'aggancio un lampo di spia.
- Compromessi: in HOME non regoli piu' l'arpeggio con le ESP (restano nella pagina ARP) ne' il portamento. I volumi del mixer non vengono salvati nei preset. Volume = valore al quadrato.
- Shift + PORTAMENTO sceglie ancora il preset anche in HOME (vedi m188).

## m206 — Workflow: il SEQ va per primo
- La prima funzione attivata da zero decide. SEQ per primo: si prosegue con ARP, SPLIT, BASSO (RING), FREE, LIVE LOOP e batterie. ARP, SPLIT, FREE, LIVE LOOP o BASSO per primi: il jack SEQ e' BLOCCATO, non parte, e tutte le spie fanno 5 lampeggi. Il suono che gia' va non si ferma e la pagina non cambia: e' solo un avviso.
- Batterie, HOLD ed effetti non decidono il workflow (con le sole batterie il SEQ parte).
- Si azzera staccando tutti i jack e aspettando i 5 s di attesa. Dopo un blocco il cavo SEQ gia' inserito va staccato e riattaccato.
- SEQ staccato e riattaccato entro 5 s non e' bloccato (se si era partiti dal SEQ).

## Limite del Korg: i jack arrivano a scatti di ~315 ms (misurato il 9 dic 2026)
- Il controller MS-20ic controlla i jack circa ogni 315 ms (3 volte al secondo) e manda solo i cambi che trova (MIDI-OX: tutti gli intervalli fra messaggi sono multipli di circa 315 ms). Stacca e riattacca piu' veloce di cosi' puo' non essere visto, e ogni evento puo' arrivare con fino a 315 ms di ritardo.
- Regola pratica: tieni il jack staccato almeno 0,35 s. I tasti del pad MIDI (jack virtuali) sono istantanei ma fanno solo inserimento.
- Non e' modificabile dal programma. Il progetto Twenty Engine non ha una soluzione.

## Aperti / non fatti
- Impostazioni di BASSO e MIXER non salvate nei preset. Non verificato sul Korg reale (volumi ARP, SEQ+FREE, LIVE LOOP e DRUMS del mixer non misurati sull'audio). Spie SEQ/FREE in ritardo, manopole a scatti VCO1/VCO2. SYNTHWAVE non aggiunto. 3 test SPLIT in baseline FAIL (32 FAIL totali invariati).

## m207 — Le DRUMS partono secche
- Entrando in DRUMS (TR606, TR808, TR909, SAMPLER) la batteria e' SECCA: gli effetti dei jack inseriti in altre pagine (HOME, ARP, SEQ, FREE, BASSO) non arrivano alla batteria. Gli effetti (REV, DLY, SAT, DRIVE, WIDER...) arrivano alla batteria solo se il jack e' inserito mentre sei dentro DRUMS. Per darli alla batteria togli il jack e rimettilo dentro DRUMS.
- Il suono del LIVE LOOP (synth) non cambia: gli effetti restano come prima.
- Test: DRUMS SECCHE (4 scenari) e basso tenuto con ARP in HOLD; il vecchio test "SAT fuori dal live loop vale sulla batteria" e' stato rovesciato.
- BASSO con ARP in HOLD: con ARP e HOLD inseriti, poi RING, un tasto premuto e lasciato tiene il basso (l'HOLD gia' c'e'); ESP 1-4 cambiano lo stile dal vivo (anche MORODER).
- MORODER corretto: la sequenza giusta (dal log del Korg) e' fondamentale, fondamentale, quinta sotto, settima minore sotto (C C G Bb), prima era ottava alta + quinta.
- BASSO: appena inserito RING suona continuo; la prima variazione (ESP 1 o ESP 2 che cambia disegno) lo porta in ottavi (1/8). ESP 3 (DIV) resta libero di rimetterlo continuo o a 1/4, 1/16.
- BASSO autonomo negli effetti: gli effetti (REV, DLY, WIDER, SAT, DRIVE...) dati in un'altra pagina (ARP, HOME, SEQ, FREE, LIVE LOOP) NON arrivano al basso; quelli dati dentro BASSO (dopo RING) arrivano solo al basso e NON all'arpeggio ne' alle altre pagine. Per darli al basso togli il jack e rimettilo dentro BASSO.
- BASSO: se con ESP 2 scegli un ritmo che alla divisione attuale tacerebbe (OFFBEAT 16, 7a posizione, a 1/8 o 1/4), la divisione passa da sola a 1/16 e il basso non resta muto. OFFBEAT 16 = solo il levare dei sedicesimi.
- ARP: nuovo tipo MORODER, ultima posizione di ESP 1 in ARP (dopo As Played): sulla nota piu' bassa tenuta suona C C G Bb (fondamentale, fondamentale, quinta sotto, settima minore sotto), a ogni passo dell'arpeggio.
- BASSO MORODER: il disegno parte dal primo Do a ogni tasto nuovo (il tasto suonato e' il primo Do, poi Do, Sol, Si bemolle e riparte). Prima partiva a meta' giro.
- Test: il test su ESP 1 in HOME era sbagliato dall'm205 (in HOME le ESP sono il mixer): ora usa il jack ARP. Sincronia ARP libero / basso misurata: gli eventi partono sullo stesso campione.

## m208 — DRUMS: una sola pagina, il kit si sceglie con ESP 1
- Le tre batterie 606, 808 e 909 diventano UNA pagina DRUMS: si entra solo col jack WHEEL (prima "DRUMS 909"). I jack HPF MG (ex DRUMS 606) e LPF MG (ex DRUMS 808) sono liberi: non accendono niente e, come ogni altro jack (anche vuoto), fanno uscire dal live loop. Sparisce la regola 909 > 808 > 606.
- Dentro DRUMS ESP 1 sfoglia i kit in 5 zone, nell'ordine 808, 909, 606, CR78, SAMPLER; un lampo sulla spia TRIG a ogni cambio. ESP 2, 3 e 4 non fanno niente. All'avvio il kit e' il 909; poi resta l'ultimo scelto. Ogni colpo registrato continua a ricordare il suo kit.
- Pad MIDI: i tasti TR606, TR808, TR909 e SAMPLER inseriscono il jack DRUMS e scelgono quel kit; appena giri ESP 1 torna a comandare lei.
- CR78: kit nuovo, sintetizzato (approssimazione della Roland CR-78): cassa tonda e morbida senza click, rullante a rumore sabbioso con un tono, conga bassa (tasto LT) e bongo alto (HT) al posto dei tom, charleston chiuso e aperto e piatto metallici e sottili, claves al posto del clap. Come gli altri kit, se carichi campioni sul kit CR78 (pagina DRUMS dell'editor, quinto pulsante) suonano quelli.
- Numerazione interna dei kit (non cambia per i preset vecchi): 0 = 606, 1 = 808, 2 = 909, 3 = SAMPLER, 4 = CR78.
- Preset vecchi con i jack DRUMS 606 o 808: al richiamo quelle funzioni restano spente (non hanno piu' la presa).
- Test: nuovi DRUMS m208 (jack liberi, kit con ESP 1, pad) e CR78 (8 suoni); i vecchi test delle batterie usano ora il jack DRUMS (presa 12).

## m209 — HOME = regia (mixer, scene, tasti)
- HOME non crea piu' il suono: e' la regia. Il suono si crea nelle pagine (ARP, SEQ, FREE, LIVE LOOP, BASSO, DRUMS).
- MIXER a 7 canali sulla fila in basso del Korg, una manopola per canale (con aggancio: la manopola agisce solo quando passa sul valore attuale, un lampo sulla spia la conferma): PORTAMENTO = ARP, MASTER TUNE = SEQ, FM EG1/EXT = FREE, HPF EG2/EXT = LOOP, LPF EG2/EXT = BASSO, MG FREQUENCY = SUB, EG1 RELEASE = DRUMS. Il volume e' il quadrato del valore.
- ESP 1-4 in HOME: libere, ancora senza funzione (riservate alla batteria divisa). ESP 5 = tempo, come prima. EG2 RELEASE: libera (riservata al filtro DJ).
- SCENE: in HOME la manopola LPF CUTOFF sceglie la scena 1-10 (zone centrate sui numeri stampati). Girarla non cambia nulla: lo Shift breve conferma e la scena parte a fine giro. Le scene sono i preset in ordine alfabetico: nomi tipo "01 intro", "02 strofa"...
- TASTI in HOME (non suonano il synth; il pad MIDI non cambia): C3..A3 (note 48-57) = salto alla scena 1-10 a fine giro, senza Shift. C4..F#4 (note 60-66) = mute/smute dei 7 canali, nello stesso ordine del mixer (ARP, SEQ, FREE, LOOP, BASSO, SUB, DRUMS).
- SHIFT in HOME e' solo della regia: non arma il live loop ne' tocca SEQ e FREE.
- La SCENA salva e richiama anche mixer, mute e impostazioni del basso (disegno, ritmo, divisione, gate), oltre a giro, kit, jack e suoni delle pagine.
- Test: nuovi MIXER, SCENE HOME, SCENA, TASTI HOME; 32 FAIL storici invariati.

## m210 — SIDECHAIN in HOME
- ESP 1 (SIGNAL LEVEL) in HOME = soglia del sidechain: tutta a sinistra = soglia -60 dB (scatta sempre), tutta a destra = 0 dB = spento. All'avvio e' spento (soglia a destra) finche' non muovi la manopola. Non e' salvata nella scena.
- Sorgente: i campioni della batteria (qualsiasi kit, soprattutto SAMPLER) il cui nome file contiene "kick" (maiuscole o minuscole, es. "Kick_01.wav"). Le casse sintetizzate dei kit non contano.
- Cosa si abbassa: tutto il synth (pagine ARP, SEQ, FREE, LIVE LOOP, BASSO, SUB). La batteria no.
- Curva: attacco 0 ms (scende subito), rilascio 100 ms, rapporto 10:1. Il segnale kick e' preso prima del fader DRUMS del mixer: con DRUMS a zero (o in mute) il sidechain lavora lo stesso.
- Fuori da HOME ESP 1 resta quella della pagina (tipo arpeggio, variazione SEQ, note BASSO, kit DRUMS): il sidechain resta attivo con l'ultima soglia.
- Test: nuovo blocco SIDECHAIN (kick abbassa, snare no, soglia a destra spenta, ritorno a volume pieno); 32 FAIL storici invariati.

## m211-m212
- SUB: segue SOLO il basso (basso dello SPLIT, ovunque sia, e pagina BASSO). Mai l'oscillatore che fa l'arpeggio, ne' le altre pagine (SEQ, FREE, LIVE LOOP, tasti di HOME).
- DRUMS: ATTACK, DECAY, SUSTAIN, RELEASE, CUTOFF e HPF agiscono solo sul suono dell'ultimo tasto premuto (anche sui suoi colpi gia' nel giro). Prima di premere un tasto agiscono su tutta la batteria. Non salvati nei preset.
- DRUMS: gli effetti inseriti dentro DRUMS (jack inseriti mentre sei in DRUMS) valgono solo per la batteria, non per le altre pagine. Riverbero, delay e wider restano per singolo tasto; DRIVE e SAT su tutta la batteria.
- HOME: la manopola VOLUME e' il volume MASTER di tutto (pagine, basso, sub, batteria): valore al quadrato, tutta a destra = livello pieno, non cambia il volume delle singole pagine. Fuori da HOME VOLUME e' il volume della pagina, come prima.
- HOME: le manopole del suono NON FANNO PIU' NIENTE (VCO1/VCO2 wave, pw, scale, pitch, FM MG, livelli VCO, HPF cutoff/peak/MG, LPF peak/MG, MG wave, EG1 delay/attack, EG2 attack/decay/sustain/release). In HOME restano solo: MIXER (7 manopole), LPF CUTOFF = scena, VOLUME = master, EG2 HOLD = VALUE, ESP 1 = sidechain, ESP 5 = tempo, mod wheel. Nelle pagine le manopole lavorano come sempre.
- VCO1/VCO2 LEVEL: CC 0-3 (fondo corsa del potenziometro) = livello zero, silenzio vero.
- LIVE LOOP + BASSO (RING): inserito RING dopo il live loop, Shift arma e chiude comunque il giro e i tasti del basso si registrano (nel loop suonano col suono del loop, non come basso).
- SCENE in HOME: manopola LPF CUTOFF ferma per 1 s = la scena parte da sola (Shift breve conferma subito come prima).
- Scheda PATCHES (a fianco di SPIE E BIP): i cavi del preset in uso sempre visibili (verde = inserito, rosso = da inserire, grigio = non nel preset).

## m213
- PAGINA NUOVA: la prima volta che entri in una pagina (BASSO, DRUMS, ARP...) il suono parte INIT, non con la copia di quello della pagina precedente. Una pagina che arriva da un preset ha il suo suono salvato.
- LIVE LOOP: Shift durante la registrazione di uno strato lo chiude subito (bastano 4 colpi di cassa); il giro continua.
- BASSO REGISTRATO: in pagina basso (RING) Shift registra il basso come lo suona la pagina (tasti e disegno delle ESP 1-4, con le variazioni). Al giro dopo suona col suono del basso, insieme al live loop. Segue il volume del basso nel mixer di HOME.
- Stacco del jack BASSO (oltre l'attesa di 5 s): anche il basso registrato esce dal loop e sfuma in 10 s, come la batteria quando togli DRUMS. Il live loop sotto resta. Riattaccato entro 5 s non cambia niente.
- Le scene salvate prima della m213 con pagine mai visitate partono da init, non dal suono di HOME.

## m214-m215 — Pagina SERUM (jack LPF-MG, ex DRUMS 808); m215 = manopole del Korg come CC verso Serum
- Il jack LPF-MG apre la stessa pagina del BASSO (RING): tasti, ESP 1-4 (note, ritmo, divisione, gate), HOLD, tempo e registrazione nel LIVE LOOP con Shift sono identici.
- Differenza: il basso NON suona in PolyCarbon (muto). Le note, anche quelle del loop al giro dopo, vanno al MIDI OUT nella nuova riga "SERUM PAGE" (porta e canale scelti nel pannello MIDI OUT, spenta finche' non la accendi).
- In Ableton: traccia MIDI con Serum che riceve da quella porta (virtuale) e da quel canale. Gli effetti si danno con un rack sulla traccia Serum.
- Aprire RING dopo SERUM (o viceversa) riporta il basso alla presa scelta per ultima e ferma le note in corso. Staccato il jack (oltre l'attesa di 5 s) le note sono gia' spente sul MIDI.
- Nella scheda PATCHES RING e LPF-MG si accendono insieme (stessa pagina).
- Manopole: nella pagina SERUM le manopole del Korg (30, escluse le ESP 1-4) mandano un CC alla riga SERUM PAGE (numeri 50-85, tabella in Mascherina/SERUM_MAPPA_CC.png e Source/SerumMap.h). In Ableton si associano una volta al parametro di Serum 2 con il tasto MIDI. Mappa scelta per vicinanza di funzione (EG2 = ENV 1 volume, EG1 = ENV 2, MG = LFO 1, VCO1 = OSC A, VCO2 = OSC B).
- NON fatto (ancora): sfoglia preset con l'encoder del pad, jack effetti verso macro del rack, set modello Ableton.
- Test: nuovo blocco SERUM (pagina aperta, note senza audio, ritorno a RING); 32 FAIL storici invariati.

## m216
- LIVE LOOP + BASSO: corretto un difetto nel giro registrato. Quando uno spegnimento e un'accensione della STESSA nota cadevano nello stesso istante (nel basso succede quando un tasto lasciato fa tornare la nota di prima, es. 48 -> 52 -> 48), lo spegnimento arrivava dopo e uccideva la nota appena ripartita: restavano solo le pressioni singole. Ora allo stesso istante il rilascio viene prima dell'attacco.
- BASSO, ESP 1: la PRIMA posizione e' LIBERO. Ogni tasto e' una nota sua, polifonica (puoi fare accordi), che dura quanto lo tieni: niente note continue e niente disegno. Con HOLD le note restano fino al tasto dopo. Registrazione in LIVE LOOP: ogni nota con la sua durata.
- ESP 1 dalla seconda posizione: i disegni di prima (FISSO, OTTAVA SOTTO ... MORODER), con tasto sempre attivo e divisione/ritmo/gate delle ESP 2-4. I disegni scorrono di UNA posizione rispetto a prima (la 0 e' LIBERO). Il basso parte in LIBERO anche con i preset vecchi: un preset salvato con un disegno ora ne ha uno spostato di una posizione.
- Passando da LIBERO a un disegno le note libere finiscono e il disegno parte dal tasto tenuto; passando a LIBERO il basso tace (si ripremono i tasti).
- SEQ e FREE (il sequencer col click, adesivo ARP FREE): con la sequenza che GIRA, ogni gesto di Shift che la fermerebbe o la sostituirebbe e' VIETATO: tocco (stop) e Shift tenuto 1 s (nuova registrazione). Non succede niente e tutte le spie fanno 5 lampeggi; il suono va avanti. La sequenza si ferma solo togliendo il jack per piu' di 5 secondi. Si puo' sempre uscire e rientrare nella pagina per cambiare filtri, ESP e manopole, e i tasti continuano a trasporre.
- NON fatto (ancora): basso, drums e SERUM legati alla main (LIVE LOOP / SEQ / FREE) e muti senza main; basso che registra dentro SEQ e FREE.
- Test: nuovi blocchi AUTONOMIA (loop e basso), basso LIBERO, FREE vietato; i test di FREE "un tocco ferma" e "Shift tenuto = nuova registrazione" ora controllano il divieto; i test del basso a disegno impostano ESP 1 su FISSO; 32 FAIL storici invariati.

## m217
- BASSO e SERUM da soli non fanno niente: i tasti della pagina basso suonano solo se e' inserita una MAIN che registra: LIVE LOOP, SEQ o FREE (ARP, SPLIT, HOLD, effetti e drums non contano come main). Senza main i tasti sono muti, niente nota e niente MIDI verso Serum.
- Si puo' inserire il basso prima della main: suona appena la main e' inserita. Se la main viene tolta (oltre l'attesa di 5 s) il basso finisce con la sfumatura di 10 s.
- La batteria (DRUMS) era gia' del LIVE LOOP: non cambia niente.
- Il basso resta sul tempo della main (giro del loop, SEQ, FREE) come prima. NON ancora: il basso registrato dentro SEQ e FREE (oggi si registra solo nel LIVE LOOP).
- Test: nuovo blocco MAIN (nessuna main = silenzio, con LIVE LOOP, SEQ o FREE suona). I test del motore non richiedono la main (impostazione di prova), 32 FAIL storici invariati. Nota: per questo il test "basso + ARP" resta in prova ma sul Korg reale con solo ARP il basso tace.

## m218
- BASS (presa 8) e SERUM (presa 10) sono due jack distinti della stessa pagina: ogni nota registrata nel LIVE LOOP ricorda se e' BASS o SERUM. Il giro registrato con SERUM continua ad andare a Serum (solo MIDI, voce muta) anche se inserisci BASS dopo; il giro del BASS resta nel suono di PolyCarbon. Dal vivo i tasti seguono l'ultimo jack inserito. Staccando un jack oltre i 5 s escono dal giro solo le sue note.
- Nota di prova: tenere un tasto del basso e armare con Shift: appena premi il primo tasto della registrazione la nota di prova si ferma, non riparte quando rilasci un altro tasto e non finisce nel giro.
- VIETATO PERDERE UN SUONO: qualsiasi gesto che farebbe sparire un suono che gira (tranne un jack staccato oltre 5 s) non viene eseguito e fa 5 lampeggi veloci (0,04 s) di tutte le spie. Oggi: Shift tenuto 2 s (toglieva l'ultimo strato) e 4 s (cancellava il giro) nel LIVE LOOP; SEQ e FREE (m216). Per cancellare il loop si stacca il jack per piu' di 5 s.
- HOLD che tiene un arpeggio: riattaccarlo da un'altra pagina non gli cambia padrone (prima l'arpeggio si fermava).
- BOTH (presa 16) e' un modificatore: non fa uscire dal LIVE LOOP ne' da FREE, funziona in ogni pagina (tranne HOME, dove le manopole sono il mixer). Staccato (oltre 5 s) i valori restano e la manopola da sola muove il VCO2, con Shift il VCO1.
- Test: STRESS (azioni a caso: jack, tasti, Shift, manopole, attese; nessun suono che gira deve sparire) 200 sequenze x 70 azioni = 0 perdite; BASS+SERUM insieme; BOTH in sette pagine; nota di prova. I 6 test di Shift lungo ora controllano il divieto. Storici: 32 FAIL invariati.

## m219
- SETTE STRUMENTI SERUM: nella pagina SERUM (jack SERUM, presa 10) ESP 1 sceglie lo strumento da 1 a 7 (7 zone). Ad ogni cambio la spia lampeggia da 1 a 7 volte (SERUM 1 = un lampo ... SERUM 7 = sette). Le note in corso finiscono sul vecchio strumento.
- Ogni nota registrata nel LIVE LOOP ricorda il suo strumento e al giro dopo esce sul suo canale, anche se nel frattempo cambi strumento. Staccando il jack SERUM oltre i 5 s escono dal giro le note di tutti e sette.
- Pannello MIDI OUT: righe SERUM 1..7 (una porta loopMIDI sola, canali 1..7 di default; in Ableton sette tracce con "MIDI From" = PolyCarbon Serum e canale 1..7). Il vecchio "SERUM PAGE" e' ora SERUM 1 (canale 1).
- Il basso (jack BASS) non cambia. ESP 1 nella pagina BASS resta il disegno di note.
- Test: nuovo blocco SERUM x7 (ognuno suona solo sul suo canale). Storici: 32 FAIL invariati.

## m220
- Nessuna modifica al programma: solo il test dei passaggi di pagina con BOTH inserito (30 coppie tra LIVE LOOP, ARP, SEQ, FREE, BASS, SERUM: ok). Nota aperta: SEQ inserito sopra un'altra pagina resta in HOME (anche senza BOTH, come prima).

## m221
- Le manopole del Korg nella pagina SERUM (CC 50..87 verso Serum, mappa in SerumMap.h) escono ora sul canale dello strumento scelto con ESP 1 (SERUM 1..7), non piu' sempre su SERUM 1. Stessi numeri CC su tutti i canali.
- Test: nuovo controllo "la manopola esce sul canale dello strumento scelto". Storici: 32 FAIL invariati.

## m222
- Pannello MIDI OUT: la finestra ora e' alta abbastanza per tutte le 12 righe (LIVE NOTES, ARPEGGIO, SEQUENCER, SPLIT BASS, CLOCK, SERUM 1..7). Prima si vedevano solo le prime 8.

## m223
- Pagina SERUM (ultimo jack inserito = SERUM, presa 10): ESP 1 torna come nel BASS: prima posizione = LIBERO, poi i disegni di note; ESP 2 ritmo, ESP 3 divisione, ESP 4 lunghezza della nota.
- La scelta dei 7 strumenti SERUM e' ora sulla manopola MASTER TUNE del Korg (7 zone = SERUM 1..7). Non manda piu' il CC a Serum e non accorda. Ad ogni cambio la spia lampeggia da 1 a 7 volte. Nell'HOME MASTER TUNE resta il canale SEQ del mixer.
- Se vuoi i tasti liberi in SERUM metti ESP 1 sulla prima posizione (LIBERO) e la divisione su continuo (ESP 3): le impostazioni del basso valgono anche per SERUM.
- Test: i 7 strumenti con MASTER TUNE; CC delle manopole sul canale scelto. Storici: 32 FAIL invariati.

## m224
- HOME: la fila di sei manopole sopra il mixer (da sinistra: FM MG/T.EXT, HPF MG/T.EXT, LPF MG/T.EXT, MG WAVE FORM, EG1 ATTACK TIME, EG2 SUSTAIN LEVEL) regola il volume di SERUM 1..6. Ognuna manda il CC 7 sul canale del suo Serum (SERUM 1 = canale 1 ... SERUM 6 = canale 6). SERUM 7 non ha manopola. In HOME queste manopole non facevano gia' niente (m211).
- In Ableton: associare il CC 7 di ogni canale al volume della sua traccia (una volta per traccia, Ctrl+M).
- Test: ogni manopola manda il volume solo al suo canale; il settimo non riceve volumi. Storici: 32 FAIL invariati.

## m225
- Disegni del basso e di SERUM nel loop (ESP 1 disegno, ESP 2 ritmo, ESP 3 divisione): nel giro registrato ogni nota dura come il gate (ESP 4), anche l'ultima. Prima il rilascio del tasto o la chiusura del giro mozzava l'ultima nota (0,09 s invece di 0,15 s) e a ogni giro sembrava un colpo tagliato.
- Test: nuovo controllo 'DISEGNI nel loop' (tutte le note del giro hanno la stessa durata, 3 scenari). Storici: 32 FAIL invariati.
- Nota: la m224 consegnata prima su Drive conteneva ancora i file della m223 per un errore di build: ora ci sono i file giusti della m225 (con anche i volumi di SERUM 1..6 in HOME).

## m226 — SIDECHAIN
- HOME (ESP 1 = soglia, come prima): la cassa abbassa TUTTI i suoni che non sono drums: synth di ogni pagina (ARP, SEQ, FREE, LIVE LOOP, BASSO), sub, basso dello SPLIT. Le drums restano fuori, tutte (anche snare, hi-hat...).
- Sorgente = la cassa sintetizzata (BD) di ogni kit (606, 808, 909, CR-78) + i campioni del SAMPLER col nome che contiene "kick" (maiuscole o minuscole). In HOME la spia fa un lampo a ogni colpo di cassa che fa scattare il sidechain.
- DRUMS: ogni suono ha il suo SIDECHAIN, con la manopola LPF PEAK (RESONANCE) dentro la pagina drums: agisce sul suono dell'ultimo tasto suonato. 0 = niente (le drums restano fuori), a fondo = si abbassa del tutto sotto la cassa (soglia fissa -24 dB, rilascio 100 ms). Vale quando lo suoni, lo registri e lo richiami nel giro (anche in play). La cassa e i suoni senza SIDECHAIN non cambiano. Fuori dalle drums LPF PEAK resta il picco del filtro del synth.
- USCITA KICK per Ableton (Serum e altri strumenti esterni): il VST3 ha una seconda uscita stereo "Kick" (da attivare nel dispositivo su Ableton) che porta solo la cassa, prima di fader ed effetti. In Ableton: Compressor sulle tracce Serum (o sul loro gruppo), Sidechain On, Audio From = PolyCarbon > Kick. Soglia e forza si regolano nel compressore.
- Test: cassa sintetizzata abbassa il synth e lo snare no; suono drums con sidechain al massimo scende a 1/100, a zero non cambia; uscita KICK = cassa; la manopola agisce solo sul suo suono. Storici: 32 FAIL invariati.

## m234 — Shift 2 secondi cancella l'ultima traccia, ovunque, subito
- LIVE LOOP (anche con BASS, SERUM, DRUMS), SEQ e FREE: Shift tenuto 2 secondi cancella l'ultima traccia registrata. Succede ai 2 secondi, mentre Shift e' ancora premuto: non serve alzare il dito, e rilasciando dopo 10 secondi non cambia piu' niente.
- Conferma: tutte le spie fanno 3 lampi lenti e l'ultimo suono tolto non si sente piu' (le note in corso si spengono).
- LIVE LOOP: toglie l'ultimo strato della pagina in cui sei (synth/BASS/SERUM, oppure batteria in DRUMS); tolta l'ultima traccia il giro si svuota. SEQ: cancella la sequenza dello slot attuale e si riparte a registrare. FREE: cancella il giro e torna a riposo.
- Un tocco breve di Shift in SEQ e FREE mentre gira non cambia niente (5 lampi), come prima. Il Shift da 4 secondi non cancella tutto.

## m233 — Shift 2 secondi toglie una traccia
- LIVE LOOP (anche con BASS, SERUM e DRUMS): Shift tenuto 2 secondi (senza muovere manopole) toglie l'ULTIMA traccia registrata, una alla volta; i lampi sono 2. Vale nella pagina in cui sei: nel synth toglie l'ultimo strato di note (anche BASS e SERUM), in DRUMS l'ultimo strato di batteria. Tolta l'ultima traccia il giro si svuota.
- Shift tenuto 4 secondi NON cancella tutto: conta come i 2 secondi (toglie una traccia). Cancellare tutto il giro resta possibile staccando il jack per piu' di 5 secondi.
- SEQ e FREE restano com'erano (Shift non ferma ne' cancella la sequenza che gira, 5 lampi).

## m232 — VOLUME unico
- La manopola VOLUME regola un solo volume per tutte le pagine (ARP, SEQ, FREE, LIVE LOOP/HOME, BASS, SERUM). Prima ogni pagina aveva il suo e passando da una all'altra il volume saltava (soprattutto ARP -> LIVE LOOP). I volumi dei canali nel mixer di HOME restano separati. I preset vecchi si caricano come prima; il volume che contengono vale per tutte le pagine.

## m231 — in SERUM Shift + PORTAMENTO non fa niente
- Nella pagina SERUM Shift + PORTAMENTO non sceglie piu' il preset e non manda niente a Serum.

## m230 — SERUM solo Serum; FM-1 tolta
- Pagina SERUM: le manopole del Korg mappate (30) vanno SOLO a Serum come CC. Prima muovevano anche il suono interno di PolyCarbon (arpeggio, basso, sub). Ora VOLUME in SERUM = Master Volume di Serum e non cambia piu' il volume dell'ARP, del basso e del sub. VALUE in SERUM non fa niente. In SERUM Shift + PORTAMENTO non fa niente (m231).
- Con BOTH inserito, in SERUM le manopole non muovono piu' i due oscillatori interni (vanno a Serum).
- Nuovo test di COERENZA: per ogni pagina (ARP, SEQ, LIVE LOOP, FREE, DRUMS, BASS, SERUM e le combinazioni) controlla cosa muove ogni manopola: in SERUM solo Serum, fuori da SERUM nessun CC va a Serum.
- La FM-1 e' stata tolta da PolyCarbon (niente piu' porta MIDI verso la FM-1, niente stato, niente livelli, niente CC 118/119). Le sezioni m227-m229 qui sotto sulla FM-1 non valgono piu'.

## m228 — FM-1 letta e pilotata direttamente da PolyCarbon
- PolyCarbon cerca da solo la FM-1 (porta il cui nome contiene "FM-1" o "FM1"; su Windows resta "M-VAVE FM-1"), ne apre ingresso e uscita e unisce i suoi messaggi a quelli di Ableton: in Ableton la porta della FM-1 va lasciata con Track, Sync e Remote su Off, e MIDI From resta "MS20 controller".

## m227 — uscita di stato verso la FM-1 (firmware PolyCarbon FM1)
- PolyCarbon apre da solo la porta MIDI d'uscita chiamata "PolyCarbon FM1" (sul PC si vede ancora come M-VAVE FM-1: PolyCarbon la cerca per "FM-1") e le manda lo stato in SysEx: pagina attiva e modi, jack inseriti, valore delle manopole (anche da Korg, preset e automazione), nome del preset, stato del sequencer (modo, slot, passi).
- Se la porta non c'è non cambia niente. In Ableton la porta d'uscita "PolyCarbon FM1" deve avere Track, Sync e Remote su Off, altrimenti PolyCarbon non riesce ad aprirla.
- Per usare insieme Korg e FM-1: MIDI From = All Ins sulla traccia di PolyCarbon.
- Il suono non cambia.

## m235 — SIDECHAIN col KICK FANTASMA
- Il synth ha un "kick fantasma": un impulso muto a ogni quarto del tempo del progetto. Non suona da nessuna parte. Col transport di Ableton che gira segue le battute; da fermo continua da solo al tempo dell'host.
- Il synth interno (tutte le pagine, basso, sub, con effetti, riverbero, delay e freeze) si abbassa sotto l'impulso a ogni quarto.
- In HOME: ESP 1 = SOGLIA (profondita'): tutta a destra = spento (come all'avvio), verso sinistra si abbassa sempre di piu'. ESP 2 = RILASCIO: da 50 ms (sinistra) a 2 secondi (destra).
- L'uscita KICK del VST3 porta l'impulso del fantasma (livello = profondita'): in Ableton, Compressor sulle tracce Serum con Sidechain On, Audio From = PolyCarbon > Kick. Non mettere il compressore sulla traccia della cassa vera.
- La cassa vera delle drums NON abbassa piu' il synth. Resta invariato il SIDECHAIN per ogni suono delle drums (LPF PEAK dentro DRUMS).
- Test: tempo (6 quarti in 3 s), soglia (sinistra/meta'/destra), rilascio corto contro lungo, cassa vera che non abbassa. 32 FAIL storici invariati.

## m236 — DRUMS: Shift + manopola non fa niente
- Dentro la pagina DRUMS (live loop con i suoni di batteria) Shift + ATTACK, DECAY, SUSTAIN, RELEASE, CUTOFF, HPF, RESONANCE non muove piu' il VCO1: in batteria si modifica solo la batteria. Fuori da DRUMS Shift muove il VCO1 come prima.
- Test: DRUMS+Shift dentro (VCO1 fermo) e fuori (VCO1 si muove). 32 FAIL storici invariati.

## m237 — LIVE SET (cartelle di scene) e preset piu' completi
- LIVE SET = una cartella col nome che scegli (es. "live set techno") con dentro le sue scene (i preset). Nella barra in alto, a destra dei pulsanti preset, c'e' il menu LIVE SET e il pulsante +SET per crearne uno nuovo.
- Scegliendo un live set, la lista dei preset, SAVE / SAVE AS / DEL, Shift + PORTAMENTO, la manopola LPF CUTOFF (scene da 1 a 10) e i tasti C3..A3 lavorano SOLO sulle scene di quel live set. "(TUTTI)" = la cartella principale dei preset di prima. Il live set scelto resta all'avvio successivo.
- Le scene restano 10 (le prime 10 della lista in ordine alfabetico: nomi tipo "01 intro", "02 strofa").
- Il preset ora salva anche: SIDECHAIN (soglia ESP 1 e rilascio ESP 2 in HOME) e i controlli dei singoli suoni di batteria (ATTACK, DECAY, SUSTAIN, RELEASE, CUTOFF, HPF, SIDECHAIN del suono). I preset vecchi, senza questi dati, non cambiano il sidechain e la batteria.
- Test: live set separati, scene di un set non visibili negli altri, richiamo di soglia, rilascio e controlli batteria. 32 FAIL storici invariati.

## m238 — scene sicure, riga di stato, INIT nascosto, tutto si ferma senza cavi
- SCENE: si cambiano SOLO in HOME con Shift + PORTAMENTO (10 zone calibrate: valore 0-15 = scena 1 ... fine corsa = scena 10) oppure con Shift + uno dei 10 tasti bianchi C3 D3 E3 F3 G3 A3 B3 C4 D4 E4. Rilasciando Shift la scena parte a fine giro.
- Tolti: i tasti C3..A3 senza Shift (non suonano e non fanno niente), la manopola LPF CUTOFF in HOME (non sceglie piu' la scena), la conferma dopo 1 s di manopola ferma. Una scena in attesa si cancella uscendo da HOME. Fuori da HOME Shift + PORTAMENTO non sceglie piu' scene.
- C4..F#4 senza Shift continuano a silenziare i canali del mixer in HOME.
- Il preset INIT non appare piu' nel menu del plugin (il synth parte comunque pulito).
- Tolti tutti i cavi: si ferma tutto, anche un giro con batteria arrivato da un preset.
- Riga di stato in alto: pagina attiva, jack inseriti e, se BASS o SERUM sono muti, il motivo ("serve una MAIN: LIVE LOOP, SEQ o FREE").
- I jack si chiamano BASS (ex RING) e SERUM (ex LPF MG) anche nell'interfaccia.
- Test: nuovi SCENE (Shift + PORTAMENTO, Shift + tasti, tasti e manopola senza effetto), riga di stato, prova a caso. 32 FAIL storici invariati. Aperto: nella prova a caso 6 sequenze su 60 lasciano un residuo di suono dopo aver tolto tutto (da isolare).

## m240 — BASS ha i suoi effetti, sub piu' forte
- BASS e' indipendente per gli effetti e per i jack che cambiano il suono (REV, DLY, DRIVE, SAT, WIDER, EFX D/W, freeze, UNISON, DETUNE, KICK LFO, WHITE, SUB...). Quello che inserisci in BASS (con livello e valore) resta in BASS e le altre pagine non lo toccano. Quello che inserisci in ARP, SEQ, FREE, LIVE LOOP o HOME vale per quelle pagine e non cambia il basso.
- Staccare un jack per piu' di 5 secondi toglie l'effetto della pagina dove sei in quel momento (in BASS quello del basso, altrove quello delle altre pagine). Per togliere quello dell'altro gruppo vai in quella pagina, lo inserisci e lo stacchi per piu' di 5 secondi.
- Richiamando una scena il gruppo effetti di BASS riparte pulito (la scena non salva gli effetti del basso).
- SUB: +6 dB di margine in HOME (il volume del sub a fondo corsa e' il doppio di prima; a meta' corsa e' la stessa curva ma piu' forte).
- LIVE LOOP: Shift tenuto 2 s toglie solo l'ultimo strato, e di nuovo 2 s il precedente, uno alla volta. Il 4 s non esiste e non cancella mai tutto (le frasi piu' vecchie di questo manuale sul 4 s non valgono piu').

## m241 — le scene salvano il trasporto di SEQ e FREE
- Il trasporto dei tasti (la sequenza SEQ e quella FREE si trasportano rispetto alla prima nota e restano cosi' fino al tasto dopo) ora si salva nella scena e nel progetto. Prima al richiamo ripartiva da zero e SEQ/FREE risultavano spostate di semitoni rispetto al basso, che non cambia. Le scene gia' salvate prima di m241 non hanno il trasporto: richiamale, rifai il tasto e risalvale.

## m242 — passaggio pulito fra preset
- Quando richiami un'altra scena, tutto quello che suonava nella vecchia (note, basso, giro del LIVE LOOP con la batteria, SERUM, sequenze) sfuma in mezzo secondo e poi parte la nuova. Prima restava appeso (il basso che si incantava, il giro con la batteria che continuava).
- Gli effetti con la coda (riverbero, delay) finiscono la loro coda come sempre.

## m243 — sidechain: posizione della curva (ESP 3 in HOME)
- In HOME, ESP 3 sposta il colpo del sidechain nel tempo: al centro e' sul quarto, a sinistra anticipa, a destra ritarda (fino a mezzo quarto). Serve per far combaciare la curva col suono da abbassare.
- Vale anche per l'impulso sull'uscita Kick (canali 3-4). Si salva nelle scene (scene vecchie: posizione al centro).
- Con il transport di Ableton fermo il colpo gira da solo, quindi lo spostamento si sente solo con il play acceso.

## m244 — registro eventi (LOG), PATCHES in tempo reale, RESET CAVI
- **Registro:** da quando parte PolyCarbon a quando si ferma scrive un file di testo con gli eventi: cavo INSERITO/TOLTO (presa e nome Korg, pagina), cambio pagina, preset o scena richiamati, "CAVO NON PRESENTE" con i nomi dei cavi che il preset vuole e il programma non ha visto, RESET, gesti bloccati (5 lampi), stop senza cavi. Non scrive suono ne' note: pesa pochissimo. Cartella: `%APPDATA%\PolyCarbon\logs` (tiene gli ultimi 10).
- **Bottone LOG** (barra in alto, dopo MIDI OUT): sceglie dove salvare una copia del registro (per mandarla). Preme LOG a fine sessione, anche se e' successo un errore.
- **PATCHES:** in tempo reale: ROSSO = cavo del preset da inserire, VERDE = inserito e giusto, BLU = inserito ma non del preset.
- **RESET CAVI** (schede CAVI e PATCHES): mette tutti i jack come staccati, tutto sfuma in mezzo secondo (come m242). Serve se una spia resta accesa per errore.
- **Limite:** il Korg dice solo quando un cavo si inserisce o si toglie, non lo stato all'avvio. Un cavo gia' inserito all'accensione risulta "non presente": stacca e riattacca entro 5 secondi.

## m245 — RESET CAVI spostato
- Il bottone RESET CAVI (RESET CABLES in inglese) sta ora in fondo alla terza colonna, non copre piu' le scritte. Anche i testi del bottone LOG seguono la lingua.

## m246 — PATCHES: caselle grigie, rosse, verdi
- Ogni casella e' una presa fisica del Korg (HOME compresa, che prima non si accendeva): **GRIGIO** = nessun segnale (non so ancora com'e'), **ROSSO** = cavo mancante (visto togliere), **VERDE** = inserito. Una **cornice bianca** dice che il preset in uso usa quel jack.
- All'avvio sono tutte grigie, finche' non muovi il cavo. RESET CAVI le riporta grigie.
- Il pannello PATCHES ora sta sotto i bottoni: RESET CAVI si vede e si preme.

## m247 — il registro scrive anche lo STATO
- Ogni mezzo secondo, solo se qualcosa e' cambiato, una riga "STATO": pagina, cavi accesi (con (5s) se sono nei 5 secondi di attesa), voci che suonano, modo del loop, FREE e SEQ, livello del suono (0 muto, 1 piano, 2 medio, 3 forte). Cosi' si vede quando un suono o un effetto sparisce.

## m248 — gioco di spie fisso in HOME
- In HOME le 5 spie fanno sempre lo stesso gioco: un punto di luce che va avanti e indietro (1-2-3-4-5-4-3-2), **a tempo**: un passo ogni ottavo, sul tempo di Ableton con il play acceso, altrimenti sul tempo del synth. Se lo vedi sei in HOME; non si ferma finche' ci sei.
- Fuori da HOME il gioco non c'e'. I lampi di conferma (5 lampi di gesto bloccato, numero della scena, tagli) passano sopra per un attimo e poi il gioco riprende.
- Tolto in HOME il lampo a ogni quarto del sidechain (non si distinguerebbe dal gioco).

## m249 — FOLLOW non ferma piu' la sequenza (regola assoluta)
- **Regola assoluta del synth:** un suono non si ferma MAI per nessuna ragione, se non stacchi il suo jack per piu' di 5 secondi. Se un gesto non si puo' fare, lampeggiano tutte le spie e non si ferma niente.
- FOLLOW (con SEQ o con FREE): prima, senza tasto premuto e senza HOLD, la sequenza taceva. Ora, senza tasto, la sequenza o il giro suonano da soli come prima. Con un tasto premuto (o HOLD) le note le suona l'arpeggio trasposto, come sempre.
- Resto della regola: verifica degli altri punti in corso.

## m250 — BASS e SERUM: due jack distinti
- Inserire o staccare uno dei due jack non ferma ne' cambia niente dell'altro. Prima, staccare uno dei due (o inserire il secondo) faceva cambiare rotta subito e fermava il basso che suonava.
- Con tutti e due inseriti la pagina continua con quello che c'era. Se stacchi quello in uso per piu' di 5 secondi, la pagina passa all'altro (e solo allora si ferma il suono del primo).

## m251 — gli effetti non si spengono piu' a fine registrazione
- Chiudere una registrazione (giro o strato) nel LIVE LOOP non stacca e non azzera piu' gli effetti, in nessuna pagina (ARP, FREE, SEQ comprese). Gli strati vecchi li mantengono. Un effetto si spegne solo se stacchi il suo jack per piu' di 5 secondi.
- Il registro (STATO) ora scrive anche: stereo 0-3 (quanto e' largo il suono), voci unison e apertura WIDER della pagina in uso.
- Nota: UNISON e DETUNE valgono ancora solo nella pagina dove li inserisci (delay, riverbero e WIDER valgono per tutte).

## m252 — il registro scrive lo stato del basso
- Ogni riga STATO del registro ora dice: voci del basso, livello del SUB della pagina BASS, rotta SERUM (0/1) e se c'e' una main. Serve a capire quando sparisce basso o sub.

## m253 — registro piu' completo, DLY TIME in millisecondi, sidechain con attacco
- Il registro ora scrive anche: ogni TASTO premuto e rilasciato (con la pagina), ogni SHIFT premuto (con pagina, stato del loop, strati, armato, fuori) e rilasciato (con la durata in ms), e una riga LOOP a ogni cambio di modo, strati, armato o fuori.
- DLY TIME e' in MILLISECONDI: appena inserito il delay resta a tempo (un quarto) come prima; appena muovi VALUE il tempo e' in ms, da 10 ms (tutto a sinistra) a 1,9 s (tutto a destra), scala esponenziale (passi fini sui tempi corti).
- SIDECHAIN (in HOME): ESP 1 = soglia, ESP 2 = rilascio da 0 a 3 secondi (tempo per tornare al 90%), ESP 3 = posizione della curva, ESP 4 = ATTACCO da 0,5 ms a 30 ms. L'attacco non e' mai istantaneo: prima il volume scattava di colpo e si sentivano i click. L'attacco si salva nelle scene.

## m254 — UNISON e DETUNE come effetti, stereo vero
- UNISON e DETUNE sono jack effetto come WIDER, REV e DLY: inserirli non fa piu' uscire da FREE (la pagina resta FREE) ne' dal LIVE LOOP, in qualsiasi pagina.
- UNISON e' stereo: ogni voce sta in un punto diverso tra sinistra e destra (DETUNE le apre). Il centro e la somma mono restano quelli di prima.
- Il DELAY e' stereo: una copia dell'eco, in leggero ritardo (circa 11 ms), esce sul lato. Vale anche per i colpi di batteria.
- PING PONG: gli echi vanno da una parte all'altra al tempo del delay (primo a sinistra, secondo a destra...). Con DLY FB si ripetono piu' volte.
- Il riverbero non e' stato toccato (non verificato se e' abbastanza stereo).
