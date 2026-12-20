#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/../.."
src=research/kfr-cascade
d=$(mktemp -d)
echo "Output $d"
export OPENBLAS_NUM_THREADS=1
python3 -m unittest tools.romfs.test_cascade tools.romfs.test_kfr
python3 "$src/unpack.py" "$d"
r=${1:?Specify the extracted ROMFS root}
python3 tools/romfs/cascade.py "$r" search > "$d/finalgrid.csv"
python3 tools/romfs/kfr.py "$r" "$d"/{base8,sj1,rc232}.json --measured --between 99 --v19 "$d/v19.json" > "$d/meas.csv"
python3 tools/romfs/kfr_tsv.py "$d/meas.csv" 2 "$d" "$d/probe2.tsv"
python3 tools/romfs/kfr.py "$r" "$d"/{l65,l7,l75,r83,r9,l103,l113,edge1,edge2,l123}.json --between 49 --step .05 > "$d/left.csv"
python3 tools/romfs/kfr.py "$r" "$d"/{base8,sj1,rc232}.json --between 9 --step .2 --v19 "$d/v19.json" > "$d/right.csv"
python3 "$src/compare_results.py" "$d"
