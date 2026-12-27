"""Collision meshes read from a local RomFS. Nothing extracted is committed."""
from functools import lru_cache
import math
import os
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
CACHE = HERE / 'native' / '.build'
DEFAULT = 'romfs'
sys.path.append(str(HERE.parent / 'romfs'))


def root():
    path = Path(os.environ.get('SMO_ROMFS', DEFAULT))
    return path if (path / 'ObjectData').is_dir() else None


def _archive(folder, name):
    from szs import sarc, yaz0

    base = root()
    if base is None:
        raise FileNotFoundError('set SMO_ROMFS to a directory holding ObjectData and StageData')
    return sarc(yaz0((base / folder / (name + '.szs')).read_bytes()))


def _cached(name, load):
    path = CACHE / name
    if not path.is_file():
        data = load()
        CACHE.mkdir(exist_ok=True)
        # Replace in one step: another process may be reading the cache.
        partial = path.with_name(f'{name}.{os.getpid()}')
        partial.write_bytes(data)
        partial.replace(path)
    return path.read_bytes()


@lru_cache(maxsize=None)
def kcl(name):
    """Collision mesh of an object, or one of several with 'Object/File'."""
    folder, _, part = name.partition('/')
    part = part or folder
    return _cached(f'{folder}.{part}.kcl', lambda: _archive('ObjectData', folder)[part + '.kcl'])


@lru_cache(maxsize=None)
def joint_curves(name, animation, joint):
    """(base values, {target offset: curve}) of a joint in a skeletal animation of the object's BFRES (version 0.8).

    base is scale xyz, rotation xyzw, translation xyz; target offsets are0x14 translation Y, 0x18 translation Z, 0x20 rotation X. curve(frame) gives the value and
    curve.last is its last frame.
    """
    import struct

    from .vector import f32

    data = bytes(_archive('ObjectData', name)[name + '.bfres'])

    def read(offset, form):
        return struct.unpack_from('<' + form, data, offset)

    def text(offset):
        size, = read(offset, 'H')
        return data[offset + 2:offset + 2 + size].decode()

    def cubic(offset):
        frames, keys, kind, total, target, _, stop, scale, shift = read(offset, '2QHHIffff')
        if kind & 0x7f != 6:  # u8 frames, s16 keys, cubic
            raise ValueError('only cubic curves with u8 frames and s16 keys are supported')
        frames = read(frames, f'{total}B')
        keys = [read(keys + 8 * k, '4h') for k in range(total)]

        def curve(frame):
            frame = min(max(frame, frames[0]), frames[-1])
            k = max(i for i in range(total - 1) if frames[i] <= frame)
            # The order of nn::g3d::ResAnimCurve::EvaluateCubic: t twice, never t * t.
            t = f32((frame - frames[k]) * f32(1 / (frames[k + 1] - frames[k])))
            a, b, c, d = keys[k]
            value = f32(f32(a + f32(t * b)) + f32(t * f32(t * f32(c + f32(t * d)))))
            return f32(f32(value * scale) + shift)

        curve.last = int(stop)
        return target, curve

    at = -1
    while (at := data.find(b'FSKA', at + 1)) >= 0:
        if text(read(at + 0x10, 'Q')[0]) == animation:
            break
    else:
        raise ValueError(f'{name} has no animation {animation}')
    bones, = read(at + 0x30, 'Q')
    for bone in range(*read(at + 0x58, 'i')):
        label, curves, base, _, _, _, used, _ = read(bones + 0x28 * bone, '3QIBBBB')
        if text(label) == joint:
            return read(base, '10f'), dict(cubic(curves + 0x30 * k) for k in range(used))
    raise ValueError(f'{animation} does not hold {joint}')


def joint_heights(name, animation, joint):
    """Local Y of a joint on every whole frame of an animation; the joint may only move along Y."""
    base, curves = joint_curves(name, animation, joint)
    if not curves:
        return [base[8]]
    if set(curves) != {0x14}:
        raise ValueError('only a Y curve is supported')
    return [curves[0x14](frame) for frame in range(curves[0x14].last + 1)]


@lru_cache(maxsize=None)
def placements(stage, scenario, names, switched=False):
    """[(object name, row-major 3x4 matrix)] for yaw-only objects of a map file.

    With switched, look only at objects that a switch makes appear: they are not there before.
    """
    from szs import Byml

    scene = Byml(_archive('StageData', stage)[stage + '.byml']).load()[scenario - 1]
    items = scene['ObjectList']
    if switched:
        items = [target for item in items
                 for target in (item.get('Links') or {}).get('SwitchAppearTarget', ())]
    result = []
    for item in items:
        found = [n for n in names if n.partition('/')[0] == item.get('UnitConfigName')]
        if not found:
            continue
        name = found[0].partition('/')[0]
        t, r, s = item['Translate'], item['Rotate'], item['Scale']
        if r['X'] or r['Z'] or any(s[k] != 1 for k in 'XYZ'):
            raise ValueError(f'{name}: only yaw-rotated, unscaled objects are supported')
        a = math.radians(r['Y'])
        c, k = math.cos(a), math.sin(a)
        matrix = c, 0., k, t['X'], 0., 1., 0., t['Y'], -k, 0., c, t['Z']
        result.extend((full, matrix) for full in found)
    missing = set(names) - {name for name, _ in result}
    if missing:
        raise ValueError(f'{stage} scenario {scenario} does not place {sorted(missing)}'
                         + (' behind a switch' if switched else ''))
    return tuple(result)
