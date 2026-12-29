#!/usr/bin/env python3
"""Uniden R3 v166.222.122: wider lockout radius, auto lockouts, auto-unlearn, extra K blocks.

ORIGINAL-HARDWARE R3 ONLY (8 or 9 character serial). Does nothing useful on
10-character-serial units, which run a separate encrypted image.
EXPERIMENTAL. A bad flash can brick it.

  radius only (flash this first):  python3 r3_mod.py stock.bin out.bin --radius-only
  everything:                      python3 r3_mod.py stock.bin out.bin
  never learn Ka:                  add --no-ka
  change a K block (4 to 9):       --kblock 5=24.158-24.165 (repeat for others)
  rebuilding with new options:     --build 5 (then 6, ...) or Uniden's updater skips it

FLASHING with Uniden R Series Tool v2.27: open the .bin from the file-select update screen.
  The full build shows as version 9.6x. To go back, flash stock v1.66 the same way.

Distances are metres. Stock is mute 200, release 250.

AUTO LOCKOUT  An X, K or Ka alert lasting 1 second is noted with its place and frequency.
  The third DAY it is seen within 250 m of that spot, inside 30 days, it becomes a normal
  lockout. Unlock one by hand and nothing on that frequency within 800 m
  is learned again, until Delete All Auto (or about 85 later unlocks) clears that. Needs a
  GPS fix. Ka is learned only while Mute Mem is "X K Ka". MRCD/MRCT, laser and K-blocked
  signals are never learned. Learning pauses at 480 saved lockouts.
AUTO UNLEARN  Pass within 120 m of a LEARNED lockout on two different days without hearing
  it and the lockout is removed. For X and K, hearing it again forgives a miss (after 5
  misses in all the next one removes it). Ka misses are never forgiven. Manual lockouts
  are never touched.
EXTRA K BLOCKS  K blk4 to K blk9 follow K blk3 in the settings menu, each Off, On, Weak or Mute.
  On drops the signal. Weak drops it below 4 bars. Mute shows it silently. All start Off.
  Uniden's own K blk1 to K blk3 work exactly as before.
DELETE ALL AUTO?  New settings item after "Delete All Mute?". Removes learned lockouts and
  everything half-learned, and forgets hand-unlocked spots; keeps manual lockouts.
"""
import argparse, base64, hashlib, struct, sys

GPS_OFF, GPS_SLOT, KEY = 0x2ba2a, 25088, 183
CODE_LEN = 24988                       # stock length of the GPS code
FILE_SHA = "d356b93a2a86511a2c4baff4fcd1472311764088fa6a0de9e492d2328a5153c3"  # R3_v166.222.122_db261110.bin
GPS_SHA = "2fd13881ffee1c667fa06839fd6625ae555fc2ca267f4e71509b3c78283c4f63"                      # sha256 of the stock decoded GPS section
CAVE = CODE_LEN                        # unused 0xFF padding, already inside the slot
# address, original bytes, kind
SITES = [(0x3cfe, "c82900dd", "mute_r1"), (0x3e36, "c82900dd", "mute_r1"), (0x3e48, "c82800dd", "mute_r0"),
         (0x3b86, "fa2e00dc", "release_r6"),
         (0x3a98, "fa2900dd", "delete_r1"), (0x3af0, "fa2900dd", "delete_r1"), (0x3b02, "fa2800dd", "delete_r0")]

def decode(d, KEY=KEY):
    o = bytearray(len(d))
    for i in range(0, len(d), 4):
        for k in range(4):
            o[i+k] = (sum(((d[i+j] >> 2*k) & 3) << 2*j for j in range(4)) - KEY) & 255
    return bytes(o)

def encode(b, KEY=KEY):
    o = bytearray(len(b))
    for i in range(0, len(b), 4):
        q = [(x + KEY) & 255 for x in b[i:i+4]]
        for j in range(4):
            o[i+j] = sum(((q[k] >> 2*j) & 3) << 2*k for k in range(4))
    return bytes(o)

def bl(src, dst):
    v = (dst - (src + 4)) >> 1
    s, i1, i2 = (v >> 23) & 1, (v >> 22) & 1, (v >> 21) & 1
    return struct.pack("<HH", 0xF000 | s << 10 | (v >> 11) & 0x3FF,
                       0xD000 | ((i1 ^ s ^ 1) << 13) | ((i2 ^ s ^ 1) << 11) | v & 0x7FF)

def cave(mute, release):
    """Thumb stubs. BL lands here; return normally = take the following branch,
    return +2 = skip it, exactly like the cmp/conditional pair being replaced."""
    h = [0x1C08,          # 00 mute_r1:    adds r0,r1,#0
         0x4A09,          # 02 mute_r0:    ldr r2,=mute
         0xE001,          # 04             b core
         0x1C08,          # 06 delete_r1:  adds r0,r1,#0
         0x4A08,          # 08 delete_r0:  ldr r2,=release
         0x4290,          # 0a core:       cmp r0,r2
         0xDC02,          # 0c             bgt out
         0x4673,          # 0e skip:       mov r3,lr
         0x1C9B,          # 10             adds r3,r3,#2
         0x4718,          # 12             bx r3
         0x4770,          # 14 out:        bx lr
         0x4A05,          # 16 release_r6: ldr r2,=release
         0x4296,          # 18             cmp r6,r2
         0xDCF8,          # 1a             bgt skip
         0x4770,          # 1c             bx lr
         0x46C0, 0x46C0, 0x46C0, 0x46C0, 0x46C0]     # 1e..26 nop
    code = struct.pack("<%dH" % len(h), *h)
    assert len(code) == 0x28
    return code + struct.pack("<ii", mute, release)  # 28 mute, 2c release
ENTRY = dict(mute_r1=0, mute_r0=2, delete_r1=6, delete_r0=8, release_r6=0x16)

UI_OFF, UI_SLOT, UI_KEY, UI_LEN = 0x18, 115200, 182, 115044
UI_SHA = "e62922190b071bdd03c73f4a063a8b4ef98dc70eac84901d9067fc1833e3b6d7"
# compiled Cortex-M0 code, loaded at the end of each stock section
GPS_CODE = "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"
GPS_SYM = {'compact_hook': 25036, 'mute_r1': 25046, 'mute_r0': 25048, 'delete_r1': 25058, 'delete_r0': 25060, 'release_r6': 25080, 'add_hook': 25204, 'del_dispatch': 25240, 'release_hook': 26892}
UI_CODE = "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"
UI_SYM = {'cycle': 115068, 'learn_bands': 116644, 'accept_hook': 115380, 'kblocks': 115044, 'block_hook': 115532, 'nav_hook': 115580, 'draw_hook': 115720, 'act_hook': 116212, 'del_hook': 116464, 'reset_hook': 116552}

# How close a signal must be to a lockout's frequency, in steps of 10 MHz. Stock: X 5, K 3, Ka 10. Here: X 1, K 1, Ka 2,
# so a door opener's lockout can't silence a police gun nearby. (address, stock instruction, new instruction)
TIGHT_UI = [(0xa9cc, 0x2105, 0x2101), (0xa9f2, 0x2103, 0x2101), (0xaa2c, 0x2103, 0x2101),      # match: X, K, MRCD
            (0xaa5e, 0x210a, 0x2102), (0xaa90, 0x210a, 0x2102),                                # match: Ka, Ka POP
            (0xab42, 0x2803, 0x2801), (0xab52, 0x2803, 0x2801),                                # 5 seconds after a match: K
            (0xab76, 0x2805, 0x2801), (0xab86, 0x2805, 0x2801),                                #   X
            (0xabb6, 0x280a, 0x2802), (0xac42, 0x280a, 0x2802)]                                #   Ka
TIGHT_GPS = [(0x396a, 0x1f60, 0x1e60), (0x396e, 0x1d60, 0x1c60),                               # what an unlock removes: X
             (0x3984, 0x1ee0, 0x1e60), (0x3988, 0x1ce0, 0x1c60),                               #   K
             (0x3a24, 0x380a, 0x3802), (0x3a28, 0x3014, 0x3004)]                               #   Ka

def hook(img, site, old, new):
    assert img[site:site+4] == bl(site, old), hex(site)
    img[site:site+4] = bl(site, new)

def slot(n):
    """Uniden's updater sizes a section as (n // 512 + 1) * 512, so an exact multiple gets one more page."""
    return (n // 512 + 1) * 512

# K blk4 to K blk9: ranges where car sensors are commonly reported. Nothing near 24.125 or 24.150 GHz, where K police guns are centred.
KBLOCKS = [(24050,24079),(24158,24165),(24171,24180),(24181,24193),(24205,24219),(24220,24250)]

def patch(fw, mute, release, extras=True, ka=True, kblocks=KBLOCKS, build=5):
    if not 0 <= build <= 9:
        sys.exit("build must be 0 to 9")
    if not 200 <= mute < release <= 2000:
        sys.exit("need 200 <= mute < release <= 2000 (metres)")
    if len(kblocks) != 6 or any(not 24050 <= lo <= hi <= 24250 for lo, hi in kblocks):
        sys.exit("each K block is low-high between 24.050 and 24.250 GHz")
    g = bytearray(decode(fw[GPS_OFF:GPS_OFF+GPS_SLOT])); u = bytearray(decode(fw[UI_OFF:UI_OFF+UI_SLOT], UI_KEY))
    if hashlib.sha256(g).hexdigest() != GPS_SHA or hashlib.sha256(u).hexdigest() != UI_SHA:
        sys.exit("not stock R3 v166.222.122 code - refusing to touch this file")
    first, _, glen = struct.unpack_from("<III", fw)
    assert glen == CODE_LEN and first & 0xFFFFFF == UI_LEN
    del g[CODE_LEN:]
    g += cave(mute, release)
    for a, old, kind in SITES:
        assert g[a:a+4] == bytes.fromhex(old), hex(a)
        g[a:a+4] = bl(a, GPS_SYM[kind] if extras else CAVE + ENTRY[kind])   # full build: distance comes from the menu
    ulen = UI_LEN
    if extras:
        del u[UI_LEN:]
        G, U = GPS_SYM, UI_SYM
        g += base64.b64decode(GPS_CODE); u += base64.b64decode(UI_CODE); ulen = len(u)
        hook(g, 0x4d88, 0x4cb8, G["add_hook"]); hook(g, 0x4da6, 0x4d18, G["del_dispatch"])
        hook(g, 0x4b0c, 0x3b36, G["release_hook"])
        hook(g, 0x272e, 0x1196, G["compact_hook"])
        hook(u, 0x049e, 0xa6c8, U["cycle"])
        hook(u, 0xaae4, 0xa65a, U["block_hook"])
        hook(u, 0x804e, 0x7c9e, U["nav_hook"]); hook(u, 0x8096, 0x7c9e, U["nav_hook"])
        hook(u, 0x7c90, 0x742c, U["draw_hook"]); hook(u, 0xa1fe, 0x9a0a, U["del_hook"])
        for img, at, old, new in [(u, *t) for t in TIGHT_UI] + [(g, *t) for t in TIGHT_GPS]:
            assert struct.unpack_from("<H", img, at)[0] == old, hex(at)
            struct.pack_into("<H", img, at, new)
        hook(u, 0xca12, 0xc24c, U["accept_hook"]); hook(u, 0x997c, 0xb38e, U["reset_hook"])
        assert u[0x9fc2:0x9fc8].hex() == "d64800780300"      # ldr r0,=item; ldrb r0,[r0]; movs r3,r0
        u[0x9fc2:0x9fc6] = bl(0x9fc2, U["act_hook"])
        for i, (lo, hi) in enumerate(kblocks):
            struct.pack_into("<HH", u, U["kblocks"] + 4*i, lo, hi)
        struct.pack_into("<I", u, U["learn_bands"], 0x17 if ka else 0x06)
    # Own version numbers: the updater skips a chip whose version already matches the file.
    ui_ver, gps_ver = (960 + build, 920 + build) if extras else (166, 910 + build)
    assert struct.unpack_from("<I", u, 0x100)[0] == 3 << 10 | 166 and struct.unpack_from("<I", g, 0x100)[0] == 122
    struct.pack_into("<I", u, 0x100, 3 << 10 | ui_ver); struct.pack_into("<I", g, 0x100, gps_ver)
    glen = len(g)
    u = u[:ulen].ljust(slot(ulen), b"\xff"); g = g.ljust(slot(glen), b"\xff")
    assert len(u) < 0x1F000 and len(g) < 0x1F000      # settings and update flag live above this
    ui_end, gps_end = UI_OFF + UI_SLOT, GPS_OFF + GPS_SLOT
    assert fw[ui_end:ui_end+9] == struct.pack("<H", 3 << 10 | 166) + b"DRSWMAI"
    assert fw[gps_end:gps_end+9] == struct.pack("<H", 3 << 10 | 122) + b"DRSWSUB"
    head = bytearray(fw[:UI_OFF])
    struct.pack_into("<I", head, 0, first & 0xFF000000 | ulen); struct.pack_into("<I", head, 8, glen)
    return bytes(head) + encode(bytes(u), UI_KEY) + struct.pack("<H", 3 << 10 | ui_ver) + fw[ui_end+2:GPS_OFF] \
        + encode(bytes(g)) + struct.pack("<H", 3 << 10 | gps_ver) + fw[gps_end+2:]

def parse_kblocks(v):
    out = list(KBLOCKS)
    try:
        for s in v or ():
            n, r = s.split("="); lo, hi = r.split("-")
            if not 4 <= int(n) <= 9: raise ValueError
            out[int(n) - 4] = (round(float(lo) * 1000), round(float(hi) * 1000))
    except ValueError:
        sys.exit("K blocks look like 5=24.158-24.165, numbered 4 to 9")
    return out

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("firmware"); p.add_argument("output")
    p.add_argument("--mute", type=int, default=400); p.add_argument("--release", type=int, default=475)
    p.add_argument("--radius-only", action="store_true"); p.add_argument("--no-ka", action="store_true")
    p.add_argument("--kblock", action="append")
    p.add_argument("--build", type=int, default=5, help="0-9; change it each time you rebuild with new options")
    a = p.parse_args()
    kb = parse_kblocks(a.kblock)
    if not a.radius_only and (a.mute, a.release) != (400, 475):
        sys.exit("--mute and --release are for --radius-only; the full build sets the distance in the detector's menu")
    fw = open(a.firmware, "rb").read()
    if hashlib.sha256(fw).hexdigest() != FILE_SHA:
        raise SystemExit("not the exact R3 v1.66 file this was made for (166.222.122, database 2026/11/10), or a damaged copy")
    out = patch(fw, a.mute, a.release, not a.radius_only, not a.no_ka, kb, a.build)
    with open(a.output, "xb") as f: f.write(out)
    print("mute %d m, release %d m; %d -> %d bytes; versions UI %s, GPS %s" % ((a.mute, a.release, len(fw), len(out)) +
          (("1.66 (stock, not re-flashed)", "9.1%d" % a.build) if a.radius_only else ("9.6%d" % a.build, "9.2%d" % a.build))))
    print("radius only" if a.radius_only else "auto lockout: %s; extra K blocks: %s" % ("X K" if a.no_ka else "X K Ka",
          ", ".join("%d=%.3f-%.3f" % (i+4, l/1000, h/1000) for i, (l, h) in enumerate(kb))))
