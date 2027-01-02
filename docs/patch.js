/* Browser version of ../r3_mod.py, default options only. It makes one fixed file and checks
   its SHA-256 before handing it over, so it can't quietly drift from the Python one. */
const STOCK = "d356b93a2a86511a2c4baff4fcd1472311764088fa6a0de9e492d2328a5153c3";
const RESULT = "bb828985dcd459d398e5b1046e8a81ce4a2e4fac76d555182a3b640d3811254a";
const UI = {off: 0x18, slot: 115200, key: 182, len: 115044}, GPS = {off: 0x2ba2a, slot: 25088, key: 183, len: 24988};
const KBLOCKS = [[24050,24079],[24158,24165],[24171,24180],[24181,24193],[24205,24219],[24220,24250]];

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

function stubs() {                            /* cave() in r3_mod.py: unused in this build, but it keeps every address in place */
  const h = [0x1C08,0x4A09,0xE001,0x1C08,0x4A08,0x4290,0xDC02,0x4673,0x1C9B,0x4718,0x4770,0x4A05,0x4296,0xDCF8,0x4770,0x46C0,0x46C0,0x46C0,0x46C0,0x46C0];
  const o = new Uint8Array(0x30), v = view(o); h.forEach((x, i) => v.setUint16(2*i, x, true)); v.setInt32(0x28, 400, true); v.setInt32(0x2c, 475, true); return o;
}
const SITES = [[0x3cfe,"c82900dd","mute_r1"],[0x3e36,"c82900dd","mute_r1"],[0x3e48,"c82800dd","mute_r0"],[0x3b86,"fa2e00dc","release_r6"],[0x3a98,"fa2900dd","delete_r1"],[0x3af0,"fa2900dd","delete_r1"],[0x3b02,"fa2800dd","delete_r0"]];
/* narrower frequency match for lockouts; see TIGHT_UI and TIGHT_GPS in r3_mod.py */
const TIGHT_UI = [[0xa9cc,0x2105,0x2101],[0xa9f2,0x2103,0x2101],[0xaa2c,0x2103,0x2101],[0xaa5e,0x210a,0x2102],[0xaa90,0x210a,0x2102],[0xab42,0x2803,0x2801],[0xab52,0x2803,0x2801],[0xab76,0x2805,0x2801],[0xab86,0x2805,0x2801],[0xabb6,0x280a,0x2802],[0xac42,0x280a,0x2802]];
const TIGHT_GPS = [[0x396a,0x1f60,0x1e60],[0x396e,0x1d60,0x1c60],[0x3984,0x1ee0,0x1e60],[0x3988,0x1ce0,0x1c60],[0x3a24,0x380a,0x3802],[0x3a28,0x3014,0x3004]];

/* The new display, as in theme() in r3_mod.py: Uniden's pixel writes are switched off, our lettering and drawing code go
   where its fonts and pictures were, and our screens hook in after its own. */
function theme(u, U) {
  const art = unb64(PAYLOAD.art), at0 = 0x14268, half = (...n) => { const o = new Uint8Array(2*n.length), v = view(o); n.forEach((x, i) => v.setUint16(2*i, x, true)); return o; };
  need(at0 + art.length <= 0x1bb5c, "art size"); u.set(art, at0);
  for (const [at, code] of Object.entries(PAYLOAD.rooms)) u.set(unb64(code), +at);
  const swapin = (at, old, ...parts) => { need(hex(u.subarray(at, at + old.length/2)) === old, "code at 0x" + at.toString(16)); u.set(join(parts), at); };
  for (const [at, old] of [[0xd0f8,"ffb583b0"],[0xd17c,"ffb581b0"],[0xd276,"70b50646"],[0xd296,"ffb583b0"],[0x12648,"ffb587b0"],[0x1065c,"f8b57248"],[0x108b6,"f8b5"]]) swapin(at, old, half(0x4770));
  for (const [at, old, name] of [[0xd15c,"10b50020c5490968","clear_hook"],[0xf06a,"70b504460d461e23","kaseg_hook"],[0xf8e8,"70b505460e461c23","kblk_hook"]])
    swapin(at, old, half(0xb510), bl(at + 2, U[name]), half(0xbd10));
  swapin(0x109aa, "3eb5c2484478", half(0xb510), bl(0x109ac, 0xd8a0), half(0xbd10));
  swapin(0xfe8e, "f1b596b01698401c", half(0xb510), bl(0xfe90, 0xd8a0), half(0xbd10)); swapin(0x1020a, "f7b586b000200590", half(0xb510), bl(0x1020c, U.left_hook), half(0xbd10));
  swapin(0x107ba, "002026490870", bl(0x107ba, U.line_hook), half(0xe030)); swapin(0x34c2, "854800688549", bl(0x34c2, U.volume_hook), half(0xe0b3));
  for (const at of [0xda30, 0xdb0a]) hook(u, at, 0xd0f8, U.raw_bg);
  for (const at of [0xda50, 0xda62, 0xda72, 0xda8a, 0xdaa2]) hook(u, at, 0xd296, U.raw_fg);
  for (const at of [0x10b82, 0x10baa, 0x10bc6]) hook(u, at, 0xd1e6, U.dot_hook);
  for (const at of [0x6f40, 0x6f66, 0x6f8c, 0x6fb2, 0x6fd8, 0x700c]) hook(u, at, 0x6d12, U.quant_hook);
  hook(u, 0x0328, 0xd15c, U.boot_clear); hook(u, 0x0e5c, 0xd8be, U.logo_hook); hook(u, 0x121c4, 0x10bea, U.idle_hook); hook(u, 0x11cd2, 0x114ac, U.alert_hook);
}

function pad(b) {                             /* the updater sizes a section as (n // 512 + 1) * 512 */
  const o = new Uint8Array((Math.floor(b.length / 512) + 1) * 512).fill(255); need(o.length < 0x1F000, "size"); o.set(b); return o;
}
const ver = n => new Uint8Array([(3 << 10 | n) & 255, (3 << 10 | n) >> 8]);

async function build(fw) {
  const G = PAYLOAD.gps.sym, U = PAYLOAD.ui.sym;
  need(await sha256(fw) === STOCK, "not stock 1.66");
  let g = decode(fw.slice(GPS.off, GPS.off + GPS.slot), GPS.key).slice(0, GPS.len), u = decode(fw.slice(UI.off, UI.off + UI.slot), UI.key).slice(0, UI.len);
  g = join([g, stubs(), unb64(PAYLOAD.gps.code)]);
  u = join([u, unb64(PAYLOAD.ui.code)]);
  for (const [at, old, name] of SITES) put(g, at, old, bl(at, G[name]));
  const gv = view(g), uv = view(u);
  hook(g, 0x4d88, 0x4cb8, G.add_hook); hook(g, 0x4da6, 0x4d18, G.del_dispatch);
  hook(g, 0x4b0c, 0x3b36, G.release_hook); hook(g, 0x272e, 0x1196, G.compact_hook);
  hook(u, 0x049e, 0xa6c8, U.cycle); hook(u, 0xaae4, 0xa65a, U.block_hook);
  hook(u, 0x804e, 0x7c9e, U.nav_hook); hook(u, 0x8096, 0x7c9e, U.nav_hook);
  hook(u, 0x7c90, 0x742c, U.draw_hook); hook(u, 0xa1fe, 0x9a0a, U.del_hook);
  for (const at of [0xc9e0, 0xca12, 0xca44, 0xca76, 0xcaa8, 0xcada, 0xcb0c]) hook(u, at, 0xc24c, U.accept_hook); hook(u, 0x997c, 0xb38e, U.reset_hook);
  theme(u, U);
  put(g, 0x38a4, "8004400e", bl(0x38a4, G.list_hook)); put(g, 0x3800, "0004800f", bl(0x3800, G.alt_hook)); put(g, 0x38ae, "00203c49", bl(0x38ae, G.note_hook)); put(g, 0x37e2, "40186f49", bl(0x37e2, G.sun_hook));
  need(uv.getUint16(0x5122, true) === 0x227f, "code at 0x5122"); uv.setUint16(0x5122, 0x221f, true);
  put(u, 0x9fc2, "d6480078", bl(0x9fc2, U.act_hook));
  put(u, 0x9f48, "4030c068", bl(0x9f48, U.back_hook)); for (const at of [0xab46, 0xab56, 0xab7a, 0xab8a, 0xabba, 0xac46]) hook(u, at, 0xa34c, U.hold_hook); hook(u, 0xd94c, 0xd7dc, U.dim_hook); hook(u, 0x0574, 0xd7dc, U.dim_hook); put(u, 0x50a4, "b448807a", bl(0x50a4, U.count_hook)); put(u, 0x4a04, "47480069", bl(0x4a04, U.mute_hook));
  for (const at of [0x81da, 0x8222, 0x824e, 0x880a, 0x8836, 0x9590, 0x95ca]) hook(u, at, 0x338e, U.pressed);
  for (const [f, l] of [[0x10e24, [0x1171c, 0x117d8, 0x118ce, 0x119b6, 0x11ae8, 0x11b56]], [0x10f8c, [0x11936, 0x11ab2, 0x11b16, 0x11b84]], [0x10ff2, [0x11888, 0x1194e, 0x11abc, 0x11b2a]],
    [0x11086, [0x118c0, 0x119a8, 0x11ada, 0x11b48]], [0x110f6, [0x1192e, 0x11aa8, 0x11b20, 0x11b8e]]]) for (const at of l) hook(u, at, f, 0xd0f8);
  for (const [v, list] of [[uv, TIGHT_UI], [gv, TIGHT_GPS]]) for (const [at, old, now] of list) { need(v.getUint16(at, true) === old, "code at 0x" + at.toString(16)); v.setUint16(at, now, true); }
  KBLOCKS.forEach(([lo, hi], i) => { uv.setUint16(U.kblocks + 4*i, lo, true); uv.setUint16(U.kblocks + 4*i + 2, hi, true); });
  uv.setUint32(U.learn_bands, 0x17, true);
  const uiVer = 975, gpsVer = 935;
  need(uv.getUint32(0x100, true) === (3 << 10 | 166) && gv.getUint32(0x100, true) === 122, "version words");
  uv.setUint32(0x100, 3 << 10 | uiVer, true); gv.setUint32(0x100, gpsVer, true);
  const head = fw.slice(0, UI.off), hv = view(head);
  hv.setUint32(0, (hv.getUint32(0, true) & 0xFF000000 | u.length) >>> 0, true); hv.setUint32(8, g.length, true);
  const uiEnd = UI.off + UI.slot, gpsEnd = GPS.off + GPS.slot;
  const out = join([head, encode(pad(u), UI.key), ver(uiVer), fw.subarray(uiEnd + 2, GPS.off), encode(pad(g), GPS.key), ver(gpsVer), fw.subarray(gpsEnd + 2)]);
  need(await sha256(out) === RESULT, "final check");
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
