"""Replay the Cascade measurements around the appearing cloud and the stump.

cloud_sj: 25 inputs from SJ to the cloud. cloud_mixed: 16 random inputs with wall contacts and
buffered jumps, cut at the first event outside the model (see `stop`). Where the camera turned
the absolute stick, `controls` holds the direction read from the game.
"""
import json
from pathlib import Path

from .inputs import read_trace
from .replay import compare, replay
from .vector import f32

EXAMPLES = Path(__file__).resolve().parent / 'examples'

TERRAIN = dict(stage='WaterfallWorldHomeStageMap', scenario=5, objects=['WaterfallWorldHomeGround000'])
REGION = (9200., 100., 2300.), (11200., 1500., 4100.)  # around the cloud and the stump


def segments():
    data = json.loads((EXAMPLES / 'cloud_sj.json').read_text())
    mixed = json.loads((EXAMPLES / 'cloud_mixed.json').read_text())
    for name, run in (*data['runs'].items(), *mixed.items()):
        seed = data['seeds'][run['seed']].copy()
        start = seed.pop('cloud_start')
        start = run.get('cloud_start', start)
        # Explicit scale samples avoid interpolation between rounded endpoints.
        keys = [dict(frame=start+age, center=[10394.4697265625, 600., 3323.401611328125],
                     yaw=-45, scale=f32(max(.2, (age-2)/7))) for age in range(10)]
        cloud = dict(name='cloud', object='CapAppearTargetStepA', keys=keys)
        config = dict(seed, end=run['end'], offset=-seed['frame'], action='SJ', terrain=TERRAIN,
                      platforms=[cloud], events=run.get('events', []), controls=run.get('controls', {}))
        yield name, config, ['/absStick on', *run['inputs']]


def results():
    mixed = json.loads((EXAMPLES / 'cloud_mixed.json').read_text())
    for name, config, lines in segments():
        first, last = config['frame']+1, config['end']
        samples = list(replay(config, lines))
        if [s.frame for s in samples] != list(range(first, last+1)):
            raise ValueError(f'{name}: prediction ended before F{last}')
        source = 'cloud_mixed.csv' if name in mixed else 'cloud_sj.csv'
        yield name, compare(samples, read_trace(EXAMPLES / source, first, last, name))


def main():
    print('run   position   velocity   yaw   max_yaw_deg   first_position   first_velocity')
    totals = [0]*6
    for name, r in results():
        n = r['compared']
        counts = (r['position_exact'], n, r['velocity_exact'], n, r['yaw_exact'], r['yaw_compared'])
        totals = [a+b for a, b in zip(totals, counts)]
        print(name, '{}/{}   {}/{}   {}/{}'.format(*counts), r['yaw_max'],
              r['position_first'], r['velocity_first'])
    print('total   {}/{}   {}/{}   {}/{}'.format(*totals))


if __name__ == '__main__':
    main()
