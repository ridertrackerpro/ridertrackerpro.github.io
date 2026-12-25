/*
 * lss.js — CarbonSwapper · core (browser, stato, Live API)
 * Max for Live · [js lss.js] · 1 inlet · 7 outlets
 *
 * Divisione dei compiti
 *   gen~ lss_engine  -> TUTTO cio' che e' tempo-critico: trigger (posizione clip
 *                       o transient), playback, inviluppi, crossfade. Sample-accurate.
 *   lss.js (qui)     -> browser, ricerca, caricamento buffer A/B, parametri,
 *                       Live API (posizioni clip, Simpler, sostituzione finale).
 *   Il js gira nel thread a bassa priorita': non tocca mai il timing audio.
 *
 * Flusso
 *   cerca / scorri -> select -> buffer inattivo caricato -> waveform + preview
 *   immediata, nello stesso punto in cui suona l'originale -> regoli Start /
 *   Length / Fade sulla waveform -> REPLACE (commit) oppure freccia giu' (next).
 *
 * Messaggi in ingresso
 *   names <A> <B> <R> <HITS>   nomi reali dei buffer~ (prefisso --- risolto)
 *   init                       da live.thisdevice (Live API pronta)
 *   folder <path> | drop <path> | parent | enter | rescan
 *   refresh                    ricalcola subito le hit CLIPS (unico modo: niente piu' tracciamento automatico)
 *   (posizione CLIPS: songtime/playing arrivano via property observer su
 *   current_song_time/is_playing, impostati in observe() - non piu' un
 *   messaggio in ingresso, vedi li' sotto)
 *   search <testo...> | clearsearch
 *   next | prev | select <i> | key <code>
 *   audition | replace | revert
 *   engine <0|1|2>             0 = CLIPS (posizioni clip) · 1 = FOLLOW (transient) · 2 = SIMPLER
 *   lenmode <0|1|2>            0 = FULL · 1 = MATCH (durata originale) · 2 = SET (Length)
 *   scope <0|1|2>              0 = LOOP · 1 = SAMPLE · 2 = TRACK   (preview CLIPS e commit)
 *   compare <0|1>              A/B: 1 = ascolta l'originale
 *   gain <dB> | pitch <st> | start <ms> | length <ms> | fadein <ms> | fade <ms> | dry <dB>
 *   autoplay <0|1> | volmatch <0|1> | autogain <lin> (dal gen~) | keyfollow <0|1>
 *   wstart | wend | wfadein | wfade <ms-file> | wfull      drag dalla waveform
 *   overlay <0|1>              waveform originale sovrapposta (solo su richiesta)
 *   playpos <ms> (dal gen~)    posizione di riproduzione -> lineetta sulla waveform
 *   wavesizecycle              bang: Full -> Mini -> Hide -> Full (zona waveform)
 *   fav | favonly <0|1>        preferiti ★ (file lss_favorites.json accanto al device)
 *   undo | redo                undo/redo multilivello dei Replace
 *   presetsave <path> | presetload <path>   preset JSON (savedialog / opendialog)
 *   thresh | hold | release <v> copia dei dial del detector (per i preset)
 *   restore <path> <i>         da pattr (stato salvato nel Live set)
 */

autowatch = 1;
inlets = 1;
outlets = 7;

var OUT_GEN = 0, OUT_MENU = 1, OUT_LIST = 2, OUT_DISP = 3, OUT_MIX = 4,
    OUT_STATE = 5, OUT_WAVE = 6;

setinletassist(0, "commands");
setoutletassist(OUT_GEN, "to gen~ engine (params)");
setoutletassist(OUT_MENU, "to umenu");
setoutletassist(OUT_LIST, "to jsui list");
setoutletassist(OUT_DISP, "display: index / name / path / info / status / phase / dial_*");
setoutletassist(OUT_MIX, "dry / wet gains");
setoutletassist(OUT_STATE, "state -> pattr");
setoutletassist(OUT_WAVE, "to jsui waveform");

// ------------------------------------------------------------------ config
var AUDIO_EXT = { wav: 1, wave: 1, aif: 1, aiff: 1, aifc: 1, flac: 1 };
var MAX_DEPTH = 8;            // profondita' massima per ricerca / Sub
var KILL_FADE_MS = 4;         // le voci sfumano in 3 ms (gen~), poi si ricarica
var SIMPLER_COALESCE_MS = 25;
var KEY_UP = [30, 63232], KEY_DOWN = [31, 63233],
    KEY_LEFT = [28, 63234], KEY_RIGHT = [29, 63235], KEY_ENTER = [13, 3], KEY_SPACE = [32];

var ENGINE_CLIPS = 0, ENGINE_FOLLOW = 1, ENGINE_SIMPLER = 2;
var LEN_FULL = 0, LEN_MATCH = 1, LEN_SET = 2;
var SCOPE_LOOP = 0, SCOPE_SAMPLE = 1, SCOPE_TRACK = 2;

// ------------------------------------------------------------------ state
var files = [];               // view: [{type:'dir'|'file', name, display, path, sys}]
var idx = -1;
var folderPath = "";
var bufNames = ["lssA", "lssB", "lssR", "lssHits", "lssP", "lssO"];   // A/B, render, hits, pitch, originale
var active = -1;              // buffer attivo (0/1), -1 = nessuno
var loading = -1;
var pendingIdx = -1;
var meta = { len: 0, chans: 1, sr: 44100 };
var p = { gain: 0, pitch: 0, start: 0, length: 1, lenmode: LEN_FULL, fadein: 0, fade: 0,
          dry: -70, engine: ENGINE_CLIPS, compare: 0, autoplay: 0,
          scope: SCOPE_LOOP, volmatch: 0, autog: 1, keyfollow: 0,
          thresh: -24, hold: 15, release: 40, favonly: 0, overlay: 0, wblur: 40, wmix: 45 };
var phase = "idle";           // idle | preview | committed
var ready = false;
var pendingRestore = null;
var lastState = "";
var killId = 0, audId = 0, hitsId = 0;

var simplerId = 0, simplerOriginal = "", simplerTask = null;
var observers = [];

var loadTask = new Task(doLoad, this);
var pollTask = new Task(checkLoaded, this);
var hitsTask = new Task(rebuildHits, this);
var pollCount = 0;

// posizione assoluta del brano (CLIPS): l'avanzamento sample-per-sample ora
// viene da plugphasor~ (segnale nel patch, in3 di gen~) - l'oggetto Max per
// Live dedicato a questo, sample-accurate, che non dipende da nessun
// messaggio. songtime/playing restano utili solo come ANCORA (a quale beat
// intero siamo) per correggere un salto vero (play/loop/locate), tramite un
// property observer LiveAPI su current_song_time/is_playing (vedi observe()
// piu' sotto) - mai per l'avanzamento normale, che resta nel segnale. Tentativi
// precedenti (phasor~ @lock, plugsync~, un contatore libero riallineato da
// polling o solo dall'observer) sono tutti falliti perche' dipendevano da un
// meccanismo a messaggi anche per l'avanzamento, troppo raro o dal thread
// sbagliato (un [metro 30] che chiamava LiveAPI dallo scheduler thread dava
// "get: no valid object set" in console). Vedi lss_engine.genexpr.

var HITS_CAP = 256, hitsSized = false;
var dbgLastSongtime = 0, dbgLastPlaying = 0, hitsCount = 0, dbgCount = 0;

// ================================================================ lifecycle
function names(a, b, r, h, pa, o) {
    bufNames = [String(a), String(b), String(r), String(h), String(pa || "lssP"), String(o || "lssO")];
}

// capacita' della versione di Live: Replace automatico (create_audio_clip) da 12.2,
// motore Simpler (replace_sample) da 12.4. Su Live 11 la device resta pienamente
// usabile in preview; Replace renderizza i WAV pronti da trascinare.
var liveVer = { major: 0, minor: 0 }, canCreateClip = false, canReplaceSample = false;

function detectLive() {
    var app = new LiveAPI("live_app");
    liveVer.major = Number(firstAtom(app.call("get_major_version"))) || 0;
    liveVer.minor = Number(firstAtom(app.call("get_minor_version"))) || 0;
    var v = liveVer.major * 100 + liveVer.minor;
    canCreateClip = v >= 1202;
    canReplaceSample = v >= 1204;
}

function init() {
    ready = true;
    detectLive();
    gen("bufA", bufNames[0]);
    gen("bufB", bufNames[1]);
    gen("hits", bufNames[3]);
    gen("mode", p.engine === ENGINE_FOLLOW ? 1 : 0);
    gen("ready", 0);
    pushParams();
    updateMix();
    outlet(OUT_DISP, "ablabel", p.compare ? "A · ORIGINAL" : "B · NEW");
    outlet(OUT_DISP, "wavesizelabel", WAVESIZE_LABELS[wavesize]);
    observe();
    loadFavorites();
    rebuildHits();
    if (pendingRestore) {
        var r = pendingRestore;
        pendingRestore = null;
        restore(r[0], r[1]);
    } else {
        refreshDisplay();
    }
    applyDefaultFolder(0);
}

// la cartella predefinita salvata vince su qualsiasi stato ripristinato non valido/vuoto
var defaultTask = null;
function dirHasContent(d) {
    if (!d) return false;
    try { var f = new Folder(d); var n = f.count; f.close(); return n > 0; } catch (e) { return false; }
}
function applyDefaultFolder(tries) {
    if (folderPath && dirHasContent(folderPath)) return;
    var pf = loadPrefs();
    if (validDir(pf) && dirHasContent(pf)) { openFolder(pf, null); return; }
    if (!devDir() && tries < 10) {                 // filepath del device non ancora disponibile: riprova
        if (!defaultTask) defaultTask = new Task(applyDefaultFolder, this);
        defaultTask.arguments = [tries + 1];
        defaultTask.schedule(500);
    }
}

function loadbang() { refreshDisplay(); }   // Live API non ancora pronta: aspetta "init"

function gen(name, v) { outlet(OUT_GEN, name, v); }

// osserva aggiunta/rimozione clip, loop e tempo (poche property, costo trascurabile).
// Niente piu' observer per-clip: su richiesta di Marco il tracciamento automatico
// di spostamenti/ritagli e' stato tolto del tutto (costava reattivita' dell'interfaccia
// di Live). Quando sposta o riordina i sample sulla traccia originale usa il
// pulsante Refresh.
function observe() {
    observers = [];
    var cb = function () { hitsTask.cancel(); hitsTask.schedule(150); };
    var t = new LiveAPI(cb, "this_device canonical_parent");
    t.property = "arrangement_clips";
    observers.push(t);
    var props = ["loop", "loop_start", "loop_length", "tempo"];
    for (var i = 0; i < props.length; i++) {
        var o = new LiveAPI(cb, "live_set");
        o.property = props[i];
        observers.push(o);
    }
    // posizione CLIPS: current_song_time/is_playing via observer (non piu' a
    // polling con [metro], vedi nota sopra bcpoll piu' in alto nel file) - il
    // callback di un observer LiveAPI riceve UN array [nome_proprieta, valore],
    // non il valore nudo (es. ["current_song_time", 12.5]), quindi si legge a[1]
    // dopo aver controllato a[0] (puo' arrivare anche un primo "id" a parte).
    var posCb = function (a) {
        if (a && a[0] === "current_song_time") {
            dbgLastSongtime = Number(a[1]); dbgCount++;
            gen("songtime", dbgLastSongtime);
        }
    };
    var posObs = new LiveAPI(posCb, "live_set");
    posObs.property = "current_song_time";
    observers.push(posObs);
    var playCb = function (a) {
        if (a && a[0] === "is_playing") {
            dbgLastPlaying = Number(a[1]) ? 1 : 0;
            gen("playing", dbgLastPlaying);
        }
    };
    var playObs = new LiveAPI(playCb, "live_set");
    playObs.property = "is_playing";
    observers.push(playObs);
    // l'observer scatta solo al CAMBIAMENTO: se il device si carica a trasporto
    // gia' avviato, senza una lettura iniziale gen~ resterebbe a songtime/playing
    // 0 finche' non arriva il primo cambiamento. Si legge quindi subito una volta.
    dbgLastSongtime = Number(firstAtom(posObs.get("current_song_time"))) || 0;
    dbgLastPlaying = Number(firstAtom(playObs.get("is_playing"))) ? 1 : 0;
    gen("songtime", dbgLastSongtime);
    gen("playing", dbgLastPlaying);
}

// pulsante "Refresh": ricalcola subito le hit CLIPS (unico modo per aggiornarle
// dopo uno spostamento/ritaglio di clip che non cambi il numero totale di clip)
function refresh() { hitsTask.cancel(); rebuildHits(); }

// ================================================================ folder / browser
// Modello: "level" = contenuto della cartella corrente (sottocartelle + file);
// "deep" = tutti i file audio sotto la cartella (cache, per ricerca / Sub).
// "view" = cio' che la lista mostra ora (level, deep o deep filtrato dalla ricerca).
var levelList = [];
var deepCache = null;
var query = "";

// percorso plausibile: scarta "none", "0", vuoto (stato salvato dell'istanza nuova)
function validDir(s) {
    s = String(s || "").replace(/^\s+|\s+$/g, "");
    if (!s || s === "none" || s === "0" || s === "<none>") return false;
    return s.indexOf("/") >= 0 || s.indexOf("\\") >= 0 || s.indexOf(":") >= 0;
}
function folder(path) {
    var s = arrayfromargs(arguments).join(" ");
    if (!validDir(s)) return;
    openFolder(s, null);
    savePrefs(normDir(s));
}

function drop(path) {
    var s = normDir(arrayfromargs(arguments).join(" "));   // il drop puo' arrivare con "\" (Windows)
    if (!validDir(s)) return;
    if (isAudio(s)) { openFolder(parentOf(s), baseName(s)); savePrefs(parentOf(s)); }   // file -> cartella + selezione
    else { openFolder(s, null); savePrefs(s); }
}

function rescan() {
    if (folderPath) { var keep = currentPath(); deepCache = null; openFolder(folderPath, null, keep); }
    rescanindex();
}

function parent() {
    if (!folderPath) return;
    var par = parentOf(folderPath);
    if (par && par !== folderPath) openFolder(par, null, folderPath);
}

function enter() {
    var e = files[idx];
    if (!e) return;
    if (e.type === "dir") toggle(idx);
    else audition();
}

function search() {
    var a = arrayfromargs(arguments);
    if (a.length && (a[0] === "text" || a[0] === "bang")) a.shift();   // formati di uscita di textedit
    query = a.join(" ").replace(/^\s+|\s+$/g, "");
    rebuildView(currentPath());
}

function clearsearch() {
    query = "";
    outlet(OUT_DISP, "searchclear");
    rebuildView(currentPath());
}

function openFolder(dir, selectName, selectPath) {
    dir = normDir(dir);
    if (dir !== folderPath) expanded = {};
    treeCache = {};
    folderPath = dir;
    deepCache = null;
    ixEnsure(dir);
    levelList = [];
    scanLevel(dir, levelList);
    if (selectName) selectPath = joinPath(dir, selectName);
    rebuildView(selectPath);
}

var expanded = {}, treeCache = {};
function levelOf(dir) {
    if (!treeCache[dir]) { var l = []; scanLevel(dir, l); treeCache[dir] = l; }
    return treeCache[dir];
}
function buildTree(lvl, depth, out) {
    for (var i = 0; i < lvl.length; i++) {
        var e = lvl[i];
        e.depth = depth;
        if (e.type === "dir") {
            e.expanded = !!expanded[e.path];
            out.push(e);
            if (e.expanded) buildTree(levelOf(e.path), depth + 1, out);
        } else {
            e.expanded = false;
            out.push(e);
        }
    }
}
// freccetta: apre/chiude una cartella senza cambiare livello
function toggle(i) {
    i = Math.floor(i);
    var e = files[i];
    if (!e || e.type !== "dir") return;
    expanded[e.path] = !expanded[e.path];
    rebuildView(e.path);
}

function rebuildView(selectPath) {
    var view;
    if (query) {
        // stile Ableton: nella cartella corrente, si vedono solo le sottocartelle
        // che contengono (anche in profondita') almeno un file corrispondente, piu'
        // i file corrispondenti stessi (con percorso relativo) - non un elenco
        // piatto di tutto quello che matcha ovunque sul disco.
        var terms = query.toLowerCase().split(/\s+/);
        var matchFn = function (hay) {
            var h = hay.toLowerCase();
            for (var t = 0; t < terms.length; t++) if (h.indexOf(terms[t]) < 0) return false;
            return true;
        };
        var matchedFiles = [];
        var deep = getDeep();
        for (var i = 0; i < deep.length; i++) if (matchFn(deep[i].hay || deep[i].display)) matchedFiles.push(deep[i]);
        var matchDirs = [];
        for (var di = 0; di < levelList.length; di++) {
            if (levelList[di].type !== "dir") continue;
            var prefix = levelList[di].path + "/";
            for (var m = 0; m < matchedFiles.length; m++) {
                if (matchedFiles[m].path.indexOf(prefix) === 0) { matchDirs.push(levelList[di]); break; }
            }
        }
        view = matchDirs.concat(matchedFiles);
    } else if (p.favonly) {
        view = getDeep().slice(0);
    } else {
        // albero come il browser di Ableton: cartelle con freccetta che si
        // espandono inline (anche annidate), file dentro con rientro
        view = [];
        buildTree(levelList, 0, view);
    }
    if (p.favonly) {
        var fv = [];
        for (var q = 0; q < view.length; q++) if (view[q].type === "file" && favs[view[q].path]) fv.push(view[q]);
        view = fv;
    }
    files = view;
    relist();

    var start = -1;
    for (var j = 0; j < files.length; j++) {
        if (selectPath && files[j].path === selectPath) { start = j; break; }
    }
    if (start < 0) start = firstFileIndex();
    if (!files.length) {
        idx = -1;
        status(query ? "No match for “" + query + "”" : p.favonly ? "No favorites here yet" : "Empty folder");
        refreshDisplay(); saveState();
        return;
    }
    status(query ? (fileCount() + " match" + (fileCount() !== 1 ? "es" : "")) :
           p.favonly ? (fileCount() + " favorite" + (fileCount() !== 1 ? "s" : "")) : "");
    idx = -1;                       // forza il caricamento della nuova selezione
    select(start < 0 ? 0 : start);
}

// invia la lista alla UI con i flag: 1 = preferito ★ · 2 = gia' usato su questa traccia
function relist() {
    outlet(OUT_MENU, "clear");
    outlet(OUT_LIST, "clear");
    for (var k = 0; k < files.length; k++) {
        var label = (files[k].type === "dir" ? "▸ " : "") + files[k].display;
        outlet(OUT_MENU, "append", label);
        var inTree = !query && !p.favonly;
        outlet(OUT_LIST, "add", files[k].type === "dir" ? 1 : 0, flagsOf(files[k]),
               inTree ? (files[k].depth || 0) : 0, (inTree && files[k].expanded) ? 1 : 0, files[k].display);
    }
    outlet(OUT_LIST, "done");
    if (idx >= 0) outlet(OUT_LIST, "current", idx);
}

function flagsOf(e) {
    if (e.type !== "file") return 0;
    return (favs[e.path] ? 1 : 0) | (isUsed(e) ? 2 : 0);
}

// ---------------- INDICE persistente (ricerca veloce, scansione in background a blocchi)
// ix.root = cartella indicizzata (salvata in lss_prefs.json), ix.rels = percorsi relativi
// (indice in memoria + lss_index.json accanto al device). Mai scansioni sincrone del disco.
var ix = { root: "", rels: [], done: false, b: null, n: 0, lastView: 0, lastSave: 0 };
var ixTask = null, deepKey = "";
var IX_BUDGET_MS = 25, IX_STALE_MS = 24 * 3600 * 1000, IX_MAX_RESULTS = 400;

function devDir() {
    var dev = String(this.patcher && this.patcher.filepath || "");
    return dev ? dev.substring(0, dev.lastIndexOf("/")) : "";
}
function ixFile() { var d = devDir(); return d ? d + "/lss_index.json" : ""; }
function prefsFile() { var d = devDir(); return d ? d + "/lss_prefs.json" : ""; }

function loadPrefs() {
    var fp = prefsFile(); if (!fp) return "";
    var txt = readText(fp); if (!txt) return "";
    try { var o = JSON.parse(txt); return (o && o.folder) ? String(o.folder) : ""; } catch (e) { return ""; }
}
function savePrefs(dir) { var fp = prefsFile(); if (fp && validDir(dir)) writeText(fp, JSON.stringify({ version: 1, folder: dir })); }

function underRoot(dir) { return ix.root && (dir === ix.root || dir.indexOf(ix.root + "/") === 0); }

// assicura un indice per la cartella: lo carica da disco o lo costruisce in background
function ixEnsure(dir) {
    if (underRoot(dir)) return;
    var loaded = false;
    var fp = ixFile();
    var txt = fp ? readText(fp) : "";
    if (txt) {
        try {
            var o = JSON.parse(txt);
            if (o && o.root && o.rels && (dir === o.root || dir.indexOf(o.root + "/") === 0)) {
                ix.root = o.root; ix.rels = o.rels; loaded = true; deepCache = null;
                if (o.done === false && o.queue) {                // indicizzazione interrotta (chiuso Live): riprende da dove era
                    ix.done = false; ix.n = o.rels.length;
                    ix.b = { root: o.root, rels: o.rels, queue: o.queue, quiet: false };
                    if (!ixTask) ixTask = new Task(ixStep, this);
                    ixTask.cancel(); ixTask.schedule(50);
                } else {
                    ix.done = true; ix.b = null;
                    if (!o.ts || Date.now() - o.ts > IX_STALE_MS) ixStart(ix.root, true);     // vecchio: aggiorna in silenzio
                }
            }
        } catch (e) {}
    }
    if (!loaded) { ix.root = dir; ix.rels = []; ix.done = false; deepCache = null; ixStart(dir, false); }
}
function ixStart(root, quiet) {
    ix.b = { root: root, rels: [], queue: [{ dir: root, rel: "", depth: 0 }], quiet: !!quiet };
    ix.n = 0;
    if (!ixTask) ixTask = new Task(ixStep, this);
    ixTask.cancel(); ixTask.schedule(5);
}
function ixStep() {
    var b = ix.b; if (!b) return;
    var t0 = Date.now();
    while (b.queue.length && Date.now() - t0 < IX_BUDGET_MS) {
        var q = b.queue.pop();
        var f = new Folder(q.dir);
        f.reset();
        while (!f.end) {
            var n = f.filename;
            if (n && n.charAt(0) !== ".") {
                if (f.filetype === "fold") { if (q.depth < MAX_DEPTH) b.queue.push({ dir: joinPath(q.dir, n), rel: q.rel + n + "/", depth: q.depth + 1 }); }
                else if (isAudio(n)) b.rels.push(q.rel + n);
            }
            f.next();
        }
        f.close();
    }
    ix.n = b.rels.length;
    if (!b.queue.length) {                                     // finito: scambia e salva
        ix.root = b.root; ix.rels = b.rels; ix.done = true; ix.b = null; deepCache = null;
        var fp = ixFile();
        if (fp && ix.rels.length && validDir(ix.root)) writeText(fp, JSON.stringify({ version: 1, root: ix.root, ts: Date.now(), rels: ix.rels }));
        if (!b.quiet) status("Indexed " + ix.rels.length + " samples");
        if (query) rebuildView(currentPath());
        return;
    }
    if (!b.quiet) {
        status("Indexing… " + ix.n + " files");
        if (!ix.done) { ix.root = b.root; ix.rels = b.rels; }      // ricerca parziale mentre si indicizza
        if (Date.now() - (ix.lastSave || 0) > 8000) {              // salva i progressi: riprende dopo chiusura di Live
            ix.lastSave = Date.now();
            var pfp = ixFile();
            if (pfp && !ix.done) writeText(pfp, JSON.stringify({ version: 1, root: b.root, ts: Date.now(), done: false, queue: b.queue, rels: b.rels }));
        }
        if (query && Date.now() - ix.lastView > 1200) { ix.lastView = Date.now(); deepCache = null; rebuildView(currentPath()); }
    }
    ixTask.schedule(12);
}
function rescanindex() { if (ix.root || folderPath) { ixStart(ix.root || folderPath, false); status("Rescanning index…"); } }

function getDeep() {
    var key = folderPath + "|" + ix.rels.length + "|" + (ix.done ? 1 : 0);
    if (deepCache && deepKey === key) return deepCache;
    deepCache = [];
    deepKey = key;
    if (!underRoot(folderPath)) return deepCache;
    var pre = (folderPath === ix.root) ? "" : folderPath.substring(ix.root.length + 1) + "/";
    for (var i = 0; i < ix.rels.length; i++) {
        var rel = ix.rels[i];
        if (pre && rel.indexOf(pre) !== 0) continue;
        var sub = pre ? rel.substring(pre.length) : rel;
        var full = joinPath(ix.root, rel);
        var nm = sub.substring(sub.lastIndexOf("/") + 1);
        var par = sub.lastIndexOf("/") > 0 ? sub.substring(0, sub.lastIndexOf("/")) : "";
        par = par.substring(par.lastIndexOf("/") + 1);
        deepCache.push({ type: "file", name: nm, display: stripExt(nm) + (par ? "  ·  " + par : ""), hay: stripExt(sub), path: full, sys: toSystemPath(full) });
    }
    deepCache.sort(function (a, b) { return natcmp(a.display, b.display); });
    return deepCache;
}

function scanLevel(dir, out) {
    var dirs = [], fl = [];
    var f = new Folder(dir);
    f.reset();
    while (!f.end) {
        var n = f.filename;
        if (n && n.charAt(0) !== ".") {
            var full = joinPath(dir, n);
            if (f.filetype === "fold") dirs.push({ type: "dir", name: n, display: n, path: full, sys: toSystemPath(full) });
            else if (isAudio(n)) fl.push({ type: "file", name: n, display: stripExt(n), path: full, sys: toSystemPath(full) });
        }
        f.next();
    }
    f.close();
    dirs.sort(function (a, b) { return natcmp(a.display, b.display); });
    fl.sort(function (a, b) { return natcmp(a.display, b.display); });
    for (var i = 0; i < dirs.length; i++) out.push(dirs[i]);
    for (var j = 0; j < fl.length; j++) out.push(fl[j]);
}

function scanDeep(dir, rel, depth, out) {
    var subs = [];
    var f = new Folder(dir);
    f.reset();
    while (!f.end) {
        var n = f.filename;
        if (n && n.charAt(0) !== ".") {
            if (f.filetype === "fold") {
                if (depth < MAX_DEPTH) subs.push(n);
            } else if (isAudio(n)) {
                var full = joinPath(dir, n);
                out.push({ type: "file", name: n, display: rel + stripExt(n), path: full, sys: toSystemPath(full) });
            }
        }
        f.next();
    }
    f.close();
    for (var i = 0; i < subs.length; i++) scanDeep(joinPath(dir, subs[i]), rel + subs[i] + "/", depth + 1, out);
}

function currentPath() { return (idx >= 0 && files[idx]) ? files[idx].path : null; }
function firstFileIndex() { for (var i = 0; i < files.length; i++) if (files[i].type === "file") return i; return -1; }
function fileCount() { var n = 0; for (var i = 0; i < files.length; i++) if (files[i].type === "file") n++; return n; }
function fileOrdinal(i) { var n = 0; for (var k = 0; k <= i && k < files.length; k++) if (files[k].type === "file") n++; return n; }

// ================================================================ navigation
function next() { if (files.length) select((idx + 1) % files.length); }
function prev() { if (files.length) select((idx - 1 + files.length) % files.length); }

function select(i) {
    i = Math.floor(i);
    if (!files.length || i < 0 || i >= files.length) return;
    var changed = (i !== idx);
    idx = i;
    // UI subito, prima del caricamento: la navigazione deve sembrare istantanea
    outlet(OUT_MENU, "set", idx);
    outlet(OUT_LIST, "current", idx);
    refreshDisplay();
    saveState();
    outlet(OUT_DISP, "dial_fav", (files[idx].type === "file" && favs[files[idx].path]) ? 1 : 0);
    if (files[idx].type === "dir") return;            // cartella: solo evidenziata
    if (!changed && phase !== "idle" && active >= 0 && pendingIdx < 0) return;

    phase = "preview";
    if (p.compare) setCompare(0);                     // scorrere = voler sentire il candidato
    if (p.engine === ENGINE_SIMPLER) scheduleSimpler();
    killVoices();                                     // fade 3 ms, poi buffer inattivo
    pendingIdx = idx;
    loadTask.cancel();
    loadTask.schedule(KILL_FADE_MS);
    updateMix();
}

function leftKey() {
    var e = files[idx];
    if (e && e.type === "dir" && e.expanded) { toggle(idx); return; }       // chiude la cartella
    if (e && !query && !p.favonly && e.depth > 0) {                          // sale alla cartella che la contiene
        var pp = parentOf(e.path);
        for (var k = idx - 1; k >= 0; k--) if (files[k].path === pp) { select(k); return; }
    }
    parent();
}

// su/giu' = scorri · destra/invio = entra (o ascolta) · sinistra = su di livello · spazio = A/B
function key(code) {
    if (inList(code, KEY_UP)) prev();
    else if (inList(code, KEY_DOWN)) next();
    else if (inList(code, KEY_RIGHT) || inList(code, KEY_ENTER)) enter();
    else if (inList(code, KEY_LEFT)) leftKey();
    else if (inList(code, KEY_SPACE)) setCompare(p.compare ? 0 : 1);   // A/B istantaneo
    else if (code === 102 || code === 70) fav();                         // F = preferito
}

// ================================================================ buffer A/B
// Il candidato si carica sempre nel buffer NON in uso: le hit che arrivano
// durante il caricamento suonano ancora il precedente, mai un buffer a meta'.
function doLoad() {
    if (pendingIdx < 0 || !files[pendingIdx] || files[pendingIdx].type !== "file") return;
    var target = (active === 0) ? 1 : 0;
    var b = new Buffer(bufNames[target]);
    b.send("sizeinsamps", 0);                    // framecount 0 = "non ancora caricato"
    b.send("replace", files[pendingIdx].path);   // resize + canali del file
    loading = target;
    pendingIdx = -1;
    pollCount = 0;
    checkLoaded();
}

function checkLoaded() {
    if (loading < 0) return;
    var b = new Buffer(bufNames[loading]);
    if (b.framecount() > 0) commitBuffer(b);
    else if (pollCount++ < 60) pollTask.schedule(5);
    else { status("Cannot read file"); loading = -1; }
}

function commitBuffer(b) {
    active = loading;
    loading = -1;
    meta.len = b.length();
    meta.chans = b.channelcount();
    meta.sr = b.framecount() / Math.max(0.001, meta.len / 1000);
    gen(active === 0 ? "psrca" : "psrcb", meta.sr);
    gen("active", active);
    gen("ready", 1);
    zv.off = 0; zv.span = 0; applyRange();                       // corsa manopole Start/End = vista (tutto il sample, o la parte zoomata)
    if (p.start >= meta.len) { p.start = 0; outlet(OUT_DISP, "dial_start", 0); }
    outlet(OUT_WAVE, "buffer", bufNames[active]);
    pushParams();
    refreshDisplay();
    if (pendingIdx >= 0) { loadTask.cancel(); loadTask.schedule(0); return; }  // altro input nel frattempo
    if (p.autoplay) audition();
}

function killVoices() { gen("killid", ++killId); }

function audition() {
    if (p.engine === ENGINE_SIMPLER) { simplerAudition(); return; }
    if (active >= 0) gen("audid", ++audId);
}

// ================================================================ forma del suono
// Tempi "out" = ms in uscita (dopo il pitch) · tempi "src" = ms nel file.
//   start  = inizio nel file (src) · L = durata in uscita
//   fi, fo = fade-in / fade-out in uscita; fo termina esattamente a L
function shapeFor(Lreq, extraSemi) {
    var rate = Math.pow(2, (p.pitch + (extraSemi || 0)) / 12);
    var start = Math.max(0, Math.min(p.start, Math.max(0, meta.len - 1)));
    var durFull = Math.max(1, (meta.len - start) / rate);
    var L = (Lreq === null || Lreq === undefined) ? durFull : Math.max(1, Math.min(durFull, Lreq));
    var fi = Math.min(Math.max(p.fadein, 0.5), L);
    var fo = Math.min(Math.max(p.fade, 0), L - fi);
    return { rate: rate, start: start, dur: durFull, L: L, fi: fi, fo: fo, endPos: start + L * rate };
}

function shape() { return shapeFor(p.lenmode === LEN_SET ? p.length * 1000 : null); }

function pushParams() {
    gen("pstart", p.start);
    gen("ppitch", Math.pow(2, p.pitch / 12));
    gen("plen", p.lenmode === LEN_SET ? p.length * 1000 : -1);
    gen("pfi", Math.max(0.5, p.fadein));
    gen("pfo", p.fade);
    gen("pgain", dbtoa(p.gain));
    gen("match", p.lenmode === LEN_MATCH ? 1 : 0);
    pushWave();
}

function pushWave() {
    if (active < 0) return;
    var s = shape();
    // in MATCH la regione mostra la durata della prima clip bersaglio (se nota)
    var end = s.endPos;
    if (p.lenmode === LEN_MATCH && matchPreviewMs > 0) end = s.start + Math.min(s.dur, matchPreviewMs) * s.rate;
    outlet(OUT_WAVE, "region", s.start, end, s.fi * s.rate, s.fo * s.rate, meta.len, p.lenmode);
}

// ================================================================ parametri
function gain(v) { p.gain = v; pushParams(); }
function pitch(v) { p.pitch = v; pushParams(); refreshDisplay(); }
function keepEnd(newStart) {      // Start ed End indipendenti: in modo Set il punto di fine resta fermo
    if (p.lenmode === LEN_SET) {
        var s0 = shape(), endAbs = s0.endPos;
        newStart = Math.min(newStart, Math.max(0, endAbs - 1));   // Start non supera mai End (e non lo spinge)
        if (newStart !== p.start) outlet(OUT_DISP, "dial_start", newStart);
        p.start = Math.max(0, newStart);
        var s1 = shape();
        p.length = Math.max(1, (endAbs - s1.start) / s1.rate) / 1000;
    } else p.start = Math.max(0, newStart);
}
function start(v) { if (clampEcho(v, p.start)) return; keepEnd(v); pushParams(); refreshDisplay(); }
var zv = { off: 0, span: 0, lo: 0, hi: 0 };
function clampEcho(v, cur) {   // il dial, se la corsa cambia e il valore esce, riemette il bordo: non e' un'azione dell'utente
    return (cur < zv.lo - 0.5 || cur > zv.hi + 0.5) && (Math.abs(v - zv.lo) < 1.5 || Math.abs(v - zv.hi) < 1.5);
}
function applyRange() {
    var lo = zv.span > 0 ? zv.off : 0, hi = zv.span > 0 ? zv.off + zv.span : Math.max(1, meta.len);
    zv.lo = lo; zv.hi = hi;
    outlet(OUT_DISP, "range", lo, hi);
    if (meta.len > 0) { outlet(OUT_DISP, "dial_start", p.start); outlet(OUT_DISP, "dial_length", Math.round(shape().endPos)); }
}
function zoomview(off, span) { /* la corsa delle manopole NON segue lo zoom (il dial manteneva la posizione normalizzata e falsava i valori): la precisione fine si ottiene con lo zoom e le linee nella waveform */ }
function length(v) {
    if (meta.len > 0 && clampEcho(v, shape().endPos)) return;
    if (meta.len > 0 && Math.abs(v - shape().endPos) < 1.5) return;   // eco del range/set: non cambiare modo ne' valori
    wend(v);
}   // dial = End (punto di fine in ms del file, come Simpler)
function fadein(v) { p.fadein = Math.max(0, v); pushParams(); }
function fade(v) { p.fade = Math.max(0, v); pushParams(); }
function dry(v) { p.dry = v; updateMix(); }
function autoplay(v) { p.autoplay = v ? 1 : 0; }
function thresh(v) { p.thresh = v; }       // il gen~ riceve i dial direttamente: qui solo per i preset
function hold(v) { p.hold = v; }
function release(v) { p.release = v; }
function keyfollow(v) { p.keyfollow = v ? 1 : 0; rebuildHits(); }
function volmatch(v) { p.volmatch = v ? 1 : 0; gen("automatch", p.volmatch); if (!v) autogain(1); }
// dal gen~ (snapshot~): guadagno di Match Vol, usato anche dal render del Replace
function autogain(v) {
    p.autog = p.volmatch ? v : 1;
    outlet(OUT_DISP, "autogain", p.volmatch ? fmtDb(20 * Math.log(Math.max(p.autog, 1e-6)) / Math.LN10) : "");
}
function fmtDb(db) { return (db >= 0 ? "+" : "") + db.toFixed(1) + " dB"; }
function scope(v) { p.scope = clampInt(v, 0, 2); rebuildHits(); }
function lenmode(v) { p.lenmode = clampInt(v, 0, 2); pushParams(); refreshDisplay(); }

function compare(v) { setCompare(v ? 1 : 0); }
function setCompare(v) {
    p.compare = v;
    if (p.engine === ENGINE_SIMPLER && simplerId) {
        if (v && simplerOriginal) simplerLoad(simplerOriginal);
        else if (!v && idx >= 0 && phase === "preview" && files[idx].type === "file") simplerLoad(files[idx].sys);
    }
    outlet(OUT_DISP, "dial_compare", v);
    outlet(OUT_DISP, "ablabel", v ? "A · ORIGINAL" : "B · NEW");
    outlet(OUT_WAVE, "ab", v);
    updateMix();
    refreshDisplay();
}

function engine(v) {
    var e = clampInt(v, 0, 2);
    if (e === p.engine) return;
    if (p.engine === ENGINE_SIMPLER && phase === "preview") revert();   // lascia il Simpler pulito
    p.engine = e;
    gen("mode", e === ENGINE_FOLLOW ? 1 : 0);
    killVoices();
    if (e === ENGINE_SIMPLER) {
        if (!canReplaceSample) status("Simpler engine needs Live 12.4+ — use Follow on MIDI tracks");
        else findSimpler();
    }
    if (phase === "committed") phase = "idle";
    updateMix();
    refreshDisplay();
}

// ----- dalla waveform (drag): valori in ms-file, convertiti in parametri
function wstart(ms) {
    keepEnd(ms);
    outlet(OUT_DISP, "dial_start", p.start);
    pushParams(); refreshDisplay();
}
function wend(ms) {
    var s = shape();
    p.length = Math.max(1, (ms - s.start) / s.rate) / 1000;
    if (p.lenmode !== LEN_SET) { p.lenmode = LEN_SET; outlet(OUT_DISP, "dial_lenmode", LEN_SET); }
    pushParams(); refreshDisplay();
}
function wfadein(ms) {
    p.fadein = Math.max(0, ms / shape().rate);
    outlet(OUT_DISP, "dial_fadein", p.fadein);
    pushParams();
}
function wfade(ms) {
    p.fade = Math.max(0, ms / shape().rate);
    outlet(OUT_DISP, "dial_fade", p.fade);
    pushParams();
}
function wfull() {
    p.lenmode = LEN_FULL;
    outlet(OUT_DISP, "dial_lenmode", LEN_FULL);
    pushParams(); refreshDisplay();
}

// dry/wet: CLIPS/FOLLOW in preview -> dry = trim (default muto), wet = 1
//          compare / committed / SIMPLER -> solo dry (originale o Simpler aggiornato)
function updateMix() {
    var wetOn = (p.engine !== ENGINE_SIMPLER && phase === "preview" && !p.compare);
    outlet(OUT_MIX, "dry", wetOn ? (p.dry <= -69.5 ? 0 : dbtoa(p.dry)) : 1);
    outlet(OUT_MIX, "wet", wetOn ? 1 : 0);
}

// ================================================================ CLIPS: posizioni delle hit
// Le stesse clip che REPLACE sostituira' (Scope) diventano i punti di trigger
// del gen~: il candidato suona esattamente dove suona l'originale.
var matchPreviewMs = 0;

function rebuildHits() {
    if (!ready) return;
    var track = new LiveAPI("this_device canonical_parent");
    var tempo = Number(firstAtom(new LiveAPI("live_set").get("tempo"))) || 120;
    var list = [];
    if (Number(firstAtom(track.get("has_audio_input")))) {
        var t = collectTargets(track, true);
        for (var i = 0; i < t.length; i++) {
            list.push([t[i].snap.start_time, t[i].lenMs, semisFor(t[i].snap)]);
        }
        if (p.keyfollow) analyseFiles(t);
        if (t.length) loadOriginal(t[0].snap.file_path, t[0].lenMs);
    }
    list.sort(function (a, b) { return a[0] - b[0]; });
    matchPreviewMs = list.length ? list[0][1] : 0;

    // buffer mono interleaved: [beat0, len0, semi0, beat1, len1, semi1, ...]
    var hb = new Buffer(bufNames[3]);
    var flat = [];
    for (var k = 0; k < list.length; k++) { flat.push(list[k][0]); flat.push(list[k][1]); flat.push(list[k][2]); }
    // dimensione FISSA (mai ridimensionata): gen~ non usa dim(), niente race con il resize
    if (flat.length > HITS_CAP * 3) flat.length = HITS_CAP * 3;
    if (!hitsSized) { hb.send("sizeinsamps", HITS_CAP * 3); hitsSized = true; }
    while (flat.length < HITS_CAP * 3) flat.push(0);   // resto a zero (sentinella: hit con k>0 a 0 = fine lista)
    hb.poke(1, 0, flat);
    gen("hits", bufNames[3]);
    scanUsed(track);
    gen("tempo", tempo);
    hitsCount = Math.min(list.length, HITS_CAP);
    gen("nhits", hitsCount);
    try {   // loop del brano: gen~ lo usa per far "girare" il beat a fine loop senza aspettare songtime
        var sg = new LiveAPI("live_set");
        gen("loopon", Number(firstAtom(sg.get("loop"))) ? 1 : 0);
        gen("loopstart", Number(firstAtom(sg.get("loop_start"))));
        gen("looplen", Number(firstAtom(sg.get("loop_length"))));
    } catch (e) {}
    gen("hitsid", ++hitsId);
    outlet(OUT_DISP, "hits", list.length);
    pushWave();
}

// ================================================================ PREFERITI ★
// Salvati in lss_favorites.json accanto al device (globali, validi in ogni set).
var favs = {};
var favFile = "";

function favPath() {
    if (favFile) return favFile;
    var dev = String(this.patcher && this.patcher.filepath || "");
    var dir = dev ? dev.substring(0, dev.lastIndexOf("/")) : "";
    favFile = dir ? dir + "/lss_favorites.json" : "";
    return favFile;
}

function loadFavorites() {
    var fp = favPath();
    if (!fp) return;
    var txt = readText(fp);
    if (!txt) return;
    try { var o = JSON.parse(txt); favs = (o && o.favorites) ? o.favorites : {}; } catch (e) { favs = {}; }
}

function saveFavorites() {
    var fp = favPath();
    if (fp) writeText(fp, JSON.stringify({ version: 1, favorites: favs }));
}

function fav() {                       // ★ sul sample selezionato
    var e = files[idx];
    if (!e || e.type !== "file") return;
    if (favs[e.path]) delete favs[e.path]; else favs[e.path] = 1;
    saveFavorites();
    relist();
    outlet(OUT_DISP, "dial_fav", favs[e.path] ? 1 : 0);
    status(favs[e.path] ? "★ Added to favorites" : "Removed from favorites");
}

function favonly(v) { p.favonly = v ? 1 : 0; rebuildView(currentPath()); }

// overlay della waveform originale: visibile solo se attivato (tasto Overlay)
function overlay(v) { p.overlay = v ? 1 : 0; outlet(OUT_WAVE, "overlay", p.overlay); }
function wblur(v) { p.wblur = clampInt(v, 0, 100); outlet(OUT_WAVE, "blur", p.wblur); }
function wmix(v) { p.wmix = clampInt(v, 0, 100); outlet(OUT_WAVE, "mix", p.wmix); }

// posizione di riproduzione (dal gen~, via snapshot~): inoltrata alla waveform
function playpos(ms) { outlet(OUT_WAVE, "playpos", ms); }

// zona waveform: Full (grande, come Simpler) -> Mini (barra sottile) -> Hide -> Full...
var WAVESIZE_LABELS = ["Full \u25be", "Mini \u25be", "Hide \u25be"];
var wavesize = 0;
function wavesizecycle() {
    wavesize = (wavesize + 1) % 3;
    outlet(OUT_DISP, "wavesize", wavesize);
    outlet(OUT_DISP, "wavesizelabel", WAVESIZE_LABELS[wavesize]);
}

// ================================================================ GIA' USATO ✓
// Derivato dalla traccia stessa (quindi persistente col set): un file e' "usato"
// se una clip lo referenzia o referenzia un suo render "<nome>_LSS_...".
var usedPaths = {}, usedStems = {};

function scanUsed(track) {
    usedPaths = {}; usedStems = {};
    var all = [];
    var arr = idsOf(track.get("arrangement_clips"));
    for (var i = 0; i < arr.length; i++) all.push(new LiveAPI("id " + arr[i]));
    var slots = idsOf(track.get("clip_slots"));
    for (var s2 = 0; s2 < slots.length; s2++) {
        var sl = new LiveAPI("id " + slots[s2]);
        if (Number(firstAtom(sl.get("has_clip")))) all.push(new LiveAPI(sl.unquotedpath + " clip"));
    }
    for (var k = 0; k < all.length; k++) {
        if (!Number(firstAtom(all[k].get("is_audio_clip")))) continue;
        var fp = apiPath(all[k], "file_path");
        usedPaths[fp] = 1;
        var m = /^(.*)_(?:LSS|CarbonSwapper)_|^.*_CS_(.+?)(?:_[+-][\d.]+st)?(?:~\d+)?\.[A-Za-z0-9]+$/.exec(baseName(fp));
        if (m) usedStems[(m[1] || m[2]).toLowerCase()] = 1;
    }
    if (files.length) relist();
}

function isUsed(e) {
    return usedPaths[e.sys] === 1 || renderedStems[stripExt(e.name).replace(/[\/:\\]/g, "_").toLowerCase()] === 1 || usedStems[stripExt(e.name).replace(/[\/:\\]/g, "_").toLowerCase()] === 1;
}

// ================================================================ UNDO / REDO multilivello
// Ogni Replace e' un passo. Undo ricrea le clip originali (file, posizione, nome,
// colore, gain, transpose, warp, marker); Redo riapplica i render. Anche
// Cmd/Ctrl+Z di Live funziona: questo stack e' indipendente e piu' leggibile.
var undoStack = [], redoStack = [], undoCollect = null;
var FULL_PROPS = ["name", "color", "gain", "pitch_coarse", "pitch_fine", "warping",
                  "looping", "start_marker", "end_marker", "loop_start", "loop_end"];

function fullSnapshot(c) {
    var o = {};
    if (!c || c.id == 0) return o;
    for (var i = 0; i < FULL_PROPS.length; i++) o[FULL_PROPS[i]] = firstAtom(c.get(FULL_PROPS[i]));
    o.file_path = apiPath(c, "file_path");
    return o;
}

function restoreFull(c, o) {
    if (!c || c.id == 0) return;
    var order = ["warping", "looping", "loop_end", "loop_start", "end_marker", "start_marker",
                 "name", "color", "gain", "pitch_coarse", "pitch_fine"];
    for (var i = 0; i < order.length; i++) {
        var k = order[i];
        if (o[k] === undefined || o[k] === null) continue;
        try { c.set(k, o[k]); } catch (e) { }
    }
}

function swapClip(track, it, fromPath, toPath) {
    var clip;
    if (it.kind === "arr") {
        clip = findArrangementClipAt(track, it.pos, fromPath);
        if (!clip) return false;
        track.call("delete_clip", "id", clip.id);
        track.call("create_audio_clip", toPath, it.pos);
        return findArrangementClipAt(track, it.pos, toPath);
    }
    var sl = new LiveAPI("id " + it.slot);
    if (!Number(firstAtom(sl.get("has_clip")))) return false;
    sl.call("delete_clip");
    sl.call("create_audio_clip", toPath);
    return new LiveAPI(sl.unquotedpath + " clip");
}

function undo() {
    if (!undoStack.length) { status("Nothing to undo"); return; }
    var step = undoStack.pop(), track = new LiveAPI("this_device canonical_parent"), n = 0;
    for (var i = 0; i < step.length; i++) {
        var c = swapClip(track, step[i], step[i].newPath, step[i].oldSnap.file_path);
        if (c) { restoreFull(c, step[i].oldSnap); n++; }
    }
    redoStack.push(step);
    killVoices(); phase = "idle";
    status("Undo: restored " + n + " clip" + (n !== 1 ? "s" : "") + "  (" + undoStack.length + " left)");
    updateMix(); refreshDisplay(); rebuildHits();
}

function redo() {
    if (!redoStack.length) { status("Nothing to redo"); return; }
    var step = redoStack.pop(), track = new LiveAPI("this_device canonical_parent"), n = 0;
    for (var i = 0; i < step.length; i++) {
        var c = swapClip(track, step[i], step[i].oldSnap.file_path, step[i].newPath);
        if (c) { applySnapshot(c, step[i].newSnap); n++; }
    }
    undoStack.push(step);
    phase = "committed";
    status("Redo: replaced " + n + " clip" + (n !== 1 ? "s" : ""));
    updateMix(); refreshDisplay(); rebuildHits();
}

// ================================================================ PRESET export / import
var PRESET_KEYS = ["engine", "lenmode", "length", "start", "fadein", "fade", "gain", "pitch", "dry",
                   "thresh", "hold", "release", "scope", "volmatch", "keyfollow", "autoplay",
                   "overlay", "wblur", "wmix"];
var PRESET_UI = { engine: "Engine", lenmode: "Length Mode", length: "Length", start: "Start",
                  fadein: "Fade In", fade: "Fade Out", gain: "Gain", pitch: "Pitch", dry: "Dry",
                  thresh: "Threshold", hold: "Hold", release: "Release", scope: "Scope",
                  volmatch: "Match Vol", keyfollow: "Key Follow", autoplay: "Auto",
                  overlay: "Overlay", wblur: "Blur", wmix: "Mix" };

function presetsave() {
    var path = arrayfromargs(arguments).join(" ");
    if (!path) return;
    if (!/\.json$/i.test(path)) path += ".json";
    var o = { device: "CarbonSwapper", version: 1, params: {} };
    for (var i = 0; i < PRESET_KEYS.length; i++) {
        var k = PRESET_KEYS[i];
        o.params[k] = (k === "length") ? p.length * 1000 : p[k];
    }
    status(writeText(path, JSON.stringify(o, null, 2)) ? "Preset saved: " + baseName(path) : "Cannot write preset");
}

// i valori vanno ai controlli (senza "set"): cosi' passano dal percorso normale,
// aggiornano Live (automazione/undo) e raggiungono gen~ e js
function presetload() {
    var path = arrayfromargs(arguments).join(" ");
    var txt = readText(path);
    if (!txt) { status("Cannot read preset"); return; }
    var o;
    try { o = JSON.parse(txt); } catch (e) { status("Invalid preset file"); return; }
    if (!o || !o.params) { status("Invalid preset file"); return; }
    for (var k in o.params) {
        if (PRESET_UI[k] !== undefined && typeof o.params[k] === "number") outlet(OUT_DISP, "ui", k, o.params[k]);
    }
    status("Preset loaded: " + baseName(path));
}

function readText(path) {
    var f = new File(path, "read");
    if (!f.isopen) return "";
    var out = "", chunk;
    while (f.position < f.eof) {
        chunk = f.readstring(Math.min(16384, f.eof - f.position));
        if (!chunk) break;
        out += chunk;
    }
    f.close();
    return out;
}

function writeText(path, txt) {
    var f = new File(path, "write", "TEXT");
    if (!f.isopen) return false;
    f.eof = 0;
    for (var i = 0; i < txt.length; i += 16384) f.writestring(txt.substring(i, i + 16384));
    f.eof = f.position;
    f.close();
    return true;
}

// ================================================================ WAVEFORM ORIGINALE (overlay A/B)
var origPath = "", origPoll = 0, origTask = null, origLenMs = 0;

function loadOriginal(path, clipMs) {
    origLenMs = clipMs || 0;
    if (!path || path === origPath) { outlet(OUT_WAVE, "origlen", origLenMs); return; }
    origPath = path;
    var b = new Buffer(bufNames[5]);
    b.send("sizeinsamps", 0);
    b.send("replace", path);
    origPoll = 0;
    if (!origTask) origTask = new Task(origCheck, this);
    origTask.cancel(); origTask.schedule(5);
}

function origCheck() {
    var b = new Buffer(bufNames[5]);
    if (b.framecount() > 0) { outlet(OUT_WAVE, "original", bufNames[5], origLenMs); return; }
    if (origPoll++ < 80) origTask.schedule(10);
}

// ================================================================ KEY FOLLOW
// Ogni hit originale ha un'intonazione: transpose della clip (sempre seguito,
// perche' il Replace lo stampa nel render) + con Key Follow la nota rilevata nel
// file (YIN). Il candidato viene trasposto della stessa distanza rispetto alla
// prima hit: se l'originale sale di una quinta, sale di una quinta anche il nuovo.
var f0Cache = {};            // path -> Hz (0 = non intonato / non rilevato)
var refPath = "";
var analyseQueue = [], analyseTask = null, analysePoll = 0, analysing = null;

function semisFor(snap) {
    var s = snap.transpose || 0;
    if (p.keyfollow && refPath && snap.file_path !== refPath) {
        var f = f0Cache[snap.file_path], r = f0Cache[refPath];
        if (f > 0 && r > 0) s += Math.round(12 * Math.log(f / r) / Math.LN2);
    }
    return s;
}

function analyseFiles(targets) {
    if (!targets.length) return;
    refPath = targets[0].snap.file_path;
    for (var i = 0; i < targets.length; i++) {
        var fp = targets[i].snap.file_path;
        if (f0Cache[fp] === undefined && !inList(fp, analyseQueue) && fp !== analysing) analyseQueue.push(fp);
    }
    if (!analyseTask) analyseTask = new Task(analyseStep, this);
    if (!analysing && analyseQueue.length) { analyseTask.cancel(); analyseTask.schedule(0); }
}

function analyseStep() {
    var b = new Buffer(bufNames[4]);
    if (analysing) {
        if (b.framecount() <= 0) {
            if (analysePoll++ < 60) { analyseTask.schedule(10); return; }
            f0Cache[analysing] = 0;
        } else {
            f0Cache[analysing] = detectF0(b);
        }
        analysing = null;
    }
    if (analyseQueue.length) {
        analysing = analyseQueue.shift();
        analysePoll = 0;
        b.send("sizeinsamps", 0);
        b.send("replace", analysing);
        analyseTask.schedule(5);
        return;
    }
    status("Key Follow: " + keySummary());
    rebuildHits();                                   // aggiorna i semitoni delle hit
}

function keySummary() {
    var r = f0Cache[refPath];
    return r > 0 ? ("ref " + noteName(r)) : "no pitch found";
}

function noteName(hz) {
    var n = Math.round(69 + 12 * Math.log(hz / 440) / Math.LN2);
    var names = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
    return names[((n % 12) + 12) % 12] + (Math.floor(n / 12) - 1);
}

// YIN (de Cheveigne & Kawahara) su una finestra dopo l'attacco, 50–1500 Hz
function detectF0(b) {
    var frames = b.framecount(), ch = b.channelcount();
    var sr = frames / Math.max(0.001, b.length() / 1000);
    var start = Math.min(frames - 1, Math.round(0.03 * sr));   // salta il transiente
    var W = Math.min(4096, frames - start - Math.round(sr / 50) - 1);
    if (W < 512) return 0;
    var maxLag = Math.round(sr / 50), minLag = Math.round(sr / 1500);
    var need = W + maxLag + 1;
    var x = b.peek(1, start, need);
    if (ch > 1) { var y = b.peek(2, start, need); for (var q = 0; q < x.length; q++) x[q] = (x[q] + y[q]) * 0.5; }
    var d = new Array(maxLag + 1), run = 0;
    d[0] = 1;
    for (var tau = 1; tau <= maxLag; tau++) {
        var sum = 0;
        for (var j = 0; j < W; j++) { var df = x[j] - x[j + tau]; sum += df * df; }
        run += sum;
        d[tau] = run > 0 ? sum * tau / run : 1;           // CMNDF
    }
    for (var t = minLag; t < maxLag; t++) {
        if (d[t] < 0.15) {
            while (t + 1 < maxLag && d[t + 1] < d[t]) t++;
            var a = d[t - 1], c = d[t + 1], den = a + c - 2 * d[t];
            var shift = den !== 0 ? 0.5 * (a - c) / den : 0;  // interpolazione parabolica
            return sr / (t + shift);
        }
    }
    return 0;
}

// ================================================================ SIMPLER engine
// Tracce MIDI: il candidato viene caricato nel Simpler (o nel pad selezionato di
// un Drum Rack) con SimplerDevice.replace_sample — Live 12.4+. Note, pitch e
// inviluppi restano quelli del Simpler: la preview e' esatta per materiale melodico.
function findSimpler() {
    simplerId = 0;
    simplerOriginal = "";
    if (!ready) return;
    var track = new LiveAPI("this_device canonical_parent");
    var id = searchSimpler(track, 0);
    if (id) {
        simplerId = id;
        var smp = new LiveAPI("id " + id);
        simplerOriginal = apiPath(new LiveAPI(smp.unquotedpath + " sample"), "file_path");
        status("Simpler found");
    } else {
        status("No Simpler on this track");
    }
}

// Simpler diretto -> pad selezionato del Drum Rack -> chain dei Rack
function searchSimpler(api, depth) {
    if (depth > 3) return 0;
    var ids = idsOf(api.get("devices"));
    for (var i = 0; i < ids.length; i++) {
        var d = new LiveAPI("id " + ids[i]);
        var cls = String(firstAtom(d.get("class_name")));
        if (cls === "OriginalSimpler") return ids[i];
        if (cls === "DrumGroupDevice") {
            var pad = new LiveAPI(d.unquotedpath + " view selected_drum_pad");
            if (pad.id != 0) {
                var chains = idsOf(pad.get("chains"));
                for (var c = 0; c < chains.length; c++) {
                    var f = searchSimpler(new LiveAPI("id " + chains[c]), depth + 1);
                    if (f) return f;
                }
            }
        }
        if (Number(firstAtom(d.get("can_have_chains")))) {
            var ch = idsOf(d.get("chains"));
            for (var k = 0; k < ch.length; k++) {
                var f2 = searchSimpler(new LiveAPI("id " + ch[k]), depth + 1);
                if (f2) return f2;
            }
        }
    }
    return 0;
}

function scheduleSimpler() {
    if (!canReplaceSample) return;
    if (!simplerId) findSimpler();
    if (!simplerId) return;
    if (!simplerTask) simplerTask = new Task(function () {
        if (idx >= 0 && files[idx].type === "file") simplerLoad(files[idx].sys);
    }, this);
    simplerTask.cancel();
    simplerTask.schedule(SIMPLER_COALESCE_MS);   // coalescenza sul key-repeat
}

function simplerLoad(sysPath) {
    if (!simplerId) return;
    new LiveAPI("id " + simplerId).call("replace_sample", sysPath);
    refreshDisplay();
    if (p.autoplay && !p.compare) simplerAudition();
}

// in SIMPLER l'audition passa dal gen~ (il buffer contiene lo stesso file)
function simplerAudition() {
    if (active < 0) return;
    gen("audid", ++audId);
    outlet(OUT_MIX, "wet", 1);
    if (!auditionTask) auditionTask = new Task(updateMix, this);
    auditionTask.cancel();
    auditionTask.schedule(Math.min(4000, shape().L + 50));
}
var auditionTask = null;

// ================================================================ COMMIT / REVERT
// REPLACE su traccia audio (Arrangement + Session):
//   1) raccoglie le clip bersaglio secondo Scope
//        LOOP   = clip audio con inizio dentro il loop di Live (es. battute 1–17)
//        SAMPLE = tutte le clip che usano lo stesso file sorgente
//        TRACK  = tutte le clip audio della traccia
//   2) per ogni lunghezza necessaria renderizza il candidato (Pitch, Gain,
//      Length, Fade) in un WAV accanto al file originale. Con Length = MATCH
//      ogni clip riceve un render lungo esattamente quanto la clip originale.
//   3) ricrea ogni clip nella stessa posizione con nome, colore, gain, transpose.
var commitTask = null;
var commitJob = null;

function replace() {
    if (idx < 0 || !files[idx] || files[idx].type !== "file") { status("Select a sample first"); return; }
    if (!ready) { status("Device not ready"); return; }

    if (p.engine === ENGINE_SIMPLER) {
        if (!canReplaceSample) { status("Simpler engine needs Live 12.4+"); return; }
        if (!simplerId) { status("No Simpler to replace"); return; }
        simplerLoad(files[idx].sys);
        simplerOriginal = files[idx].sys;
        phase = "committed";
        status("Replaced in Simpler");
        updateMix(); refreshDisplay();
        return;
    }
    if (commitJob) { status("Replace in progress…"); return; }
    if (active < 0 || loading >= 0 || pendingIdx >= 0) { status("Loading… try again"); return; }

    var track = new LiveAPI("this_device canonical_parent");
    if (!Number(firstAtom(track.get("has_audio_input")))) {
        status("Clip replace needs an audio track");
        return;
    }
    var targets = collectTargets(track);
    if (!targets.length) {
        status(p.scope === SCOPE_LOOP ? "No clips inside the loop" : "No audio clips to replace");
        return;
    }

    // lunghezze uniche da renderizzare (ms arrotondati), null = sample intero
    var dirs = renderDirs(targets[0].snap.file_path), outDir = dirs[0] || "";
    var renders = {}, queue = [];
    for (var i = 0; i < targets.length; i++) {
        var L = (p.lenmode === LEN_MATCH) ? targets[i].lenMs :
                (p.lenmode === LEN_SET) ? p.length * 1000 : null;
        var semi = semisFor(targets[i].snap);
        var key = ((L === null) ? "full" : String(Math.round(L))) + "_" + semi.toFixed(2);
        targets[i].key = key;
        if (!renders[key]) { renders[key] = { L: L, semi: semi, sys: null, max: null }; queue.push(key); }
    }
    commitJob = { track: track, targets: targets, renders: renders, queue: queue,
                  outDir: outDir, dirs: dirs, origPath: targets[0].snap.file_path, waiting: null, tries: 0 };
    status("Rendering " + queue.length + " file" + (queue.length > 1 ? "s" : "") + "…");
    if (!commitTask) commitTask = new Task(commitStep, this);
    commitTask.cancel();
    commitTask.schedule(0);
}

// RENDER: un solo file con tutte le impostazioni, accanto all'originale, da scambiare
// con Hot-Swap di Ableton (istantaneo anche su centinaia di clip). Mostra le istruzioni.
function renderfile() {
    if (idx < 0 || !files[idx] || files[idx].type !== "file") { status("Select a sample first"); return; }
    if (!ready) { status("Device not ready"); return; }
    if (commitJob) { status("Busy…"); return; }
    if (active < 0 || loading >= 0 || pendingIdx >= 0) { status("Loading… try again"); return; }
    var track = new LiveAPI("this_device canonical_parent");
    if (!Number(firstAtom(track.get("has_audio_input")))) { status("Render needs an audio track"); return; }
    var targets = collectTargets(track, true);
    if (!targets.length) { status("No audio clips on this track"); return; }
    // il Render segue esattamente la regione Start-End mostrata nella waveform:
    // Set = lunghezza impostata; Match = durata della clip (se nota); Full = fino a fine file
    var L = null;
    if (p.lenmode === LEN_SET) L = p.length * 1000;
    else if (p.lenmode === LEN_MATCH && matchPreviewMs > 0) L = matchPreviewMs;
    var semi = semisFor(targets[0].snap);
    var key = "single";
    var renders = {}; renders[key] = { L: L, semi: semi, sys: null, max: null };
    var dirs = renderDirs(targets[0].snap.file_path), od = dirs[0] || "";
    commitJob = { track: track, targets: [targets[0]], renders: renders, queue: [key],
                  outDir: od, dirs: dirs, origPath: targets[0].snap.file_path, padSec: markerPadSec(targets[0]), waiting: null, tries: 0, renderOnly: true };
    status("Rendering…");
    if (!commitTask) commitTask = new Task(commitStep, this);
    commitTask.cancel();
    commitTask.schedule(0);
}

// pipeline sequenziale: render -> attesa scrittura su disco -> prossimo render
function commitStep() {
    var job = commitJob;
    if (!job) return;
    if (job.waiting) {
        if (!fileReady(job.waiting.max)) {
            if (job.tries++ < 75) { commitTask.schedule(40); return; }
            if (job.dirs && job.dirs.length > 1) {          // cartella non scrivibile: prova la successiva
                job.dirs.shift(); job.outDir = job.dirs[0];
                job.queue.unshift(job.curKey); job.waiting = null; commitTask.schedule(0); return;
            }
            status("Render failed: could not write the WAV"); commitJob = null; return;
        }
        job.waiting = null;
    }
    if (job.queue.length) {
        var key = job.queue.shift(); job.curKey = key;
        var r = job.renders[key];
        var out = renderCandidate(job.outDir, r.L, r.semi, !canCreateClip || !!job.renderOnly, job.origPath, job.padSec);
        if (out) { r.sys = out.sys; r.max = out.max; job.waiting = out; job.tries = 0; commitTask.schedule(30); }
        else { r.sys = files[idx].sys; commitTask.schedule(0); }   // neutro: file originale
        return;
    }
    if (job.renderOnly) {
        var rr = job.renders.single, rendered = (rr && rr.sys && rr.max);
        commitJob = null;
        if (rendered) {
            phase = "committed"; killVoices();            // dopo il Render il device smette di suonare: dopo l'Hot-Swap si sente solo il file
            status("Rendered \u201c" + baseName(rr.sys) + "\u201d. See instructions.");
            outlet(OUT_DISP, "howtofile", rr.sys);
            outlet(OUT_DISP, "howto", 1);                // mostra le istruzioni (pannello sopra il browser)
        } else status("Render failed: could not write the WAV ");
        updateMix(); refreshDisplay();
        return;
    }
    if (!canCreateClip) {                         // Live 11 / 12.0–12.1: solo render
        var made = [];
        for (var key in job.renders) if (job.renders[key].sys && job.renders[key].max) made.push(baseName(job.renders[key].sys));
        commitJob = null;
        // il dispositivo non tocca le clip qui (lo swap lo fa Marco a mano in
        // Ableton), ma deve comunque smettere subito di "coprire" la traccia col
        // preview: altrimenti dopo Replace sembra che la sostituzione non abbia
        // funzionato (il tasto B resta muto sopra l'audio vero).
        phase = "committed";
        killVoices();
        status(made.length
            ? ("Rendered \u201c" + made[0] + "\u201d" + (made.length > 1 ? " (+" + (made.length - 1) + ")" : "") +
               " next to the original. Live: File \u2192 Manage Files \u2192 Manage Set \u2192 View Files \u2192 Hot-Swap")
            : "Render failed: could not write the WAV next to the original");
        outlet(OUT_DISP, "rendered", made.length);
        updateMix(); refreshDisplay();
        return;
    }
    // sostituzione a blocchi: Live resta reattivo e si vede l'avanzamento (x / N)
    if (!job.started) { job.started = true; job.n = 0; job.i = 0; undoCollect = []; }
    var CH = 8, end = Math.min(job.targets.length, job.i + CH);
    for (; job.i < end; job.i++) {
        if (replaceTarget(job.track, job.targets[job.i], job.renders[job.targets[job.i].key].sys)) job.n++;
    }
    if (job.i < job.targets.length) {
        status("Replacing " + job.i + " / " + job.targets.length + "…");
        commitTask.schedule(15);
        return;
    }
    var n = job.n;
    if (undoCollect.length) { undoStack.push(undoCollect); redoStack = []; }
    if (undoStack.length > 50) undoStack.shift();
    undoCollect = null;
    commitJob = null;
    phase = "committed";
    killVoices();
    status("Replaced " + n + " clip" + (n !== 1 ? "s" : ""));
    updateMix(); refreshDisplay();
}

function fileReady(maxPath) {
    var f = new File(maxPath, "read");
    var ok = f.isopen && f.eof > 44;
    f.close();
    return ok;
}

// render offline nel buffer~ R. Lreq in ms (null = sample intero al pitch dato)
// cartella dei WAV nuovi: Live Set salvato, altrimenti accanto all'originale, altrimenti cartella del device
// "C:Usersmarco DesktopSamples Kick.wav" (senza separatori) -> percorso vero, cercando i nomi su disco
var rebuildCache = {};
function rebuildPath(dir, rest, depth) {
    depth = depth || 0;
    if (depth > 40 || !rest) return "";
    var key = dir + "|" + rest;
    if (rebuildCache[key] !== undefined) return rebuildCache[key];
    var names = [], isDir = {};
    try {
        var fl = new Folder(dir);
        fl.reset();
        while (!fl.end) {
            var nm = String(fl.filename || "");
            if (nm && rest.indexOf(nm) === 0) { names.push(nm); isDir[nm] = (String(fl.filetype) === "fold"); }
            fl.next();
        }
        fl.close();
    } catch (e) {}
    names.sort(function (a, b) { return b.length - a.length; });       // prima il nome piu' lungo
    var res = "";
    for (var i = 0; i < names.length && !res; i++) {
        var n = names[i];
        if (n.length === rest.length) { res = dir + n; break; }
        if (isDir[n]) { var r = rebuildPath(dir + n + "/", rest.substring(n.length), depth + 1); if (r) res = r; }
    }
    rebuildCache[key] = res;
    return res;
}

// percorso file da un oggetto LiveAPI SENZA perdere i backslash di Windows
// (get() lo passa come simbolo Max e "\\" fa da escape): usa getstring() se c'e'
function apiPath(api, prop) {
    var v = "";
    try { if (typeof api.getstring === "function") v = String(api.getstring(prop) || ""); } catch (e) {}
    if (!v) { var a = api.get(prop); v = String(firstAtom(a) || ""); }
    v = v.replace(/^\s*file_path\s+/, "").replace(/^"+|"+$/g, "");        // getstring puo' dare virgolette
    if (v.indexOf("/") < 0 && v.indexOf("\\") < 0 && /^[A-Za-z]:./.test(v)) {      // separatori persi: ricostruisce camminando sul disco
        var rec = rebuildPath(v.substring(0, 2) + "/", v.substring(2));
        if (rec) v = rec;
    }
    return v.replace(/\\/g, "/");                      // percorsi sempre con "/" (Windows accetta)
}

function renderDirs(origPath) {
    var out = [];
    var od = posixParent(String(origPath || "").replace(/\\/g, "/"));    // senza "/" => sconosciuto: ""
    if (od && !/core library|program files|programdata|\/resources\//i.test(od)) out.push(od);   // accanto all'originale: subito cliccabile in Hot-Swap
    try {
        var sp = apiPath(new LiveAPI("live_set"), "file_path").replace(/\\/g, "/");
        if (sp) { var sd = posixParent(sp); if (out.indexOf(sd) < 0) out.push(sd); }
    } catch (e) {}
    var dv = devDir(); if (dv && out.indexOf(dv) < 0) out.push(dv);
    return out;
}

// posizione dello start_marker della clip nel FILE originale, in secondi (con warp: beat -> tempo del campione)
function markerPadSec(t) {
    try {
        if (!t || t.kind !== "arr") return 0;
        var c = new LiveAPI("id " + t.id);
        var sm = Number(firstAtom(c.get("start_marker")));
        if (!(sm > 0)) return 0;
        var pad = sm;                                          // senza warp: gia' in secondi
        if (Number(firstAtom(c.get("warping")))) {
            var smp = new LiveAPI(c.unquotedpath + " sample");
            var r = Number(firstAtom(smp.call("beat_to_sample_time", sm)));
            var sr = Number(firstAtom(smp.get("sample_rate")));
            if (!(r >= 0)) return 0;
            pad = r;
            if (sr > 0 && r > 1000) pad = r / sr;   // era in campioni
        }
        if (!(pad > 0) || pad > 600) return 0;
        return pad;
    } catch (e) { return 0; }
}

var reservedNames = {}, renderedStems = {};
function renderCandidate(outDir, Lreq, semi, force, origPath, padSec) {
    var s = shapeFor(Lreq, semi);
    var neutral = Math.abs(s.rate - 1) < 1e-9 && Math.abs(p.gain) < 0.01 && s.start < 0.01 &&
                  !(p.volmatch && Math.abs(p.autog - 1) > 0.001) &&
                  Math.abs(s.L - s.dur) < 0.5 && s.fo < 0.5 && p.fadein < 0.01;
    if ((neutral && !force) || !outDir || outDir === "/") return null;

    var src = new Buffer(bufNames[active]);
    var frames = src.framecount(), ch = src.channelcount();
    var sr = frames / (src.length() / 1000);
    var outFrames = Math.max(1, Math.round(s.L * sr / 1000));
    var fadeFrames = Math.round(s.fo * sr / 1000);
    var fadeInFrames = Math.max(1, Math.min(outFrames, Math.round(s.fi * sr / 1000)));
    var srcStart = s.start * sr / 1000;
    var g = dbtoa(p.gain) * (p.volmatch ? p.autog : 1);

    var r = new Buffer(bufNames[2]);
    r.send("sr", sr);
    var padFrames = Math.max(0, Math.round((padSec || 0) * sr));       // silenzio in testa = start_marker della clip originale
    r.send("sizeinsamps", outFrames + padFrames, ch);
    for (var c = 1; c <= ch; c++) {
        var inp = src.peek(c, 0, frames);
        if (!(inp instanceof Array)) inp = [inp];
        var out = new Array(outFrames);
        for (var i = 0; i < outFrames; i++) {
            var pos = srcStart + i * s.rate, i0 = Math.floor(pos), fr = pos - i0;
            var a = i0 < frames ? inp[i0] : 0, b = (i0 + 1) < frames ? inp[i0 + 1] : 0;
            var env = (i < fadeInFrames) ? i / fadeInFrames : 1;
            var left = outFrames - i;
            if (fadeFrames > 0 && left <= fadeFrames) env *= left / fadeFrames;
            out[i] = (a + (b - a) * fr) * g * env;
        }
        if (padFrames > 0) { var z = new Array(padFrames); for (var zi = 0; zi < padFrames; zi++) z[zi] = 0; out = z.concat(out); }
        r.poke(c, 0, out);
    }
    // nome adiacente all'originale nell'ordinamento (stesso prefisso + _CS); non sovrascrive mai: _CS2, _CS3...
    var candStem = stripExt(files[idx].name).replace(/[\/:\\]/g, "_");
    var origNorm = String(origPath || "").replace(/\\/g, "/");
    var base = stripExt((origNorm.indexOf("/") >= 0 ? baseName(origNorm) : "") || files[idx].name).replace(/[\/:\\]/g, "_"), name = "", sysTry = "";
    // nome corto: <originale max 30>_CS.wav (poi _CS2, _CS3): adiacente all'originale, mai sovrascrive
    base = base.replace(/[\[\](){}<>"'*?|&%$#@!^=+;,`~]/g, "_").substring(0, 30);
    if (!base) base = "Sample";
    for (var nn = 1; nn < 200; nn++) {
        name = base + "_CS" + (semi ? "_" + (semi > 0 ? "+" : "") + semi.toFixed(1) + "st" : "") + (nn > 1 ? nn : "") + ".wav";
        sysTry = outDir + "/" + name;
        var tf = null, exists = false;
        try { tf = new File(sysTry, "read"); exists = !!(tf && tf.isopen); if (tf) tf.close(); } catch (e) { exists = false; }
        if (reservedNames[sysTry]) exists = true;
        if (!exists) break;
    }
    reservedNames[sysTry] = 1;
    renderedStems[candStem.toLowerCase()] = 1;            // il candidato risulta 'gia' usato' (pallino)
    var sys = outDir + "/" + name;
    r.send("writewave", sys);          // Max accetta path assoluti di sistema
    return { sys: sys, max: sys };
}

function collectTargets(track, arrangementOnly) {
    var tempo = Number(firstAtom(new LiveAPI("live_set").get("tempo"))) || 120;
    var spb = 60000 / tempo;                       // ms per beat (tempo costante)
    var out = [], source = null;
    if (p.scope === SCOPE_SAMPLE) source = pickSourceFile(track);
    var ls = 0, le = 0;
    if (p.scope === SCOPE_LOOP) {
        var song = new LiveAPI("live_set");
        ls = Number(firstAtom(song.get("loop_start")));
        le = ls + Number(firstAtom(song.get("loop_length")));
    }
    var arr = idsOf(track.get("arrangement_clips"));
    for (var i = 0; i < arr.length; i++) {
        var c = new LiveAPI("id " + arr[i]);
        if (!Number(firstAtom(c.get("is_audio_clip")))) continue;
        var snap = snapshot(c);
        if (p.scope === SCOPE_LOOP && !(snap.start_time >= ls - 1e-6 && snap.start_time < le - 1e-6)) continue;
        if (source !== null && snap.file_path !== source) continue;
        var lenBeats = Number(firstAtom(c.get("end_time"))) - snap.start_time;
        out.push({ kind: "arr", id: arr[i], snap: snap, lenMs: lenBeats * spb });
    }
    if (p.scope !== SCOPE_LOOP && !arrangementOnly) {
        var slots = idsOf(track.get("clip_slots"));
        for (var s2 = 0; s2 < slots.length; s2++) {
            var sl = new LiveAPI("id " + slots[s2]);
            if (!Number(firstAtom(sl.get("has_clip")))) continue;
            var cc = new LiveAPI(sl.unquotedpath + " clip");
            if (!Number(firstAtom(cc.get("is_audio_clip")))) continue;
            var sn = snapshot(cc);
            if (source !== null && sn.file_path !== source) continue;
            out.push({ kind: "ses", slot: slots[s2], snap: sn,
                       lenMs: Number(firstAtom(cc.get("length"))) * spb });
        }
    }
    return out;
}

function replaceTarget(track, t, newPath) {
    if (!newPath) return false;
    var old = fullSnapshot(t.kind === "arr" ? new LiveAPI("id " + t.id)
                                            : new LiveAPI("id " + t.slot + " clip"));
    if (undoCollect) undoCollect.push({ kind: t.kind, pos: t.snap.start_time, slot: t.slot,
                                        oldSnap: old, newPath: newPath, newSnap: t.snap });
    if (t.kind === "arr") {
        track.call("delete_clip", "id", t.id);
        var made = track.call("create_audio_clip", newPath, t.snap.start_time);
        var nc = null;
        if (made && made.length >= 2 && made[0] === "id" && Number(made[1]) > 0) nc = new LiveAPI("id " + made[1]);   // Live 12: restituisce la clip creata (niente scansione di 660 clip)
        applySnapshot(nc || findArrangementClipAt(track, t.snap.start_time, newPath), t.snap);
    } else {
        var sl = new LiveAPI("id " + t.slot);
        sl.call("delete_clip");
        sl.call("create_audio_clip", newPath);
        applySnapshot(new LiveAPI(sl.unquotedpath + " clip"), t.snap);
    }
    return true;
}

// sorgente = file della clip selezionata (se su questa traccia), altrimenti il
// file piu' usato nelle clip audio della traccia
function pickSourceFile(track) {
    var detail = new LiveAPI("live_set view detail_clip");
    if (detail.id != 0 && Number(firstAtom(detail.get("is_audio_clip")))) {
        var par = new LiveAPI(detail.unquotedpath + " canonical_parent");
        var trackId = track.id;
        // arrangement: parent = traccia · session: parent = clip_slot -> traccia
        if (par.id == trackId ||
            new LiveAPI(par.unquotedpath + " canonical_parent").id == trackId) {
            return apiPath(detail, "file_path");
        }
    }
    var count = {}, best = "", bestN = 0;
    var arr = idsOf(track.get("arrangement_clips"));
    for (var i = 0; i < arr.length; i++) {
        var c = new LiveAPI("id " + arr[i]);
        if (!Number(firstAtom(c.get("is_audio_clip")))) continue;
        var fp = apiPath(c, "file_path");
        count[fp] = (count[fp] || 0) + 1;
        if (count[fp] > bestN) { bestN = count[fp]; best = fp; }
    }
    return best;
}

// proprieta' conservate. Il warping viene spento: il file e' gia' renderizzato
// in secondi esatti (Length/Fade). Il transpose della clip originale (e Key
// Follow) e' "stampato" nel render: la nuova clip ha transpose 0, cosi' durata
// e intonazione sono identiche a quelle sentite in preview.
var KEEP_PROPS = ["name", "color", "gain"];

function snapshot(c) {
    var o = {};
    for (var i = 0; i < KEEP_PROPS.length; i++) o[KEEP_PROPS[i]] = firstAtom(c.get(KEEP_PROPS[i]));
    o.start_time = Number(firstAtom(c.get("start_time")));
    o.file_path = apiPath(c, "file_path");
    o.transpose = Number(firstAtom(c.get("pitch_coarse")) || 0) + Number(firstAtom(c.get("pitch_fine")) || 0) / 100;
    return o;
}

function applySnapshot(c, o) {
    if (!c || c.id == 0) return;
    c.set("warping", 0);
    c.set("pitch_coarse", 0);
    c.set("pitch_fine", 0);
    for (var i = 0; i < KEEP_PROPS.length; i++) {
        var k = KEEP_PROPS[i];
        if (o[k] !== undefined && o[k] !== null) c.set(k, o[k]);
    }
}

function findArrangementClipAt(track, t, path) {
    var arr = idsOf(track.get("arrangement_clips"));
    for (var i = 0; i < arr.length; i++) {
        var c = new LiveAPI("id " + arr[i]);
        if (Math.abs(Number(firstAtom(c.get("start_time"))) - t) < 1e-6 &&
            apiPath(c, "file_path").replace(/\\/g, "/") === String(path).replace(/\\/g, "/")) return c;
    }
    return null;
}

function posixParent(pth) {
    var i = String(pth).lastIndexOf("/");
    return i > 0 ? pth.substring(0, i) : "";
}

function stamp() {
    var d = new Date();
    function z(n) { return (n < 10 ? "0" : "") + n; }
    return d.getFullYear() + z(d.getMonth() + 1) + z(d.getDate()) + "-" +
           z(d.getHours()) + z(d.getMinutes()) + z(d.getSeconds());
}

function revert() {
    if (p.engine === ENGINE_SIMPLER && simplerId && simplerOriginal) simplerLoad(simplerOriginal);
    killVoices();
    phase = "idle";
    if (p.compare) { p.compare = 0; outlet(OUT_DISP, "dial_compare", 0); }
    status("Original restored");
    updateMix(); refreshDisplay();
}

// ================================================================ display / state
function refreshDisplay() {
    if (meta.len > 0) outlet(OUT_DISP, "dial_length", Math.round(shape().endPos));
    var n = fileCount();
    var isFile = idx >= 0 && files[idx] && files[idx].type === "file";
    outlet(OUT_DISP, "index", n ? ((isFile ? fileOrdinal(idx) : "–") + " / " + n) : "– / –");
    outlet(OUT_DISP, "name", ellipsize((idx >= 0 && files[idx]) ? files[idx].display : "No sample", 17));
    outlet(OUT_DISP, "path", folderPath ? shortPath(folderPath) : "Click Folder… to load samples");
    var info = "";
    if (idx >= 0 && files[idx] && files[idx].type === "dir") {
        info = "Folder";
    } else if (isFile) {
        info = extOf(files[idx].name).toUpperCase();
        if (active >= 0 && meta.len > 0) {
            info += "  ·  " + fmtMs(meta.len) + "  ·  " + (meta.chans > 1 ? "Stereo" : "Mono");
            if (p.lenmode === LEN_SET) info += "  →  " + fmtMs(shape().L);
            else if (p.lenmode === LEN_MATCH) info += "  →  match";
        }
    }
    outlet(OUT_DISP, "info", info);
    var ph = p.compare ? "ORIGINAL" :
             phase === "preview" ? "PREVIEW" :
             phase === "committed" ? "REPLACED" : "ORIGINAL";
    outlet(OUT_DISP, "phase", ph);
}

function status(msg) { outlet(OUT_DISP, "status", msg); }

function saveState() {
    var s = folderPath + "|" + idx;
    if (s === lastState) return;
    lastState = s;
    outlet(OUT_STATE, folderPath || "none", idx);
}

function restore(path, i) {
    var pth = String(path);
    if (pth === "none" || pth === "") return;
    if (!ready) { pendingRestore = [pth, i]; return; }
    if (pth === folderPath && i === idx) return;   // evita loop con pattr
    lastState = pth + "|" + i;
    openFolder(pth, null);
    if (i >= 0 && i < files.length) select(i);
    phase = "idle";          // riaprendo il set non si entra in preview da soli
    updateMix(); refreshDisplay();
}

function clampInt(v, lo, hi) { return Math.max(lo, Math.min(hi, Math.floor(v))); }

// ================================================================ helpers
function isAudio(n) { return AUDIO_EXT[extOf(n).toLowerCase()] === 1; }
function extOf(n) { var i = n.lastIndexOf("."); return i > 0 ? n.substring(i + 1) : ""; }
function stripExt(n) { var i = n.lastIndexOf("."); return i > 0 ? n.substring(0, i) : n; }
function baseName(s) { var i = s.lastIndexOf("/"); return i >= 0 ? s.substring(i + 1) : s; }
// comment box (nessun text_measure fuori da jsui): troncamento approssimato per
// evitare che i nomi lunghi sbordino fuori dal riquadro
function ellipsize(s, n) { return s.length > n ? s.substring(0, n - 1) + "…" : s; }

function parentOf(s) {
    var i = s.lastIndexOf("/");
    if (i < 0) return s;
    var par = s.substring(0, i);
    if (/:$/.test(par)) par += "/";      // "Macintosh HD:" -> "Macintosh HD:/"
    return par;
}

function normDir(d) {
    d = String(d).replace(/\\/g, "/");
    while (d.length > 1 && /\/$/.test(d) && !/:\/$/.test(d)) d = d.substring(0, d.length - 1);
    return d;
}

function joinPath(dir, n) { return /\/$/.test(dir) ? dir + n : dir + "/" + n; }

// Max path ("Macintosh HD:/Users/x/a.wav", "C:/x/a.wav") -> path di sistema per la LiveAPI
function toSystemPath(pth) {
    var m = /^([^:\/]+):(\/.*)$/.exec(pth);
    if (!m) return pth;
    if (isWindows()) return m[1] + ":" + m[2];
    if (m[1] === bootVolume()) return m[2];
    return "/Volumes/" + m[1] + m[2];
}

var _boot = null;
function bootVolume() {
    if (_boot !== null) return _boot;
    var m = /^([^:\/]+):\//.exec(String(max.apppath || ""));
    _boot = m ? m[1] : "Macintosh HD";
    return _boot;
}
function isWindows() { return String(max.os).toLowerCase().indexOf("win") === 0; }

function shortPath(pth) {
    var parts = pth.split("/");
    var tail = parts.slice(-2).join("/");
    var s = parts.length > 2 ? "…/" + tail : pth;
    return ellipsize(s, 22);   // riquadro stretto accanto a Preset Save/Load
}

function fmtMs(ms) { return ms >= 1000 ? (ms / 1000).toFixed(2) + " s" : Math.round(ms) + " ms"; }
function dbtoa(db) { return Math.pow(10, db / 20); }
function inList(v, arr) { for (var i = 0; i < arr.length; i++) if (arr[i] === v) return true; return false; }
function firstAtom(v) { return (v instanceof Array) ? v[0] : v; }

function idsOf(res) {
    var out = [];
    if (!(res instanceof Array)) return out;
    for (var i = 0; i < res.length - 1; i++) {
        if (res[i] === "id" && Number(res[i + 1]) > 0) { out.push(Number(res[i + 1])); i++; }
    }
    return out;
}

// confronto "naturale": kick 2 < kick 10, case-insensitive
function natcmp(a, b) {
    var ax = tokens(a), bx = tokens(b);
    for (var i = 0; i < Math.min(ax.length, bx.length); i++) {
        var x = ax[i], y = bx[i];
        if (typeof x === "number" && typeof y === "number") { if (x !== y) return x - y; }
        else { x = String(x); y = String(y); if (x !== y) return x < y ? -1 : 1; }
    }
    return ax.length - bx.length;
}
function tokens(s) {
    var out = [], re = /(\d+)|(\D+)/g, m;
    s = s.toLowerCase();
    while ((m = re.exec(s)) !== null) out.push(m[1] !== undefined ? parseInt(m[1], 10) : m[2]);
    return out;
}

// esposto per i test fuori da Max
if (typeof module !== "undefined") {
    module.exports = { natcmp: natcmp, toSystemPath: toSystemPath, normDir: normDir,
                       parentOf: parentOf, isAudio: isAudio, idsOf: idsOf };
}
