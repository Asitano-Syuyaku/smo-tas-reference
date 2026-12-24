# 足場の上だけで完結する測定用の台本。trial = {z0, ev:[(frame, ボタン, 横スティック)], n:長さ}
import struct,json,sys
from stas import *
import gen
from gen import cmd,NEU
def ctrl(btn,x,y=0): return bytes([0])+sum(1<<b for b in btn).to_bytes(7,'little')+struct.pack('<iiii',x,y,0,0)
def make(name,trials,settle=44,ax='x',X=-300):
    out=[];f=0;meta=[]
    fr=lambda: out.append(cmd(0,struct.pack('<I',f)))
    fr(); out.append(cmd(0xc004,bytes([ax!='x'])))
    for t in trials:
        if t.get('go'):
            fr(); out.extend([cmd(0xc005,b'\x04'),cmd(0xc001,gen.GOB),cmd(1,ctrl([],0))]+NEU); f+=1
            for i in range(t.get('w0',70)): fr(); f+=1
            # ムーンはカメラに約2秒映らないと取れない。近くに立って映してから開始位置へ戻す
            if not t.get('nov'):
                out.append(cmd(0xc002,struct.pack('<7f',X,2325,t.get('view',1000),0,1,0,0)))
                for i in range(t.get('vn',200)): fr(); f+=1
        fr(); out.extend([cmd(0xc005,b'\x04'),cmd(1,ctrl([],0))]+NEU+[cmd(0xc002,struct.pack('<7f',X,t.get('y',2325),t['z0'],0,1,0,0))]); f+=1
        for i in range(settle):
            fr(); f+=1
            if t.get('r') and i in(12,18): out.append(cmd(1,ctrl([7] if i==12 else [],0)))  # Rでカメラを後ろへ
            if i==settle-6: out.append(cmd(0xc005,bytes([t.get('sp',1)])))
        meta.append([t,f]); ev={}
        for k,b,x in t['ev']: ev[k]=(b,x)
        for k in range(t['n']):
            fr()
            if k in t.get('spd',{}): out.append(cmd(0xc005,bytes([t['spd'][k]])))
            if k in ev: b,x=ev[k]; out.append(cmd(1,ctrl(b,x) if ax=='x' else ctrl(b,0,x)))
            for d,on in (t.get('ct') and ((t['ct'],1),(t['ct']+1,0)) or ()):
                if k==d: out.append(cmd(2,struct.pack('<4B6f',0,0,0,0,*((0,3,0,3,0,0) if on else (0,)*6))))
            f+=1
    h=bytearray(gen.h); struct.pack_into('<II',h,20,0,f)
    open(S+name+'.stas','wb').write(bytes(h)+b''.join(out)); json.dump(meta,open(name+'.json','w')); print(name,f,'F',len(trials),'本')
def read(name,path):
    runs=[{}];last=0
    for l in open(path):
        v=json.loads(l)['values']; g=v.get('sf') or 0
        if g and g<last-5: runs.append({})
        if g: runs[-1][g]=v; last=g
    R=max(runs,key=len)
    nm=lambda v:b''.join(struct.pack('<Q',int(v.get(k) or 0)) for k in('s1','s2')).split(b'\0')[0].decode('ascii','replace').replace('PlayerState','')
    for t,b in json.load(open(name+'.json')):
        yield t,{g-b:(v.get('y')or 0,v.get('z')or 0,v.get('vy')or 0,nm(v)) for g,v in R.items() if -8<=g-b<t['n']}
