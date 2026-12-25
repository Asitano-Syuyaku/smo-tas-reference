# mkj.py 名前 "結果の1行" : all.cpp の結果を台本にする(踏む位置は今のまま)
import subprocess,sys
n,l=sys.argv[1:3];q=l.split('|');a=[float(v) for v in q[1].split()];g=[float(v) for v in q[2].split()]
import re
x,z,h0,a1,a2,a3,d,a4,a5,a6,a7,n1,n2,m=a;n1,n2,m=int(n1),int(n2),int(m);t,w,f1,c4,dv,gd,b1,b2=g;t,w,b1,b2=int(t),int(w),int(b1),int(b2)
cb=int(re.search(r'CB(\d+)',l)[1]);wall=int(re.search(r'壁(\d+)',l)[1]);assert n1==20 and n2==26 and w==9 and '着地792' in l
f=lambda v:'%.3f'%(v%360)
far=(a4-140)%360;two=a4-25>a5+12;fac=a3 if abs(a3-180)<40 else 180
H=['637-755:y','743:b','760:dr','765-773:y','774:zl','775-811:y','775:zl','795-796:zl','796:x','816:dr','827:zl','828:zl','828-850:y',
 '744-763:@'+f(a1),'764-766:@'+f(a2),'767-775:@'+f(a3),'776-792:@88|178|268','794-820:@'+f(d),'821-824:@'+f(a4)]
H+=(['825-826:@'+f(far)] if two else ['825:@'+f(far),'826:@'+f(a5)])+['827-%d:@%s'%(cb,f(a5)),'%d-%d:@%s'%(cb+1,cb+m,f(a6))]
B=wall+1;H+=['%d-%d:@%s'%(cb+m+1,max(cb+m+1,B-4),f(a7)),'%d-%d:@15'%(max(cb+m+2,B-3),B+1)]
for k in range(9):H+=['%d:b'%(B+26*k)]+(['%d-%d:@%d'%(B+2+26*k,B+27+26*k,180 if k%2==0 else 0)] if k<8 else [])
C=B+210+t;ang=39.4+(f1-75.6)*15.8/5.2;D=C+10
H+=['%d-%d:@180'%(B+210,C-1),'%d:dr'%(C-1),'%d-%d:@%s'%(C,C+1,f(ang)),'%d:@%s'%(C+2,f(f1-141)),'%d-%d:@%s'%(C+3,C+9,f(c4)),'%d-%d:y'%(C+1,C+8),'%d:zl'%(C+9),'%d-%d:zl+y'%(C+10,C+22),'%d-%d:zl'%(C+23,C+85),'%d-%d:@%s'%(D,D+24,f(dv)),'%d-%d:@%s'%(D+25,C+85,f(gd)),'%d:bst'%(D-1+b1),'%d:bst'%(D-1+b2)]
r=subprocess.run(['python3','after.py',n,str(C+85),','.join(H),'sp7'],capture_output=True,text=True);print(r.stdout,r.stderr[-300:],'Boost',D-1+b1,D-1+b2,'CTの向き%.1f'%ang)
