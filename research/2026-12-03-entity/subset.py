#! /usr/bin/env python3
"""subset.py -- the part of oracle.py's table that make check runs.

    python3 -I subset.py DB_DIR < full.txt > tests/entity/expected.txt

The first four reads and four writes of a dp whose rules go beyond a
plain map (a condition, a redirect, a mirror, an availability, a
constraint, a mask, a target range, an inversion, a list of raw values,
a decoded type, a scale or step that is not an integer), and the first
read and write of every other dp: every model stays in the test.  The whole
table runs with make check-entity-full.  Which dps are which is
read from db/ (seatuya-device(5)), one file per model.
"""

import os
import re
import sys

RICH = re.compile(r"\b(condition|redirect|mirror|available|constraint|mask|target-range"
                  r"|invert)\b|raw \[|^\t\tdp \d+ (base64|hex|utf16b64|bitfield) "
                  r"|\b(scale|step) -?\d*\.\d")


def rich_dps(path):
    """{(entity index, dp name)} of the dps with rich rules"""
    out = set()
    ei = -1
    cur = None
    with open(path, encoding="utf-8") as f:
        for line in f:
            if line.startswith("\tentity "):
                ei += 1
                cur = None
            m = re.match(r"^\t\tdp \d+ \S+ (\S+)", line)
            if m:
                cur = m.group(1).strip('"')
            if cur is not None and RICH.search(line):
                out.add((ei, cur))
    return out


def main():
    db = sys.argv[1]
    cache = {}
    kept = {}
    w = sys.stdout.write
    w("# tuya-local's answers (research/2026-12-03-entity/oracle.py), the part that\n"
      "# make check runs (research/2026-12-03-entity/subset.py).  Generated: do not edit.\n")
    for line in sys.stdin:
        if line.startswith("#"):
            w(line)
            continue
        f = line.split("\t")
        stem, ei, name = f[1], int(f[2]), f[3]
        if stem not in cache:
            cache = {stem: rich_dps(os.path.join(db, stem + ".device"))}
        cap = 4 if (ei, name) in cache[stem] else 1
        key = (stem, ei, name, f[0])
        kept[key] = kept.get(key, 0) + 1
        if kept[key] <= cap:
            w(line)


if __name__ == "__main__":
    main()
