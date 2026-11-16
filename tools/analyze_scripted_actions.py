"""Summarize marked native-action windows from a local GoTVR observer log."""
import argparse
import csv
import math
from dataclasses import dataclass, field
import sys


POSE, LAUNCH, STOP, MODE, PLAN, OUTCOME, MARK, HIT, HEALTH, TARGET_TOKEN, TARGET, CAMERA, OUTCOME_WRITE, SCENE_CANDIDATE = range(14)
PAIR_SNAPSHOT, PAIR_MEMBER, CONTACT_RESULT, CAMERA_WRITER = 14, 15, 16, 17
ACTIVITY_GATE = 18


@dataclass
class Window:
    start: int
    end: int
    expected: int
    dropped: int
    clipped: int
    events: dict = field(default_factory=dict)
    closed: bool = False
    invalid: bool = False
    labels: dict = field(default_factory=dict)

    @property
    def complete(self):
        if (not self.closed or self.invalid or self.dropped or self.clipped
                or self.start > self.end or len(self.events) != self.expected):
            return False
        ordered = sorted(self.events)
        return all(b == a + 1 and self.events[a][0] <= self.events[b][0]
                   for a, b in zip(ordered, ordered[1:]))


def read_windows(lines):
    current = None
    labels = {}
    for line in lines:
        _, _, payload = line.partition("] ")
        if not payload.startswith("SCRIPT_"):
            continue
        try:
            kind, *values = next(csv.reader([payload]))
            if kind == "SCRIPT_LABEL":
                mark, label = values
                if int(mark) in labels or not label.strip():
                    raise ValueError("duplicate or empty label")
                labels[int(mark)] = label.strip()
            elif kind == "SCRIPT_WINDOW":
                if current is not None:
                    yield current
                current = Window(*map(int, values))
                current.labels = dict(labels)
            elif current is not None and kind == "SCRIPT_EVENT":
                if len(values) != 15:
                    raise ValueError("partial event")
                seq, ms, frame, thread, event = map(int, values[:5])
                subject, obj, identity = (int(value, 16) for value in values[5:8])
                code = int(values[8])
                data = tuple(map(float, values[9:]))
                if seq in current.events or not current.start <= ms <= current.end:
                    raise ValueError("duplicate sequence or outside window")
                current.events[seq] = (ms, frame, thread, event, subject, obj, identity, code, data)
            elif current is not None and kind == "SCRIPT_END":
                current.closed = list(map(int, values)) == [current.end, current.expected]
                yield current
                current = None
        except (csv.Error, TypeError, ValueError):
            if current is not None:
                current.invalid = True
    if current is not None:
        yield current


def contact_results(window, coverage):
    for seq, event in sorted(window.events.items()):
        ms, _, _, kind, attacker, victim, result, after, data = event
        if kind != CONTACT_RESULT or not attacker or not victim or attacker == victim or not result:
            continue
        before, mask, *parts = data
        if (not all(value.is_integer() for value in data) or not -1 <= mask <= 0xFFFF
                or not all(0 <= value <= 0xFFFF for value in parts)):
            continue
        attack = sum(int(part) << (16 * i) for i, part in enumerate(parts))
        candidates = None if mask < 0 else [i for i in range(16) if int(mask) & (1 << i)]
        if coverage != "recorded" or not -1 <= before <= 15 or not -1 <= after <= 15:
            bound = "unobserved"
        elif after != 6:
            bound = "not stored at return"
        elif before == 6:
            bound = "already stored"
        else:
            bound = "stored transition"
        yield (seq, ms - window.start, f"{attacker:x}", f"{victim:x}", f"{result:x}", f"{attack:016x}",
               int(before), after, candidates, bound)


def camera_writer_evidence(window, events):
    latest = {}
    transitions = []
    matched = total = 0
    last_state = None
    for ms, frame, _, kind, subject, camera, identity, code, data in events:
        key = (frame, camera)
        if kind == CAMERA_WRITER and camera and identity:
            total += 1
            latest[key] = (subject, identity, code)
        elif kind == CAMERA and camera and all(map(math.isfinite, data)):
            writer = latest.get(key)
            if writer is None:
                continue
            matched += 1
            parent, caller, reset = writer
            state = (camera, parent, caller, reset)
            if state != last_state:
                transitions.append((ms - window.start, frame, f"{camera:x}",
                                    f"{parent:x}", f"{caller:x}", reset))
                last_state = state
    return total, matched, transitions


def summarize(window, labels=None):
    labels = {**window.labels, **(labels or {})}
    events = [window.events[key] for key in sorted(window.events)]
    marks = [event[6] for event in events if event[3] == MARK]
    plans = {}
    tokens = {}
    targets = {}
    outcomes = []
    stores = []
    unpaired_outcome = False
    launches = []
    open_actions = {}
    deaths = []
    pair_snapshots, pair_members = {}, {}
    for ms, frame, thread, kind, actor, obj, identity, code, data in events:
        key = (thread, identity)
        if kind == PLAN:
            plans[key] = (actor, obj)
        elif kind == TARGET_TOKEN and key in plans and plans[key][0] == actor:
            tokens[key] = obj
        elif kind == TARGET and tokens.get(key) == actor and actor and obj:
            targets.setdefault(key, set()).add(obj)
        elif kind == OUTCOME:
            if plans.get(key) == (actor, obj) and actor and obj:
                resolved = targets.get(key, set())
                outcomes.append((identity, code, tokens.get(key),
                                 next(iter(resolved)) if len(resolved) == 1 else None))
                if data[2] == 1 and all(map(math.isfinite, data[:2])):
                    stores.append((identity, code, int(data[0]), int(data[1])))
            else:
                unpaired_outcome = True
        elif kind == LAUNCH:
            index = len(launches)
            launches.append([f"{identity:016x}", ms - window.start, None])
            open_actions.setdefault((actor, obj, identity), []).append(index)
        elif kind == STOP:
            pending = open_actions.get((actor, obj, identity))
            if pending:
                item = launches[pending.pop()]
                duration = ms - window.start - item[1]
                if duration >= 0:
                    item[2] = duration
        elif kind == HEALTH and code == 1 and data[0] > 0.5 and data[1] <= 0.5:
            deaths.append(ms - window.start)
        elif kind == PAIR_SNAPSHOT and actor and 0 <= code <= 8:
            pair_snapshots[thread, frame, actor, identity] = (ms - window.start, code)
        elif kind == PAIR_MEMBER and data[0] in range(8):
            pair_members.setdefault((thread, frame, actor, identity), []).append((int(data[0]), code, obj))
    paired = sorted({int(event[8][4]) for event in events
                     if event[3] == POSE and math.isfinite(event[8][4]) and event[8][4] >= 0})
    coverage = "recorded" if window.complete and len(marks) == 1 else "inconclusive"
    bound = "unobserved"
    if coverage == "recorded" and outcomes:
        if any(row[1] == 6 for row in outcomes):
            bound = "present"
        elif not unpaired_outcome and all(0 <= row[1] <= 11 for row in outcomes):
            bound = "absent"
    camera_frames = sum(event[3] == CAMERA and all(map(math.isfinite, event[8])) for event in events)
    writes = [
        (ms - window.start, f"{(int(data[0]) << 16) | int(data[3]):x}", requested, int(data[1]), int(data[2]),
         f"{actor:x}", f"{victim:x}", f"{result:x}")
        for ms, _, _, kind, actor, victim, result, requested, data in events
        if kind == OUTCOME_WRITE and all(map(math.isfinite, data[:4]))
    ]
    scene_samples = [
        (ms - window.start, frame, f"{candidate:x}", int(data[0]))
        for ms, frame, _, kind, _, _, candidate, code, data in events
        if kind == SCENE_CANDIDATE and code == bool(candidate) and data[0] in (0, 1)
    ]
    scene_trace = [row for i, row in enumerate(scene_samples)
                   if i in (0, len(scene_samples) - 1) or row[3]]
    complete_pairs = 0
    pair_trace = []
    last_pair_state = None
    for key, (offset, count) in pair_snapshots.items():
        entries = sorted(pair_members.get(key, []))
        if [index for index, _, _ in entries] != list(range(count)):
            continue
        complete_pairs += 1
        _, frame, actor, _ = key
        state = (actor, entries)
        if state != last_pair_state:
            pair_trace.append((offset, frame, f"{actor:x}", [(code, f"{member:x}") for _, code, member in entries]))
            last_pair_state = state
    return (marks, [labels.get(mark, "") for mark in marks] if labels else [], outcomes,
            launches, paired, deaths, coverage, bound, camera_frames, writes, stores,
            len(scene_samples), scene_trace, complete_pairs, pair_trace, list(contact_results(window, coverage)),
            *camera_writer_evidence(window, events),
            [(ms - window.start, kind, f"{actor:x}", f"{obj:x}", f"{identity:016x}")
             for ms, _, _, kind, actor, obj, identity, _, _ in events
             if kind in (LAUNCH, STOP, PLAN)])


@dataclass(frozen=True)
class YawAlignment:
    start_ms: int
    origin_deg: float
    delta_deg: float
    duration_ms: float

    @classmethod
    def latch(cls, start_ms, origin, facing, entry_head):
        delta = math.remainder(facing - entry_head - origin, 360)
        angle = abs(delta)
        # Quintic progress peaks at 1.875 in speed and 10/sqrt(3) in acceleration.
        max_speed, max_acceleration = 90, 180
        duration = max(1.875 * angle / max_speed,
                       math.sqrt(10 * angle / (max_acceleration * math.sqrt(3))))
        return cls(start_ms, origin, delta, 1000 * duration)

    def at(self, tick_ms):
        if not self.duration_ms:
            return self.origin_deg
        progress = min(1, max(0, (tick_ms - self.start_ms) / self.duration_ms))
        blend = progress**3 * (10 + progress * (-15 + 6 * progress))
        return self.origin_deg + self.delta_deg * blend


def climb_shadow(window, annotations):
    """Preview a single marked occurrence using its captured game clock."""
    if not window.complete:
        return
    events = [window.events[key] for key in sorted(window.events)]
    marks = [(event[0], event[6]) for event in events if event[3] == MARK]
    if len(marks) != 1 or marks[0][1] not in annotations:
        return
    ms, mark = marks[0]
    start, end, origin, facing, entry_head = annotations[mark]
    if not window.start <= ms + start < ms + end <= window.end:
        return
    alignment = YawAlignment.latch(ms + start, origin, facing, entry_head)
    hero = None
    for tick, frame, _, event, actor, valid, _, code, data in events:
        offset = tick - ms
        if not start <= offset <= end:
            continue
        if event == HEALTH and code == 1 and (hero is None or hero == actor) and data[0] > 0.5 >= data[1]:
            yield "yaw_shadow_end", mark, frame, offset, "hero death"
            return
        if event != POSE:
            continue
        # Losing or replacing Jin ends this occurrence even if the old actor
        # returns within the same marked window. A new mark can latch again.
        if not actor or not valid or not math.isfinite(data[3]):
            yield "yaw_shadow_end", mark, frame, offset, "hero pose unavailable"
            return
        if hero is not None and hero != actor:
            yield "yaw_shadow_end", mark, frame, offset, "hero changed"
            return
        hero = actor
        yield "yaw_shadow", mark, frame, offset, data[3], alignment.at(tick)


def validate_session(windows, labels=None):
    """Evidence gate, not automatic assignment of an action ID to a mechanic."""
    issues, groups = [], {}
    for index, window in enumerate(windows, 1):
        marks = [e[6] for e in window.events.values() if e[3] == MARK]
        names = {**window.labels, **(labels or {})}
        label = names.get(marks[0], "") if len(marks) == 1 else ""
        if not window.complete or len(marks) != 1 or not label:
            issues.append(f"window {index}: incomplete, ambiguous or unlabeled")
            continue
        # Labels use category:detail, e.g. climb:left ledge repeat 1.
        category = label.split(":", 1)[0].strip().lower()
        groups.setdefault(category, []).append(window)
    for category in ("idle", "walk", "plain_attack", "climb", "block", "clash"):
        if len(groups.get(category, [])) < 3:
            issues.append(f"{category}: need three complete labeled repeats")
    for category in ("hit_dealt", "hit_received"):
        valid = False
        for window in groups.get(category, []):
            events = list(window.events.values())
            heroes = {e[4] for e in events if e[3] == POSE and e[4]}
            if len(heroes) != 1:
                continue
            hero = next(iter(heroes))
            for hit in events:
                if hit[3] != HIT or not hit[4] or not hit[5] or hit[4] == hit[5]:
                    continue
                if (category == "hit_dealt" and hit[4] != hero) or (category == "hit_received" and hit[5] != hero):
                    continue
                before, after = hit[8][:2]
                # A Health callback must corroborate damage on the SAME victim
                # during the hit call. An unrelated heal is not a positive control.
                if not (math.isfinite(before) and math.isfinite(after) and before > after):
                    continue
                if any(e[3] == HEALTH and e[4] == hit[5] and e[2] == hit[2]
                       and 0 <= hit[0] - e[0] <= 100 and e[8][0] > e[8][1]
                       and all(map(math.isfinite, e[8][:2])) for e in events):
                    valid = True
        if not valid:
            issues.append(f"{category}: missing attributed hit plus health-decrease positive control")
    for window in groups.get("clash", []):
        events = list(window.events.values())
        heroes = {e[4] for e in events if e[3] == POSE and e[4]}
        contacts = [e for e in events if e[3] == CONTACT_RESULT and e[4] and e[5] and e[4] != e[5]]
        paired = False
        for contact in contacts:
            participants = {contact[4], contact[5]}
            if len(heroes) != 1 or not heroes <= participants:
                continue
            # No guessing the opponent from whichever NPC happened to launch.
            launches = {e[4] for e in events if e[3] == LAUNCH}
            planners = {e[4] for e in events if e[3] == PLAN}
            if participants <= launches and participants <= planners:
                paired = True
        if not paired:
            issues.append("clash: missing both participants' launches/plans and attributed contact")
    return issues


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log")
    parser.add_argument("--timeline", action="store_true")
    parser.add_argument("--marks", help="optional CSV with mark,label columns")
    parser.add_argument("--validate-session", action="store_true", help="fail if labels, repeated controls or positive combat probes are missing")
    parser.add_argument("--yaw-shadow", help="optional CSV with mark,entry_ms,exit_ms,origin_deg,facing_deg,entry_head_deg columns")
    args = parser.parse_args()
    labels = {}
    if args.marks:
        with open(args.marks, newline="", encoding="utf-8-sig") as file:
            labels = {int(row["mark"]): row["label"] for row in csv.DictReader(file)}
    annotations = {}
    if args.yaw_shadow:
        with open(args.yaw_shadow, newline="", encoding="utf-8-sig") as file:
            for row in csv.DictReader(file):
                mark = int(row["mark"])
                angles = tuple(float(row[key]) for key in ("origin_deg", "facing_deg", "entry_head_deg"))
                if mark in annotations or not all(map(math.isfinite, angles)):
                    parser.error("yaw annotation must use a unique mark and finite angles")
                annotations[mark] = (int(row["entry_ms"]), int(row["exit_ms"]), *angles)
    out = csv.writer(sys.stdout)
    out.writerow(["marks", "owner labels", "plan/requested outcome/target token/resolved target",
                  "action/offset ms/duration ms", "paired counts", "death offset ms", "coverage",
                  "planner Bound requested", "camera samples",
                  "setter offset ms/caller RVA/request/before/after/attacker/victim/result",
                  "planner store plan/request/before/after", "skippable candidate samples",
                  "skippable candidate offset ms/frame/pointer/change", "complete pair snapshots",
                  "pair changes offset ms/frame/hero/key/member",
                  "contact sequence/offset ms/attacker/victim/result/attack/before/after/builder candidates/Bound evidence",
                  "camera writer calls", "matched camera observations",
                  "camera writer transitions offset ms/frame/camera/parent/caller RVA/reset",
                  "actor events offset ms/kind/actor/action or result/identity"])
    with open(args.log, encoding="utf-8", errors="replace") as log:
        windows = list(read_windows(log))
        for window in windows:
            out.writerow(summarize(window, labels))
            if annotations:
                out.writerows(climb_shadow(window, annotations))
            if args.timeline:
                for seq, event in sorted(window.events.items()):
                    ms, frame, thread, kind, subject, obj, identity, code, data = event
                    out.writerow([seq, ms, frame, thread, kind, f"{subject:x}",
                                  f"{obj:x}", f"{identity:x}", code, *data])
    if args.validate_session:
        issues = validate_session(windows, labels)
        for issue in issues:
            print("INCOMPLETE: " + issue, file=sys.stderr)
        if issues:
            raise SystemExit(2)
        print("Required recordings present; mechanic identification still requires visual/native review.", file=sys.stderr)


if __name__ == "__main__":
    main()
