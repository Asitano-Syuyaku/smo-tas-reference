# 元の森TASの足場への着地(12442, 速度15.5〜16)から先。2段目はキャッピーを受け取った直後のジャンプ(初速22, 重力1.3)
from model import FLOOR,WALL,MOON,tj,clip
K=12442; Z1=1775.6; V1=15.5
def second(h,pl,g):
    """2段目のhold h、(引き始め,F数,半径)、着地後の待ち g → 着地までのF, 踏切Z, 速度。TJが続かない引き方は None"""
    y=0;vy=22.;n=0;z=Z1;v=V1
    while 1:
        n+=1
        if n>min(h,10): vy-=1.3
        y+=vy; cap=V1+.0143*n
        b=pl and pl[0]<=n-1<pl[0]+pl[1]
        v=(v-.97*pl[2] if v>0 else v-.5*pl[2]) if b else min(cap,v+.49); z-=v
        if y<-1e-3: break
    if pl and (4<=pl[1]<=6 or n-pl[0]-pl[1]<16): return None
    if pl and pl[1]<10: z+=1.7   # 実測とのずれ(引く長さ2,3,8,9Fで1.4〜2.0手前)
    for i in range(g+1): v=min(v+.5,14.) if v<14 else max(14.,v-.117); z-=v
    return n,z,v
def tjplan(h3,p,r,z,v):
    """TJ以降。戻り値 (CTのstep, 段階, 触れる位置)"""
    if z<((1091. if h3==2 else 1062.)+(v-14)*12): return None
    if h3==3 and p is None:
        ok=z-37*v>WALL+1 and WALL-8<z-38*v<679.5 or (WALL<z-38*v<679.5)
        return (38,3 if ok else 0,(39,2621.75,max(WALL,z-39*v),v)) if ok else None
    if p is None: return None
    q=tj(h3,p,z,v,r)
    if not q: return None
    return (q[0]-1,clip(*q,p),q)

def robust(h3,p,r,z,v,w=1.5):
    """踏切が ±w ずれても同じCTで抜けるか"""
    a=tjplan(h3,p,r,z,v)
    if not a or a[1]!=3: return None
    for d in(-w,w):
        b=tjplan(h3,p,r,z+d,v)
        if not b or b[1]<2 or b[0]!=a[0]: return None
    return a
