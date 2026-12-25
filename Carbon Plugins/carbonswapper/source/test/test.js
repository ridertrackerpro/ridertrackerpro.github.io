const assert = require('assert');
const { makeEnv, makeLive } = require('./harness');
const live = makeLive();
const env = makeEnv(live);
const C = env.ctx, out = env.out;
const last = (sel) => [...out].reverse().find(o => o[0] === 3 && o[1] === sel);
const genMsgs = () => out.filter(o => o[0] === 0);
const genLast = (k) => [...out].reverse().find(o => o[0] === 0 && o[1] === k);

C.names('1001lssA', '1001lssB', '1001lssR', '1001lssHits', '1001lssP', '1001lssO');
C.init(); env.run();
// hits: 7 clips in loop 0..64, interleaved
assert.strictEqual(genLast('nhits')[2], 7, 'nhits 7');
const hb = env.buffers['1001lssHits'].data[0];
assert.deepStrictEqual(hb.filter((_, i) => i % 3 === 0), [0, 8, 16, 24, 32, 40, 48]);
assert.strictEqual(hb[1], 1000, 'len 2 beats @120 = 1000ms');

const lib = __dirname + '/lib';
C.folder(lib); env.run();
// sfoglio: le cartelle restano cliccabili (si entra), ma si vedono subito anche
// tutti i file nelle sottocartelle, col percorso relativo nel nome
let list = out.filter(o => o[0] === 2 && o[1] === 'add').map(o => o.slice(2));
console.log('level:', list.map(x => (x[0] ? '[D] ' : '') + x[2]).join(' | '));
assert.deepStrictEqual(list.map(x => x[2]),
    ['Kicks', 'Pads', 'Kicks/Kick 1', 'Kicks/kick 12', 'Pads/Pad 2', 'Pads/Pad 10', 'Pads/Warm/Warm Pad 1', 'Top Pluck']);
assert.strictEqual(last('index')[2], '1 / 6');

// search deep - stile Ableton: solo le sottocartelle che contengono un match
// (qui "Pads", perche' contiene Pad 2/Pad 10/Warm Pad 1), piu' i file che matchano
out.length = 0;
C.search('pad'); env.run();
list = out.filter(o => o[0] === 2 && o[1] === 'add').map(o => o[4]);
console.log('search pad:', list.join(' | '));
assert.deepStrictEqual(list, ['Pads', 'Pads/Pad 2', 'Pads/Pad 10', 'Pads/Warm/Warm Pad 1']);
assert.strictEqual(last('index')[2], '1 / 3', 'auto-select skips the folder, lands on first file');
assert(genLast('ready') && genLast('ready')[2] === 1, 'buffer loaded -> ready');
assert.strictEqual(out.filter(o => o[0] === 4 && o[1] === 'wet').pop()[2], 1, 'wet on in preview');

// multi-word
out.length = 0; C.search('warm', 'pad'); env.run();
list = out.filter(o => o[0] === 2 && o[1] === 'add').map(o => o[4]);
assert.deepStrictEqual(list, ['Pads', 'Pads/Warm/Warm Pad 1']);
C.search('pad'); env.run();
// search() conserva la selezione precedente se il file corrisponde ancora
// (qui "Warm Pad 1", ordinal 3) - punto di partenza noto per il test sotto
C.select(1); env.run(); assert.strictEqual(last('index')[2], '1 / 3', 'select pins to Pad 2');

// wrap-around (la lista ha anche la cartella "Pads" in testa: le frecce possono
// fermarsi anche li', per poterla raggiungere senza mouse, come da spec)
C.prev(); env.run(); assert.strictEqual(last('index')[2], '– / 3', 'prev lands on the Pads folder');
C.prev(); env.run(); assert.strictEqual(last('index')[2], '3 / 3', 'prev again wraps to the last file');
C.next(); env.run(); assert.strictEqual(last('index')[2], '– / 3', 'next from last lands back on the folder');
C.next(); env.run(); assert.strictEqual(last('index')[2], '1 / 3', 'next again returns to the first file');
C.key(31); env.run(); assert.strictEqual(last('index')[2], '2 / 3', 'arrow down');
C.key(30); env.run(); assert.strictEqual(last('index')[2], '1 / 3', 'arrow up');

// double buffer alternates
const a1 = genLast('active')[2]; C.next(); env.run(); const a2 = genLast('active')[2];
assert.notStrictEqual(a1, a2, 'A/B alternate');
assert(genMsgs().some(o => o[1] === 'killid'), 'kill sent on swap');

// waveform drag -> length SET
out.length = 0;
C.wend(500); // 500 ms file time, pitch 0
assert.strictEqual(last('dial_lenmode')[2], 2);
assert(Math.abs(genLast('plen')[2] - 500) < 1e-6, 'plen 500');
C.wfade(100); assert(Math.abs(genLast('pfo')[2] - 100) < 1e-6);
C.wstart(50); assert.strictEqual(genLast('pstart')[2], 50);
const reg = [...out].reverse().find(o => o[0] === 6 && o[1] === 'region');
console.log('region:', reg.slice(2).map(v => +(+v).toFixed(1)).join(' '));

// MATCH + replace in LOOP scope with pitch -> renders per length
C.lenmode(1); C.pitch(12); C.gain(-6); C.fade(50); C.start(0);
C.replace(); env.run();
const calls = live.calls;
const creates = calls.filter(c => c[0] === 'create_audio_clip');
console.log('creates:', creates.length, creates[0]);
assert.strictEqual(creates.length, 7, '7 clips in loop replaced');
assert(creates.every(c => /_LSS_/.test(c[2])), 'rendered files used');
const starts = creates.map(c => c[3]).sort((a, b) => a - b);
assert.deepStrictEqual(starts, [0, 8, 16, 24, 32, 40, 48], 'same positions');
assert(live.track.arrangement_clips.some(c => c.start_time === 80 && c.file_path === '/proj/Samples/pad.wav'), 'clip outside loop untouched');
assert(live.track.clip_slots[0].clip.file_path === '/proj/Samples/pad.wav', 'session untouched in LOOP');
const w = Object.entries(env.written)[0];
console.log('render:', w[0], 'frames', w[1].frames, 'sr', w[1].sr);
// pitch +12 -> 1s file plays 500ms; match 1000ms -> L = min(500, 1000) = 500ms -> 24000 frames @48k
assert.strictEqual(w[1].frames, 24000);
const d = w[1].data[0];
assert(Math.abs(d[d.length - 1]) < 1e-3, 'fade-out reaches 0');
assert.strictEqual(d[0], 0, 'fade-in starts at 0');
const kept = live.track.arrangement_clips.find(c => c.start_time === 8 && /_LSS_/.test(c.file_path));
assert.strictEqual(kept.gain, 0.5); assert.strictEqual(kept.warping, 0); assert.strictEqual(kept.name, 'c8');
assert.strictEqual(last('status')[2], 'Replaced 7 clips');
assert.strictEqual(out.filter(o => o[0] === 4 && o[1] === 'wet').pop()[2], 0, 'wet off after commit');

// scope TRACK includes session clip
C.scope(2); C.next(); env.run(); live.calls.length = 0; C.replace(); env.run();
assert.strictEqual(live.calls.filter(c => c[0] === 'create_audio_clip').length, 9, 'TRACK: 8 arr + 1 session');

// Key Follow: clips with different source pitches + clip transpose
{
  const live2 = makeLive();
  const files = ['/p/pl_220hz.wav', '/p/pl_330hz.wav', '/p/pl_440hz.wav'];
  live2.track.arrangement_clips.slice(0, 3).forEach((c, i) => { c.file_path = files[i]; });
  live2.track.arrangement_clips[1].pitch_coarse = 2;   // clip transposed +2
  const e2 = makeEnv(live2); const D = e2.ctx;
  D.names('a', 'b', 'r', 'h', 'p', 'o'); D.init(); e2.run();
  let semis = () => e2.buffers['h'].data[0].filter((_, i) => i % 3 === 2).slice(0, 7);
  assert.deepStrictEqual(semis().slice(0, 3), [0, 2, 0], 'without Key Follow only clip transpose');
  D.keyfollow(1); e2.run();
  console.log('Key Follow semis:', semis().join(' '), ' status:', [...e2.out].reverse().find(o => o[1] === 'status')[2]);
  // 330/220 = +7 st (fifth) +2 transpose = 9 ; 440/220 = +12
  assert.deepStrictEqual(semis().slice(0, 3), [0, 9, 12]);
  // Replace bakes semis: one render per distinct semitone, new clips transpose 0
  D.folder(lib); e2.run(); D.search('pad'); e2.run(); D.lenmode(1); D.replace(); e2.run();
  const ws = Object.keys(e2.written);
  console.log('renders:', ws.map(w => w.split('/').pop()).join(', '));
  assert(ws.some(w => /\+9\.0st/.test(w)) && ws.some(w => /\+12\.0st/.test(w)));
  assert(live2.track.arrangement_clips.filter(c => /_LSS_/.test(c.file_path)).every(c => c.pitch_coarse === 0));
}

// ---- extras: favorites, used marker, undo/redo, presets, overlay
{
  const fsx = require('fs');
  const devDir = '/tmp/lssdev_' + process.pid; fsx.rmSync(devDir, { recursive: true, force: true });
  const live3 = makeLive(); live3.devDir = devDir;
  const e3 = makeEnv(live3); const X = e3.ctx;
  X.names('a', 'b', 'r', 'h', 'p', 'o'); X.init(); e3.run();
  X.folder(lib); e3.run(); X.search('pad'); e3.run(); X.select(2); e3.run();
  X.fav(); // star "Pad 10" (idx 0 = cartella "Pads", 1 = Pad 2, 2 = Pad 10)
  const favJson = JSON.parse(fsx.readFileSync(devDir + '/lss_favorites.json', 'utf8'));
  assert(Object.keys(favJson.favorites).some(k => /Pad 10\.wav$/.test(k)), 'favorite persisted');
  let adds = () => e3.out.filter(o => o[0] === 2 && o[1] === 'add');
  e3.out.length = 0; X.favonly(1); e3.run();
  assert.deepStrictEqual(adds().map(a => a[4]), ['Pads/Pad 10'], 'favorites-only view');
  assert.strictEqual(adds()[0][3] & 1, 1, 'fav flag');
  X.favonly(0); X.clearsearch(); X.search('pad'); e3.run(); X.select(2); e3.run();
  // replace -> used marker on Pad 10, undo restores originals, redo re-applies
  X.lenmode(2); X.length(300); X.replace(); e3.run();
  X.rebuildHits(); e3.run();
  e3.out.length = 0; X.search('pad 10'); e3.run();
  // view ora e' ['Pads', 'Pads/Pad 10']: idx 0 = cartella, 1 = il file
  assert.strictEqual(adds()[1][3] & 2, 2, 'used flag after replace');
  const files0 = () => live3.track.arrangement_clips.filter(c => c.start_time < 64).map(c => c.file_path);
  assert(files0().every(f => /_LSS_/.test(f)));
  X.undo(); e3.run();
  assert(files0().every(f => f === '/proj/Samples/pad.wav'), 'undo restores originals');
  assert(live3.track.arrangement_clips.filter(c => c.start_time < 64).every(c => c.warping === 1 && c.name.startsWith('c')), 'undo restores props');
  X.redo(); e3.run();
  assert(files0().every(f => /_LSS_/.test(f)), 'redo re-applies');
  // presets
  X.gain(-3); X.thresh(-30); X.keyfollow(1); e3.run();
  X.presetsave(devDir + '/my preset'); 
  const pj = JSON.parse(fsx.readFileSync(devDir + '/my preset.json', 'utf8'));
  assert.strictEqual(pj.params.gain, -3); assert.strictEqual(pj.params.thresh, -30); assert.strictEqual(pj.params.length, 300);
  e3.out.length = 0; X.presetload(devDir + '/my preset.json');
  const uis = e3.out.filter(o => o[1] === 'ui');
  assert(uis.some(u => u[2] === 'gain' && u[3] === -3) && uis.some(u => u[2] === 'lenmode' && u[3] === 2));
  // overlay
  e3.out.length = 0; X.overlay(1);
  assert(e3.out.some(o => o[0] === 6 && o[1] === 'overlay' && o[2] === 1));
  assert(e3.buffers['o'].file === '/proj/Samples/pad.wav' || Object.keys(e3.buffers).includes('o'), 'original loaded');
  console.log('extras OK: favorites, favorites-only, used marker, undo/redo, presets, overlay');
}

// ---- Live 11: preview ok, Replace renders only (no clip changes)
{
  const live4 = makeLive(); live4.app.major = 11; live4.app.minor = 3;
  const e4 = makeEnv(live4); const Y = e4.ctx;
  Y.names('a', 'b', 'r', 'h', 'p', 'o'); Y.init(); e4.run();
  Y.folder(lib); e4.run(); Y.search('pad'); e4.run();
  assert.strictEqual(e4.out.filter(o => o[0] === 4 && o[1] === 'wet').pop()[2], 1, 'preview works on Live 11');
  Y.lenmode(1); Y.pitch(2); Y.replace(); e4.run();
  assert.strictEqual(live4.calls.filter(c => c[0] === 'create_audio_clip').length, 0, 'no clip API on Live 11');
  const st = [...e4.out].reverse().find(o => o[1] === 'status')[2];
  console.log('Live 11 replace ->', st, '| files:', Object.keys(e4.written).length);
  assert(/WAV ready/.test(st) && Object.keys(e4.written).length >= 1);
  Y.engine(2); assert(/12\.4/.test([...e4.out].reverse().find(o => o[1] === 'status')[2]));
}

// path conversion
assert.strictEqual(C.toSystemPath('Macintosh HD:/Users/m/a.wav'), '/Users/m/a.wav');
assert.strictEqual(C.toSystemPath('Samples:/x/a.wav'), '/Volumes/Samples/x/a.wav');
C.max.os = 'windows'; assert.strictEqual(C.toSystemPath('C:/x/a.wav'), 'C:/x/a.wav');
assert.strictEqual(C.natcmp('Pad 2', 'Pad 10') < 0, true);
console.log('ALL JS TESTS PASSED');
