"""実測と試走入力を空ディレクトリへ展開。--romfs 指定時だけ作業用の地形を生成。"""
import argparse
import gzip
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parent


def load():
    return json.loads(gzip.decompress((ROOT/'trials.json.gz').read_bytes()))


def caches(root, output):
    import numpy as np
    sys.path.insert(0, str(ROOT.parents[1]))
    from tools.romfs import cascade, kfr
    t, n, i = cascade.terrain(root)
    for name, low, high in [
        ('patch', [9900, 390, 2200], [10500, 600, 2700]),
        ('simmesh', [9050, 350, 1150], [10500, 1100, 2750]),
    ]:
        q = ((t.max(1) >= low) & (t.min(1) <= high)).all(1)
        np.savez(output/name, t=t[q], n=n[q], i=i[q])
    np.save(output/'tops.npy', kfr.platforms(root))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--romfs', type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if any(args.output.iterdir()):
        parser.error('output must be empty')
    records = load()
    for name, obj in records.items():
        if not re.fullmatch(r'[A-Za-z0-9_.-]+\.(json|tsv|xml|frames|csv)', name):
            raise ValueError(name)
        if name.startswith('grid'):
            (args.output/'pub').mkdir(exist_ok=True)
            name = 'pub/'+name
        with (args.output/name).open('x') as stream:
            stream.write(json.dumps(obj) if isinstance(obj, list) else obj)
    if args.romfs:
        caches(args.romfs, args.output)
    print(len(records), 'files')


if __name__ == '__main__':
    main()
