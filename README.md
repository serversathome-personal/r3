# Uniden R3: auto lockouts, wider mutes and six more K blocks

Custom firmware for the **original-hardware Uniden R3**, built on Uniden's own v1.66 (UI 166, DSP 222, GPS 122). It adds functions, not themes. The radar chip's code is untouched, so detection range is exactly what Uniden shipped.

> **Read this first.** This is unofficial and not made or approved by Uniden. A bad flash can brick a detector. It has been flashed successfully on **one** R3. Radar detectors are illegal in some places, including in vehicles in Virginia and Washington, DC. Check your local law.

## Will it work on mine?

Look at the serial number on the back.

| Serial number | Hardware | Works? |
|---|---|---|
| 8 or 9 characters | Original | Yes |
| 10 characters | Newer, runs a separate encrypted image | No, the mod does nothing |

The R7, R4, R8 and other models need their own work. Do not flash this on them.

## What was done

1. Decoded Uniden's v1.66 update file and compared it with earlier versions and with the R7's.
2. Found the code for GPS lockouts, K blocks, menus and saved settings in the R3's two Cortex-M0 chips.
3. Wrote new functions in C, placed them in unused flash, and redirected a few calls in Uniden's code to them.
4. Built an emulator that runs both chips together, and tested each feature there against stock.
5. Had a separate AI reviewer try to break it, and fixed what it found.
6. Flashed a real R3 in stages: stock as a rehearsal, then the radius change alone, then everything.

## What it does

### 1. Wider GPS lockouts
Saved mutes ("Mute Memory") now cover about **400 m** instead of 200 m. This includes mutes you saved before flashing. Moving away ends the mute at 475 m instead of 250 m.

### 2. Automatic lockouts
- An X, K or Ka alert that lasts about a second is noted with its position and frequency.
- When the same signal is heard within 250 m of that spot on **three different days** inside 30 days, it becomes a normal lockout and shows "Mute Mem".
- **Ka is learned only if Mute Memory for Ka is turned on** in the menu. It is off by default.
- MRCD/MRCT, laser, and anything muted by a K block are never learned.
- Learning pauses at 480 saved lockouts so it cannot push out the ones you saved by hand (the detector holds 500).

### 3. Automatic unlearning
Pass within 120 m of a *learned* lockout on two different days without hearing the signal, and the lockout is removed. Lockouts you saved by hand are never removed.

### 4. Unlocking sticks
Unlock a spot by hand (press Mute twice during a muted alert) and that frequency is not relearned within 800 m, until you use Delete All Auto or make about 85 more unlocks.

### 5. "Delete All Auto?"
A new menu item, right after "Delete All Mute?". It clears everything the detector learned by itself and keeps your manual lockouts.

### 6. Six extra K blocks
K blk4 to K blk9 come right after Uniden's K blk3 in the menu. Each has its own setting:

| Setting | Effect |
|---|---|
| Off | Normal alerts (the default for all six) |
| On | Signals in the range are dropped |
| Weak | Dropped below 4 bars, normal alert at 4 or 5 |
| Mute | Shown on screen, silent |

Uniden's K blk1 to K blk3 work exactly as before.

## Recommended K block settings

| Block | Range (GHz) | Often reported from | Start with |
|---|---|---|---|
| K blk4 | 24.050–24.079 | GM, Cadillac | **Weak** |
| K blk5 | 24.158–24.165 | Chrysler, Jeep, Honda, Acura | **Weak** |
| K blk6 | 24.171–24.180 | GM, Cadillac, Mercedes | **Weak** |
| K blk7 | 24.181–24.193 | GM, Honda, Cadillac | **Off**, Weak if you get false alerts here |
| K blk8 | 24.205–24.219 | Honda | **Weak** |
| K blk9 | 24.220–24.250 | Honda Odyssey, scattered reports | **Off**, Weak if you get false alerts here |

Why **Weak**: car blind-spot sensors usually show few bars, and a strong signal still alerts. Use Mute or On only for a range that keeps bothering you.

**No block covers 24.125 or 24.150 GHz**, where K-band police guns are centred. Guns are allowed to drift well away from centre, so no K block is completely free of police risk. The car makes come from owner reports online, not measurements, and one make can use several frequencies. Trust what your own detector shows.

## Limits to know about

- It cannot tell a door opener from a police radar that sits in the same place on the same frequency for three days. If a known speed trap goes quiet, unlock it.
- A wider lockout also mutes a real radar on that frequency over a larger area.
- Auto lockouts need a GPS fix.

## Build it

There is no firmware file in this repository, because almost all of one is Uniden's copyrighted code. The patcher turns Uniden's free download into the finished file. You need Python 3 and nothing else.

1. Download the R3 firmware **1.66** zip dated 11/16/2026 (`R3_20261113.zip`) and unzip it. You want the file with database 2026/11/10; the patcher refuses any other. Get it from [Uniden's R3 download page](https://www.uniden.info/download/index.cfm?s=R3).
2. Run:

```
python3 r3_mod.py R3_v166.222.122_db261110.bin R3_radius_only.bin --radius-only --build 1
python3 r3_mod.py R3_v166.222.122_db261110.bin R3_full.bin
```

3. Check the results (`sha256sum`, or `Get-FileHash` on Windows):

| File | SHA-256 | Shows as |
|---|---|---|
| Uniden's 1.66 | `d356b93a2a86511a2c4baff4fcd1472311764088fa6a0de9e492d2328a5153c3` | 166. 222. 122 |
| Radius only | `956498dd6c0ea2ce868442b47aa732166ce511703fa39d609e786c3f5727a7e6` | 166. 222. 911 |
| Full | `b30c9a577e3ed90a55cb51b03311ef09b700681e866dd4ad7d07cc4a194fc17b` | 964. 222. 924 |

Options: `--mute` and `--release` (metres), `--no-ka`, `--kblock 5=24.158-24.165` to change a range. Add `--build 5` (then 6, and so on, up to 9) each time you change options, or Uniden's updater sees the same version and skips it.

## Flash it

Use the **Uniden R Series Tool** (tested with v2.27) from the same download page, on Windows.

1. Unplug the detector's power cord. Use only the USB cable, and never disconnect it during an update.
2. **Rehearse with stock.** Click **Start Update**, tick **Recovery Mode**, and update. If this fails, stop.
3. Click **Download Files**, open the **radius only** file, and click **Start Download**. Restart the detector several times and wait for "GPS Connected".
4. Do the same with the **full** file.
5. Set your K blocks: press Menu, use Vol + or Vol − to reach K blk4 to K blk9, and press Menu to change each one.

After this, **do not use Start Update**, because it puts stock firmware back. To go back on purpose, open Uniden's 1.66 file in **Download Files**.

## How it was tested

- In an emulator that runs the real main-chip and GPS-chip programs together: every block in every mode, learning, unlearning, unlocking, power cuts, menu order, factory reset, alert speed against stock, and random driving with button presses.
- Through the update tool's own decompiled file checks.
- On one real R3: it flashes, starts and gets a GPS fix.

The emulator cannot prove how the detector's loader behaves or how it receives real radar.

`bench/` is that emulator as a web page. Serve the folder (`python3 -m http.server`), open `bench/index.html`, load a firmware file and drive past signals. Files stay in your browser.

## What's here

| Path | What it is |
|---|---|
| `r3_mod.py` | The patcher. This is all you need to build the firmware |
| `src/` | C source for the added code, and the script that rebuilds `r3_mod.py` |
| `bench/` | Browser bench, emulator core and tests |
| `LLM_GUIDE.md` | Everything an AI assistant needs to reproduce or extend this |

## Tools and projects used

- [Uniden R Series Tool and R3 firmware](https://www.uniden.info/download/index.cfm?s=R3)
- [Ashwin-Iyer1/Uniden-Firmware-Decompilation-Tool](https://github.com/Ashwin-Iyer1/Uniden-Firmware-Decompilation-Tool) and [RadarDetectors/uniden-firmware-tool](https://github.com/RadarDetectors/uniden-firmware-tool): earlier work on the firmware format
- [shimbimmy/uniden-r7-jet-firmware](https://github.com/shimbimmy/uniden-r7-jet-firmware): the idea for the browser bench, and part of its processor core (MIT, see `THIRD_PARTY_NOTICES.md`)
- [Ghidra](https://github.com/NationalSecurityAgency/ghidra), [Capstone](https://www.capstone-engine.org/), [Unicorn Engine](https://www.unicorn-engine.org/): reading and emulating the code
- [Zig](https://ziglang.org/) (as a C compiler) and [pyelftools](https://github.com/eliben/pyelftools): building it
- [Node.js](https://nodejs.org/): running the tests
- [Claude](https://claude.ai/): wrote the code, the tests and these documents

## License

[MIT](LICENSE) for the code and documents in this repository. It does not cover Uniden's firmware, which is not included here. Part of the emulator core comes from another MIT project, credited in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
