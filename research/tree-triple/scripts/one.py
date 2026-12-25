import sys,subprocess;sys.path.insert(0,'.');from show import load
n=sys.argv[1];S=[l.strip().split(',') for l in open(n+'.pred.csv')];q={v['tf']:v for v in load()[-1]};o=[]
for r in S:
    v=q.get(int(r[0]));ok=v is not None and v.get('vx') is not None;o.append(' '.join(r[:6])+' '+('1 '+' '.join(repr(v[k]) for k in('x','y','z','vx','vy','vz','ang')) if ok else '0 0 0 0 0 0 0 0'))
print(subprocess.run(['sim2/step1','lost.kcl'],input='\n'.join(o)+'\n',capture_output=True,text=True).stdout,end='')
