"""Replay a TSV air segment and optionally compare against an independent watch CSV."""
import argparse
import json
from pathlib import Path

from .inputs import read_trace
from .replay import compare, replay, write_csv


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('scenario', type=Path)
    parser.add_argument('--tsv', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--watch', type=Path)
    parser.add_argument('--run')
    args = parser.parse_args()
    try:
        base = args.scenario.parent
        config = json.loads(args.scenario.read_text(encoding='utf-8-sig'))
        with args.tsv.open(encoding='utf-8-sig') as lines:
            samples = list(replay(config,lines,base))
        if args.watch:
            seen = read_trace(args.watch,samples[0].frame,samples[-1].frame,args.run)
            print(json.dumps(compare(samples,seen),ensure_ascii=False))
        with args.out.open('x',newline='',encoding='utf-8') as stream:
            write_csv(samples,stream)
    except (OSError,ValueError,KeyError,TypeError,IndexError) as exc:
        parser.error(str(exc))


if __name__ == '__main__':
    main()
