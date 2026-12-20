#!/usr/bin/env python3
"""Shard planning/reduction using artificial records only; never invokes a predictor."""
import json,itertools,math,sys,tempfile,unittest
from pathlib import Path
from dataclasses import asdict,replace
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'src'))
import search as s, search_jobs as j
sys.path.insert(0,str(Path(__file__).resolve().parent))
from search_test import fixture

class Jobs(unittest.TestCase):
    def test_no_gaps_reordered_and_repeatable(self):
        g={'qt_frame':[0,-1],'ab_roll':[2,4,6,8,10],'fj_yaw':[-2,2,3]}
        o=j.split(g,7,30);self.assertEqual(o,j.split(g,7,30))
        keys=[k for k in asdict(s.BASE) if k in g]
        expected=set(itertools.product(*(g[k] for k in keys)));a=[]
        for _,sub in o:a.extend(itertools.product(*(sub[k] for k in keys)))
        self.assertEqual(set(a),expected);self.assertEqual(len(a),len(expected))
        with self.assertRaises(ValueError):j.split(g,2,29)
        with self.assertRaises(ValueError):j.split(g,31,100)
    def test_offline_manifest_merge_and_missing_worker(self):
        with tempfile.TemporaryDirectory() as t:
            tmp=Path(t);g={'qt_frame':[-1,0,1],'ab_roll':[-2,2]};base=tmp/'base';base.write_text(fixture());q=s.Template(base.read_text())
            grid=tmp/'grid';grid.write_bytes(j.encode(g));pl=tmp/'plan';m=j.make_plan(grid,3,6,pl)
            self.assertEqual(m['tuple_count'],6)
            gate=tmp/'gate'
            gr=dict(schema='kfr.cascade.acceptance/1',scope='input_only_race_to_qt',status='PASS',search_ready=True,
                    calibration_pass=True,holdout_pass=True,six_case_pass=True,six_count=6,six_classification_count=6,
                    base_input_sha256=s.digest(base),predictor_sha256='a'*64,geometry_sha256='b'*64,profile_sha256=None)
            gate.write_bytes(j.encode(gr))
            for d in m['shards']:
                out=tmp/'results'/d['id'];out.mkdir(parents=True);f=pl/(d['id']+'.json')
                n,gen=s.exact_grid(f,d['count']);summary={k:None for k in j.SAME}
                summary.update(schema='kfr.search/1',mode='search',runtime='offline_grid',evidence='simulation_only',
                               plan='finite_cartesian',game_replay_verified=False,grid_tuples=n,budget=n,evaluated=n,
                               grid_incompatible_or_duplicate=0,grid_sha256=s.digest(f),search_sha256=s.digest(s.__file__),
                               acceptance_sha256=s.digest(gate),input_sha256=s.digest(base),profile_sha256=None,
                               predictor_sha256=gr['predictor_sha256'],geometry_sha256=gr['geometry_sha256'],counts={'eligible':n})
                (out/'summary.json').write_bytes(j.encode(summary))
                with (out/'trials.jsonl').open('w') as w:
                    for i,p in enumerate(gen,1):
                        met=dict(eligible=True,land_f=518,exit_position_gain=2.,exit_toward=4.,land_left=3.,rock_marker_distance=5.,qt_speed=30.,failure='')
                        w.write(json.dumps(dict(trial=i,stage='grid',evidence='simulation_only',promotable=True,params=asdict(p),
                            script_sha256=j.sha(q.render(p).encode()),metrics=met))+'\n')
            dest=tmp/'merged';r=j.reduce_results(pl,tmp/'results',base,gate,dest)
            self.assertEqual((r['evaluated_across_shards'],r['exported_candidates']),(6,6));self.assertFalse(r['game_replay_verified'])
            order=[j.read(dest/f'estimate-{i:02}.json')['global_ordinal'] for i in range(1,7)];self.assertEqual(order,list(range(6)))
            (tmp/'results'/m['shards'][0]['id']/'summary.json').unlink()
            with self.assertRaises((ValueError,OSError)):j.reduce_results(pl,tmp/'results',base,gate,tmp/'absent')
            self.assertFalse((tmp/'absent').exists())

if __name__=='__main__':unittest.main()
