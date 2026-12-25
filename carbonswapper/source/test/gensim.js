// Transpile lss_engine.genexpr into a JS per-sample function to verify the logic.
const fs = require('fs');
const src = fs.readFileSync(__dirname + '/../device/lss_engine.genexpr', 'utf8');
function build(buffers, params) {
  let decl = [], body = [];
  for (const line of src.split('\n')) {
    let m;
    if ((m = /^Buffer (\w+)\("(\w+)"\);/.exec(line))) decl.push(`const ${m[1]} = B["${m[1]}"];`);
    else if ((m = /^Data (\w+)\((\d+), (\d+)\);/.exec(line))) decl.push(`const ${m[1]} = {frames:${m[2]}, ch:${m[3]}, data: Array.from({length:${m[3]}},()=>new Array(${m[2]}).fill(0))};`);
    else if ((m = /^Param (\w+)\(([-\d.]+)\);/.exec(line))) decl.push(`P.${m[1]} = (P.${m[1]} ?? ${m[2]});`);
    else if ((m = /^History (\w+)\(([-\d.]+)\);/.exec(line))) decl.push(`H.${m[1]} = ${m[2]};`);
    else body.push(line);
  }
  let b = body.join('\n');
  const hist = [...src.matchAll(/^History (\w+)/gm)].map(m => m[1]);
  const pars = [...src.matchAll(/^Param (\w+)/gm)].map(m => m[1]);
  for (const h of hist) b = b.replace(new RegExp(`\\b${h}\\b`, 'g'), `H.${h}`);
  for (const p of pars) b = b.replace(new RegExp(`(?<![."])\\b${p}\\b(?!\\s*\\()`, 'g'), `P.${p}`);
  b = b.replace(/interp="linear"/g, '"linear"');
  b = b.replace(/samplerate/g, 'SR');
  const vars = new Set([...b.matchAll(/^\s*([a-z_]\w*)\s*(?:\+)?=(?!=)/gm)].map(m => m[1]).filter(v => !/^(out\d)$/.test(v)));
  vars.add('i');
  const fn = `
    ${decl.join('\n')}
    return function(in1, in2, in3) { let ${[...vars].join(',')}; let out1,out2,out3,out4,out5,out6;
      ${b.replace(/for \(i = 0;/g, 'for (i = 0;')}
      return [out1,out2,out3,out4,out5,out6]; };`;
  const helpers = {
    peek(buf, idx, ch, interp) {
      const d = buf.data[ch]; if (!d) return 0;
      if (interp === 'linear') { const i0 = Math.floor(idx), f = idx - i0; const a = d[i0] ?? 0, c = d[i0 + 1] ?? 0; return (i0 < 0 || i0 >= d.length) ? 0 : a + (c - a) * f; }
      const i = Math.floor(idx); return (i < 0 || i >= d.length) ? 0 : d[i];
    },
    poke(buf, v, idx, ch) { buf.data[ch][idx] = v; },
    dim: (buf) => buf.data[0].length, channels: (buf) => buf.data.length,
  };
  const P = params, H = {};
  const f = new Function('B', 'P', 'H', 'SR', 'peek', 'poke', 'dim', 'channels', 'abs', 'max', 'min', 'exp', 'sqrt', 'pow', fn);
  return { step: f(buffers, P, H, 44100, helpers.peek, helpers.poke, helpers.dim, helpers.channels, Math.abs, Math.max, Math.min, Math.exp, Math.sqrt, Math.pow), P, H };
}
module.exports = { build };
