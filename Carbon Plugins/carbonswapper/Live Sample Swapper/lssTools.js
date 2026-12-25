// lssTools.js - riquadro strumenti di CarbonSwapper: zoom e ritocco fine di Start/End.
// Pulsanti rettangolari, fuori dalla forma d'onda. Invia messaggi alla jsui lssWave:
//   zoomAct <0..5>   (0 -, 1 +, 2 Sel, 3 Fit, 4 <, 5 >)      nudge <0..3> <fine>   (S-, S+, E-, E+)
inlets = 1;
outlets = 1;
mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

var BG = [0.16, 0.17, 0.19, 1], ON = [0.93, 0.78, 0.25, 1], TX = [0.91, 0.91, 0.92, 1], MUTED = [0.62, 0.64, 0.68, 1];
var BW = 40, BH = 20, X0 = 4, X1 = 46;
// [x, y, etichetta, tipo, indice]
var BTN = [
    [X0, 16, "\u2212", "z", 0], [X1, 16, "+", "z", 1],
    [X0, 40, "Sel", "z", 2],     [X1, 40, "Fit", "z", 3],
    [X0, 64, "<", "z", 4],       [X1, 64, ">", "z", 5],
    [X0, 102, "S\u2212", "n", 0], [X1, 102, "S+", "n", 1],
    [X0, 139, "E\u2212", "n", 2], [X1, 139, "E+", "n", 3]
];
var LAB = [[13, "ZOOM"], [98, "START"], [135, "END"]];

function w() { return box.rect[2] - box.rect[0]; }

function paint() {
    mgraphics.select_font_face("Ableton Sans Medium");
    mgraphics.set_font_size(9);
    var i;
    mgraphics.set_source_rgba(MUTED);
    for (i = 0; i < LAB.length; i++) {
        var lw = mgraphics.text_measure(LAB[i][1])[0];
        mgraphics.move_to((w() - lw) / 2, LAB[i][0]);
        mgraphics.show_text(LAB[i][1]);
    }
    mgraphics.set_font_size(11);
    for (i = 0; i < BTN.length; i++) {
        var b = BTN[i];
        mgraphics.set_source_rgba(BG);
        mgraphics.rectangle(b[0], b[1], BW, BH); mgraphics.fill();
        mgraphics.set_source_rgba(ON);
        mgraphics.rectangle(b[0], b[1], BW, 1); mgraphics.fill();
        mgraphics.set_source_rgba(TX);
        var tw = mgraphics.text_measure(b[2])[0];
        mgraphics.move_to(b[0] + (BW - tw) / 2, b[1] + 14);
        mgraphics.show_text(b[2]);
    }
}

function onclick(x, y, but, cmd, shift) {
    for (var i = 0; i < BTN.length; i++) {
        var b = BTN[i];
        if (x >= b[0] && x <= b[0] + BW && y >= b[1] && y <= b[1] + BH) {
            if (b[3] === "z") outlet(0, "zoomAct", b[4]);
            else outlet(0, "nudge", b[4], shift ? 1 : 0);
            return;
        }
    }
}
function ondblclick(x, y, but, cmd, shift) { onclick(x, y, but, cmd, shift); }   // click veloci = due click, non un doppio click
function onresize() { mgraphics.redraw(); }
