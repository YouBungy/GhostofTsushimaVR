import math
import unittest

from analyze_body_motion import Pose, Stages, TORSO, read_capture, residuals


def pose(frame, ms, root, *, epoch=1, hand=None, job=0, camera=0, hz=0):
    time = int(ms * 1e6)
    return Pose(frame, time, time if hand is None else hand, epoch, {"root": (root, 0, 0)}, job, camera, hz)


class BodyMotionTest(unittest.TestCase):
    def test_node_root_cannot_clear_shared_lateral_torso_jump(self):
        poses = [pose(i+1, 16*(i+1), 0) for i in range(3)]
        for index, sample in enumerate(poses):
            native = {"root": (0, 0, 0)}
            for joint in TORSO:
                sample.points[joint] = (0, 2 if index == 1 else 0, 0)
                native[joint] = (0, 0, 0)
            sample.stages = Stages(native, {}, {}, 100, -1, 0, None)
        row = next(residuals(poses, {}))
        self.assertEqual(row["correction_equal_frame_cm"]["root"], 0)
        self.assertEqual(row["torso_equal_frame_cm"], {"forward": 0, "left": 4, "up": 0})
        self.assertEqual(row["torso_correction_equal_frame_cm"]["left"], 4)
        # The same visible motion supplied by the native animation is a
        # different cause; the correction channel must now remain flat.
        for sample in poses:
            sample.stages.native = dict(sample.points)
        self.assertEqual(next(residuals(poses, {}))["torso_correction_equal_frame_cm"]["left"], 0)

    def test_short_tracking_step_amplifies_equal_frame_motion(self):
        poses = [pose(1, 1, 0), pose(2, 3, 4), pose(3, 19, 8)]
        row = next(residuals(poses, {}))
        self.assertEqual(row["tracking_cm"]["root"], 28)
        self.assertEqual(row["equal_frame_cm"]["root"], 0)
        self.assertEqual(row["render_clock_cm"], {})

    def test_render_qpc_uses_a_separate_clock(self):
        poses = [pose(1, 1, 0, camera=100, hz=1000), pose(2, 3, 4, camera=116, hz=1000),
                 pose(3, 19, 8, job=129, camera=132, hz=1000)]
        row = next(residuals(poses, {}))
        self.assertEqual(row["render_clock_cm"]["root"], 0)
        self.assertEqual(row["job_to_camera_ms"], 3)

    def test_chord_is_constant_when_the_body_rotates(self):
        poses = [pose(index, 1 + 16 * index, 0) for index in range(3)]
        for index, sample in enumerate(poses):
            sample.points["pelvis"] = (10 * math.cos(index), 10 * math.sin(index), 0)
        row = next(residuals(poses, {}))
        self.assertGreater(row["equal_frame_cm"]["pelvis"], 1)
        self.assertAlmostEqual(row["chord_equal_frame_cm"]["root-pelvis"], 0)

    def test_join_requires_the_action_and_matched_continuous_frames(self):
        lines = [f"[0] BODYTICK frame={frame} view_time={frame} hand_time={frame} mask=1 root={frame},0,0 epoch=5"
                 for frame in (1, 2, 3)]
        lines.extend(f"[0] HEIGHTTICK frame={frame} view_time={frame} hand_time={frame} last_action=ff"
                     for frame in (1, 2, 3))
        poses, actions = read_capture(lines)
        self.assertEqual(len(list(residuals(poses, actions, 0xFF))), 1)
        self.assertEqual(list(residuals(poses, actions, 0xFE)), [])
        poses[1].epoch = 4
        self.assertEqual(list(residuals(poses, actions)), [])
        poses[1].epoch = 5
        poses[1].hand = 4
        self.assertEqual(list(residuals(poses, actions)), [])
        poses[1].hand = 2
        poses[2].frame = 5
        self.assertEqual(list(residuals(poses, actions)), [])

    def test_stage_join_separates_native_correction_and_wrist_target(self):
        lines = []
        for frame, root, drawn_cam, blade in ((1, 0, 0, 5), (2, 1, 2, 8), (3, 3, 5, 12)):
            fields = f"frame={frame} view_time={frame} hand_time={frame} epoch=5"
            lines.append(f"[0] BODYTICK {fields} mask=21 root={root},0,0 wristL=4,0,0")
            lines.append(f"[0] BODYPOSE {fields} pre_mask=1 wrist_mask=1 units_per_m=100 "
                         f"root={frame-1},0,0 targetL=3,0,0 native_cam={2*(frame-1)},0,0 "
                         f"drawn_cam={drawn_cam},0,0 sword_joint=637 sword_written=1 sword_pos={blade},0,0")
        poses, actions = read_capture(lines)
        row = next(residuals(poses, actions))
        self.assertEqual(row["correction_equal_frame_cm"], {"root": 1})
        self.assertEqual(row["wrist_target_error_cm"], {"wristL": 1})
        self.assertEqual(row["camera_equal_frame_cm"], {"native_cam": 0, "drawn_cam": 1})
        self.assertEqual(row["sword_range_equal_frame_cm"], {"written": 0})
        poses[-1].stages.sword_written = 0
        self.assertEqual(next(residuals(poses, actions))["sword_range_equal_frame_cm"], {})
        lines[-1] = lines[-1].replace("epoch=5", "epoch=6")
        poses, actions = read_capture(lines)
        self.assertEqual(next(residuals(poses, actions))["correction_equal_frame_cm"], {})


if __name__ == "__main__":
    unittest.main()
