"""Recover first-query-to-impact durations from existing combat logs."""
import argparse
import bisect
import glob
import hashlib
import json
import re
import statistics
import zipfile
from collections import defaultdict
from pathlib import Path

ASK = re.compile(rb"^\[(\d+)\] GTR CONTACT: enemy (\w+) attack (\w{16}) on Jin \((\w+)")
IMPACT = re.compile(rb"^\[(\d+)\] PARRY IMPACT: the game answered (\w+)'s attack (\d+) ms")
EDGE = re.compile(rb"^\[(\d+)\] JIN MODE (\d+) -> 16\b")
FX = re.compile(rb"^\[(\d+)\] BLOCK FX \(VR\): THE GAME ITSELF made ")


def nearby(times, low, high):
    return times[bisect.bisect_left(times, low):bisect.bisect_right(times, high)]


def samples(contents):
    asks, impacts, edges, effects = [], [], [], []
    for line in contents.splitlines():
        if m := ASK.match(line):
            asks.append((int(m[1]), m[2].lower(), m[3].lower(), m[4].decode()))
        elif m := IMPACT.match(line):
            impacts.append((int(m[1]), m[2].lower(), int(m[3])))
        elif (m := EDGE.match(line)) and m[2] != b"16":
            edges.append(int(m[1]))
        elif m := FX.match(line):
            effects.append(int(m[1]))
    asks.sort()
    stamps = [row[0] for row in asks]
    edges = sorted(set(edges))
    effects.sort()
    for tick, actor, old_elapsed in impacts:
        # This log line is printed from a later game tick. Use the actual mode
        # edge, and corroborate contact with an engine-authored impact effect.
        matches = nearby(edges, tick-100, tick)
        if len(matches) != 1:
            continue
        edge = matches[0]
        if not nearby(effects, edge-150, edge+175):
            continue
        stop = bisect.bisect_right(stamps, edge)
        window = asks[bisect.bisect_left(stamps, edge-150):bisect.bisect_right(stamps, edge+50)]
        identities = {(who, key) for _, who, key, _ in window}
        if len(identities) != 1 or not stop:
            continue
        who, key = identities.pop()
        if who != actor:
            continue
        # Walk back through the *same* continuous stream, including queries
        # before a late wind-up notification. Never pick a nearby attack ID.
        previous = edge
        prior_edges = nearby(edges, edge-4200, edge-1)
        boundary = prior_edges[-1] if prior_edges else -1
        first = None
        for j in range(stop-1, -1, -1):
            t, other, attack, kind = asks[j]
            if t <= boundary or previous-t > 175 or other != who or attack != key:
                break
            first, previous = t, t
        if first is None or first > edge-old_elapsed+65:
            continue
        elapsed = edge-first
        if 250 <= elapsed <= 4000:
            yield key.decode(), elapsed, window[0][3], edge, who.decode()


def logs(paths):
    for path in paths:
        if path.suffix.lower() == ".zip":
            with zipfile.ZipFile(path) as archive:
                for entry in archive.infolist():
                    name = entry.filename.replace("\\", "/").split("/")[-1].lower()
                    if name.startswith("gotvr") and name.endswith(".log"):
                        yield archive.read(entry)
        else:
            yield path.read_bytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("patterns", nargs="+")
    args = parser.parse_args()
    paths = sorted({Path(p) for pattern in args.patterns for p in glob.iglob(pattern, recursive=True)})
    seen_files, seen_events, groups = set(), set(), defaultdict(list)
    for data in logs(paths):
        digest = hashlib.sha256(data).digest()
        if digest in seen_files:
            continue
        seen_files.add(digest)
        for key, length, kind, tick, actor in samples(data):
            event = (key, tick, actor)
            if event not in seen_events:
                groups[key].append((length, kind))
                seen_events.add(event)
    stats = {}
    for key, values in sorted(groups.items()):
        lengths = [x[0] for x in values]
        stats[key] = dict(n=len(values), median=int(statistics.median(lengths)), min=min(lengths),
                          max=max(lengths), kind=values[0][1])
    args.output.write_text(json.dumps(stats, indent=2) + "\n", encoding="utf-8")
    print(f"{len(seen_files)} distinct logs, {len(seen_events)} attributable impacts, {len(stats)} attack types")


if __name__ == "__main__":
    main()
