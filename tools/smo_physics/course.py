"""Load a course, including its moving actors, without action schedules."""
import json
import math
from pathlib import Path

from .inputs import window
from .native import ACTIONS
from .replay import track
from .romfs import joint_heights, placements
from .scene import Terrain
from .sim import simulate
from .vector import f32


def target(obj):
    return (*obj['center'], obj['radius'], obj.get('horizontal', 1.e9), obj.get('sensorY', 0),
            obj.get('minY', -1.e9), int(obj.get('grounded', False)),
            ACTIONS.index(obj['action']) if 'action' in obj else -1, int(obj.get('capture', False)))


class Course:
    def __init__(self, path, start='default'):
        self.spec = cfg = json.loads(Path(path).read_text())
        self.start = cfg['starts'][start]
        self.frame = self.start['frame']
        self.offset = cfg.get('offset', 0)
        self.end = cfg['end']
        if self.start['action'] not in ACTIONS or len(self.start['state']) != 20:
            raise ValueError('invalid initial player')
        stage, scenario = cfg['stage'], cfg['scenario']
        tracks = [track(p) for p in cfg.get('platforms', ())]
        scene = Terrain(tracks, stage, scenario, cfg['objects'], boxes=cfg.get('boxes'))
        self.world = w = scene.world
        for obj in cfg.get('parts', ()):
            w.part(obj['mesh'], obj['matrix'])
        self.config = [-1, 0, 0, -1, 0, 0, 0, 0, -1, 0]
        self.data = [0, 0, 0]
        if leaf := cfg.get('leaves'):
            first = w.part(leaf['mesh'], leaf['matrix'], True, True)
            if first > 3:
                raise ValueError('too many parts before leaves')
            for _ in range(2):
                w.part(leaf['mesh'], leaf['matrix'], True, True)
            self.config[:3] = first, leaf['seed'], leaf['wind']
            self.data = leaf['origin'].copy()
        if switch := cfg.get('button'):
            (_, base), = placements(stage, scenario, (switch['actor'],))
            w.part(switch['base'], base)
            button = w.part(switch['body'], base, True, True)
            land, on = (joint_heights(switch['animation'], a, switch['joint']) for a in ('ReactionLand', 'On'))
            self.config[3:8] = button, len(land), len(on), *switch['cutscene']
            self.data.extend((*land, *on))
            for name, matrix in placements(stage, scenario, tuple(switch['enables']), True):
                if name in switch.get('quarterTurns', ()):
                    c = f32(math.cos(f32(math.pi / 2)))
                    matrix = (c, *matrix[1:10], c, matrix[11])
                w.part(name, matrix)
        if clouds := cfg.get('clouds'):
            if len(clouds) > 3 or cfg.get('leaves') or cfg.get('button'):
                raise ValueError('at most three clouds, without leaves or a button')
            for cloud in clouds:
                # The appearance of CapAppearTargetStepB is not checked.
                if cloud['object'] not in ('CapAppearTargetStepA', 'CapAppearTargetStepC'):
                    raise ValueError(f"unsupported cloud {cloud['object']}")
                key = dict(frame=0, center=cloud['center'], yaw=cloud.get('yaw', 0))
                full = track(dict(name='cloud', object=cloud['object'], keys=[key])).poses[0].matrix()
                index = w.part(cloud['object'], full, False, True)
                if self.config[8] < 0:
                    self.config[8] = index
            self.config[9] = len(clouds)
        if tracks:
            for f in range(self.frame, self.end+1):
                scene.step(f)
                if f > self.frame:
                    w.keep_frame()
        self.moving = bool(tracks)

    def pads(self, path, end=None):
        with Path(path).open(encoding='utf-8-sig') as src:
            return list(window(src, self.frame+self.offset+1, (end or self.end)+self.offset,
                               self.spec.get('camera_yaw')))

    def replay(self, pads, *, detail=False):
        return simulate(self.world, self.start['state'], self.start['action'], pads, self.config, self.data,
                        target(self.spec["goal"]), detail=detail)
