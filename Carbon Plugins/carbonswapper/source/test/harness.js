// Node harness: runs lss.js with mocked Max / Live APIs.
const fs = require('fs'), path = require('path'), vm = require('vm');

function makeEnv(liveModel) {
  const out = [];
  const tasks = [];
  const buffers = {};
  const written = {};
  class Task {
    constructor(fn, ctx) { this.fn = fn; this.ctx = ctx; this.pending = false; tasks.push(this); }
    schedule() { this.pending = true; }
    cancel() { this.pending = false; }
  }
  class Folder {
    constructor(p) { this.dir = p; this.items = fs.existsSync(p) ? fs.readdirSync(p).sort() : []; this.i = 0; }
    reset() { this.i = 0; }
    get end() { return this.i >= this.items.length; }
    get filename() { return this.items[this.i]; }
    get filetype() { return fs.statSync(path.join(this.dir, this.items[this.i])).isDirectory() ? 'fold' : 'WAVE'; }
    next() { this.i++; }
    close() {}
  }
  class Buffer {
    constructor(name) { this.name = name; if (!buffers[name]) buffers[name] = { frames: 0, ch: 1, sr: 44100, data: [[]] }; this.b = buffers[name]; }
    send(msg, a, c) {
      if (msg === 'sizeinsamps') { this.b.frames = a; if (c) this.b.ch = c; this.b.data = Array.from({ length: this.b.ch }, () => new Array(a).fill(0)); }
      if (msg === 'replace') { // fake: 1 s stereo 48k; "<n>hz" in the name -> steady tone at n Hz
        this.b.frames = 48000; this.b.ch = 2; this.b.sr = 48000;
        const m = /(\d+)hz/.exec(a);
        const fn = m ? (i) => Math.sin(2 * Math.PI * +m[1] * i / 48000) : (i) => Math.sin(i / 10) * Math.exp(-i / 8000);
        this.b.data = [0, 1].map(() => Array.from({ length: 48000 }, (_, i) => fn(i)));
        this.b.file = a;
      }
      if (msg === 'sr') this.b.sr = a;
      if (msg === 'writewave') { written[a] = { frames: this.b.frames, ch: this.b.ch, sr: this.b.sr, data: this.b.data.map(d => d.slice()) }; }
    }
    framecount() { return this.b.frames; }
    channelcount() { return this.b.ch; }
    length() { return this.b.frames / this.b.sr * 1000; }
    peek(c, f, n) { return this.b.data[c - 1].slice(f, f + n); }
    poke(c, f, vals) { for (let i = 0; i < vals.length; i++) this.b.data[c - 1][f + i] = vals[i]; }
  }
  class File {
    constructor(p, mode) {
      this.p = p; this.mode = mode || 'read'; this.position = 0;
      if (this.mode === 'write') { this.isopen = true; this.buf = ''; this._eof = 0; return; }
      if (written[p]) { this.isopen = true; this.buf = 'x'.repeat(1000); }
      else if (fs.existsSync(p)) { this.isopen = true; this.buf = fs.readFileSync(p, 'utf8'); }
      else { this.isopen = false; this.buf = ''; }
      this._eof = this.buf.length;
    }
    get eof() { return this._eof; }
    set eof(v) { this._eof = v; this.buf = this.buf.slice(0, v); }
    readstring(n) { const s = this.buf.substr(this.position, n); this.position += s.length; return s; }
    writestring(s) { this.buf = this.buf.slice(0, this.position) + s; this.position += s.length; this._eof = this.buf.length; }
    close() { if (this.mode === 'write') { fs.mkdirSync(path.dirname(this.p), { recursive: true }); fs.writeFileSync(this.p, this.buf); } }
  }
  const LiveAPI = liveModel.LiveAPI;
  const ctx = {
    outlet: (n, ...a) => out.push([n, ...a.flat()]),
    post: () => {}, setinletassist() {}, setoutletassist() {},
    arrayfromargs: (args) => Array.prototype.slice.call(args),
    Task, Folder, Buffer, File, LiveAPI,
    max: { os: 'macintosh', apppath: 'Macintosh HD:/Applications/Max.app' },
    patcher: { filepath: (liveModel.devDir || '/tmp/lssdev') + '/Live Sample Swapper.amxd' },
    Math, Date, Number, String, Array, Object, JSON, parseInt, console,
  };
  vm.createContext(ctx);
  vm.runInContext(fs.readFileSync(path.join(__dirname, '../device/lss.js'), 'utf8'), ctx, { filename: 'lss.js' });
  const run = () => { // drain tasks
    for (let guard = 0; guard < 500; guard++) {
      const t = tasks.find(t => t.pending);
      if (!t) return;
      t.pending = false; t.fn.call(t.ctx);
    }
    throw new Error('task loop');
  };
  return { ctx, out, run, buffers, written };
}

// ---------- fake Live set
function makeLive() {
  const objs = {};
  let nextId = 1;
  const add = (o) => { o.id = nextId++; objs[o.id] = o; return o; };
  const song = add({ type: 'song', tempo: 120, loop_start: 0, loop_length: 64 });
  const app = add({ type: 'app', major: 12, minor: 4 });
  const track = add({ type: 'track', has_audio_input: 1, arrangement_clips: [], clip_slots: [] });
  const mkClip = (start, len, file) => add({ type: 'clip', is_audio_clip: 1, start_time: start, end_time: start + len, file_path: file,
    name: 'c' + start, color: 123, gain: 0.5, pitch_coarse: 0, pitch_fine: 0, warping: 1, length: len, parent: track });
  [0, 8, 16, 24, 32, 40, 48].forEach(b => track.arrangement_clips.push(mkClip(b, 2, '/proj/Samples/pad.wav')));
  track.arrangement_clips.push(mkClip(80, 2, '/proj/Samples/pad.wav')); // outside loop
  const slot = add({ type: 'slot', has_clip: 1 }); slot.clip = mkClip(0, 4, '/proj/Samples/pad.wav'); slot.clip.parent = slot; slot.parent = track;
  track.clip_slots.push(slot);
  const calls = [];
  function resolve(p) {
    p = p.trim();
    let m = /^id (\d+)(.*)$/.exec(p);
    let o, rest;
    if (m) { o = objs[+m[1]]; rest = m[2].trim(); }
    else if (p.startsWith('this_device canonical_parent')) { o = track; rest = p.slice('this_device canonical_parent'.length).trim(); }
    else if (p.startsWith('live_set view detail_clip')) { return null; }
    else if (p === 'live_app') { return app; }
    else if (p.startsWith('live_set')) { o = song; rest = p.slice(8).trim(); }
    for (const part of rest ? rest.split(' ') : []) {
      if (!o) return null;
      if (part === 'clip') o = o.clip; else if (part === 'canonical_parent') o = o.parent; else if (part === 'sample') o = o.sample;
    }
    return o || null;
  }
  class LiveAPI {
    constructor(a, b) { const p = typeof a === 'function' ? b : a; this.o = resolve(p); this.id = this.o ? this.o.id : 0; this.unquotedpath = 'id ' + this.id; }
    get(k) {
      const v = this.o[k];
      if (Array.isArray(v)) return v.flatMap(x => ['id', x.id]);
      return [v];
    }
    set(k, v) { this.o[k] = v; calls.push(['set', this.id, k, v]); }
    call(fn, ...a) {
      calls.push([fn, this.id, ...a]);
      if (fn === 'get_major_version') return [this.o.major];
      if (fn === 'get_minor_version') return [this.o.minor];
      if (fn === 'delete_clip' && this.o.type === 'track') { const id = a[1]; this.o.arrangement_clips = this.o.arrangement_clips.filter(c => c.id !== id); }
      if (fn === 'create_audio_clip' && this.o.type === 'track') { const c = mkClip(a[1], 1, a[0]); this.o.arrangement_clips.push(c); }
      if (fn === 'delete_clip' && this.o.type === 'slot') { this.o.has_clip = 0; this.o.clip = null; }
      if (fn === 'create_audio_clip' && this.o.type === 'slot') { this.o.has_clip = 1; this.o.clip = mkClip(0, 1, a[0]); this.o.clip.parent = this.o; }
    }
  }
  return { LiveAPI, track, song, calls, app };
}

module.exports = { makeEnv, makeLive };
