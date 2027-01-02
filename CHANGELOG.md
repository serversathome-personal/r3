# Changelog

Find the number your detector showed when you flashed it. Everything above it is new to you. To update, make a new file in the [firmware builder](https://serversathome-personal.github.io/r3/) and flash it the same way.

Version numbers that are missing here were test builds and were never published.

## v14: Dark at sunset, bright at sunrise

Shows as **975. 222. 935** · 2027-01-02

- With brightness on Auto, the screen changes at sunset and sunrise by itself. It uses your GPS position, so it is right all year, and the time zone and DST settings don't matter.
- Bright time and Dim time are gone from the menu. If you had set your own times, they no longer apply.
- Bright level and Dim level are now called Day brightness and Night brightness. Set Night brightness to Dark for a black screen that still lights up for alerts.
- Right side can show Voltage, so you can have the compass and the battery together, or None for a cleaner screen.
- Lockouts in the menu: how many are saved out of 500.
- The menu is in a better order, with related settings together and the erase pages near the end.
- Fixed: a piece of the alert screen stayed above and below the compass arrow after an alert.
- MRCD tone and Gatso tone now use the wheel, like the other tones.
- Fixed: with MRCD on, Priority did not show which of Ka and MRCD goes first. It now has Ka first, MRCD first and Signal.
- Fixed: the Right side page in the menu was unreadable with GPS off.

## v11: Your speed on the laser screen

Shows as **972. 222. 932** · 2026-12-30

- The laser screen shows how fast you were going at the moment of the hit. The number stays put after you brake.

## v10: New display and settings wheel

Shows as **971. 222. 931** · 2026-12-30

- Every screen is redrawn: large lettering, one color per signal type, and a smooth strength bar across the full width.
- Two signals at once: the screen splits, and a muted signal can no longer hide a real one.
- Settings are a sliding wheel. Menu goes to the next choice and Mute goes back.
- "past usual" and "too early": an amber note when a known door shows up where it never has before.
- "Drop mute?": after five silent passes, the detector offers to delete a lockout you saved by hand.
- Muted alerts are gray and say why: Auto, Saved, or the K block.
- The sound comes back within 5 seconds of leaving a lockout.

## v6: See what it is learning

Shows as **966. 222. 926** · 2026-12-29

- The alert screen shows learning progress, such as Seen 1/3.
- Learned lockouts say Auto Mem, so you can tell them from ones you saved.
- Auto Learn can be turned off. It keeps what it already learned.

## v5: Mute Range and Auto Learn settings

Shows as **965. 222. 925** · 2026-12-29

- Mute Range in the menu: 200, 400 or 600 m for every lockout.
- Auto Learn in the menu: 2, 3 or 5 days.
- Lockouts match a much narrower frequency, so a door at 24.124 no longer silences a police gun at 24.150.

## v4: First public version

Shows as **964. 222. 924** · 2026-12-27

- GPS lockouts cover 400 m instead of 200 m.
- Automatic lockouts after three days, and automatic unlearning.
- Six extra K blocks, K blk4 to K blk9.
- Delete All Auto: clears what was learned and keeps your own lockouts.
