"""Collision meshes read from a local RomFS. Nothing extracted is committed."""
from functools import lru_cache
import math
import os
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
CACHE = HERE / 'native' / '.build'
DEFAULT = './romfs'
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
        path.write_bytes(data)
    return path.read_bytes()


@lru_cache(maxsize=None)
def kcl(name):
    """Collision mesh of an object, or one of several with 'Object/File'."""
    folder, _, part = name.partition('/')
    part = part or folder
    return _cached(f'{folder}.{part}.kcl', lambda: _archive('ObjectData', folder)[part + '.kcl'])


@lru_cache(maxsize=None)
def placements(stage, scenario, names):
    """[(object name, row-major 3x4 matrix)] for yaw-only objects of a map file."""
    from szs import Byml

    scene = Byml(_archive('StageData', stage)[stage + '.byml']).load()[scenario - 1]
    result = []
    for item in scene['ObjectList']:
        name = item.get('UnitConfigName')
        if name not in names:
            continue
        t, r, s = item['Translate'], item['Rotate'], item['Scale']
        if r['X'] or r['Z'] or any(s[k] != 1 for k in 'XYZ'):
            raise ValueError(f'{name}: only yaw-rotated, unscaled objects are supported')
        a = math.radians(r['Y'])
        c, k = math.cos(a), math.sin(a)
        result.append((name, (c, 0., k, t['X'], 0., 1., 0., t['Y'], -k, 0., c, t['Z'])))
    missing = set(names) - {name for name, _ in result}
    if missing:
        raise ValueError(f'{stage} scenario {scenario} does not place {sorted(missing)}')
    return tuple(result)
