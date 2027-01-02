# Uniden R3: a new display, auto lockouts and six more K blocks

Custom firmware for the **original-hardware Uniden R3**, built on Uniden's own v1.66 (UI 166, DSP 222, GPS 122). It redraws every screen, learns false alerts by itself, and tells you things the stock detector keeps quiet about. The radar chip's code is untouched, so detection range is exactly what Uniden shipped.

**Latest version: [v14](https://github.com/serversathome-personal/r3/releases/latest)**, which shows as 975. 222. 935. See [what changed in each version](CHANGELOG.md), or [get an alert when there is a new one](#get-told-about-new-versions).

![The settings wheel](docs/pics/settings-wheel.gif)

**Jump to:** [install it](#install-it) · [the new screens and how to use them](#the-new-screens) · [what else it does](#what-it-does) · [K block settings](#recommended-k-block-settings) · [limits](#limits-to-know-about)

> **Read this first.** This is unofficial and not made or approved by Uniden. A bad flash can brick a detector. **This version (975. 222. 935) has not been confirmed on a real R3 yet.** The one before it (v11) runs on **one** R3. The newest features have only been tested in an emulator. Radar detectors are illegal in some places, including in vehicles in Virginia and Washington, DC. Check your local law.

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
3. Save `R3_v14.bin`.

The builder accepts only that exact Uniden file, and it checks the finished file against the tested version before you can save it.

There is no ready-made firmware here because almost all of it is Uniden's copyrighted code. The builder adds our changes to your own copy.

### 2. Flash it

1. Unplug the detector's power cord. Use only the USB cable, and never disconnect it during an update.
2. **Rehearse with stock.** Open the R Series Tool, click **Start Update**, tick **Recovery Mode**, and update. If this fails, stop.
3. Click **Download Files**, open `R3_v14.bin`, and click **Start Download**. The version should read **975. 222. 935**. Restart the detector several times and wait for "GPS Connected".

### 3. Set your K blocks

Press Menu, use Vol + or Vol − to reach K blk4 to K blk9, and press Menu to change each one (Mute steps back). See the [recommended settings](#recommended-k-block-settings).

### Get told about new versions

The detector can't check for updates itself. To get an alert from GitHub (you need a free account):

1. On a computer, open [this repository](https://github.com/serversathome-personal/r3) and click the arrow beside **Watch**, at the top.
2. Choose **Custom**, tick **Releases**, and click **Apply**.

No account? Add the [release feed](https://github.com/serversathome-personal/r3/releases.atom) to a feed reader, or open the [firmware builder](https://serversathome-personal.github.io/r3/#update) now and then and pick the version you have. It lists what you're missing.

**To update,** make a new file in the builder and flash it with **Download Files**, the same way as the first time.

### Going back to stock

Open Uniden's 1.66 file in **Download Files** and flash it the same way. **Start Update** also puts stock back, so don't use it if you want to keep the mod.

## The new screens

Every picture here was taken from the firmware running in the emulator.

### Alerts

The band name and the strength bar share one color per signal type. The bar moves smoothly and fills the width of the screen at full strength.

| Screen | What it means |
|---|---|
| ![Ka alert](docs/pics/ka.png) | **Ka, red.** Band, exact frequency, strength. |
| ![K alert](docs/pics/k.png) | **K, amber.** X is green, MRCD is light blue, and Ka POP is pink. |
| ![Seen before](docs/pics/seen.png) | **seen 1/3:** heard here on 1 of the 3 days it takes to become an automatic lockout. |
| ![Laser](docs/pics/laser.png) | **Laser, blue, with your speed when it hit.** The number is frozen at the first moment of the hit, so it still shows that speed after you brake. It needs a GPS fix; without one it just says Laser. No bar, because laser has no strength to show. |

**A muted alert is gray, and the corner says why:**

| Screen | What it means |
|---|---|
| ![Learned lockout](docs/pics/auto.png) | **Auto:** a lockout the detector learned by itself. |
| ![Saved lockout](docs/pics/saved.png) | **Saved:** a lockout you saved by hand. |
| ![K block](docs/pics/kblock.png) | **K blk8:** one of your K blocks is set to Mute. |

### Two signals at once

| Screen | What it means |
|---|---|
| ![Ka and a muted K](docs/pics/two.png) | A real Ka on top, a muted K below in gray. Each has its own bar. |
| ![Two K signals](docs/pics/two-loud.png) | Two K signals, neither muted. |

There is nothing to press. When a second signal is heard, the screen splits by itself. A signal that is not muted always goes on top and always makes the sound. On stock, a strong *muted* K could hide a weaker real one without a word.

### "past usual" and "too early"

| Screen | What it means |
|---|---|
| ![Past usual](docs/pics/odd-past.png) | A known door is still being heard, and you are farther along than it has ever reached. |
| ![Too early](docs/pics/odd-early.png) | The same frequency started before the door usually does. |

**What it does:** for every lockout, the detector remembers the stretch of road where that signal is normally heard. If the signal shows up more than about 200 feet outside it, the corner turns amber and says how far outside.

**How to use it:** look up. A door opener does not move, so a signal that outlasts its door may be something else. The note never mutes or unmutes anything.

**Good to know:** it needs three passes that heard the signal before it has an opinion. It cannot tell if something new sits *inside* the usual stretch. A new route past the same door can set it off once or twice.

### "Drop mute?"

| Screen | What it means |
|---|---|
| ![Drop mute?](docs/pics/ask.png) | A lockout you saved by hand has been silent five passes in a row. The bar is the time left to answer. |
| ![Mute dropped](docs/pics/dropped.png) | You pressed Mute, and that lockout is gone. |

**What it does:** shops close and doors get replaced, but a lockout saved by hand stays forever and would mute whatever comes next on that frequency. After the fifth silent pass, the detector lights up, beeps once and asks as you leave the spot.

**How to use it:** press **Mute** within 5 seconds to delete that one lockout. Do nothing to keep it. It does not ask again unless the signal comes back and then goes silent for five more passes.

**Good to know:** a pass counts only if you drove within 120 m of the saved spot and the detector has heard some other signal since it was switched on. A shop that is closed when you pass looks silent too, so keep the mute if you know it is still open. Lockouts the detector *learned* are removed on their own and never ask.

### The settings wheel

| Screen | What it means |
|---|---|
| ![Speed camera distance](docs/pics/set-cam.png) | The current choice is large, in your color. The next and previous ones sit beside it. |
| ![Color](docs/pics/set-color.png) | Color names are drawn in their own color. |
| ![K block](docs/pics/set-kblk.png) | K blocks show their frequency range on top. |
| ![K sensitivity](docs/pics/set-sens.png) | With **Mode** on Advanced, X, K and Ka each get their own sensitivity, from 100% to 30%. |
| ![Switch](docs/pics/set-switch.png) | Plain on/off settings are a switch. |

| Button | In the menu |
|---|---|
| **Vol +** / **Vol −** | Next / previous setting |
| **Menu** | Next choice |
| **Mute** | Previous choice (new) |
| Hold **Menu** | Save and leave |

Two settings have clearer names: **Left side** is Uniden's "Display", and **Right side** is its "Mode, Time or Scan Display".

### How many lockouts you have

**Lockouts**, right after Auto Learn in the menu, shows how many are saved out of the 500 the detector can hold, learned and hand-saved together. Learning pauses at 480. It needs GPS on, and shows -- until there has been a fix since power-on.

![Lockouts](docs/pics/set-lockouts.png)

### The menu, in a better order

Uniden's menu jumps between subjects. Here related settings sit together, in this order:

| Group | Settings |
|---|---|
| Mode | Mode, then X, K and Ka sensitivity in Advanced |
| What it listens for | X band, K band, K width, Ka band, Ka width, Laser, K POP, Ka POP, MRCD, Gatso |
| False alarms | K filter, Ka filter, TSF, K blk1 to K blk9 |
| How it alerts | Priority, All threat, Voice, Ka freq voice, the tones |
| Quieter | Auto mute, Auto mute vol, Quiet ride |
| Lockouts | Mute mem, Mute range, Auto learn, Lockouts |
| Screen | Color, Left side, Right side, Speed unit, Dark mode, Day and Night brightness, Backlight |
| GPS and cameras | GPS, Speed camera, Speed cam, Redlight cam, RLC Q-Ride, Speed limit, GMT offset, DST |
| Power | BAT warning, BAT saver, Self test |
| Erase | Delete all auto, Delete all mute, Delete all user, Factory reset |
| Info | Ver, DB ver, Exit |

Nothing was removed, and every setting does what it did before. Uniden had two pages both called "K band"; the Wide/Narrow one is now **K width**, and the same for **Ka width**. Vol &minus; from Mode goes straight to Exit.

### Dark at night, by the sun

With brightness on **Auto**, the screen changes at sunrise and sunset by itself, all year and wherever you drive. It works out the sun from your GPS position, so the time zone and DST settings don't matter. Uniden's Bright time and Dim time are gone from the menu, because nothing needs setting.

- **Auto** is how the detector ships. To get back to it, hold **Mute** with no alert showing until the brightness changes, and repeat until it says **Auto**.
- **Day brightness** and **Night brightness** are in the menu right after Dark mode, and only while brightness is on Auto. They are Uniden's "Bright level" and "Dim level".
- For a black screen at night, set **Night brightness** to **Dark**. Alerts still light it up. **Off** stays black even during an alert.

![Night brightness set to Dark](docs/pics/set-night.png)

It switches within about 3 minutes of the real sunrise and sunset (5 in Alaska). At night the screen stays bright after power-on until GPS has a fix.

### The clock: leave DST on all year

Set **GMT offset** to your standard (winter) time and turn **DST** on once: -5 for Eastern, -6 Central, -7 Mountain, -8 Pacific. Then leave both alone.

With DST on, Uniden's own code checks the date and adds the hour only from the second Sunday in March to the first Sunday in November. Turned off, the clock stays on standard time and runs an hour slow all summer. If your area doesn't change its clocks, like most of Arizona, leave DST off. The dates are the US ones, so they won't match other countries.

These two settings only change the clock on the screen. Alerts, lockouts and the sunrise and sunset brightness don't use them. This is how stock firmware works too; it was checked by running dates through the year in the emulator.

### Driving

| Screen | Settings |
|---|---|
| ![Speed and mode](docs/pics/drive-speed.png) | Left side: Speed. Right side: Mode |
| ![Speed, compass and time](docs/pics/drive-time.png) | Left side: Spd+Comp. Right side: Time |
| ![Compass](docs/pics/drive-compass.png) | Left side: Compass. Right side: Mode |
| ![Compass and voltage](docs/pics/drive-comp-volt.png) | Left side: Compass. Right side: Voltage, so you can see both |
| ![Voltage](docs/pics/drive-voltage.png) | Left side: Voltage. Right side: Time |
| ![Altitude](docs/pics/drive-altitude.png) | Left side: Altitude. Right side: Mode |
| ![Scan](docs/pics/drive-scan.png) | Left side: Speed. Right side: Scan, a light gliding along the bottom while it works |
| ![Camera](docs/pics/camera.png) | A speed or red light camera ahead. The bar fills as you get closer |

**None** for the right side leaves it empty and centers the left one.

**Color** in the menu recolors all of these. Alert colors stay fixed so a color always means the same band. If you keep the display dark, alerts still light it up as before.

## What it does

### 1. Wider GPS lockouts, set in the menu
Saved mutes ("Mute Memory") now cover about **400 m** instead of 200 m. This includes mutes you saved before flashing. A new menu item, **Mute Range**, changes it for every lockout at once:

| Mute Range | Mute starts within | Mute ends past |
|---|---|---|
| 200m | 200 m, as stock | 250 m |
| 400m (default) | 400 m | 475 m |
| 600m | 600 m | 675 m |

The gap between the two distances stops a mute from flickering on and off when you are right at the edge.

### A mute ends where its circle ends
On stock, a muted signal that never pauses stays muted long after you leave the lockout, because its 5-second timer keeps restarting. Here the sound is back within 5 seconds of leaving the circle.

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
- While it is learning, the corner of the alert screen shows its progress, such as **seen 1/3**.
- A lockout it learned shows **Auto**. One you saved by hand shows **Saved** (Uniden's "Mute Mem").
- **Ka is learned only if Mute Memory for Ka is turned on** in the menu. It is off by default.
- MRCD/MRCT, laser, and anything muted by a K block are never learned.
- Learning pauses at 480 saved lockouts so it cannot push out the ones you saved by hand (the detector holds 500).

### 3. Automatic unlearning
Pass within 120 m of a *learned* lockout on two different days without hearing the signal, and the lockout is removed. Lockouts you saved by hand are never removed without asking (see ["Drop mute?"](#drop-mute)).

### 4. Unlocking sticks
Unlock a spot by hand (press Mute twice during a muted alert) and that frequency is not relearned within 800 m, until you use Delete All Auto or make about 85 more unlocks.

### 5. "Delete All Auto?"
A new menu item, just before "Delete All Mute?" near the end of the menu. It clears everything the detector learned by itself and keeps your manual lockouts.

### 6. Six extra K blocks
K blk4 to K blk9 come right after Uniden's K blk3 in the menu. Each has its own setting:

| Setting | Effect |
|---|---|
| Off | Normal alerts (the default for all six) |
| On | Signals in the range are dropped |
| Weak | Dropped below 4 bars, normal alert at 4 or 5 |
| Mute | Shown on screen, silent |

**Weak or On?** A K block works everywhere you drive, unlike a lockout, which only works at one spot. **On** hides the whole range at any strength, so a police gun that has drifted into it never shows at all. **Weak** still alerts at 4 or 5 bars, but a car sensor right beside you can reach that too. On is a reasonable choice for the ranges furthest from 24.125 and 24.150, marked in the [table below](#recommended-k-block-settings), or if police near you rarely use K band. **Mute** is a middle option: you see the alert but don't hear it.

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

**None of the added blocks covers 24.125 or 24.150 GHz**, where K-band police guns are centred. Guns are allowed to drift well away from centre, so no K block is completely free of police risk. The car makes come from owner reports online, not measurements, and one make can use several frequencies. Trust what your own detector shows.

## Limits to know about

- It cannot tell a door opener from a police radar that sits in the same place on almost the same frequency for three days. If a known speed trap goes quiet, unlock it.
- A wider lockout also mutes a real radar within about 10 MHz (20 on Ka) over a larger area.
- A door opener that drifts more than that alerts again. Save it once more, or let the detector learn it.
- Auto lockouts, "past usual" and "Drop mute?" need a GPS fix.
- The "past usual" and "Drop mute?" notes are hints from past drives. No note does not mean no police.
- One source can show up as two signals. How the real radar chip reports two at once could not be tested here.

## How it was tested

- In an emulator that runs the real main-chip and GPS-chip programs together: every block in every mode, learning, unlearning, unlocking, power cuts, menu order, factory reset, alert speed against stock, two signals at every strength, every choice of every setting in both directions against Uniden's own text, and random driving with button presses.
- Through the update tool's own decompiled file checks.
- On one real R3: v11 flashes, starts and works. The current version has not been on one yet, and the features that need the right moment on the road (two signals at once, "past usual", "Drop mute?", mutes ending at the circle, your speed on the laser screen, dimming by the sun, and automatic learning, which takes days of driving) have only been tested in the emulator so far.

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
python3 r3_mod.py R3_v166.222.122_db261110.bin R3_v14.bin
```

| File | SHA-256 | Shows as |
|---|---|---|
| Uniden's 1.66 | `d356b93a2a86511a2c4baff4fcd1472311764088fa6a0de9e492d2328a5153c3` | 166. 222. 122 |
| Full | `bb828985dcd459d398e5b1046e8a81ce4a2e4fac76d555182a3b640d3811254a` | 975. 222. 935 |

Options: `--no-ka`, `--kblock 5=24.158-24.165` to change a range. Add `--build 16` (then 17, and so on, up to 39) each time you change options, or Uniden's updater sees the same version and skips it.

## What's here

| Path | What it is |
|---|---|
| `CHANGELOG.md` | What changed in each version |
| `docs/` | The firmware builder web page |
| `r3_mod.py` | The same patcher in Python, with more options |
| `src/` | C source for the added code, and the script that rebuilds both patchers |
| `bench/` | Browser bench, emulator core and tests |
| `LLM_GUIDE.md` | Everything an AI assistant needs to reproduce or extend this |

## Tools and projects used

- [Uniden R Series Tool and R3 firmware](https://www.uniden.info/download/index.cfm?s=R3)
- [Ashwin-Iyer1/Uniden-Firmware-Decompilation-Tool](https://github.com/Ashwin-Iyer1/Uniden-Firmware-Decompilation-Tool) and [RadarDetectors/uniden-firmware-tool](https://github.com/RadarDetectors/uniden-firmware-tool): earlier work on the firmware format
- [shimbimmy/uniden-r7-jet-firmware](https://github.com/shimbimmy/uniden-r7-jet-firmware): the idea for the browser bench, and part of its processor core (MIT, see `THIRD_PARTY_NOTICES.md`)
- [Barlow](https://github.com/jpt/barlow) by Jeremy Tribby: the lettering (SIL Open Font License)
- [Ghidra](https://github.com/NationalSecurityAgency/ghidra), [Capstone](https://www.capstone-engine.org/), [Unicorn Engine](https://www.unicorn-engine.org/): reading and emulating the code
- [Zig](https://ziglang.org/) (as a C compiler) and [pyelftools](https://github.com/eliben/pyelftools): building it
- [Node.js](https://nodejs.org/): running the tests
- [Claude](https://claude.ai/): wrote the code, the tests and these documents

## License

[MIT](LICENSE) for the code and documents in this repository. It does not cover Uniden's firmware, which is not included here. Part of the emulator core comes from another MIT project, and the lettering is Barlow under the SIL Open Font License. Both are credited in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
