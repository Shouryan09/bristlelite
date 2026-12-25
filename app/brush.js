// Two brushes with the same interface: a real one over Bluetooth, and a demo.
(function () {
  const { UUID, OP, STATE, parseStatus, parseReading, packModel, parseModel, score } = BL;
  class Base { onStatus() {} onReading() {} onModel() {} onLost() {} }

  class BluetoothBrush extends Base {
    static get supported() { return !!navigator.bluetooth; }
    async connect() {
      this.device = await navigator.bluetooth.requestDevice({ filters: [{ services: [UUID(1)] }] });
      this.device.addEventListener('gattserverdisconnected', () => this.onLost());
      const s = await (await this.device.gatt.connect()).getPrimaryService(UUID(1));
      const [st, rd, cmd, mdl] = [await s.getCharacteristic(UUID(2)), await s.getCharacteristic(UUID(3)), await s.getCharacteristic(UUID(4)), await s.getCharacteristic(UUID(5))];
      this.cmd = cmd; this.mdl = mdl; this.queue = Promise.resolve();
      st.addEventListener('characteristicvaluechanged', e => this.onStatus(parseStatus(e.target.value)));
      rd.addEventListener('characteristicvaluechanged', e => this.onReading(parseReading(e.target.value)));
      await st.startNotifications(); await rd.startNotifications();
    }
    // Web Bluetooth allows one operation at a time, so line them up.
    _do(f) { const p = this.queue.then(f); this.queue = p.catch(() => {}); return p; }
    send(...bytes) { return this._do(() => this.cmd.writeValue(new Uint8Array(bytes))); }
    writeModel(m) { return this._do(async () => { await this.mdl.writeValue(packModel(m)); this.onModel(parseModel(await this.mdl.readValue())); }); }
    readModel() { return this._do(async () => { const m = parseModel(await this.mdl.readValue()); this.onModel(m); return m; }); }
    disconnect() { this.device?.gatt.disconnect(); }
  }

  // Pretends to be the brush, including the byte packets. Readings are made up.
  class DemoBrush extends Base {
    constructor(speed = 1) { super(); this.speed = speed; this.demo = true; this.reset(); }
    reset() {
      Object.assign(this, { state: 0, zone: 0, mode: 0, left: 0, elapsed: 0, plan: Array(12).fill(10), plaque: Array(12).fill(null), scanned: false, refSet: false, model: { ...BL.DEFAULT_MODEL }, error: 0, t: 0, move: 0, reads: [], press: 1.2, last: null });
      this.mouth = Array.from({ length: 12 }, (_, z) => [0.15, .1, .45, .1, .05, .3, .35, .5, .9, .1, .3, .75][z] + Math.random() * .15);
    }
    async connect() { this.timer = setInterval(() => this.tick(), 100); }
    disconnect() { clearInterval(this.timer); this.onLost(); }
    spectrum(p) {
      const n = () => 1 + (Math.random() - .5) * .12, k = .8 + Math.random() * .4;
      return { f415: 900 * k, f515: 480 * k * n(), f555: 520 * k * n(), f630: (140 + 420 * p) * k * n(), f680: (110 + 130 * p) * k * n(), clear: 1500 * k };
    }
    emitReading(p, training) {
      const s = this.spectrum(p); this.last = s;
      const d = new DataView(new ArrayBuffer(16)), pl = score(s, this.model);
      if (!training) this.reads.push(pl);
      d.setUint8(0, this.zone); d.setUint8(1, this.reads.length | (training ? 128 : 0));
      ['f415', 'f515', 'f555', 'f630', 'f680', 'clear'].forEach((k, i) => d.setUint16(2 + i * 2, s[k], true));
      d.setUint8(14, pl); d.setUint8(15, 90); this.onReading(parseReading(d));
    }
    async send(op, ...a) {
      this.error = 0;
      if (op === OP.BRUSH) { if (this.state !== 3) { this.zone = 0; this.left = this.plan[0]; this.elapsed = 0; } this.state = 2; }
      if (op === OP.STOP) this.state = 0;
      if (op === OP.SCAN) { if (!this.refSet) this.error = 7; else Object.assign(this, { state: 1, zone: 0, reads: [], move: 2, elapsed: 0, scanned: false }); }
      if (op === OP.MODE) this.mode = a[0];
      if (op === OP.PLAN) this.plan = a.slice(0, 12).map(v => BL.clamp(v, 5, 20));
      if (op === OP.NEXT) this.next();
      if (op === OP.TRAIN) { this.zone = a[0]; setTimeout(() => this.emitReading(this.trainAs ?? 0, true), 250); }
      if (op === OP.REF) { if (this.last) { this.model.ref = BL.ratio(this.last); this.refSet = true; this.onModel({ ...this.model }); } else this.error = 5; }
    }
    async writeModel(m) { this.model = { ...m }; this.refSet = true; this.onModel({ ...m }); }
    async readModel() { this.onModel({ ...this.model }); return { ...this.model }; }
    next() {
      if (this.state === 1) {
        if (this.reads.length) { const p = BL.avg(this.reads); this.plaque[this.zone] = p; this.plan[this.zone] = 10 + p / 10; }
        this.reads = []; this.move = 2; if (this.zone === 11) { this.state = 0; this.scanned = true; } else this.zone++;
      } else if (this.state === 2) { if (this.zone === 11) { this.state = 0; this.scanned = false; this.plan.fill(10); } else this.left = this.plan[++this.zone]; }
    }
    tick() {
      const dt = .1 * this.speed; this.t += dt;
      this.press = this.state === 2 ? 1.4 + Math.sin(this.t * 1.7) * .4 + (this.t % 23 > 20 ? 1.6 : 0) : 0;
      if (this.state === 1) { this.elapsed += dt; if (this.move > 0) this.move -= dt; else if ((this.t * 10 | 0) % 2 === 0 || this.speed > 2) { this.emitReading(this.mouth[this.zone]); if (this.reads.length >= 5) this.next(); } }
      if (this.state === 2) { this.elapsed += dt; this.left -= dt; if (this.left <= 0) this.next(); }
      const d = new DataView(new ArrayBuffer(18));
      [this.state, this.zone, this.mode, (this.press > 2.5 ? 1 : 0) | (this.scanned ? 4 : 0) | (this.refSet ? 32 : 0), 78, this.state === 2 ? 85 : 0].forEach((v, i) => d.setUint8(i, v));
      d.setUint16(6, this.press * 100, true); d.setUint16(8, Math.max(0, this.left) * 10, true); d.setUint16(10, this.elapsed * 10, true); d.setUint16(14, 3960, true); d.setUint8(16, this.error); d.setUint8(17, 1);
      this.onStatus(parseStatus(d));
    }
  }
  window.BluetoothBrush = BluetoothBrush; window.DemoBrush = DemoBrush;
})();
