#!/usr/bin/env bash
# Offline check only: no large search, deployment, game or network.
set -euo pipefail
if [[ $# != 3 ]]; then
    echo 'usage: test/run_vm_checks.sh COURSE_CACHE TRIALS_DIR FRESH_REPORT.json' >&2
    exit 2
fi
mesh="$(realpath "$1")"
trials="$(realpath "$2")"
report="$(realpath -m "$3")"
if [[ -e "$report" ]]; then
    echo 'use a new acceptance report path' >&2
    exit 2
fi
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
make
temp="$(mktemp -d)"
trap 'rm -rf -- "$temp"' EXIT
CXX=${CXX:-c++}
flags=(-std=c++20 -O2 -ffp-contract=off -I src)
"$CXX" "${flags[@]}" test/input_test.cpp src/input.cpp -o "$temp/input-test"
"$temp/input-test" "$trials/g15.tsv"
python3 test/test_geometry.py --course-cache "$mesh"
python3 test/test_jumpfire.py
"$CXX" "${flags[@]}" test/motion_test.cpp src/input.cpp src/motion.cpp src/jumpfire.cpp -o "$temp/motion-test"
"$temp/motion-test"
KFR_VALIDATION_TRIALS="$trials" python3 validation/test_validate.py -v
python3 test/search_test.py -v
python3 test/cli_smoke.py --binary ./kfr_sim --mesh "$mesh" --tsv "$trials/g15.tsv"
python3 validation/validate.py --predict ./kfr_sim --mesh "$mesh" --trials "$trials" --json "$report"
