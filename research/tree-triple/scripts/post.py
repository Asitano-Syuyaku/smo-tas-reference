# TJ以降(ST → GP → Dive → CB → GP → Dive → 着地)の総当たり。実測から作ったCB表を使う。
# S = SpinCap の最初のF、h = S→HipDrop のF、k = CB(vy=21のF)→HipDrop のF
import csv,os,math,collections,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)));import mkdata as M
D='data/'
EDGE=(515,6686);LAND=(478,6643)
def cbtable():
    T={8:37,14:42}                                       # tt_e.jsonl の2本
    for n in('b1','b4'):
        R=collections.defaultdict(dict)
        for r in csv.DictReader(open(D+n+'.csv')):R[r['trial']][int(r['f'])]=r
        for q in R.values():
            st=[f for f in sorted(q) if f>=320 and q[f]['state']=='HipDrop']
            cb=[f for f in sorted(q) if f>340 and q[f]['state']=='Jump' and float(q[f]['h'] if 'h' in q[f] else 16)>0]
            if not st or not cb or cb[0]<st[0]:continue
            f=cb[0];T[st[0]-323]=f-int(21-float(q[f]['vy']))-323
    return T
def flight(x,y,z,face,h,cb,k,S):
    """SpinCap の最初のFの位置から。戻り値 [(F,状態,x,y,z)]"""
    a=math.radians(face);u=(math.sin(a),math.cos(a));o=[(S,'SpinCap',x,y,z)];f=S;vy=5.7
    def mv(v,w,s):
        nonlocal x,y,z,f
        x+=u[0]*v;z+=u[1]*v;y+=w;f+=1;o.append((f,s,x,y,z))
    for i in range(h):mv(7,vy,'HipDrop' if i==h-1 else 'SpinCap');vy-=.3
    mv(0,0,'HeadSlid');vy=26
    while f<S+cb-1:mv(20,vy,'HeadSlid');vy=max(vy-2,-35)
    vy=21
    for i in range(k+1):mv(16,vy,'HipDrop' if i==k else 'Jump');vy-=1
    mv(0,0,'HeadSlid');vy=26
    for i in range(45):mv(20,vy,'HeadSlid');vy=max(vy-2,-35)
    return o
if __name__=='__main__':
    T=cbtable();print('CB表 h→CB',dict(sorted(T.items())))
    X,Y,Z=2352.929443,1464.391602,8027.421875;best=[]
    import subprocess
    jar=os.environ['VC_JAR'];j='java'
    for n in range(30,50):
        face=226.5
        for _ in range(3):
            r=subprocess.run([j,'-Djava.awt.headless=true','-cp',os.environ['VC_CLASSES']+os.pathsep+jar,'com.vectorcalculator.TreeTJ',str(n),str(LAND[0]),str(LAND[1]),'%.4f'%face],capture_output=True,text=True,check=True)
            l=[list(map(float,q.split(','))) for q in r.stdout.splitlines()[1:]][-1]
            x,y,z,vx,vy,vz=l[2:8]
            face=math.degrees(math.atan2(LAND[0]-x,LAND[1]-z))%360
        x+=vx;z+=vz;y+=vy-1;S=276+n                       # CTの最初のFはまだTJの速度で動く
        for h,cb in T.items():
            for k in range(1,30):
                o=flight(x,y,z,face,h,cb,k,S);a=math.radians(face)
                for f,s,px,py,pz in o:
                    if (px-EDGE[0])*math.sin(a)+(pz-EDGE[1])*math.cos(a)>=0:
                        if py<2400:break
                        # 縁を越えた: 2400 に着くF
                        g=next((q for q in o if q[0]>=f and q[3]<=2400),None)
                        if g:best.append((g[0],-round(py),n,h,cb,k,round(face,2),round(g[2]),round(g[4]),f))
                        break
    best.sort();print('着地F, 縁での高さ, TJのF, h, CB, k, 向き, 着地XZ, 縁を越えたF')
    for b in best[:25]:print(b)
