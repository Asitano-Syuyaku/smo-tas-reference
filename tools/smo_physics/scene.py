"""Deterministic terrain response for a segment, using the game's collision meshes."""
from bisect import bisect_right
from dataclasses import dataclass, replace

from .air import front, wall_hit
from .native import Touch, World
from .platform_motion import Top
from .pose import UP, align, basis
from .romfs import placements
from .vector import add, f32, mul


def xyz(p, y):
    return p.real, y, p.imag


@dataclass(frozen=True, slots=True)
class Track:
    """One moving object's timeline: a mesh and a sequence of world transforms."""
    name: str
    object: str
    frames: tuple[int, ...]
    poses: tuple[Top, ...]

    def __post_init__(self):
        if not self.frames or len(self.frames)!=len(self.poses) or any(
                a>=b for a,b in zip(self.frames,self.frames[1:])):
            raise ValueError('platform keys must have strictly increasing frame numbers')
        if not self.name:
            raise ValueError('platform needs a name')

    def at(self, frame):
        k = bisect_right(self.frames,frame)-1
        if k < 0:
            return None
        a = self.poses[k]
        if k+1 == len(self.frames) or self.frames[k] == frame:
            return a
        b = self.poses[k+1]
        t = (frame-self.frames[k])/(self.frames[k+1]-self.frames[k])
        def mix(x, y):
            return f32(x+(y-x)*t)
        return replace(a, center=complex(mix(a.center.real,b.center.real),mix(a.center.imag,b.center.imag)),
                       height=mix(a.height,b.height), yaw=a.yaw+(b.yaw-a.yaw)*t,
                       scale=tuple(mix(x,y) for x,y in zip(a.scale,b.scale)))

    def motion(self, frame, p):
        before, after = self.at(frame-1), self.at(frame)
        return after.motion(before,p)[0] if before and after else 0j


class Terrain:
    """Static map objects and moving tracks, stepped once per frame."""

    def __init__(self, tracks=(), stage=None, scenario=1, objects=()):
        self.world = World()
        self.tracks = tuple(tracks)
        for name, matrix in placements(stage, scenario, tuple(objects)) if stage else ():
            self.world.part(name, matrix)
        self.first = self.world.part(self.tracks[0].object, self.tracks[0].poses[0].matrix(), False) if tracks else 0
        for track in self.tracks[1:]:
            self.world.part(track.object, track.poses[0].matrix(), False)

    def step(self, frame):
        for index, track in enumerate(self.tracks, self.first):
            pose = track.at(frame)
            if pose is None:
                continue
            if track.at(frame-1) is None:
                self.world.place(index, pose.matrix())
            else:
                self.world.move(index, pose.matrix())

    def reset(self, frame, state, support=None):
        self.step(frame)
        index = None
        if support is not None:
            index = self.first + [t.name for t in self.tracks].index(support)
        self.world.reset(xyz(state.p, state.y), orientation(state), index)

    def name(self, index):
        if index is None:
            return None
        return self.tracks[index-self.first].name if index >= self.first and self.tracks else 'map'


@dataclass(frozen=True, slots=True)
class Contact:
    support: str | None = None
    landed: bool = False
    ceiling: bool = False
    touch: Touch = Touch()


def shift_skew(state, displacement):
    """Air CT root-joint offset D. Apply D once and undo 1/10 on steps 0..9."""
    if state.action != 'CT' or state.age >= 10 or displacement is None:
        return state
    x, dy, z = map(f32, displacement)
    d = complex(x,z)
    p = add(state.p,d) if state.age==0 else state.p
    y = f32(state.y+dy) if state.age==0 else state.y
    return replace(state, p=add(p,-mul(d,f32(.1))), y=f32(y-f32(dy*f32(.1))))


def orientation(state):
    if state.matrix is not None:
        return state.matrix
    return basis(align(UP, xyz(front(state.turn.yaw), 0.)))


def advance(state, pad, frame, terrain=None, contact=Contact(), ceiling=None, skew=None,
            *, takeoff=False):
    """Advance one frame. A buffered jump gets one final update of the old air control."""
    if contact.landed and not takeoff:
        raise ValueError('start a new action after landing')
    if terrain is not None:
        terrain.step(frame)
    if contact.touch.wall is not None:
        power = terrain.world.carry(contact.touch.wall, xyz(state.p, state.y))
        state = replace(state, v=wall_hit(state.v, contact.touch.wall_normal, power))
    if contact.ceiling:
        state = replace(state, vy=0., extending=False)
    state = shift_skew(state, skew)
    air = state.tick(pad.control, pad.held)
    if takeoff:
        air = replace(air.land(), vy=-3., y=f32(state.y-3.))
    if terrain is None:
        hit = ceiling is not None and air.y+160 > ceiling and air.vy > 0
        return replace(air, y=f32(ceiling-160)) if hit else air, Contact(ceiling=hit)
    velocity = xyz(air.v, air.vy)
    (x, y, z), touch = terrain.world.collide(xyz(state.p, state.y), orientation(air), velocity)
    return replace(air, p=complex(x, z), y=y), Contact(
        terrain.name(touch.ground), not takeoff and terrain.world.on_ground(velocity),
        touch.ceiling, touch)
