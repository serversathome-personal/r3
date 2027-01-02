# Guide for an LLM working on this repository

Point your assistant at this file. It holds what is needed to reproduce the build, check it, and extend it or port it to a newer R3 release. Addresses are for R3 v1.66 (UI 166, DSP 222, GPS 122) only.

## Rules

1. **Never commit or publish firmware.** `.bin` files are Uniden's copyrighted code. Ship patches and source.
2. **Assert before patching.** Check the stock SHA-256 and the original bytes at every site. Refuse on any mismatch.
3. **Do not claim a build is safe to flash because it emulates well.** The loader is not in the image and cannot be tested here.
4. Ask the owner for the serial number length first. 8 or 9 characters is original hardware. 10 characters runs a different, encrypted image and ignores these patches.
5. Tell the owner to rehearse with stock (Recovery Mode ticked), then flash full. For a port to a new release, or any build nobody has run on hardware, flash a `--radius-only` build first: it is the smallest change and leaves the UI chip alone.
6. Flag anything that could mute a real police radar.

## Reproduce the result

```
# firmware/ is git-ignored. Get 1.66 from https://www.uniden.info/download/index.cfm?s=R3
mkdir firmware && cp R3_v166.222.122_db261110.bin firmware/stock.bin
python3 r3_mod.py firmware/stock.bin firmware/full.bin
python3 r3_mod.py firmware/stock.bin firmware/radius.bin --radius-only --build 1
sha256sum firmware/*.bin          # compare with the table in README.md
```

To rebuild the added code from source (versions are pinned, so the output should be identical):

```
pip install -r src/requirements.txt
python3 src/build.py              # rewrites r3_mod.py and docs/payload.js; git diff should be empty
python3 bench/core/build.py       # rebuilds the emulator core
```

## The web builder

**Every public change of the firmware gets a new version.** Add it on top of `docs/releases.js`, run `python3 src/release.py` (it writes `CHANGELOG.md` and refuses if the README, web page or hash still belong to the old version), push, then publish a GitHub release tagged `v<number>` with the text from `python3 src/release.py --notes <number>`. Watchers are alerted by the release, not by the push. Never attach a firmware file.

`docs/` is served by GitHub Pages. `docs/patch.js` repeats `patch()` from `r3_mod.py` for the default full file only, and `docs/payload.js` is generated. If you change the added code, a hook, a default or a version number, change both patchers and update the hashes in `docs/patch.js` and `README.md`. The page refuses to hand over a file whose hash does not match, so a missed step shows up as "final check".

## Container format

- 24-byte header, little endian: UI length (low 24 bits of word 0), DSP length, GPS length.
- Then UI, DSP and GPS, each padded to `(len // 512 + 1) * 512` and followed by a 9-byte trailer: u16 `model << 10 | version`, then `DRSWMAI`, `DRSWDSP` or `DRSWSUB`. R3 is model 3. The GPS trailer has the same form.
- Then databases, then sections for new hardware (`N2UI`, `N3DS`, `N3GP`), which are encrypted and left alone.
- Encoding: in each group of 4 bytes the 2-bit pairs are transposed, then a key is subtracted. Keys: UI 182, DSP 184, GPS 183. See `decode` and `encode` in `r3_mod.py`.
- Each image carries its version word at `0x100`. **The updater skips any section whose version equals the detector's**, so modified sections need their own numbers. Here: UI `960 + build`, GPS `920 + build` (build 15 is the current one), radius-only GPS `910 + build`.
- No signature or hash check was found for original hardware.

## Hardware

- UI and GPS chips: Nuvoton Cortex-M0, about 128 KB flash, images linked at 0. The boot loader is separate and not in the image.
- **Cortex-M0 only.** No `CBZ`, `IT`, wide loads or hardware divide. Unaligned access faults. Compile with `-mcpu=cortex_m0`, and check the compiler emits no division or `memcpy` helpers.
- Initial SP: UI `0x20000e28`, GPS `0x20001000`. The added UI code keeps its variables just above that, `0x20000e80` to `0x20000edf` (listed at the top of `ui.c` and `screen.c`). The GPS code keeps its settings at `0x20000c00` and the day count at `0x20000c04`, and known spots at `0x20000c08` to `0x20000d27`, the unused end of the stack area. RAM is random at power-up, so the settings word carries a key.
- UI talks to the GPS chip on UART `0x40154000`, to the radar chip on `0x40150000`, and to USB on `0x40050000`. The screen is 160 × 32 on the external bus: commands at `0x60000000`, data at `0x60004000`.
- UI settings pages start at `0x1F000`. The page at `0x1F200` has a slot stock sets up but never uses (`0x2000013c`). The extra K blocks are saved there. The update flag is near `0x1FE00`: never touch it.
- GPS chip's external flash: lockouts `0x62000–0x67FFF`. Added: sightings ring `0x70000–0x73FFF`, do-not-learn ring `0x74000–0x75FFF`, habits ring `0x78000–0x7BFFF`.

## Useful RAM

| Chip | Address | Meaning |
|---|---|---|
| UI | `0x20000024` | Band bits: 4 X, 2 K, 1 Ka, 0x10 Ka POP, 8 laser, 0x40 MRCD |
| UI | `0x2000002c` | Alert frequency, MHz |
| UI | `0x20000029` | Alert active |
| UI | `0x200000aa` | Muted by lockout. Cleared and set again every pass, so latch it when sampling |
| UI | `0x20000514` | Muted by a K block |
| UI | `0x2000054b` | Mute Memory for Ka |
| UI | `0x200004fc`, `0x200000ee` | Current menu item, item being changed |
| UI | `0x200004b8` | Frequency of an incoming K hit |
| GPS | `0x20000624` | Ten active lockouts, 16 bytes each |
| GPS | `0x2000003c` | Number of stored lockouts |

Lockout frequencies are stored in units of **10 MHz**. Records use 10 of 16 bytes. Byte 10 = `0xA5` marks a learned one, and bytes 11 to 15 hold its misses.

## What is hooked

All hooks replace one `BL` target, except where noted.

| Chip | Site | Stock target | New function | Purpose |
|---|---|---|---|---|
| GPS | `0x3cfe 0x3e36 0x3e48 0x3b86 0x3a98 0x3af0 0x3b02` | compare and branch pairs | small stubs | Radius from the menu (fixed 400 m / 475 m in the radius-only build) |
| Both | `TIGHT_UI`, `TIGHT_GPS` in `r3_mod.py` | constants | constants | Narrower frequency match: alert match, the 5 second hold after a match, and unlock |
| GPS | `0x4d88` | `0x4cb8` | `add_hook` | Lock requests and sightings |
| GPS | `0x4da6` | `0x4d18` | `del_dispatch` | Unlock requests and private messages |
| GPS | `0x4b0c` | `0x3b36` | `release_hook` | Unlearning |
| GPS | `0x272e` | `0x1196` | `compact_hook` | Keep the learned tag when records are compacted |
| UI | `0x049e` | `0xa6c8` | `cycle` | Report signals after about a second |
| UI | `0xaae4` | `0xa65a` | `block_hook` | K block Mute |
| UI | `0xc9e0 0xca12 0xca44 0xca76 0xcaa8 0xcada 0xcb0c` | `0xc24c` | `accept_hook` | K block On and Weak; remembers every signal; an unmuted one always beats a muted one |
| UI | `0xab46 0xab56 0xab7a 0xab8a 0xabba 0xac46` | `0xa34c` | `hold_hook` | A mute ends 5 s after its lockout, even if the signal never pauses |
| UI | `0x9f48` | Menu pin read | `back_hook` | Mute steps a setting back |
| UI | `0x81da 0x8222 0x824e 0x880a 0x8836 0x9590 0x95ca` | `0x338e` | `pressed` | Mute also cuts spoken prompts short |
| UI | `0x4a04` | Mute pin read | `mute_hook` | Answers "Drop mute?" |
| GPS | `0x38ae` | empty list entry | `note_hook` | Carries note bits |
| UI | see `theme()` in the patcher | drawing calls | `screen.c` | The new display |
| UI | `0x804e`, `0x8096` | `0x7c9e` | `nav_hook` | Menu order: the `order[]` list in `ui.c`, with `shown()` repeating Uniden's rules for hiding pages. Page numbers are unchanged |
| UI | `0x7c90` | `0x742c` | `draw_hook` | Draw new items |
| UI | `0x9fc2` | item load (2 instructions) | `act_hook` | Change new items |
| UI | `0xa1fe` | `0x9a0a` | `del_hook` | Delete All Auto |
| GPS | `0x38a4`, `0x3800` | shifts | `list_hook`, `alt_hook` | Learned flag and day count in the status message |
| UI | `0x997c` | `0xb38e` | `reset_hook` | Factory reset clears the new blocks |

Menu items: 22 to 24 are K blk1 to 3, 74 is Delete All Auto, 75 to 80 are K blk4 to 9, 81 is Mute Range, 82 is Auto Learn.

## Settings word

One word, saved in the slot at `0x1F200` and copied to `0x20000e84`. Bits 20 to 31 hold the key `0x2A5`. Bits 0 to 11 are the six K blocks, 12 to 13 the mute range (0 = 400 m, 1 = 600, 2 = 200), 14 to 15 the learning days (0 = 3, 1 = 5, 2 = 2, 3 = off). Zero is always the default, so older saved words keep working.

The UI sends bits 12 to 15 to the GPS chip as an unlock with "frequency" `0x3040 | bits`, every 5 seconds while no alert is active, because the GPS chip forgets them at power-off.

## GPS chip to UI chip

The GPS chip sends a 39 byte status message once a second. The UI keeps it at `0x20000249`, starting from its third byte. It lists the ten active lockout frequencies in 7-bit halves, low halves at `+0x10` and high at `+0x1a`. This build uses bits stock ignores or never needs:

- Bit 5 of a high half: this lockout was learned. A one-byte patch at UI `0x5122` masks it out of the frequency.
- Bits 2 to 6 at `+0xc`, beside the altitude: days heard (3 bits), then a sequence number (2 bits) that changes with each new count, so an old count is never shown for a new alert.

- Bit 6 of the ten high halves: a 10-bit note. Bits 0-1 are 1 past usual, 2 too early, 3 drop mute?; bits 2-6 the amount (30 m steps); bits 7-9 a sequence number.

Sighting records are 16 bytes: position, frequency, first day, up to three more days as 5-bit offsets, and a marker. The packing means a new day only clears bits, which flash can do without an erase.

## The display

Uniden's screen logic still runs, but its pixel writers return at once (`OFF` in the patcher). `screen.c` paints the result: every pixel once, already blended. Uniden's fonts and pictures at `0x14268` to `0x1bb5c` are replaced by Barlow lettering (3 bits a pixel, `src/fonts/make_fonts.py`) and code.

**Lockout count.** `sun_c` in `gps.c` also sends the number of saved lockouts in bits 4 to 6 of that same byte 11, two bits a message from the top, bit 6 marking the first of five. `count_hook` at UI `0x50a4` puts it together; that code runs once per message. Byte 11 is now full, and bytes 3 to 7 are not free: Uniden uses the date for DST.

**Dimming by the sun.** `sun_up()` in `gps.c` works out from date, UTC time and position whether the sun is up, and `sun_hook` puts the answer in bits 2 and 3 (up, down) of byte 11 of the once-a-second status message, where stock uses only bits 0 and 1. `dim_hook` in `ui.c` stands in for Uniden's `0xd7dc` (hour, minute to brightness level) at `0xd94c` and `0x0574`. It only matters with brightness on Auto. `nav_hook` leaves out menu items 54, 55 and 57 (the door to the submenu and its two times); 56 and 58 are the two levels.

**Size.** The UI image must stay at 230 update blocks (117,759 bytes), the most a real R3 has taken. New code therefore goes into Uniden functions that can no longer run (`ROOMS` in `src/build.py`). The build compiles once, then places each function in the gap it fills best. Before adding a gap, check that nothing outside reads a constant or string inside it: `0xfa2c` to `0xfb30` looks unused but holds text.

**Settings wheel.** `wheels[]` and `offer()` know where each choice is stored. To step back, the value is set two places back and Uniden's own forward step runs.

**Habits.** For each lockout: a box (west, east, south, north, 8 m steps) of where its signal has been heard, how many passes heard it, and how many in a row did not. The box grows by at most 64 m a pass once it is known.

## Traps already found

- **A bar shorter than its two rounded ends made the painter loop for ever**, which froze the UI when two signals showed and one was weak. Normal random driving never hit it. `weak.js` now runs every strength. Test the extremes of anything that computes a width.
- An alert outlasts its signal by seconds. Reporting positions during that tail taught a second lockout down the road, so only signals heard in the last 1.2 s are reported.
- Counting pixels written outside the screen (`g_oob`) found an overrun no screenshot showed. It should stay at the 4,960 stock writes at power-on.

- **An earlier version routed unknown menu numbers to "Delete All Mute".** Keep the table's default entry stock, and test that pressing every new item leaves lockouts alone.
- The UI may be newer than the GPS chip if a flash stops half way. Private messages therefore use the *unlock* command (`0xA2`) with a frequency far out of band, which stock GPS code ignores. Using the *lock* command corrupted lockouts.
- The first radius patch read its distance from the wrong literal and muted everything. Test both sides of the radius.
- **Lockout matching has three places to change, not one.** After a match, stock keeps muting nearby frequencies until 5 seconds pass without one. Leaving that wide let a gun at 24.150 stay silent after a 24.124 lockout.
- K blocks "On" and "Weak" are done in the radar chip for Uniden's three blocks. The new ones are done in the UI before an alert starts.
- An alert stays on screen for several seconds after a signal ends. Wait for it to clear between tests.
- Bars on K: raw level under about `0x30` is 1 or 2 bars, `0x48` is 3, `0x50` is 4, `0x68` is 5.
- X band is off by default in stock. No X alert is not a bug.
- "Open file" with the same version says "No update needed". Recovery Mode forces a full rewrite.
- Uniden's "User Setting" page can rewrite the settings area. The key `0x2A5` in the top 12 bits makes the new blocks read as Off if that happens.

## Tests

They need Node.js, `firmware/stock.bin`, `firmware/radius.bin`, `firmware/full.bin` and `bench/core/r3cpu.wasm`. Screenshots need Python with Pillow and numpy. Each takes minutes.

```
node bench/tests/kblocks.js                              # every block, mode and edge; saving; page wrap
node bench/tests/regression.js learn manual              # learning, deleting, manual lockouts survive
node bench/tests/suite.js unlock unlearn ka power        # unlock sticks, unlearning, Ka setting, power cut
node bench/tests/settings.js                             # mute range, learning days, frequency match
node bench/tests/weak.js                                 # every bar length, one and two signals
node bench/tests/wheel.js [kmh|nogps]                    # every choice of every setting, both ways, against Uniden's text
node bench/tests/habits.js [dead] [odd] [dark]           # "Drop mute?", "past usual", "too early", mutes that end
node bench/tests/two.js; node bench/tests/twosoak.js 7   # two signals at once
node bench/tests/pictures.js                             # retakes the README pictures
node bench/tests/labels.js                               # Seen, Auto Mem and Mute Mem labels
node bench/tests/order.js                                # menu order against stock, in 18 combinations of settings
node bench/tests/pages.js [off]                          # every page with everything on, each in the right style
node bench/tests/right.js                                # right side choices, lockout count, compass arrow
node bench/tests/sun.js                                  # auto dim by the sun: whole days in four places, tunnels, no GPS
node bench/tests/laser.js                                # laser: the speed at the hit, with every kind of pulse Uniden knows
node bench/tests/latency.js                              # alert speed, stock against modified
node bench/tests/soak.js s3 33 25                        # random driving and buttons: build, seed, minutes
node bench/tests/drive.js stock s3                       # six days past one signal
```

`kblocks.js` reports one expected FAIL, on the X part of "X and Ka unaffected", because of the X default above.

Known good results: learned on day 3; stack low point the same as stock; no restarts or faults; the longest gap in feeding the GPS watchdog (about 1.0 s, after Mark) is also present in stock.

## Porting to a newer R3 release

1. Decode it and compare the UI and GPS images with 1.66.
2. Load both in Ghidra as ARM Cortex, little endian, base 0. Find each hook site by its surrounding code, not its address.
3. Re-check every address in the C sources, the menu tables, the free settings slot and the free external flash.
4. Update the hashes, original bytes, code addresses in `src/build.py` and version numbers.
5. Run all tests on stock first, so you know the harness still models the chips.
6. Have a second, independent reviewer try to prove the build can brick or corrupt a detector.

## Good next steps

- Choose K block ranges from the menu, or capture the last alert's frequency.
- Imperial units for Mute Range.
