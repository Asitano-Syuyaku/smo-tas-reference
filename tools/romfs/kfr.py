"""KFRCascade5 の実測プレフィックスから SJ と TJ を CPU で一括試算する。"""
import argparse
import csv
import json
import sys
from pathlib import Path

import numpy as np

if __package__:
    from . import cascade
else:
    import cascade


def platforms(root):
    """シナリオ5、破壊前の足場の上面。"""
    def read(folder, name, ext):
        data = (root / folder / (name+'.szs')).read_bytes()
        return cascade.sarc(cascade.yaz0(data))[name+ext]

    scene = cascade.Byml(read('StageData', 'WaterfallWorldHomeStageMap', '.byml')).load()[4]
    name = 'WaterfallWorldBreakParts006'
    t, n, _ = map(np.concatenate, zip(*cascade.prisms(read('ObjectData', name, '.kcl'))))
    top = t[n[:, 1] > .999]
    result = []
    for o in scene['ObjectList']:
        if o.get('UnitConfigName') != name:
            continue
        xyz = np.array([o['Translate'][k] for k in 'XYZ'])
        if not (8500 < xyz[0] < 9600 and 1000 < xyz[2] < 2200):
            continue
        if o['Rotate']['X'] or o['Rotate']['Z'] or set(o['Scale'].values()) != {1}:
            raise ValueError('unexpected platform transform')
        a = np.radians(o['Rotate']['Y'])
        c, s = np.cos(a), np.sin(a)
        result.append(top @ [[c, 0, -s], [0, 1, 0], [s, 0, c]] + xyz)
    return np.concatenate(result)


def trace(path):
    return {r['qtf']: np.array([r['qt'+k] for k in 'xyzuvwa'], float)
            for r in json.loads(path.read_text())}


def unit(a):
    a = np.radians(a)
    return np.stack((np.sin(a), np.zeros_like(a), np.cos(a)), axis=-1)


def feet(p, yaw):
    return p[:, None] + 30*unit(yaw[:, None] + [0, 120, 240])


def matches(points, tri):
    """XZ 包含判定。外接矩形で候補を減らしてから重心座標を調べる。"""
    x, z = points[:, 0], points[:, 2]
    lo, hi = tri.min(0), tri.max(0)
    k = np.flatnonzero((x >= lo[0]) & (x <= hi[0]) & (z >= lo[2]) & (z <= hi[2]))
    if not k.size:
        return k
    basis = (tri[1:]-tri[0])[:, [0, 2]]
    uv = (points[k]-tri[0])[:, [0, 2]] @ np.linalg.inv(basis)
    return k[(uv.min(1) >= -1e-7) & (uv.sum(1) <= 1.0000001)]


def floor_hits(mesh, p, yaw):
    """3本のうち最も深い床の押し出し。平面との符号付き距離で比較。"""
    rays = feet(p, yaw).reshape(-1, 3)
    depth = np.zeros(len(p))
    face = np.full(len(p), -1, int)
    normal = np.zeros_like(p)
    for tri, n, idx in zip(*mesh):
        if n[1] < np.cos(np.radians(70)):
            continue
        k = matches(rays, tri)
        if not k.size:
            continue
        d = (tri[0]-rays[k]) @ n
        # 同じ面に複数の足が重なる場合は最大だけ残す。
        for leg in range(3):
            valid = (k % 3 == leg) & (d > depth[k//3]) & (d <= 40*n[1])
            j = k[valid]//3
            depth[j], face[j], normal[j] = d[valid], idx, n
    return depth, face, normal


def ball_fix(mesh, pos):
    """体の球と面・辺・頂点との干渉。静止面ごとの押し戻しを軸別に合成。"""
    center = pos + [0, 65, 0]
    low = np.zeros_like(center)
    high = np.zeros_like(center)
    for t, n, _ in zip(*mesh):
        j = np.flatnonzero(((center >= t.min(0)-55) & (center <= t.max(0)+55)).all(1))
        if not j.size:
            continue
        v = center[j, None]-t
        edge = np.roll(t, -1, axis=0)-t
        rate = (v*edge).sum(2)/(edge*edge).sum(1)
        diff = v-rate.clip(0, 1)[:, :, None]*edge
        closest = diff[np.arange(len(j)), (diff*diff).sum(2).argmin(1)]
        signs = np.cross(edge, v) @ n
        inside = (signs >= 0).all(1) | (signs <= 0).all(1)
        signed = v[:, 0] @ n
        closest[inside] = signed[inside, None]*n
        dist = np.linalg.norm(closest, axis=1)
        active = (signed >= 0) & (dist < 55) & (dist > 1e-8)
        fix = closest[active]*(55/dist[active, None]-1)
        j = j[active]
        low[j] = np.minimum(low[j], fix)
        high[j] = np.maximum(high[j], fix)
    return high+low


def rock_mesh(mesh):
    t, n, ids = mesh
    take = ((t.max(1) >= [10000, 410, 2250]) & (t.min(1) <= [10460, 650, 2680])).all(1)
    return t[take], n[take], ids[take]


def jump(mesh, start, steering, initial_speed=None):
    """SJ 1F押し。踏切時の状態と水平進行角補正を受け取る。"""
    p = start[:, :3].copy()
    yaw = start[:, 6].copy()
    angle = np.degrees(np.arctan2(start[:, 3], start[:, 5])) + steering
    h = np.minimum(np.hypot(start[:, 3], start[:, 5]), 23.81)
    # 観測ログでの踏切直後の速度を上限とする。
    if initial_speed is not None:
        h = initial_speed
    axis, side = unit(angle), unit(angle+90)
    candidate = np.full(len(p), -1, int)
    at = np.zeros(len(p), int)
    boost = np.zeros(len(p))
    takeoff = np.zeros_like(p)
    fix = ball_fix(mesh, p)
    wall = np.hypot(fix[:, 0], fix[:, 2])
    heading = np.zeros(len(p))
    for frame in range(1, 5):
        yaw += .3*frame
        velocity = axis*h[:, None] + side*(.3*(frame-1))
        velocity[:, 1] = 21-1.5*(frame-1)
        p += velocity
        ball = ball_fix(mesh, p)
        horizontal = np.hypot(ball[:, 0], ball[:, 2])
        wall = np.where(at == 0, np.maximum(wall, horizontal), wall)
        p += ball
        depth, face, n = floor_hits(mesh, p, yaw)
        p += depth[:, None]*n
        vn = (velocity*n).sum(1)
        ok = (at == 0) & (face >= 0) & (vn > 0) & (vn <= n[:, 1]*1.5)
        tangent = velocity-vn[:, None]*n
        boost[ok] = np.linalg.norm(tangent[ok], axis=1)-7/60
        at[ok], candidate[ok] = frame, face[ok]
        # 同じ坂で次の1Fも接地が持続し、Run 2Fで平坦部に移ると仮定。
        # Run の移動距離と高度変化は右岩の観測を元にした近似。
        heading[ok] = (angle[ok]+.72*frame+3.0) % 360
        v = velocity[ok].copy()
        v[:, 1] -= 1.5
        top = p[ok]+v
        run = unit(heading[ok])*boost[ok, None]
        takeoff[ok] = top+run*1.88
        takeoff[ok, 1] += .75*v[:, 1]
    return candidate, at, boost, wall, takeoff, heading


def triple(surface, start, heading, switch, hold=8, template=None):
    """VC の左右フルVectoringを1回切替。水平24、横加速0.3、床は3脚。"""
    p = start.copy()
    axis, side = unit(heading), unit(heading+90)
    land = np.zeros(len(p), int)
    speed = np.zeros(len(p))
    yaw = heading.copy()
    spin = np.zeros(len(p))
    lateral = np.zeros(len(p))
    low, high = surface[:, 0, 1].min(), surface[:, 0, 1].max()
    for f in range(1, 48):
        turn = np.where(f <= np.abs(switch), 1, -1)*np.sign(switch)
        if template is None or f <= 33:
            lateral += .3*turn
        spin = np.clip(spin+.3*turn, -3., 3.)
        yaw += spin
        moving = land == 0
        v = axis*24+side*lateral[:, None]
        vy = 25-max(0, f-hold)
        if template is not None and f <= len(template):
            # V19 の横加速の端数と QT 直前の弱入力を残す。切替差だけを加算。
            forward, transverse, facing = template[f-1]
            reference = .3*(2*min(7, f, 33)-min(f, 33))
            v = axis*forward+side*(transverse+lateral-reference)[:, None]
            yaw = heading+facing
        v[:, 1] = vy
        p[moving] += v[moving]
        if vy >= 0 or not np.any(moving):
            continue
        crossing = moving & (p[:, 1] <= high) & (p[:, 1]-vy > low)
        subset = np.flatnonzero(crossing)
        if not subset.size:
            continue
        rays = feet(p[subset], yaw[subset]).reshape(-1, 3)
        for tri in surface:
            y = tri[0, 1]
            k = subset[matches(rays, tri)//3]
            j = k[(land[k] == 0) & (p[k, 1] <= y) & (p[k, 1]-vy > y)]
            land[j], p[j, 1], speed[j] = f, y, np.hypot(v[j, 0], v[j, 2])
    return land, p, speed


def tj_profile(samples):
    """V19 の TJ入力479Fから着地まで。位置は転用しない。"""
    origin = samples[479]
    a = np.degrees(np.arctan2(origin[3], origin[5])) % 360
    rows = []
    for f in range(480, 520):
        x = samples[f]
        if x[4] != 25-max(0, f-487):
            raise ValueError('expected V19 TJ, 8F B')
        rows.append((x[3:6]@unit(a), x[3:6]@unit(a+90), x[6]-a))
    return np.array(rows)


def prefix(samples, f):
    """SJ の移動開始前まで。結果の位置や速度は読み込まない。"""
    x = samples[f]
    residual = x[:3]-samples[f-1][:3]-x[3:6]
    return np.r_[x, np.hypot(residual[0], residual[2])]


def sweep(mesh, surface, starts, corrections, switches, sj, profile=None):
    """踏切×進行角補正×TJ待ち×Vectoring切替を列挙。"""
    if corrections is None:
        idx = np.arange(len(starts))
        steer = starts[:, 8]
    else:
        idx = np.repeat(np.arange(len(starts)), len(corrections))
        steer = np.tile(corrections, len(starts))
    states = starts[idx]
    face, at, boost, wall, pos, heading = jump(
        mesh, states, steer, states[:, 9] if corrections is None else None)
    blocked = (states[:, 7] > 4) | (wall > .5)
    if corrections is None:
        blocked |= states[:, 9] < 10
    valid = np.flatnonzero((at > 0) & ~blocked)
    print(f'SJ={len(idx)} blocked={blocked.sum()} contact={len(valid)}', file=sys.stderr)
    if not len(valid):
        return
    for delay in [0, 1]:
        k = np.repeat(valid, len(switches))
        switch = np.tile(switches, len(valid))
        a = heading[k]+1.1*delay
        p = pos[k]+delay*(unit(a)*30.2-[0, 2.38, 0])
        tj = sj+at[k]+3+delay
        land, end, speed = triple(surface, p, a, switch, template=profile)
        for i in np.flatnonzero(land):
            j = k[i]
            yield (idx[j], steer[j], face[j], sj+at[j], boost[j], tj[i], *p[i], a[i],
                   switch[i], tj[i]+land[i], *end[i], speed[i])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('romfs', type=Path)
    parser.add_argument('logs', type=Path, nargs='+', help='同じSJ入力FのLunaKit JSON')
    parser.add_argument('--sj', type=int, default=473)
    parser.add_argument('--between', type=int, default=0, help='隣接ログ間の内挿数')
    parser.add_argument('--step', type=float, default=.1, help='水平角補正刻み、度')
    parser.add_argument('--angles', type=float, nargs=2, default=[-3, 5])
    parser.add_argument('--v19', type=Path, help='V19実測の横速度とQT直前のFacingを使う')
    parser.add_argument('--measured', action='store_true',
                        help='SJ 1F目の実測速度を使い、入力ログに対応する候補だけを出す')
    args = parser.parse_args()
    lo, hi = args.angles
    if not (0 < args.step and lo <= hi and args.between >= 0 and
            np.isfinite([lo, hi, args.step]).all()):
        parser.error('invalid grid')
    samples = [trace(path) for path in args.logs]
    knots = np.stack([prefix(a, args.sj) for a in samples])
    if args.measured:
        first = np.stack([a[args.sj+1] for a in samples])
        if not np.allclose(first[:, 4], 21):
            parser.error('expected SJ vY=21 at sj+1')
        theta = lambda x: np.degrees(np.arctan2(x[:, 3], x[:, 5]))
        delta = (theta(first)-theta(knots)+180) % 360-180
        knots = np.column_stack((knots, delta, np.hypot(first[:, 3], first[:, 5])))
    rows = []
    for i, (left, right) in enumerate(zip(knots, knots[1:])):
        for w in np.linspace(0, 1, args.between+1, endpoint=False):
            rows.append((i, w, (1-w)*left+w*right))
    rows.append((len(knots)-1, 0., knots[-1]))
    starts = np.stack([r[2] for r in rows])
    mesh = rock_mesh(cascade.terrain(args.romfs))
    surface = platforms(args.romfs)
    profile = tj_profile(trace(args.v19)) if args.v19 else None
    switches = list(range(1, 34)) if args.v19 else list(range(-40, 41))
    writer = csv.writer(sys.stdout)
    writer.writerow('from_log to_log weight steer face hit boost tj x y z heading switch land lx ly lz speed sj mode'.split())
    correction = None if args.measured else np.arange(lo, hi+1e-8, args.step)
    batch = 1024 if args.measured else max(1, 2048//len(correction))
    mode = 'measured' if args.measured else 'grid'
    if profile is not None:
        mode += '-v19'
    for offset in range(0, len(starts), batch):
        for result in sweep(mesh, surface, starts[offset:offset+batch], correction,
                            switches, args.sj, profile):
            i, w, _ = rows[offset+result[0]]
            writer.writerow([args.logs[i].stem, args.logs[i+int(w > 0)].stem, w, *result[1:], args.sj, mode])


if __name__ == '__main__':
    main()
