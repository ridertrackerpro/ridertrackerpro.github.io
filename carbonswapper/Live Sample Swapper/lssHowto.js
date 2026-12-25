// lssHowto.js - pannello istruzioni (in inglese) mostrato dopo Render, sopra il browser.
// Messaggi: file <percorso>   |   mouse: pulsante "Close" -> outlet "close"
inlets = 1;
outlets = 1;
mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

var filePath = "";
var BG = [0.11, 0.115, 0.125, 1], AMBER = [0.93, 0.78, 0.25, 1], TX = [0.91, 0.91, 0.92, 1], MUTED = [0.62, 0.64, 0.68, 1], BTN = [0.16, 0.17, 0.19, 1];
var STEPS = [
    "1. Select a clip that uses the original sample.",
    "2. Right-click its waveform > Manage Sample File.",
    "3. Click Hot-Swap (circular arrows) by the original.",
    "4. Double-click the rendered file below in Live's browser."
];
function w() { return box.rect[2] - box.rect[0]; }
function h() { return box.rect[3] - box.rect[1]; }
function file() { filePath = Array.prototype.slice.call(arguments).join(" "); mgraphics.redraw(); }

function wrap(text, maxW) {
    var words = text.split(" "), lines = [], cur = "";
    for (var i = 0; i < words.length; i++) {
        var t = cur ? cur + " " + words[i] : words[i];
        if (mgraphics.text_measure(t)[0] > maxW && cur) { lines.push(cur); cur = words[i]; } else cur = t;
    }
    if (cur) lines.push(cur);
    return lines;
}
function btnRect() { return [w() - 66, h() - 26, 58, 18]; }

function paint() {
    var W = w(), H = h(), y = 14, i, j, ls;
    mgraphics.set_source_rgba(BG);
    mgraphics.rectangle(0, 0, W, H); mgraphics.fill();
    mgraphics.select_font_face("Ableton Sans Medium");
    mgraphics.set_font_size(11);
    mgraphics.set_source_rgba(AMBER);
    mgraphics.move_to(8, y); mgraphics.show_text("Render done. Swap it in with Hot-Swap:");
    y += 8;
    mgraphics.set_font_size(8.5);
    mgraphics.set_source_rgba(TX);
    for (i = 0; i < STEPS.length; i++) {
        ls = wrap(STEPS[i], W - 16);
        for (j = 0; j < ls.length; j++) { y += 11; mgraphics.move_to(8, y); mgraphics.show_text(ls[j]); }
        y += 2;
    }
    y += 4;
    mgraphics.set_source_rgba(MUTED);
    var fp = (filePath || "(no file)").replace(/\\/g, "/"), cut = fp.lastIndexOf("/");
    var fname = cut >= 0 ? fp.substring(cut + 1) : fp, fdir = cut >= 0 ? fp.substring(0, cut) : "";
    mgraphics.set_source_rgba(AMBER);
    ls = wrap(fname, W - 16);
    for (j = 0; j < ls.length && y < H - 40; j++) { y += 11; mgraphics.move_to(8, y); mgraphics.show_text(ls[j]); }
    mgraphics.set_source_rgba(MUTED);
    ls = wrap("in " + fdir, W - 16);
    for (j = 0; j < ls.length && y < H - 32; j++) { y += 11; mgraphics.move_to(8, y); mgraphics.show_text(ls[j]); }
    var b = btnRect();
    mgraphics.set_source_rgba(BTN); mgraphics.rectangle(b[0], b[1], b[2], b[3]); mgraphics.fill();
    mgraphics.set_source_rgba(AMBER); mgraphics.rectangle(b[0], b[1], b[2], 1); mgraphics.fill();
    mgraphics.set_source_rgba(TX);
    var tw = mgraphics.text_measure("Close")[0];
    mgraphics.move_to(b[0] + (b[2] - tw) / 2, b[1] + 13); mgraphics.show_text("Close");
}
function onclick(x, y) {
    var b = btnRect();
    if (x >= b[0] && x <= b[0] + b[2] && y >= b[1] && y <= b[1] + b[3]) outlet(0, "close");
}
function onresize() { mgraphics.redraw(); }
