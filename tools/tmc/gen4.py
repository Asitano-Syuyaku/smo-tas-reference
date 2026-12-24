# 元の森TASの入力で足場に着地(12442)するまでを再現し、2段目(12442〜)とTJだけを自由に変える
import struct,json
from stas import *
import gen
from gen import cmd,NEU,GOB,C
from gen3 import ctrl
def make(name,trials,moon=False,sp=4):
    out=[];f=0;meta=[]
    def fr():
        nonlocal f
        out.append(cmd(0,struct.pack('<I',f))); f+=1
    fr(); out.extend([cmd(0xc005,b'\x04'),cmd(0xc004,b'\0'),cmd(0xc001,GOB),cmd(1,ctrl([],0))]+NEU)
    for _ in range(80): fr()
    base={}
    for F,t,d in C:
        if 12136<=F<12442 and t in(1,2): base.setdefault(F,[]).append((t,d))
    for i,t in enumerate(trials):
        fr(); out.extend([cmd(0xc005,b'\x04'),cmd(1,ctrl([],0))]+NEU+[cmd(0xc002,struct.pack('<7f',-300,2320,1063,0,1,0,0))])
        for _ in range(60): fr()
        fr(); out.extend([cmd(0xc001,GOB),cmd(1,ctrl([],0))]+NEU)
        for _ in range(2 if i and moon else 0): fr()   # ムーンを取った次の入場は2F遅れる
        meta.append([t,f]); ev={int(k):v for k,*v in t['ev']}
        for F in range(12136,t['end']+1):
            fr()
            if F-12136 in(2,20,40): out.extend(NEU)
            if F in t.get('spd',{}): out.append(cmd(0xc005,bytes([t['spd'][F]])))
            for ty,d in base.get(F,[]): out.append(cmd(ty,d))
            if F in ev: out.append(cmd(1,ctrl(*ev[F])))
            if t.get('ct') in(F,F-1): out.append(cmd(2,struct.pack('<4B6f',0,0,0,0,*((0,3,0,3,0,0) if F==t['ct'] else (0,)*6))))
    h=bytearray(gen.h); struct.pack_into('<II',h,20,0,f)
    open(S+name+'.stas','wb').write(bytes(h)+b''.join(out)); json.dump(meta,open(name+'.json','w')); print(name,f,'F',len(trials),'本')
def read(name,path):
    runs=[{}];last=0
    for l in open(path):
        v=json.loads(l)['values']; g=v.get('sf') or 0
        if g and g<last-5: runs.append({})
        if g: runs[-1][g]=v; last=g
    R=max(runs,key=len); nm=lambda v:b''.join(struct.pack('<Q',int(v.get(k) or 0)) for k in('s1','s2')).split(b'\0')[0].decode('ascii','replace').replace('PlayerState','')
    for t,b in json.load(open(name+'.json')):
        yield t,{g-b+12136:(v.get('y')or 0,v.get('z')or 0,v.get('vy')or 0,nm(v)) for g,v in R.items() if 0<=g-b<=t['end']-12136}
