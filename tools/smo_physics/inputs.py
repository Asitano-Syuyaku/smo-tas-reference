"""Read a window of a TSV-TAS-2 timeline without materializing the lead-in."""
import csv
from dataclasses import dataclass
import math
import re

from .air import stick, stick_axes


@dataclass(frozen=True, slots=True)
class Pad:
    control: complex
    held: bool = False
    throw: bool = False
    crouch: bool = False
    right_shake: bool = False


def _pad(tokens, camera):
    control = None
    for token in tokens:
        if token.startswith('ls'):
            matched = re.fullmatch(r'(lsx?)\(([^()]*)\)', token)
            if not matched or control is not None:
                raise ValueError('expected one ls or lsx field')
            key, args = matched.groups()
            values = args.split(';')
            if camera is None:
                raise ValueError('use /absStick on or specify camera_yaw')
            if key == 'lsx' and len(values)==2:
                control = stick_axes(*map(int, values), camera)
            elif key == 'ls' and len(values) in (1, 2):
                control = stick(float(values[-1]), float(values[0]) if len(values)==2 else 1., camera)
            else:
                raise ValueError('invalid stick field')
        elif token not in ('a','b','x','y','l','r','zl','zr','+','-','m') and not token.startswith(
                ('m-', 'al(', 'gl(', 'ar(', 'gr(', 'rs(', 'rsx(')):
            raise ValueError(f'unrecognized token {token!r}')
    # The Tree Triple records use this exact right Joy-Con pulse for Roll Boost.
    return Pad(control or 0j, 'a' in tokens or 'b' in tokens, 'y' in tokens or 'x' in tokens,
               'zl' in tokens or 'zr' in tokens, 'ar(0;3;0)' in tokens)


def window(lines, first, last, camera_yaw=None):
    """1-based, inclusive TSV frame numbers. Read stick, buttons and the recorded Roll Boost pulse."""
    if not 1 <= first <= last:
        raise ValueError('TSV frame range must be positive, first <= last')
    if camera_yaw is not None and not math.isfinite(camera_yaw):
        raise ValueError('invalid camera_yaw')
    frame = 1
    camera = camera_yaw
    for number, line in enumerate(lines, 1):
        line = line.lstrip('\ufeff').strip()
        if not line or line.startswith('//') or line.startswith('$independent_gyro'):
            continue
        if line.startswith('/'):
            if line.split() == ['/absStick', 'on']:
                camera = 180.
            elif line.split() == ['/absStick', 'off']:
                camera = camera_yaw
            elif not line.startswith('/speed '):
                raise ValueError(f'TSV line {number}: unsupported directive {line!r}')
            continue
        cells = [token.strip().lower() for token in line.split('\t') if token.strip()]
        try:
            count = int(cells[0])
            if count < 1:
                raise ValueError('duration must be positive')
            end = frame+count
            if end > first:
                pad = _pad(cells[1:], camera)
                for _ in range(max(frame,first), min(end,last+1)):
                    yield pad
        except ValueError as exc:
            raise ValueError(f'TSV line {number}: {exc}') from exc
        frame = end
        if frame > last:
            return
    raise ValueError(f'TSV ends at {frame-1}, requested {last}')


def read_trace(path, first, last, run=None):
    """Read watch CSV (frame/f, x,y,z,vx,vy,vz, optional angle/ang/facing)."""
    rows = {}
    with path.open(encoding='utf-8-sig', newline='') as source:
        for row in csv.DictReader(source):
            if run is not None and row.get('run',row.get('trial')) != str(run):
                continue
            f = int(row.get('frame',row.get('f')))
            if not first <= f <= last:
                continue
            if f in rows:
                raise ValueError(f'duplicate watch F{f}, specify run or trial')
            values = {k:float(row[k]) for k in ('x','y','z','vx','vy','vz')}
            for key in ('facing','angle','ang'):
                if row.get(key):
                    values['facing'] = float(row[key])
                    break
            if not all(map(math.isfinite, values.values())):
                raise ValueError(f'nonfinite watch F{f}')
            rows[f] = values
    return rows
