import glob,json,math,os
seen=set()
for k in sorted(glob.glob('*.json')):
 try:
  a={v['qtf']:v for v in json.load(open(k))}
  f=next(i for i in range(470,478) if a[i+1]['qtv']==21)
  p=a[f]
  sig=tuple(round(p['qt'+x],1) for x in 'xyz')+(f,)
  if sig in seen:continue
  seen.add(sig)
  def h(j):return math.hypot(a[j]['qtu'],a[j]['qtw'])
  print(k[:-5],f,*sig[:-1],round(p['qta'],1),round(math.degrees(math.atan2(a[f+1]['qtu'],a[f+1]['qtw']))%360,1),round(h(f+1),1),round(max(h(j) for j in range(f+1,f+7)),1),next((i for i in range(f+1,f+11) if a[i]['qtv']==25),0))
 except:pass
