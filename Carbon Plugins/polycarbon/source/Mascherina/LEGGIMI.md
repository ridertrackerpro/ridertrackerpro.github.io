# Mascherina MS-20ic: come si usa
1. `fori.py` = 78 elementi presi dal disegno piatto di Twenty Engine (36 potenziometri, 35 jack, 5 led, 2 tasti), in pixel (disegno largo 2000 px).
2. SCALA: serve la distanza reale tra due centri lontani sul pannello. Misurane due: A = VCO1 WAVE FORM -> VOLUME (in orizzontale, nel disegno 1632 px) e B = VCO1 WAVE FORM -> PORTAMENTO TIME (in verticale, 508 px). Scala = mm / px. Se A e B danno la stessa scala il disegno e' proporzionato; se no, dimmelo e correggo asse per asse.
3. `python genera.py SCALA D_POT D_JACK D_LED` crea `mascherina_fori.svg` e `.dxf` in mm (1:1), con `elenco_fori.csv`.
4. Prima stampa 1:1 su carta e provala sul pannello; poi il materiale vero.
