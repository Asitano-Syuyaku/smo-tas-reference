"""順序と候補、数値の回帰チェック。"""
import csv
from pathlib import Path
import sys
import math

for name in ('finalgrid.csv', 'meas.csv', 'left.csv', 'right.csv'):
    ref = Path(__file__).parent/'results'/name
    with ref.open() as f, (Path(sys.argv[1])/name).open() as g:
        for line, (expected, actual) in enumerate(zip(csv.reader(f), csv.reader(g), strict=True), 1):
            for x, y in zip(expected, actual, strict=True):
                if x != y and not math.isclose(float(x), float(y), abs_tol=1e-6, rel_tol=1e-10):
                    raise ValueError((name, line, x, y))
    print(name, line-1, 'rows OK')
