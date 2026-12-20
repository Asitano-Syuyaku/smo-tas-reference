import sys,io,json,runpy,contextlib,math,pathlib,subprocess,shutil,time
import lunakit as l
P=pathlib.Path
d=P(__import__("os").environ["KFR_STAS"])
orig=P('g15.stas').read_bytes()
assert d.read_bytes()==orig and not l.yuzu_lunakit_status()['running']
l.yuzu_lunakit_speed(1)
try:
 for line in sys.argv[1:]:
  ar=line.split()
  key=ar[0]
  sys.argv=['rock.py']+ar
  with contextlib.redirect_stdout(io.StringIO()):
   exec(open('rock.py').read().replace("add(38,'ls(110)')","add(2,'ls(110)')").replace("s+='/speed 1\\n'","s+='/speed 1\\n2\\tls(110)\\n'").replace("add(3,f'ls({170.96+d})')","add(3,f'ls({float(ar[6]) if len(ar)>6 else 170.96+d})')").replace("226.84+d","float(ar[7]) if len(ar)>7 else 226.84+d"))
  a={x['qtf']:x for x in json.load(open(key+'.json'))}
  print(key,[(f,*[round(x['qt'+k],1) for k in 'xyzv'],round(math.hypot(x['qtu'],x['qtw']),1)) for f,x in a.items() if dj<=f<=dj+3 or x['qtv']==25 and f==tj+1],flush=True)
  if any(x['qtv']==25 for x in a.values()):break
finally:
 if d.read_bytes()==P('test.stas').read_bytes():
  shutil.copyfile('g15.stas',d)
  shutil.copyfile('g15.tsv','KFRCascade5.tsv')
  shutil.copyfile('g15.stas','test.stas')
  if not l.yuzu_lunakit_status()['running']:
   l.yuzu_lunakit_load(d.name)
   l.yuzu_lunakit_speed(1)
