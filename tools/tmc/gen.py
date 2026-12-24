# 元台本 start-end.stas の水道ステージ部分を切り出し、CT(12510/12511のMOT)だけを d フレームずらす
import sys,struct
from stas import *
h,C,_=load(S+'start-end.stas')
GO=b'\x01\x00\x00\x00'+struct.pack('<H',22)+b'ForestWorldWaterExStage\0'[:0]
def go():
    n=b'ForestWorldWaterExStage\0'
    x=b'\x01\x00\x00\x00'+struct.pack('<H',len(n))+n
    return x
def cmd(t,d): return struct.pack('<H',t)+len(d).to_bytes(6,'little')+d
SP={12140:4,12495:1,12522:4,12715:1}
NEU=[cmd(2,bytes([0,k,0,0])+bytes(24)) for k in(0,1)]
def build(ds,first=12136,last=12830,off=0,lead=0,fast=0):
    out=[];f=0
    for d in ds:
        by={}
        for fr,t,dat in C:
            if first<=fr<=last and t in(1,2): 
                g=fr
                if t==2 and fr in(12510,12511): g=fr+d
                by.setdefault(g,[]).append((t,dat))
        out.append(cmd(0,struct.pack('<I',f)))
        out.append(cmd(0xc001,GOB)); out.append(cmd(1,bytes(24))); out+=NEU; f+=1
        for _ in range(lead): out.append(cmd(0,struct.pack('<I',f))); f+=1
        for fr in range(first+off,last+1):
            out.append(cmd(0,struct.pack('<I',f)))
            if fr-first in(2,20,40): out+=NEU
            if fast and fr in SP: out.append(cmd(0xc005,bytes([SP[fr]])))
            for t,dat in sorted(by.get(fr,[]),key=lambda z:z[0]): out.append(cmd(t,dat))
            f+=1
    hh=bytearray(h); struct.pack_into('<II',hh,20,0,f); 
    return bytes(hh)+b''.join(out),f
# 既存の変換器が書いた GO と同じ並び(入口名つき)にする
_,c0,_=load(S+'lab_mas6_ctl.stas')
g=[x for x in c0 if x[1]==0xc001][0][2]
n0=struct.unpack_from('<H',g,4)[0]; tail=g[6+n0:]
n=b'ForestWorldWaterExStage\0'; GOB=g[:4]+struct.pack('<H',len(n))+n; GOB+=bytes(-len(GOB)%4)+b'\x09\0EX_Water\0'
if __name__=='__main__':
    print(GOB, struct.unpack_from('<II',load(S+'lab_mas6_ctl.stas')[0],20), struct.unpack_from('<IIIII',h,16))
    ds=[int(x) for x in sys.argv[2].split(',')]; kw=dict(a.split('=') for a in sys.argv[3:]); kw={k:int(v) for k,v in kw.items()}
    b,f=build(ds,**kw); open(S+sys.argv[1],'wb').write(b); print(sys.argv[1],f,'F')
