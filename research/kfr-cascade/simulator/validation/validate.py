#!/usr/bin/env python3
"""Pinned offline acceptance gate; observation files belong to the judge, never the simulator."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

SCHEMA = "kfr.cascade.acceptance/1"
YES = ("base8", "sj1", "rc232")
NO = ("sj5", "rc138", "rcL")
# These are *retrospective* branches, not new game trials. r9 diverges in
# rolling, v16/v17 share the g15 upstream route but diverge around landing.
EXTRA = ("r9", "v16", "v17")
BOUNDS = dict(position_u=1.0, velocity_upf=0.25, facing_deg=2.0,
              correction476_u=0.05, qt_speed_upf=0.25, qt_heading_deg=2.0)
# Exit speed and heading, and separately the route's continuation, are required.
POSITION, VELOCITY = ("x", "y", "z"), ("vx", "vy", "vz")
BOOLS = ("floor", "jumpfire", "qt_roll", "physical_valid")
ROOT = Path(__file__).resolve().parent
# Bind this instance of the judge, not a file edited during an ongoing run.
JUDGE_SHA = hashlib.sha256(Path(__file__).read_bytes()).hexdigest()


def sha(data):
    return hashlib.sha256(data).hexdigest()


def filehash(path):
    with path.open("rb") as f:
        d = hashlib.sha256()
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            d.update(chunk)
        return d.hexdigest()


def get_object(path):
    return json.loads(path.read_text(encoding="utf-8"))


def verify_fixture(trials, manifest, name):
    path = trials / name
    if name.endswith(".json"):
        value = get_object(path)
        digest = sha(json.dumps(value, separators=(",", ":"), sort_keys=True, allow_nan=False).encode())
    else:
        value = path.read_bytes()
        digest = sha(value)
    if digest != manifest[name]:
        raise ValueError("mismatched reference fixture: " + name)
    return value


def state_name(s):
    s = s.lower()
    for part, canon in (("roll", "Rolling"), ("squat", "Squat"), ("jump", "Jump"),
                        ("run", "Run"), ("spin", "SpinCap"), ("pivot", "Pivot"),
                        ("fall", "Fall"), ("wait", "Wait")):
        if part in s:
            return canon
    return s


def watch(samples):
    """Watch can repeat and skip frames; keep last real sample, never interpolate."""
    out = {}
    for r in samples:
        f = r["qtf"]
        if type(f) is not int:
            raise ValueError("noninteger watch frame")
        label = int(r["qts"]).to_bytes(8, "little").rstrip(b"\0").decode("ascii", "replace")
        out[f] = {k: float(r["qt" + key]) for k, key in zip((*POSITION, *VELOCITY, "facing"), "xyzuvwa")}
        if not all(math.isfinite(n) for n in out[f].values()):
            raise ValueError("nonfinite watch sample")
        out[f]["state"] = state_name(label)
    return out


def flag(s):
    if s in ("1", "true"):
        return True
    if s in ("0", "false"):
        return False
    raise ValueError("not a Boolean flag: %r" % s)


def trace(path, result_end):
    if path.stat().st_size > 4_000_000:
        raise ValueError("implausibly large replay trace")
    rows = {}
    with path.open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        header = reader.fieldnames or []
        required = {"frame", *POSITION, *VELOCITY, "facing", "state", *BOOLS, "floor_consecutive"}
        if not required.issubset(header) or len(header) != len(set(header)):
            raise ValueError("missing/duplicate replay columns: %s" % sorted(required - set(header)))
        for r in reader:
            if None in r or any(r[k] is None for k in header):
                raise ValueError("malformed CSV row")
            n = int(r["frame"])
            if n != (298 if not rows else next(reversed(rows)) + 1):
                raise ValueError("partial, duplicate or unordered replay; expected continuous watch frames from 298")
            obs = {k: float(r[k]) for k in (*POSITION, *VELOCITY, "facing")}
            if not all(math.isfinite(v) for v in obs.values()):
                raise ValueError("nonfinite replay at frame %d" % n)
            obs["state"] = state_name(r["state"])
            if not r["state"].strip():
                raise ValueError("empty state")
            obs.update({k: flag(r[k]) for k in BOOLS})
            obs["floor_consecutive"] = int(r["floor_consecutive"])
            count=obs["floor_consecutive"]
            if count<0 or (count>0)!=obs["floor"]:
                raise ValueError("floor flag disagrees with contact counter at %d" % n)
            if rows and obs["floor"] and count!=rows[n-1]["floor_consecutive"]+1:
                raise ValueError("broken floor history at %d" % n)
            rows[n] = obs
    if not rows or max(rows) != result_end:
        raise ValueError("missing final required frame %d" % result_end)
    return rows


def vec(row, keys):
    return tuple(row[k] for k in keys)


def angle_dist(a, b):
    return abs((a-b+180) % 360-180)


def heading(r):
    return math.degrees(math.atan2(r["vx"], r["vz"])) % 360


def speed(r):
    return math.hypot(r["vx"], r["vz"])


def corr(rows):
    a, b = rows[475], rows[476]
    return tuple(b[k]-a[k]-b[v] for k, v in zip(POSITION, VELOCITY))


def fmt(x):  # presentation only; compare unrounded numbers.
    return round(x, 7)


def classify(rows):
    # Explicit observable definition for these six inputs, not a universal
    # Jumpfire threshold, and a state name alone cannot produce a PASS.
    return rows[476]["state"] == "Jump" and rows[477]["state"] == "Run" and rows[480]["vy"] > 24


def segment(pred, truth, first, last):
    frames = [f for f in range(first, last+1) if f in truth]
    if not frames:
        raise ValueError("segment has no recorded evidence")
    if any(f not in pred for f in frames):
        raise ValueError("predictor skipped observed frames")
    def errs(f):
        return (math.dist(vec(pred[f], POSITION), vec(truth[f], POSITION)),
                math.dist(vec(pred[f], VELOCITY), vec(truth[f], VELOCITY)),
                angle_dist(pred[f]["facing"], truth[f]["facing"]))
    values = [errs(f) for f in frames]
    limits = tuple(BOUNDS[k] for k in ("position_u", "velocity_upf", "facing_deg"))
    worst = [max(range(len(frames)), key=lambda i: values[i][j]) for j in range(3)]
    bad = next((i for i,v in enumerate(values) if any(e>t for e,t in zip(v,limits))), None)
    first_state = next((f for f in frames if truth[f]["state"] != pred[f]["state"]), None)
    return {"pass": bad is None and first_state is None, "samples":len(frames), "missing_watch_frames": [f for f in range(first,last+1) if f not in truth],
            "first_trajectory_mismatch": None if bad is None else {"frame":frames[bad],
                 "errors":[fmt(x) for x in values[bad]]},
            "first_state_mismatch":first_state,
            **{k:{"error":fmt(values[i][j]), "frame":frames[i]} for j,(k,i) in enumerate(zip(("max_position_u","max_velocity_upf","max_facing_deg"),worst))}}


def case_metrics(pred, truth, target, first=473, last=480):
    if not all(f in truth and f in pred for f in range(first,last+1)):
        raise ValueError("missing evidence at contact window")
    if classify(truth) != target:
        raise ValueError("supplied label disagrees with observed run and TJ")
    pt, pp = corr(truth), corr(pred)
    ce = math.dist(pt, pp)
    if not ((target and math.hypot(*pt) > 0.3) or (not target and math.hypot(*pt) < 0.001)):
        raise ValueError("reference lost 476F correction separation")
    sp = segment(pred,truth,first,last)
    predicted = classify(pred)
    # Contact counter and flags are predictions. No floor flag is exposed in
    # these watch files: zero measured correction alone does not disprove a
    # zero-depth contact in the failed runs.
    held = pred[475]["floor"] and pred[476]["floor"] and pred[476]["floor_consecutive"] >= 2
    flagged = any(pred[f]["jumpfire"] for f in range(475, 480))
    ok = (predicted == target and flagged == target and ce <= BOUNDS["correction476_u"] and
          (not target or held) and sp["pass"] and sp["first_state_mismatch"] is None)
    return {"pass":ok,"expected_jumpfire":target,"predicted_jumpfire":predicted,
        "simulator_flagged_jumpfire":flagged,"expected_correction476":[fmt(x) for x in pt], "predicted_correction476":[fmt(x) for x in pp],
        "correction_error_u":fmt(ce), "predicted_ground475":pred[475]["floor"], "predicted_ground476":pred[476]["floor"],
        "predicted_continuous_floor476":pred[476]["floor_consecutive"],
        "expected_state477": truth[477]["state"], "predicted_state477":pred[477]["state"],
        "expected_speed478":fmt(speed(truth[478])), "predicted_speed478":fmt(speed(pred[478])),
        "expected_vy480":fmt(truth[480]["vy"]), "predicted_vy480":fmt(pred[480]["vy"]), "trace":sp}


def target_floor(pred):
    # Do not identify landing by first Run: watch is still Jump on 519 and
    # Run on 520. Require floor contact AND the target platform height.
    return next((f for f in range(510,526) if pred[f]["floor"] and abs(pred[f]["y"]-1000) <= 0.1 and pred[f]["vy"] < 0),None)


def qt_metrics(pred, truth, end):
    land, rolls = target_floor(pred), [f for f in range(515,531) if pred[f]["state"]=="Rolling" and pred[f]["qt_roll"]]
    rframe = rolls[0] if rolls else None
    at, ap = truth[522], pred[522]
    distance = math.dist(vec(pred[519],POSITION),vec(truth[519],POSITION))
    delta_speed, delta_heading = abs(speed(ap)-speed(at)),angle_dist(heading(ap),heading(at))
    tail=segment(pred,truth,522,end)
    return {"pass":land==519 and rframe==522 and distance<=BOUNDS["position_u"]
        and delta_speed<=BOUNDS["qt_speed_upf"] and delta_heading<=BOUNDS["qt_heading_deg"]
        and tail["pass"], "expected_land_frame":519, "predicted_land_frame":land,
        "expected_land_xyz":vec(truth[519],POSITION),"predicted_xyz_at_519":vec(pred[519],POSITION),
        "expected_qt_frame":522,"predicted_qt_frame":rframe,
        "expected_horizontal_speed522":fmt(speed(at)), "predicted_horizontal_speed522":fmt(speed(ap)),
        "expected_velocity_heading522":fmt(heading(at)),"predicted_velocity_heading522":fmt(heading(ap)), "through_exit":tail}


def predict(exe,mesh,payload,end,profile):
    with tempfile.TemporaryDirectory(prefix="kfr-replay-") as work:
        tmp=Path(work)
        (tmp/"input.tsv").write_bytes(payload)
        argv=[str(exe),"replay","--mesh",str(mesh),"--tsv","input.tsv","--out","trajectory.csv","--end",str(end)]
        if profile: argv.extend(("--profile",str(profile)))
        result=subprocess.run(argv,cwd=tmp,stdin=subprocess.DEVNULL,capture_output=True,timeout=60,check=False)
        if result.returncode!=0:
            raise ValueError("replay failed (%d): %s"%(result.returncode,result.stderr.decode(errors="replace")[-500:]))
        return trace(tmp/"trajectory.csv",end)


def run(trials,exe,mesh,profile):
    # Freeze all ten invocations to the same bytes; another worker or a local
    # rebuild may otherwise swap out the binary between cases.
    with tempfile.TemporaryDirectory(prefix="kfr-acceptance-") as directory:
        work=Path(directory)
        solver=Path(shutil.copy2(exe,work/"predictor"))
        scene=Path(shutil.copyfile(mesh,work/"geometry"))
        setup=Path(shutil.copyfile(profile,work/"setup")) if profile else None
        return run_pinned(trials,solver,scene,setup)


def run_pinned(trials,exe,mesh,profile):
    manifest_bytes=(ROOT/"fixtures.json").read_bytes()
    mf=json.loads(manifest_bytes)["sha256"]
    hash_files={k:filehash(v) for k,v in (("predictor_sha256",exe),("geometry_sha256",mesh)) }
    hash_files["profile_sha256"]=filehash(profile) if profile else None
    data={}
    # The simulation never receives a watch, trial ID, classification, or
    # validation-derived initial state. The temporary workdir only has one
    # renamed input. This is API separation, not a security sandbox.
    for name in (*YES,*NO,*EXTRA,"g15"):
        data[name+".tsv"]=verify_fixture(trials,mf,name+".tsv")
    for name in (*YES,*NO,*EXTRA,"race0","v19"):
        data[name+".json"]=watch(verify_fixture(trials,mf,name+".json"))
    results={}
    replays={}
    blocked={}
    for name,end in [(s,480) for s in YES+NO]+[("g15",538),("r9",480),("v16",534),("v17",534)]:
        try:
            replays[name]=predict(exe,mesh,data[name+".tsv"],end,profile)
        except (OSError,ValueError,KeyError,TypeError,OverflowError,csv.Error,subprocess.TimeoutExpired) as e:
            blocked[name]=str(e)
    for n in YES+NO:
        if n not in replays:
            results[n]={"pass":False,"expected_jumpfire":n in YES,"predicted_jumpfire":None,"error":blocked[n]}
            continue
        p,t=replays[n],data[n+".json"]
        results[n]=case_metrics(p,t,n in YES)
        first=min(f for f in t if 298<=f<=473)
        entry=segment(p,t,first,472)
        results[n]["observed_approach"]={"first_frame":first,**entry}
        results[n]["pass"] &= entry["pass"]
    truth=data["race0.json"].copy()
    fallback=data["v19.json"]
    if 519 in truth:
        raise ValueError("unexpected recording version; g15 landing attribution must be reviewed")
    overlap=sorted(f for f in set(truth)&set(fallback) if 300<=f<=536)
    if len(overlap)<215 or any(truth[f]!=fallback[f] for f in overlap):
        raise ValueError("v19 no longer corroborates race0 for observed overlap")
    truth[519]=fallback[519]            # only documented missing landing; no invented samples.
    if "g15" in replays:
        g=replays["g15"]
        transitions=[298,300,411,412,437,438,442,443,470,473,474,475,476,477,478,479,480,519,520,521,522]
        trans_bad=[{"frame":f,"expected":truth[f]["state"],"predicted":g[f]["state"]} for f in transitions if g[f]["state"]!=truth[f]["state"]]
        base={"prefix":segment(g,truth,298,412),"rc_fj_sj":segment(g,truth,413,480),
              "tj_landing":segment(g,truth,481,521),"qt":qt_metrics(g,truth,538),
              "contact":case_metrics(g,truth,True),"event_state_errors":trans_bad,
              "source":"g15.tsv with race0.json. 519 is from v19.json, equal on all available shared frames F300..536.",
              "common_observed_frames_with_v19":len(overlap)}
        base["pass"]=all(base[k]["pass"] for k in ("prefix","rc_fj_sj","tj_landing","qt","contact")) and not trans_bad
    else: base={"pass":False,"error":blocked["g15"]}
    extra={}
    n="r9"
    if n in replays:
        p,t=replays[n],data[n+".json"]
        left=case_metrics(p,t,False)
        first=min(f for f in t if 298<=f<=473)
        approach=segment(p,t,first,472)
        extra[n]={"contact":left,"observed_approach":{"first_frame":first,**approach},"pass":left["pass"] and approach["pass"],"role":"distinct left approach; not a positive left Jumpfire"}
    else: extra[n]={"pass":False,"error":blocked[n]}
    for n in ("v16","v17"):
        if n not in replays:
            extra[n]={"pass":False,"error":blocked[n]}
            continue
        p=replays[n];t=data[n+".json"]
        # Separate tests of close-to-landing inputs, not extra independent
        # rock contacts or a claim of blind validation.
        qt=qt_metrics(p,t,534)
        extra[n]={"qt":qt,"pass":qt["pass"],"role":"QT variation; same upstream baseline is not another Jumpfire test"}
    sixpass=all(q["pass"] for q in results.values());cal=sixpass and base["pass"];ho=all(q["pass"] for q in extra.values())
    valid=not blocked and all(r["physical_valid"] for trace_ in replays.values() for r in trace_.values())
    # physical_valid is the model's voluntary confidence flag, not evidence.
    # A numeric/reference pass is sufficient only for *estimated* searches.
    passed=cal and ho
    return {"schema":SCHEMA, "scope":"input_only_race_to_qt","status":("PASS" if passed else "BLOCKED" if blocked else "FAIL"), "blocked":blocked,
            "search_ready":passed,"game_replay_verified":False,"calibration_pass":cal,"holdout_pass":ho,
            "model_declared_all_rows_physical_valid":valid,"six_case_pass":sixpass,
            "six_classification_count":sum(q["predicted_jumpfire"]==q["expected_jumpfire"] for q in results.values()),
            "six_count":6,"tolerance":BOUNDS,"cases":results,"g15":base,"retrospective_checks":extra,
            "base_input_sha256":sha(data["g15.tsv"]), **hash_files,
            "judge_sha256":JUDGE_SHA,"fixture_manifest_sha256":sha(manifest_bytes)}


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--trials",type=Path,required=True,help="output of research/kfr-cascade/unpack.py")
    ap.add_argument("--predict","--predictor",dest="exe",type=Path,required=True,help="C++ kfr_sim executable")
    ap.add_argument("--mesh","--geometry",dest="mesh",type=Path,required=True)
    ap.add_argument("--profile",type=Path,help="one fixed course/spawn profile shared by EVERY run")
    ap.add_argument("--json",type=Path,help="write complete report to this file; otherwise stdout")
    args=ap.parse_args()
    try:
        report=run(args.trials.resolve(),args.exe.resolve(),args.mesh.resolve(),args.profile.resolve() if args.profile else None)
    except (OSError,ValueError,KeyError,TypeError,OverflowError,csv.Error,subprocess.TimeoutExpired) as ex:
        report={"schema":SCHEMA,"scope":"input_only_race_to_qt","status":"BLOCKED","search_ready":False,"game_replay_verified":False,"reason":str(ex)}
    text=json.dumps(report,ensure_ascii=False,allow_nan=False,indent=2)+"\n"
    if args.json:
        args.json.write_text(text,encoding="utf-8")
        print("gate:",report["status"],"report:",args.json)
    else: sys.stdout.write(text)
    return {"PASS":0,"FAIL":1,"BLOCKED":2}[report["status"]]

if __name__=="__main__": raise SystemExit(main())
