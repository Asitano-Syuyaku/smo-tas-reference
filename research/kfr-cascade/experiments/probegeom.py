import numpy as np,json,sys
z=np.load('patch.npz')
t,n,i=z.values()
for f in sys.argv[1:]:
 print(f)
 for x in json.load(open(f+'.json')):
  if not 473<=x['qtf']<=478:continue
  p=np.array([x['qt'+k] for k in 'xyz']);v=np.array([x['qt'+k] for k in 'uvw'])
  for a in [0,120,240]:
   r=np.radians(x['qta']+a)
   q=p+30*np.array([np.sin(r),0,np.cos(r)])
   uv=np.linalg.solve((t[:,1:]-t[:,:1])[:,:,[0,2]].transpose(0,2,1)+1e-12*np.eye(2),(q-t[:,0])[:,[0,2]])
   h=np.sum((t[:,0]-q)*n,1)/np.maximum(n[:,1],1e-6)
   for j in np.where((uv.min(1)>-0.001)&(uv.sum(1)<1.001)&(n[:,1]>.1)&(abs(h)<35))[0]:
    print(x['qtf'],a,i[j],round(h[j],2),round(n[j]@v,2),end=' | ')
  print()
