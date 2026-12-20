import sys,json,numpy as np
z=np.load("patch.npz")
t,n,i=z.values()
for name in sys.argv[1:]:
 a=json.load(open(name+'.json'))
 for x in a:
  f=x['qtf']
  if f not in [474,475]:continue
  p=np.array([x['qt'+k] for k in 'xyz']);v=np.array([x['qt'+k] for k in 'uvw']);r=np.radians(x['qta'])
  q=p+30*np.array([np.sin(r),0,np.cos(r)])
  k=np.flatnonzero(i==42556)[0]; u,w=np.linalg.solve((t[k,1:]-t[k,:1])[:,[0,2]].T,(q-t[k,0])[[0,2]])
  print(name,f,q.round(1),'gap',round(n[k]@(q-t[k,0])/n[k,1],2),'vn',round(n[k]@v,2),'bary',np.round([1-u-w,u,w],2))
