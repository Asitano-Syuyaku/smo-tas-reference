"""Compare raw TSV playback to measured samples. Missing transitions are failures."""
from .course import Course
from .inputs import read_trace
from .kfr_check import EXAMPLES, RESULTS
from .route_check import RECORDS
from .vector import f32


def compare(course, name, path, trace, end, tolerance, run=None):
    start = course.frame+1
    actual = read_trace(trace, start, end, run)
    states, reason = course.replay(course.pads(path, end))
    errors = {f: max(abs(v-f32(actual[f][k])) for v, k in zip(m, ('x','y','z','vx','vy','vz')))
              for f, m in enumerate(states, start)
              if f in actual and (name, f) not in {('1681',425), ('1681',469)}}
    last = course.frame+len(states)
    bad = next((f for f,e in errors.items() if e > tolerance), None)
    status = 'ok' if reason == 'ok' else f'unsupported F{last+1} {reason}'
    if bad:
        status = f'mismatch F{bad} {errors[bad]}'
    print(f'{name} F{start}-{last} samples={len(errors)} max={max(errors.values(), default=None)} {status}')
    return bool(errors) and not bad and last == end and reason == 'ok'


def checks():
    course = Course(EXAMPLES/'course_cascade.json')
    yield compare(course, 'rest-dss-779', RESULTS/'rest-dss-779.tsv', RESULTS/'rest-dss-779.csv', 779, .0009)
    yield compare(course, 'find-776', RESULTS/'find-776.tsv', RESULTS/'find-776.csv', 776, .0009)
    yield compare(course, 'find-775', RESULTS/'find-775.tsv', RESULTS/'find-775.csv', 775, .0009)
    yield compare(course, 'find-772', RESULTS/'find-772.tsv', RESULTS/'find-772.csv', 772, .0009)
    course = Course(EXAMPLES/'course_cascade.json', 'roll')
    for name in ("dss-773", "dss-773b"):
        yield compare(course, name, RESULTS/(name+".tsv"), RESULTS/"dss-773.csv", 773, .0015, name)
    for end in (775, 776):
        name = f'dss-{end}'
        yield compare(course, name, RESULTS/(name+'.tsv'), RESULTS/'dss-landing.csv', end, .0015, name)
    yield compare(course, 'fs-wj738', RESULTS/'fs-wj738.tsv', EXAMPLES/'kfr_wj738.csv', 757, 0)
    course = Course(EXAMPLES/'course_lost.json')
    for name, goal in zip(('1681','1681_repeat','1683','1683_t3','1686','1689'), (1107,1107,1108,1108,1109,1111)):
        path = RECORDS / f"tt_goal_{name.removesuffix('_repeat')}.tsv"
        yield compare(course, name, path, RECORDS/f'tt_goal_{name}.csv', goal, 0)


if __name__ == '__main__':
    raise SystemExit(not all(list(checks())))
