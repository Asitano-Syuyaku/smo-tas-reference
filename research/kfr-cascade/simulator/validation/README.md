# Acceptance gate (offline)

The simulator receives only one anonymously named input TSV, one fixed scenario,
and the same local course mesh for every trial. There is no midpoint oracle
or one-profile-per-trial interface in the judge. A predicted trace is produced
in a fresh directory before comparison. Do not replace the simulator with a
wrapper that reads the validation set; file naming and directory separation
are a reproducibility convention, not a security sandbox.

```sh
python3 validation/validate.py --predict ./kfr_sim --mesh .build/course.kclcache \
  --trials .build/trials --json .build/acceptance.json
# Optional: exercise the judge's positive and deliberately perturbed controls
KFR_VALIDATION_TRIALS=.build/trials python3 validation/test_validate.py -v
```

Only exit **0** is a finite reference pass. **1** is a completed failed
comparison, **2** is blocked (e.g. missing/wrong-version source, bad or
partial trace, missing required frames/columns). Use the SHA-256 bindings for
the executable, mesh, g15 input, and optional fixed profile. Do not convert
input-only `PASS` into a claim a *new* candidate has run successfully in the
game. None of the tests invokes yuzu. The synthetic positive control proves
the judge can distinguish pass from fail; **it is not a simulator pass**.

## Frozen checks, before searching

- Compare the **vectors** of P[476]−P[475]−V[476], derived separately from
  predicted and observed trajectories. A correction value written separately
  in a CSV does not count. Position ≤1.0 u L2, velocity ≤0.25 u/F L2, wrapped
  Facing angle ≤2°, correction ≤0.05 u L2. All observed state labels in every scored window must agree; for each main labeled trial, also compare all recorded approach samples through F472. These are declared engineering
  thresholds, not known bounds on game accuracy. Timing events are exact
  watch frame matches (no best alignment).
- Positive control signatures: ascending Jump F476, first Run F477,
  near 30.4 u/F by F478, TJ vertical 25 at F480. Negatives stay in Jump at
  F477, F480 vertical 12. The predicted Jumpfire event is required to agree
  with the observed transition. Positive cases must independently produce a
  persistent floor record/counter at F476; the watch does not directly expose
  this counter. In failures a zero correction is not itself proof that there
  was no zero-depth contact.
- Through-run g15 uses race0's actually recorded samples. Match through
  F412 (normal up to F411, absolute from F412), RC/FJ/SJ, TJ and landing, QT
  trigger and exit position through F538. G15's F519 is missing; borrow only
  that F from v19 after confirming its shared measured frames agree. Do not
  interpolate other missing samples. Contact at ~Y1000 on 519 is required;
  engine state still reads Jump then Run at 520. QT F522 **velocity heading**
  ~259.515° is distinct from Facing ~303.027°. Test the velocity vector and
  positions across later frames, not just horizontal speed.
- Supplemental comparisons: r9 is a distinct left-side miss. v16/v17 share
  g15's upstream trajectory but have different inputs and exit velocity
  near QT. They test only the divergent segments and are not additional
  independent Jumpfire cases. These are known retrospective recordings, not
  a prospectively blinded game holdout. No known positive left-rock route
  is assumed.
- The six labeled input prefixes are distinct up to F476. The reference g15
  shares the base8 approach, so does not count as a seventh independent
  case at the rock. A repeated g-series prefix is never independent evidence.
- Multiple watch entries for a frame: use the last observed reading as in
  the source tools. Missing frames are *not* zeroes. A proposed predictor
  trace must have continuous, unique, finite rows from F298. Sign/angle
  conventions follow the watch: +Z=0°, +X=90°, right-handed atan2(vX,vZ).

| Reference | Magnitude of measured 476 correction (u) | F478 horizontal speed | F480 vY |
|---|---:|---:|---:|
| base8 | 0.648676 | 30.406129 | 25 |
| sj1 | 0.636223 | 30.349357 | 25 |
| rc232 | 0.841234 | 30.401036 | 25 |
| sj5 | 0.000205 | 23.854930 | 12 |
| rc138 | 0.000493 | 23.852798 | 12 |
| rcL | 0.000300 | 23.866411 | 12 |

The report's six_classification_count is class agreement only: a predictor
that always says “no” scores **3/6**, but is not a 3/6 physics pass.
The six individual pass flags also require trajectories, contact behavior
and predicted correction vectors to meet the bounds. Missing/invalid
evidence never unlocks search. The gate is a necessary test of these
specific recordings, not a sufficient proof for new inputs or a missing mesh.

### Independent prefix controls (localization only)

```sh
c++ -std=c++20 -O2 -ffp-contract=off validation/prefix_controls.cpp \
    src/input.cpp src/jumpfire.cpp -o .build/prefix_controls
.build/prefix_controls .build/course.kclcache .build/trials/g15.tsv
```

One stationary KCL solve from the ROM spawn placement produces the recorded
F297 position; the next world-down squat move produces F298. Separately,
given the **measured F314 state**, all three upright leg probes give the same
support normal on the course mesh. The normal-stick F315 lateral acceleration
from the control formula is approximately 0.2604 u/F² and recovers the observed
velocity within 0.0001 u/F. This checks neither normal-camera constancy at every
frame nor a continuous trajectory from spawn. These two diagnostics are **not**
an alternative to the input-only validator and are never linked into replay.

The six-input jump signature is deliberately local. As a counterexample,
`e4` and `e5` have the same measured ~0.64868 u F476 pushback as `base8`,
but different follow-up input: still Jump at F477, ~24 u/F horizontally and
vY=25 at F478. They are not additional “no contact” trials. When searching
a new input, distinguish the contact opportunity from a Run redirect, a TJ
and its eventual platform/QT exit.
