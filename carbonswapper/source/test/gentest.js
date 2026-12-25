const assert = require('assert');
const { build } = require('./gensim');
const SR = 44100;
const sampleBuf = { data: [new Array(44100).fill(0).map((_, i) => i < 10 ? 1 : 0.5)] }; // mono 1s
const B = { bufA: sampleBuf, bufB: { data: [[0, 0]] }, hits: { data: [[0.5, 100, 0, 2.0, 50, 12, 2.0001, 10, 0]] } };
// --- CLIPS mode: hits at beat 0.5 and 2.0 (third hit too close, same sample range)
let { step, P } = build(B, { mode: 0, nhits: 2, tempo: 120, ready: 1, psrca: 44100, active: 0, match: 1, pfo: 0, playing: 1, songtime: 0 });
const beatsPerSample = 120 / 60 / SR;
let trig = [], out = [];
// in3 = fase di plugphasor~ (0..1 per beat, sample-accurate) - qui simulata
// senza jitter/latenza: la progressione sample-per-sample ora viene da questo
// segnale, songtime resta solo l'ancora per il beat intero.
for (let n = 0; n < SR * 2; n++) {
  const trueBeat = n * beatsPerSample;
  P.songtime = trueBeat;
  const r = step(0, 0, trueBeat % 1);
  if (r[3]) trig.push(n);
  out.push(r[0]);
}
console.log('CLIPS triggers at samples:', trig, 'expected', [0.5, 2.0].map(b => b / beatsPerSample));
assert.deepStrictEqual(trig, [11025, 44100]);
// first voice: match 100ms -> 4410 samples sounding then silent
const firstNZ = out.findIndex(v => v !== 0);
assert(firstNZ >= 11025 && firstNZ <= 11026, 'starts at hit sample, got ' + firstNZ);
assert(out[11025 + 4000] !== 0 && out[11025 + 4500] === 0, 'match length 100ms');
// second hit len 50ms
assert(out[44100 + 2000] !== 0 && out[44100 + 2300] === 0, 'match length 50ms');
// second hit +12 st -> reads source twice as fast: source 0.5 region begins at src idx 10 -> out idx 5
const fi = 0.5 * 44.1;   // fade-in anti-click 0.5 ms
assert(Math.abs(out[44105] - 0.5 * 5 / fi) < 1e-6 && Math.abs(out[44104] - 4 / fi) < 1e-6, 'semitone offset per hit (2x speed)');
assert(Math.abs(out[11030] - 5 / fi) < 1e-6, 'first hit at 1x');

// --- loop jump back to 0.5 exactly should retrigger
({ step, P } = build(B, { mode: 0, nhits: 2, tempo: 120, ready: 1, psrca: 44100, active: 0, playing: 1, songtime: 0.4 }));
trig = [];
const seq = [];
for (let n = 0; n < 30000; n++) seq.push(0.4 + n * beatsPerSample);          // cross 0.5
for (let n = 0; n < 3000; n++) seq.push(0.5 + n * beatsPerSample);            // jump back exactly onto 0.5
seq.forEach((b, n) => { P.songtime = b; if (step(0, 0, b % 1)[3]) trig.push(n); });
console.log('loop retrigger at:', trig);
assert.strictEqual(trig.length, 2);

// --- CLIPS with REALISTIC jittery/stale polling (the exact bug Marco hit live):
// songtime updated only every ~30ms (not every sample, like the two tests above),
// and each reading reflects the song position from a bit in the past (simulated
// read latency), across several repeats of a looped region. The engine must
// still catch every hit, not just the first one of each loop.
{
  const tempo2 = 130;
  const beatsPerSample2 = tempo2 / 60 / SR;
  const loopBeats = 4;
  const loopDur = Math.round(loopBeats / beatsPerSample2);
  const hitsData = [];
  [0, 1, 2, 3].forEach(b => hitsData.push(b, 50, 0));
  const B4 = { bufA: sampleBuf, bufB: { data: [[0, 0]] }, hits: { data: [hitsData] } };
  const { step, P } = build(B4, { mode: 0, nhits: 4, tempo: tempo2, ready: 1, psrca: 44100, active: 0, playing: 1, songtime: 0 });
  const pollInterval = Math.round(0.03 * SR); // ~30ms, like bcpoll()'s [metro 30]
  const lag = 500;                            // simulated staleness of each reading
  const totalLoops = 3;
  const totalSamples = loopDur * totalLoops;
  let lastPollAt = -Infinity;
  const trigsJ = [];
  for (let n = 0; n < totalSamples; n++) {
    if (n - lastPollAt >= pollInterval) {
      lastPollAt = n;
      const srcSample = Math.max(0, n - lag);
      P.songtime = (srcSample * beatsPerSample2) % loopBeats;
    }
    // in3 = fase di plugphasor~: sempre accurata ed istantanea (nessun
    // ritardo/jitter qui, a differenza di songtime sopra) - e' il punto
    // centrale del fix: l'avanzamento non dipende piu' dal polling.
    const trueBeat = (n * beatsPerSample2) % loopBeats;
    if (step(0, 0, trueBeat % 1)[3]) trigsJ.push(n);
  }
  console.log('jittery-poll CLIPS triggers:', trigsJ.length, 'expected', 4 * totalLoops);
  assert.strictEqual(trigsJ.length, 4 * totalLoops, 'must catch every hit across all loops despite stale/jittery polling');
  console.log('JITTERY POLL CLIPS OK');
}

// --- FOLLOW mode (onset detector): hits with silence between, hold, release in MATCH
({ step, P } = build(B, { mode: 1, thresh: 0.1, hyst: 0.5, hold: 30, release: 20, ready: 1, psrca: 44100, active: 0, match: 1, pfo: 5 }));
trig = []; let wet = [];
const sig = (n) => { // two hits: 0..0.2s and 0.5..0.6s, with a tremolo dip that must NOT retrigger
  const t = n / SR;
  if (t < 0.2) return 0.8 * (1 - 0.6 * (t > 0.05 && t < 0.06));
  if (t >= 0.5 && t < 0.6) return 0.5;
  return 0;
};
for (let n = 0; n < SR; n++) { const r = step(sig(n), sig(n), 0); if (r[3]) trig.push(n); wet.push(r[0]); }
console.log('FOLLOW triggers at:', trig);
assert.deepStrictEqual(trig, [0, 22050]);
// released (match): wet silent shortly after dry ends (0.2s + ~release detect + 5ms fade)
const lastNZ1 = wet.slice(0, 20000).map((v, i) => v !== 0 ? i : -1).reduce((a, b) => Math.max(a, b));
console.log('first voice ends at', (lastNZ1 / SR * 1000).toFixed(1), 'ms (dry ends at 200 ms)');
assert(lastNZ1 / SR < 0.27); // = dry end + envelope release (~55 ms @20ms) + fade

// --- FOLLOW: legato 16th-note chords, NO silence between hits (Marco's bug report)
// Each new chord has a brief attack bump (like a real synth) then settles into a
// sustain that never drops back to 0: the old level-based re-arm would miss all
// of these after the first. The onset detector must catch every one.
{
  const { step: stepL } = build(B, { mode: 1, thresh: 0.1, hyst: 0.5, hold: 30, ready: 1, psrca: 44100, active: 0 });
  const stepMs = 106.4; // 16th @ 141 bpm
  const nChords = 8;
  const sigL = (n) => {
    const t = n / SR * 1000;
    const i = Math.floor(t / stepMs);
    const phase = t - i * stepMs;
    const attack = phase < 8 ? 0.55 + 0.4 * (phase / 8) : 0.55; // quick bump then sustain, never to 0
    return attack;
  };
  const trigL = [];
  for (let n = 0; n < SR * (nChords * stepMs / 1000); n++) { if (stepL(sigL(n), sigL(n), 0)[3]) trigL.push(n); }
  const trigMs = trigL.map(n => (n / SR * 1000).toFixed(1));
  console.log('legato 16ths, onsets detected at (ms):', trigMs.join(', '));
  assert.strictEqual(trigL.length, nChords, 'must catch all ' + nChords + ' legato onsets, got ' + trigL.length);
  for (let i = 0; i < nChords; i++) assert(Math.abs(trigL[i] / SR * 1000 - i * stepMs) < 6, 'onset ' + i + ' on time');
  console.log('LEGATO 16TH ONSET DETECTION OK');
}

// --- kill fades in ~3ms
({ step, P } = build(B, { mode: 1, thresh: 0.1, ready: 1, psrca: 44100, active: 0, audid: 0 }));
P.audid = 1; wet = [];
for (let n = 0; n < 2000; n++) { if (n === 1000) P.killid = 1; wet.push(step(0, 0, 0)[0]); }
assert(wet[999] !== 0 && wet[1000 + 140] === 0, 'kill within 3.2ms');
console.log('ALL GEN LOGIC TESTS PASSED');

// --- Match Vol: dry at 0.5, candidate at 1.0 -> autog ~0.5 (-6 dB)
{
  const big = { data: [new Array(44100 * 8).fill(1.0)] };
  const B2 = { bufA: big, bufB: { data: [[0, 0]] }, hits: { data: [[0, 0, 0]] } };
  const { step, P } = build(B2, { mode: 1, thresh: 0.1, ready: 1, psrca: 44100, active: 0, automatch: 1, pgain: 1 });
  P.audid = 1; let r;
  for (let n = 0; n < 44100 * 6; n++) r = step(0.5, 0.5, 0);
  console.log('Match Vol gain after 6 s:', r[4].toFixed(3), 'out', r[0].toFixed(3));
  assert(Math.abs(r[4] - 0.5) < 0.03 && Math.abs(r[0] - 0.5) < 0.03);
  console.log('MATCH VOL OK');
}

// --- Playhead (out6): follows the lead voice's position in source-file ms, -1 when silent
{
  const B3 = { bufA: sampleBuf, bufB: { data: [[0, 0]] }, hits: { data: [[0, 0, 0]] } };
  const { step } = build(B3, { mode: 1, thresh: 0.1, ready: 1, psrca: 44100, active: 0, audid: 0 });
  let r = step(0, 0, 0);
  assert.strictEqual(r[5], -1, 'no voice yet -> -1');
  // trigger via audition-like path: FOLLOW needs signal above threshold
  const seq = [];
  for (let n = 0; n < 3000; n++) seq.push(0.5);
  let last = -1, sawStart = false;
  seq.forEach((x) => { const rr = step(x, x, 0); if (rr[5] >= 0) { sawStart = sawStart || rr[5] < 2; last = rr[5]; } });
  console.log('playhead after 3000 samples (~68ms):', last.toFixed(2), 'ms');
  assert(sawStart, 'playhead starts near 0');
  assert(Math.abs(last - 3000 / 44100 * 1000) < 2, 'playhead advances in real time with source');
  console.log('PLAYHEAD OK');
}
