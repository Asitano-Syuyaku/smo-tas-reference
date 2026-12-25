"""2DSS のモデル用に、月の国の地下の壁の部品 014〜021 と、手前の床と右の岩(倒れた柱の橋)の当たり判定を1つのファイルにする。romfs の場所と配置の表は引数で渡す。"""
import csv
import struct
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.romfs.cascade import prisms  # noqa: E402
from tools.romfs.szs import sarc, yaz0  # noqa: E402

ROT = np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]], float)   # 部品のあるゾーンは Y 回り 90°


def main(romfs, placement, out):
    parts, seen = [], set()
    for r in csv.DictReader(open(placement), delimiter='\t'):
        n = r['UnitConfigName']
        bridge = n == 'MoonBasementPillarBridge'          # 岩を壊すと倒れてくる橋。Bridge.kcl だけが倒れた後の形
        if not bridge and ('BasementKeyMoveParts0' not in n or not 14 <= int(n[-3:]) <= 21 or float(r['parentY']) < 0) or r['ObjId'] in seen:
            continue
        seen.add(r['ObjId'])
        kcl = sarc(yaz0((Path(romfs) / 'ObjectData' / (n + '.szs')).read_bytes()))['Bridge.kcl' if bridge else n + '.kcl']   # Collision2D.kcl は2D用
        pos = np.array([float(r['parent' + c]) for c in 'XYZ'])
        tri = np.concatenate([t for t, _, _ in prisms(kcl)]).reshape(-1, 3) @ ROT.T + pos
        c = (tri.min(0) + tri.max(0)) / 2
        parts.append((n, pos, c, np.linalg.norm(tri - c, axis=1).max(), kcl))
    with open(out, 'wb') as f:
        f.write(struct.pack('<I', len(parts)))
        for n, pos, c, rad, kcl in parts:
            f.write(n.encode().ljust(64, b'\0') + struct.pack('<3f9f3ffI', *pos, *ROT.ravel(), *c, rad, len(kcl)) + kcl)
    print(len(parts), '部品')


if __name__ == '__main__':
    main(*sys.argv[1:4])
