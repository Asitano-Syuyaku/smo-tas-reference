import os,struct
S=os.path.join(os.getenv('SMO_SCRIPTS','.'),'')
al=lambda x:(x+3)&~3
def load(p):
    b=open(p,'rb').read(); n,fr,ed=struct.unpack_from('<III',b,20); o=40
    l=struct.unpack_from('<H',b,o)[0]; o=al(o+2+l)
    for _ in range(2):
        l=struct.unpack_from('<I',b,o)[0]; o=al(o+4+l)
    head=b[:o]; cmds=[]; f=0
    while o<len(b):
        t=struct.unpack_from('<H',b,o)[0]; s=int.from_bytes(b[o+2:o+8],'little'); d=b[o+8:o+8+s]; o+=8+s
        if t==0: f=struct.unpack('<I',d[:4])[0]
        cmds.append([f,t,d])
    return head,cmds,n
def show(c):
    f,t,d=c
    if t==1:
        p=d[0]; bt=int.from_bytes(d[1:8],'little'); return f'{f} CTRL b={[i for i in range(20) if bt>>i&1]} L={struct.unpack_from("<ii",d,8)} R={struct.unpack_from("<ii",d,16)}'
    if t==2: return f'{f} MOT con{d[1]} {struct.unpack_from("<6f",d,4)}'
    return f'{f} T{t:#x} {d.hex() if len(d)<8 else d}'
if __name__=='__main__':
    import sys
    h,c,n=load(S+'start-end.stas'); print(n,len(c),c[-1][0],len(h))
    for x in c:
        if x[1]>2: print(show(x)) if x[1]!=0x8000 else 0
    for a,z in ((12050,12215),(12440,12530)):
        print('---')
        for x in c:
            if a<=x[0]<=z and x[1]: print(show(x))
