#!/usr/bin/env python3
"""Offline planning and reduction for explicit KFRCascade5 grids; no API calls or simulation."""
import argparse, collections, hashlib, json, math, re, sys
from dataclasses import asdict
from pathlib import Path
import search

MAX_SHARDS=1024
MAX_TOTAL=5000000
MAX_PER_SHARD=50000
SAME=('input_sha256','predictor_sha256','geometry_sha256','profile_sha256','acceptance_sha256','search_sha256',
      'route_target_xz','left_axis','right_axis','left_marker_radius','required_rock_face','exit_compare_frame')

def encode(x): return (json.dumps(x,sort_keys=True,indent=2,allow_nan=False)+'\n').encode()
def sha(b): return hashlib.sha256(b).hexdigest()
def read(path):
    with path.open(encoding='utf-8') as f:return json.load(f)
def require(test,message):
    if not test:raise ValueError(message)

def split(grid,nshards,cap):
    """Recursively bisect largest remaining disjoint hyperrectangle; no input enumeration."""
    keys=[k for k in asdict(search.BASE) if k in grid]
    ns=[len(grid[k]) for k in keys]
    total=math.prod(ns)
    require(1<=nshards<=min(total,MAX_SHARDS) and 1<=total<=cap<=MAX_TOTAL,'invalid tuple cap or shard count')
    rectangles=[tuple((0,n) for n in ns)]
    def volume(r):return math.prod(b-a for a,b in r)
    while len(rectangles)<nshards:
        where=max(range(len(rectangles)),key=lambda i:volume(rectangles[i]))
        r=rectangles.pop(where)
        axis=max(range(len(keys)),key=lambda i:r[i][1]-r[i][0])
        lo,hi=r[axis];m=(lo+hi)//2;require(lo<m<hi,'cannot split empty rectangle')
        for interval in ((lo,m),(m,hi)):rectangles.append(r[:axis]+(interval,)+r[axis+1:])
    jobs=[]
    for i,r in enumerate(sorted(rectangles)):
        doc={k:grid[k][lo:hi] for k,(lo,hi) in zip(keys,r)}
        size=volume(r);require(size<=MAX_PER_SHARD,'shard exceeds 50,000 tuples: request more shards')
        jobs.append((dict(id=f'part-{i:04d}',count=size,intervals=r,grid_sha256=sha(encode(doc))),doc))
    return jobs

def make_plan(gridfile,n,cap,out):
    # Validate every declared input using the searcher's quantization/range contract, never iterate its tuples.
    search.exact_grid(gridfile,cap)
    grid=read(gridfile);jobs=split(grid,n,cap)
    out.mkdir(parents=True,exist_ok=False)
    manifest=dict(schema='kfr.grid.plan/1',source_sha256=search.digest(gridfile),search_sha256=search.digest(search.__file__),
                  planner_sha256=search.digest(__file__),global_grid=grid,tuple_count=sum(d['count'] for d,_ in jobs),
                  shards=[d for d,_ in jobs],cap=cap)
    for d,doc in jobs:(out/(d['id']+'.json')).write_bytes(encode(doc))
    (out/'plan.json').write_bytes(encode(manifest))
    return manifest

def global_index(p,lookups):
    result=0
    for k,index in lookups.items():
        value=getattr(p,k)
        if value not in index:raise ValueError('result parameters not in declared grid')
        result=result*len(index)+index[value]
    return result

def top_add(top,row,p,ordinal):
    h=row['script_sha256'];score=(search.rank(row['metrics']),ordinal)
    # All rows are considered, not just each worker's pre-truncated top ten.
    for i,(old,oldrow,oldp) in enumerate(top):
        if oldrow['script_sha256']==h:
            if score<old:top.pop(i)
            else:return
            break
    top.append((score,row,p));top.sort(key=lambda x:x[0]);del top[10:]

def reduce_results(plan_dir,results,base,gate,out):
    m=read(plan_dir/'plan.json');require(m.get('schema')=='kfr.grid.plan/1','invalid plan')
    require(m.get('planner_sha256')==search.digest(__file__) and m.get('search_sha256')==search.digest(search.__file__),'planner/scorer changed; re-plan')
    grid=m['global_grid'];keys=[k for k in asdict(search.BASE) if k in grid]
    lookups={k:{v:i for i,v in enumerate(grid[k])} for k in keys}
    jobs=split(grid,len(m['shards']),m['cap'])
    require(encode(m['shards'])==encode([d for d,_ in jobs]) and m['tuple_count']==sum(d['count'] for d,_ in jobs),'invalid shard coverage')
    g=read(gate)
    require(g.get('schema')=='kfr.cascade.acceptance/1' and g.get('scope')=='input_only_race_to_qt' and g.get('status')=='PASS'
            and all(g.get(k) is True for k in ('search_ready','calibration_pass','holdout_pass','six_case_pass'))
            and g.get('six_count')==6 and g.get('six_classification_count')==6,'not a passing validation gate')
    require(search.digest(base)==g['base_input_sha256'],'wrong baseline')
    template=search.Template(base.read_text(encoding='utf-8-sig'))
    signature=None;top=[];total=0;counts=collections.Counter()
    for d,sub in jobs:
        path=results/d['id'];s=read(path/'summary.json')
        require(search.digest(plan_dir/(d['id']+'.json'))==d['grid_sha256'],'shard grid changed')
        require(s.get('schema')=='kfr.search/1' and s.get('plan')=='finite_cartesian' and s.get('evidence')=='simulation_only'
                and s.get('mode')=='search' and s.get('runtime')=='offline_grid' and s.get('game_replay_verified') is False,'missing completed simulation-only grid')
        require(s.get('grid_sha256')==d['grid_sha256'] and s['grid_tuples']==d['count'] and
                s['search_sha256']==m['search_sha256'] and s['budget']==d['count'],'wrong shard job')
        require(s['acceptance_sha256']==search.digest(gate) and s['input_sha256']==g['base_input_sha256'] and
                all(s[k]==g[k] for k in ('predictor_sha256','geometry_sha256','profile_sha256')),'wrong gate, predictor, mesh, baseline or profile')
        values=tuple(s[k] for k in SAME)
        require(signature is None or signature==values,'objective or immutable inputs changed between shards')
        signature=values
        require(type(s['evaluated']) is int and 0<=s['evaluated']<=d['count'] and s['grid_incompatible_or_duplicate']==d['count']-s['evaluated'],'invalid count')
        observed=collections.Counter();ordinals=set();ranges={k:set(sub[k]) for k in keys}
        with (path/'trials.jsonl').open(encoding='utf-8') as f:
            for j,line in enumerate(f,1):
                row=json.loads(line);params=row['params'];met=row['metrics'];p=search.P(**params);h=row['script_sha256']
                require(row.get('trial')==j and row.get('stage')=='grid' and row['evidence']=='simulation_only'
                        and row['promotable'] is met['eligible'] and type(met['eligible']) is bool
                        and bool(re.fullmatch('[a-f0-9]{64}',h)) and (met['failure']=='')==met['eligible'],'inconsistent trial')
                require(set(params)==set(asdict(search.BASE)) and all(v in ranges[k] if k in ranges else v==getattr(search.BASE,k) for k,v in params.items()),'out-of-shard candidate')
                ordinal=global_index(p,lookups)
                require(ordinal not in ordinals,'duplicate parameter tuple in shard');ordinals.add(ordinal)
                observed[met['failure'] or 'eligible']+=1
                if met['eligible'] and p!=search.BASE:top_add(top,row,p,ordinal)
        require(sum(observed.values())==s['evaluated'] and dict(observed)==s['counts'],'incomplete or changed shard rows')
        total+=s['evaluated'];counts.update(observed)
    scripts=[template.render(p) for _,_,p in top]
    require(all(sha(t.encode())==entry[1]['script_sha256'] for t,entry in zip(scripts,top)),'winner TSV reconstruction mismatch')
    # Only publish once ALL planned workers, data pins and counts are reconciled.
    out.mkdir(parents=True,exist_ok=False)
    for i,((_,ordinal),row,p) in enumerate(top,1):
        (out/f'estimate-{i:02}.tsv').write_text(scripts[i-1],encoding='utf-8')
        (out/f'estimate-{i:02}.json').write_bytes(encode({'global_ordinal':ordinal,**row}))
    summary=dict(schema='kfr.grid.merged/1',evidence='simulation_only',game_replay_verified=False,shards=len(jobs),
                 grid_tuples=m['tuple_count'],evaluated_across_shards=total,counts=dict(counts),exported_candidates=len(top),
                 ranking='objective, then global Cartesian ordinal; identical rendered TSV counted once in top ten',
                 plan_sha256=search.digest(plan_dir/'plan.json'),**dict(zip(SAME,signature)))
    (out/'summary.json').write_bytes(encode(summary));return summary

def main(argv=None):
    ap=argparse.ArgumentParser(description=__doc__);ds=ap.add_subparsers(required=True,dest='cmd')
    p=ds.add_parser('plan');p.add_argument('--grid',type=Path,required=True);p.add_argument('--shards',type=int,required=True)
    p.add_argument('--max-total',type=int,required=True);p.add_argument('--out',type=Path,required=True)
    p=ds.add_parser('merge')
    for k in ('plan','results','base','gate','out'):p.add_argument('--'+k,type=Path,required=True)
    a=ap.parse_args(argv)
    try:
        if a.cmd=='plan':
            m=make_plan(a.grid,a.shards,a.max_total,a.out);print('offline plan:',m['tuple_count'],'tuples;',len(m['shards']),'shards; no jobs started')
        else:
            m=reduce_results(a.plan,a.results,a.base,a.gate,a.out);print('merged reviewed simulation inputs:',m['exported_candidates'])
        return 0
    except (ValueError,TypeError,OSError,KeyError,IndexError) as e:print('kfr jobs:',str(e),file=sys.stderr);return 2
if __name__=='__main__':raise SystemExit(main())
