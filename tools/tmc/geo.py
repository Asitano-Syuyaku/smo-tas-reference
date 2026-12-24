# 水中ステージの当たり判定を romfs から読み、X=-300 の断面で天井と壁を出す
import sys,csv,os,numpy as np
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from tools.romfs.szs import sarc,yaz0
from tools.romfs.cascade import prisms
R=Path(os.getenv('SMO_ROMFS','romfs'))/'ObjectData'
rot=lambda x,y,z:(lambda c,s:np.array([[c[2],-s[2],0],[s[2],c[2],0],[0,0,1]])@np.array([[c[1],0,s[1]],[0,1,0],[-s[1],0,c[1]]])@np.array([[1,0,0],[0,c[0],-s[0]],[0,s[0],c[0]]]))(np.cos(np.radians([x,y,z])),np.sin(np.radians([x,y,z])))
def load(names):
    out=[];seen=set()
    for r in csv.DictReader(open(os.path.join(os.getenv('SMO_DATA','data'),'placement/ForestWorldWaterExStage.tsv')),delimiter='\t'):
        m=r['ModelName'] or r['UnitConfigName']
        if r['UnitConfigName'] not in names or r['ObjId'] in seen: continue
        seen.add(r['ObjId'])
        try: a=sarc(yaz0((R/(m+'.szs')).read_bytes()))
        except FileNotFoundError: print('なし',m); continue
        for k in [k for k in a if k.endswith('.kcl')]:
            t,n,i=map(np.concatenate,zip(*prisms(a[k]))); _,u=np.unique(i,return_index=True); t=t[u]
            M=rot(*[float(r[c]) for c in('RX','RY','RZ')])*np.array([float(r[c]) for c in('SX','SY','SZ')])
            out.append((r['UnitConfigName']+'/'+r['ObjId'],t@M.T+np.array([float(r[c]) for c in 'XYZ'])))
    return out
def ray(T,o,d):
    e,f=T[:,1]-T[:,0],T[:,2]-T[:,0]; h=np.cross(d,f); det=(e*h).sum(1); ok=abs(det)>1e-9; inv=np.divide(1.,det,where=ok,out=np.zeros_like(det))
    s=o-T[:,0]; u=inv*(s*h).sum(1); q=np.cross(s,e); v=inv*(q*d).sum(1) if 0 else inv*(q@d); t=inv*(f*q).sum(1)
    return np.sort(t[ok&(u>=-1e-6)&(v>=-1e-6)&(u+v<=1+1e-6)&(t>=0)])
if __name__=='__main__':
    G=load({'ForestWorldWaterExGround000','ForestWorldWaterExVisibleSwitchParts000','TransparentWallNoAction'})
    for n,T in G: print(n,len(T),'範囲',T.min((0,1)).round(1),T.max((0,1)).round(1))
    A=np.concatenate([T for n,T in G])
    U,D,W=np.array([0,1.,0]),np.array([0,-1.,0]),np.array([0,0,-1.])
    print('Z: 上(Y2330から)の面 / 下の面')
    for z in (*range(400,700,25),*range(700,1950,75)):
        o=np.array([-300.3,2330.,z+.3]); print(z,(2330+ray(A,o,U)[:3]).round(1).tolist(),(2330-ray(A,o,D)[:2]).round(1).tolist())
    print('Y: 奥(-Z)向きに最初に当たる面 (Z=760から)')
    for y in range(2320,2900,20): print(y,(760-ray(A,np.array([-300.3,y+.3,760.]),W)[:3]).round(1).tolist())
