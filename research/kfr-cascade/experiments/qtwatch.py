import lunakit as l,control as c,time,math,json,sys
s=l.yuzu_lunakit_status()
assert not s['running'] and s['loaded']=='KFRCascade5.stas' and s['stage']=='WaterfallWorldHomeStage' and not c.yuzu_status()['watch']['count'],s
ids=[]
try:
 for k,o in zip('favsx yzu w'.replace(' ',''),[436,760,752,792,736,740,744,748,756]):
  c.yuzu_watch_add('qt'+k,int(s['address_hex'],16)+o,{'f':'u32','s':'u64'}.get(k,'f32'));ids.append('qt'+k)
 n=c.yuzu_watch_read(limit=5000)['next']
 print(l.yuzu_lunakit_start()['message'],flush=True)
 time.sleep(.45)
 for i in range(240):
  s=l.yuzu_lunakit_status()
  if not s['running'] and not s['pending']:break
  time.sleep(.12)
 r=c.yuzu_watch_read(since=n,limit=5000)
finally:
 for k in ids:c.yuzu_watch_remove(k)
a=[x['values'] for x in r['samples'] if x['values']['qtf']>=300]
json.dump(a,open(sys.argv[1]+'.json','w'))
for x in a:
 f=x['qtf']
 if f in (437,442,443,470,473,478,479,480,515,538) or 505<=f<=526:
  print(f,int(x['qts']).to_bytes(8,'little'),*[round(x['qt'+k],2) for k in 'xyzav'],round(math.hypot(x['qtu'],x['qtw']),3))
print(s['player'])
