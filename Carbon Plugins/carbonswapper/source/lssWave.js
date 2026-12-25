/*
 * lssWave.js — Live Sample Swapper · waveform editor (jsui)
 *
 * In:   buffer <name>                               carica e analizza il buffer attivo
 *       region <start> <end> <fiSrc> <foSrc> <total> <lenmode>   (ms nel file)
 *       original <name> <clipMs> | origlen <clipMs>          waveform dell'originale
 *       overlay <0|1> | ab <0|1>                             overlay visibile · stato A/B
 *       blur <0-100> | mix <0-100>                   overlay: sfocatura e opacita' del candidato (dietro)
 *       playpos <ms>                                         lineetta di riproduzione (-1 = ferma)
 * Out:  wstart <ms> | wend <ms> | wfadein <ms> | wfade <ms>      (ms nel file)
 *
 * Interazione (come Simpler):
 *   - trascina il bordo sinistro della regione   -> Start
 *   - trascina il bordo destro                   -> End (Length passa a SET)
 *   - trascina le maniglie in alto (quadratini)  -> Fade In / Fade Out
 *   - doppio click                               -> reset (Start 0, fine, fade 0)
 *   - Shift durante il drag                      -> regolazione fine
 */

mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

inlets = 1;
outlets = 1;

var C = {
    bg:      [0.075, 0.078, 0.086, 1],
    grid:    [0.130, 0.137, 0.152, 1],
    gridV:   [1.000, 1.000, 1.000, 0.035],   // griglia verticale, leggera, stile Ableton
    waveOff: [0.290, 0.298, 0.318, 1],
    waveOn:  [0.820, 0.825, 0.835, 1],
    region:  [0.961, 0.647, 0.141, 0.08],
    accent:  [0.961, 0.647, 0.141, 1],
    text:    [0.910, 0.910, 0.918, 1],
    muted:   [0.541, 0.553, 0.576, 1],
    // Overlay (solo su richiesta): l'ORIGINALE (quello che verrebbe sostituito) va in
    // primo piano, nitido e pieno; il CANDIDATO va dietro, sfocato e desaturato.
    origFg:  [0.941, 0.600, 0.260, 0.95],    // originale: colore "traccia" Ableton, nitido
    candBg:  [0.560, 0.600, 0.660, 1],       // candidato: grigio-blu desaturato, dietro
    play:    [1.000, 1.000, 1.000, 0.9]      // lineetta di riproduzione, come Simpler
};
var PAD_T = 12, PAD_B = 3;      // spazio in alto per le maniglie dei fade
var HANDLE = 6;

var bufName = "";
var peaks = null;               // [{min,max}] per colonna, canali sommati
var total = 0;                  // durata file (ms)
var rStart = 0, rEnd = 0, fiSrc = 0, foSrc = 0, lenmode = 0;
var drag = null;                // {what, x0, v0}
var origName = "", origPeaks = null, origTotal = 0, origClipMs = 0;
var showOrig = 0, abState = 0;
var wBlur = 40, wMix = 45;      // overlay: sfocatura (0-100) e opacita' del candidato dietro (0-100)
var playMs = -1;                // posizione di riproduzione corrente (ms nel file), -1 = ferma

function playpos(ms) {
    var v = Number(ms);
    if (v === playMs) return;          // stesso valore (es. ferma, -1): niente ridisegno a vuoto
    playMs = v;
    mgraphics.redraw();
}

function w() { return box.rect[2] - box.rect[0]; }
function h() { return box.rect[3] - box.rect[1]; }

function buffer(name) {
    bufName = String(name);
    analyse();
    mgraphics.redraw();
}

function original(name, clipMs) {
    origName = String(name);
    origClipMs = Number(clipMs) || 0;
    var b = new Buffer(origName);
    origTotal = b.framecount() > 0 ? b.length() : 0;
    origPeaks = peaksOf(origName, false);
    mgraphics.redraw();
}
function origlen(ms) { origClipMs = Number(ms) || 0; mgraphics.redraw(); }
function overlay(v) { showOrig = v ? 1 : 0; mgraphics.redraw(); }
function ab(v) { abState = v ? 1 : 0; mgraphics.redraw(); }
function blur(v) { wBlur = Math.max(0, Math.min(100, Number(v) || 0)); mgraphics.redraw(); }
function mix(v) { wMix = Math.max(0, Math.min(100, Number(v) || 0)); mgraphics.redraw(); }

// box-blur leggero sulle ampiezze per colonna: piu' alto il raggio, piu' "sfocata"
// appare la forma d'onda (si smussano gli attacchi netti, resta solo l'inviluppo)
function blurPeaks(pk, radius) {
    if (radius <= 0) return pk;
    var out = [];
    for (var i = 0; i < pk.length; i++) {
        var mn = 0, mx = 0, cnt = 0;
        for (var d = -radius; d <= radius; d++) {
            var j = i + d;
            if (j < 0 || j >= pk.length) continue;
            mn += pk[j][0]; mx += pk[j][1]; cnt++;
        }
        out.push([mn / cnt, mx / cnt]);
    }
    return out;
}

// asse dei tempi comune: con l'overlay attivo la vista copre il piu' lungo dei due
function viewTotal() {
    var o = (showOrig && origPeaks) ? Math.min(origTotal, origClipMs > 0 ? origClipMs : origTotal) : 0;
    return Math.max(total, o, 1);
}

function region(s, e, fi, fo, tot, lm) {
    rStart = s; rEnd = e; fiSrc = fi; foSrc = fo; total = tot; lenmode = lm;
    mgraphics.redraw();
}

function analyse() { peaks = bufName ? peaksOf(bufName, true) : null; }

function peaksOf(name, normalize) {
    var b = new Buffer(name);
    var frames = b.framecount(), ch = b.channelcount();
    if (frames <= 0) return null;
    var cols = Math.max(1, Math.floor(w()));
    var data = [];
    for (var c = 1; c <= ch; c++) {
        var d = b.peek(c, 0, frames);
        data.push(d instanceof Array ? d : [d]);
    }
    var pk = [];
    var per = frames / cols;
    for (var x = 0; x < cols; x++) {
        var a = Math.floor(x * per), z = Math.max(a + 1, Math.floor((x + 1) * per));
        var mn = 0, mx = 0;
        // passo adattivo: oltre ~256 campioni per colonna basta campionare
        var step = Math.max(1, Math.floor((z - a) / 256));
        for (var i = a; i < z && i < frames; i += step) {
            var v = 0;
            for (var k = 0; k < ch; k++) v += data[k][i];
            v /= ch;
            if (v < mn) mn = v;
            if (v > mx) mx = v;
        }
        pk.push([mn, mx]);
    }
    // normalizza per la vista (come Simpler): la forma conta piu' del livello
    var peak = 0.0001;
    for (var j = 0; j < pk.length; j++) peak = Math.max(peak, -pk[j][0], pk[j][1]);
    for (var q = 0; q < pk.length; q++) { pk[q][0] /= peak; pk[q][1] /= peak; }
    return pk;
}

function msToX(ms) { return (ms / viewTotal()) * w(); }
function xToMs(x) { return Math.max(0, Math.min(total, (x / w()) * viewTotal())); }

function paint() {
    var W = w(), H = h();
    var top = PAD_T, bot = H - PAD_B, mid = (top + bot) / 2, amp = (bot - top) / 2;

    mgraphics.set_source_rgba(C.bg);
    mgraphics.rectangle_rounded(0, 0, W, H, 4, 4);
    mgraphics.fill();

    mgraphics.set_source_rgba(C.grid);
    mgraphics.rectangle(0, mid, W, 1);
    mgraphics.fill();

    // griglia verticale leggera (stile Ableton), passo adattivo in ms "tondi"
    drawGridV(W, H);

    if (!peaks || total <= 0) {
        mgraphics.select_font_face("Ableton Sans Medium");
        mgraphics.set_font_size(10);
        mgraphics.set_source_rgba(C.muted);
        var msg = "Select a sample to see its waveform";
        var tw = mgraphics.text_measure(msg)[0];
        mgraphics.move_to((W - tw) / 2, mid + 3);
        mgraphics.show_text(msg);
        return;
    }

    var xs = msToX(rStart), xe = msToX(rEnd);
    var xfi = msToX(rStart + fiSrc), xfo = msToX(rEnd - foSrc);

    // regione attiva
    mgraphics.set_source_rgba(C.region);
    mgraphics.rectangle(xs, 0, Math.max(1, xe - xs), H);
    mgraphics.fill();

    var candCols = Math.floor(msToX(total));

    if (showOrig && origPeaks && origTotal > 0) {
        // --- OVERLAY: candidato sfocato e desaturato DIETRO, originale nitido e
        // pieno DAVANTI (richiesto da Marco: "quella che verrebbe sostituita in
        // rilievo, l'altra sfocata"). Colori distinti, non solo opacita'.
        var radius = Math.round((wBlur / 100) * 5);           // 0-5 colonne di raggio
        var mixAlpha = Math.max(0.05, wMix / 100);
        var blurred = blurPeaks(peaks, radius);

        // candidato (dietro): sfocato, colore grigio-blu, opacita' = Mix.
        // Un solo colore per tutta la curva: si accumulano tutte le colonne nel
        // path e si chiama fill() UNA volta sola (non una per colonna: e' fill(),
        // non rectangle(), il costo vero di ogni ridisegno).
        mgraphics.set_source_rgba(candBg_a(mixAlpha));
        for (var x = 0; x < candCols; x++) {
            var pi = Math.min(blurred.length - 1, Math.floor(x * (viewTotal() / total)));
            var y1 = mid - blurred[pi][1] * amp, y2 = mid - blurred[pi][0] * amp;
            mgraphics.rectangle(x, y1, 1, Math.max(1, y2 - y1));
        }
        mgraphics.fill();

        // originale (davanti): nitido, pieno, colore "traccia" (anch'esso un solo colore)
        var oEnd = origClipMs > 0 ? Math.min(origClipMs, origTotal) : origTotal;
        var oCols = Math.floor(msToX(oEnd));
        mgraphics.set_source_rgba(C.origFg);
        for (var ox = 0; ox < oCols; ox++) {
            var oi = Math.min(origPeaks.length - 1, Math.floor(ox * (viewTotal() / origTotal)));
            var oy1 = mid - origPeaks[oi][1] * amp, oy2 = mid - origPeaks[oi][0] * amp;
            mgraphics.rectangle(ox, oy1, 1, Math.max(1, oy2 - oy1));
        }
        if (origClipMs > 0) {                         // fine della clip originale
            mgraphics.rectangle(msToX(origClipMs), top, 1, bot - top);
        }
        mgraphics.fill();
    } else {
        // waveform normale (candidato, editabile): fuori regione spenta, dentro
        // piena e "modellata" dai fade. Solo due colori possibili (dentro/fuori
        // regione): si accumulano le colonne di ciascun colore e si riempiono
        // con un fill() solo per gruppo, invece di uno per colonna.
        var onCols = [], onY1 = [], onY2 = [], offCols = [], offY1 = [], offY2 = [];
        for (var x = 0; x < candCols; x++) {
            var pi = Math.min(peaks.length - 1, Math.floor(x * (viewTotal() / total)));
            var inside = x >= xs && x <= xe;
            var g = 1;
            if (inside) {
                if (x < xfi && xfi > xs) g = (x - xs) / (xfi - xs);
                if (x > xfo && xe > xfo) g = Math.min(g, (xe - x) / (xe - xfo));
            }
            var y1 = mid - peaks[pi][1] * amp * (inside ? g : 1);
            var y2 = mid - peaks[pi][0] * amp * (inside ? g : 1);
            if (inside) { onCols.push(x); onY1.push(y1); onY2.push(y2); }
            else { offCols.push(x); offY1.push(y1); offY2.push(y2); }
        }
        mgraphics.set_source_rgba(C.waveOff);
        for (var oi2 = 0; oi2 < offCols.length; oi2++) {
            mgraphics.rectangle(offCols[oi2], offY1[oi2], 1, Math.max(1, offY2[oi2] - offY1[oi2]));
        }
        mgraphics.fill();
        mgraphics.set_source_rgba(C.waveOn);
        for (var ni = 0; ni < onCols.length; ni++) {
            mgraphics.rectangle(onCols[ni], onY1[ni], 1, Math.max(1, onY2[ni] - onY1[ni]));
        }
        mgraphics.fill();
    }

    // curva di inviluppo (linea ambra)
    mgraphics.set_source_rgba(C.accent);
    mgraphics.set_line_width(1);
    mgraphics.move_to(xs, bot);
    mgraphics.line_to(xfi, top);
    mgraphics.line_to(xfo, top);
    mgraphics.line_to(xe, bot);
    mgraphics.stroke();

    // marker start / end
    mgraphics.rectangle(xs, 0, 1.5, H);
    mgraphics.fill();
    mgraphics.rectangle(xe - 1.5, 0, 1.5, H);
    mgraphics.fill();

    // maniglie fade
    handle(xfi, top);
    handle(xfo, top);

    // lineetta di riproduzione: dove suona adesso il candidato, come nel Simpler
    if (playMs >= 0) {
        var xp = msToX(playMs);
        mgraphics.set_source_rgba(C.play);
        mgraphics.rectangle(xp - 0.5, 0, 1, H);
        mgraphics.fill();
        mgraphics.move_to(xp - 3, 0);
        mgraphics.line_to(xp + 3, 0);
        mgraphics.line_to(xp, 5);
        mgraphics.line_to(xp - 3, 0);
        mgraphics.fill();
    }

    // etichette
    mgraphics.select_font_face("Ableton Sans Medium");
    mgraphics.set_font_size(9);
    mgraphics.set_source_rgba(C.muted);
    mgraphics.move_to(4, 9);
    mgraphics.show_text(fmt(rStart));
    var lab = fmt(rEnd - rStart) + (lenmode === 1 ? "  match" : "");
    var lw = mgraphics.text_measure(lab)[0];
    mgraphics.move_to(W - lw - 4, 9);
    mgraphics.show_text(lab);
}

function candBg_a(alpha) {
    return [C.candBg[0], C.candBg[1], C.candBg[2], alpha];
}

function drawGridV(W, H) {
    var vt = viewTotal();
    if (vt <= 0) return;
    // passo "tondo" in ms: punta a ~8-14 linee visibili
    var steps = [25, 50, 100, 250, 500, 1000, 2000, 5000, 10000];
    var step = steps[steps.length - 1];
    for (var i = 0; i < steps.length; i++) { if (vt / steps[i] <= 14) { step = steps[i]; break; } }
    mgraphics.set_source_rgba(C.gridV);
    for (var t = step; t < vt; t += step) {
        var gx = msToX(t);
        mgraphics.rectangle(gx, 0, 1, H);
    }
    mgraphics.fill();
}

function handle(x, y) {
    mgraphics.set_source_rgba(C.accent);
    mgraphics.rectangle(x - HANDLE / 2, y - HANDLE / 2, HANDLE, HANDLE);
    mgraphics.fill();
}

function fmt(ms) { return ms >= 1000 ? (ms / 1000).toFixed(2) + " s" : Math.round(ms) + " ms"; }

function hit(x, y) {
    var xs = msToX(rStart), xe = msToX(rEnd);
    var xfi = msToX(rStart + fiSrc), xfo = msToX(rEnd - foSrc);
    if (y <= PAD_T + 4) {
        if (Math.abs(x - xfi) <= 6) return "fi";
        if (Math.abs(x - xfo) <= 6) return "fo";
    }
    if (Math.abs(x - xs) <= 5) return "start";
    if (Math.abs(x - xe) <= 5) return "end";
    return (Math.abs(x - xs) < Math.abs(x - xe)) ? "start" : "end";
}

function onclick(x, y, but, cmd, shift) {
    if (!peaks || total <= 0) return;
    var what = hit(x, y);
    var v0 = what === "start" ? rStart : what === "end" ? rEnd : what === "fi" ? fiSrc : foSrc;
    drag = { what: what, x0: x, v0: v0 };
}

function ondrag(x, y, but, cmd, shift) {
    if (!drag) return;
    if (!but) { drag = null; return; }
    var scale = shift ? 0.1 : 1;
    var dms = ((x - drag.x0) / w()) * viewTotal() * scale;
    var v = drag.v0 + dms;
    var minLen = 2;
    if (drag.what === "start") {
        v = Math.max(0, Math.min(v, rEnd - minLen));
        rStart = v; outlet(0, "wstart", v);
    } else if (drag.what === "end") {
        v = Math.max(rStart + minLen, Math.min(v, total));
        rEnd = v; outlet(0, "wend", v);
    } else if (drag.what === "fi") {
        v = Math.max(0, Math.min(drag.v0 + dms, (rEnd - rStart) - foSrc));
        fiSrc = v; outlet(0, "wfadein", v);
    } else {
        v = Math.max(0, Math.min(drag.v0 - dms, (rEnd - rStart) - fiSrc));
        foSrc = v; outlet(0, "wfade", v);
    }
    mgraphics.redraw();
}

function ondblclick() {
    outlet(0, "wstart", 0);
    outlet(0, "wfadein", 0);
    outlet(0, "wfade", 0);
    outlet(0, "wfull");
}

function onresize() {
    analyse();
    if (origName) origPeaks = peaksOf(origName, false);
    mgraphics.redraw();
}
