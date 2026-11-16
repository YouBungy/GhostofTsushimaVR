"""Compare rendered body residuals by tracking time and by equal frame steps."""
import argparse
from dataclasses import dataclass
import json
import math
import re


JOINTS = ("root", "pelvis", "neck", "shoulderL", "shoulderR", "wristL", "wristR")
# `root` is the native scene-node origin, not a skeleton joint. Its before/after
# correction is necessarily zero and cannot clear body-under-head jitter.
TORSO = ("pelvis", "neck", "shoulderL", "shoulderR")
CHORDS = (("root", "pelvis"), ("pelvis", "neck"), ("neck", "shoulderL"),
          ("neck", "shoulderR"), ("shoulderL", "wristL"), ("shoulderR", "wristR"))
FIELDS = re.compile(r"(\w+)=([^\s]+)")
METRICS = ("tracking_cm", "equal_frame_cm", "chord_equal_frame_cm", "render_clock_cm",
           "correction_equal_frame_cm", "wrist_target_error_cm", "camera_equal_frame_cm",
           "sword_range_equal_frame_cm")
METRICS += ("torso_equal_frame_cm", "torso_correction_equal_frame_cm", "native_torso_equal_frame_cm")


@dataclass
class Stages:
    native: dict
    wrists: dict
    cameras: dict
    units_per_m: float
    sword_joint: int
    sword_written: int
    sword: tuple | None


@dataclass
class Pose:
    frame: int
    view: int
    hand: int
    epoch: int | None
    points: dict
    job_qpc: int = 0
    camera_qpc: int = 0
    qpc_hz: int = 0
    stages: Stages | None = None

    @property
    def key(self):
        return self.frame, self.view, self.hand


def point(fields, name):
    value = tuple(map(float, fields.get(name, "").split(","))) if name in fields else ()
    return value if len(value) == 3 and all(map(math.isfinite, value)) else None


def points(fields, names, mask):
    result = {}
    for index, name in enumerate(names):
        if mask & (1 << index) and (value := point(fields, name)) is not None:
            result[name] = value
    return result


def read_capture(lines):
    poses, actions, stages = [], {}, {}
    for line in lines:
        _, _, payload = line.partition("] ")
        if not payload.startswith(("BODYTICK ", "HEIGHTTICK ", "BODYPOSE ")):
            continue
        fields = dict(FIELDS.findall(payload))
        try:
            key = tuple(int(fields[name]) for name in ("frame", "view_time", "hand_time"))
            if payload.startswith("HEIGHTTICK "):
                actions[key] = int(fields["last_action"], 16)
                continue
            epoch = int(fields["epoch"]) if "epoch" in fields else None
            if payload.startswith("BODYPOSE "):
                if epoch is None:
                    continue
                stages[key, epoch] = Stages(
                    points(fields, JOINTS, int(fields["pre_mask"], 16)),
                    points(fields, ("targetL", "targetR"), int(fields["wrist_mask"], 16)),
                    points(fields, ("native_cam", "drawn_cam"), 3),
                    float(fields["units_per_m"]), int(fields["sword_joint"]), int(fields["sword_written"]),
                    point(fields, "sword_pos"))
                continue
            clocks = [int(fields.get(name, 0)) for name in ("job_qpc", "camera_qpc", "qpc_hz")]
            poses.append(Pose(*key, epoch, points(fields, JOINTS, int(fields["mask"], 16)), *clocks))
        except (ValueError, KeyError):
            continue
    for pose in poses:
        pose.stages = stages.get((pose.key, pose.epoch))
    return poses, actions


def error(values, ratio):
    a, b, c = values
    return math.dist(c, tuple(y + ratio * (y - x) for x, y in zip(a, b)))


def torso_metrics(triple):
    """Separate shared torso movement from wrists and the unchanged node root."""
    if not all(all(j in p.points for j in TORSO) for p in triple):
        return {}, {}, {}
    centers = [tuple(sum(p.points[j][axis] for j in TORSO) / len(TORSO)
                     for axis in range(3)) for p in triple]
    def axes(values):
        return {name: error([(v[axis],) for v in values], 1)
                for axis, name in enumerate(("forward", "left", "up"))}
    correction, native = {}, {}
    if all(p.stages and all(j in p.stages.native for j in TORSO) for p in triple):
        native_centers = [tuple(sum(p.stages.native[j][axis] for j in TORSO) / len(TORSO)
                                for axis in range(3)) for p in triple]
        changes = [tuple(center[axis] - native_center[axis] for axis in range(3))
                   for center, native_center in zip(centers, native_centers)]
        native = axes(native_centers)
        correction = axes(changes)
    return axes(centers), correction, native


def stage_metrics(triple):
    correction, wrists, cameras, sword = {}, {}, {}, {}
    if any(p.stages is None for p in triple):
        return correction, wrists, cameras, sword
    latest = triple[-1]
    for joint in JOINTS:
        if all(joint in p.points and joint in p.stages.native for p in triple):
            deltas = [tuple(drawn - native for drawn, native in zip(p.points[joint], p.stages.native[joint]))
                      for p in triple]
            correction[joint] = error(deltas, 1)
    for wrist, target in (("wristL", "targetL"), ("wristR", "targetR")):
        if wrist in latest.points and target in latest.stages.wrists:
            wrists[wrist] = math.dist(latest.points[wrist], latest.stages.wrists[target])
    units = latest.stages.units_per_m
    if math.isfinite(units) and units > 0 and all(p.stages.units_per_m == units for p in triple):
        for camera in ("native_cam", "drawn_cam"):
            if all(camera in p.stages.cameras for p in triple):
                cameras[camera] = error([p.stages.cameras[camera] for p in triple], 1) * 100 / units
        joint, written = latest.stages.sword_joint, latest.stages.sword_written
        if joint >= 0 and all(p.stages.sword_joint == joint and p.stages.sword_written == written
                              and p.stages.sword is not None and "drawn_cam" in p.stages.cameras for p in triple):
            ranges = [(math.dist(p.stages.sword, p.stages.cameras["drawn_cam"]),) for p in triple]
            sword["written" if written else "native_candidate"] = error(ranges, 1) * 100 / units
    return correction, wrists, cameras, sword


def residuals(poses, actions, action=None):
    for a, b, c in zip(poses, poses[1:], poses[2:]):
        triple = (a, b, c)
        if (a.epoch != b.epoch or b.epoch != c.epoch
                or ((b.frame - a.frame) & 0xFFFFFFFF) != 1 or ((c.frame - b.frame) & 0xFFFFFFFF) != 1
                or any(p.view <= 0 or p.hand != p.view for p in triple)
                or (action is not None and any(actions.get(p.key) != action for p in triple))):
            continue
        previous_ms = (b.view - a.view) / 1e6
        next_ms = (c.view - b.view) / 1e6
        if not (0 < previous_ms < 200 and 0 < next_ms < 200):
            continue
        ratio = next_ms / previous_ms
        render_ratio = None
        job_to_camera_ms = None
        if a.qpc_hz == b.qpc_hz == c.qpc_hz > 0 and 0 < a.camera_qpc < b.camera_qpc < c.camera_qpc:
            previous_render = b.camera_qpc - a.camera_qpc
            next_render = c.camera_qpc - b.camera_qpc
            if max(previous_render, next_render) < 0.2 * c.qpc_hz:
                render_ratio = next_render / previous_render
            if 0 < c.job_qpc <= c.camera_qpc:
                job_to_camera_ms = (c.camera_qpc - c.job_qpc) * 1000 / c.qpc_hz
        tracking, frame, chords, render = {}, {}, {}, {}
        for joint in JOINTS:
            if all(joint in p.points for p in triple):
                values = [p.points[joint] for p in triple]
                tracking[joint] = error(values, ratio)
                frame[joint] = error(values, 1)
                if render_ratio is not None:
                    render[joint] = error(values, render_ratio)
        for left, right in CHORDS:
            if all(left in p.points and right in p.points for p in triple):
                lengths = [(math.dist(p.points[left], p.points[right]),) for p in triple]
                chords[f"{left}-{right}"] = error(lengths, 1)
        correction, wrists, cameras, sword = stage_metrics(triple)
        torso, torso_correction, native_torso = torso_metrics(triple)
        yield {"frame": c.frame, "previous_ms": previous_ms, "next_ms": next_ms,
               "tracking_cm": tracking, "equal_frame_cm": frame, "chord_equal_frame_cm": chords,
               "render_clock_cm": render, "job_to_camera_ms": job_to_camera_ms,
               "correction_equal_frame_cm": correction, "wrist_target_error_cm": wrists,
               "camera_equal_frame_cm": cameras, "sword_range_equal_frame_cm": sword,
               "torso_equal_frame_cm": torso, "torso_correction_equal_frame_cm": torso_correction,
               "native_torso_equal_frame_cm": native_torso}


def summarize(rows):
    def quantiles(values):
        values = sorted(values)
        return {"n": len(values), "p95": values[math.ceil(len(values) * 0.95) - 1],
                "max": values[-1]}

    output = {"samples": len(rows), "previous_interval_below_5ms": sum(row["previous_ms"] < 5 for row in rows)}
    output["root_semantics"] = "Native scene-node origin; zero correction does not establish stable drawn torso."
    for metric in METRICS:
        values = {}
        for row in rows:
            for name, value in row[metric].items():
                values.setdefault(name, []).append(value)
        output[metric] = {name: quantiles(series) for name, series in values.items()}
    delays = [row["job_to_camera_ms"] for row in rows if row["job_to_camera_ms"] is not None]
    if delays:
        output["job_to_camera_ms"] = quantiles(delays)
    root = [row for row in rows if "root" in row["tracking_cm"]]
    output["largest_tracking_root_residuals"] = sorted(root, key=lambda row: row["tracking_cm"]["root"], reverse=True)[:5]
    return output


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log")
    parser.add_argument("--action", type=lambda value: int(value, 16), help="require this action on all three samples")
    args = parser.parse_args()
    with open(args.log, encoding="utf-8", errors="replace") as log:
        poses, actions = read_capture(log)
    rows = list(residuals(poses, actions, args.action))
    result = summarize(rows)
    result["tracking_intervals_at_least_5ms"] = summarize(
        [row for row in rows if min(row["previous_ms"], row["next_ms"]) >= 5])
    print(json.dumps(result, indent=2))
    return 0 if rows else 1


if __name__ == "__main__":
    raise SystemExit(main())
