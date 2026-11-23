"""Validate a bounded tutorial input recording; never infer task ownership."""
import argparse
import json
import math
import re
from collections import Counter
from pathlib import Path

ROW = re.compile(
    r'TUTORIAL TRACE s=(\d+) kind=(\d+) ms=(\d+) actor=([0-9a-f]+) '
    r'rig=(\d+) frame=(\d+) epoch=(\d+) flags=([0-9a-f]+) id=([0-9a-f]+) '
    r'object=([0-9a-f]+) sampleAt=(\d+) words=([0-9,]+) data:(.*)$', re.I)
END = re.compile(r'TUTORIAL TRACE END s=(\d+) (.*)$')
COMMAND = re.compile(r'TUTORIAL TRACE COMMAND (.*)$')


def native_summary(rows):
    """Decode existing validity flags; a zero placeholder is not a measurement."""
    def span(values):
        return {'count': len(values), 'min': min(values) if values else None,
                'max': max(values) if values else None}

    events, paths = [], {}
    for r in rows:
        if r['kind'] not in (8, 9, 10):
            continue
        flags, words = r['flags'], r['words']
        events.append({'event': {8: 'create', 9: 'unlink', 10: 'reset'}[r['kind']],
                       'ms': r['ms'], 'actor': f"{r['owner']:x}", 'rig': r['rig'], 'epoch': r['epoch'],
                       'token': r['id'] if r['kind'] != 10 else None,
                       'caller_rva': f'{words[0]:x}' if words[0] else None,
                       'script_caller_rva': f'{words[1]:x}' if flags & 2 and words[1] else None,
                       'opaque_script_context': f"{r['sampleAt']:x}" if flags & 2 else None,
                       'node': f"{r['object']:x}" if flags & 4 else None,
                       'values': r['data'] if flags & 1 and r['kind'] != 10 else None})
    for kind, name in ((11, 'movement'), (12, 'walk'), (13, 'dispatch')):
        all_rows = [r for r in rows if r['kind'] == kind]
        usable = [r for r in all_rows if r['flags'] & 1 and r['owner'] and not r['flags'] & 256]
        path = {'rows': len(all_rows), 'usable': len(usable),
                'excluded_actor_or_epoch_changed': sum(bool(r['flags'] & 256) for r in all_rows),
                'excluded_invalid_owner_or_entry': sum(not r['owner'] or not r['flags'] & 1 for r in all_rows),
                'identities': sorted({(f"{r['owner']:x}", r['rig'], r['epoch']) for r in usable}),
                'caller_rvas': dict(Counter(f"{r['words'][0]:x}" for r in usable))}
        clocks = ([(f'clock_{offset}_{stage}', 1 << (i + shift), i + start)
                   for stage, shift, start in (('before', 1, 0), ('after', 4, 3))
                   for i, offset in enumerate(('08', '18', '28'))] if kind == 13 else
                  [('dt_before', 16, 0), ('dt_after', 32, 1)])
        for label, bit, index in clocks:
            values = [r['data'][index] for r in usable if r['flags'] & bit]
            path[label] = dict(span(values), zero=sum(v == 0 for v in values),
                               nonzero=sum(v != 0 for v in values))
        if kind == 11:
            for label, bit, index in (('pending_displacement_before', 4, 5),
                                      ('pending_displacement_after', 8, 8)):
                path[label] = span([math.hypot(*r['data'][index:index + 3])
                                    for r in usable if r['flags'] & bit])
            path['position_delta'] = span([math.dist(r['data'][11:14], r['data'][14:17])
                                            for r in usable if r['flags'] & 12 == 12])
        elif kind == 12:
            for label, bit, index in (('magnitude_before', 2, 2), ('magnitude_after', 4, 3)):
                path[label] = span([r['data'][index] for r in usable if r['flags'] & bit])
        else:
            path['managers'] = sorted({f"{r['object']:x}" for r in usable})
            for label, bit, index in (('gate_before', 128, 1), ('gate_after', 512, 2)):
                path[label] = dict(Counter(str(r['words'][index]) for r in usable if r['flags'] & bit))
            path['sampled_stacks'] = [{'ms': r['ms'], 'rvas': [f'{v:x}' for v in r['words'][4:4 + min(4, r['words'][3])]]}
                                     for r in usable if r['words'][3]]
        paths[name] = path
    return {'time_owner_events': events, 'paths': paths}


def analyze(text, session=None):
    sessions, malformed, commands = {}, [], {}
    for number, line in enumerate(text.splitlines(), 1):
        match = ROW.search(line)
        terminal = END.search(line)
        command = COMMAND.search(line)
        if command:
            fields = {key: int(value) for key, value in re.findall(r'(\w+)=(\d+)', command[1])}
            if fields.get('accepted') == 1 and fields.get('request', 0) > 0:
                commands[fields.get('s')] = fields
        if match:
            values = match.groups()
            sid = int(values[0])
            row = dict(zip(('session', 'kind', 'ms', 'owner', 'rig', 'frame', 'epoch',
                            'flags', 'id', 'object'),
                           (int(v, 16 if i in (3, 7, 8, 9) else 10)
                            for i, v in enumerate(values[:10]))))
            try:
                row['sampleAt'] = int(values[10])
                row['words'] = [int(v) for v in values[11].split(',')]
                row['data'] = [float(v) for v in values[12].split()]
            except ValueError:
                malformed.append(number)
                continue
            sessions.setdefault(sid, {'rows': [], 'ends': []})['rows'].append(row)
        elif terminal:
            sid = int(terminal[1])
            fields = {key: int(value) for key, value in re.findall(r'(\w+)=(\d+)', terminal[2])}
            sessions.setdefault(sid, {'rows': [], 'ends': []})['ends'].append(fields)
        elif 'TUTORIAL TRACE s=' in line or 'TUTORIAL TRACE END s=' in line:
            malformed.append(number)
    issues = []
    if malformed:
        issues.append('Malformed or truncated trace rows at lines ' + ', '.join(map(str, malformed[:10])))
    if not sessions:
        return {'complete': False, 'issues': issues + ['No tutorial recording found.']}
    sid = max(sessions) if session is None else session
    if sid not in sessions:
        return {'complete': False, 'issues': issues + [f'Session {sid} is absent.']}
    chosen = sessions[sid]
    command = commands.get(sid, {})
    flat = command.get('flatPlay') == 1
    rows, ends = chosen['rows'], chosen['ends']
    if len(ends) != 1:
        issues.append('Exactly one terminal receipt is required; an interrupted recording is incomplete.')
    end = ends[0] if len(ends) == 1 else {}
    required = ('accepted', 'dropped', 'truncated', 'start', 'planned', 'ended', 'first', 'last', 'reason')
    if any(key not in end for key in required):
        issues.append('Terminal receipt lacks counts, time bounds or stop reason.')
    else:
        if end['dropped'] or end['truncated']:
            issues.append('Recording dropped records or reached its bound; do not use missing events as negative evidence.')
        if end['accepted'] != len(rows) or len(rows) > 4096:
            issues.append('Recorded row count does not match the terminal receipt.')
        if not 0 < end['planned'] - end['start'] <= 30000 or end['start'] == 0:
            issues.append('Invalid recording deadline.')
        if end['reason'] != 2:
            issues.append('Recording stopped before its normal deadline or the clock moved backwards.')
        elif end['ended'] < end['planned']:
            issues.append('Deadline completion precedes the planned deadline.')
        if rows:
            times = [row['ms'] for row in rows]
            if min(times) != end['first'] or max(times) != end['last']:
                issues.append('Terminal sample span does not match the records.')
            if min(times) < end['start'] or max(times) >= end['planned']:
                issues.append('A record lies outside the armed interval.')
    valid = []
    for row in rows:
        size = {1: 12, 2: 31, 8: 4, 9: 4, 11: 32, 12: 16, 13: 6}.get(row['kind'], 0)
        if (row['kind'] not in range(1, 14) or len(row['words']) != 10 or
                len(row['data']) != size or any(not math.isfinite(v) for v in row['data'])):
            issues.append('Invalid record kind, field count or nonfinite data.')
            continue
        valid.append(row)
    pads = [r for r in valid if r['kind'] == 1 and (r['flags'] & 11) == 11 and
            not r['flags'] & (16 | 32 | 256) and r['words'][9] == 2 and r['owner'] != 0]
    clocks = [r for r in valid if r['kind'] == 2 and r['flags'] & 32 and r['owner'] != 0]
    if any(not r['sampleAt'] or r['sampleAt'] > r['ms'] for r in pads):
        issues.append('A valid raw input snapshot lacks a matching preceding timestamp.')
    idle = [r for r in pads if math.hypot(*r['data'][:2]) < .1]
    left = [r for r in pads if r['data'][0] < -.4]
    right = [r for r in pads if r['data'][0] > .4]
    if not flat and min(len(idle), len(left), len(right)) < 5:
        issues.append('Need valid neutral, left and right stick samples during native gameplay.')
    if flat and (command.get('nativeTimeHooks') != 15 or command.get('nativeMoveHooks') not in (3, 7)):
        issues.append('Flat tutorial capture lacks verified time-owner and native-movement hook coverage.')
    dispatch_covered = bool(command.get('nativeMoveHooks', 0) & 4)
    if any(r['kind'] == 13 for r in valid) and not dispatch_covered:
        issues.append('Dispatch records lack verified dispatcher hook coverage.')
    if len(clocks) < 5:
        issues.append('Insufficient readable native-clock observations.')
    elif 'planned' in end and end['planned'] - max(r['ms'] for r in clocks) > 500:
        issues.append('Readable clock coverage ends more than half a second before the recording deadline.')
    native_moves = [r for r in valid if r['kind'] in (11, 12, 13)]
    control_owners = {(r['owner'], r['rig']) for r in (native_moves if flat else idle + left + right)}
    if len(control_owners) > 1:
        issues.append('Control samples cross actor/rig ownership; compare a single lesson instance.')
    requested = [r for r in pads if math.hypot(*r['data'][:2]) > .4]
    zero_final = sum(math.hypot(*r['data'][8:10]) < 100 for r in requested)
    counts = Counter(r['kind'] for r in valid)
    return {
        'complete': not issues, 'session': sid, 'mode': 'flat' if flat else 'vr',
        'issues': list(dict.fromkeys(issues)), 'command': command,
        'rows': len(rows), 'end': end,
        'coverage': {'neutral_pad': len(idle), 'left_pad': len(left), 'right_pad': len(right),
                     'readable_clock': len(clocks), 'hero_launch': counts[3], 'hero_stop': counts[4],
                     'native_plan': counts[5], 'outcome': counts[6], 'plan_target': counts[7],
                     'scale_created': counts[8], 'scale_unlinked': counts[9], 'scale_reset': counts[10],
                     'native_move': counts[11], 'native_walk_input': counts[12], 'native_dispatch': counts[13],
                     'dispatch_hook_covered': dispatch_covered},
        'observation': {'raw_movement_samples': len(requested), 'zero_final_axes_samples': zero_final,
                        'actors': sorted({f"{r['owner']:x}" for r in pads})},
        'native_observation': native_summary(valid),
        'limits': ['Final controller output is not proof that a native tutorial selector consumed it.',
                   'Flat mode observes native movement; it does not record raw keyboard input.',
                   'An absent scale-creation event may mean the trace was armed after creation.',
                   'Native caller addresses and opaque script context are not a proven lesson identifier.',
                   'A complete capture means intact recording and coverage, not that a fix or exact lesson identity is proven.',
                   'Clock rows are asynchronous observations, not a coherent native tick snapshot.',
                   'Plan targets are attack-plan observations, not idle target highlights.',
                   'Missing native events are inconclusive without verified hook coverage.',
                   'Historical movement mask 3 has no dispatcher coverage; absent dispatch rows are inconclusive.',
                   'Use the actual visible prompt/highlight and ordinary combat log alongside this capture.'],
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path)
    parser.add_argument('--session', type=int)
    args = parser.parse_args()
    result = analyze(args.log.read_text(encoding='utf-8', errors='replace'), args.session)
    print(json.dumps(result, indent=2))
    return 0 if result['complete'] else 2


if __name__ == '__main__':
    raise SystemExit(main())
