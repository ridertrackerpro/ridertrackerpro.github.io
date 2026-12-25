#!/usr/bin/env python3
"""Generates LiveSampleSwapper.maxpat (Max for Live Audio Effect) from a compact spec."""
import json, sys, os

HERE = os.path.dirname(os.path.abspath(__file__))
DEV = os.path.join(HERE, "..", "device")
GEN_CODE = open(os.path.join(DEV, "lss_engine.genexpr")).read()

# --------------------------------------------------------------- palette
AMBER = [0.961, 0.647, 0.141, 1.0]
INK = [0.075, 0.078, 0.086, 1.0]
TEXT = [0.91, 0.91, 0.918, 1.0]
MUTED = [0.541, 0.553, 0.576, 1.0]
FAINT = [0.40, 0.41, 0.43, 1.0]

boxes, lines = [], []
_n = [0]
_col = {}


def nid():
    _n[0] += 1
    return f"obj-{_n[0]}"


def place(col):
    """Patching-view placement: objects stacked in readable columns."""
    y = _col.get(col, 20)
    _col[col] = y + 34
    return [20 + col * 190, y]


IO = {  # newobj in/out counts (Max recalculates, but keep them right)
    "plugin~": (2, 2, ["signal", "signal"]), "plugout~": (2, 0, []),
    "phasor~": (2, 1, ["signal"]), "*~": (2, 1, ["signal"]), "+~": (2, 1, ["signal"]),
    "line~": (2, 2, ["signal", "bang"]), "edge~": (1, 2, ["bang", "bang"]),
    "js": (1, 7, [""] * 7), "prepend": (1, 1, [""]), "route": None,
    "opendialog": (1, 2, ["", "bang"]), "live.thisdevice": (1, 3, ["bang", "int", "int"]),
    "t": None, "buffer~": (1, 2, ["float", "bang"]), "pattr": (1, 3, ["", "", ""]),
    "dbtoa": (1, 1, [""]), "gate": (2, 1, [""]), "key": (0, 4, ["int", "int", "int", "int"]),
    "pcontrol": (1, 1, [""]), "sel": None, "deferlow": (1, 1, [""]), "metro": (2, 1, ["bang"]),
    "plugphasor~": (0, 1, ["signal"]), "print": (1, 0, []),
    "thispatcher": (1, 2, ["", ""]), "loadbang": (1, 1, ["bang"]), "inlet": (0, 1, [""]),
    "receive": (0, 1, [""]), "r": (0, 1, [""]), "send": (1, 0, []), "s": (1, 0, []),
}


def obj(text, col, pres=None, **kw):
    name = text.split()[0]
    args = text.split()[1:]
    io = IO.get(name)
    if name == "route":
        n = len([a for a in args if not a.startswith("@")])
        io = (2, n + 1, [""] * (n + 1))
    elif name == "t":
        io = (1, len(args), [""] * len(args))
    elif name == "sel":
        io = (2, len(args) + 1, ["bang"] * len(args) + [""])
    elif io is None:
        io = (1, 1, [""])
    b = {"id": nid(), "maxclass": "newobj", "text": text,
         "numinlets": io[0], "numoutlets": io[1], "outlettype": io[2],
         "patching_rect": place(col) + [max(60, 7 * len(text) + 10), 22]}
    if pres:
        b["presentation"] = 1
        b["presentation_rect"] = pres
    b.update(kw)
    boxes.append({"box": b})
    return b["id"]


def msg(text, col, **kw):
    b = {"id": nid(), "maxclass": "message", "text": text, "numinlets": 2, "numoutlets": 1,
         "outlettype": [""], "patching_rect": place(col) + [max(40, 7 * len(text) + 12), 22]}
    b.update(kw)
    boxes.append({"box": b})
    return b["id"]


def ui(maxclass, col, pres, io=(1, 1, [""]), size=None, **kw):
    b = {"id": nid(), "maxclass": maxclass, "numinlets": io[0], "numoutlets": io[1],
         "outlettype": io[2], "patching_rect": place(col) + (size or pres[2:]),
         "presentation": 1, "presentation_rect": pres}
    b.update(kw)
    boxes.append({"box": b})
    return b["id"]


def param(longname, ptype, short=None, **v):
    d = {"parameter_longname": longname, "parameter_shortname": short or longname,
         "parameter_type": ptype}
    d.update(v)
    return {"parameter_enable": 1, "varname": longname,
            "saved_attribute_attributes": {"valueof": d}}


def dial(name, col, pres, mn, mx, init, unit, ptype=0, exp=1.0, short=None):
    v = dict(parameter_mmin=mn, parameter_mmax=mx, parameter_initial=[init],
             parameter_initial_enable=1, parameter_unitstyle=unit)
    if exp != 1.0:
        v["parameter_exponent"] = exp
    return ui("live.dial", col, pres, (1, 2, ["", "float"]),
              **param(name, ptype, short, **v), showname=1, shownumber=1, fontsize=9.0)


def numbox(name, col, pres, mn, mx, init, unit, exp=1.0):
    v = dict(parameter_mmin=mn, parameter_mmax=mx, parameter_initial=[init],
             parameter_initial_enable=1, parameter_unitstyle=unit)
    if exp != 1.0:
        v["parameter_exponent"] = exp
    return ui("live.numbox", col, pres, (1, 2, ["", "float"]), **param(name, 0, **v), fontsize=9.0)


def tab(name, col, pres, items, init=0):
    return ui("live.tab", col, pres, (1, 3, ["", "", "float"]),
              **param(name, 2, parameter_enum=items, parameter_mmax=len(items) - 1,
                      parameter_initial=[init], parameter_initial_enable=1),
              num_lines_patching=1, num_lines_presentation=1, fontsize=9.0)


def button(name, col, pres, text, hidden=True, **kw):
    pv = dict(parameter_enum=["off", "on"], parameter_mmax=1)
    if hidden:
        pv["parameter_invisible"] = 2
    return ui("live.text", col, pres, (1, 2, ["", ""]), **param(name, 2, **pv),
              mode=0, text=text, texton=text, fontsize=9.0, **kw)


def toggle(name, col, pres, text, texton=None, hidden=False, **kw):
    pv = dict(parameter_enum=["off", "on"], parameter_mmax=1,
              parameter_initial=[0], parameter_initial_enable=1)
    if hidden:
        pv["parameter_invisible"] = 2
    return ui("live.text", col, pres, (1, 2, ["", ""]), **param(name, 2, **pv),
              mode=1, text=text, texton=texton or text, fontsize=9.0, **kw)


def comment(text, col, pres, size=9.0, color=MUTED, just=0, bold=False):
    kw = {"text": text, "fontsize": size, "textcolor": color, "textjustification": just}
    if bold:
        kw["fontface"] = 1
    return ui("comment", col, pres, (1, 0, []), **kw)


def panel(pres, color=INK):
    return ui("panel", 9, pres, (1, 0, []), bgcolor=color, rounded=4, background=1,
              ignoreclick=1, border=0)


def wire(a, ao, b, bi=0):
    lines.append({"patchline": {"source": [a, ao], "destination": [b, bi]}})


# =============================================================== presentation
# Device View: altezza 169 px (l'altezza utile reale del pannello di un Audio
# Effect Max in Live 11 e' di circa 150 px). Tre zone: BROWSER · WAVEFORM
# (richiudibile: Full/Mini/Hide) · ENGINE / ACTIONS
panel([2, 2, 300, 165], [0.11, 0.115, 0.125, 1])
panel([306, 2, 256, 165], [0.11, 0.115, 0.125, 1])
panel([566, 2, 252, 165], [0.11, 0.115, 0.125, 1])

# ---------------- BROWSER
search = ui("textedit", 0, [6, 6, 150, 18], (1, 4, ["", "int", "", ""]),
            lines=1, fontsize=10.0, bgcolor=INK, textcolor=TEXT, bordercolor=[0.2, 0.21, 0.23, 1],
            rounded=4, hint="Search  (e.g. pad warm)", keymode=1, outputmode=1, varname="search")
tg_favonly = toggle("Favorites Only", 0, [158, 6, 20, 18], "☆", "★", hidden=True)
bt_clear = button("Clear", 0, [180, 6, 16, 18], "×")
bt_load = button("Folder", 0, [198, 6, 76, 18], "Folder…")
bt_parent = button("Parent", 0, [276, 6, 22, 18], "↑")
lst = ui("jsui", 0, [6, 28, 262, 120], (1, 1, [""]), filename="lssList.js",
         jsuitype="js", nofsaa=0, varname="list")
bt_up = button("Prev", 0, [272, 28, 26, 58], "▲")
bt_dn = button("Next", 0, [272, 90, 26, 58], "▼")
drop = ui("live.drop", 0, [6, 150, 130, 15], (1, 2, ["", ""]),
          **param("Drop", 4, parameter_invisible=2), fontsize=9.0, legend="Drop folder / file")
tg_fav = toggle("Favorite", 0, [140, 149, 22, 17], "☆", "★", hidden=True)
c_index = comment("– / –", 0, [166, 148, 132, 18], 12.0, TEXT, just=2, bold=True)

# ---------------- WAVEFORM: un'unica riga in alto (nome · overlay · blur · mix ·
# ridimensiona), poi la forma d'onda, richiudibile (Full 84 / Mini 18 / Hide 0).
c_name = comment("No sample", 1, [310, 4, 96, 14], 10.0, TEXT, bold=True)
tg_overlay = toggle("Overlay", 1, [408, 4, 36, 14], "Ovl", hidden=True)
n_blur = numbox("Blur", 1, [444, 4, 32, 14], 0.0, 100.0, 40.0, 0)
n_mix = numbox("Mix", 1, [476, 4, 32, 14], 0.0, 100.0, 45.0, 0)
bt_wavesize = button("Wave Size", 1, [508, 4, 50, 14], "Full")
wave = ui("jsui", 1, [310, 20, 248, 84], (1, 1, [""]), filename="lssWave.js",
          jsuitype="js", varname="wave")
c_info = comment("", 1, [310, 105, 248, 14], 9.0, MUTED)
t_len = tab("Length Mode", 1, [310, 122, 132, 15], ["Full", "Match", "Set"])
n_len = numbox("Length", 1, [446, 122, 56, 15], 10.0, 30000.0, 1000.0, 2, exp=3.0)
n_pitch = numbox("Pitch", 1, [506, 122, 52, 15], -12.0, 12.0, 0.0, 8)
comment("Start", 1, [310, 140, 50, 12], 8.0, FAINT)
comment("Fade In", 1, [372, 140, 50, 12], 8.0, FAINT)
comment("Fade Out", 1, [434, 140, 50, 12], 8.0, FAINT)
comment("Gain", 1, [500, 140, 50, 12], 8.0, FAINT)
n_start = numbox("Start", 1, [310, 150, 58, 14], 0.0, 10000.0, 0.0, 2, exp=2.0)
n_fi = numbox("Fade In", 1, [372, 150, 58, 14], 0.0, 2000.0, 0.0, 2, exp=2.0)
n_fo = numbox("Fade Out", 1, [434, 150, 58, 14], 0.0, 10000.0, 0.0, 2, exp=3.0)
n_gain = numbox("Gain", 1, [496, 150, 62, 14], -24.0, 12.0, 0.0, 4)

# ---------------- ENGINE / ACTIONS
t_engine = tab("Engine", 2, [570, 6, 160, 16], ["Clips", "Follow", "Simpler"])
tg_keys = toggle("Keys", 2, [734, 6, 40, 16], "Keys", hidden=True)
tg_auto = toggle("Auto", 2, [778, 6, 36, 16], "Auto")
d_thr = dial("Threshold", 2, [570, 26, 44, 46], -60.0, 0.0, -24.0, 4, short="Thresh")
d_hold = dial("Hold", 2, [616, 26, 44, 46], 5.0, 1000.0, 15.0, 2, exp=2.0)
d_rel = dial("Release", 2, [662, 26, 44, 46], 5.0, 500.0, 40.0, 2, exp=2.0)
d_dry = dial("Dry", 2, [708, 26, 44, 46], -70.0, 0.0, -70.0, 4)
meter = ui("live.meter~", 2, [758, 28, 6, 42], (1, 1, ["list"]))
led = ui("live.button", 2, [770, 28, 14, 14], (1, 1, ["bang"]),
         **param("Hit", 0, parameter_invisible=2, parameter_enum=["off", "on"], parameter_mmax=1))
c_hits = comment("0 hits", 2, [768, 46, 48, 24], 8.5, MUTED)
t_scope = tab("Scope", 2, [570, 78, 108, 16], ["Loop", "Sample", "Track"])
bt_refresh = button("Refresh", 2, [680, 78, 18, 16], "⟳")
tg_vol = toggle("Match Vol", 2, [700, 78, 62, 16], "Match Vol")
c_autog = comment("", 2, [764, 79, 52, 14], 8.5, AMBER, just=2)
bt_aud = button("Audition", 2, [570, 100, 30, 28], "▶")
tg_ab = toggle("A/B", 2, [604, 100, 64, 28], "B · NEW", "A · ORIGINAL",
               activebgoncolor=[0.25, 0.26, 0.28, 1])
bt_rev = button("Revert", 2, [672, 100, 48, 28], "Revert")
bt_rep = button("Replace", 2, [724, 100, 90, 28], "REPLACE",
                bgcolor=AMBER, bgoncolor=AMBER, textcolor=INK, textoncolor=INK, fontface=1)
c_status = comment("Load a folder to start", 2, [570, 134, 180, 14], 9.0, MUTED)
bt_undo = button("Undo", 2, [752, 132, 30, 16], "↶")
bt_redo = button("Redo", 2, [784, 132, 30, 16], "↷")
tg_key = toggle("Key Follow", 2, [570, 150, 66, 15], "Key Follow")
bt_psave = button("Preset Save", 2, [640, 150, 38, 15], "Save")
bt_pload = button("Preset Load", 2, [680, 150, 38, 15], "Load")
c_path = comment("", 2, [722, 150, 94, 14], 8.5, FAINT)

# =============================================================== audio
plugin = obj("plugin~ 1 2", 3)
# Posizione in beat: in3 = plugphasor~, l'oggetto Max per Live dedicato che
# da' la fase del beat (0..1) come segnale sample-accurate generato
# direttamente dall'host - zero signal se il trasporto e' fermo. Tentativi
# precedenti (phasor~ @lock con ticks/notevalue, plugsync~, un contatore
# libero riallineato da polling o da observer LiveAPI) sono falliti perche'
# dipendevano tutti da un meccanismo a messaggi per l'avanzamento
# sample-per-sample, troppo raro o dal thread sbagliato. plugphasor~ invece
# e' gia' il segnale giusto: dentro gen~ si contano i giri di fase per
# ottenere il beat assoluto, riancorato solo su un disaccordo grande con
# songtime/LiveAPI (vedi lss_engine.genexpr). Il settimo outlet (out7 = beat)
# e' una DIAGNOSTICA TEMPORANEA per il test dal vivo - vedi piu' sotto.
gen = obj("gen~", 3)
gb = next(b for b in boxes if b["box"]["id"] == gen)["box"]
gb.update({"numinlets": 3, "numoutlets": 7, "outlettype": ["signal"] * 7})
gb["patcher"] = {
    "fileversion": 1,
    "appversion": {"major": 8, "minor": 5, "revision": 5, "architecture": "x64", "modernui": 1},
    "classnamespace": "dsp.gen", "rect": [100, 100, 740, 560],
    "boxes": [
        {"box": {"id": "g-in1", "maxclass": "newobj", "text": "in 1", "numinlets": 0, "numoutlets": 1, "outlettype": [""], "patching_rect": [20, 20, 30, 22]}},
        {"box": {"id": "g-in2", "maxclass": "newobj", "text": "in 2", "numinlets": 0, "numoutlets": 1, "outlettype": [""], "patching_rect": [120, 20, 30, 22]}},
        {"box": {"id": "g-in3", "maxclass": "newobj", "text": "in 3", "numinlets": 0, "numoutlets": 1, "outlettype": [""], "patching_rect": [220, 20, 30, 22]}},
        {"box": {"id": "g-code", "maxclass": "codebox", "code": GEN_CODE, "fontface": 0,
                 "fontname": "<Monospaced>", "fontsize": 11.0, "numinlets": 3, "numoutlets": 7,
                 "outlettype": ["", "", "", "", "", "", ""], "patching_rect": [20, 60, 700, 440]}},
        {"box": {"id": "g-out1", "maxclass": "newobj", "text": "out 1", "numinlets": 1, "numoutlets": 0, "patching_rect": [20, 520, 35, 22]}},
        {"box": {"id": "g-out2", "maxclass": "newobj", "text": "out 2", "numinlets": 1, "numoutlets": 0, "patching_rect": [170, 520, 35, 22]}},
        {"box": {"id": "g-out3", "maxclass": "newobj", "text": "out 3", "numinlets": 1, "numoutlets": 0, "patching_rect": [320, 520, 35, 22]}},
        {"box": {"id": "g-out4", "maxclass": "newobj", "text": "out 4", "numinlets": 1, "numoutlets": 0, "patching_rect": [470, 520, 35, 22]}},
        {"box": {"id": "g-out5", "maxclass": "newobj", "text": "out 5", "numinlets": 1, "numoutlets": 0, "patching_rect": [570, 520, 35, 22]}},
        {"box": {"id": "g-out6", "maxclass": "newobj", "text": "out 6", "numinlets": 1, "numoutlets": 0, "patching_rect": [670, 520, 35, 22]}},
        {"box": {"id": "g-out7", "maxclass": "newobj", "text": "out 7", "numinlets": 1, "numoutlets": 0, "patching_rect": [770, 520, 35, 22]}},
    ],
    "lines": [
        {"patchline": {"source": ["g-in1", 0], "destination": ["g-code", 0]}},
        {"patchline": {"source": ["g-in2", 0], "destination": ["g-code", 1]}},
        {"patchline": {"source": ["g-in3", 0], "destination": ["g-code", 2]}},
        {"patchline": {"source": ["g-code", 0], "destination": ["g-out1", 0]}},
        {"patchline": {"source": ["g-code", 1], "destination": ["g-out2", 0]}},
        {"patchline": {"source": ["g-code", 2], "destination": ["g-out3", 0]}},
        {"patchline": {"source": ["g-code", 3], "destination": ["g-out4", 0]}},
        {"patchline": {"source": ["g-code", 4], "destination": ["g-out5", 0]}},
        {"patchline": {"source": ["g-code", 5], "destination": ["g-out6", 0]}},
        {"patchline": {"source": ["g-code", 6], "destination": ["g-out7", 0]}},
    ],
}
plugphasor = obj("plugphasor~", 3)
dryL, dryR = obj("*~ 1.", 4), obj("*~ 1.", 4)
wetL, wetR = obj("*~ 0.", 4), obj("*~ 0.", 4)
sumL, sumR = obj("+~", 4), obj("+~", 4)
plugout = obj("plugout~ 1 2", 4)
ln_dry, ln_wet = obj("line~ 1.", 5), obj("line~ 0.", 5)
m_dry, m_wet = msg("$1 15", 5), msg("$1 15", 5)
r_mix = obj("route dry wet", 5)
edge = obj("edge~", 3)

wire(plugin, 0, gen, 0); wire(plugin, 1, gen, 1); wire(plugphasor, 0, gen, 2)
wire(plugin, 0, dryL, 0); wire(plugin, 1, dryR, 0)
wire(gen, 0, wetL, 0); wire(gen, 1, wetR, 0)
wire(dryL, 0, sumL, 0); wire(wetL, 0, sumL, 1)
wire(dryR, 0, sumR, 0); wire(wetR, 0, sumR, 1)
wire(sumL, 0, plugout, 0); wire(sumR, 0, plugout, 1)
wire(r_mix, 0, m_dry, 0); wire(r_mix, 1, m_wet, 0)
wire(m_dry, 0, ln_dry, 0); wire(m_wet, 0, ln_wet, 0)
wire(ln_dry, 0, dryL, 1); wire(ln_dry, 0, dryR, 1)
wire(ln_wet, 0, wetL, 1); wire(ln_wet, 0, wetR, 1)
wire(gen, 2, meter, 0)
wire(gen, 3, edge, 0); wire(edge, 0, led, 0)
# DIAGNOSTICA TEMPORANEA: stampa "beat" (dall'engine, out7) in console ogni
# ~250ms per verificare dal vivo che plugphasor~ segua davvero l'host
# (RC, 21 dic). songtime/playing sono stampati separatamente da lss.js
# (vedi debugTick() li' - stessa diagnostica temporanea). Da rimuovere una
# volta confermato il fix.
dbg_snap = obj("snapshot~ 250", 6)   # polling automatico, nessun metro serve
dbg_prepend = obj("prepend beat", 6)
dbg_print = obj("print LSS-DEBUG", 6)
wire(gen, 6, dbg_snap, 0)
wire(dbg_snap, 0, dbg_prepend, 0); wire(dbg_prepend, 0, dbg_print, 0)
snap = obj("snapshot~ 150", 3)
p_ag = obj("prepend autogain", 3)
wire(gen, 4, snap, 0)
snap_play = obj("snapshot~ 40", 3)          # posizione di riproduzione, 25 fps: fluida sulla waveform
chg_play = obj("change", 3)                 # passa solo i valori che cambiano: niente redraw a vuoto
p_play = obj("prepend playpos", 3)
wire(gen, 5, snap_play, 0)

# buffers (nomi unici per istanza: --- viene risolto da Max for Live)
for nm in ["---lssA", "---lssB", "---lssR", "---lssHits", "---lssP", "---lssO"]:
    obj(f"buffer~ {nm}", 6)

# =============================================================== control
js = obj("js lss.js", 7)
thisdev = obj("live.thisdevice", 6)
t_init = obj("t b b", 6)
m_names = msg("names ---lssA ---lssB ---lssR ---lssHits ---lssP ---lssO", 6)
m_init = msg("init", 6)
wire(thisdev, 0, t_init, 0)
wire(t_init, 1, m_names, 0); wire(t_init, 0, m_init, 0)
wire(m_names, 0, js, 0); wire(m_init, 0, js, 0)
wire(js, 0, gen, 0)

# posizione CLIPS: songtime/playing non sono piu' letti con un [metro 30] che
# interroga LiveAPI a intervalli fissi (bug trovato live: [metro] spara nello
# scheduler thread, dove le chiamate LiveAPI falliscono silenziosamente -
# "get: no valid object set" in console, quindi gen~ non riceveva mai la
# posizione vera). lss.js ora usa property observer su current_song_time/
# is_playing (stesso identico meccanismo, gia' in uso e verificato dal vivo,
# degli observer su arrangement_clips/loop_start/loop_length/tempo in
# observe()) - evento diretto dal thread giusto, nessun polling, nessun
# [deferlow] necessario. Vedi lss.js: observe().
wire(snap, 0, p_ag, 0); wire(p_ag, 0, js, 0)
wire(snap_play, 0, chg_play, 0); wire(chg_play, 0, p_play, 0); wire(p_play, 0, js, 0)

# state
pattr = obj("pattr lss_state", 6, **param("lss_state", 3, parameter_invisible=1))
p_restore = obj("prepend restore", 6)
wire(js, 5, pattr, 0); wire(pattr, 0, p_restore, 0); wire(p_restore, 0, js, 0)

# browser inputs
od = obj("opendialog fold", 0)
p_folder = obj("prepend folder", 0)
wire(bt_load, 0, od, 0); wire(od, 0, p_folder, 0); wire(p_folder, 0, js, 0)
p_drop = obj("prepend drop", 0)
wire(drop, 0, p_drop, 0); wire(p_drop, 0, js, 0)
# ricerca "mentre scrivi": ogni tasto -> bang ritardato -> textedit emette il testo
t_key = obj("t b", 0)
dl = obj("deferlow", 0)
p_search = obj("prepend search", 0)
wire(search, 1, t_key, 0); wire(t_key, 0, dl, 0); wire(dl, 0, search, 0)
wire(search, 0, p_search, 0); wire(p_search, 0, js, 0)
m_clear = msg("clearsearch", 0)
wire(bt_clear, 0, m_clear, 0); wire(m_clear, 0, js, 0)
for b_, text in [(bt_parent, "parent"), (bt_up, "prev"), (bt_dn, "next"),
                 (bt_aud, "audition"), (bt_rev, "revert"), (bt_rep, "replace"),
                 (bt_undo, "undo"), (bt_redo, "redo"), (bt_wavesize, "wavesizecycle"),
                 (bt_refresh, "refresh")]:
    m = msg(text, 8)
    wire(b_, 0, m, 0); wire(m, 0, js, 0)
wire(lst, 0, js, 0)
wire(wave, 0, js, 0)
wire(js, 2, lst, 0)
wire(js, 6, wave, 0)
wire(js, 4, r_mix, 0)

# parametri -> js
for ui_id, sel in [(n_gain, "gain"), (n_pitch, "pitch"), (d_dry, "dry"), (n_start, "start"),
                   (n_len, "length"), (n_fi, "fadein"), (n_fo, "fade"), (t_len, "lenmode"),
                   (t_engine, "engine"), (t_scope, "scope"), (tg_ab, "compare"),
                   (tg_auto, "autoplay"), (tg_vol, "volmatch"), (tg_key, "keyfollow"),
                   (tg_favonly, "favonly"), (tg_overlay, "overlay"),
                   (n_blur, "wblur"), (n_mix, "wmix"),
                   (d_thr, "thresh"), (d_hold, "hold"), (d_rel, "release")]:
    pp = obj(f"prepend {sel}", 8)
    wire(ui_id, 0, pp, 0); wire(pp, 0, js, 0)

# preferito: il toggle mostra lo stato (aggiornato dal js con "set"), il click inverte
t_fav = obj("t b", 8)
m_fav = msg("fav", 8)
wire(tg_fav, 0, t_fav, 0); wire(t_fav, 0, m_fav, 0); wire(m_fav, 0, js, 0)
# preset
sd = obj("savedialog", 8)
p_ps = obj("prepend presetsave", 8)
wire(bt_psave, 0, sd, 0); wire(sd, 0, p_ps, 0); wire(p_ps, 0, js, 0)
od2 = obj("opendialog", 8)
p_pl = obj("prepend presetload", 8)
wire(bt_pload, 0, od2, 0); wire(od2, 0, p_pl, 0); wire(p_pl, 0, js, 0)

# detector -> gen~ diretto (nessun passaggio dal js)
dbt = obj("dbtoa", 3)
p_thr = obj("prepend thresh", 3)
wire(d_thr, 0, dbt, 0); wire(dbt, 0, p_thr, 0); wire(p_thr, 0, gen, 0)
p_hold = obj("prepend hold", 3)
wire(d_hold, 0, p_hold, 0); wire(p_hold, 0, gen, 0)
p_rel = obj("prepend release", 3)
wire(d_rel, 0, p_rel, 0); wire(p_rel, 0, gen, 0)

# display
disp_keys = ["index", "name", "path", "info", "status", "hits", "searchclear", "autogain",
             "dial_start", "dial_length", "dial_fadein", "dial_fade", "dial_lenmode", "dial_compare",
             "dial_fav", "ablabel", "wavesizelabel", "wavesize", "ui"]
r_disp = obj("route " + " ".join(disp_keys), 9)
wire(js, 3, r_disp, 0)
targets = {"index": c_index, "name": c_name, "path": c_path, "info": c_info,
           "status": c_status, "autogain": c_autog,
           "dial_start": n_start, "dial_length": n_len, "dial_fadein": n_fi,
           "dial_fade": n_fo, "dial_lenmode": t_len, "dial_compare": tg_ab, "dial_fav": tg_fav}
for i, k in enumerate(disp_keys):
    if k in targets:
        ps = obj("prepend set", 9)
        wire(r_disp, i, ps, 0); wire(ps, 0, targets[k], 0)
p_hits = obj("prepend set", 9)
f_hits = msg("set $1 hits", 9)
wire(r_disp, disp_keys.index("hits"), f_hits, 0); wire(f_hits, 0, c_hits, 0)
m_tclear = msg("clear", 9)
wire(r_disp, disp_keys.index("searchclear"), m_tclear, 0); wire(m_tclear, 0, search, 0)
# etichette dinamiche (testo dei pulsanti, non un "set" generico)
p_abl = obj("prepend text", 9)
wire(r_disp, disp_keys.index("ablabel"), p_abl, 0); wire(p_abl, 0, tg_ab, 0)
p_wsl = obj("prepend text", 9)
wire(r_disp, disp_keys.index("wavesizelabel"), p_wsl, 0); wire(p_wsl, 0, bt_wavesize, 0)
# Full / Mini / Hide: ridimensiona o nasconde la jsui della waveform (presentation)
sel_wsz = obj("sel 0 1 2", 9)
wire(r_disp, disp_keys.index("wavesize"), sel_wsz, 0)
m_wfull = msg("script show wave, script setattr wave presentation_rect 310 20 248 84", 9)
m_wmini = msg("script show wave, script setattr wave presentation_rect 310 20 248 18", 9)
m_whide = msg("script hide wave", 9)
wire(sel_wsz, 0, m_wfull, 0); wire(sel_wsz, 1, m_wmini, 0); wire(sel_wsz, 2, m_whide, 0)
tp_wave = obj("thispatcher", 9)
wire(m_wfull, 0, tp_wave, 0); wire(m_wmini, 0, tp_wave, 0); wire(m_whide, 0, tp_wave, 0)
# import preset: valori ai controlli senza "set" -> percorso normale + parametri Live
ui_keys = ["engine", "lenmode", "length", "start", "fadein", "fade", "gain", "pitch", "dry",
           "thresh", "hold", "release", "scope", "volmatch", "keyfollow", "autoplay",
           "overlay", "wblur", "wmix"]
ui_objs = [t_engine, t_len, n_len, n_start, n_fi, n_fo, n_gain, n_pitch, d_dry,
           d_thr, d_hold, d_rel, t_scope, tg_vol, tg_key, tg_auto,
           tg_overlay, n_blur, n_mix]
r_ui = obj("route " + " ".join(ui_keys), 9)
wire(r_disp, disp_keys.index("ui"), r_ui, 0)
for i, o in enumerate(ui_objs):
    wire(r_ui, i, o, 0)
s_name = obj("s ---lss_name", 9)
wire(r_disp, 1, s_name, 0)

# tastiera: [key] + finestra flottante "Keys" che prende il focus da Live
key = obj("key", 10)
g_key = obj("gate", 10)
p_key = obj("prepend key", 10)
wire(tg_keys, 0, g_key, 0)
wire(key, 0, g_key, 1); wire(g_key, 0, p_key, 0); wire(p_key, 0, js, 0)
sel_keys = obj("sel 1 0", 10)
m_open, m_close = msg("open", 10), msg("close", 10)
pc = obj("pcontrol", 10)
wire(tg_keys, 0, sel_keys, 0)
wire(sel_keys, 0, m_open, 0); wire(sel_keys, 1, m_close, 0)
wire(m_open, 0, pc, 0); wire(m_close, 0, pc, 0)

keys_patch = {
    "fileversion": 1,
    "appversion": {"major": 8, "minor": 5, "revision": 5, "architecture": "x64", "modernui": 1},
    "classnamespace": "box", "rect": [200, 200, 420, 110], "openinpresentation": 1,
    "bgcolor": INK, "editing_bgcolor": INK, "toolbarvisible": 0,
    "boxes": [
        {"box": {"id": "k-in", "maxclass": "inlet", "numinlets": 0, "numoutlets": 1, "outlettype": [""], "patching_rect": [20, 10, 30, 30]}},
        {"box": {"id": "k-lb", "maxclass": "newobj", "text": "loadbang", "numinlets": 1, "numoutlets": 1, "outlettype": ["bang"], "patching_rect": [20, 200, 60, 22]}},
        {"box": {"id": "k-win", "maxclass": "message", "text": "window flags float, window flags nogrow, window flags nozoom, window size 200 200 620 310, window exec", "numinlets": 2, "numoutlets": 1, "outlettype": [""], "patching_rect": [20, 230, 520, 22]}},
        {"box": {"id": "k-tp", "maxclass": "newobj", "text": "thispatcher", "numinlets": 1, "numoutlets": 2, "outlettype": ["", ""], "patching_rect": [20, 260, 80, 22]}},
        {"box": {"id": "k-r", "maxclass": "newobj", "text": "r ---lss_name", "numinlets": 0, "numoutlets": 1, "outlettype": [""], "patching_rect": [20, 300, 90, 22]}},
        {"box": {"id": "k-set", "maxclass": "newobj", "text": "prepend set", "numinlets": 1, "numoutlets": 1, "outlettype": [""], "patching_rect": [20, 330, 80, 22]}},
        {"box": {"id": "k-title", "maxclass": "comment", "text": "LIVE SAMPLE SWAPPER  ·  KEYS", "fontsize": 9.0, "fontface": 1, "textcolor": AMBER, "numinlets": 1, "numoutlets": 0, "patching_rect": [200, 20, 220, 18], "presentation": 1, "presentation_rect": [16, 12, 300, 16]}},
        {"box": {"id": "k-name", "maxclass": "comment", "text": "No sample", "fontsize": 16.0, "fontface": 1, "textcolor": TEXT, "numinlets": 1, "numoutlets": 0, "patching_rect": [200, 50, 300, 24], "presentation": 1, "presentation_rect": [16, 32, 390, 24]}},
        {"box": {"id": "k-help", "maxclass": "comment", "text": "↑ ↓  browse     →  open / audition     ←  up a folder     Space  A/B", "fontsize": 9.5, "textcolor": MUTED, "numinlets": 1, "numoutlets": 0, "patching_rect": [200, 90, 380, 18], "presentation": 1, "presentation_rect": [16, 70, 400, 16]}},
    ],
    "lines": [
        {"patchline": {"source": ["k-lb", 0], "destination": ["k-win", 0]}},
        {"patchline": {"source": ["k-win", 0], "destination": ["k-tp", 0]}},
        {"patchline": {"source": ["k-r", 0], "destination": ["k-set", 0]}},
        {"patchline": {"source": ["k-set", 0], "destination": ["k-name", 0]}},
    ],
}
pk = obj("p lss_keys", 10)
pkb = next(b for b in boxes if b["box"]["id"] == pk)["box"]
pkb.update({"numinlets": 1, "numoutlets": 0, "outlettype": [], "patcher": keys_patch})
wire(pc, 0, pk, 0)

# =============================================================== patcher
patcher = {
    "patcher": {
        "fileversion": 1,
        "appversion": {"major": 8, "minor": 5, "revision": 5, "architecture": "x64", "modernui": 1},
        "classnamespace": "box",
        "rect": [60, 80, 2200, 900],
        "openinpresentation": 1,
        "default_fontsize": 10.0, "default_fontface": 0, "default_fontname": "Arial",
        "gridonopen": 1, "gridsize": [8.0, 8.0], "gridsnaponopen": 1,
        "devicewidth": 822.0,
        "description": "Live Sample Swapper — browse, preview in place, shape, replace.",
        "boxes": boxes, "lines": lines,
        "dependency_cache": [
            {"name": "lss.js", "type": "TEXT", "implicit": 1},
            {"name": "lssList.js", "type": "TEXT", "implicit": 1},
            {"name": "lssWave.js", "type": "TEXT", "implicit": 1},
        ],
        "autosave": 0,
    }
}

out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(DEV, "LiveSampleSwapper.maxpat")
with open(out, "w") as f:
    json.dump(patcher, f, indent=1, ensure_ascii=False)
print(out, len(boxes), "boxes", len(lines), "lines")

# --------------------------------------------------------------- .amxd (Audio Effect, non frozen)
import struct
dev = json.loads(json.dumps(patcher))
dev["patcher"]["project"] = {"version": 1, "creationdate": 3590052493, "modificationdate": 3590052493,
                             "viewrect": [0, 0, 300, 500], "autoorganize": 1, "hideprojectwindow": 1,
                             "showdependencies": 1, "autolocalize": 0, "contents": {"patchers": {}},
                             "layout": {}, "searchpath": {}, "detailsvisible": 0,
                             "amxdtype": 1633771873, "readonly": 0, "devpathtype": 0, "devpath": ".",
                             "sortmode": 0, "viewmode": 0}
data = json.dumps(dev, ensure_ascii=False).encode("utf8") + b"\x00"
amxd = (b"ampf" + struct.pack("<I", 4) + b"aaaa" + b"meta" + struct.pack("<I", 4) + b"\x00" * 4 +
        b"ptch" + struct.pack("<I", len(data)) + data)
amxd_path = os.path.join(os.path.dirname(out), "Live Sample Swapper.amxd")
with open(amxd_path, "wb") as f:
    f.write(amxd)
print(amxd_path, len(amxd), "bytes")
