# goal.py 名前 最後のCTの向き Dive中の向き [CTまでのF=3] [motionの先行F=1] [最初のBのF=856] : g3(壁キック1回目まで)の続きをゴールまで
import subprocess,sys
n,a,d=sys.argv[1:4];t=int((sys.argv+['3']*9)[4]) if len(sys.argv)>4 else 3;lead=int(sys.argv[5]) if len(sys.argv)>5 else 1;B=int(sys.argv[6]) if len(sys.argv)>6 else 856
import os
H=("637-755:y,743:b,760:dr,765-773:y,774:zl,775-811:y,775:zl,795-796:zl,796:x,816:dr,827:zl,828:zl,828-850:y,744-763:@184.519,764-766:@166.623,767-775:@181.039,776-792:@88|178|268,"
 "794-820:@VD,821-824:@77.997,825-826:@297.997,827-833:@29.997,834-%d:@%s,%d-%d:@15"%(833+int(os.environ.get("CM","8")),os.environ.get("CA","90"),834+int(os.environ.get("CM","8")),B+1)).replace('@VD','@'+os.environ.get('VD','49.766')).split(',')
for k in range(9):H+=['%d:b'%(B+26*k)]+(['%d-%d:@%d'%(B+2+26*k,B+27+26*k,180 if k%2==0 else 0)] if k<8 else [])
T=B+210;C=T+t  # T: 9回目の踏切 C: CT
H+=['%d-%d:@180'%(T,C-1),'%d:dr'%(C-lead),'%d-%d:@%s'%(C,C+1,a.split('/')[0]),'%d:@%s'%(C+2,a.split('/')[1]),'%d-%d:@%s'%(C+3,C+9,a.split('/')[-1]),'%d-%d:y'%(C+1,C+8),'%d:zl'%(C+9),'%d-%d:zl+y'%(C+10,C+22),'%d-%d:@%s'%(C+10,C+34,d),'%d-%d:@%s'%(C+35,C+90,os.environ.get('GD',d))]
L=int(sys.argv[7]) if len(sys.argv)>7 else C+25  # 着地してRollになるF
BF=[int(q) for q in os.environ.get('BST','1098').split('+')];RC=int(os.environ.get('RC','0'));E=RC if RC else L+60 # BST: Roll Boostの振りのF  RC: 上投げのF
H+=['%d-%d:zl'%(C+23,E)]+['%d:bst'%f for f in BF]
if RC:H+=['%d:ut'%RC,'%d:b'%(RC+1),'%d-%d:y'%(RC+2,RC+40)]
print(subprocess.run(['python3','after.py',n,str(L+60),','.join(H).replace('mu2','bst'),'sp7'],capture_output=True,text=True))
