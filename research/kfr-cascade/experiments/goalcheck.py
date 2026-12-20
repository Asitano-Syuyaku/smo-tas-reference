import lunakit as l,control as c,time,base64,sys
s=l.yuzu_lunakit_status()
assert not s['running'] and not s['flags']['scene_paused'] and s['loaded']=='KFRCascade5.stas'
l.yuzu_lunakit_start()
for i in range(550):
 s=l.yuzu_lunakit_status()
 if s['frame']>=673:break
 time.sleep(.06 if s['frame']<640 else .01)
else:raise RuntimeError('frame')
try:
 s=l.yuzu_lunakit_scene_pause(True)
 for f in [int(sys.argv[2]),int(sys.argv[2])+1,int(sys.argv[2])+2]:
  s=l.yuzu_lunakit_status()
  if f>s['frame']:l.yuzu_lunakit_scene_advance(f-s['frame'])
  time.sleep(.15)
  s=l.yuzu_lunakit_status()
  print(f,s['frame'],s['player']['state'],s['player']['pos'],flush=True)
  r=c.yuzu_screenshot(max_width=960)
  open(sys.argv[1]+str(f)+'.png','wb').write(base64.b64decode(r.content[0]['data']))
finally:l.yuzu_lunakit_scene_pause(False)
