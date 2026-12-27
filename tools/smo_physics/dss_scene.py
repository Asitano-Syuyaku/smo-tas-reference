"""The scene file and the inputs of native/dss.cu.  python3 -m tools.smo_physics.dss_scene scene.bin

The scene holds game geometry: do not publish it.
"""
import ctypes as C
import json
from pathlib import Path
import subprocess
import sys

from . import native
from .inputs import window
from .kfr_check import EXAMPLES, OBJECTS, RESULTS
from .native import ACTIONS, floats
from .romfs import placements
from .skew import root_joint

LAST = 700             # frame of Dss::frame
RELEASE, HELD = 672, 677   # Y is let go, B is let go
LOW, HIGH = (5150, 1650, -1800), (5950, 3050, -1100)
DEFINES = '-DSMO_GRID_WIDE=260', '-DSMO_GRID_TALL=300', '-DSMO_NEAR=220'
SWING = 'ar(3;3;0)', 'gr(0;0;0;-3;-3;0)'


def rows(path):
    """(header lines with the row they stand before, one row per frame)"""
    header, frames = [], []
    for line in Path(path).read_text().splitlines():
        cells = line.split('\t')
        if cells[0].isdigit():
            frames += ['\t'.join(['1', *cells[1:]])] * int(cells[0])
        else:
            header.append((len(frames), line))
    return header, frames


def rise():
    """Header and rows up to LAST, before anything the search decides."""
    header, frames = rows(RESULTS / 'fs-tt-right295.tsv')
    frames = frames[:667]
    for f in range(668, LAST + 1):
        frames.append('\t'.join(['1', *(['y'] if f < RELEASE else []), *(['b'] if f < HELD else [])]))
    return header, frames


def sticks():
    lines = ['/absStick on'] + [f'1\tls({k / 10:g})' for k in range(3600)] + [f'1\tls(0.11;{k / 10:g})' for k in range(3600)]
    return [x for p in window(lines, 1, 7200) for x in (p.control.real, p.control.imag)]


def library():
    here = native.HERE
    path = here / '.build' / 'libdss.so'
    subprocess.run(['g++', '-O2', '-std=c++17', '-ffp-contract=off', *DEFINES, '-fPIC', '-shared', '-pthread',
                    str(here / 'api.cpp'), '-o', str(path)], check=True)
    lib = C.CDLL(str(path))
    lib.world_new.restype = C.c_void_p
    lib.world_free.argtypes = [C.c_void_p]
    return lib


def export(path):
    native.library = library
    world = native.World()
    for name, matrix in placements('WaterfallWorldHomeStageMap', 5, OBJECTS):
        world.part(name, matrix)
    world.index_region(OBJECTS[0], LOW, HIGH)
    world.keep_frame()
    data = json.loads((EXAMPLES / 'kfr_air133.json').read_text())
    changes = {int(f): c for f, c in data['changes'].items()}
    first = data['frame'] + 1
    pads = [(p.control.real, p.control.imag, p.held, changes.get(f, 0))
            for f, p in enumerate(window(['/absStick on', *rise()[1]], first, LAST), first)]
    joints = [x for t in range(30, 48) for x in root_joint(t, blend=False)]
    table = sticks()
    if world.lib.dss_export(world.ptr, str(path).encode(), floats(*data['start']), ACTIONS.index('Roll'),
                            floats(*(x for p in pads for x in p)), len(pads), floats(*joints), len(joints) // 4,
                            floats(*table), len(table) // 2):
        raise RuntimeError('export failed')


def tsv(numbers, slide, tail=40):
    """Rows of a line of dss.cu's output: the 17 numbers and the frame on which the slide starts."""
    press, weak, *twist = numbers[:6]
    aim, way0, way1, turn, rise_, wait, steer, aim2, way2, slant, dive = numbers[6:17]
    header, frames = rise()
    press += LAST
    ct = slide + 2 + rise_
    pound = ct + wait
    full = lambda k: f'ls({k / 10:g})'
    for f in range(LAST + 1, pound + 26 + tail):
        cells = ['1']
        if press < f < press + 9 or ct - 2 < f < pound - 1 or f == pound:
            cells.append('y')
        if f in (press, ct - 2):
            cells += SWING
        if f == press + 4 or f in (pound - 1, pound):
            cells.append('zl')
        if f == slide:
            cells.append('a')
        if press - weak <= f < press:
            cells.append(f'ls(0.11;{twist[f - press + weak] / 10:g})')
        elif press <= f < press + 6:
            cells.append(full(aim))
        elif press + 6 <= f <= slide:
            cells.append(full(way0 if f < press + 6 + turn else way1))
        elif ct - 2 <= f <= ct:
            cells.append(full(aim2))
        elif ct < f < pound and steer:
            cells.append(full(way2))
        elif pound + 1 < f <= pound + 26 and slant:
            cells.append(full(dive))
        frames.append('\t'.join(cells))
    result = []
    for k in range(len(frames) + 1):
        result += [line for at, line in header if at == k]
        result += frames[k:k + 1]
    return '\n'.join(result) + '\n'


if __name__ == '__main__':
    export(sys.argv[1])
