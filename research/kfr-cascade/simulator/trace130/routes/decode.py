import gzip, struct, sys, collections
K='? UcIn UcOut ColIn ColOut FcpIn FcpOut ArrowOut CbIn CbOut CrvaIn CrvaOut Legs UnsIn UnsOut Cibc OnGround Frame MoveInput SlopeIn MoveDir'.split()
def load(p):
    d=(gzip.open if p.endswith('.gz') else open)(p,'rb').read()
    count,cap,lo,hi,en,dropped,seq,inst=struct.unpack_from('<IIiiIIII',d,0x10)
    recs=[]
    for i in range(count):
        o=0x40+i*128
        f,k,dep,sq,pad,obj=struct.unpack_from('<IHHIIQ',d,o)
        w=d[o+24:o+128]
        recs.append(dict(f=f,k=K[k],dep=dep,seq=sq,pad=pad,obj=obj,F=struct.unpack('<26f',w),U=struct.unpack('<26I',w),raw=w))
    return dict(count=count,dropped=dropped,lo=lo,hi=hi),recs
if __name__=='__main__':
    h,r=load(sys.argv[1]); print(h)
    c=collections.Counter((x['f'],x['k']) for x in r)
    for f in sorted({x['f'] for x in r}): print(f,{k:v for (ff,k),v in c.items() if ff==f})
