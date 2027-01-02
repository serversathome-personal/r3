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
GPS_CODE = "@GC@"
GPS_SYM = @GS@
UI_CODE = "@UC@"
UI_SYM = @US@
ART = "@ART@"        # Barlow lettering and shapes, then the code that draws with them; takes the place of Uniden's fonts and pictures
ROOMS = @ROOMS@      # more of our code, in the bodies of Uniden drawing functions that are never entered now
ART_AT, ART_END = 0x14268, 0x1bb5c               # everything here is only read by the drawing code switched off below

# Uniden's drawing routines: fill, picture, pixel, fill, 1-bit picture. (address, first instructions)
OFF = [(0xd0f8, "ffb583b0"), (0xd17c, "ffb581b0"), (0xd276, "70b50646"), (0xd296, "ffb583b0"), (0x12648, "ffb587b0"),
       (0x1065c, "f8b57248"), (0x108b6, "f8b5")]                    # and the scan animation, and the mute label

# Uniden's alert screen calls five routines that only draw. Their room is ours now, so the calls go to an empty one.
PAINTERS = [(a, f) for f, l in {0x10e24: (0x1171c, 0x117d8, 0x118ce, 0x119b6, 0x11ae8, 0x11b56), 0x10f8c: (0x11936, 0x11ab2, 0x11b16, 0x11b84),
            0x10ff2: (0x11888, 0x1194e, 0x11abc, 0x11b2a), 0x11086: (0x118c0, 0x119a8, 0x11ada, 0x11b48), 0x110f6: (0x1192e, 0x11aa8, 0x11b20, 0x11b8e)}.items() for a in l]

def theme(u, U):
    """The new display. Uniden's screen logic keeps running, its pixel writes do nothing, and our code paints the result."""
    f = base64.b64decode(ART); assert len(f) <= ART_END - ART_AT
    u[ART_AT:ART_AT+len(f)] = f
    for at, code in ROOMS.items():
        code = base64.b64decode(code); u[at:at+len(code)] = code
    def put(at, old, *new):
        assert u[at:at+len(old)//2].hex() == old, hex(at)
        code = b"".join(x if isinstance(x, bytes) else struct.pack("<H", x) for x in new); u[at:at+len(code)] = code
    for at, old in OFF: put(at, old, 0x4770)                                      # bx lr
    for at, old, name in [(0xd15c, "10b50020c5490968", "clear_hook"), (0xf06a, "70b504460d461e23", "kaseg_hook"), (0xf8e8, "70b505460e461c23", "kblk_hook")]:
        put(at, old, 0xb510, bl(at + 2, U[name]), 0xbd10)                         # push {r4,lr}; bl; pop {r4,pc}
    put(0x109aa, "3eb5c2484478", 0xb510, bl(0x109ac, 0xd8a0), 0xbd10)                   # Uniden's clock: only the tidying up at its end
    put(0xfe8e, "f1b596b01698401c", 0xb510, bl(0xfe90, 0xd8a0), 0xbd10)                # its driving screen, right half: only the tidying up
    put(0x1020a, "f7b586b000200590", 0xb510, bl(0x1020c, U["left_hook"]), 0xbd10)      # and left half
    put(0x107ba, "002026490870", bl(0x107ba, U["line_hook"]), 0xe030)          # draw our line, then b 0x10822
    put(0x34c2, "854800688549", bl(0x34c2, U["volume_hook"]), 0xe0b3)                  # draw our volume, then b 0x3630
    for at in (0xda30, 0xdb0a): hook(u, at, 0xd0f8, U["raw_bg"])
    for at in (0xda50, 0xda62, 0xda72, 0xda8a, 0xdaa2): hook(u, at, 0xd296, U["raw_fg"])
    for at in (0x10b82, 0x10baa, 0x10bc6): hook(u, at, 0xd1e6, U["dot_hook"])
    for at in (0x6f40, 0x6f66, 0x6f8c, 0x6fb2, 0x6fd8, 0x700c): hook(u, at, 0x6d12, U["quant_hook"])
    for at, old in PAINTERS: hook(u, at, old, 0xd0f8)
    hook(u, 0x0328, 0xd15c, U["boot_clear"]); hook(u, 0x0e5c, 0xd8be, U["logo_hook"])
    hook(u, 0x121c4, 0x10bea, U["idle_hook"]); hook(u, 0x11cd2, 0x114ac, U["alert_hook"])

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

def patch(fw, mute, release, extras=True, ka=True, kblocks=KBLOCKS, build=15):
    if not 0 <= build <= 39:
        sys.exit("build must be 0 to 39")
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
        assert u[0x4a04:0x4a08].hex() == "47480069"          # ldr r0,=pins; ldr r0,[r0,#0x10]: the Mute button
        u[0x4a04:0x4a08] = bl(0x4a04, U["mute_hook"])
        hook(u, 0xd94c, 0xd7dc, U["dim_hook"]); hook(u, 0x0574, 0xd7dc, U["dim_hook"])
        assert u[0x50a4:0x50a8].hex() == "b448807a"          # ldr r0,=message; ldrb r0,[r0,#10]
        u[0x50a4:0x50a8] = bl(0x50a4, U["count_hook"])
        for at in (0xab46, 0xab56, 0xab7a, 0xab8a, 0xabba, 0xac46): hook(u, at, 0xa34c, U["hold_hook"])
        hook(u, 0x049e, 0xa6c8, U["cycle"])
        hook(u, 0xaae4, 0xa65a, U["block_hook"])
        hook(u, 0x804e, 0x7c9e, U["nav_hook"]); hook(u, 0x8096, 0x7c9e, U["nav_hook"])
        hook(u, 0x7c90, 0x742c, U["draw_hook"]); hook(u, 0xa1fe, 0x9a0a, U["del_hook"])
        theme(u, U)
        # Spare bits of the GPS chip's status message carry "learned" and the day count; the screen chip then masks the first.
        assert g[0x38ae:0x38b2].hex() == "00203c49"           # movs r0,#0; ldr r1,=message: an empty place in the lockout list
        g[0x38ae:0x38b2] = bl(0x38ae, G["note_hook"])
        assert g[0x37e2:0x37e6].hex() == "40186f49"          # adds r0,r0,r1; ldr r1,=message: two single bits, five to spare
        g[0x37e2:0x37e6] = bl(0x37e2, G["sun_hook"])
        for img, at, old, new in [(g, 0x38a4, "8004400e", bl(0x38a4, G["list_hook"])), (g, 0x3800, "0004800f", bl(0x3800, G["alt_hook"])),
                                  (u, 0x5122, "7f22", bytes([0x1f, 0x22]))]:
            assert img[at:at+len(new)].hex() == old, hex(at)
            img[at:at+len(new)] = new
        for img, at, old, new in [(u, *t) for t in TIGHT_UI] + [(g, *t) for t in TIGHT_GPS]:
            assert struct.unpack_from("<H", img, at)[0] == old, hex(at)
            struct.pack_into("<H", img, at, new)
        [hook(u, at, 0xc24c, U["accept_hook"]) for at in (0xc9e0, 0xca12, 0xca44, 0xca76, 0xcaa8, 0xcada, 0xcb0c)]; hook(u, 0x997c, 0xb38e, U["reset_hook"])
        assert u[0x9fc2:0x9fc8].hex() == "d64800780300"      # ldr r0,=item; ldrb r0,[r0]; movs r3,r0
        u[0x9fc2:0x9fc6] = bl(0x9fc2, U["act_hook"])
        for at in (0x81da, 0x8222, 0x824e, 0x880a, 0x8836, 0x9590, 0x95ca): hook(u, at, 0x338e, U["pressed"])      # what cuts a spoken prompt or tone short in the menu
        assert u[0x9f48:0x9f50].hex() == "4030c0680028e9d1"      # adds r0,#0x40; ldr r0,[r0,#0xc]; cmp r0,#0; bne: the Menu button
        u[0x9f48:0x9f4c] = bl(0x9f48, U["back_hook"])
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
    p.add_argument("--build", type=int, default=15, help="0-39; change it each time you rebuild with new options")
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
          (("1.66 (stock, not re-flashed)", "9.1%d" % a.build) if a.radius_only else ("9.%d" % (60+a.build), "9.%d" % (20+a.build)))))
    print("radius only" if a.radius_only else "auto lockout: %s; extra K blocks: %s" % ("X K" if a.no_ka else "X K Ka",
          ", ".join("%d=%.3f-%.3f" % (i+4, l/1000, h/1000) for i, (l, h) in enumerate(kb))))
