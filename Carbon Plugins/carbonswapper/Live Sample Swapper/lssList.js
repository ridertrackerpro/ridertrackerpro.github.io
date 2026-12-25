/*
 * lssList.js — CarbonSwapper · lista browser (jsui)
 *
 * In:   clear | add <isDir 0/1> <flags> <name...> | done | current <i>
 *       flags: 1 = preferito (★) · 2 = gia' usato su questa traccia (●)
 * Out:  0: select <i> | enter | parent
 *
 * Mouse: click = seleziona (preview) · doppio click = entra / ascolta
 *        rotella = scorre la vista · click sulla barra in alto = cartella superiore
 */

mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

inlets = 1;
outlets = 1;

// palette: display "LCD" scuro, coerente con i display nativi di Live
var C = {
    bg:      [0.075, 0.078, 0.086, 1],
    row:     [0.105, 0.110, 0.122, 1],
    sel:     [0.180, 0.188, 0.208, 1],
    accent:  [0.961, 0.647, 0.141, 1],   // ambra: unico colore "vivo" del device
    text:    [0.910, 0.910, 0.918, 1],
    muted:   [0.541, 0.553, 0.576, 1],
    dir:     [0.600, 0.760, 0.900, 1],
    line:    [0.165, 0.173, 0.192, 1],
    used:    [0.420, 0.800, 0.560, 1]    // verde tenue: gia' usato
};
var ROW_H = 15;   // aggiornata da fit(): finestra grande = righe piu' alte e font piu' grande
var FONT = "Ableton Sans Medium";   // stesso font di Live; Max ricade su Arial se non c'e'
var FONT_SIZE = 10;

var items = [];      // [{dir:bool, name:string}]
var cur = -1;
var top = 0;         // prima riga visibile
var hover = -1;

function clear() { items = []; cur = -1; top = 0; mgraphics.redraw(); }

function add(isDir, flags) {
    var a = arrayfromargs(arguments);
    var fl = Number(a[1]) || 0;
    items.push({ dir: Number(a[0]) === 1, fav: (fl & 1) !== 0, used: (fl & 2) !== 0,
                 depth: Number(a[2]) || 0, open: Number(a[3]) === 1, name: a.slice(4).join(" ") });
}

function done() { ensureVisible(); mgraphics.redraw(); }

function current(i) { cur = Math.floor(i); ensureVisible(); mgraphics.redraw(); }

function layout() { var big = h() > 200; ROW_H = big ? 22 : 15; FONT_SIZE = big ? 13 : 10; }
function rows() { layout(); return Math.max(1, Math.floor(h() / ROW_H)); }
function w() { return box.rect[2] - box.rect[0]; }
function h() { return box.rect[3] - box.rect[1]; }

function ensureVisible() {
    var r = rows();
    if (cur < 0) return;
    // tieni la selezione nella fascia centrale (scorrimento "a camera")
    if (cur < top + 1) top = Math.max(0, cur - 1);
    if (cur > top + r - 2) top = Math.min(Math.max(0, items.length - r), cur - r + 2);
    top = Math.max(0, Math.min(top, Math.max(0, items.length - r)));
}

function paint() {
    layout();
    var W = w(), H = h(), r = rows();
    mgraphics.set_source_rgba(C.bg);
    mgraphics.rectangle_rounded(0, 0, W, H, 4, 4);
    mgraphics.fill();

    mgraphics.select_font_face(FONT);
    mgraphics.set_font_size(FONT_SIZE);

    if (!items.length) {
        mgraphics.set_source_rgba(C.muted);
        var msg = "Click Folder… to load samples";
        var tw = mgraphics.text_measure(msg)[0];
        mgraphics.move_to((W - tw) / 2, H / 2 + 3);
        mgraphics.show_text(msg);
        return;
    }

    for (var k = 0; k < r; k++) {
        var i = top + k;
        if (i >= items.length) break;
        var y = k * ROW_H;
        var it = items[i];
        if (i === cur) {
            mgraphics.set_source_rgba(C.sel);
            mgraphics.rectangle(0, y, W, ROW_H);
            mgraphics.fill();
            mgraphics.set_source_rgba(C.accent);
            mgraphics.rectangle(0, y + 2, 2, ROW_H - 4);
            mgraphics.fill();
        } else if (i === hover) {
            mgraphics.set_source_rgba(C.row);
            mgraphics.rectangle(0, y, W, ROW_H);
            mgraphics.fill();
        }
        var ind = 6 + it.depth * 12;
        var label = it.name;
        var right = (it.fav ? 14 : 0) + (it.used ? 12 : 0);
        mgraphics.set_source_rgba(it.dir ? C.dir : (i === cur ? C.text : C.muted));
        if (it.dir) {                                   // freccetta apri/chiudi
            mgraphics.move_to(ind, y + ROW_H - 4);
            mgraphics.show_text(it.open ? "▾" : "▸");
        }
        mgraphics.move_to(ind + 12, y + ROW_H - 4);
        mgraphics.show_text(fit(label, W - ind - 12 - 8 - right - SB_W));
        var rx = W - 10 - SB_W;
        if (it.fav) {                                   // ★ preferito
            mgraphics.set_source_rgba(C.accent);
            mgraphics.move_to(rx - 8, y + ROW_H - 4);
            mgraphics.show_text("★");
            rx -= 14;
        }
        if (it.used) {                                  // ● gia' usato su questa traccia
            mgraphics.set_source_rgba(C.used);
            mgraphics.ellipse(rx - 6, y + ROW_H / 2 - 2.5, 5, 5);
            mgraphics.fill();
        }
    }

    // scrollbar a destra: freccia su / binario trascinabile / freccia giu'
    if (items.length > r) {
        var g = sb();
        mgraphics.set_source_rgba(C.row);
        mgraphics.rectangle(g.x, 0, SB_W, H);
        mgraphics.fill();
        mgraphics.set_source_rgba(C.line);               // due pulsanti rettangolari
        mgraphics.rectangle(g.x + 1, 1, SB_W - 2, SB_W - 2);
        mgraphics.fill();
        mgraphics.rectangle(g.x + 1, H - SB_W + 1, SB_W - 2, SB_W - 2);
        mgraphics.fill();
        mgraphics.set_source_rgba(C.text);
        mgraphics.move_to(g.x + 3, SB_W - 4); mgraphics.show_text("▲");
        mgraphics.move_to(g.x + 3, H - 4); mgraphics.show_text("▼");
        mgraphics.set_source_rgba(dragging ? C.text : C.muted);
        mgraphics.rectangle(g.x + 2, g.ty, SB_W - 4, g.th);
        mgraphics.fill();
    }
}

var SB_W = 14;
var dragging = false, dragDy = 0;
function sb() {
    var H = h(), r = rows(), W = w();
    var track = H - 2 * SB_W;
    var th = Math.max(16, track * r / items.length);
    var ty = SB_W + (track - th) * (top / Math.max(1, items.length - r));
    return { x: W - SB_W, ty: ty, th: th, track: track };
}
function setTopFromY(y) {
    var r = rows(), g = sb();
    var f = (y - dragDy - SB_W) / Math.max(1, g.track - g.th);
    top = Math.max(0, Math.min(Math.round(f * (items.length - r)), Math.max(0, items.length - r)));
    mgraphics.redraw();
}
function scrollBy(n) {
    top = Math.max(0, Math.min(top + n, Math.max(0, items.length - rows())));
    mgraphics.redraw();
}

function fit(s, maxW) {
    if (mgraphics.text_measure(s)[0] <= maxW) return s;
    var lo = 0, hi = s.length;
    while (lo < hi) {
        var mid = Math.ceil((lo + hi) / 2);
        if (mgraphics.text_measure(s.substring(0, mid) + "…")[0] <= maxW) lo = mid; else hi = mid - 1;
    }
    return s.substring(0, lo) + "…";
}

function rowAt(y) { if (y < 0) return -1; var i = top + Math.floor(y / ROW_H); return (i >= 0 && i < items.length) ? i : -1; }

function onclick(x, y) {
    if (items.length > rows() && x >= w() - SB_W) {      // scrollbar
        var g = sb();
        if (y < SB_W) { scrollBy(-3); return; }                    // freccia su
        if (y > h() - SB_W) { scrollBy(3); return; }               // freccia giu'
        dragDy = (y >= g.ty && y <= g.ty + g.th) ? y - g.ty : g.th / 2;
        dragging = true;
        setTopFromY(y);
        return;
    }
    var i = rowAt(y);
    if (i >= 0 && items[i].dir && x >= 6 + items[i].depth * 12 - 2 && x < 6 + items[i].depth * 12 + 14) {
        outlet(0, "select", i);
        outlet(0, "toggle", i);                         // click sulla freccetta
        return;
    }
    if (i >= 0) outlet(0, "select", i);
}

function ondrag(x, y, but) {
    if (dragging) {
        if (!but) { dragging = false; mgraphics.redraw(); return; }
        setTopFromY(y);
    }
}

function ondblclick(x, y) {
    if (x >= w() - SB_W) return;
    var i = rowAt(y);
    if (i >= 0) { outlet(0, "select", i); outlet(0, "enter"); }
}

function onidle(x, y) {
    if (dragging) { dragging = false; mgraphics.redraw(); }
    var i = rowAt(y);
    if (i !== hover) { hover = i; mgraphics.redraw(); }
}

function onidleout() { if (hover !== -1) { hover = -1; mgraphics.redraw(); } }

function onwheel(x, y, wx, wy) {
    var r = rows();
    if (wy === 0) return;
    top += (wy > 0) ? -1 : 1;
    top = Math.max(0, Math.min(top, Math.max(0, items.length - r)));
    mgraphics.redraw();
}

function onmousewheel(x, y, wx, wy) { onwheel(x, y, wx, wy); }
function wheel(d) { onwheel(0, 0, 0, d); }
function onresize() { ensureVisible(); mgraphics.redraw(); }
