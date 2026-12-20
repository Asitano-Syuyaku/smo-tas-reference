import sys,struct
sys.path.insert(0,'.')
from decode import load
def summary(p, frames):
    h,r=load(p); out=[]
    for x in r:
        f=x['f']
        if f not in frames: continue
        k=x['k'];F=x['F'];U=x['U']
        if k=='UcIn': out.append(f"{f} UcIn move=({F[0]:.4f},{F[1]:.4f},{F[2]:.4f}) gdepth={F[17]:.3f} gfr={U[18]} flag={U[19]:#x} n=({F[23]:.4f},{F[24]:.4f},{F[25]:.4f})")
        elif k=='ColIn': out.append(f"  ColIn move=({F[0]:.4f},{F[1]:.4f},{F[2]:.4f}) start=({F[3]:.3f},{F[4]:.3f},{F[5]:.3f}) rad={F[18]:.3f} sc={F[19]:.3f} fast={U[20]:#x}")
        elif k=='FcpIn': out.append(f"    FcpIn step={F[18]:.4f} curr={F[19]:.4f} prev={F[20]:.4f}")
        elif k=='FcpOut': out.append(f"    FcpOut hit={U[0]} step={F[1]:.4f} curr={F[2]:.4f} prev={F[3]:.4f} flag={U[16]:#x}")
        elif k=='ArrowOut':
            nm=x['raw'][96:104].split(b'\0')[0].decode(errors='replace')
            out.append(f"      Arrow {nm} leg={U[0]} start=({F[2]:.3f},{F[3]:.3f},{F[4]:.3f}) end=({F[5]:.3f},{F[6]:.3f},{F[7]:.3f})")
        elif k in('CrvaIn','CrvaOut'): out.append(f"    {k} gdepth={F[4]:.4f} gfr={U[5]} flag={U[6]:#x} n=({F[10]:.5f},{F[11]:.5f},{F[12]:.5f}) push=({F[13]:.4f},{F[14]:.4f},{F[15]:.4f})/({F[16]:.4f},{F[17]:.4f},{F[18]:.4f})")
        elif k=='Legs':
            s=f"    Legs n={U[0]}"
            for i in range(min(U[0],3)):
                a=1+i*8; s+=f" | L{i} max={F[a]:.4f} n=({F[a+1]:.4f},{F[a+2]:.4f},{F[a+3]:.4f}) d={F[a+4]:.4f}"
            out.append(s)
        elif k=='ColOut': out.append(f"  ColOut ret=({F[0]:.4f},{F[1]:.4f},{F[2]:.4f}) gdepth={F[7]:.4f} gfr={U[8]} flag={U[9]:#x} n=({F[13]:.5f},{F[14]:.5f},{F[15]:.5f})")
        elif k=='OnGround': pass
        elif k in ('UnsIn','UnsOut'): out.append(f"  {k} vel=({F[0]:.5f},{F[1]:.5f},{F[2]:.5f}) n=({F[3]:.6f},{F[4]:.6f},{F[5]:.6f}) prev=({F[6]:.5f},{F[7]:.5f},{F[8]:.5f}) ray={U[9]&0xff}")
        elif k=='Cibc': out.append(f"  Cibc{'Out' if U[25] else 'In'} n=({F[0]:.6f},{F[1]:.6f},{F[2]:.6f})")
    # callback stats per frame: regular/support increments
    import collections
    inc=collections.defaultdict(lambda:[0,0,0])
    last=None
    for x in r:
        if x['k']=='CbIn': last=x
        elif x['k']=='CbOut' and last:
            dr=x['U'][0]-last['U'][17]; ds=x['U'][1]-last['U'][18]
            inc[x['f']][0]+=1; inc[x['f']][1]+= dr>0; inc[x['f']][2]+= ds>0
    og=collections.defaultdict(list)
    for x in r:
        if x['k']=='OnGround': og[x['f']].append(x['U'][0])
    return out,inc,og
fr=set(range(int(sys.argv[2]),int(sys.argv[3])+1))
o,inc,og=summary(sys.argv[1],fr)
print('\n'.join(o))
for f in sorted(fr): print(f,'callbacks/regular+/support+',inc[f],'isOnGround',''.join(map(str,og[f])))
