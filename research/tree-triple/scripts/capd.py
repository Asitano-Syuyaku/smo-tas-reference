# capd.py 名前... : 帽子とMarioの距離を毎F表示。HeadSlid→Jump が Cap Bounce
import json,os,sys,struct,math
for n in sys.argv[1:]:
    Q=[{}];last=0
    for l in open('tt_%s.jsonl'%n):
        v=json.loads(l)['values'];t=v.get('tf') or 0
        if t and t<last-5:Q.append({})
        if t and v.get('vx') is not None:Q[-1][t-297]=v
        if t:last=t
    q=[x for x in Q if len(x)>200][-1];print('==',n)
    for f in range(822,842):
        if f in q:
            v=q[f];s=struct.pack('<Q',int(v['st'])).split(b'\0')[0].decode('latin1');c=[v['cx'],v['cy'],v['cz']]
            if None in c:print(f,s,'帽子なし');continue
            print(f,s,'Mario(%.1f %.1f %.1f) 帽子(%.1f %.1f %.1f) 足+40からの距離%.1f sensor y%s r%s'%(v['x'],v['y'],v['z'],*c,math.dist((v['x'],v['y']+40,v['z']),c),round(v['sy'] or 0,1),v['sr']))
