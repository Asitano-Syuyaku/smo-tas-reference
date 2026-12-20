import os
import sys,subprocess,json,math,pathlib,shutil
import lunakit as l
P=pathlib.Path
d=P(__import__("os").environ["KFR_STAS"])
key=sys.argv[1]
s=P('shift2.tsv').read_text()
for p in sys.argv[2:]:
 a,b=p.replace('_','\t').split('=')
 assert a in s,a
 s=s.replace(a,b)
P(key+'.tsv').write_text(s)
P('KFRCascade5.tsv').write_text(s)
subprocess.run(['python3',os.environ['KFR_TSV_TAS'],'-s','KFRCascade5.tsv','test.stas'],check=True)
import time
for i in range(200):
 if not l.yuzu_lunakit_status()["running"]:break
 time.sleep(.1)
assert not l.yuzu_lunakit_status()['running']
shutil.copyfile('test.stas',key+'.stas')
shutil.copyfile('test.stas',d)
assert not l.yuzu_lunakit_load(d.name)['result']
import runpy,contextlib
sys.argv=["qtwatch.py",key]
with contextlib.redirect_stdout(open("/dev/null","w")):runpy.run_path("qtwatch.py")
a=json.load(open(key+'.json'))
prev=''
for x in a:
 f=x['qtf'];st=int(x['qts']).to_bytes(8,'little')
 if f>=468 and (prev!=st or x['qtv']==25 and prevv!=25 or f in (477,478,479,518,519,520,521,522,523)):
  print(f,st,*[round(x['qt'+k],2) for k in 'xyzva'],round(math.hypot(x['qtu'],x['qtw']),2))
 prev=st;prevv=x['qtv']
