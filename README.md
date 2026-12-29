# Uniden R3: auto lockouts, wider mutes and six more K blocks

Custom firmware for the **original-hardware Uniden R3**, built on Uniden's own v1.66 (UI 166, DSP 222, GPS 122). It adds functions, not themes. The radar chip's code is untouched, so detection range is exactly what Uniden shipped.

> **Read this first.** This is unofficial and not made or approved by Uniden. A bad flash can brick a detector. The previous version (965. 222. 925) was flashed successfully on **one** R3. The current one (966. 222. 926) has passed the emulator tests but is not yet confirmed on a real detector. Radar detectors are illegal in some places, including in vehicles in Virginia and Washington, DC. Check your local law.

## Will it work on mine?

Look at the serial number on the back.

| Serial number | Hardware | Works? |
|---|---|---|
| 8 or 9 characters | Original | Yes |
| 10 characters | Newer, runs a separate encrypted image | No, the mod does nothing |

The R7, R4, R8 and other models need their own work. Do not flash this on them.

## Install it

**[Open the firmware builder](https://serversathome-personal.github.io/r3/)**. It runs in your browser, on a computer or phone. You give it Uniden's own file and it gives you the modified one. Nothing is uploaded and there is nothing to install. Flashing needs a Windows PC and a USB cable.

### 1. Make the file

1. On [Uniden's R3 download page](https://www.uniden.info/download/index.cfm?s=R3), download firmware **1.66 dated 11/16/2026** (`R3_20261113.zip`) and the **R Series Tool** for Windows (tested with v2.27).
2. Open the [firmware builder](https://serversathome-personal.github.io/r3/) and choose the zip. No need to unzip it.
3. Save `R3_full.bin`.

The builder accepts only that exact Uniden file, and it checks the finished file against the tested version before you can save it.

There is no ready-made firmware here because almost all of it is Uniden's copyrighted code. The builder adds our changes to your own copy.

### 2. Flash it

1. Unplug the detector's power cord. Use only the USB cable, and never disconnect it during an update.
2. **Rehearse with stock.** Open the R Series Tool, click **Start Update**, tick **Recovery Mode**, and update. If this fails, stop.
3. Click **Download Files**, open `R3_full.bin`, and click **Start Download**. The version should read **966. 222. 926**. Restart the detector several times and wait for "GPS Connected".

### 3. Set your K blocks

Press Menu, use Vol + or Vol − to reach K blk4 to K blk9, and press Menu to change each one. See the [recommended settings](#recommended-k-block-settings).

### Going back to stock

Open Uniden's 1.66 file in **Download Files** and flash it the same way. **Start Update** also puts stock back, so don't use it if you want to keep the mod.

## What it does

### 1. Wider GPS lockouts, set in the menu
Saved mutes ("Mute Memory") now cover about **400 m** instead of 200 m. This includes mutes you saved before flashing. A new menu item, **Mute Range**, changes it for every lockout at once:

| Mute Range | Mute starts within | Mute ends past |
|---|---|---|
| 200m | 200 m, as stock | 250 m |
| 400m (default) | 400 m | 475 m |
| 600m | 600 m | 675 m |

The gap between the two distances stops a mute from flickering on and off when you are right at the edge.

### Lockouts match a much narrower frequency
Stock lockouts also silence nearby frequencies, so a door opener saved at 24.124 GHz would silence a police gun at 24.150. Here a lockout covers only its own frequency and a little drift. This applies to lockouts you save by hand, learned ones, and any you already had.

| Band | Stock | This firmware |
|---|---|---|
| K | about 30 MHz either way | about 10 MHz |
| X | about 50 MHz | about 10 MHz |
| Ka | about 100 MHz | about 20 MHz |

### 2. Automatic lockouts
- An X, K or Ka alert that lasts about a second is noted with its position and frequency.
- When the same signal is heard within 250 m of that spot on **three different days** inside 30 days, it becomes a lockout. A new menu item, **Auto Learn**, changes that to 2, 3 or 5 days, or turns learning **Off**. Off keeps what it has already learned.
- While it is learning, the corner of the alert screen shows its progress, such as **Seen 1/3**.
- A lockout it learned shows **Auto Mem**. One you saved by hand still shows Uniden's **Mute Mem**.
- **Ka is learned only if Mute Memory for Ka is turned on** in the menu. It is off by default.
- MRCD/MRCT, laser, and anything muted by a K block are never learned.
- Learning pauses at 480 saved lockouts so it cannot push out the ones you saved by hand (the detector holds 500).

### 3. Automatic unlearning
Pass within 120 m of a *learned* lockout on two different days without hearing the signal, and the lockout is removed. Lockouts you saved by hand are never removed.

### 4. Unlocking sticks
Unlock a spot by hand (press Mute twice during a muted alert) and that frequency is not relearned within 800 m, until you use Delete All Auto or make about 85 more unlocks.

### 5. "Delete All Auto?"
A new menu item, right after "Delete All Mute?" and just before Mute Range and Auto Learn. It clears everything the detector learned by itself and keeps your manual lockouts.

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

All nine blocks. K blk1 to K blk3 are Uniden's own, and their ranges here were read from the 1.66 firmware.

| Block | From | Range (GHz) | Often reported from | Start with |
|---|---|---|---|---|
| K&nbsp;blk1 | Uniden | 24.194&NoBreak;–&NoBreak;24.204 | Honda, Acura | **Weak**&nbsp;or&nbsp;On |
| K&nbsp;blk2 | Uniden | 24.166&NoBreak;–&NoBreak;24.170 | Honda, Acura, Chrysler, Jeep, GM | **Weak** |
| K&nbsp;blk3 | Uniden | 24.123&NoBreak;–&NoBreak;24.124 | Mazda | **Off**, next to police 24.125 |
| K&nbsp;blk4 | Added | 24.050&NoBreak;–&NoBreak;24.079 | GM, Cadillac | **Weak**&nbsp;or&nbsp;On |
| K&nbsp;blk5 | Added | 24.158&NoBreak;–&NoBreak;24.165 | Chrysler, Jeep, Honda, Acura | **Weak** |
| K&nbsp;blk6 | Added | 24.171&NoBreak;–&NoBreak;24.180 | GM, Cadillac, Mercedes | **Weak** |
| K&nbsp;blk7 | Added | 24.181&NoBreak;–&NoBreak;24.193 | GM, Honda, Cadillac | **Off**, Weak if needed |
| K&nbsp;blk8 | Added | 24.205&NoBreak;–&NoBreak;24.219 | Honda | **Weak**&nbsp;or&nbsp;On |
| K&nbsp;blk9 | Added | 24.220&NoBreak;–&NoBreak;24.250 | Honda Odyssey, others | **Off**, Weak if needed |

"Weak if needed" means turn it on if you get false alerts in that range.

**Weak or On?** A K block works everywhere you drive, unlike a lockout, which only works at one spot. **On** hides the whole range at any strength, so a police gun that has drifted into it never shows at all. **Weak** still alerts at 4 or 5 bars, but a car sensor right beside you can reach that too. On is a reasonable choice for the ranges furthest from 24.125 and 24.150, marked above, or if police near you rarely use K band. **Mute** is a middle option: you see the alert but don't hear it.

**None of the added blocks covers 24.125 or 24.150 GHz**, where K-band police guns are centred. Guns are allowed to drift well away from centre, so no K block is completely free of police risk. The car makes come from owner reports online, not measurements, and one make can use several frequencies. Trust what your own detector shows.

## Limits to know about

- It cannot tell a door opener from a police radar that sits in the same place on almost the same frequency for three days. If a known speed trap goes quiet, unlock it.
- A wider lockout also mutes a real radar within about 10 MHz (20 on Ka) over a larger area.
- A door opener that drifts more than that alerts again. Save it once more, or let the detector learn it.
- Auto lockouts need a GPS fix.

## How it was tested

- In an emulator that runs the real main-chip and GPS-chip programs together: every block in every mode, learning, unlearning, unlocking, power cuts, menu order, factory reset, alert speed against stock, and random driving with button presses.
- Through the update tool's own decompiled file checks.
- On one real R3, with the previous version (965. 222. 925): it flashes, starts, gets a GPS fix and keeps its new settings. Automatic learning takes several days of driving, so that part has only been tested in the emulator so far.

The emulator cannot prove how the detector's loader behaves or how it receives real radar.

`bench/` is that emulator as a web page. Serve the folder (`python3 -m http.server`), open `bench/index.html`, load a firmware file and drive past signals. Files stay in your browser.

## What was done

1. Decoded Uniden's v1.66 update file and compared it with earlier versions and with the R7's.
2. Found the code for GPS lockouts, K blocks, menus and saved settings in the R3's two Cortex-M0 chips.
3. Wrote new functions in C, placed them in unused flash, and redirected a few calls in Uniden's code to them.
4. Built an emulator that runs both chips together, and tested each feature there against stock.
5. Had a separate AI reviewer try to break it, and fixed what it found.
6. Flashed a real R3 in stages: stock as a rehearsal, then a build with only the wider lockouts, then the full builds.

## Advanced: build it with Python

Use this to change the K block ranges or to turn off Ka learning. It needs Python 3 and nothing else.

```
python3 r3_mod.py R3_v166.222.122_db261110.bin R3_full.bin
```

| File | SHA-256 | Shows as |
|---|---|---|
| Uniden's 1.66 | `d356b93a2a86511a2c4baff4fcd1472311764088fa6a0de9e492d2328a5153c3` | 166. 222. 122 |
| Full | `d3d9d612e22a842fa75f7592d5673928699c676154033bedb139e47cf3a7f182` | 966. 222. 926 |

Options: `--no-ka`, `--kblock 5=24.158-24.165` to change a range. Add `--build 7` (then 8, and so on, up to 9) each time you change options, or Uniden's updater sees the same version and skips it.

## What's here

| Path | What it is |
|---|---|
| `docs/` | The firmware builder web page |
| `r3_mod.py` | The same patcher in Python, with more options |
| `src/` | C source for the added code, and the script that rebuilds both patchers |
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
