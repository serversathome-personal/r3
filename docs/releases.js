/* Every public version, newest first. This one list feeds the web page, CHANGELOG.md and the GitHub release notes.
   Add the new version on top, then run: python3 src/release.py */
const RELEASES = [
  {"v": 13, "shows": "974. 222. 934", "date": "2027-01-01", "title": "Dark at sunset, bright at sunrise",
   "new": ["With brightness on Auto, the screen changes at sunset and sunrise by itself. It uses your GPS position, so it is right all year, and the time zone and DST settings don't matter.",
           "Bright time and Dim time are gone from the menu. If you had set your own times, they no longer apply.",
           "Bright level and Dim level are now called Day brightness and Night brightness. Set Night brightness to Dark for a black screen that still lights up for alerts."]},
  {"v": 11, "shows": "972. 222. 932", "date": "2026-12-30", "title": "Your speed on the laser screen",
   "new": ["The laser screen shows how fast you were going at the moment of the hit. The number stays put after you brake."]},
  {"v": 10, "shows": "971. 222. 931", "date": "2026-12-30", "title": "New display and settings wheel",
   "new": ["Every screen is redrawn: large lettering, one color per signal type, and a smooth strength bar across the full width.",
           "Two signals at once: the screen splits, and a muted signal can no longer hide a real one.",
           "Settings are a sliding wheel. Menu goes to the next choice and Mute goes back.",
           "\"past usual\" and \"too early\": an amber note when a known door shows up where it never has before.",
           "\"Drop mute?\": after five silent passes, the detector offers to delete a lockout you saved by hand.",
           "Muted alerts are gray and say why: Auto, Saved, or the K block.",
           "The sound comes back within 5 seconds of leaving a lockout."]},
  {"v": 6, "shows": "966. 222. 926", "date": "2026-12-29", "title": "See what it is learning",
   "new": ["The alert screen shows learning progress, such as Seen 1/3.",
           "Learned lockouts say Auto Mem, so you can tell them from ones you saved.",
           "Auto Learn can be turned off. It keeps what it already learned."]},
  {"v": 5, "shows": "965. 222. 925", "date": "2026-12-29", "title": "Mute Range and Auto Learn settings",
   "new": ["Mute Range in the menu: 200, 400 or 600 m for every lockout.",
           "Auto Learn in the menu: 2, 3 or 5 days.",
           "Lockouts match a much narrower frequency, so a door at 24.124 no longer silences a police gun at 24.150."]},
  {"v": 4, "shows": "964. 222. 924", "date": "2026-12-27", "title": "First public version",
   "new": ["GPS lockouts cover 400 m instead of 200 m.",
           "Automatic lockouts after three days, and automatic unlearning.",
           "Six extra K blocks, K blk4 to K blk9.",
           "Delete All Auto: clears what was learned and keeps your own lockouts."]}
];
if (typeof module !== "undefined") module.exports = RELEASES;
