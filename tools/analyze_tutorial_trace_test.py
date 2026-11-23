"""Capture-quality controls; synthetic records do not prove a game lesson."""
import unittest
from analyze_tutorial_trace import analyze, native_summary


def fixture():
    rows = []
    for index in range(18):
        axis = 0 if index < 6 else -1 if index < 12 else 1
        data = [axis, 0, 0, 0, axis * 32767, 0, 0, 0, axis * 32767, 0, 0, 0]
        words = [0] * 10
        words[7], words[9] = 1, 2
        rows.append(f'TUTORIAL TRACE s=1 kind=1 ms={1000 + index * 100} actor=abc '
                    f'rig=4 frame={index} epoch=10 flags=b id={index:x} object=0 sampleAt={1000 + index * 100} '
                    f'words={",".join(map(str, words))} data: {" ".join(map(str, data))}')
    for index in range(300):
        data = [1.] * 28 + [.001, .016, 0.]
        rows.append(f'TUTORIAL TRACE s=1 kind=2 ms={1000 + index * 100} actor=abc '
                    f'rig=4 frame={index} epoch=10 flags=20 id=0 object=0 sampleAt=0 '
                    f'words=1,2,0,0,0,0,0,0,0,0 data: {" ".join(map(str, data))}')
    rows.append('TUTORIAL TRACE END s=1 accepted=318 dropped=0 truncated=0 '
                'start=1000 planned=31000 ended=31000 first=1000 last=30900 reason=2')
    return '\n'.join(rows)


def flat_fixture():
    # A keyboard capture has no VR input samples. Hook coverage, clocks and
    # native callback observations must be assessed independently of raw pads.
    rows = [line.replace('flags=20', 'flags=30') for line in fixture().splitlines()
            if 'kind=2 ' in line]
    for kind, count in ((8, 4), (9, 4), (10, 0), (11, 32), (12, 16), (13, 6)):
        rows.append(f'TUTORIAL TRACE s=1 kind={kind} ms=1500 actor=abc '
                    'rig=4 frame=5 epoch=10 flags=0 id=1 object=0 sampleAt=0 '
                    f'words=0,0,0,0,0,0,0,0,0,0 data: {" ".join(["0"] * count)}')
    rows.insert(0, 'TUTORIAL TRACE COMMAND accepted=1 request=30000 s=1 '
                'flatPlay=1 nativeTimeHooks=15 nativeMoveHooks=7')
    rows.append('TUTORIAL TRACE END s=1 accepted=306 dropped=0 truncated=0 '
                'start=1000 planned=31000 ended=31000 first=1000 last=30900 reason=2')
    return '\n'.join(rows)


class TraceTests(unittest.TestCase):
    def test_native_dispatch_validity_and_actor_change(self):
        row = dict(kind=13, ms=1500, owner=0xabc, rig=4, epoch=10, flags=767,
                   object=0xcafe, words=[12, 0, 1, 2, 20, 24, 0, 0, 0, 0], data=[0, 0, .016, 0, 0, .02])
        path = native_summary([row, dict(row, flags=1023), dict(row, flags=1, data=[999] * 6)])['paths']['dispatch']
        self.assertEqual(path['excluded_actor_or_epoch_changed'], 1)
        self.assertEqual(path['clock_08_before']['zero'], 1)
        self.assertEqual(path['clock_28_after']['max'], .02)
        self.assertEqual(path['gate_before'], {'0': 1})
        self.assertEqual(path['gate_after'], {'1': 1})
        self.assertEqual(path['sampled_stacks'][0]['rvas'], ['14', '18'])

    def test_native_measurements_require_flags_and_unchanged_actor(self):
        base = dict(kind=11, ms=1500, owner=0xabc, rig=4, epoch=10, flags=61,
                    words=[7] + [0] * 9, data=[0.] * 32)
        base['data'][1] = .016
        base['data'][5:8], base['data'][8:11] = [3, 4, 0], [0, 0, 2]
        base['data'][11:14], base['data'][14:17] = [1, 2, 3], [1, 2, 6]
        walk = dict(base, kind=12, flags=7, data=[0, 0, .25, .75] + [0] * 12)
        rows = [base, dict(base, flags=1, data=[999.] * 32),
                dict(base, flags=base['flags'] | 256, epoch=11, data=[888.] * 32), walk,
                dict(walk, flags=1, data=[999.] * 16), dict(walk, flags=263, owner=0xdef)]
        result = native_summary(rows)['paths']
        move = result['movement']
        self.assertEqual(move['excluded_actor_or_epoch_changed'], 1)
        self.assertEqual(move['dt_before'], dict(count=1, min=0, max=0, zero=1, nonzero=0))
        self.assertEqual(move['dt_after']['nonzero'], 1)
        self.assertEqual(move['pending_displacement_before']['max'], 5)
        self.assertEqual(move['pending_displacement_after']['max'], 2)
        self.assertEqual(move['position_delta']['max'], 3)
        self.assertEqual(result['walk']['magnitude_before']['min'], .25)
        self.assertEqual(result['walk']['magnitude_after']['max'], .75)
        self.assertEqual(result['walk']['dt_before']['count'], 0)
        self.assertEqual(result['walk']['excluded_actor_or_epoch_changed'], 1)

    def test_native_time_owner_context_is_opaque_and_flagged(self):
        event = dict(kind=8, ms=1500, owner=0xabc, rig=4, epoch=10, flags=7, id=42,
                     object=0xcafe, sampleAt=0xfeed, words=[0x123, 0x456] + [0] * 8, data=[0, 1, 2, 3])
        events = native_summary([event, dict(event, kind=9, flags=4),
                                 dict(event, kind=10, flags=0, data=[])])['time_owner_events']
        self.assertEqual(events[0]['token'], 42)
        self.assertEqual(events[0]['caller_rva'], '123')
        self.assertEqual(events[0]['opaque_script_context'], 'feed')
        self.assertIsNone(events[1]['opaque_script_context'])
        self.assertIsNone(events[1]['values'])
        self.assertEqual(events[1]['node'], 'cafe')
        self.assertIsNone(events[2]['token'])
        self.assertIsNone(events[2]['node'])

    def test_flat_keyboard_uses_native_coverage(self):
        result = analyze(flat_fixture())
        self.assertTrue(result['complete'], result)
        self.assertEqual(result['mode'], 'flat')
        self.assertEqual(result['coverage']['native_move'], 1)
        self.assertEqual(result['coverage']['scale_created'], 1)
        self.assertEqual(result['observation']['raw_movement_samples'], 0)

    def test_partial_flat_hooks_are_not_valid_negative_evidence(self):
        for old, new in [('nativeTimeHooks=15', 'nativeTimeHooks=7')] + [
                ('nativeMoveHooks=7', f'nativeMoveHooks={mask}') for mask in (0, 1, 2, 4, 5, 6)]:
            self.assertFalse(analyze(flat_fixture().replace(old, new))['complete'])

    def test_historical_two_hook_capture_stays_complete_without_dispatch(self):
        legacy = flat_fixture().replace('nativeMoveHooks=7', 'nativeMoveHooks=3')
        self.assertFalse(analyze(legacy)['complete'])  # Kind13 cannot claim missing hook coverage.
        legacy = '\n'.join(line for line in legacy.splitlines() if 'kind=13 ' not in line)
        result = analyze(legacy.replace('accepted=306', 'accepted=305'))
        self.assertTrue(result['complete'], result)
        self.assertFalse(result['coverage']['dispatch_hook_covered'])
        self.assertTrue(analyze(flat_fixture())['coverage']['dispatch_hook_covered'])

    def test_flat_kind_shape(self):
        self.assertFalse(analyze(flat_fixture().replace('kind=11', 'kind=12'))['complete'])

    def test_unsupported_kind(self):
        self.assertFalse(analyze(flat_fixture().replace('kind=10', 'kind=99'))['complete'])

    def test_no_creation_is_not_a_claim_that_no_freeze_exists(self):
        text = '\n'.join(line for line in flat_fixture().splitlines() if 'kind=8 ' not in line)
        result = analyze(text.replace('accepted=306', 'accepted=305'))
        self.assertTrue(result['complete'], result)
        self.assertEqual(result['coverage']['scale_created'], 0)
        self.assertTrue(any('armed after creation' in note for note in result['limits']))

    def test_complete_is_coverage_not_native_success(self):
        result = analyze(fixture())
        self.assertTrue(result['complete'], result)
        self.assertEqual(result['coverage']['hero_launch'], 0)
        self.assertEqual(result['observation']['raw_movement_samples'], 12)
        self.assertGreater(len(result['limits']), 3)

    def test_missing_end(self):
        self.assertFalse(analyze(fixture().rsplit('\n', 1)[0])['complete'])

    def test_lost_records(self):
        self.assertFalse(analyze(fixture().replace('dropped=0', 'dropped=1'))['complete'])

    def test_missing_row(self):
        self.assertFalse(analyze(fixture().split('\n', 1)[1])['complete'])

    def test_early_stop(self):
        self.assertFalse(analyze(fixture().replace('reason=2', 'reason=1'))['complete'])

    def test_bad_data(self):
        self.assertFalse(analyze(fixture().replace('data: 0 0 0', 'data: nan 0 0', 1))['complete'])

    def test_wrong_shape(self):
        self.assertFalse(analyze(fixture().replace('data: 0 0 0', 'data: 0 0', 1))['complete'])

    def test_no_raw_sample(self):
        self.assertFalse(analyze(fixture().replace('flags=b', 'flags=a'))['complete'])

    def test_malformed_line(self):
        self.assertFalse(analyze(fixture().replace(' words=', ' corrupted=', 1))['complete'])

    def test_future_sample(self):
        self.assertFalse(analyze(fixture().replace('ms=1000', 'ms=50000', 1))['complete'])

    def test_owner_change_cannot_supply_control(self):
        self.assertFalse(analyze(fixture().replace('actor=abc', 'actor=def', 1))['complete'])

    def test_missing_session(self):
        self.assertFalse(analyze(fixture(), 3)['complete'])

    def test_no_capture(self):
        self.assertFalse(analyze('regular game log only')['complete'])


if __name__ == '__main__':
    unittest.main()
