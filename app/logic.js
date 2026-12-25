// Brush protocol, plaque model and grading. Shared by the app and its tests.
// Formulas match firmware/BristleLite/brush_core.h.
(function (root) {
  const UUID = n => `b157000${n}-5c1e-4b1d-9e0a-627269737401`;
  const STATE = ['idle', 'scan', 'brush', 'paused', 'charging', 'fault'];
  const MODES = ['Rotary', 'Vibration', 'Both'];
  const OP = { BRUSH: 1, STOP: 2, SCAN: 3, MODE: 4, PLAN: 5, ZERO: 6, REF: 7, NEXT: 8, TRAIN: 9 };
  const ERRORS = ['', 'Battery too low. Charge the brush first.', 'The brush head is jammed. Switch off, clear it, then try again.',
    'The light sensor stopped answering.', 'Unplug the charger first.', 'No clear reading. Rest the bristle tips on the tooth.',
    'It took too long, so the brush stopped.', 'Show the brush a clean tooth first (Settings).'];
  const QUADS = ['Upper left', 'Upper right', 'Lower left', 'Lower right'];
  const SURF = ['outside', 'chewing side', 'inside'];
  const zoneName = z => `${QUADS[Math.floor(z / 3)]}, ${SURF[z % 3]}`;
  const clamp = (v, a, b) => Math.min(b, Math.max(a, v));
  const DEFAULT_MODEL = { bias: -2.2, w1: 3, w2: 0.5, ref: 0.25 };

  function parseStatus(d) {
    const u = i => d.getUint16(i, true), f = d.getUint8(3);
    return { state: STATE[d.getUint8(0)] || 'idle', zone: d.getUint8(1), mode: d.getUint8(2),
      tooHard: !!(f & 1), charging: !!(f & 2), scanned: !!(f & 4), stalled: !!(f & 8), lowBattery: !!(f & 16), refSet: !!(f & 32),
      battery: d.getUint8(4), motor: d.getUint8(5), pressure: u(6) / 100, zoneLeft: u(8) / 10, elapsed: u(10) / 10,
      roll: d.getInt8(12) * 2, pitch: d.getInt8(13) * 2, volts: u(14) / 1000, error: d.getUint8(16) };
  }
  function parseReading(d) {
    const u = i => d.getUint16(i, true);
    return { zone: d.getUint8(0), count: d.getUint8(1) & 127, training: !!(d.getUint8(1) & 128),
      f415: u(2), f515: u(4), f555: u(6), f630: u(8), f680: u(10), clear: u(12), plaque: d.getUint8(14), quality: d.getUint8(15) };
  }
  function packModel(m) { const b = new DataView(new ArrayBuffer(20)); [m.bias, m.w1, m.w2, m.ref, 0].forEach((v, i) => b.setFloat32(i * 4, v, true)); return new Uint8Array(b.buffer); }
  function parseModel(d) { const f = i => d.getFloat32(i * 4, true); return { bias: f(0), w1: f(1), w2: f(2), ref: f(3) }; }

  const ratio = s => (s.f630 + s.f680) / Math.max(1, s.f515 + s.f555);
  const features = (s, ref) => [Math.log(Math.max(ratio(s), 1e-3) / Math.max(ref, 1e-3)), Math.log((s.f630 + 5) / (s.f680 + 5))];
  const sigmoid = z => 1 / (1 + Math.exp(-clamp(z, -30, 30)));
  const score = (s, m) => { const [a, b] = features(s, m.ref); return 100 * sigmoid(m.bias + m.w1 * a + m.w2 * b); };

  // Logistic regression by gradient descent. samples: [{x:[f1,f2], y:0|1}]
  function fit(samples) {
    const n = samples.length, mean = [0, 0], sd = [0, 0];
    samples.forEach(s => s.x.forEach((v, i) => mean[i] += v / n));
    samples.forEach(s => s.x.forEach((v, i) => sd[i] += (v - mean[i]) ** 2 / n));
    for (let i = 0; i < 2; i++) sd[i] = Math.max(Math.sqrt(sd[i]), 0.05);
    let w = [0, 0], b = 0;
    for (let k = 0; k < 1500; k++) {
      const g = [0, 0]; let gb = 0;
      for (const s of samples) {
        const z = s.x.map((v, i) => (v - mean[i]) / sd[i]);
        const e = sigmoid(b + w[0] * z[0] + w[1] * z[1]) - s.y;
        g[0] += e * z[0] / n; g[1] += e * z[1] / n; gb += e / n;
      }
      w = w.map((v, i) => v - 0.5 * (g[i] + 0.03 * v)); b -= 0.5 * gb;
    }
    const w1 = w[0] / sd[0], w2 = w[1] / sd[1];
    return { w1, w2, bias: b - w1 * mean[0] - w2 * mean[1] };
  }
  // Accuracy on readings each model did not see (5 folds). This is the number to quote.
  function crossCheck(samples) {
    let tp = 0, tn = 0, fp = 0, fn = 0;
    const by = [0, 1].map(y => samples.filter(s => s.y === y));
    const fold = new Map(); by.forEach(g => g.forEach((s, i) => fold.set(s, i % 5)));
    for (let k = 0; k < 5; k++) {
      const train = samples.filter(s => fold.get(s) !== k), test = samples.filter(s => fold.get(s) === k);
      if (!test.length || !train.some(s => s.y) || !train.some(s => !s.y)) continue;
      const m = fit(train);
      for (const s of test) { const p = m.bias + m.w1 * s.x[0] + m.w2 * s.x[1] > 0; s.y ? (p ? tp++ : fn++) : (p ? fp++ : tn++); }
    }
    return { accuracy: (tp + tn) / Math.max(1, tp + tn + fp + fn), found: tp / Math.max(1, tp + fn), falseAlarm: fp / Math.max(1, fp + tn), tp, tn, fp, fn };
  }

  const avg = a => a.length ? a.reduce((x, y) => x + y, 0) / a.length : null;
  const grade = p => p == null ? '–' : p < 20 ? 'A' : p < 35 ? 'B' : p < 50 ? 'C' : p < 70 ? 'D' : 'F';
  const quad = (zones, q) => avg(zones.slice(q * 3, q * 3 + 3).filter(v => v != null));
  const overall = zones => avg(zones.filter(v => v != null));
  function advice(zones, history) {
    const out = [], known = zones.map((p, z) => ({ p, z })).filter(o => o.p != null).sort((a, b) => b.p - a.p);
    if (!known.length) return ['Do a scan to get tips.'];
    const worst = known[0];
    if (worst.p < 20) out.push('Low red glow everywhere. Keep doing what you’re doing.');
    else out.push(`Spend longer on ${zoneName(worst.z).toLowerCase()}. It had the strongest red glow.`);
    const inside = avg(known.filter(o => o.z % 3 === 2).map(o => o.p)), outside = avg(known.filter(o => o.z % 3 === 0).map(o => o.p));
    if (inside != null && outside != null && inside > outside + 15) out.push('Your inside surfaces score worse than the outside. Tilt the brush upright behind the front teeth.');
    const last3 = history.slice(0, 3);
    if (last3.length === 3) {
      const stuck = zones.findIndex((_, z) => last3.every(h => h.zones[z] != null && h.zones[z] >= 60));
      if (stuck >= 0) out.push(`${zoneName(stuck)} stayed high for three scans in a row. Mention it at your next dental visit.`);
    }
    out.push('Keep your regular dental check-ups, whatever the grade says.');
    return out;
  }
  root.BL = { UUID, STATE, MODES, OP, ERRORS, QUADS, SURF, zoneName, clamp, DEFAULT_MODEL, parseStatus, parseReading, packModel, parseModel, ratio, features, score, fit, crossCheck, avg, grade, quad, overall, advice };
  if (typeof module !== 'undefined') module.exports = root.BL;
})(typeof window !== 'undefined' ? window : globalThis);
