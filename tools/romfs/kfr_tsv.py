"""KFR の実測候補を、冒頭の通常入力を維持した試走用 TSV にする。"""
import argparse
import csv
import re
from pathlib import Path

ANGLE = re.compile(r'ls\((?:[0-9.]+;)?(-?[0-9.]+)\)')


def split_script(text):
    prefix, separator, body = text.partition('/absStick on\n')
    count = sum(int(line.split()[0]) for line in prefix.splitlines()
                if line and line[0].isdigit())
    if count != 411 or not separator:
        raise ValueError('expected /absStick on at 412F')
    frames = {}
    for line in body.splitlines():
        if line.startswith('/speed ') or not line:
            continue
        duration, _, values = line.partition('\t')
        for _ in range(int(duration)):
            count += 1
            frames[count] = values
    return prefix+separator, frames


def blend(a, b, w):
    if a == b:
        return a
    x, y = ANGLE.search(a), ANGLE.search(b)
    if not x or not y or (a[:x.start(1)], a[x.end(1):]) != (b[:y.start(1)], b[y.end(1):]):
        raise ValueError('only stick angles can differ between the two scripts')
    delta = (float(y[1])-float(x[1])+180) % 360-180
    angle = (float(x[1])+delta*w) % 360
    return a[:x.start(1)]+f'{angle:.6f}'+a[x.end(1):]


def render(row, left, right):
    if row['mode'] != 'measured-v19':
        raise ValueError('use --measured --v19 for TSV export')
    prefix, a = split_script(left)
    other, b = split_script(right)
    if prefix != other:
        raise ValueError('different inputs before 412F')
    sj, tj, switch = map(int, (row['sj'], row['tj'], row['switch']))
    w = float(row['weight'])
    if not (0 <= w <= 1 and 1 <= switch <= 33 and 412 < sj < tj-1):
        raise ValueError('invalid candidate')
    frames = [blend(a[f], b[f], w) for f in range(412, sj+2)]
    if 'b' not in frames[-2].split() or 'b' in frames[-1].split():
        raise ValueError('expected SJ 1F')
    # SJ空中は固定、TJのBは8F。V19の2つの角度を推定進行角に合わせて回す。
    stick = frames[-1]
    if not ANGLE.fullmatch(stick):
        raise ValueError('expected SJ air stick')
    frames += [stick]*(tj-sj-2) + ['b\t'+stick]
    heading = float(row['heading'])
    for f in range(1, 34):
        angle = (heading+(-17.5 if f <= switch else -180)) % 360
        frames.append(('b\t' if f <= 7 else '')+f'ls({angle:.2f})')
    frames += ['ls(0.11;226)']*2 + ['ls(0.11;267.1)']*2 + ['ls(0.11;325.12)']*2
    frames += ['ls(133.1)', 'ls(0.11;133.1)', 'zl\tls(133.1)', 'zl\ty', 'zl']
    return prefix+''.join('1\t'+value+'\n' for value in frames)+'/speed 1\n'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv', type=Path)
    parser.add_argument('row', type=int, help='データ行番号、1始まり')
    parser.add_argument('scripts', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    with args.csv.open() as f:
        row = next((r for i, r in enumerate(csv.DictReader(f), 1) if i == args.row), None)
    if not row:
        parser.error('row not found')
    sources = [(args.scripts/(Path(row[k]).name+'.tsv')).read_text()
               for k in ('from_log', 'to_log')]
    output = render(row, *sources)
    with args.output.open('x') as f:
        f.write(output)


if __name__ == '__main__':
    main()
