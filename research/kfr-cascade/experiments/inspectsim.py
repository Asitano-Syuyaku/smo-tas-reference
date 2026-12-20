from kfr import *
import time
m=rock_mesh(tuple(np.load('simmesh.npz').values()))
s=platforms(Path(sys.argv[1]))
np.save('tops.npy',s)
print(len(m[0]),s.shape)
for k in ['race0','sj1','rc232','sj5','rc138','aim1','edge1','l113','r9','r94','near1','r84','l11','toe1']:
 a=trace(Path(k+'.json'));f=next(i for i in range(470,478) if a[i+1][4]==21)
 x=a[f];v=a[f+1];ang=np.degrees(np.arctan2(v[3],v[5])-np.arctan2(x[3],x[5]))
 print(k,'diff',round(ang,2),'prev',round(np.linalg.norm((x[:3]-a[f-1][:3]-x[3:6])[[0,2]]),1), 'fix',ball_fix(m,x[None,:3]).round(2),*[np.round(r,1).tolist() for r in jump(m,x[None],np.array([2.3]))][:4])
 if k=='race0':
  for sw in [7,8,9]:
   print(triple(s,a[479][None,:3],np.array([237.3]),np.array([sw])))
