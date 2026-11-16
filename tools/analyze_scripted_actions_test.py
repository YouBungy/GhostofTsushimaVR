"""Offline fixtures for the flat observer's log format and evidence joins."""
import math
import unittest

import analyze_scripted_actions as observer


def event(seq, ms, kind, subject=0, obj=0, identity=0, code=-1, thread=7, data=(0,) * 6, frame=42):
    fields = [seq, ms, frame, thread, kind, f"{subject:x}", f"{obj:x}", f"{identity:x}", code, *data]
    return "[0] SCRIPT_EVENT," + ",".join(map(str, fields))


def window(*events, end=True, dropped=0):
    rows = [f"[0] SCRIPT_WINDOW,100,900,{len(events)},{dropped},0", *events]
    if end:
        rows.append(f"[0] SCRIPT_END,900,{len(events)}")
    return next(observer.read_windows(rows))


class ObserverTest(unittest.TestCase):
    def test_embedded_label_survives_window_and_missing_label_fails_gate(self):
        rows = ["[0] SCRIPT_LABEL,1,climb:left ledge", "[0] SCRIPT_WINDOW,100,900,1,0,0",
                event(1, 200, observer.MARK, identity=1), "[0] SCRIPT_END,900,1"]
        captured = next(observer.read_windows(rows))
        self.assertEqual(observer.summarize(captured)[1], ["climb:left ledge"])
        self.assertTrue(observer.validate_session([window(event(1, 200, observer.MARK, identity=1))]))

    def test_session_gate_requires_real_controls_and_both_combat_sides(self):
        def capture(category, combat=False, victim=2):
            rows = [event(1, 200, observer.MARK, identity=1), event(2, 201, observer.POSE, subject=1)]
            if combat:
                rows += [event(3, 210, observer.LAUNCH, subject=1),
                         event(4, 211, observer.LAUNCH, subject=2),
                         event(5, 212, observer.PLAN, subject=1),
                         event(6, 213, observer.PLAN, subject=2),
                         event(7, 214, observer.CONTACT_RESULT, subject=1, obj=2)]
            if category.startswith("hit_"):
                rows += [event(3, 220, observer.HEALTH, subject=victim, data=(30, 20, 20, 0, 0, 0)),
                         event(4, 221, observer.HIT, subject=3-victim, obj=victim, data=(30, 20, 0, 0, 0, 0))]
            captured = window(*rows)
            captured.labels[1] = category + ":fixture"
            return captured
        captures = [capture(category, category == "clash")
                    for category in ("idle", "walk", "plain_attack", "climb", "block", "clash") for _ in range(3)]
        captures += [capture("hit_dealt"), capture("hit_received", victim=1)]
        self.assertEqual(observer.validate_session(captures), [])
        self.assertTrue(observer.validate_session(captures[1:]))  # Missing control repeat.
        captures[15] = capture("clash")
        self.assertTrue(any("both participants" in s for s in observer.validate_session(captures)))
        captures[-1].events[3] = tuple(list(captures[-1].events[3][:4]) + [99] + list(captures[-1].events[3][5:]))
        self.assertTrue(any("hit_received" in s for s in observer.validate_session(captures)))

    def test_enemy_action_stop_does_not_close_jins_action(self):
        captured = window(event(1, 200, observer.MARK, identity=1),
                          event(2, 210, observer.LAUNCH, 1, 7, 42),
                          event(3, 215, observer.LAUNCH, 2, 7, 42),
                          event(4, 220, observer.STOP, 2, 7, 42))
        self.assertEqual(observer.summarize(captured)[3], [["000000000000002a", 110, None],
                                                       ["000000000000002a", 115, 5]])

    def test_large_window_and_overflow_are_not_silent(self):
        rows = [event(i, 200 + i//100, observer.CAMERA) for i in range(1, 20001)]
        captured = window(*rows)
        self.assertTrue(captured.complete)
        captured.clipped = 1
        self.assertFalse(captured.complete)

    def test_empty_partial_and_dropped_capture(self):
        self.assertEqual(list(observer.read_windows([])), [])
        self.assertFalse(window(event(1, 200, observer.MARK), end=False).complete)
        self.assertFalse(window("[0] SCRIPT_EVENT,1,200").complete)
        self.assertFalse(window(event(1, 200, observer.MARK), dropped=1).complete)

    def test_missing_or_multiple_marks_are_inconclusive(self):
        self.assertEqual(observer.summarize(window())[6], "inconclusive")
        captured = window(event(1, 200, observer.MARK, identity=1),
                          event(2, 300, observer.MARK, identity=2))
        self.assertEqual(observer.summarize(captured)[6], "inconclusive")

    def test_reordered_rows_follow_native_sequence(self):
        mark = event(1, 200, observer.MARK, identity=1)
        launch = event(2, 250, observer.LAUNCH, 1, 2, 3)
        stop = event(3, 280, observer.STOP, 1, 2, 3)
        reordered = window(stop, mark, launch)
        self.assertTrue(reordered.complete)
        self.assertEqual(observer.summarize(reordered)[3][0][2], 30)
        self.assertFalse(window(mark, event(3, 280, observer.STOP)).complete)
        self.assertFalse(window(mark, event(2, 180, observer.STOP)).complete)

    def test_reused_result_tracks_two_plan_occurrences_and_targets(self):
        captured = window(
            event(1, 200, observer.MARK, identity=4),
            event(2, 210, observer.PLAN, 1, 2, 10),
            event(3, 211, observer.TARGET_TOKEN, 1, 3, 10),
            event(4, 212, observer.TARGET, 3, 4, 10),
            event(5, 213, observer.OUTCOME, 1, 2, 10, 6),
            event(6, 220, observer.PLAN, 1, 2, 11),
            event(7, 221, observer.TARGET_TOKEN, 1, 3, 11),
            event(8, 222, observer.TARGET, 3, 5, 11),
            event(9, 223, observer.OUTCOME, 1, 2, 11, 6),
        )
        summary = observer.summarize(captured, {4: "scripted clash"})
        self.assertEqual(summary[1], ["scripted clash"])
        self.assertEqual(summary[2], [(10, 6, 3, 4), (11, 6, 3, 5)])
        self.assertEqual(summary[7], "present")

    def test_unpaired_writes_cannot_establish_absence(self):
        captured = window(
            event(1, 200, observer.MARK, identity=1),
            event(2, 210, observer.PLAN, 1, 2, 10),
            event(3, 211, observer.TARGET_TOKEN, 1, 3, 10),
            event(4, 212, observer.TARGET, 8, 9, 10),
            event(5, 213, observer.OUTCOME, 1, 2, 10, 4),
            event(6, 214, observer.OUTCOME, 1, 2, 10, 6, thread=9),
            event(7, 215, observer.OUTCOME, 8, 2, 10, 6),
        )
        summary = observer.summarize(captured)
        self.assertEqual(summary[2], [(10, 4, 3, None)])
        self.assertEqual(summary[7], "unobserved")

    def test_death_keeps_incomplete_action_visible(self):
        captured = window(
            event(1, 200, observer.MARK, identity=1),
            event(2, 220, observer.LAUNCH, 1, 2, 3),
            event(3, 280, observer.HEALTH, 1, code=1, data=(30, 0, 0, 0, 0, 0)),
        )
        summary = observer.summarize(captured)
        self.assertEqual(summary[3], [["0000000000000003", 120, None]])
        self.assertEqual(summary[5], [180])
        self.assertEqual(summary[7], "unobserved")

    def test_yaw_replay_wraps_and_latches_through_root_motion(self):
        captured = window(
            event(1, 200, observer.MARK, identity=1),
            event(2, 220, observer.POSE, 1, 1, data=(0, 0, 0, 20, 0, 0)),
            event(3, 300, observer.POSE, 1, 1, data=(0, 0, 0, 30, 0, 0)),
            event(4, 540, observer.POSE, 1, 1, data=(0, 0, 0, 60, 0, 0)),
            event(5, 620, observer.POSE, 1, 1, data=(0, 0, 0, 20, 0, 0)),
        )
        annotations = {1: (20, 400, 179, -169, 10)}
        rows = list(observer.climb_shadow(captured, annotations))
        self.assertEqual([row[4] for row in rows], [20, 30, 60])
        self.assertEqual(rows[0][5], 179)
        self.assertTrue(179 < rows[1][5] < 181)
        self.assertEqual(rows[-1][5], 181)
        self.assertEqual(list(observer.climb_shadow(captured, {1: (20, 800, 179, -169, 10)})), [])

    def test_yaw_motion_stays_bounded_at_different_cadences(self):
        for facing in (-179, -45, 0, 45, 179, 180):
            with self.subTest(facing=facing):
                alignment = observer.YawAlignment.latch(1000, 0, facing, 0)
                self.assertEqual(alignment.at(1000), 0)
                self.assertEqual(alignment.at(5000), facing)
                for hz in (30, 72, 90, 144):
                    dt = 1 / hz
                    yaw = [alignment.at(1000 + frame * dt * 1000) for frame in range(4 * hz + 1)]
                    speeds = [(b - a) / dt for a, b in zip(yaw, yaw[1:])]
                    acceleration = [(b - a) / dt for a, b in zip(speeds, speeds[1:])]
                    self.assertLessEqual(max(map(abs, speeds)), 90 + 1e-8)
                    self.assertLessEqual(max(map(abs, acceleration)), 180 + 1e-8)
                    self.assertTrue(all(speed * facing >= -1e-8 for speed in speeds))
        alignment = observer.YawAlignment.latch(1000, 11, 90, 35)
        settled_origin = alignment.at(5000)
        self.assertEqual(settled_origin + 35, 90)
        self.assertEqual(settled_origin + 65, 120)  # Turning physically does not re-aim the origin.
        self.assertEqual(observer.YawAlignment.latch(0, -179, 179, 0).at(5000), -181)

    def test_yaw_replay_cancels_on_death_and_latches_a_fresh_mark(self):
        captured = window(
            event(1, 200, observer.MARK, identity=1),
            event(2, 210, observer.POSE, 1, 1),
            event(3, 230, observer.HEALTH, 2, code=0, data=(20, 0, 0, 0, 0, 0)),
            event(4, 250, observer.POSE, 1, 1),
            event(5, 280, observer.HEALTH, 1, code=1, data=(20, 0, 0, 0, 0, 0)),
            event(6, 420, observer.POSE, 1, 1),
        )
        replay = list(observer.climb_shadow(captured, {1: (10, 250, 12, 90, 0)}))
        self.assertEqual([row[3] for row in replay], [10, 50, 80])
        self.assertEqual(replay[-1][-1], "hero death")
        reentry = window(event(1, 500, observer.MARK, identity=2), event(2, 510, observer.POSE, 2, 1))
        self.assertEqual(list(observer.climb_shadow(reentry, {2: (10, 100, -40, -70, 0)}))[0][-1], -40)

    def test_yaw_replay_rejects_ambiguous_marks_and_stops_at_actor_loss(self):
        mark = event(1, 200, observer.MARK, identity=1)
        pose = event(2, 210, observer.POSE, 1, 1)
        args = {1: (10, 250, 12, 90, 0)}
        for actor, valid, yaw, reason in ((0, 0, 0, "hero pose unavailable"),
                                          (1, 1, math.nan, "hero pose unavailable"),
                                          (2, 1, 0, "hero changed")):
            captured = window(mark, pose, event(3, 220, observer.POSE, actor, valid, data=(0, 0, 0, yaw, 0, 0)),
                              event(4, 240, observer.POSE, 1, 1))
            replay = list(observer.climb_shadow(captured, args))
            self.assertEqual([row[0] for row in replay], ["yaw_shadow", "yaw_shadow_end"])
            self.assertEqual(replay[-1][-1], reason)
        self.assertEqual(list(observer.climb_shadow(window(mark, pose, event(3, 250, observer.MARK, identity=2)), args)), [])
        self.assertEqual(list(observer.climb_shadow(window(mark, pose, dropped=1), args)), [])

    def test_unknown_planner_code_is_unobserved(self):
        captured = window(event(1, 200, observer.MARK, identity=1),
                          event(2, 210, observer.PLAN, 1, 2, 10),
                          event(3, 220, observer.OUTCOME, 1, 2, 10, 12))
        self.assertEqual(observer.summarize(captured)[7], "unobserved")

    def test_requested_bound_is_separate_from_stored_result(self):
        captured = window(event(1, 200, observer.MARK, identity=1),
                          event(2, 210, observer.PLAN, 1, 2, 10),
                          event(3, 220, observer.OUTCOME, 1, 2, 10, 6, data=(4, 4, 1, 0, 0, 0)),
                          event(4, 230, observer.OUTCOME, 1, 2, 10, 6, data=(4, 6, 1, 0, 0, 0)),
                          event(5, 240, observer.OUTCOME, 1, 2, 10, 6, data=(6, 6, 1, 0, 0, 0)),
                          event(6, 250, observer.OUTCOME, 1, 2, 10, 6))
        summary = observer.summarize(captured)
        self.assertEqual(summary[7], "present")
        self.assertEqual(summary[10], [(10, 6, 4, 4), (10, 6, 4, 6), (10, 6, 6, 6)])

    def test_contact_candidates_and_final_result_are_distinct(self):
        mark = event(1, 200, observer.MARK, identity=1)
        code_options = (1 << 6) | (1 << 9)
        same_result = 0x999
        options_only = event(2, 210, observer.CONTACT_RESULT, 1, 2, same_result, 9,
                             data=(-1, code_options, 0xFFFF, 0x7654, 0xABCD, 0xDEAD))
        stored = event(3, 220, observer.CONTACT_RESULT, 1, 3, same_result, 6,
                       data=(9, code_options, 0xFFFF, 0x7654, 0xABCD, 0xDEAD))
        already = event(4, 230, observer.CONTACT_RESULT, 1, 3, same_result, 6,
                        data=(6, -1, 0xFFFF, 0x7654, 0xABCD, 0xDEAD))
        unobserved = event(5, 240, observer.CONTACT_RESULT, 1, 3, same_result, 6,
                           data=(-99, -1, 0xFFFF, 0x7654, 0xABCD, 0xDEAD))
        malformed = event(6, 250, observer.CONTACT_RESULT, 1, 2, same_result, 6,
                          data=(9, 1.5, 0xFFFF, 0x7654, 0xABCD, 0xDEAD))
        rows = observer.summarize(window(mark, options_only, stored, already, unobserved, malformed))[15]
        self.assertEqual(rows, [
            (2, 110, "1", "2", "999", "deadabcd7654ffff", -1, 9, [6, 9], "not stored at return"),
            (3, 120, "1", "3", "999", "deadabcd7654ffff", 9, 6, [6, 9], "stored transition"),
            (4, 130, "1", "3", "999", "deadabcd7654ffff", 6, 6, None, "already stored"),
            (5, 140, "1", "3", "999", "deadabcd7654ffff", -99, 6, None, "unobserved"),
        ])
        incomplete = observer.summarize(window(mark, options_only, stored, end=False))[15]
        self.assertTrue(all(row[-1] == "unobserved" for row in incomplete))

    def test_camera_writer_join_uses_the_same_camera_and_frame(self):
        captured = window(
            event(1, 200, observer.MARK, identity=1),
            event(2, 210, observer.CAMERA, obj=10, frame=20),
            event(3, 211, observer.CAMERA_WRITER, 30, 10, 0xA38841, 1, frame=20),
            event(4, 220, observer.CAMERA, obj=10, frame=21),
            event(5, 230, observer.CAMERA_WRITER, 31, 11, 0xA38841, 1, frame=22),
            event(6, 231, observer.CAMERA, obj=10, frame=22),
            event(7, 240, observer.CAMERA_WRITER, 32, 10, 0xA38841, 1, frame=23),
            event(8, 241, observer.CAMERA, obj=10, frame=23),
            event(9, 250, observer.CAMERA_WRITER, 33, 10, 0x673FC1, 0, frame=24),
            event(10, 251, observer.CAMERA, obj=10, frame=24),
        )
        self.assertEqual(observer.summarize(captured)[16:19],
                         (4, 2, [(141, 23, "a", "20", "a38841", 1),
                                 (151, 24, "a", "21", "673fc1", 0)]))

    def test_scene_candidate_samples_and_changes_stay_distinct(self):
        captured = window(
            event(1, 140, observer.SCENE_CANDIDATE, code=0),
            event(2, 200, observer.MARK, identity=1),
            event(3, 220, observer.SCENE_CANDIDATE, identity=0xABC, code=1, data=(1, 0, 0, 0, 0, 0)),
            event(4, 470, observer.SCENE_CANDIDATE, identity=0xABC, code=1),
            event(5, 520, observer.SCENE_CANDIDATE, code=0, data=(1, 0, 0, 0, 0, 0)),
            event(6, 770, observer.SCENE_CANDIDATE, code=0),
        )
        summary = observer.summarize(captured)
        self.assertEqual(summary[11], 5)
        self.assertEqual(summary[12], [(40, 42, "0", 0), (120, 42, "abc", 1),
                                       (420, 42, "0", 1), (670, 42, "0", 0)])
        self.assertEqual(observer.summarize(window(event(1, 200, observer.MARK)))[11:15], (0, [], 0, []))

    def test_pair_memberships_use_snapshot_identity_and_only_complete_sets(self):
        captured = window(
            event(1, 200, observer.MARK, identity=1),
            event(2, 210, observer.PAIR_SNAPSHOT, 1, identity=10, code=0),
            event(3, 220, observer.PAIR_SNAPSHOT, 1, identity=11, code=1),
            event(4, 220, observer.PAIR_MEMBER, 1, 0xABC, 11, code=23),
            event(5, 230, observer.PAIR_SNAPSHOT, 1, identity=12, code=2),
            event(6, 230, observer.PAIR_MEMBER, 1, 0xABC, 12, code=23),
            event(7, 230, observer.PAIR_MEMBER, 1, 0x111, 12, code=42, thread=9, data=(1, 0, 0, 0, 0, 0)),
            event(8, 250, observer.PAIR_SNAPSHOT, 1, identity=13, code=1),
            event(9, 250, observer.PAIR_MEMBER, 1, 0xDEF, 13, code=23),
            event(10, 260, observer.PAIR_SNAPSHOT, 1, identity=14, code=1),
            event(11, 260, observer.PAIR_MEMBER, 1, 0xDEF, 14, code=23),
        )
        summary = observer.summarize(captured)
        self.assertEqual(summary[13], 4)
        self.assertEqual(summary[14], [(110, 42, "1", []), (120, 42, "1", [(23, "abc")]),
                                       (150, 42, "1", [(23, "def")])])


if __name__ == "__main__":
    unittest.main()
