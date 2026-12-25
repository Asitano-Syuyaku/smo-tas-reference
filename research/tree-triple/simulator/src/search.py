#!/usr/bin/env python3
"""KFRCascade5 bounded smoke diagnostics. No game, network, or log inputs."""
from __future__ import annotations
import argparse, csv, hashlib, itertools, json, math, re, shutil, subprocess, sys, tempfile
from collections import Counter, defaultdict
from dataclasses import asdict, dataclass, replace
from pathlib import Path
from typing import Iterable

END = 538
SMOKE_CAP = 16
SEED = 721371
LEFT_MARK = (10173.074, 2509.394)
# Direction anchor, not simulation input. Aim toward the *next* route waypoint, not merely any fast roll.
GOAL = (6244., -811.)
REF_ROCK = (10284.559, 2399.418)     # race0 F476 actor position; used only to orient the cross-track axis
REF_LAND = (9449.551, 1762.244)     # v19 F519; missing in race0
REF_QT = (9384.285, 1729.558)       # race0 F522
REF_V = (-27.117, -5.019)
REF_END = (8950.410, 1649.261)      # race0 F538; used for equal-clock progress comparison
ZERO = 1e-12

def dot(a,b): return sum(x*y for x,y in zip(a,b))
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def unit(a):
    n=math.hypot(*a)
    if not math.isfinite(n) or n<1.e-6: raise ValueError("direction vector is zero or not finite")
    return tuple(x/n for x in a)

def digest(path):
    if path is None:return None
    with Path(path).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def check_gate(report,exe,mesh,base,profile):
    if not report:return 'Missing acceptance report.'
    with Path(report).open(encoding='utf-8') as f:r=json.load(f)
    if not isinstance(r,dict):return 'Not an acceptance report.'
    required={'schema':'kfr.cascade.acceptance/1','scope':'input_only_race_to_qt','status':'PASS'}
    for k,v in required.items():
        if r.get(k)!=v:return f'Invalid {k}: expected {v}.'
    for k in ['calibration_pass','holdout_pass','search_ready']:
        if r.get(k) is not True:return f'{k} was not true.'
    for k,p in [('predictor_sha256',exe),('geometry_sha256',mesh),('base_input_sha256',base),('profile_sha256',profile)]:
        if k not in r or r[k]!=digest(p):return f'{k}: acceptance and requested run differ.'
    vd=Path(__file__).resolve().parents[1]/'validation'
    if r.get('judge_sha256')!=digest(vd/'validate.py') or r.get('fixture_manifest_sha256')!=digest(vd/'fixtures.json'):
        return 'Acceptance was not generated using this fixture manifest and judge.'
    if r.get('six_case_pass') is not True or r.get('six_count')!=6 or r.get('six_classification_count')!=6:
        return 'Six-case jury incomplete.'
    groups=[(r.get('cases'),('base8','sj1','rc232','sj5','rc138','rcL')),
            (r.get('retrospective_checks'),('r9','v16','v17'))]
    if not isinstance(r.get('g15'),dict) or r['g15'].get('pass') is not True: return 'g15 test did not pass.'
    if any(not isinstance(group,dict) or any(not isinstance(group.get(k),dict) or group[k].get('pass') is not True for k in keys) for group,keys in groups):
        return 'Individual test cases absent or failed.'
    return None

# Each angle is an input angle, not a target Mario heading; timers are changes to g15 watch input frames.
@dataclass(frozen=True)
class P:
    normal_yaw:float=0.
    boost_period:int=0       # 0=reference pulses; 15=first nominal cooldown, actual ground eligibility is simulated
    boost_phase:int=0
    ab_roll:float=0.
    rc_frame:int=0
    rc_ab:float|None=None    # optional absolute stick on motion-only cap-input frame
    rcj_gap:int=0
    rcj_yaw:float=0.
    fj_frame:int=0
    fj_yaw:float=0.
    sj_frame:int=0
    sj_yaw:float=0.
    tj_frame:int=0
    tj_first:float=0.
    tj_second:float=0.
    switch:int=0
    weak_length:int=0
    weak_yaw:float=0.
    weak_percent:int|None=None
    strong_yaw:float=0.
    qt_frame:int=0
    qt_squat_frames:int=1
    qt_ab:float|None=None    # optional absolute stick on ZL+Y frame (g15 is neutral)
    roll_out_yaw:float=0.
    # VC suggestions are stick proposals only, not physical outcomes or inputs to the simulator's state.
    vc_ab1:float|None=None
    vc_ab2:float|None=None

BASE=P()
POLAR=re.compile(r'ls\((?:(?P<r>[-+.\deE]+);\s*)?(?P<a>[-+.\deE]+)\)')
RAW=re.compile(r'lsx\(\s*(-?\d+)\s*;\s*(-?\d+)\s*\)')

def rotate(tokens,degrees,absolute=None):
    if not degrees and absolute is None:return tokens
    out=[]
    for t in tokens:
        m=POLAR.fullmatch(t)
        if m:
            r=m['r']+';' if m['r'] is not None else ''
            angle=(float(m['a'])+degrees if absolute is None else absolute+degrees)%360
            t='ls('+r+format(angle,'.10f').rstrip('0').rstrip('.')+')'
        else:
            m=RAW.fullmatch(t)
            if m:
                if absolute is not None:raise ValueError("cannot overwrite normal raw stick with absolute")
                x,y=map(int,m.groups()); c=math.cos(math.radians(degrees));s=math.sin(math.radians(degrees))
                xp,yp=round(x*c-y*s),round(x*s+y*c)
                t=f'lsx({max(-32768,min(32767,xp))}; {max(-32768,min(32767,yp))})'
        out.append(t)
    return tuple(out)

def with_ab(tokens,angle):
    # For motion-only RC/Y-only QT rows; preserve actual discrete neutral when omitted.
    return tokens if angle is None else tuple(t for t in tokens if not POLAR.fullmatch(t))+(f'ls({angle%360:.10f})',)

def with_strength(tokens,percent):
    if percent is None:return tokens
    return tuple('ls('+format(percent/100.,'.2f')+';'+m['a']+')' if (m:=POLAR.fullmatch(t)) else t for t in tokens)

def controls(p):
    rc=437+p.rc_frame; rcj=rc+1+p.rcj_gap; fj=442+p.fj_frame; sj=473+p.sj_frame; tj=479+p.tj_frame
    qt=522+p.qt_frame; weak=6+p.weak_length; weak0=qt-3-weak; split=tj+1+7+p.switch
    if not(415<rc<rcj<fj-1 and fj+13<sj and sj+2<tj and tj+1<split<weak0 and weak>0 and
           500<qt<END-2 and 0<=p.qt_squat_frames<=4 and (p.weak_percent is None or 0<=p.weak_percent<=100)):
        raise ValueError('incompatible action timings')
    return rc,rcj,fj,sj,tj,split,weak0,qt

class Template:
    """Mutates actions, not Mario coordinates. Only the g15 family with the indicated event layout is accepted."""
    def __init__(self,text):
        self.text=text
        self.commands=defaultdict(list); self.fs=[()]
        abs_at=[]
        for line in text.splitlines():
            s=line.strip()
            if not s:continue
            if s.startswith(('$','/')):
                self.commands[len(self.fs)].append(line)
                if s.startswith('/absStick'):abs_at.append((len(self.fs),s))
                continue
            cells=line.split('\t');n=int(cells[0])
            if not 1<=n<=20000 or len(self.fs)+n>20001:raise ValueError('invalid frame duration')
            self.fs.extend([tuple(v.strip() for v in cells[1:] if v.strip())]*n)
        if abs_at!=[(412,'/absStick on')] or len(self.fs)<=END:raise ValueError('expected full g15-compatible Normal 1..411/Absolute 412+ TSV')
        for k,v in [(299,'y'),(315,'ar(0;3;0)'),(437,'m-uu'),(438,'b'),(442,'b'),(473,'b'),(479,'b'),(486,'b'),(521,'zl'),(522,'y')]:
            if v not in self.fs[k]:raise ValueError(f'not a g15 anchor at {k}')
        if any(k>412 for k in self.commands if self.commands[k]):raise ValueError('late commands would be displaced; use the original g15')
    def slots(self,p):
        fs=self.fs
        rc,rcj,fj,sj,tj,split,w0,qt=controls(p)
        pulse=tuple(x for x in fs[315] if x.startswith(('ar(','gr(')))
        for f in range(1,len(fs)+p.qt_frame):
            if f<412:
                row=fs[f]
                if 299<=f:row=rotate(row,p.normal_yaw)
            elif f<rc:row=rotate(fs[412],p.ab_roll)
            elif f==rc:row=with_ab(fs[437],p.rc_ab)
            elif f<rcj:row=rotate(fs[436],p.ab_roll)
            elif f<fj:row=rotate(fs[438+min(3,f-rcj)],p.rcj_yaw)
            elif f<sj:
                # Keep the short SJ setup aligned with SJ, FJ press/initial vector aligned with FJ.
                src=(473-(sj-f)) if sj-f<=6 else (442+min(f-fj,9))
                row=rotate(fs[src],p.fj_yaw)
            elif f<tj:row=rotate(fs[473 if f==sj else 474],p.sj_yaw)
            elif f<w0:
                if f==tj:row=rotate(fs[479],p.sj_yaw)
                else:
                    phase1=f<split
                    row=rotate(fs[480 if phase1 else 487],p.tj_first if phase1 else p.tj_second,p.vc_ab1 if phase1 else p.vc_ab2)
                row=tuple(x for x in row if x!='b')
                if f-tj<8:row=('b',)+row
            elif f<qt-3:
                j=(f-w0)*6//(qt-3-w0)
                row=with_strength(rotate(fs[513+j],p.weak_yaw),p.weak_percent)
            elif f<qt:row=rotate(fs[519+f-(qt-3)],p.strong_yaw)
            elif f==qt:row=with_ab(fs[522],p.qt_ab)
            elif f<=END:row=rotate(fs[522+f-qt],p.roll_out_yaw)
            else:row=fs[522+f-qt]
            if p.qt_squat_frames!=1 and qt-4<=f<qt:
                row=tuple(t for t in row if t!='zl')
                if f>=qt-p.qt_squat_frames:row=('zl',)+row
            if p.boost_period and 299<=f<rc:
                row=tuple(v for v in row if not v.startswith(('ar(','gr(')))
                start=314+p.boost_phase
                if f>=start and (f-start)%p.boost_period==0:row+=pulse
            yield row
    def render(self,p):
        if p==BASE:return self.text
        result=[];prev=None;n=0
        def flush():
            nonlocal n
            if n:result.append(str(n)+('\t'+'\t'.join(prev) if prev else '\t'))
            n=0
        for f,row in enumerate(self.slots(p),1):
            if f in self.commands or row!=prev:
                flush();result.extend(self.commands.get(f,[]))
            prev=row;n+=1
        flush()
        return '\n'.join(result)+'\n'

# Discrete ranges are declared in input space (degrees or frames). Stage 1 is not exhaustive over all possible input.
D = {'normal_yaw':(-8,8,1),'ab_roll':(-12,12,2),'rc_frame':(-3,3,1),'rcj_gap':(0,2,1),
     'rcj_yaw':(-12,12,2),'fj_frame':(-2,2,1),'fj_yaw':(-12,12,2),'sj_frame':(-3,3,1),
     'sj_yaw':(-15,15,2),'tj_frame':(-3,3,1),'tj_first':(-30,30,5),'tj_second':(-30,30,5),
     'switch':(-6,12,2),'weak_length':(-3,3,1),'weak_yaw':(-20,20,4),'strong_yaw':(-20,20,4),'qt_frame':(-2,1,1),
     'qt_squat_frames':(0,4,1),'roll_out_yaw':(-15,15,3)}
ANGLES={'normal_yaw','ab_roll','rcj_yaw','fj_yaw','sj_yaw','tj_first','tj_second','weak_yaw','strong_yaw','roll_out_yaw'}
OPTIONAL_ANGLES={'vc_ab1','vc_ab2','rc_ab','qt_ab'}
class RNG:
    # Fixed SplitMix64 draws, independent of Python's sampling implementation and process hash salt.
    def __init__(self,seed):self.state=seed & ((1<<64)-1)
    def rand(self,n):
        m=(1<<64)-1; self.state=(self.state+0x9e3779b97f4a7c15)&m;z=self.state
        z=((z^(z>>30))*0xbf58476d1ce4e5b9)&m;z=((z^(z>>27))*0x94d049bb133111eb)&m
        return (z^(z>>31))%n

def coarse(seed,vc=()):
    yield BASE
    for delay in (1,0,2):yield replace(BASE,boost_period=15,boost_phase=delay)
    for j,v in enumerate(vc):
        # Interleave explicit VC seeds with varied approach later; don't spend a tiny budget exclusively on VC.
        if j<4:yield replace(BASE,vc_ab1=v[0],vc_ab2=v[1],switch=v[2]-7)
    for name,(lo,hi,st) in D.items():
        for v in (lo,hi):yield replace(BASE,**{name:v})
    for v in (20.,100.,180.,260.,340.):
        yield replace(BASE,rc_ab=v);yield replace(BASE,qt_ab=v)
    for v in (10,12,18,25):yield replace(BASE,weak_percent=v)
    for v in vc[4:]:yield replace(BASE,vc_ab1=v[0],vc_ab2=v[1],switch=v[2]-7)
    r=RNG(seed);keys=list(D)
    while True:
        kw={}
        for _ in range(1+r.rand(7)):
            k=keys[r.rand(len(keys))];lo,hi,st=D[k]
            kw[k]=lo+st*r.rand(1+(hi-lo)//st)
        if r.rand(3):kw.update(boost_period=15+r.rand(3),boost_phase=r.rand(4))
        if not r.rand(4):kw['rc_ab']=r.rand(72)*5.
        if not r.rand(4):kw['qt_ab']=r.rand(72)*5.
        if not r.rand(4):kw['weak_percent']=9+r.rand(18)
        if vc and r.rand(3)==0:
            a,b,sw=vc[r.rand(len(vc))];kw.update(vc_ab1=a,vc_ab2=b,switch=sw-7)
        yield P(**kw)

def refine(parents,seed):
    while parents:
        # Round-robin the beam; single steps plus two-axis moves make new points beyond the coarse lattice.
        r=RNG(seed);ks=list(D)
        for k in ks:
            lo,hi,st=D[k]; delta=.25 if k in ANGLES else 1
            for sign in (-1,1):
                for parent in parents:
                    v=getattr(parent,k)+sign*delta
                    if lo<=v<=hi:yield replace(parent,**{k:v})
        # Preserve the exact STAS integerization in the native parser. A boundary such as
        # the ~90-degree QT pivot can lie far inside a 0.25-degree coarse cell.
        for step_deg in (.25,.025,.0025,.00025):
            for p in parents:
                for k in ('qt_ab','rc_ab','vc_ab1','vc_ab2','strong_yaw','weak_yaw'):
                    x=getattr(p,k)
                    if x is not None:
                        for sign in (-1,1):yield replace(p,**{k:x+sign*step_deg})
        for _ in range(5000):
            p=parents[r.rand(len(parents))];kw={}
            for j in range(2+r.rand(3)):
                k=ks[r.rand(len(ks))];lo,hi,st=D[k]
                delta=(.25 if k in ANGLES else 1)*(1+r.rand(3))
                kw[k]=min(hi,max(lo,getattr(p,k)+(1 if r.rand(2) else -1)*delta))
            yield replace(p,**kw)
        seed+=1

def exact_grid(path,budget):
    """Cartesian product of explicitly requested inputs, not random sampling or measured starts."""
    with path.open(encoding='utf-8') as f:doc=json.load(f)
    fields=asdict(BASE)
    if not isinstance(doc,dict) or not doc or set(doc)-fields.keys():raise ValueError('grid must map known P fields to nonempty finite value arrays')
    keys=[k for k in fields if k in doc]
    for k in keys:
        values=doc[k]
        if not isinstance(values,list) or not values or len(values)>50000:raise ValueError('empty or oversized grid dimension: '+k)
        for x in values:
            if x is None and (k in OPTIONAL_ANGLES or k=='weak_percent'):continue
            if type(x) not in (int,float) or not math.isfinite(x):raise ValueError('nonnumeric grid value: '+k)
            if k in ANGLES or k in OPTIONAL_ANGLES:
                if abs(x)>360:raise ValueError('angle outside ±360: '+k)
            elif k=='weak_percent':
                if type(x)!=int or not 0<=x<=100:raise ValueError('weak_percent must be 0..100 or null')
            elif k=='qt_squat_frames':
                if type(x)!=int or not 0<=x<=4:raise ValueError('qt_squat_frames must be 0..4')
            elif type(x)!=int or abs(x)>65 or (k=='boost_period' and not (x==0 or 15<=x<=60)):
                raise ValueError('invalid frame grid value: '+k)
        if len(set(values))!=len(values):raise ValueError('duplicate values in grid dimension: '+k)
    n=math.prod(len(doc[k]) for k in keys)
    if n>budget:raise ValueError(f'grid has {n} tuples, larger than --budget {budget}; shrink the declared grid or raise budget')
    return n,(P(**dict(zip(keys,row))) for row in itertools.product(*(doc[k] for k in keys)))

def vc_seeds(folder,heading,count=60):
    """Six saved reduced tables. Uniform per-duration/lateral bins, not a claim of landing feasibility."""
    if not folder:return []
    out=[]
    for f in range(37,43):
        bins={}
        with (folder/f'grid{f}.csv').open() as fp:
            table=list(csv.reader(fp))
        for row in table:
            n,i,j,k,forward,side,v=map(float,row)
            if n!=f or k!=int(k) or not 1<=k<=28 or not all(math.isfinite(x) for x in (i,j,forward,side,v)):continue
            b=math.floor(side/40)
            rank=(v,-abs(side-40*(b+.5)),-k,i,j)
            ab=lambda a:round((heading-90-a)%360,6)
            if b not in bins or rank>bins[b][0]:bins[b]=(rank,(ab(i),ab(j),int(k)))
        out.append([bins[b][1] for b in sorted(bins,key=lambda b:(abs(b+.5),b))])
    by_round=(v for group in itertools.zip_longest(*out) for v in group if v is not None)
    return list(itertools.islice(dict.fromkeys(by_round),count))

def finite_row(r):
    keys=['x','y','z','vx','vy','vz','facing']
    d={k:float(r[k]) for k in keys}
    if not all(math.isfinite(x) for x in d.values()):raise ValueError('nonfinite replay trace')
    for k in ['rock','landed','qt_roll','jumpfire']:
        if r[k] not in ('0','1'):raise ValueError(f'invalid event field {k}')
        d[k]=int(r[k])
    d['face']=int(r['floor_face'])
    d['object']=int(r['floor_object']);d['stage']=int(r['jump_stage'])
    normal=['floor_nx','floor_ny','floor_nz']
    if any(k in r for k in normal):
        n=tuple(float(r[k]) for k in normal)
        if not all(map(math.isfinite,n)):raise ValueError('nonfinite floor normal')
        d['normal']=n
    return d

@dataclass
class Objective:
    goal:tuple=GOAL
    left:tuple|None=None
    right:tuple|None=None
    rock_radius:float=80.
    rock_face:int|None=None
    def __post_init__(self):
        line=unit(sub(self.goal,REF_LAND));n=(-line[1],line[0])
        if self.left is None:self.left=tuple(q*(1 if dot(sub(LEFT_MARK,REF_ROCK),n)>0 else -1) for q in n)
        else:self.left=unit(self.left)
        if self.right:self.right=unit(self.right)

def metrics(path,p,obj):
    rc,rcj,fj,sj,tj,_,_,qt=controls(p)
    with path.open() as f:
        rows={}
        expected=298
        for r in csv.DictReader(f):
            t=int(r['frame'])
            if t!=expected:raise ValueError(f'replay gap/duplicate: expected {expected}, got {t}')
            rows[t]=finite_row(r);expected+=1
    if expected!=END+1:raise ValueError('trace does not end at common watch F538')
    def kinetic(t):
        r=rows[t];return dict(frame=t,xyz=[r[k] for k in ('x','y','z')],
            velocity=[r[k] for k in ('vx','vy','vz')],facing=r['facing'],speed_xz=math.hypot(r['vx'],r['vz']))
    def marker_distance(t):
        r=rows[t];return math.hypot(r['x']-LEFT_MARK[0],r['z']-LEFT_MARK[1])
    near=min(range(sj,tj+3),key=marker_distance)
    d={'eligible':False,'phase':0,'failure':'no_sj_jumpfire','approach_nearest_marker_f':near,
       'approach_nearest_marker_xz_distance':marker_distance(near),
       'at_input':{k:kinetic(t) for k,t in [('rc',rc),('rcj',rcj),('fj',fj),('sj',sj)]}}
    jf=next((t for t in range(sj,tj+3) if rows[t]['jumpfire']),None)
    if jf is None:return d
    d.update(phase=1,jumpfire_f=jf,failure='no_tj')
    # rock flag, face and measured six-way agreement are separate; do not treat any Jump as a TJ.
    rock=next((t for t in range(jf,sj-1,-1) if rows[t]['rock']),None)
    if rock is None:
        d['failure']='jumpfire_without_rock_contact';return d
    r=rows[rock]
    first=rock
    while first>sj and rows[first-1]['rock']:first-=1
    approach=kinetic(first);incoming=approach['velocity'];n=rows[first].get('normal')
    vn=cosine=None
    if n and math.hypot(*n)>1.e-6 and math.hypot(*incoming)>1.e-6:
        vn=dot(incoming,unit(n));cosine=max(-1.,min(1.,vn/math.hypot(*incoming)))
    d.update(rock_f=rock,rock_object=r['object'],rock_face=r['face'],rock_marker_distance=marker_distance(rock),
             first_contact=approach,first_contact_normal=n,first_contact_normal_speed=vn,
             incidence_deg_from_plane=None if cosine is None else math.degrees(math.asin(cosine)))
    launch=next((t for t in range(tj,tj+4) if abs(rows[t]['vy']-25.)<=.05 and rows[t]['stage']==3),None)
    if launch is None or jf>=launch:return d
    d.update(phase=2,tj_f=launch,failure='no_landing')
    land=next((t for t in range(launch+1,END+1) if rows[t]['landed']),None)
    if land is None:return d
    a=rows[land];xz=(a['x'],a['z'])
    d.update(phase=3,land_f=land,land_x=a['x'],land_y=a['y'],land_z=a['z'],land_left=dot(sub(xz,REF_LAND),obj.left),failure='wrong_first_platform')
    if not 1<=a['object']<=16 or abs(a['y']-1000)>2. or not (8500<=a['x']<=9650 and 1000<=a['z']<=2280):return d
    d.update(phase=4,failure='no_qt_roll')
    qf=next((t for t in range(land,END+1) if rows[t]['qt_roll']),None)
    if qf is None:return d
    q=rows[qf];e=rows[END];qpos=(q['x'],q['z']);qv=(q['vx'],q['vz']);ev=(e['vx'],e['vz'])
    ddir=unit(sub(obj.goal,qpos));ed=unit(sub(obj.goal,(e['x'],e['z'])))
    refproj=dot(REF_V,unit(sub(obj.goal,REF_QT)))
    progress=math.dist(obj.goal,REF_END)-math.dist(obj.goal,(e['x'],e['z']))
    qspeed=math.hypot(*qv);qproj=dot(qv,ddir)
    speeds=[math.hypot(rows[t]['vx'],rows[t]['vz']) for t in range(qf,END+1)]
    d.update(phase=5,qt_f=qf,qt_speed=qspeed,qt_heading=math.degrees(math.atan2(*qv))%360,
             qt_x=q['x'],qt_z=q['z'],qt_vx=qv[0],qt_vz=qv[1],qt_toward=qproj,
             exit_x=e['x'],exit_z=e['z'],exit_vx=ev[0],exit_vz=ev[1],
             exit_position_gain=progress,exit_toward=dot(ev,ed),exit_speed=speeds[-1],
             min_roll_speed_xz=min(speeds),mean_roll_speed_xz=sum(speeds)/len(speeds),
             speed_retained_at_exit=speeds[-1]/qspeed if qspeed>ZERO else None,
             right_component=dot(qv,obj.right) if obj.right else None)
    if d['rock_marker_distance']>obj.rock_radius:d['failure']='outside_left_marker_zone'
    elif obj.rock_face is not None and d['rock_face']!=obj.rock_face:d['failure']='wrong_rock_face'
    elif obj.right and d['right_component']<=0:d['failure']='wrong_qt_side'
    elif qproj<=0 or d['exit_toward']<=0:d['failure']='not_toward_goal'
    elif land>519:d['failure']='late_landing'
    # 519 fallback must at least sustain baseline QT speed AND target-axis speed AND position at a common clock.
    elif land==519 and (qspeed+0.001<math.hypot(*REF_V) or qproj+0.001<refproj or progress<-.01):
        d['failure']='519_not_competitive'
    else:d.update(phase=6,eligible=True,failure='')
    return d

def rank(d):
    # No Pareto claim: explicit lexicographic objective, coordinates and metrics are included for re-ranking.
    if d['eligible']:
        return (0,0 if d['land_f']<=518 else 1,d['land_f'],-d['exit_position_gain'],-d['exit_toward'],-d['land_left'],d['rock_marker_distance'],-d['qt_speed'])
    return (1,-d['phase'],d.get('rock_marker_distance',d['approach_nearest_marker_xz_distance']),d.get('land_f',999),-d.get('exit_position_gain',-1e30))

def batches(iterable,n):
    it=iter(iterable)
    while part:=list(itertools.islice(it,n)):yield part

def native_replays(exe,mesh,profile,items,td):
    jobs=[];files=[]
    for i,(p,script) in enumerate(items):
        f=td/f'{i:02}.tsv';out=td/f'{i:02}.csv';f.write_text(script,encoding='utf-8')
        if out.exists():out.unlink() # only our internal temporary outputs
        jobs.append(f'{f}\t{out}\n');files.append(out)
    argv=[str(exe),'batch','--mesh',str(mesh),'--end',str(END)]
    if profile:argv+=['--profile',str(profile)]
    proc=subprocess.run(argv,input=''.join(jobs),text=True,capture_output=True,timeout=300)
    if proc.returncode:raise ValueError('native batch failed: '+proc.stderr[:512])
    return files

def stream_unique(plans,template,seen,budget):
    accepted=0
    for attempt,p in enumerate(plans):
        if accepted>=budget or attempt>max(20_000,100*budget):break
        try:controls(p)
        except ValueError:continue
        script=template.render(p)
        h=hashlib.sha256(script.encode()).digest()
        if h in seen:continue
        seen.add(h);accepted+=1;yield p,script

def run(a):
    # A rebuild or profile edit during a long batch may not change the
    # predictor under a completed acceptance result. Hash and run copies.
    with tempfile.TemporaryDirectory(prefix='kfr-search-pin-') as tmp:
        local=argparse.Namespace(**vars(a))
        for k in ('exe','mesh','base','profile','gate','grid'):
            p=getattr(a,k)
            if p is not None:
                dest=Path(tmp)/k
                if k=='exe':shutil.copy2(p,dest)
                else:shutil.copyfile(p,dest)
                setattr(local,k,dest)
        return run_pinned(local)

def run_pinned(a):
    exe=a.exe.resolve(strict=True); mesh=a.mesh.resolve(strict=True);base=a.base.resolve(strict=True);profile=a.profile and a.profile.resolve(strict=True)
    if not(all(math.isfinite(v) for v in (*a.goal,*a.left_axis,*a.right_axis,a.rock_radius,a.vc_heading)) and a.rock_radius>0):raise ValueError('nonfinite coordinates or invalid radius')
    if a.mode!='smoke':
        print('SEARCH_BLOCKED: only smoke diagnostics are available.',file=sys.stderr)
        return 3
    if not 1<=a.budget<=SMOKE_CAP:raise ValueError(f'budget outside 1..{SMOKE_CAP}')
    template=Template(base.read_text(encoding='utf-8-sig'))
    obj=Objective(tuple(a.goal),tuple(a.left_axis) or None,tuple(a.right_axis) or None,a.rock_radius,a.rock_face)
    if a.grid and a.vc_dir:raise ValueError('choose an explicit Cartesian grid or VC seeds, not both')
    grid_n,grid_it=exact_grid(a.grid,a.budget) if a.grid else (0,None)
    vc=vc_seeds(a.vc_dir,a.vc_heading)
    # Only after evidence/argument checks: use a NEW directory; never modify or publish an incumbent.
    a.out.mkdir(parents=True,exist_ok=False)
    cnt=Counter();seen=set();ex_count=0
    coarse_n=a.budget
    def visit(stream,budget,stage,td,writer):
        nonlocal ex_count
        for pack in batches(stream_unique(stream,template,seen,budget),min(64,budget)):
            files=native_replays(exe,mesh,profile,pack,td)
            for (p,script),path in zip(pack,files):
                m=metrics(path,p,obj);ex_count+=1
                why=m['failure'] or 'eligible';cnt[why]+=1
                # Diagnostics on an unaccepted model are NEVER promotable, even when numeric goals happen to match.
                row={'trial':ex_count,'stage':stage,'evidence':'diagnostic_only',
                     'promotable':False,'params':asdict(p),'metrics':m,
                     'script_sha256':hashlib.sha256(script.encode()).hexdigest()}
                writer.write(json.dumps(row,sort_keys=True,allow_nan=False)+'\n')
    with tempfile.TemporaryDirectory(prefix='kfr-search-') as tmp,(a.out/'trials.jsonl').open('x') as w:
        td=Path(tmp)
        if grid_it is not None:
            visit(grid_it,grid_n,'grid-smoke',td,w)
        else:visit(coarse(a.seed,vc),coarse_n,'smoke',td,w)
    summary={'schema':'kfr.search/1','mode':a.mode,'evidence':'diagnostic_only',
             'runtime':'bounded_diagnostic','search_sha256':digest(Path(__file__)),
             'game_replay_verified':False,'plan':'finite_cartesian' if a.grid else 'sampled_coarse',
             'grid_sha256':digest(a.grid),'grid_tuples':grid_n if a.grid else None,
             'grid_incompatible_or_duplicate':grid_n-ex_count if a.grid else None,'budget':a.budget,'evaluated':ex_count,'counts':dict(cnt),'exported_candidates':0,
             'seed':a.seed,'input_sha256':digest(base),'predictor_sha256':digest(exe),'geometry_sha256':digest(mesh),'profile_sha256':digest(profile),
             'acceptance_sha256':None,'vc_seed_count':len(vc),'vc_proposals':vc,'vc_nominal_heading':a.vc_heading,
             'route_target_xz':a.goal,'left_axis':obj.left,'left_is_marker_side_proxy':not bool(a.left_axis),
             'right_axis':obj.right,'right_is_camera_verified':False,'left_marker_radius':obj.rock_radius,'required_rock_face':obj.rock_face,
             'exit_compare_frame':END,'rollback':'Existing input untouched; no candidate auto-installed.'}
    (a.out/'summary.json').write_text(json.dumps(summary,indent=2,sort_keys=True,allow_nan=False)+'\n')
    print(json.dumps({k:summary[k] for k in ['mode','evidence','evaluated','counts','exported_candidates']},sort_keys=True));return 0

def main(argv=None):
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('mode',choices=['smoke','search']);ap.add_argument('--exe',type=Path,required=True)
    for name in ['mesh','profile','base','gate','out','vc-dir','grid']:ap.add_argument('--'+name,type=Path,required=name in ['mesh','base','out'])
    ap.add_argument('--budget',type=int,default=8);ap.add_argument('--seed',type=int,default=SEED)
    ap.add_argument('--goal',type=float,nargs=2,default=GOAL,metavar=('X','Z'))
    ap.add_argument('--left-axis',type=float,nargs=2,default=(),metavar=('X','Z'))
    ap.add_argument('--right-axis',type=float,nargs=2,default=(),metavar=('X','Z'))
    ap.add_argument('--rock-radius',type=float,default=80.);ap.add_argument('--rock-face',type=int)
    ap.add_argument('--vc-heading',type=float,default=237.37,help='proposal reference bearing, +Z=0, not the actual candidate heading')
    a=ap.parse_args(argv)
    try:return run(a)
    except (KeyError,ValueError,TypeError,OSError,subprocess.SubprocessError) as e:print('kfr search:',e,file=sys.stderr);return 2
if __name__=='__main__':sys.exit(main())
