/* The R3 on a bench: both of its Nuvoton chips running their own firmware, joined by their serial link.
   What stands in for the rest of the detector is here: the radar chip's messages, GPS sentences, buttons and time. */
const R3 = (() => {
  const RAM = 0x20000000, enc = s => [...s].map(c => c.charCodeAt(0)), hx = v => (v & 255).toString(16).toUpperCase().padStart(2, '0');
  const WHY = { 1: 'touched an address that does not exist', 2: 'wrote over its own program', 4: 'ran an instruction this chip does not have', 5: 'made an unaligned memory access', 6: 'jumped to a bad address' };
  const u32 = (b, o) => (b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24) >>> 0;
  function decode(d, key) { const o = new Uint8Array(d.length & ~3); for (let i = 0; i < o.length; i += 4) for (let k = 0; k < 4; k++) { const s = k * 2; o[i + k] = ((d[i] >> s & 3) | (d[i + 1] >> s & 3) << 2 | (d[i + 2] >> s & 3) << 4 | (d[i + 3] >> s & 3) << 6) - key; } return o; }
  function parse(b) {
    if (b.length < 0x20000) throw Error('That file is too small to be R3 firmware.');
    const len = [u32(b, 0) & 0xffffff, u32(b, 4), u32(b, 8)], key = [182, 184, 183], tag = ['DRSWMAI', 'DRSWDSP', 'DRSWSUB'], out = []; let o = 24;
    for (let i = 0; i < 3; i++) { const n = ((len[i] >> 9) + 1) * 512; if (o + n + 9 > b.length) throw Error('This is not an R3 firmware file.'); const t = String.fromCharCode(...b.subarray(o + n + 2, o + n + 9)), w = b[o + n] | b[o + n + 1] << 8;
      if (t !== tag[i]) throw Error('This is not an R3 firmware file, or it is damaged.'); out.push({ img: decode(b.subarray(o, o + n), key[i]), ver: w & 1023, model: w >> 10, pages: n / 512 }); o += n + 9; }
    if (u32(out[0].img, 0) !== 0x20000e28 || u32(out[2].img, 0) !== 0x20001000) throw Error('This is firmware for another detector, or an R3 version the bench does not know.');
    return { ui: out[0], dsp: out[1], gps: out[2], stock: out[0].ver < 900 && out[2].ver < 900 };
  }
  class Chip {
    constructor(ex) { this.e = ex; const m = ex.memory.buffer; this.flash = new Uint8Array(m, ex.p_flash(), 0x20000); this.ram = new Uint8Array(m, ex.p_ram(), 0x4000); this.dv = new DataView(m, ex.p_ram(), 0x4000); this.spif = new Uint8Array(m, ex.p_spif(), 0x80000); this.fb = new Uint16Array(m, ex.p_fb(), 5120); this.R = new Uint32Array(m, ex.p_R(), 16); }
    r8(a) { return this.ram[a - RAM]; } r16(a) { return this.dv.getUint16(a - RAM, true); } r32(a) { return this.dv.getUint32(a - RAM, true); } f32(a) { return this.dv.getFloat32(a - RAM, true); }
    w8(a, v) { this.ram[a - RAM] = v; } w16(a, v) { this.dv.setUint16(a - RAM, v, true); } w32(a, v) { this.dv.setUint32(a - RAM, v, true); }
  }
  const nmea = s => { let c = 0; for (const x of s) c ^= x.charCodeAt(0); return enc(`$${s}*${hx(c)}\r\n`); };
  const BAND = { X: [1, 10525], K: [2, 24150], Ka: [3, 34700], 'Ka POP': [12, 33800], MRCD: [25, 24125] }, RAW = [0, 0x20, 0x38, 0x48, 0x58, 0xa8];
  class Bench {
    static async make(wasm) { const mod = await WebAssembly.compile(wasm), mk = async () => new Chip((await WebAssembly.instantiate(mod, {})).exports); const b = new Bench(); b.ui = await mk(); b.gps = await mk(); return b; }
    constructor() { this.ipt = { ui: 1500, gps: 1500 }; this.t = 0; this.err = null; this.btn = 0; this.pos = { lat: 40, lon: -100, v: 25, hdg: 0, on: true }; this.clock = Date.UTC(2026, 2, 2, 18, 0, 0); this.sig = null; this.log = []; this.link = { up: [], down: [] }; this.onlog = () => {}; }
    load(fw, keep) { this.fw = fw; for (const [c, k] of [[this.ui, 'ui'], [this.gps, 'gps']]) { const old = keep && k === 'ui' ? c.flash.slice(0x1f000) : null; c.flash.fill(255); c.flash.set(fw[k].img); if (old) c.flash.set(old, 0x1f000); } if (!keep) this.gps.spif.fill(255); this.power(); }
    power() { this.err = null; this.t = 0; this.dsp = []; this.dspq = []; this.dspf = []; this.nq = []; this.nextfix = 5000; this.nextsig = 0; this.upd = null; this.txu = []; this.txg = []; this.lastTick = [0, 0];
      for (const c of [this.ui, this.gps]) { c.e.s_now(0); c.e.reset(0); c.e.s_adcv(0x6c0); c.e.s_buttons(127 & ~32 & ~4); } this.press(0); }
    /* buttons are active low, two of them (USB sense and MARK's partner) idle low */
    press(mask) { this.btn = mask; this.ui.e.s_buttons((0b1111001 ^ mask) & 127); }
    say(k, o) { const m = { t: this.t, clock: this.clock, k, ...o }; this.log.push(m); if (this.log.length > 400) this.log.shift(); this.onlog(m); }
    /* the radar chip */
    dspin(v) { if (v & 128) this.dspf = [v]; else this.dspf.push(v); const f = this.dspf, c = f[0], need = { 0x8b: 3, 0xef: 3, 0x84: 3, 0x85: 3, 0x86: 9, 0x87: 5, 0x8f: 3 }[c] || 3; if (f.length < need) return; this.dspf = [];
      if (c === 0x8b) this.dspq.push(0x8b, ...enc('00' + hx(this.fw.dsp.ver))); else if (c === 0xef) this.dspq.push(0xef, ...enc('00')); else this.dspq.push(0xfe, ...enc(hx(c & 127))); }
    /* sig.also: further signals at the same moment */
    signal() { for (const s of this.sig ? [this.sig, ...(this.sig.also || [])] : []) this.hit(s); }
    hit(s) { const [ty, f0] = BAND[s.band]; let f = s.freq || f0; const b = [0x80 | ty, ...enc(hx(RAW[s.level]) + hx(f >> 8) + hx(f))]; let x = 0; for (const v of b) x ^= v; this.dspq.push(...b, ...enc(hx(x))); }
    fix() { const p = this.pos; if (!p.on) { this.nq.push(...nmea('GPRMC,,V,,,,,,,,,,N')); return; } const d = new Date(this.clock), z = n => String(n).padStart(2, '0'), dm = (x, w) => { x = Math.abs(x); const g = Math.floor(x); return String(g).padStart(w, '0') + ((x - g) * 60).toFixed(4).padStart(7, '0'); };
      const tm = z(d.getUTCHours()) + z(d.getUTCMinutes()) + z(d.getUTCSeconds()) + '.000', a = `${dm(p.lat, 2)},${p.lat < 0 ? 'S' : 'N'},${dm(p.lon, 3)},${p.lon < 0 ? 'W' : 'E'}`;
      this.nq.push(...nmea(`GPRMC,${tm},A,${a},${(p.v * 1.9438).toFixed(2)},${p.hdg.toFixed(2)},${z(d.getUTCDate())}${z(d.getUTCMonth() + 1)}${z(d.getUTCFullYear() % 100)},,,A`), ...nmea(`GPGGA,${tm},${a},1,8,1.00,50.0,M,-33.0,M,,`)); }
    frame(dir, v) { const L = this.link[dir]; if (v === 0xd2) L.length = 0; L.push(v); if (dir === 'down' && L[0] === 0xd2 && L.length > 2) { const c = L[1], n = c === 0xa1 || c === 0xa2 ? 5 : 0; if (L.length === n) { const q = L[2] | L[3] << 7; if (q < 8192) this.say(c === 0xa1 ? 'lock' : 'unlock', { mhz: q * 10 }); else this.say('sight', { mhz: (q - 8192) * 10 }); L.length = 0; } } }
    /* one tenth of a millisecond for the whole detector */
    tick() {
      const U = this.ui.e, G = this.gps.e; this.t++;
      if (this.t >= this.nextfix) { this.nextfix += 10000; this.clock += 1000; if (this.move) this.move(this); this.fix(); }
      if (this.sig && this.t >= this.nextsig) { this.nextsig = this.t + 600; this.signal(); }
      for (const [i, c] of [[0, this.ui], [1, this.gps]]) { c.e.s_now(this.t); const cmp = c.e.g_tcmp(), cs = c.e.g_tcsr(); if (cs >>> 30 & 1 && cmp) { this.lastTick[i] += 100; const us = ((cs & 255) + 1) * cmp / 22.1184; let k = 0; while (this.lastTick[i] >= us - .01 && k++ < 4) { this.lastTick[i] -= us; c.e.irq(8); if (k > 1) break; } } }
      if (this.dspq.length) U.send(1, this.dspq.shift()); if (this.nq.length) G.send(1, this.nq.shift());
      if (this.txu.length) { const v = this.txu.shift(); G.send(0, v); this.frame('down', v); } if (this.txg.length) { const v = this.txg.shift(); U.send(2, v); }
      for (const [c, k] of [[this.ui, 'ui'], [this.gps, 'gps']]) { const x = c.e.run(this.ipt[k]); if (x === 3) { this.err = { chip: k, why: WHY[c.e.g_fault()] || 'stopped', pc: c.e.g_faultpc(), ad: c.e.g_faultad() }; return false; } if (x === 2) { if (c.e.g_upd()) { this.upd = k; return false; } this.say('restart', { chip: k }); this.restarts = (this.restarts || 0) + 1; c.e.reset(1); } }
      let v; while ((v = U.recv(2)) >= 0) this.txu.push(v); while ((v = U.recv(1)) >= 0) this.dspin(v); while (U.recv(0) >= 0); while ((v = G.recv(0)) >= 0) this.txg.push(v); while (G.recv(1) >= 0);
      return true;
    }
    run(ms) { for (let i = 0; i < ms * 10; i++) if (!this.tick()) return false; return true; }
    /* what the detector has in its head */
    locks() { const g = this.gps, o = []; for (let i = 0; i < 10; i++) { const a = 0x20000624 + 16 * i; if (g.r8(a) === 1) o.push([...g.ram.subarray(a - RAM, a - RAM + 16)]); } return o; }
  }
  return { parse, Bench, BAND, RAM, u32 };
})();
if (typeof module !== 'undefined') module.exports = R3;
