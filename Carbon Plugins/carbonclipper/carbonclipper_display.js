// CarbonClipper - display a due barre (jsui), stile Limiter
// Messaggi in ingresso:
//   pl <float>, pr <float>  picco pre-clip L/R (lineare), ogni 30 ms
//   thr <float>             soglia in dB
//   soft <float>            soften 0..100 (%)
//   byp <int>               bypass 0/1
// Barra = livello in ingresso al clipper (dopo input gain).
// Blu = parte che passa, rosso in cima = parte tagliata. Numero in alto = taglio massimo recente (dB).

mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

var DBMIN = -48;
var DBMAX = 12;
var DECAY = 0.933;            // caduta barre: circa 20 dB/s (un passo = 30 ms)
var HOLD_STEPS = 50;          // 1.5 s di hold del numero

var raw = [0, 0];             // ultimo picco istantaneo per canale
var lvl = [0, 0];             // livello visualizzato (attacco istantaneo, rilascio lento)
var thrDb = 0;
var soften = 0;               // 0..1
var bypass = 0;
var holdCut = 0;              // dB
var holdAge = 0;

function tanhf(u) {
	if (u > 20) return 1;
	if (u < -20) return -1;
	var e = Math.exp(2 * u);
	return (e - 1) / (e + 1);
}

function toDb(x) {
	return (x > 0.00001) ? 20 * Math.log(x) / Math.LN10 : -100;
}

// uscita del clipper per un picco p (stessa curva del DSP)
function transfer(p, t) {
	var u = p / t;
	var hard = Math.min(u, 1);
	return t * ((1 - soften) * hard + soften * tanhf(u));
}

function upd(ch, v) {
	raw[ch] = v;
	lvl[ch] = Math.max(v, lvl[ch] * DECAY);
}

function pl(v) {
	upd(0, v);
}

function pr(v) {
	upd(1, v);
	step();
	mgraphics.redraw();
}

function step() {
	var t = Math.pow(10, thrDb / 20);
	var maxCut = 0;
	var ch, p, o, c;
	if (!bypass) {
		for (ch = 0; ch < 2; ch++) {
			p = raw[ch];
			if (p <= 0) continue;
			o = transfer(p, t);
			if (o > 0 && p > o) {
				c = toDb(p / o);
				if (c > maxCut) maxCut = c;
			}
		}
	}
	if (maxCut >= holdCut) {
		holdCut = maxCut;
		holdAge = 0;
	} else {
		holdAge++;
		if (holdAge > HOLD_STEPS) holdCut = Math.max(maxCut, holdCut - 1);
	}
}

function thr(v) {
	thrDb = v;
	mgraphics.redraw();
}

function soft(v) {
	soften = Math.max(0, Math.min(1, v / 100));
	mgraphics.redraw();
}

function byp(v) {
	bypass = (v > 0) ? 1 : 0;
	mgraphics.redraw();
}

function paint() {
	var g = mgraphics;
	var w = g.size[0];
	var h = g.size[1];
	var y0 = 22;
	var y1 = h - 16;
	var H = y1 - y0;
	var t = Math.pow(10, thrDb / 20);
	var bw = 22;
	var xs = [8, 34];
	var ch, p, pdb, odb, yp, yo, d, yy;

	function dbY(db) {
		var c = Math.max(DBMIN, Math.min(DBMAX, db));
		return y1 - (c - DBMIN) / (DBMAX - DBMIN) * H;
	}

	// sfondo
	g.set_source_rgba(0.075, 0.08, 0.09, 1);
	g.rectangle(0, 0, w, h);
	g.fill();

	// tracce delle barre
	g.set_source_rgba(0.13, 0.14, 0.16, 1);
	for (ch = 0; ch < 2; ch++) g.rectangle(xs[ch], y0, bw, H);
	g.fill();

	// tacche di scala ogni 12 dB (0, -12, -24, -36, -48)
	g.set_source_rgba(0.35, 0.37, 0.41, 1);
	g.set_line_width(1);
	for (d = 0; d >= DBMIN; d -= 12) {
		yy = dbY(d);
		g.move_to(1, yy);
		g.line_to(6, yy);
		g.move_to(w - 6, yy);
		g.line_to(w - 1, yy);
	}
	g.stroke();

	// barre: blu = livello in uscita dal clipper, rosso = parte tagliata
	for (ch = 0; ch < 2; ch++) {
		p = lvl[ch];
		if (p <= 0.00001) continue;
		pdb = toDb(p);
		odb = bypass ? pdb : toDb(transfer(p, t));
		yp = dbY(pdb);
		yo = dbY(odb);
		g.set_source_rgba(0.36, 0.78, 0.95, 0.95);
		g.rectangle(xs[ch], yo, bw, y1 - yo);
		g.fill();
		if (!bypass && pdb - odb > 0.05 && yo > yp) {
			g.set_source_rgba(1, 0.25, 0.22, 1);
			g.rectangle(xs[ch], yp, bw, yo - yp);
			g.fill();
		}
	}

	// soglia: linea retta sulle due barre
	if (bypass) g.set_source_rgba(0.45, 0.47, 0.5, 1);
	else g.set_source_rgba(1, 0.78, 0.2, 1);
	g.set_line_width(1.5);
	yy = dbY(thrDb);
	g.move_to(3, yy);
	g.line_to(w - 3, yy);
	g.stroke();

	// numero in cima: quanto viene tagliato
	g.select_font_face("Arial");
	g.set_font_size(10);
	var txt;
	if (bypass) {
		g.set_source_rgba(0.6, 0.62, 0.66, 1);
		txt = "BYPASS";
	} else if (holdCut > 0.05) {
		g.set_source_rgba(1, 0.25, 0.22, 1);
		txt = "-" + holdCut.toFixed(1) + " dB";
	} else {
		g.set_source_rgba(0.5, 0.52, 0.56, 1);
		txt = "-- dB";
	}
	g.move_to(Math.max(2, (w - txt.length * 5.4) / 2), 14);
	g.show_text(txt);

	// etichette canali
	g.set_font_size(9);
	g.set_source_rgba(0.55, 0.57, 0.61, 1);
	g.move_to(xs[0] + bw / 2 - 3, h - 4);
	g.show_text("L");
	g.move_to(xs[1] + bw / 2 - 3, h - 4);
	g.show_text("R");
}
