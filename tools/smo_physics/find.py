"""Prepare a native search and translate its segment indices back to TSV-TAS-2."""
import argparse
from itertools import groupby
from pathlib import Path
import struct
import subprocess
from unittest.mock import patch

from . import native
from .course import Course
from .dss_scene import library
from .sim import REASONS, control, joint_table


def segments(text, first, last):
    rows, lead, tail = [], [], []
    n = 0
    for line in text.splitlines():
        cells = [v.strip() for v in line.strip().split('\t')]
        if not cells[0].isdigit():
            if n <= first:
                lead.append(line)
            elif n >= last:
                tail.append(line)
            elif line.strip().startswith('/'):
                raise ValueError('directive inside variable input range')
            continue
        count = int(cells[0])
        for dest, duration in ((lead, min(first-n, count)),
                               (tail, min(n+count-last, count))):
            if duration > 0:
                dest.append('\t'.join([str(duration), *cells[1:]]))
        rows.extend([tuple(cells[1:])] * max(0, min(n+count,last)-max(n,first)))
        n += count
    if len(rows) != last-first:
        raise ValueError('input ends early')
    return lead, [(sum(1 for _ in group), row) for row, group in groupby(rows)], tail


def target(obj):
    return (*obj['center'], obj['radius'], obj.get('horizontal', 1.e9), obj.get('sensorY', 0),
            obj.get('minY', -1.e9), int(obj.get('grounded', False)),
            native.ACTIONS.index(obj['action']) if 'action' in obj else -1, int(obj.get('capture', False)))


def prepare(config, source, path, start='default', end=None):
    with patch.object(native, 'library', library):
        c = Course(config, start)
    end = end or c.end
    pads = c.pads(source, end)
    spec, w = c.spec, c.world
    boxes, ground = spec['boxes'], spec['ground']
    for box in reversed(boxes):
        w.index_region(ground, box[:3], box[3:])
    if not c.moving:
        w.keep_frame()
    if w.lib.find_export(w.ptr, str(path).encode(), native.floats(*c.start['state']),
                         native.ACTIONS.index(c.start['action']), w.meshes[ground], len(boxes)):
        raise RuntimeError('scene export failed')
    first, last = c.frame+c.offset, end+c.offset
    text = source.read_text(encoding='utf-8-sig')
    _, runs, _ = segments(text, first, last)
    targets = [*spec.get('milestones', []), spec['goal']]
    joints = joint_table()
    with open(str(path)+'.txt', 'w') as out:
        print(c.frame, w.meshes[ground], len(boxes), len(targets), len(joints)//4, len(runs), file=out)
        print(*c.config, *c.data, *joints, file=out)
        for box in boxes:
            print(*box, file=out)
        for obj in targets:
            print(*target(obj), file=out)
        i = 0
        for duration, _ in runs:
            print(duration, *control(pads[i]), file=out)
            i += duration
    Path(str(path)+'.tsv').write_text(f'{first} {last}\n'+text)
    print(f'{len(runs)} segments, {path.stat().st_size} bytes')


def tsv(path, result):
    bounds, text = Path(str(path)+'.tsv').read_text().split('\n',1)
    lead, runs, tail = segments(text, *map(int, bounds.split()))
    rows = lead.copy()
    words = result.split('|')[1].split()
    if len(words) != len(runs):
        raise ValueError('result has the wrong number of segments')
    for word in words:
        n, stick, keys = map(int, word.split(','))
        fields = [v for v in runs[keys][1] if v and not v.lower().startswith('ls')]
        fields.extend(v for v in runs[stick][1] if v.lower().startswith('ls'))
        rows.append('\t'.join([str(n), *fields]))
    return '\n'.join([*rows, *tail])+'\n'


def verify(exe, config, source, scene, start):
    """Compare every reported update with an independent octree replay."""
    course = Course(config, start)
    bounds, _ = Path(str(scene)+'.tsv').read_text().split('\n', 1)
    _, last = map(int, bounds.split())
    states, reason = course.replay(course.pads(source, last-course.offset))
    result = subprocess.run([exe, scene, 'trace'], capture_output=True, text=True)
    rows = result.stdout.splitlines()
    if result.returncode not in (0, 1) or not rows or len(rows) > len(states):
        raise RuntimeError(result.stderr)
    for f, (line, m) in enumerate(zip(rows, states), course.frame+1):
        at, action, *values = line.split()
        if (int(at) != f or int(action) != m[6] or
                struct.pack('6f', *map(float, values)) != struct.pack('6f', *m[:6])):
            raise AssertionError(f'F{f}: {line} vs {m[:7]}')
    if result.returncode:
        if len(rows) != len(states) or reason == 'ok' or f'reason {REASONS.index(reason)} ' not in result.stderr:
            raise AssertionError(result.stderr)
        print(f'unsupported F{course.frame+1+len(rows)} {reason}')
    elif len(rows) != len(states) and 'stage {0}/{0} '.format(len(course.spec.get('milestones', []))+1) not in result.stderr:
        raise AssertionError(result.stderr)
    print(f'grid/octree {len(rows)}/{len(rows)} frames equal')
    return result.returncode


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    export = commands.add_parser('prepare')
    export.add_argument('course', type=Path)
    export.add_argument('source', type=Path)
    export.add_argument('scene', type=Path)
    export.add_argument('--start', default='default')
    export.add_argument('--end', type=int)
    render = commands.add_parser('tsv')
    render.add_argument('scene', type=Path)
    render.add_argument('result', type=Path)
    check = commands.add_parser('verify')
    for name in ('exe', 'course', 'source', 'scene'):
        check.add_argument(name, type=Path)
    check.add_argument('--start', default='default')
    search = commands.add_parser('search')
    search.add_argument('exe', type=Path)
    search.add_argument('scene', type=Path)
    search.add_argument('chains', type=int)
    search.add_argument('rounds', type=int)
    search.add_argument('seed', type=int)
    args = parser.parse_args()
    if args.command == 'prepare':
        prepare(args.course, args.source, args.scene, args.start, args.end)
    elif args.command == 'search':
        run = subprocess.run([args.exe, args.scene, 'search', str(args.chains), str(args.rounds), str(args.seed)],
                             stdout=subprocess.PIPE, text=True)
        if run.returncode:
            raise SystemExit(run.returncode)
        print(tsv(args.scene, run.stdout), end='')
    elif args.command == 'verify':
        raise SystemExit(verify(args.exe, args.course, args.source, args.scene, args.start))
    else:
        print(tsv(args.scene, args.result.read_text().splitlines()[0]), end='')


if __name__ == '__main__':
    main()
