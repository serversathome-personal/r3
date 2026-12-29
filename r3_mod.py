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
GPS_SYM = {'list_hook': 25036, 'alt_hook': 25046, 'compact_hook': 25054, 'mute_r1': 25064, 'mute_r0': 25066, 'delete_r1': 25076, 'delete_r0': 25078, 'release_r6': 25098, 'add_hook': 25224, 'del_dispatch': 25260, 'release_hook': 27144}
UI_CODE = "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"
UI_SYM = {'label_hook': 115068, 'cycle': 115276, 'learn_bands': 117284, 'accept_hook': 116028, 'kblocks': 115044, 'block_hook': 116180, 'nav_hook': 116228, 'draw_hook': 116368, 'act_hook': 116840, 'del_hook': 117104, 'reset_hook': 117192}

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

def patch(fw, mute, release, extras=True, ka=True, kblocks=KBLOCKS, build=6):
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
        for site in (0x10dca, 0x11cee): hook(u, site, 0x108b6, U["label_hook"])
        # Spare bits of the GPS chip's status message carry "learned" and the day count; the screen chip then masks the first.
        for img, at, old, new in [(g, 0x38a4, "8004400e", bl(0x38a4, G["list_hook"])), (g, 0x3800, "0004800f", bl(0x3800, G["alt_hook"])),
                                  (u, 0x5122, "7f22", bytes([0x1f, 0x22]))]:
            assert img[at:at+len(new)].hex() == old, hex(at)
            img[at:at+len(new)] = new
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
    p.add_argument("--build", type=int, default=6, help="0-9; change it each time you rebuild with new options")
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
