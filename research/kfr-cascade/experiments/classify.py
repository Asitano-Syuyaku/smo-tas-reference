exec(open('runbench.py').read().split('angle=')[0])
import glob
seen=set(); allx=[]
for k in sorted(glob.glob('*.json')):
 try:
  a=trace(Path(k))
  f=next(i for i in range(470,478) if a[i+1][4]==21)
  q=prefix(a,f); sig=tuple(np.round(q,2))
  if sig in seen:continue
  seen.add(sig)
  hs=[np.hypot(a[i][3],a[i][5]) for i in range(f+1,f+7)]
  allx.append((k,q,hs[0],max(hs)))
 except (KeyError,TypeError,StopIteration):pass
x=np.stack([r[1] for r in allx])
fix=ball_fix(m,x[:,:3]);b=np.hypot(fix[:,0],fix[:,2])
for j,r in enumerate(allx):
 if r[2]<10 or b[j]>.01:print(r[0],round(b[j],1),round(x[j,7],1),round(x[j,4],1),round(r[2],1))
