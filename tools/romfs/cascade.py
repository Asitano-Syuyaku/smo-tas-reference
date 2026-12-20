"""SMO 1.3.0 滝の国の静的地形。座標はすべて world 座標。"""
import argparse
import csv
import json
import sys
import struct
from pathlib import Path

import numpy as np

if __package__:
    from .szs import Byml, sarc, yaz0
else:
    from szs import Byml, sarc, yaz0


def prisms(data):
    """KCL 0x0202 の各 inner model を (三角形, 法線, triIndex) で返す。"""
    version, _, table, count = struct.unpack_from('<4I', data)
    if version != 0x202:
        raise ValueError('expected KCL 0x0202')
    for off in np.frombuffer(data, '<u4', count, table).tolist():
        p, n, t, end = struct.unpack_from('<4I', data, off)
        if not (p <= n <= t <= end <= len(data) - off) or (end-t) % 20:
            raise ValueError('invalid prism offsets')
        points = np.frombuffer(data, '<3f', (n-p)//12, off+p)
        normals = np.frombuffer(data, '<3f', (t-n)//12, off+n)
        records = np.frombuffer(data, '<f4,(6,)u2,<u4', (end-t)//20, off+t)
        idx = records['f1']
        base = points[idx[:, 0]].astype(float)
        face, e1, e2, e3 = normals[idx[:, 1:5]].astype(float).transpose(1, 0, 2)
        verts = [base]
        for edge in (e2, e1):
            ray = np.cross(edge, face)
            denom = np.sum(ray*e3, axis=1)
            if np.any(abs(denom) < 1e-10):
                raise ValueError('degenerate prism')
            verts.append(base + ray * (records['f0']/denom)[:, None])
        yield np.stack(verts, axis=1), face, records['f2']


def terrain(romfs):
    """scenario 5 で使う Ground000 の配置を読み、重複する prism を除く。"""
    def read(path, key):
        return sarc(yaz0((Path(romfs) / (path+'.szs')).read_bytes()))[key]

    name = 'WaterfallWorldHomeGround000'
    stage = 'WaterfallWorldHomeStageMap'
    scene = Byml(read('StageData/'+stage, stage+'.byml')).load()[4]
    obj, = [o for o in scene['ObjectList'] if o.get('UnitConfigName') == name]
    if any(obj['Rotate'].values()) or set(obj['Scale'].values()) != {1}:
        raise ValueError('unexpected ground transform')
    shift = np.array([obj['Translate'][k] for k in 'XYZ'])
    mesh = read('ObjectData/'+name, name+'.kcl')
    triangles, normals, ids = map(np.concatenate, zip(*prisms(mesh)))
    _, take = np.unique(ids, return_index=True)
    return triangles[take]+shift, normals[take], ids[take]


def raycast(mesh, origin, direction, length=3000):
    """LunaKit Prims の可視化に対応する幾何レイ。表面のみ。"""
    t, n, ids = mesh
    d = np.asarray(direction, float)
    if np.linalg.norm(d) == 0:
        raise ValueError("zero direction")
    d = d / np.linalg.norm(d)
    e, f = t[:, 1]-t[:, 0], t[:, 2]-t[:, 0]
    h = np.cross(d, f)
    dot = lambda a, b: np.sum(a*b, axis=1)
    det = dot(e, h)
    inv = np.divide(1., det, where=abs(det)>1e-9, out=np.zeros_like(det))
    s = np.asarray(origin)-t[:, 0]
    u = inv*dot(s, h)
    q = np.cross(s, e)
    v = inv*dot(q, d)
    dist = inv*dot(f, q)
    valid = np.flatnonzero((abs(det)>1e-9) & (n@d<0) & (u>=0) & (v>=0) &
                           (u+v<=1) & (dist>=0) & (dist<=length))
    if not len(valid):
        return None
    j = valid[dist[valid].argmin()]
    return int(ids[j]), origin + dist[j]*d, n[j]


def direction(angle):
    a = np.radians(angle)
    return np.array([np.sin(a), 0., np.cos(a)])


def contacts(mesh, pos, facing):
    """Prims の2本と足の3本を別々に返す。角度は +Z 基準の Facing。"""
    down = [0., -1., 0.]
    start = np.asarray(pos) + [0, 30, 0]
    yield 'down', raycast(mesh, start, down)
    yield 'front', raycast(mesh, start, direction(facing))
    for offset in (0, 120, 240):
        leg = pos + 30*direction(facing+offset) + [0, 40, 0]
        yield f'leg{offset}', raycast(mesh, leg, down, 60)


def sphere_depth(mesh, center, radius=55):
    """球と三角形の最大重なり。面内部への垂線と3辺上の最近点を比較。"""
    t, n, ids = mesh
    near = ((t.min(1) <= center+radius) & (t.max(1) >= center-radius)).all(1)
    if not near.any():
        return None, 0.
    t, n, ids = t[near], n[near], ids[near]
    edges = np.roll(t, -1, axis=1)-t
    rel = center-t
    along = (edges*rel).sum(2)/(edges*edges).sum(2)
    dist = np.linalg.norm(rel-edges*along.clip(0, 1)[:, :, None], axis=2).min(1)
    signs = (np.cross(edges, rel)*n[:, None]).sum(2)
    inside = (signs >= 0).all(1) | (signs <= 0).all(1)
    plane = abs((rel[:, 0]*n).sum(1))/np.linalg.norm(n, axis=1)
    dist = np.where(inside, plane, dist)
    j = dist.argmin()
    if dist[j] >= radius:
        return None, 0.
    return int(ids[j]), radius-dist[j]


def overlaps(mesh, pos):
    for dy in (65, 105):
        yield from sphere_depth(mesh, np.asarray(pos)+[0, dy, 0])


def search(mesh, center, radius, angles, speeds, heights, step, facing_delta=0):
    """SJの踏切位置を逆算。各三角形上のXZ格子×角度×速度×踏切Yを探索する。"""
    t, n, ids = mesh
    low = np.asarray(center)-radius
    high = np.asarray(center)+radius
    bounds = t[:, :, [0, 2]]
    margin = 85 + 14*max(speeds)
    near = ((bounds.min(1) <= high+margin) & (bounds.max(1) >= low-margin)).all(1)
    local = t[near], n[near], ids[near]
    angles = np.asarray(angles)
    for tri, normal, idx in zip(*local):
        if normal[1] < .5:
            continue
        flat = tri[:, [0, 2]]
        lo = np.maximum(low, flat.min(0))
        hi = np.minimum(high, flat.max(0))
        if (lo>hi).any():
            continue
        x, z = np.mgrid[lo[0]:hi[0]:step, lo[1]:hi[1]:step]
        points = np.column_stack((x.ravel(), z.ravel()))
        uv = (points-flat[0]) @ np.linalg.inv(flat[1:]-flat[0])
        points = points[(uv.min(1)>=0) & (uv.sum(1)<=1)]
        y = tri[0, 1] - (points-flat[0])@normal[[0, 2]]/normal[1]
        for speed in speeds:
            # 最初の接触で離れる方向、次の1fで同じ面の法線方向速度が非正になる仮説。
            vel = speed*np.stack((np.sin(np.radians(angles)), np.cos(np.radians(angles))), axis=1)
            ascent = -(vel@normal[[0, 2]])/normal[1]
            for frame in range(1, 15):
                vy = 21 - 1.5*(frame-1)
                eligible = np.flatnonzero((ascent < vy) & (ascent >= vy-1.5))
                if not len(eligible):
                    continue
                rise = frame*(21-.75*(frame-1))
                for height in heights:
                    # 上昇中に面が足元より上にある場合だけ。脚の上端は足元+40。
                    gap = y-height-rise
                    for j in np.flatnonzero((gap >= 0) & (gap <= 40)):
                        for a in eligible:
                            for offset in (0, 120, 240):
                                toe = direction(angles[a]+facing_delta+offset)[[0, 2]]*30
                                foot = points[j]-toe
                                start = foot-frame*vel[a]
                                yield (int(idx), frame, start[0], height, start[1], angles[a],
                                       speed, offset, foot[0], y[j], foot[1], gap[j],
                                       np.linalg.norm(foot-center),
                                       *overlaps(local, [foot[0], height+rise, foot[1]]),
                                       *overlaps(local, [start[0], height, start[1]]))


def probe(mesh, sample, writer):
    pos = np.array([sample['qt'+key] for key in 'xyz'])
    vel = np.array([sample['qt'+key] for key in 'uvw'])
    spheres = list(overlaps(mesh, pos))
    for label, hit in contacts(mesh, pos, sample['qta']):
        if hit is None:
            writer.writerow([sample['qtf'], label] + ['']*9 + spheres)
            continue
        idx, point, normal = hit
        writer.writerow([sample['qtf'], label, idx, *point, *normal,
                         point[1]-pos[1], normal@vel, *spheres])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('romfs', type=Path)
    commands = parser.add_subparsers(dest='mode', required=True)
    check = commands.add_parser('probe', help='LunaKit watch JSON のレイ交点')
    check.add_argument('trace', type=Path)
    check.add_argument('frames', type=int, nargs='+')
    grid = commands.add_parser('search', help='指定地点周辺のSJ踏切候補をCSV出力')
    grid.add_argument('--center', nargs=2, type=float, default=[10173.074, 2509.394])
    grid.add_argument('--radius', type=float, default=80)
    grid.add_argument('--step', type=float, default=2)
    grid.add_argument('--angles', type=float, nargs='+', default=range(230, 256))
    grid.add_argument('--speeds', type=float, nargs='+', default=[23.8, 24])
    grid.add_argument('--heights', type=float, nargs='+', default=[444, 452])
    grid.add_argument('--facing-delta', type=float, default=0)
    args = parser.parse_args()
    writer = csv.writer(sys.stdout)
    if args.mode == 'probe':
        samples = {s['qtf']: s for s in json.loads(args.trace.read_text())}
        if set(args.frames)-samples.keys():
            parser.error('missing frames in trace')
        mesh = terrain(args.romfs)
        writer.writerow('frame ray id x y z nx ny nz gap vn body_id body_depth head_id head_depth'.split())
        for frame in args.frames:
            probe(mesh, samples[frame], writer)
    else:
        if (not np.isfinite([*args.center, args.radius, args.step, *args.angles,
                             *args.speeds, *args.heights, args.facing_delta]).all()
                or min(args.radius, args.step, *args.speeds) <= 0):
            parser.error('expected finite values and positive radius, step and speeds')
        mesh = terrain(args.romfs)
        writer.writerow('id frame start_x start_y start_z angle speed leg x surface_y z gap dist_xz body_id body_depth head_id head_depth start_body_id start_body_depth start_head_id start_head_depth'.split())
        writer.writerows(search(mesh, args.center, args.radius, args.angles, args.speeds,
                                args.heights, args.step, args.facing_delta))


if __name__ == '__main__':
    main()
