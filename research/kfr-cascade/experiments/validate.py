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
face,at,boost,w,p,h=jump(m,x,np.where(x[:,4]<-5,.9,2.24))
blocked=(x[:,7]>4)|(w>.5)
from collections import Counter
print(len(allx),Counter(zip(blocked,[r[2]<10 for r in allx])))
for j,r in enumerate(allx):
 if face[j]>=0 or r[3]>27 or blocked[j]!=(r[2]<10):print(r[0],face[j],round(w[j],2), round(x[j,7],2),round(r[2],1),round(r[3],1))
grid=np.array([[float(r[i]) for i in (2,3,4,5,6)] for r in list(csv.reader(open('finalgrid.csv')))[1:] if r[7]=='0' and not any(r[i] for i in [13,15,17,19])])
x=np.column_stack([grid[:,:3],unit(grid[:,3])*grid[:,4,None],grid[:,3],np.zeros(len(grid))])
face,at,boost,w,p,h=jump(m,x,np.zeros(len(x)))
print('reverse',Counter(face),p[:,1].min(),p[:,1].max())
r=list(sweep(m,s,x,[0],list(range(-40,41)),473,None));print(len(r));print(r[:1])
for j in range(0,len(x),8):print(j,p[j],h[j])
for delay in range(6):
 k=np.repeat(np.flatnonzero(at),81);switch=np.tile(np.arange(-40,41),len(k)//81)
 land,end,speed=triple(s,p[k]+unit(h[k])*30*delay,h[k],switch)
 print(delay,(land>0).sum(),(land[land>0]+delay+477).min(initial=1000))
