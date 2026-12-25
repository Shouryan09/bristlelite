(function () {
  const $ = s => document.querySelector(s), app = $('#app');
  const KEY = 'bristlelite.v1';
  const blank = () => ({ name: '', plan: '', scans: [], samples: [], model: { ...BL.DEFAULT_MODEL }, refSet: false, trained: null });
  let db = blank(); try { db = { ...db, ...JSON.parse(localStorage.getItem(KEY) || '{}') }; } catch {}
  // Made-up demo results stay in memory, so they never mix with real ones.
  let demoDb = null; const data = () => brush?.demo ? demoDb : db;
  const save = () => { if (!brush?.demo) try { localStorage.setItem(KEY, JSON.stringify(db)); } catch { say('This browser is not saving results.'); } };
  let brush = null, st = null, view = 'welcome', detail = null, zoneSel = null, message = '', live = null, waitTrain = null, wasState = 'idle';
  const esc = s => String(s).replace(/[&<>"']/g, c => `&#${c.charCodeAt(0)};`);
  const say = m => { message = m; render(); };
  const when = t => new Date(t).toLocaleString([], { month: 'short', day: 'numeric', hour: 'numeric', minute: '2-digit' });
  const color = p => p == null ? '#8d96a6' : p < 35 ? '#2a7f9f' : p < 50 ? '#a06a06' : '#b83d46';

  const logo = `<svg class="logo" viewBox="0 0 100 100" role="img" aria-label="BristleLite"><circle cx="50" cy="50" r="48" fill="#fff" stroke="#1c2569" stroke-width="4"/><circle cx="50" cy="50" r="31" fill="none" stroke="#7fd6d2" stroke-width="1.5"/><g fill="none" stroke="#7fd6d2" stroke-width="1.2"><ellipse cx="50" cy="50" rx="13" ry="31"/><ellipse cx="50" cy="50" rx="24" ry="31"/><ellipse cx="50" cy="50" rx="31" ry="11"/><ellipse cx="50" cy="50" rx="31" ry="22"/></g><path d="M46 22h11v3h-7v2h7v3h-7v2h7v3h-7v9l4 7v7h-8v-7l3-7zM45 60h10v13H45z" fill="#1c2569"/><circle cx="50" cy="65" r="2.5" fill="#fff"/></svg>`;
  function badge(p, size) {                      // letter grade with a ring showing the score
    const v = p == null ? 0 : 100 - p, c = 2 * Math.PI * 40;
    return `<svg width="${size}" height="${size}" viewBox="0 0 100 100" role="img" aria-label="Grade ${BL.grade(p)}"><circle cx="50" cy="50" r="40" fill="#fff" stroke="#d5d3cd" stroke-width="12"/><circle cx="50" cy="50" r="40" fill="none" stroke="${color(p)}" stroke-width="12" stroke-dasharray="${c * v / 100} ${c}" transform="rotate(-90 50 50)"/><text x="50" y="66" text-anchor="middle" font-size="44" font-weight="700" fill="#1c2569" style="font-family:Georgia,serif">${BL.grade(p)}</text></svg>`;
  }
  // Mouth map, drawn like a mirror: your left is on the left.
  function mouth(zones, active, pick) {
    const R = [[128, 98], [94, 66], [62, 40]], pt = (cy, r, a) => `${(150 + r * Math.cos(a)).toFixed(1)} ${(cy + r * Math.sin(a)).toFixed(1)}`;
    let out = '';
    for (let z = 0; z < 12; z++) {
      const q = z / 3 | 0, [ro, ri] = R[z % 3], up = q < 2, left = q % 2 === 0, cy = up ? 140 : 168;
      const mid = up ? 1.5 * Math.PI : .5 * Math.PI, g = .02;
      let a = up ? (left ? [Math.PI, mid - g] : [mid + g, 2 * Math.PI]) : (left ? [mid + g, Math.PI] : [0, mid - g]);
      out += `<path data-zone="${z}" ${pick ? `tabindex="0" role="button" style="cursor:pointer"` : ''} aria-label="${BL.zoneName(z)}${zones[z] == null ? '' : ', grade ' + BL.grade(zones[z])}" d="M${pt(cy, ro, a[0])}A${ro} ${ro} 0 0 1 ${pt(cy, ro, a[1])}L${pt(cy, ri, a[1])}A${ri} ${ri} 0 0 0 ${pt(cy, ri, a[0])}Z" fill="${zones[z] == null ? '#d6dbe3' : color(zones[z])}" stroke="${z === active ? '#1c2569' : '#fdfaf7'}" stroke-width="${z === active ? 6 : 2}"/>`;
    }
    const lab = [['L', 12, 158], ['R', 288, 158], ['UPPER', 150, 134], ['LOWER', 150, 184]].map(([t, x, y]) => `<text x="${x}" y="${y}" text-anchor="middle" font-size="13" font-weight="700" fill="#566074">${t}</text>`).join('');
    return `<svg viewBox="0 0 300 308" width="100%" style="max-width:320px;display:block;margin:auto" role="group" aria-label="Map of your teeth, as in a mirror">${out}${lab}</svg>`;
  }
  const quads = z => `<div class="quads">${[0, 1, 2, 3].map(q => `<div class="q" style="background:${color(BL.quad(z, q))}">${['L up', 'R up', 'L down', 'R down'][q]} ${BL.grade(BL.quad(z, q))}</div>`).join('')}</div>`;
  const card = (s, i, big) => `<button class="scan ${big ? 'big' : ''}" data-go="detail" data-i="${i}">${badge(BL.overall(s.zones), big ? 104 : 58)}<div>${quads(s.zones)}</div><div class="when">${when(s.t)}${s.demo ? ' · made-up demo data' : ''}</div></button>`;
  const shapes = ['s1', 's2', 's3', 's4'].map(c => `<div class="shape ${c}"></div>`).join('');
  const top = () => `<div class="top">${logo}<span>BristleLite</span>${brush?.demo ? '<div class="pill demo">Demo brush</div>' : ''}<div class="pill">${st ? `${st.charging ? 'Charging ' : 'Battery '}${st.battery}%` : 'Not connected'}</div></div>`;
  const err = () => message ? `<div class="note err" role="alert">${esc(message)}</div>` : '';
  const premium = () => data().plan === 'premium';

  const views = {
    welcome: () => `<div class="center" style="padding-top:90px">${logo.replace('class="logo"', 'width="170" height="170"')}<h1 style="margin:28px 0 22px">Welcome to BristleLite</h1></div>
      <form data-form="name"><label for="nm">Your first name</label><input id="nm" type="text" maxlength="30" autocomplete="given-name" value="${esc(db.name)}"><button class="main wide">Sign in</button></form>
      <p class="dim center">There’s no account or password. Your results stay in this browser.</p>`,
    connect: () => `<div class="top">${logo}</div><div class="center" style="padding-top:60px"><h1>Please connect via Bluetooth</h1><p class="dim">Press the brush’s button once to wake it, and keep it close.</p></div>${err()}
      <div class="box"><button class="main wide" data-do="bt" ${BluetoothBrush.supported ? '' : 'disabled'}>Connect my brush</button><button class="wide" data-do="demo">Use the demo brush</button></div>
      ${BluetoothBrush.supported ? '' : '<div class="note">This browser can’t use Bluetooth. Open the app in Chrome on a Mac, Windows PC or Android phone. Safari and iPhones don’t support it.</div>'}`,
    plans: () => `<div class="top">${logo}</div><h1>Choose a plan</h1><p class="dim">This prototype takes no payment. The choice just shows or hides features.</p>
      ${[['premium', 'Premium', '$2 / month', ['Plaque map for all 12 zones', 'Zoomed-in light readings', 'Product and dental-visit suggestions']], ['basic', 'Basic', 'Free', ['Overall grade and quadrant grades', 'Guided, self-adjusting brushing']]].map(([id, n, p, f]) => `<button class="plan" data-plan="${id}" aria-pressed="${data().plan === id}"><div class="row"><b>${n}</b><span>${p}</span></div><ul>${f.map(x => `<li>${x}</li>`).join('')}</ul></button>`).join('')}`,
    home: () => {
      const s = data().scans;
      return `${top()}${err()}<h1>${s.length ? `Hi ${esc(db.name)}, here’s your last scan` : `Hi ${esc(db.name)}, let’s do your first scan`}</h1>
      <div class="cards" style="margin-top:14px">${s.slice(0, 7).map((x, i) => card(x, i, i === 0)).join('')}</div>
      ${s.length ? '' : `<div class="box"><p>A scan shines violet light on each zone for about 3 seconds and looks for the red glow that older plaque can give off.</p></div>`}
      <button class="main wide" data-do="scan">Scan my teeth</button><button class="wide" data-do="brush">Brush${st?.scanned ? ' with my adjusted cycle' : ''}</button>
      <p class="dim">Grades show red glow, not disease. Not all plaque glows, and this can’t find or rule out cavities.</p>`;
    },
    detail: () => {
      const s = data().scans[detail]; if (!s) return views.home();
      const sc = Math.round(100 - BL.overall(s.zones)), z = zoneSel, r = z != null && s.raw?.[z];
      return `${top()}<div class="row"><div><h1>Dental score ${sc}</h1><p class="dim">${when(s.t)}${s.demo ? ' · made-up demo data' : ''}</p></div>${badge(BL.overall(s.zones), 88)}</div>
      ${premium() ? `<div class="box">${mouth(s.zones, z, true)}<p class="dim center">Tap a zone to zoom in. Drawn like a mirror.</p></div>
        ${z != null ? `<div class="box"><b>${BL.zoneName(z)}</b><p>Red-glow score ${s.zones[z] == null ? 'missing' : Math.round(s.zones[z]) + ' out of 100, grade ' + BL.grade(s.zones[z])}</p>${r ? `<div class="bars">${[['Green 515', r.f515, '#2f9e5b'], ['Green 555', r.f555, '#7aa518'], ['Red 630', r.f630, '#d8433b'], ['Red 680', r.f680, '#a3262b']].map(([n, v, c]) => `<span>${n} nm</span><div class="meter"><i style="width:${Math.min(100, v / Math.max(r.f515, r.f555, r.f630, r.f680) * 100)}%;background:${c}"></i></div><span>${Math.round(v)}</span>`).join('')}</div>` : ''}</div>` : ''}` : `<div class="box">${quads(s.zones)}</div><button class="wide" data-go="plans">See the 12-zone map with Premium</button>`}
      <h2>What to do next</h2><ul class="tips">${BL.advice(s.zones, data().scans.slice(detail)).map(t => `<li>${esc(t)}</li>`).join('')}${premium() && BL.overall(s.zones) >= 35 ? '<li>A fluoride toothpaste and daily floss or interdental brushes reach what bristles miss.</li>' : ''}</ul>
      <button class="main wide" data-do="brush">Brush now</button><button class="wide" data-do="csv">Save results for my dentist (CSV)</button>`;
    },
    live: () => {
      const s = st || {}, scan = live === 'scan', zones = Array(12).fill(null);
      (scan ? partial : data().scans[0]?.zones || []).forEach((v, i) => zones[i] = v);
      return `${top()}${err()}<div class="center"><h1 id="lvZone"></h1><p class="dim" id="lvHint"></p><div id="lvMap">${mouth(zones, s.zone)}</div><div class="time" id="lvTime"></div></div>
      ${scan ? '<div class="note">Keep your lips closed around the handle and don’t look into the violet light. Scan before using toothpaste, which can hide the glow.</div>' : `<div class="box"><div class="row"><b>Pressure</b><span id="lvP"></span></div><div class="meter" style="margin-top:8px"><i id="lvBar"></i></div></div>
      <div class="box"><b>Motion</b><div class="seg" style="margin-top:8px">${BL.MODES.map((m, i) => `<button data-mode="${i}" aria-pressed="${s.mode === i}">${m}</button>`).join('')}</div></div>`}
      <div class="seg" style="margin-top:14px"><button data-do="skip">Next zone</button><button class="main" data-do="stop">Stop</button></div>`;
    },
    history: () => {
      const s = data().scans.slice(0, 14).reverse(), n = s.length;
      const pts = s.map((x, i) => [30 + (n < 2 ? 130 : i * 260 / (n - 1)), 20 + BL.overall(x.zones) * 1.2]);
      return `${top()}<h1>History</h1>${n ? `<div class="box"><b>Dental score, higher is better</b><svg viewBox="0 0 310 160" width="100%" role="img" aria-label="Dental score over the last ${n} scans">${[0, 50, 100].map(v => `<line x1="30" x2="300" y1="${140 - v * 1.2}" y2="${140 - v * 1.2}" stroke="#d0cdc5"/><text x="24" y="${144 - v * 1.2}" text-anchor="end" font-size="11" fill="#566074">${v}</text>`).join('')}<polyline points="${pts.map(p => p.join()).join(' ')}" fill="none" stroke="#2a7f9f" stroke-width="2.5"/>${pts.map(p => `<circle cx="${p[0]}" cy="${p[1]}" r="4" fill="#1c2569"/>`).join('')}</svg></div><div class="cards" style="margin-top:12px">${data().scans.map((x, i) => card(x, i)).join('')}</div>` : '<p>No scans yet. They’ll appear here.</p>'}`;
    },
    settings: () => {
      const d = data(), c = d.samples.filter(s => !s.y).length, p = d.samples.filter(s => s.y).length, t = d.trained, ok = c >= 10 && p >= 10;
      return `${top()}${err()}<h1>Settings</h1>
      <h2>1. Clean tooth</h2><p>Rest the bristle tips on a clean model tooth (or white eggshell for the tests). Every score is compared with this.</p><button class="wide ${d.refSet ? '' : 'main'}" data-do="ref">${d.refSet ? 'Redo clean-tooth reading' : 'Read a clean tooth'}</button>
      <h2>2. Teach it</h2><p>The starting numbers are guesses. Use dye tablets that color plaque, then take readings on dyed and clean spots <b>after rinsing the dye away</b>, because dye changes the light.</p>
      <div class="seg"><button data-train="0">Clean spot (${c})</button><button data-train="1">Plaque spot (${p})</button></div>
      <button class="wide" data-do="fit" ${ok ? '' : 'disabled'}>${ok ? 'Train on these readings' : 'Needs 10 of each to train'}</button>
      ${t ? `<div class="note">On readings it hadn’t seen: right ${Math.round(t.accuracy * 100)}% of the time, found ${Math.round(t.found * 100)}% of plaque spots, false alarm on ${Math.round(t.falseAlarm * 100)}% of clean spots (${t.n} ${brush?.demo ? 'made-up demo readings' : 'readings'}).</div>` : ''}
      <h2>Pressure</h2><button class="wide" data-do="zero">Set zero (nothing touching the bristles)</button>
      <h2>Plan and data</h2><button class="wide" data-go="plans">Change plan</button><button class="wide" data-do="csv">Save all results (CSV)</button><button class="wide" data-do="wipe">${wipe ? 'Tap again to delete everything' : 'Delete my data'}</button>
      <button class="wide" data-do="bye">Disconnect the brush</button>`;
    }
  };
  let partial = Array(12).fill(null), raws = {}, wipe = false;
  const tabs = [['home', 'Home'], ['history', 'History'], ['settings', 'Settings']];
  function render() {
    const plain = ['welcome', 'connect', 'plans'].includes(view);
    app.className = plain ? 'plain' : 'home';
    app.innerHTML = shapes + views[view]() + (plain || view === 'live' ? '' : `<nav aria-label="Main">${tabs.map(([id, n]) => `<button data-go="${id}" ${view === id ? 'aria-current="page"' : ''}>${n}</button>`).join('')}</nav>`);
    if (view === 'live') tickLive();
  }
  const go = v => { view = v; message = ''; wipe = false; render(); scrollTo(0, 0); };

  let mapKey = '';
  function tickLive() {
    if (!st || view !== 'live' || !$('#lvZone')) return;
    const scan = live === 'scan';
    $('#lvZone').textContent = BL.zoneName(st.zone);
    $('#lvHint').textContent = st.state === 'paused' ? 'Paused. Press the brush’s button to carry on.' : scan ? 'Rest the bristle tips on the teeth' : `Zone ${st.zone + 1} of 12`;
    $('#lvTime').textContent = scan ? `${st.zone + 1} / 12` : Math.ceil(st.zoneLeft) + ' s';
    const zones = scan ? partial : data().scans[0]?.zones || Array(12).fill(null), key = st.zone + JSON.stringify(zones);
    if (key !== mapKey) { mapKey = key; $('#lvMap').innerHTML = mouth(zones, st.zone); }
    if (!scan) {
      $('#lvP').textContent = st.tooHard ? 'Too hard. Ease off' : `${st.pressure.toFixed(1)} N`;
      $('#lvBar').style.cssText = `width:${Math.min(100, st.pressure / 4 * 100)}%;background:${st.tooHard ? 'var(--red)' : 'var(--good)'}`;
      document.querySelectorAll('[data-mode]').forEach(b => b.setAttribute('aria-pressed', +b.dataset.mode === st.mode));
    }
  }
  function hook(b) {
    b.onStatus = s => {
      const first = !st, before = wasState; st = s; wasState = s.state;
      if (s.error && s.error !== hook.err) { message = BL.ERRORS[s.error] || 'Something went wrong.'; if (view === 'live') view = 'home'; render(); }
      hook.err = s.error;
      if (before === 'scan' && s.state !== 'scan') finishScan(s.scanned);
      else if (before !== s.state && s.state === 'scan') { live = 'scan'; partial = Array(12).fill(null); raws = {}; go('live'); }
      else if (before !== s.state && s.state === 'brush' && before !== 'paused') { live = 'brush'; go('live'); }
      else if (['brush', 'paused'].includes(before) && !['brush', 'paused'].includes(s.state) && view === 'live') { go('home'); }
      else if (view === 'live') tickLive();
      else if (first) render();
    };
    b.onReading = r => {
      if (r.training) { const w = waitTrain; waitTrain = null; w?.(r); return; }
      if (r.quality < 30) return;
      (raws[r.zone] ||= []).push(r);
      partial[r.zone] = BL.avg(raws[r.zone].map(x => x.plaque));
      tickLive();
    };
    b.onModel = m => { const d = data(); if (d.refSet || hook.ref) { d.model = m; d.refSet = true; save(); } };
    b.onLost = () => { if (brush !== b) return; brush = null; st = null; wasState = 'idle'; view = 'connect'; message = 'The brush disconnected.'; render(); };
  }
  function finishScan(done) {
    if (done && partial.some(v => v != null)) {
      const mean = z => raws[z] && Object.fromEntries(['f515', 'f555', 'f630', 'f680'].map(k => [k, BL.avg(raws[z].map(r => r[k]))]));
      data().scans.unshift({ t: Date.now(), zones: partial.slice(), raw: Array.from({ length: 12 }, (_, z) => mean(z)), demo: brush?.demo || undefined });
      data().scans.length = Math.min(data().scans.length, 200); save(); detail = 0; zoneSel = null; go('detail');
    } else { const m = message; go('home'); if (m) say(m); }
  }
  // One reading on request. Resolves to the reading, or null if nothing usable came back.
  async function sample(y) {
    if (brush.demo) brush.trainAs = y ? .6 + Math.random() * .4 : Math.random() * .15;
    const got = new Promise(r => { waitTrain = r; setTimeout(() => { if (waitTrain === r) { waitTrain = null; r(null); } }, 3000); });
    await brush.send(BL.OP.TRAIN, 0); const r = await got;
    return r && r.quality >= 30 ? r : null;
  }
  async function use(b) {
    message = ''; brush = b; st = null; wasState = 'idle'; hook.err = 0; hook(b);
    if (b.demo) demoDb = { ...blank(), name: db.name, plan: db.plan };
    try {
      await b.connect(); if (data().refSet) await b.writeModel(data().model);
      go(data().plan ? 'home' : 'plans');
    } catch (e) { brush = null; say(e.name === 'NotFoundError' ? 'No brush was picked.' : 'Couldn’t connect. Wake the brush and try again.'); }
  }
  function csv() {
    const rows = [['time', 'demo', ...Array.from({ length: 12 }, (_, z) => BL.zoneName(z).replace(',', ' -'))], ...data().scans.map(s => [new Date(s.t).toISOString(), s.demo ? 'yes' : 'no', ...s.zones.map(v => v == null ? '' : Math.round(v))])];
    const a = document.createElement('a'); a.href = URL.createObjectURL(new Blob([rows.map(r => r.join()).join('\n')], { type: 'text/csv' })); a.download = 'bristlelite-results.csv'; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 1000);
  }
  const acts = {
    bt: () => use(new BluetoothBrush()), demo: () => use(new DemoBrush(window.DEMO_SPEED || 1)),
    scan: () => data().refSet ? brush.send(BL.OP.SCAN) : (go('settings'), say('First, show the brush a clean tooth.')),
    brush: () => brush.send(BL.OP.BRUSH), stop: () => brush.send(BL.OP.STOP), skip: () => brush.send(BL.OP.NEXT), csv,
    zero: async () => { await brush.send(BL.OP.ZERO); say('Zero set.'); },
    ref: async () => { const r = await sample(0); if (!r) return say(BL.ERRORS[5]); hook.ref = true; await brush.send(BL.OP.REF); await brush.readModel(); hook.ref = false; render(); },
    fit: async () => { const d = data(), m = BL.fit(d.samples); d.trained = { ...BL.crossCheck(d.samples), n: d.samples.length }; d.model = { ...d.model, ...m }; save(); await brush.writeModel(d.model); render(); },
    wipe: () => { if (!wipe) { wipe = true; return render(); } localStorage.removeItem(KEY); db = blank(); demoDb = null; const b = brush; brush = null; st = null; b?.disconnect(); go('welcome'); },
    bye: () => brush?.disconnect()
  };
  app.addEventListener('click', async e => {
    const b = e.target.closest('button,[data-zone][role=button]'); if (!b) return; const d = b.dataset;
    try {
      if (d.zone != null) { zoneSel = +d.zone; render(); app.querySelector(`[data-zone="${zoneSel}"]`)?.focus(); }
      else if (d.plan) { db.plan = d.plan; if (demoDb) demoDb.plan = d.plan; save(); try { localStorage.setItem(KEY, JSON.stringify(db)); } catch {} go('home'); }
      else if (d.mode != null) await brush.send(BL.OP.MODE, +d.mode);
      else if (d.train != null) {
        if (!data().refSet) return say('Do step 1 first.');
        const r = await sample(+d.train); if (!r) return say(BL.ERRORS[5]);
        data().samples.push({ x: BL.features(r, data().model.ref), y: +d.train }); save(); message = ''; render();
      }
      else if (d.go) { if (d.i != null) { detail = +d.i; zoneSel = null; } go(d.go); }
      else if (d.do) await acts[d.do]();
    } catch (x) { console.error(x); say('The brush didn’t answer. Try again.'); }
  });
  app.addEventListener('keydown', e => { if ((e.key === 'Enter' || e.key === ' ') && e.target.matches('[data-zone]')) { e.preventDefault(); e.target.dispatchEvent(new MouseEvent('click', { bubbles: true })); } });
  app.addEventListener('submit', e => { e.preventDefault(); db.name = $('#nm').value.trim() || 'there'; save(); go('connect'); });
  if (db.name) view = 'connect';
  render();
})();
