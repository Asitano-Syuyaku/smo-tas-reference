from kfr import *
import time
m=rock_mesh(tuple(np.load('simmesh.npz').values()))
s=np.load('tops.npy')
a=trace(Path('v19.json'))
profile=tj_profile(a)
angle=np.degrees(np.arctan2(a[479][3],a[479][5]))%360
print(triple(s,a[479][None,:3],np.array([angle]),np.array([7]),template=profile))
print(a[519])
start=prefix(a,473)
print(jump(m,start[None],np.array([2.24])))
for line in sys.argv[1:]:
 keys=line.split()
 starts=np.stack([prefix(trace(Path(k+'.json')),473) for k in keys])
 si=np.concatenate([np.linspace(a,b,21) for a,b in zip(starts,starts[1:])])
 t=time.time()
 rows=list(sweep(m,s,si,np.arange(-4,6,.1),np.arange(1,34),473,profile))
 print(len(rows),time.time()-t)
 if rows: print('best',sorted(rows,key=lambda r:(r[11],-r[14]))[0])
