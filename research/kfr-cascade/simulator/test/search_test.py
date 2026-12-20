#!/usr/bin/env python3
"""Deterministic search guard/unit tests, no game data, no network, no production gate bypass."""
from pathlib import Path
import csv, json, math, sys, tempfile, unittest
from dataclasses import replace
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'src'))
import search as s

def fixture():
    fs=[()] * 541
    samples={299:('y','zl','lsx(-21255; 24937)'),315:('zl','ar(0;3;0)','gr(0;0;0;-3;0;0)','lsx(-21255; 24937)'),411:('zl','lsx(-21255; 24937)'),412:('zl','ls(114)'),437:('zl','m-uu'),438:('b','zl','ls(134.7)'),439:('zl','ls(230)'),440:('ls(134.7)',),441:('ls(134.7)',),442:('b','ls(134.7)'),473:('b','ls(170.96)'),479:('b','ls(226.84)'),519:('ls(133.1)',),520:('ls(0.11;133.1)',),521:('zl','ls(133.1)'),522:('zl','y')}
    for i,j,line in [(413,437,('zl','ls(114)')),(443,451,('ls(134.7)',)),(451,473,('ls(133.32)',)),
                     (474,479,('ls(226.84)',)),(480,487,('b','ls(219.87)')),(487,513,('ls(57.37)',)),
                     (513,519,('ls(0.11;226)',)),(523,541,('zl','ls(92)',))]:
        for f in range(i,j):fs[f]=line
    for f,line in samples.items():fs[f]=line
    return '$independent_gyro = true\n'+''.join(('/absStick on\n' if f==412 else '')+'1\t'+'\t'.join(fs[f])+'\n' for f in range(1,541))

def scoretrace(path,f_land=518,qv=(-32.,-10.),end=(8900.,1600.),bad=None):
    keys='frame x y z vx vy vz facing floor_face floor_object jump_stage floor_nx floor_ny floor_nz landed rock qt_roll jumpfire'.split()
    with path.open('w') as fp:
        w=csv.writer(fp);w.writerow(keys)
        for f in range(298,539):
            r=dict.fromkeys(keys,0);r.update(frame=f,x=10173.074,y=490.,z=2509.394,floor_face=42556)
            if f==476:r.update(rock=1,floor_ny=1.,vx=-21.,vy=-2.,vz=-8.)
            if f==477:r['jumpfire']=1
            if f==480:r.update(jump_stage=3,vy=25.)
            if f==f_land:r.update(landed=1,x=9450,y=1000.,z=1762.,floor_object=8)
            if f==f_land+3:r.update(qt_roll=1,x=9384.,z=1730.,vx=qv[0],vz=qv[1])
            if f==538:r.update(x=end[0],z=end[1],vx=qv[0],vz=qv[1])
            if bad:bad(r)
            w.writerow([r[k] for k in keys])

class TestSearch(unittest.TestCase):
    def test_coarse_is_deterministic(self):
        import itertools
        c=lambda k:list(itertools.islice(s.coarse(k),250))
        self.assertEqual(c(8),c(8));self.assertNotEqual(c(8),c(9))
    def test_abs_and_normal(self):
        q=s.Template(fixture())
        self.assertEqual(q.render(s.BASE),q.text)
        raw=list(q.slots(replace(s.BASE,normal_yaw=3.,ab_roll=7.)))
        self.assertTrue(any(v.startswith('lsx(') for v in raw[410]))
        self.assertIn('ls(121)',raw[411])
        text=q.render(replace(s.BASE,normal_yaw=1.,ab_roll=6.))
        self.assertEqual(sum(int(l.split()[0]) for l in text.partition('/absStick on')[0].splitlines() if l and l[0].isdigit()),411)
        with self.assertRaises(ValueError):s.Template(q.text.replace('/absStick on\n','',1))
    def test_timing_keeps_short_presses(self):
        q=s.Template(fixture());p=replace(s.BASE,rc_frame=-1,fj_frame=-1,sj_frame=-2,tj_frame=-1,switch=5,weak_length=1,qt_frame=-1)
        fs=[()]+list(q.slots(p));rc,rcj,fj,sj,tj,sw,weak,qt=s.controls(p)
        for f in [rcj,fj,sj]:self.assertIn('b',fs[f]);self.assertNotIn('b',fs[f+1])
        self.assertTrue(all('b' in fs[f] for f in range(tj,tj+8)));self.assertNotIn('b',fs[tj+8])
        self.assertIn('ls(219.87)',fs[sw-1]);self.assertIn('ls(57.37)',fs[sw])
        self.assertIn('zl',fs[qt-1]);self.assertIn('y',fs[qt])
    def test_rc_angle_and_qt_new_inputs_are_independent(self):
        q=s.Template(fixture());p=replace(s.BASE,rc_ab=140.,qt_ab=260.,weak_percent=24,qt_squat_frames=2,roll_out_yaw=6.)
        fs=[()]+list(q.slots(p))
        self.assertIn('ls(140.0000000000)',fs[437]);self.assertIn('m-uu',fs[437])
        self.assertIn('ls(0.24;226)',fs[513]);self.assertIn('zl',fs[520]);self.assertNotIn('zl',fs[519])
        self.assertIn('ls(260.0000000000)',fs[522]);self.assertIn('y',fs[522]);self.assertIn('ls(98)',fs[523])
        self.assertEqual(fs[539],q.fs[539])
    def test_bounded_cartesian_not_mislabeled_sampling(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/'grid';p.write_text('{"switch":[-1,0,1],"fj_yaw":[-0.1,0.1]}')
            n,it=s.exact_grid(p,6);r=list(it)
            self.assertEqual(n,6);self.assertEqual(len(set(r)),6)
            with self.assertRaises(ValueError):s.exact_grid(p,5)
            p.write_text('{"normal_yaw":[0,0]}')
            with self.assertRaises(ValueError):s.exact_grid(p,4)
            p.write_text('{"qt_ab":[null,226.70529],"weak_percent":[11,25]}');n,it=s.exact_grid(p,4)
            self.assertEqual(n,4);self.assertEqual(len(list(it)),4)
    def test_strict_gate_binds_inputs(self):
        with tempfile.TemporaryDirectory() as t:
            d=Path(t);p=d/'p';p.write_bytes(b'fixture');q=d/'rep';v=Path(s.__file__).resolve().parents[1]/'validation'
            g=dict(schema='kfr.cascade.acceptance/1',scope='input_only_race_to_qt',status='PASS',calibration_pass=True,holdout_pass=True,search_ready=True,six_case_pass=True,six_count=6,six_classification_count=6,profile_sha256=None,g15={'pass':True},cases={k:{'pass':True} for k in ('base8','sj1','rc232','sj5','rc138','rcL')},retrospective_checks={k:{'pass':True} for k in ('r9','v16','v17')},judge_sha256=s.digest(v/'validate.py'),fixture_manifest_sha256=s.digest(v/'fixtures.json'))
            for k in ['base_input_sha256','predictor_sha256','geometry_sha256']:g[k]=s.digest(p)
            q.write_text(json.dumps(g));self.assertIsNone(s.check_gate(q,p,p,p,None))
            del g['cases']['rcL'];q.write_text(json.dumps(g));self.assertIsNotNone(s.check_gate(q,p,p,p,None))
            p.write_bytes(b'new');self.assertIn('differ',s.check_gate(q,p,p,p,None))
    def test_objective_rejects_weak_or_wrong_way_519(self):
        with tempfile.TemporaryDirectory() as t:
            f=Path(t)/'trace';obj=s.Objective()
            scoretrace(f,518);a=s.metrics(f,s.BASE,obj);self.assertTrue(a['eligible'],a)
            self.assertAlmostEqual(a['first_contact_normal_speed'],-2.);self.assertLess(a['incidence_deg_from_plane'],0.)
            self.assertEqual(a['exit_x'],8900.);self.assertEqual(a['exit_vz'],-10.)
            self.assertEqual(a['speed_retained_at_exit'],1.);self.assertEqual(a['min_roll_speed_xz'],0.)
            self.assertEqual(a['at_input']['rcj']['frame'],438)
            scoretrace(f,519);b=s.metrics(f,s.BASE,obj);self.assertTrue(b['eligible'],b);self.assertLess(s.rank(a),s.rank(b))
            scoretrace(f,519,qv=(-20.,-4.));self.assertEqual(s.metrics(f,s.BASE,obj)['failure'],'519_not_competitive')
            scoretrace(f,519,end=(9110.,1700.));self.assertEqual(s.metrics(f,s.BASE,obj)['failure'],'519_not_competitive')
            scoretrace(f,518,qv=(40.,20.));self.assertEqual(s.metrics(f,s.BASE,obj)['failure'],'not_toward_goal')
            scoretrace(f,518);self.assertEqual(s.metrics(f,s.BASE,s.Objective(right=(0.,1.)))['failure'],'wrong_qt_side')
            scoretrace(f,518,bad=lambda r:r.update(rock=0));self.assertEqual(s.metrics(f,s.BASE,obj)['failure'],'jumpfire_without_rock_contact')
            scoretrace(f,518,bad=lambda r:r.update(floor_object=0));self.assertEqual(s.metrics(f,s.BASE,obj)['failure'],'wrong_first_platform')
            scoretrace(f,518,bad=lambda r:r.update(floor_object=17));self.assertEqual(s.metrics(f,s.BASE,obj)['failure'],'wrong_first_platform')
            scoretrace(f,518,bad=lambda r:r.update(jump_stage=2));self.assertEqual(s.metrics(f,s.BASE,obj)['failure'],'no_tj')
    def test_cli_failure_no_subprocess(self):
        with tempfile.TemporaryDirectory() as t:
            root=Path(t);base=root/'base';base.write_text(fixture());out=root/'out'
            rc=s.main(['search','--budget','100','--exe',str(base),'--mesh',str(base),'--base',str(base),'--out',str(out)])
            self.assertEqual(rc,3);self.assertFalse(out.exists())
            rc=s.main(['smoke','--budget',str(s.SMOKE_CAP+1),'--exe',str(base),'--mesh',str(base),'--base',str(base),'--out',str(out)])
            self.assertEqual(rc,2);self.assertFalse(out.exists())
            with patch.object(s,'check_gate',return_value=None):
                rc=s.main(['search','--budget','99','--exe',str(base),'--mesh',str(base),'--base',str(base),'--out',str(out)])
            self.assertEqual(rc,3);self.assertFalse(out.exists())

if __name__=='__main__':unittest.main()
