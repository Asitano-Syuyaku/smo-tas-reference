"""Replay the airborne parts of a Tree Triple, up to the wall reached by the last Cap Bounce.

The first three jumps are on swaying leaves whose motion was measured.

The TSV is the 16.97 s run. Leaf matrices are keyed by the frame on which Mario meets them.
Running on the leaves between the jumps is outside the model, so each jump has its own start. "controls" holds the measured input where a turning camera deflects it.
"""
import json
from pathlib import Path

from .inputs import read_trace
from .replay import compare, replay

EXAMPLES = Path(__file__).resolve().parent / 'examples'
TSV = EXAMPLES.parents[2] / 'research/tree-triple/tt_goal_1697.tsv'
TERRAIN = dict(stage='ClashWorldHomeStageMap', scenario=6, objects=['ClashWorldHomeGround000'])


def segments():
    data = json.loads((EXAMPLES / 'tree_triple.json').read_text())
    platforms = [dict(name='stem', object='ClashWorldHomeTree000/Stem', dynamic=False,
                      keys=[dict(frame=0, matrix=data['stem'])])]
    for name, frames in data['leaves'].items():
        platforms.append(dict(name=name, object='ClashWorldHomeLeaf000/Leaf',
                              keys=[dict(frame=int(f), matrix=m) for f, m in frames.items()]))
    for name, segment in data['segments'].items():
        terrain = dict(TERRAIN, switched=segment.pop('switched', {}))
        near = platforms if segment['frame'] < 324 else ()  # leaves were measured up to here
        yield name, dict(segment, terrain=terrain, platforms=near)


def results():
    for name, config in segments():
        with TSV.open(encoding='utf-8-sig') as lines:
            samples = list(replay(config, lines))
        yield name, compare(samples, read_trace(EXAMPLES / 'tree_triple.csv', config['frame']+1, config['end']))


if __name__ == '__main__':
    for name, r in results():
        print(f"{name}: position {r['position_exact']}/{r['compared']}, "
              f"velocity {r['velocity_exact']}, facing {r['yaw_exact']}")
