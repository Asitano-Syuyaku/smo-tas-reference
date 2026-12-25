# 使い方: mk.py 設定.json 名前  → 作成・変換・配置(同じ名前は上書き)
import sys,os,json,subprocess
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)));sys.dont_write_bytecode=True
import gen,tas
c=json.load(open(sys.argv[1]));n=sys.argv[2];p=os.path.abspath(n+'.tsv')
gen.make(p,c['roll'],[('%d\t%s%s'%(k,(b+'\t') if b else '','' if d is None else gen.ls(d))) for k,b,d in c['tail']],c.get('wait',260))
r=tas.tas_build(p);d=tas.tas_deploy(r['output'],name=n+'.stas',overwrite=True);print(r['total_frames'],'F',d['bytes'],'bytes',(r.get('stderr') or '')[-300:])
