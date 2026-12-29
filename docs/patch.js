/* Browser version of ../r3_mod.py, default options only. It makes two fixed files and checks
   the SHA-256 of each before handing it over, so it can't quietly drift from the Python one. */
const STOCK = "d356b93a2a86511a2c4baff4fcd1472311764088fa6a0de9e492d2328a5153c3";
const RESULT = {
  radius: "956498dd6c0ea2ce868442b47aa732166ce511703fa39d609e786c3f5727a7e6",
  full: "c54b1a5bdcc11dcc5588b3cf11c420d7e4527da105aa540b01c8892c9b6f3ef6",
};
const UI = {off: 0x18, slot: 115200, key: 182, len: 115044}, GPS = {off: 0x2ba2a, slot: 25088, key: 183, len: 24988};
const KBLOCKS = [[24050,24079],[24158,24165],[24171,24180],[24181,24193],[24205,24219],[24220,24250]];
const MUTE = 400, RELEASE = 475;

const need = (ok, what) => { if (!ok) throw new Error("The file didn't look as expected (" + what + "). Nothing was made."); };
const hex = b => Array.from(b, x => x.toString(16).padStart(2, "0")).join("");
const sha256 = async b => hex(new Uint8Array(await crypto.subtle.digest("SHA-256", b)));
const unb64 = s => Uint8Array.from(atob(s), c => c.charCodeAt(0));
const view = b => new DataView(b.buffer, b.byteOffset, b.byteLength);
const join = parts => { const o = new Uint8Array(parts.reduce((n, p) => n + p.length, 0)); let i = 0; for (const p of parts) { o.set(p, i); i += p.length; } return o; };

/* in each 4 bytes the 2-bit pairs are transposed; the key is subtracted */
function swap(d) {
  const o = new Uint8Array(d.length);
  for (let i = 0; i < d.length; i += 4) for (let k = 0; k < 4; k++) for (let j = 0; j < 4; j++) o[i+k] |= ((d[i+j] >> 2*k) & 3) << 2*j;
  return o;
}
const decode = (d, key) => swap(d).map(x => x - key);
const encode = (d, key) => swap(d.map(x => x + key));

function bl(src, dst) {                       /* Thumb BL instruction */
  const v = (dst - (src + 4)) >> 1, s = (v >> 23) & 1, i1 = (v >> 22) & 1, i2 = (v >> 21) & 1;
  const a = 0xF000 | s << 10 | (v >> 11) & 0x3FF, b = 0xD000 | (i1 ^ s ^ 1) << 13 | (i2 ^ s ^ 1) << 11 | v & 0x7FF;
  return new Uint8Array([a & 255, a >> 8, b & 255, b >> 8]);
}
function put(img, at, old, now) { need(hex(img.subarray(at, at + 4)) === old, "code at 0x" + at.toString(16)); img.set(now, at); }
const hook = (img, site, old, now) => put(img, site, hex(bl(site, old)), bl(site, now));

function stubs() {                            /* the radius checks; see cave() in r3_mod.py */
  const h = [0x1C08,0x4A09,0xE001,0x1C08,0x4A08,0x4290,0xDC02,0x4673,0x1C9B,0x4718,0x4770,0x4A05,0x4296,0xDCF8,0x4770,0x46C0,0x46C0,0x46C0,0x46C0,0x46C0];
  const o = new Uint8Array(0x30), v = view(o); h.forEach((x, i) => v.setUint16(2*i, x, true)); v.setInt32(0x28, MUTE, true); v.setInt32(0x2c, RELEASE, true); return o;
}
const SITES = [[0x3cfe,"c82900dd",0,"mute_r1"],[0x3e36,"c82900dd",0,"mute_r1"],[0x3e48,"c82800dd",2,"mute_r0"],[0x3b86,"fa2e00dc",0x16,"release_r6"],[0x3a98,"fa2900dd",6,"delete_r1"],[0x3af0,"fa2900dd",6,"delete_r1"],[0x3b02,"fa2800dd",8,"delete_r0"]];
/* narrower frequency match for lockouts; see TIGHT_UI and TIGHT_GPS in r3_mod.py */
const TIGHT_UI = [[0xa9cc,0x2105,0x2101],[0xa9f2,0x2103,0x2101],[0xaa2c,0x2103,0x2101],[0xaa5e,0x210a,0x2102],[0xaa90,0x210a,0x2102],[0xab42,0x2803,0x2801],[0xab52,0x2803,0x2801],[0xab76,0x2805,0x2801],[0xab86,0x2805,0x2801],[0xabb6,0x280a,0x2802],[0xac42,0x280a,0x2802]];
const TIGHT_GPS = [[0x396a,0x1f60,0x1e60],[0x396e,0x1d60,0x1c60],[0x3984,0x1ee0,0x1e60],[0x3988,0x1ce0,0x1c60],[0x3a24,0x380a,0x3802],[0x3a28,0x3014,0x3004]];

function pad(b) {                             /* the updater sizes a section as (n // 512 + 1) * 512 */
  const o = new Uint8Array((Math.floor(b.length / 512) + 1) * 512).fill(255); need(o.length < 0x1F000, "size"); o.set(b); return o;
}
const ver = n => new Uint8Array([(3 << 10 | n) & 255, (3 << 10 | n) >> 8]);

async function build(fw, kind) {
  const full = kind === "full", G = PAYLOAD.gps.sym, U = PAYLOAD.ui.sym;
  need(await sha256(fw) === STOCK, "not stock 1.66");
  let g = decode(fw.slice(GPS.off, GPS.off + GPS.slot), GPS.key).slice(0, GPS.len), u = decode(fw.slice(UI.off, UI.off + UI.slot), UI.key).slice(0, UI.len);
  g = join([g, stubs(), full ? unb64(PAYLOAD.gps.code) : new Uint8Array()]);
  if (full) u = join([u, unb64(PAYLOAD.ui.code)]);
  for (const [at, old, to, name] of SITES) put(g, at, old, bl(at, full ? G[name] : GPS.len + to));
  const gv = view(g), uv = view(u);
  if (full) {
    hook(g, 0x4d88, 0x4cb8, G.add_hook); hook(g, 0x4da6, 0x4d18, G.del_dispatch);
    hook(g, 0x4b0c, 0x3b36, G.release_hook); hook(g, 0x272e, 0x1196, G.compact_hook);
    hook(u, 0x049e, 0xa6c8, U.cycle); hook(u, 0xaae4, 0xa65a, U.block_hook);
    hook(u, 0x804e, 0x7c9e, U.nav_hook); hook(u, 0x8096, 0x7c9e, U.nav_hook);
    hook(u, 0x7c90, 0x742c, U.draw_hook); hook(u, 0xa1fe, 0x9a0a, U.del_hook);
    hook(u, 0xca12, 0xc24c, U.accept_hook); hook(u, 0x997c, 0xb38e, U.reset_hook);
    put(u, 0x9fc2, "d6480078", bl(0x9fc2, U.act_hook));
    for (const [v, list] of [[uv, TIGHT_UI], [gv, TIGHT_GPS]]) for (const [at, old, now] of list) { need(v.getUint16(at, true) === old, "code at 0x" + at.toString(16)); v.setUint16(at, now, true); }
    KBLOCKS.forEach(([lo, hi], i) => { uv.setUint16(U.kblocks + 4*i, lo, true); uv.setUint16(U.kblocks + 4*i + 2, hi, true); });
    uv.setUint32(U.learn_bands, 0x17, true);
  }
  const uiVer = full ? 965 : 166, gpsVer = full ? 925 : 911;
  need(uv.getUint32(0x100, true) === (3 << 10 | 166) && gv.getUint32(0x100, true) === 122, "version words");
  uv.setUint32(0x100, 3 << 10 | uiVer, true); gv.setUint32(0x100, gpsVer, true);
  const head = fw.slice(0, UI.off), hv = view(head);
  hv.setUint32(0, (hv.getUint32(0, true) & 0xFF000000 | u.length) >>> 0, true); hv.setUint32(8, g.length, true);
  /* a radius-only file keeps Uniden's own padding after the UI code */
  const uImg = full ? pad(u) : join([u, new Uint8Array(UI.slot - UI.len).fill(255)]);
  const uiEnd = UI.off + UI.slot, gpsEnd = GPS.off + GPS.slot;
  const out = join([head, encode(uImg, UI.key), ver(uiVer), fw.subarray(uiEnd + 2, GPS.off), encode(pad(g), GPS.key), ver(gpsVer), fw.subarray(gpsEnd + 2)]);
  need(await sha256(out) === RESULT[kind], "final check");
  return out;
}

/* Accept Uniden's .zip as well as the .bin inside it */
async function findStock(file) {
  const b = new Uint8Array(await file.arrayBuffer());
  if (await sha256(b) === STOCK) return b;
  if (b.length < 22 || view(b).getUint32(0, true) !== 0x04034b50) return null;
  const v = view(b); let e = b.length - 22;
  while (e >= 0 && v.getUint32(e, true) !== 0x06054b50) e--;
  if (e < 0) return null;
  let p = v.getUint32(e + 16, true);
  for (let n = v.getUint16(e + 10, true); n-- && p + 46 <= b.length && v.getUint32(p, true) === 0x02014b50;) {
    const method = v.getUint16(p + 10, true), csize = v.getUint32(p + 20, true), nl = v.getUint16(p + 28, true), at = v.getUint32(p + 42, true);
    const name = new TextDecoder().decode(b.subarray(p + 46, p + 46 + nl)); p += 46 + nl + v.getUint16(p + 30, true) + v.getUint16(p + 32, true);
    if (!/\.bin$/i.test(name) || at + 30 > b.length) continue;
    const s = at + 30 + v.getUint16(at + 26, true) + v.getUint16(at + 28, true); let d = b.slice(s, s + csize);
    if (method === 8) d = new Uint8Array(await new Response(new Blob([d]).stream().pipeThrough(new DecompressionStream("deflate-raw"))).arrayBuffer());
    else if (method !== 0) continue;
    if (await sha256(d) === STOCK) return d;
  }
  return null;
}
if (typeof module !== "undefined") module.exports = {build, findStock};
