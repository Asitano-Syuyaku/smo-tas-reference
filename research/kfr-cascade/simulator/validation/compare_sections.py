"""Offline seeded diagnostics. Run from the simulator directory after make."""
import csv
import math
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

data = Path('validation/mismatch')
mesh = '.build/course.kclcache'


def measured(script):
    with script.with_name(script.stem + '-measured.csv').open() as f:
        rows = csv.reader(f)
        next(rows)
        return {int(r[0]): [*map(float, r[1:9]), r[9]] for r in rows}


def trace(driver, script, seed):
    output = subprocess.check_output([driver, mesh, script],
                                     input=seed, text=True)
    return list(csv.reader(output.splitlines()))[1:]


def rolls(driver):
    seeds = (data / 'seeds.txt').read_text().splitlines()
    print('case max(sim/ref) min(sim/ref) first_dh_gt_0.01 pos614 missing')
    for script in sorted(data.glob('c*.tsv')):
        ref = measured(script)
        sample = ref[527][:6] + [ref[527][7]]
        seed, = [line.split(maxsplit=2)[2] for line in seeds
                 if math.dist(sample, list(map(float, line.split()[2:]))) < .0001]
        pred = {int(r[0]): list(map(float, r[1:])) for r in trace(driver, script, seed)}
        a = [pred[i][3] for i in range(528, 615)]
        b = [ref[i][6] for i in range(528, 615) if i in ref]
        first = next((i for i in pred if i in ref and abs(pred[i][3] - ref[i][6]) > .01), '-')
        print(script.stem, f'{max(a):.5f}/{max(b):.5f} {min(a):.5f}/{min(b):.5f}',
              first, f'{math.dist(pred[614][:3], ref[614][:3]):.4f}', sorted(pred.keys() - ref.keys()))



def transitions(rows):
    state = 'Rolling'
    changes = []
    for i, row in rows.items():
        if 430 < i <= 527 and row[8] != state:
            state = row[8]
            changes.append(f'{i}{state}')
    return ' '.join(changes)


def fronts(driver):
    labels = dict(ateRolli='Rolling', ateRunHa='Run', ateJump='Jump',
                  ateSpinC='SpinCap', ateSquat='Squat')
    print('case transitions(sim/ref) max_position_error h527(sim/ref) missing')
    # Some watches drop the seed frame. Only share across identical prefixes.
    scripts = sorted((data / 'front').glob('*.tsv'))
    samples = {script: measured(script) for script in scripts}
    keys = {script: tuple(script.read_text().splitlines()[:434]) for script in scripts}
    shared = {}
    for script, ref in samples.items():
        if 430 in ref:
            shared.setdefault(keys[script], set()).add(tuple(ref[430]))
    for script, ref in samples.items():
        for row in ref.values():
            row[8] = labels.get(row[8], row[8])
        if 430 in ref:
            sample = ref[430]
        else:
            sample, = shared[keys[script]]
        seed = ' '.join(map(str, [*sample[:6], sample[7]]))
        pred = {int(r[0]): [*map(float, r[1:9]), r[9]] for r in trace(driver, script, seed)}
        err = max(math.dist(pred[i][:3], ref[i][:3]) for i in pred if i in ref)
        print(script.stem, transitions(pred), '/', transitions(ref),
              f'{err:.3f} {pred[527][6]:.4f}/{ref[527][6]:.4f}',
              'missing', sorted(pred.keys() - ref.keys()))


if __name__ == '__main__':
    with TemporaryDirectory(dir='validation') as tmp:
        for name, compare in [('seeded_roll', rolls), ('front_half', fronts)]:
            driver = Path(tmp) / name
            subprocess.run(['c++', '-std=c++20', '-O2', '-ffp-contract=off', '-Isrc',
                            f'validation/{name}.cpp', '.build/obj/input.o',
                            '.build/obj/jumpfire.o', '.build/obj/motion.o',
                            '-o', driver], check=True)
            compare(driver)
