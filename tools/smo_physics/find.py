"""Prepare a native search and translate its segment indices back to TSV-TAS-2."""
import argparse
import os
from itertools import groupby
from pathlib import Path
import struct
import subprocess
from unittest.mock import patch

from . import native
from .course import Course, target
from .dss_scene import library
from .roll_cleanup import compact, simplify
from .sim import REASONS, control, joint_table


def segments(text, first, last, longest):
    """Split long runs for the native model. The line search may subdivide a landing."""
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
    runs = []
    for row, group in groupby(rows):
        n = sum(1 for _ in group)
        runs.extend((min(longest, n-i), row) for i in range(0, n, longest))
    return lead, runs, tail


def dial(row):
    """Degrees and radius of ls(radius; degrees). Radius 0 is neutral, -2 an absolute lsx pair."""
    stick = [v for v in row if v.lower().startswith('ls')]
    if not stick:
        return 0, 0
    if stick[0].lower().startswith('lsx'):
        return 0, -2
    values = [float(v) for v in stick[0][3:-1].split(';')]
    return values[-1], values[0] if len(values) == 2 else 1


def absolute_stick(lead, camera_yaw):
    """Only the last directive before the variable interval controls its sticks."""
    for line in reversed(lead):
        if line.split() == ['/absStick', 'on']:
            return True
        if line.split() == ['/absStick', 'off']:
            break
    return camera_yaw == 180


def prepare(config, source, path, start='default', end=None, longest=8):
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
    lead, runs, _ = segments(text, first, last, longest)
    absolute = absolute_stick(lead, spec.get('camera_yaw'))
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
        for duration, row in runs:
            print(duration, *control(pads[i]), *(dial(row) if absolute else (0, -1)), file=out)
            i += duration
    Path(str(path)+'.tsv').write_text(f'{first} {last} {longest}\n'+text)
    print(f'{len(runs)} segments, {path.stat().st_size} bytes')


def tsv(path, result):
    bounds, text = Path(str(path)+'.tsv').read_text().split('\n',1)
    lead, runs, tail = segments(text, *map(int, bounds.split()))
    rows = lead.copy()
    words = [tuple(map(int, word.split(','))) for word in result.split('|')[1].split()]
    if any(len(part) not in (4, 6) for part in words):
        raise ValueError('invalid search segment')
    if len(words) != len(runs) or any(len(part) == 6 for part in words):
        # Line and exact modes may split a prepared hold, but must preserve the order
        # and total length of every recorded stick, including neutral inputs.
        spans = [(stick, sum(part[0] for part in group))
                 for stick, group in groupby(words, key=lambda part: part[1])]
        if spans != [(i, n) for i, (n, _) in enumerate(runs)]:
            raise ValueError('result does not cover the prepared segments')
    for n, stick, keys, angle, *axes in words:
        if n < 1 or not 0 <= stick < len(runs) or not 0 <= keys < len(runs) or not -1 <= angle < 3600:
            raise ValueError('invalid search segment')
        fields = [v for v in runs[keys][1] if v and not v.lower().startswith('ls')]
        if axes:
            if angle != -1 or any(abs(value) > 32767 for value in axes):
                raise ValueError('invalid exact stick')
            fields.append(f'lsx({axes[0]};{axes[1]})')
        elif angle >= 0:
            radius = dial(runs[stick][1])[1]
            fields.append(f'ls({angle/10:g})' if radius in (0, 1) else f'ls({radius};{angle/10:g})')
        else:
            fields.extend(compact(v) for v in runs[stick][1] if v.lower().startswith('ls'))
        rows.append('\t'.join([str(n), *fields]))
    return '\n'.join([*rows, *tail])+'\n'


def verify(exe, config, source, scene, start):
    """Compare every reported update with an independent octree replay."""
    # Keep the independent check on the full Cappy triangle list.
    with patch.dict(os.environ, SMO_LINEAR_CAP='1'):
        course = Course(config, start)
    bounds, _ = Path(str(scene)+'.tsv').read_text().split('\n', 1)
    _, last, _ = map(int, bounds.split())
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
    export.add_argument('--longest', type=int, default=8)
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
    search.add_argument('--mode', choices=('line', 'legacy'), help='line respects held sticks (default), legacy uses random edits')
    search.add_argument('waves', nargs='?', default='1', help='how many, or seconds as 60s')
    clean = commands.add_parser('clean', help='simplify airborne Roll inputs in an existing TSV')
    clean.add_argument('course', type=Path)
    clean.add_argument('source', type=Path)
    for command in (clean, render, search):
        if command != clean:
            command.add_argument('--clean-roll', type=Path, dest='course', metavar='COURSE')
        command.add_argument('--start', default='default')
        command.add_argument('--end', type=int)
        command.add_argument('--watch', type=Path)
    exact = commands.add_parser('exact', help='enumerate every integer stick on a fixed-strength arc')
    exact.add_argument('exe', type=Path)
    exact.add_argument('scene', type=Path)
    exact.add_argument('frame', type=int, help='first course frame to edit')
    exact.add_argument('--through', type=int, help='hold the same stick through this frame (inclusive)')
    exact.add_argument('--angles', nargs=2, type=float, default=(0, 360), metavar=('FROM','TO'),
                       help='inclusive angles in degrees, crossing zero when FROM > TO (default: full circle)')
    exact.add_argument('--radius', type=float, help='strength in (0,1], defaults to the recorded ls strength')
    args = parser.parse_args()
    if args.command in ('search', 'tsv') and not args.course and (args.watch or args.end or args.start != 'default'):
        parser.error('--watch, --start and --end require --clean-roll COURSE')
    if args.command == 'prepare':
        return prepare(args.course, args.source, args.scene, args.start, args.end, args.longest)
    elif args.command == 'exact':
        last = args.frame if args.through is None else args.through
        command = [args.exe, args.scene, 'exact', str(args.frame), str(last), *map(str, args.angles)]
        if args.radius is not None:
            command.append(str(args.radius))
        run = subprocess.run(command, stdout=subprocess.PIPE, text=True)
        if run.returncode:
            raise SystemExit(run.returncode)
        print(tsv(args.scene, run.stdout.splitlines()[0]), end='')
        return
    elif args.command == 'search':
        run = subprocess.run([args.exe, args.scene, 'search', str(args.chains), str(args.rounds), str(args.seed),
                              str(args.waves)],
                             stdout=subprocess.PIPE, text=True,
                             env=dict(os.environ, SMO_SEARCH_MODE=args.mode) if args.mode else None)
        if run.returncode:
            raise SystemExit(run.returncode)
        text = tsv(args.scene, run.stdout.splitlines()[0])
    elif args.command == 'verify':
        raise SystemExit(verify(args.exe, args.course, args.source, args.scene, args.start))
    elif args.command == 'clean':
        text = args.source.read_bytes().decode('utf-8')
    else:
        text = tsv(args.scene, args.result.read_text().splitlines()[0])
    if args.course:
        text = simplify(Course(args.course, args.start), text, args.end, args.watch)
    print(text, end='')


if __name__ == '__main__':
    main()
