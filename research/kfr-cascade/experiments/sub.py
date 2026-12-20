exec(open('hits.py').read().split('for k in sys')[0])
for k in sys.argv[1:]:
 a={x['qtf']:x for x in json.load(open(k+'.json'))}
 x=a[475];p=np.array([x['qt'+q] for q in 'xyz']);v=np.array([a[476]['qt'+q] for q in 'uvw'])
 j=np.flatnonzero(m[2]==42553)[0];n=m[1][j];b=m[0][j,0]
 print(k, 'vn',round(n@v,3), 'leg')
 for r in [0,.25,.5,1]:
  q=p+r*v+30*c.direction(x['qta']+r*.9)
  u,w=np.linalg.solve((m[0][j,1:]-b)[:,[0,2]].T,(q-b)[[0,2]])
  print(r,np.round([1-u-w,u,w,-(q-b)@n],3))
