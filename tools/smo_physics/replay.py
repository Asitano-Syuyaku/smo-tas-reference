"""Replay one air segment. Watch samples are used only to initialize or compare."""
import csv
from dataclasses import dataclass, replace
import math
from pathlib import Path

from . import pose
from .air import Air, JUMPS, PROFILES, delta, follow_jump, from_first, front, heading, start
from .inputs import read_trace, window
from .platform_motion import Placed, Top
from .scene import Contact, Terrain, Track, advance
from .vector import f32, vec


def check_keys(obj, keys):
    extra = obj.keys()-set(keys.split())
    if extra:
        raise ValueError(f'unknown keys {sorted(extra)}')


def numbers(values, size):
    if len(values)!=size or any(type(x) not in (float,int) or not math.isfinite(x) for x in values):
        raise ValueError(f'expected {size} finite numbers')
    return values


def xyz(values):
    x,y,z = numbers(values,3)
    return vec(x,z), f32(y)


def track(spec):
    check_keys(spec, 'name object keys dynamic')
    frames, poses = [], []
    for key in spec['keys']:
        check_keys(key, 'frame center yaw scale matrix')
        frames.append(key['frame'])
        if 'matrix' in key:
            if len(key) != 2:
                raise ValueError('a measured matrix replaces center, yaw and scale')
            poses.append(Placed(tuple(map(f32, numbers(key['matrix'], 12)))))
            continue
        center,height = xyz(key['center'])
        scale = key.get('scale',1.)
        if type(scale) in (float,int):
            scale = (scale,)*3
        yaw = math.radians(key.get('yaw',0.))
        poses.append(Top(center,height,yaw=yaw,scale=numbers(scale,3)))
    return Track(spec['name'],spec['object'],spec.get('dynamic',True),tuple(frames),tuple(poses))


@dataclass(frozen=True, slots=True)
class Sample:
    frame: int
    air: Air
    hit: Contact
    facing_valid: bool = True

    def values(self):
        a = self.air
        return (a.p.real, a.y, a.p.imag, a.v.real, a.vy, a.v.imag)


def seed(config, base):
    initial = config['initial']
    if 'csv' in initial:
        check_keys(initial, 'csv run')
        frame = config['frame']
        rows = read_trace(base/initial['csv'], frame, frame, initial.get('run'))
        if frame not in rows:
            raise ValueError(f'missing initial observation F{frame}')
        r = rows[frame]
        return vec(r['x'],r['z']),f32(r['y']),vec(r['vx'],r['vz']),f32(r['vy']),r.get('facing')
    check_keys(initial, 'position velocity facing')
    return *xyz(initial['position']), *xyz(initial['velocity']), initial.get('facing')


def replay(config, lines, base=Path('.')):
    """Yield only predicted frames, never echo the initial watch row."""
    check_keys(config, 'frame end action initial offset camera_yaw first_tick power normal '
               'platforms terrain controls support ceiling events pose last_landing')
    first, end = config['frame'],config['end']
    offset = config.get('offset',0)
    if any(type(i) is not int for i in (first,end,offset)) or first>=end:
        raise ValueError('expected integer frame < end and integer offset')
    p,y,v,vy,facing = seed(config,base)
    action = config['action']
    if action not in PROFILES:
        raise ValueError(f'unsupported action {action}')
    matrix = None
    if 'pose' in config:
        m = tuple(map(f32, numbers(config['pose'], 9)))
        right, up, front = m[::3], m[1::3], m[2::3]
        if (any(abs(pose.size(v)-1) > .0001 for v in (right, up, front))
                or math.dist(pose.cross(up, front), right) > .0001
                or abs(pose.dot(up, front)) > .0001):
            raise ValueError('pose must be a right-handed orthonormal basis')
        matrix = m
    last = None
    if 'last_landing' in config:
        if action != 'SJ':
            raise ValueError('last_landing requires SJ')
        last = vec(*numbers(config['last_landing'], 2))
    tracks = tuple(track(spec) for spec in config.get('platforms',()))
    by_name = {t.name:t for t in tracks}
    if len(tracks)!=len(by_name):
        raise ValueError('duplicate platform name')
    support = config.get('support')
    if support is not None and (support not in by_name or not by_name[support].at(first)):
        raise ValueError('initial support is not active')
    terrain = None
    if tracks or 'terrain' in config:
        fixed = config.get('terrain', {})
        check_keys(fixed, 'stage scenario objects switched')
        if 'ceiling' in config:
            raise ValueError('ceiling is only for segments without collision meshes')
        terrain = Terrain(tracks, **fixed)
    hit = Contact(support)
    events = {}
    for event in config.get('events',()):
        check_keys(event,'frame action skew throw_yaw')
        f = event['frame']
        if type(f) is not int or not first<f<=end or f in events:
            raise ValueError('invalid or duplicate event frame')
        if event['action'] not in PROFILES:
            raise ValueError(f"unsupported action {event['action']}")
        if 'skew' in event:
            numbers(event['skew'],3)
        events[f] = event
    resume = config.get('first_tick',False)
    inputs = window(lines, first+offset+(0 if resume else 1), end+offset, config.get('camera_yaw'))
    # Measured input directions override the TSV: with /absStick on, the stick still turns
    # with the camera for as long as the camera itself is turning.
    controls = {int(f): vec(*numbers(c, 2)) for f, c in config.get('controls', {}).items()}
    inputs = (replace(pad, control=controls.get(f, pad.control))
              for f, pad in enumerate(inputs, first+(0 if resume else 1)))
    if resume:
        if 'normal' in config or 'power' in config or matrix or last is not None:
            raise ValueError('first_tick reads the observed velocity directly')
        pad = next(inputs)
        state = from_first(action,p,y,v,vy,pad.control,pad.held,facing=facing)
    else:
        ground = 0j
        if terrain:
            terrain.step(first)
        if support:
            terrain.step(first+1)
            ground = terrain.ground(terrain.index(support), p, y)
        # Without ground contact the game projects the launch along Mario's own up direction.
        up = matrix[1::3] if matrix and action in JUMPS else (0., 1., 0.)
        state = start(action,p,y,v,vy,facing=facing,normal=config.get('normal', up),
                      ground=ground,power=config.get('power'),matrix=matrix)
    if terrain:
        terrain.step(first+resume)
        terrain.reset(state, support, config.get('normal', (0., 1., 0.)))
    skew = None
    upright = True
    launch_power = state.vy
    held = True
    buffered = 0
    pending = None
    for frame,pad in enumerate(inputs,first+1):
        buffered = 5 if pad.held and not held else max(0, buffered-1)
        held = pad.held
        event = events.get(frame)
        if pending is not None:
            ground = 0j
            if hit.support:
                terrain.step(frame)
                ground = terrain.ground(hit.touch.ground, state.p, state.y)
            state = start(pending, state.p, state.y, state.v, state.vy,
                          facing=state.turn.yaw, matrix=state.matrix, ground=ground,
                          normal=hit.touch.normal if hit.support else state.matrix[1::3])
            pending = None
        takeoff = hit.landed
        if takeoff and (not buffered or event or last is None):
            return
        if event:
            last = None
        if event or (state.action=='CT' and state.age==24):
            mode = event['action'] if event else 'Fall'
            angle = state.turn.yaw
            if mode=='CT':
                angle = event.get('throw_yaw',heading(pad.control) if pad.control else angle)
                skew = event.get('skew')
                upright = skew is None
            # A cap throw faces its direction at once. Other changes keep the pose.
            matrix = state.matrix
            if mode == 'CT' and matrix is not None:
                ahead = pad.control if pad.control and 'throw_yaw' not in event else front(angle)
                matrix = pose.basis(pose.align(pose.UP, (ahead.real, 0., ahead.imag)))
            state = start(mode,state.p,state.y,state.v,state.vy,facing=angle,matrix=matrix,
                          normal=matrix[1::3] if matrix and mode in JUMPS else (0., 1., 0.))
        state, hit = advance(state, pad, frame, terrain, hit, config.get('ceiling'), skew,
                             takeoff=takeoff)
        if takeoff:
            pending = follow_jump(state, launch_power, last)
            last = None
        yield Sample(frame,state,hit,upright)
        if hit.landed and (last is None or state.action != 'SJ'):
            return


FIELDS = ('x','y','z','vx','vy','vz')


def compare(samples, observed):
    """Absolute 3D error and exact count after rounding the watch CSV to float32."""
    count = 0
    exact = [0,0]
    worst = [0.,0.]
    first = [None,None]
    max_yaw = None
    yaw_count = yaw_exact = 0
    yaw_first = None
    for sample in samples:
        if sample.frame not in observed:
            continue
        count += 1
        row = observed[sample.frame]
        values = sample.values()
        errors = [x-f32(row[k]) for k,x in zip(FIELDS,values)]
        for i,part in enumerate((errors[:3],errors[3:])):
            d = math.hypot(*part)
            worst[i] = max(worst[i],d)
            if d==0:
                exact[i]+=1
            elif first[i] is None:
                first[i] = sample.frame
        if sample.facing_valid and 'facing' in row:
            yaw_count += 1
            yaw_error = abs(delta(f32(row['facing']), f32(sample.air.turn.yaw)))
            max_yaw = max(max_yaw or 0., yaw_error)
            if yaw_error == 0:
                yaw_exact += 1
            elif yaw_first is None:
                yaw_first = sample.frame
    if not count:
        raise ValueError('no matching frames')
    return dict(compared=count,missing=len(samples)-count,position_exact=exact[0],
                velocity_exact=exact[1],position_max=worst[0],velocity_max=worst[1],
                position_first=first[0],velocity_first=first[1],yaw_max=max_yaw,
                yaw_compared=yaw_count, yaw_exact=yaw_exact, yaw_first=yaw_first)


def write_csv(samples, stream):
    out = csv.writer(stream, lineterminator='\n')
    out.writerow(('frame','state',*FIELDS,'speed','facing','cap','support','landed','wall','ceiling'))
    for s in samples:
        a = s.air
        out.writerow((s.frame,a.action,*s.values(),abs(a.v),a.turn.yaw if s.facing_valid else '',
                      a.cap,s.hit.support,int(s.hit.landed),int(s.hit.touch.wall is not None),int(s.hit.ceiling)))


def run_native(config, lines, *, region=None):
    """Replay a segment entirely in C++: (x, y, z, vx, vy, vz, front, landed, action, cap) rows.

    With region = (lo, hi), use the fast path of the batch search instead of the game's octree.
    """
    tracks = tuple(track(spec) for spec in config.get('platforms', ()))
    first, end = config['frame'], config['end']
    events = {e['frame']: e['action'] for e in config.get('events', ())}
    if config.get('support') or any(len(e) > 2 for e in config.get('events', ())):
        raise ValueError('the native replay starts on fixed ground, with upright cap throws')
    terrain = Terrain(tracks, **config.get('terrain', {}))
    if region:
        for name in config['terrain']['objects']:
            terrain.world.index_region(name, *region)
    terrain.step(first)
    for frame in range(first+1, end+1):
        terrain.step(frame)
        terrain.world.keep_frame()
    offset = config.get('offset', 0)
    controls = config.get('controls', {})
    pads = [(vec(*controls[str(f)]) if str(f) in controls else pad.control, pad.held, events.get(f))
            for f, pad in enumerate(window(lines, first+offset+1, end+offset, config.get('camera_yaw')), first+1)]
    initial = config['initial']
    return terrain.world.run(config['action'], (*initial['position'], *initial['velocity'], *config['pose'],
                              *config.get('normal', config['pose'][1::3]), *config.get('last_landing', (0., 0.))),
                             'last_landing' in config, pads, octree=not region)
