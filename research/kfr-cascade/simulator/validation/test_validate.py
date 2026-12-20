import csv
import io
import json
import math
import os
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import validate as v


class TestAcceptance(unittest.TestCase):
    def test_heading_and_packed_watch(self):
        self.assertEqual(v.angle_dist(359,1),2)
        def row(x):
            return dict(qtf=1,qtx=x,qty=2,qtz=3,qtu=4,qtv=5,qtw=6,qta=359,
                        qts=str(int.from_bytes(b'ateRunHa','little')))
        w=v.watch([row(1),row(7)])
        self.assertEqual(w[1]['x'],7)
        self.assertEqual(w[1]['state'],'Run')
        self.assertNotIn(2,w)

    def _rows(self,yes):
        r={f:dict(x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,facing=0.,state='Jump',
                   floor=True,floor_consecutive=2,jumpfire=False) for f in range(473,481)}
        if yes:
            r[476]['y']=0.65
            r[477]['state']='Run';r[477]['jumpfire']=True
            r[480]['vy']=25
        return r

    def test_no_ground_or_velocity_misinterpretation(self):
        for yes in (False,True):
            truth=self._rows(yes)
            copied={f:r.copy() for f,r in truth.items()}
            self.assertTrue(v.case_metrics(copied,truth,yes)['pass'])
        truth=self._rows(True);pred=self._rows(True)
        pred[476]['y']=0.
        pred[476]['correction_y']=0.65  # would pass a field-copy oracle
        r=v.case_metrics(pred,truth,True)
        self.assertTrue(r['predicted_jumpfire'])
        self.assertFalse(r['pass'])
        self.assertAlmostEqual(r['correction_error_u'],0.65)
        pred=self._rows(True);pred[476]['floor_consecutive']=1
        self.assertFalse(v.case_metrics(pred,truth,True)['pass'])
        # F476 alone cannot distinguish positive vs negative; these traces have no floor flag.
        truth=self._rows(False);pred=self._rows(False);pred[476]['floor']=False
        self.assertTrue(v.case_metrics(pred,truth,False)['pass'])

    def test_phase_and_missing(self):
        t=self._rows(False);p=self._rows(False);p[476]['facing']=179.
        self.assertFalse(v.segment(p,t,473,480)['pass'])
        p[476]['facing']=0.;p[476]['state']='Rolling'
        self.assertFalse(v.segment(p,t,473,480)['pass'])
        self.assertEqual(v.segment(p,t,473,480)['first_state_mismatch'],476)
        p[476]['state']='Jump'
        del p[476]
        with self.assertRaises(ValueError): v.segment(p,t,473,480)
        del t[476]
        s=v.segment(p,t,473,480)
        self.assertTrue(s['pass']);self.assertEqual(s['missing_watch_frames'],[476])

    def test_duplicate_missing_nan_trace_rejected(self):
        h='frame,x,y,z,vx,vy,vz,facing,state,floor,jumpfire,qt_roll,physical_valid,floor_consecutive'
        row='298,0,0,0,0,0,0,0,Run,0,0,0,0,0'
        with TemporaryDirectory() as tmp:
            p=Path(tmp)/'t.csv'
            p.write_text(h+'\n'+row+'\n')
            self.assertFalse(v.trace(p,298)[298]['physical_valid'])
            for bad in (row+'\n'+row, row.replace('298','299'),row.replace(',Run',',Bogus,Run'),row.replace(',0,',',nan,',1)):
                p.write_text(h+'\n'+bad+'\n')
                with self.assertRaises(ValueError): v.trace(p,298)
            p.write_text(h+'\n'+row+'\n')
            with self.assertRaises(ValueError):v.trace(p,299)

    def test_whole_judge_oracle_is_only_a_judge_selftest(self):
        # An explicit synthetic *test double* of the runner; proves the gate
        # can pass correct records. It is not a model, held-out result, or
        # supported CLI mode and is never used for a search authorization.
        trials=os.environ.get("KFR_VALIDATION_TRIALS")
        if not trials: self.skipTest("optional original traces absent")
        td=Path(trials)
        with TemporaryDirectory() as tmp:
            exe=Path(tmp)/'not-an-implementation';exe.write_bytes(b'synthetic-test-only')
            def control(_,__,payload,end,profile):
                case=next(c for c in (*v.YES,*v.NO,*v.EXTRA,'g15') if (td/(c+'.tsv')).read_bytes()==payload)
                source= 'race0' if case=='g15' else case
                obs=v.watch(v.get_object(td/(source+'.json')))
                if case=='g15':obs[519]=v.watch(v.get_object(td/'v19.json'))[519]
                out={}
                for n in range(298,end+1):
                    o=obs.get(n,dict(x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,facing=0.,state='Wait'))
                    row=dict(o,floor=n in (475,476,519),floor_consecutive=2 if n==476 else 1,
                             physical_valid=False,jumpfire=case in (*v.YES,'v16','v17','g15') and n==477,
                             qt_roll=n>=522 and o['state']=='Rolling')
                    out[n]=row
                return out
            with patch.object(v,'predict',side_effect=control):
                r=v.run(td,exe,exe,None)
            self.assertEqual(r['status'],'PASS',r);self.assertFalse(r['game_replay_verified'])
            self.assertEqual(r['six_classification_count'],6)
            self.assertFalse(r['model_declared_all_rows_physical_valid'])

if __name__=='__main__': unittest.main()
