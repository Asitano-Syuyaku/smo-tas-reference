"""Rebuild measured inputs or export one unverified search result."""
import argparse
import csv
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def build(name, candidate=None):
    ref = name.startswith('v')
    rc = 395 if ref else int(name[1:]) if name.startswith('m') else 417
    angle = int(name[1:]) if name.startswith('p') else 151
    air = int(name[1:]) if ref else 70
    src = (ROOT.parent/'results/air133-rock666-tj668.tsv').read_text().splitlines()
    lines = src[:300] + [line.replace('lsx(-21255; 24937)', 'ls(139)')
                         for line in src[300:min(rc+1, 413)]]
    lines += ['/speed 3', '/absStick on'] + ['1\tzl\tls(142)'] * (rc-412)
    lines += ['1\tzl\tm-rr', f'1\ty\tb\tzl\tls({angle})', f'1\ty\tzl\tls({angle-90})']

    def add(count, buttons, direction):
        if count < 0:
            raise ValueError("input overlap")
        if count:
            lines.append(f'{count}\t{buttons}\tls({direction})')

    add(2 if ref else 6, 'y', angle)
    add(11 if ref else 1, 'y\tb', angle)
    add(34 if ref else 23, 'y', angle)
    if candidate:
        hold, sj, tj, turn, air = (int(candidate[key]) for key in
                                   ('sj_B', 'sj_input', 'tj_input', 'sj_angle', 'tj_angle'))
        if sj != (445 if ref else rc+33):
            raise ValueError("SJ start does not match seed")
        add(1, 'y\tb', angle)
        add(hold-1, 'y\tb', turn)
        before = max(0, int(candidate['turn_from']) - sj - hold)
        add(before, 'y', angle)
        add(tj-sj-hold-before, 'y', turn)
    else:
        add(3 if ref else 1, 'y\tb', angle)
        add(21, 'y', angle)
    remaining = 75 if ref else 72
    if candidate and 'turn_input' in candidate:
        ticks = int(candidate['turn_input']) - tj
        if not 0 < ticks < remaining:
            raise ValueError("TJ stick change outside flight")
        add(ticks, 'b', air)
        air = int(candidate['end_angle'])
        remaining -= ticks
    add(remaining, 'b', air)
    return '\n'.join(lines + ['/speed 1', '/absStick off', '1']) + '\n'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path)
    parser.add_argument('--grid', type=Path)
    parser.add_argument('--count', type=int, default=1)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    if args.grid:
        seen = set()
        with args.grid.open() as f:
            for row in csv.DictReader(f):
                script = build(row['seed'], row)
                if script in seen:
                    continue
                seen.add(script)
                (args.out/f'cloud{len(seen):04}.tsv').write_text(script)
                if len(seen) >= args.count:
                    break
    else:
        with (ROOT/'watch.csv').open() as f:
            for name in sorted({r['run'] for r in csv.DictReader(f)}):
                (args.out/f'{name}.tsv').write_text(build(name))
