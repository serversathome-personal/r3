#!/usr/bin/env python3
"""Write CHANGELOG.md and the "newest version" lines from docs/releases.js, and check that everything agrees.

    python3 src/release.py            update CHANGELOG.md, then check README, web page and hashes
    python3 src/release.py --notes 11 print the GitHub release notes for one version
"""
import json, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SITE = "https://serversathome-personal.github.io/r3/"
path = lambda *p: os.path.join(ROOT, *p)
read = lambda *p: open(path(*p), encoding="utf-8").read()

js = read("docs", "releases.js")
RELEASES = json.loads(js[js.index("= [") + 2:js.index("\n];") + 2])
bullets = lambda r: "\n".join("- " + n for n in r["new"])


def notes(v):
    r = next(r for r in RELEASES if r["v"] == v)
    if r is not RELEASES[0]:
        return "**Shows as %s.** First published %s. This is an older version; use the latest one.\n\n%s\n" % (r["shows"], r["date"], bullets(r))
    return ("**Shows as %s** on the detector.\n\n## What's new\n\n%s\n\n## How to update\n\n"
            "1. Make the new file in the [firmware builder](%s) from Uniden's own 1.66 file.\n"
            "2. Flash it with **Download Files**, the same way as before. Don't use **Start Update**, which puts stock back.\n\n"
            "Coming from an older version? The [changelog](https://github.com/serversathome-personal/r3/blob/main/CHANGELOG.md) lists everything since then. "
            "There is no firmware file attached, because almost all of one is Uniden's copyrighted code.\n") % (r["shows"], bullets(r), SITE)


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--notes":
        return print(notes(int(sys.argv[2])), end="")
    new = RELEASES[0]
    out = ["# Changelog\n\nFind the number your detector showed when you flashed it. Everything above it is new to you. "
           "To update, make a new file in the [firmware builder](%s) and flash it the same way.\n\nVersion numbers that are missing here were test builds and were never published.\n" % SITE]
    for r in RELEASES:
        out.append("\n## v%d: %s\n\nShows as **%s** · %s\n\n%s\n" % (r["v"], r["title"], r["shows"], r["date"], bullets(r)))
    open(path("CHANGELOG.md"), "w", encoding="utf-8").write("".join(out))
    result = re.search(r'RESULT = "(\w{64})"', read("docs", "patch.js")).group(1)
    ui, gps = re.search(r"uiVer = (\d+), gpsVer = (\d+)", read("docs", "patch.js")).groups()
    readme, bad = read("README.md"), []
    if new["shows"] != "%s. 222. %s" % (ui, gps): bad.append("docs/patch.js makes %s/%s" % (ui, gps))
    if result not in readme: bad.append("README.md has another hash")
    if [r["v"] for r in RELEASES] != sorted({r["v"] for r in RELEASES}, reverse=True): bad.append("versions are not newest first")
    for f in ("README.md", "docs/index.html"):
        for n in set(re.findall(r"9\d\d\. 222\. 9\d\d", read(*f.split("/")))) - {new["shows"]}: bad.append("%s still says %s" % (f, n))
        if "R3_v%d.bin" % new["v"] not in read(*f.split("/")): bad.append("%s names another file" % f)
    if bad: sys.exit("Fix before releasing:\n  " + "\n  ".join(bad))
    print("v%d (%s) is ready to release" % (new["v"], new["shows"]))


main()
