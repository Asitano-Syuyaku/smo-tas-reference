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
    buttons: int = 0
    motion: tuple = ()
    raw: complex = 0j

    @property
    def gesture(self):
        """Known isolated pulses. Keep unknown motion explicit."""
        if not self.motion:
            return 0
        if self.motion in (('m-dd',), ('m-rr',), ('m-ll',)):  # both hands: down, right, left
            return dict(d=2, r=9, l=10)[self.motion[0][-1]]
        acceleration = [t for t in self.motion if t.startswith(('al(', 'ar('))]
        if not acceleration or any(t.startswith('m-') for t in self.motion):
            return -1
        if set(acceleration) == {'al(0;3;0)', 'ar(0;3;0)'}:
            for sign, code in ((2, 2), (-2, 8)):
                if all(f'g{h}(0;0;0;{sign};0;0)' in self.motion for h in 'lr'):
                    return code
        if len(acceleration) != 1:
            return -1
        hand = acceleration[0][1]
        if acceleration[0][2:] == '(3;3;0)':
            gyro = [t for t in self.motion if t.startswith('g')]
            if not gyro or gyro == [f'g{hand}(0;0;0;0;0;0)']:
                return 4
            # Isolated swings, zero roll: diagonal, then straight to the side. Direction is (-gyro.y, -gyro.x).
            for x, y, code in ((-3,-3,3), (3,-3,5), (-3,3,6), (3,3,7), (0,-3,11), (0,3,12)):
                if gyro == [f'g{hand}(0;0;0;{x};{y};0)']:
                    return code
            return -1
        if all(t[2:] in ('(0;3;0)', '(0;-2;0)') for t in acceleration):
            return int(any(t[2:] == '(0;3;0)' for t in acceleration))
        return -1


BUTTONS = ('a', 'b', 'x', 'y', 'zl', 'zr', 'l', 'r', '+', '-')


def _pad(tokens, camera):
    control = None
    raw = 0j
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
                x, y = map(int, values)
                control = stick_axes(x, y, camera)
            elif key == 'ls' and len(values) in (1, 2):
                angle = float(values[-1])
                radius = float(values[0]) if len(values)==2 else 1.
                control = stick(angle, radius, camera)
                x = int(32767*radius*math.cos(math.radians(angle)))
                y = int(32767*radius*math.sin(math.radians(angle)))
            else:
                raise ValueError('invalid stick field')
            raw = complex(x, y)/32767
        elif token not in ('a','b','x','y','l','r','zl','zr','+','-','m') and not token.startswith(
                ('m-', 'al(', 'gl(', 'ar(', 'gr(', 'rs(', 'rsx(')):
            raise ValueError(f'unrecognized token {token!r}')
    keys = sum(1 << i for i, key in enumerate(BUTTONS) if key in tokens)
    motion = tuple(t.replace(' ', '') for t in tokens if t.startswith(('al(', 'gl(', 'ar(', 'gr(', 'm-')))
    return Pad(control or 0j, 'a' in tokens or 'b' in tokens, 'y' in tokens or 'x' in tokens,
               'zl' in tokens or 'zr' in tokens, 'ar(0;3;0)' in tokens, keys, motion, raw)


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
