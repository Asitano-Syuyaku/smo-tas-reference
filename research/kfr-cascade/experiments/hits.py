import numpy as np,json,sys
import cascade as c
m=tuple(np.load("patch.npz").values())
for k in sys.argv[1:]:
 a={x['qtf']:x for x in json.load(open(k+'.json'))}
 f=next(i for i in range(470,478) if a[i+1]['qtv']==21)
 print(k)
 for j in range(f,f+4):
  x=a[j];p=np.array([x['qt'+q] for q in 'xyz']);v=np.array([x['qt'+q] for q in 'uvw'])
  before=np.array([a[j-1]['qt'+q] for q in 'xyz'])+v
  h=dict(c.contacts(m,before,x['qta']))['leg0']
  print(j,(p-before).round(2),list(c.overlaps(m,before))[:2], (h[0],round(h[1][1]-before[1],2),round(h[2]@v,2)) if h else None)
