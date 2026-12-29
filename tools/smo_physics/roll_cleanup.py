"""Simplify airborne Roll sticks, keeping the original replay as the acceptance test."""
from bisect import bisect_left
import csv
from itertools import groupby
import math
from pathlib import Path
import re
import sys

from .inputs import window
from .native import ACTIONS

ROLL = ACTIONS.index('Roll')
LEFT = re.compile(r'lsx?\([^()]*\)', re.I)


def compact(token):
    """Shorten polar angles only when TSV-TAS-2 truncates both axes identically."""
    if not token.lower().startswith('ls('):
        return token
    prefix, _, value = token[3:-1].rpartition(';')
    radius = float(prefix) if prefix else 1.
    angle = float(value)
    if len(value.strip().partition('.')[2]) <= 4:
        return token

    def axes(degrees):
        a = math.radians(degrees)
        return int(32767*radius*math.cos(a)), int(32767*radius*math.sin(a))

    original = axes(angle)
    for places in range(5):
        step = 10**places
        near = round(angle*step)
        for i in (near, near+1 if near < angle*step else near-1):
            if axes(i/step) == original:
                start = prefix+';' if prefix else ''
                return f'ls({start}{i/step:.{places}f})'
    return token


def sticks(text, first, last):
    """Only expand the requested inclusive, 1-based slice of the input."""
    pos = 1
    result = []
    for line in text.splitlines():
        fields = line.lstrip('\ufeff').strip().split('\t')
        if not fields[0].isdigit():
            continue
        end = pos+int(fields[0])
        n = min(end, last+1)-max(first, pos)
        if n > 0:
            result.extend([next((t.strip() for t in fields[1:] if LEFT.fullmatch(t.strip())), '')]*n)
        pos = end
        if pos > last:
            break
    if len(result) != last-first+1:
        raise ValueError('cannot align TSV durations with replay')
    return result


def render(text, replacements):
    """Split duration rows at edits. Preserve directives, comments, unused columns and line endings."""
    pos = 1
    keys = sorted(replacements)
    output = []
    previous = None
    for line in text.splitlines(keepends=True):
        body = line.rstrip('\r\n')
        eol = line[len(body):]
        cells = body.lstrip('\ufeff').split('\t')
        if not cells[0].strip().isdigit():
            output.append(line)
            previous = None
            continue
        end = pos+int(cells[0])
        lo, hi = bisect_left(keys, pos), bisect_left(keys, end)
        if lo == hi:
            output.append(line)
            previous = None
        else:
            if body.startswith('\ufeff'):
                output.append('\ufeff')
            index = next((i for i, t in enumerate(cells) if LEFT.fullmatch(t.strip())), len(cells))
            # Only expand edited frames, even on long holds in the lead-in.
            cuts = sorted({pos, end, *keys[lo:hi], *(k+1 for k in keys[lo:hi])})
            for start, stop in zip(cuts, cuts[1:]):
                token = replacements.get(start)
                row = cells.copy()
                if token is not None:
                    row[index:index+1] = [token] if token else []
                duration = stop-start
                if token is not None and previous == row[1:]:
                    duration += int(output.pop().split('\t', 1)[0])
                previous = row[1:] if token is not None else None
                row[0] = str(duration)
                output.append('\t'.join(row)+(eol or '\n'))
            if not eol:
                output[-1] = output[-1].rstrip('\n')
        pos = end
    return ''.join(output)


def watch_air(path):
    """Conservative extra filter for recorded Rolling frames with ballistic motion."""
    with Path(path).open(encoding='utf-8-sig') as f:
        rows = {int(r['frame']): r for r in csv.DictReader(f)}
    good = set()
    for frame, row in rows.items():
        prev = rows.get(frame-1)
        if not prev or row['state'] != 'Rolling' or prev['state'] != 'Rolling':
            continue
        if (all(float(row[k]) == float(prev[k]) for k in ('vx', 'vz'))
                and abs(float(row['vy'])-float(prev['vy'])+1.5) < .0001):
            good.add(frame)
    return good


def simplify(course, text, end=None, watch=None):
    """Hold or neutralize the left stick between contacts. Validate the entire replay after each edit."""
    first = course.frame+1+course.offset
    last = (course.end if end is None else end)+course.offset
    if last > course.end+course.offset:
        raise ValueError('end exceeds course range')

    def replay(source):
        pads = list(window(source.splitlines(), first, last, course.spec.get('camera_yaw')))
        states, reason = course.replay(pads, detail=True)
        return pads, states, reason

    pads, states, reason = replay(text)
    if reason != 'ok':
        raise ValueError(f'unsupported F{course.frame+len(states)+1}: {reason}; set --end to the last supported frame')
    original = sticks(text, first, last)
    edits = {first+i: short for i, token in enumerate(original)
             if not pads[i].motion and (short := compact(token)) != token}
    recorded = watch_air(watch) if watch else None

    def airborne(i):
        row = states[i]
        return row[6] == ROLL and not row[-1] and (recorded is None or course.frame+1+i in recorded)

    def cost(seq):
        pairs = list(zip(seq, seq[1:]))
        return (sum(a != b for a, b in pairs),
                sum(abs(math.atan2((a.conjugate()*b).imag, (a.conjugate()*b).real))
                    for a, b in pairs if a and b))

    changed = saved = 0
    for air, frames in groupby(range(len(states)), airborne):
        if not air:
            continue
        group = list(frames)
        # Keep the first airborne frame and the first contact unchanged.
        a, b = group[0]+1, group[-1]+1
        if a >= b or b == len(states) or any(
                t.startswith('m-') for pad in pads[a:b] for t in pad.motion):
            continue
        raw = [p.raw for p in pads[a-1:b+1]]
        before = cost(raw)
        choices = [(compact(original[a-1]), raw[0]), ('', 0j)]
        for token, axis in choices:
            after = cost([raw[0]]+[axis]*(b-a)+[raw[-1]])
            if after >= before:
                continue
            candidate = edits | {first+i: token for i in range(a, b)}
            _, trace, why = replay(render(text, candidate))
            if why == reason and trace == states:
                edits = candidate
                changed += sum(v != axis for v in raw[1:-1])
                saved += before[0]-after[0]
                break

    result = render(text, edits)
    _, trace, why = replay(result)
    if why != reason or trace != states:
        raise ValueError('simplified TSV failed final replay')
    print(f'F{course.frame+1}–{course.frame+len(states)}: {changed} Roll frames changed, '
          f'{saved} fewer stick changes, {len(trace)} matching frames', file=sys.stderr)
    return result
