# 1〜3段目の縦の軌道(MASTER §4 の式)。hold は A を押すフレーム数(10で頭打ち)
def power(stage,v):
    k=(max(3,min(v,14))-3)/11
    return {1:17+2.5*k,2:19.5+1.5*k,3:19.5+5.5*k}[stage]
G={1:1.5,2:1.5,3:1.0}
def heights(stage,hold,v=14,n=90,floor=0):
    p=power(stage,v);y=0;out=[0.];vy=p
    for i in range(1,n):
        if i>min(hold,10): vy-=G[stage]
        vy=max(vy,-35); y+=vy; out.append(y)
        if y<floor-1e-3: break   # ちょうど床の高さではまだ着地しない(実測)
    return out
def air(stage,hold,v=14): return len(heights(stage,hold,v))-1   # 床に着くまでの更新数
# romfs: 床 2312.75、天井 2996.75-頭160、壁の面 612.4+半径55、足場の端 1812.4
FLOOR=2312.75; CEIL=2996.75-160; WALL=612.4+55; MOON=(2508.,747.,141.48); EDGE=1812.4
RISE=1062.   # これより近くから TJ 4F以上で跳ぶと上昇中にムーンの手前側へ触れる(1048.6で触れ、1062.8で触れない)
def tj(hold,pull,zT,v=14.,r=1.):
    """TJ踏切(入力フレーム0)からムーンに最初に触れる更新 n とその位置。pull=後ろへ引き始めるフレーム(None=引かない)"""
    if zT<(1091. if hold==2 else RISE): return None   # 2F: 1075.6 で上昇中に触れ、1091.6 で抜けた
    y=0;vy=25.;z=zT;s=v
    for n in range(1,60):
        if n>min(hold,10): vy-=1
        y+=vy
        if FLOOR+y>CEIL: y=CEIL-FLOOR; vy=0.
        back=pull is not None and n+1>pull
        if back: s-=r if s>0 else .5*r   # r=引くスティックの半径。減速は半径に比例(実測)
        z-=s
        if z<=WALL:
            if hold>2 and not back and vy<0: return None   # 前へ入れたまま壁に着くと壁つかまりになる
            z=WALL; s=min(s,0.)
        if y<=0: return None
        if (FLOOR+y-MOON[0])**2+(z-MOON[1])**2<=MOON[2]**2: return n,FLOOR+y,z,s
    return None
# CTでの前後のずれ(実測, DevTestShapesStage)。[CTのstep][引いてからのF]。1F以内は手前へずれる
DZ={32:{2:-87.3,3:-90.9,4:-93.7,5:-95.6,6:-95.9,7:-95.6,8:-95.0},33:{2:-82.3,3:-85.2,4:-87.5,5:-89.1,6:-89.2}}
def _fill(a,b): return {t:(a if t<=4 else a+(b-a)*(t-4)/5) for t in range(2,10)}   # 1,4,9Fの実測の間を直線で補う(2,3Fは未測定)
DZ.update({35:_fill(-20.2,-27.7),36:_fill(-4.2,1.7),37:_fill(11.,29.2),38:_fill(23.1,51.4),39:_fill(-72.2,-66.),40:_fill(-75.3,-68.6),41:_fill(-71.2,-64.6),42:_fill(-63.1,-56.8),34:{2:-2.7,3:-20.6,4:-34.6,5:-44.5,6:-49.,7:-52.9},31:{2:-78.,3:-82.,4:-85.2,5:-87.4,6:-87.6,7:-87.7}})
def depth(y,z): return MOON[2]-((y-MOON[0])**2+(z-MOON[1])**2)**.5
def clip(n,y,z,s,pull=None):
    """触れる瞬間に間に合うCT(step=n-1)での判定。3=確実 2=抜ける見込み 1=境目 0=抜けない"""
    c=n-1; t=0 if pull is None else c-pull
    if c not in(31,32,33,39,40,41) or t<2: return 0
    if c==41: e=z-58.5; g=2 if e<=614.3 else 1 if e<617.5 else 0   # 実測 -56〜-61。614.0で抜け、615.1で抜けない
    else: e=z+DZ[c][min(t,max(DZ[c]))]; g=2 if e<=620 else 1 if e<626 else 0   # 621.8以下で抜け、626.4で抜けない
    return 3 if g==2 and depth(y,z)>=2 and (c==41 and e<=612 or c!=41 and e<=618) else g
