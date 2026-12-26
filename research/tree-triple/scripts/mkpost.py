# mkpost.py 名前 元(押すまでの台本) 押したF "all.cpp の結果1行" : 押した後〜ゴール。押したF=636 のときの時刻をずらす
import subprocess,sys,re,os
n,base,P,l=sys.argv[1],sys.argv[2],int(sys.argv[3]),sys.argv[4];s=P-636;q=l.split('|')
x,z,h0,a1,a2,a3,d,a4,a5,a6,a7,n1,n2,m=[float(v) for v in q[1].split()];n1,n2,m=int(n1),int(n2),int(m)
t,w,f1,c4,dv,gd,b1,b2=[float(v) for v in q[2].split()];t,w,b1,b2=int(t),int(w),int(b1),int(b2);assert w==9
g=lambda k:int(re.search(k+r'(\d+)',l)[1]);land,V,cb,wall=g('着地'),g('Vault'),g('CB'),g('壁');f=lambda v:'%.3f'%(v%360);H=[]
def add(a,b,k='',ang=None):
    if b>=a:H.append('%d-%d:%s%s'%(a+s,b+s,k,'@'+ang if ang else ''))
C=744+n1;T=V+n2;fac=float(sys.argv[5]) if len(sys.argv)>5 else 178.
add(637,C-9-int(os.environ.get('RET','3')),'y');add(743,743,'b');add(744,C-1,ang=f(a1));add(C,C+2,ang=f(a2));add(C+3,C+11,ang=f(a3));add(C-int(os.environ.get('LEAD','1')),C-int(os.environ.get('LEAD','1')),'dr');add(C+1,C+9,'y');add(C+10,C+10,'zl');add(C+11,T-12-int(os.environ.get('YE','3')),'y');add(C+11,C+11,'zl')
add(C+12,land,ang='|'.join(f(fac+k) for k in(-90,0,90)));add(land+3,land+4,'zl');add(land+4,land+4,'x');add(land+2,T-3,ang=f(d));add(T-7,T-7,'dr');add(T-2,T+1,ang=f(a4))
far=f(a4-140);add(T+2,T+2,ang=far);add(T+3,T+3,ang=far if a4-25>a5+12 else f(a5));add(T+4,cb,ang=f(a5));add(T+4,T+5,'zl');add(T+5,T+27,'y')
B=wall+1;e=max(cb+m+1,B-4);add(cb+1,cb+m,ang=f(a6));add(cb+m+1,e,ang=f(a7));add(e+1,B+1,ang='15')
for k in range(9):
    add(B+26*k,B+26*k,'b')
    if k<8:add(B+2+26*k,B+27+26*k,ang='180' if k%2==0 else '0')
C=B+210+t;ang=39.4+(f1-75.6)*15.8/5.2;D=C+10
add(B+210,C-1,ang='180');add(C-1,C-1,'dr');add(C,C+1,ang=f(ang));add(C+2,C+2,ang=f(f1-141));add(C+3,C+9,ang=f(c4));add(C+1,C+8,'y');add(C+9,C+9,'zl');add(C+10,C+22,'zl+y');add(C+23,C+85,'zl');add(D,D+24,ang=f(dv));add(D+25,C+85,ang=f(gd));add(D-1+b1,D-1+b1,'bst');add(D-1+b2,D-1+b2,'bst')
r=subprocess.run(['python3','after.py',n,str(C+85+s),','.join(H),base],capture_output=True,text=True,env=dict(os.environ,CUT=str(P+1)));print(r.stdout,r.stderr[-400:],'ずらし',s,'Boost',D-1+b1+s,D-1+b2+s)
