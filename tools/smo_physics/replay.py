"""Replay one air segment. Watch samples are used only to initialize or compare."""
import csv
from dataclasses import dataclass
import math
from pathlib import Path

from .air import Air, PROFILES, delta, from_first, heading, start
from .inputs import read_trace, window
from .platform_motion import Top
from .scene import Contact, Track, advance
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
    check_keys(spec, 'name half keys')
    hx,hz = numbers(spec['half'],2)
    frames, poses = [], []
    for key in spec['keys']:
        check_keys(key, 'frame center yaw scale')
        frames.append(key['frame'])
        center,height = xyz(key['center'])
        scale = key.get('scale',1.)
        if type(scale) in (float,int):
            scale = (scale,)*3
        yaw = math.radians(key.get('yaw',0.))
        poses.append(Top(center,height,hx,hz,yaw,numbers(scale,3)))
    return Track(spec['name'],tuple(frames),tuple(poses))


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
               'platforms support ceiling events')
    first, end = config['frame'],config['end']
    offset = config.get('offset',0)
    if any(type(i) is not int for i in (first,end,offset)) or first>=end:
        raise ValueError('expected integer frame < end and integer offset')
    p,y,v,vy,facing = seed(config,base)
    action = config['action']
    if action not in PROFILES:
        raise ValueError(f'unsupported action {action}')
    tracks = tuple(track(spec) for spec in config.get('platforms',()))
    by_name = {t.name:t for t in tracks}
    if len(tracks)!=len(by_name):
        raise ValueError('duplicate platform name')
    support = config.get('support')
    if support is not None and (support not in by_name or not by_name[support].at(first)):
        raise ValueError('initial support is not active')
    hit = Contact(support)
    events = {}
    for event in config.get('events',()):
        check_keys(event,'frame action skew throw_yaw')
        f = event['frame']
        if type(f) is not int or not first<f<=end or f in events:
            raise ValueError('invalid or duplicate event frame')
        if event['action'] not in ('CT','Fall'):
            raise ValueError('only CT and Fall may interrupt a segment')
        if 'skew' in event:
            numbers(event['skew'],3)
        events[f] = event
    resume = config.get('first_tick',False)
    inputs = window(lines, first+offset+(0 if resume else 1), end+offset, config.get('camera_yaw'))
    if resume:
        if 'normal' in config or 'power' in config:
            raise ValueError('first_tick reads the observed velocity directly')
        pad = next(inputs)
        state = from_first(action,p,y,v,vy,pad.control,pad.held,facing=facing)
    else:
        ground = by_name[support].motion(first+1,p) if support else 0j
        state = start(action,p,y,v,vy,facing=facing,normal=config.get('normal',(0.,1.,0.)),
                      ground=ground,power=config.get('power'))
    skew = None
    upright = True
    for frame,pad in enumerate(inputs,first+1):
        event = events.get(frame)
        if event or (state.action=='CT' and state.age==24):
            mode = event['action'] if event else 'Fall'
            angle = state.turn.yaw
            if mode=='CT':
                angle = event.get('throw_yaw',heading(pad.control) if pad.control else angle)
                skew = event.get('skew')
                upright = skew is None
            state = start(mode,state.p,state.y,state.v,state.vy,facing=angle)
        state,hit = advance(state,pad,frame,tracks,hit,config.get('ceiling'),skew)
        yield Sample(frame,state,hit,upright)
        if hit.landed:
            return


FIELDS = ('x','y','z','vx','vy','vz')


def compare(samples, observed):
    """Absolute 3D error and exact count after rounding the watch CSV to float32."""
    count = 0
    exact = [0,0]
    worst = [0.,0.]
    first = [None,None]
    max_yaw = None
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
            max_yaw = max(max_yaw or 0., abs(delta(row['facing'],sample.air.turn.yaw)))
    if not count:
        raise ValueError('no matching frames')
    return dict(compared=count,missing=len(samples)-count,position_exact=exact[0],
                velocity_exact=exact[1],position_max=worst[0],velocity_max=worst[1],
                position_first=first[0],velocity_first=first[1],yaw_max=max_yaw)


def write_csv(samples, stream):
    out = csv.writer(stream, lineterminator='\n')
    out.writerow(('frame','state',*FIELDS,'speed','facing','cap','support','landed','edge','ceiling'))
    for s in samples:
        a = s.air
        out.writerow((s.frame,a.action,*s.values(),abs(a.v),a.turn.yaw if s.facing_valid else '',
                      a.cap,s.hit.support,int(s.hit.landed),int(s.hit.edge),int(s.hit.ceiling)))
