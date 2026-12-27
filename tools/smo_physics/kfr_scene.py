"""Cascade race from rest. Keep exported game geometry private."""
import ctypes as C
import json
import sys

from .dss_scene import rows, sticks, SWING
from .kfr_check import EXAMPLES, OBJECTS, RESULTS, world
from .native import floats

# X cuts, with overlap for the centre of the collider query.
CUTS = (6900, 8500, 10100, 12100)
BANDS = ((550, 2100, -1800, 150), (600, 1600, -750, 1750), (200, 1600, 950, 2950),
         (100, 1100, 1950, 4600), (200, 1100, 3400, 6200))


def export(path):
    terrain = world()
    bands = list(zip((5200, *CUTS), (*CUTS, 14300), BANDS))
    for x, end, (y, top, z, far) in reversed(bands):
        terrain.index_region(OBJECTS[0], (x - 128, y, z), (end + 128, top, far))
    terrain.keep_frame()
    data = json.loads((EXAMPLES / 'kfr_ab1.json').read_text())
    table = sticks()
    if terrain.lib.kfr_export(terrain.ptr, str(path).encode(), floats(*data['start']),
                              terrain.meshes[OBJECTS[0]], (C.c_int * len(CUTS))(*CUTS), len(CUTS), floats(*table), len(table) // 2):
        raise RuntimeError('export failed')


def numbers(line):
    return list(map(int, line.split('|')[1 if '|' in line else 0].split()))


def changes(g):
    return {**dict.fromkeys(g[:18], 100), 299: 112, g[8]: 112}


def tsv(g, tj=668):
    """Absolute inputs through TJ+32. g is the middle column of check or search."""
    if len(g) != 94:
        raise ValueError('expected 94 integers')
    rc, qt, x, rc2 = g[7], g[8], g[9], g[17]
    buttons = list(zip(g[18:34:2], g[19:34:2]))
    ways = dict(zip(g[34::2], g[35::2]))
    header, lead = rows(RESULTS / 'ab1.tsv')
    # The retry before the race picks from a menu with the raw stick.
    on = next(at for at, line in header if line == '/absStick on')
    out = ['$independent_gyro = true', *lead[:on], '/absStick on', *lead[on:298]]
    stick = -1
    for f in range(299, tj+33):
        cells = ['1']
        if f == 299 or rc < f <= x or rc2 < f < tj+4:
            cells.append('y')
        if f <= rc+2 or qt-1 <= f <= rc2:
            cells.append('zl')
        if f in (qt, x):
            cells.append('x')
        if any(at <= f < at+n for at, n in buttons):
            cells.append('b')
        if f == rc:
            cells.append('m-dd')
        elif f == rc2:
            cells.extend(SWING)
        elif f in g[:7] or f in g[10:17] or x < f < rc2-6:
            cells.extend(('ar(0;3;0)' if f in g[:18] else 'ar(0;-2;0)', 'gr(0;0;0;-3;0;0)'))
        stick = ways.get(f, stick)
        if f not in (rc, qt, rc2) and stick >= 0:
            strength = '0.11;' if stick >= 3600 else ''
            cells.append(f'ls({strength}{stick % 3600 / 10:g})')
        out.append('\t'.join(cells))
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    export(sys.argv[1])
