# 使い方: out2tsv.py 結果ファイル 順位 名前  → TSV作成・変換・配置と、予測の軌道 名前.pred.csv
import sys,os,subprocess
sys.dont_write_bytecode=True
import tas
L=sorted(open(sys.argv[1]).read().splitlines(),key=lambda l:float(l.split()[0]))[int(sys.argv[2])];n=sys.argv[3]
r=subprocess.run(['sim2/opt','lost.kcl','dump']+L.split('|')[1].split(),capture_output=True,text=True,check=True);print(L.split('|')[0],r.stderr.strip())
open(n+'.pred.csv','w').write(r.stdout);o=['$independent_gyro = true','2','1\t+','4','1\tlsx(0; 32767)','4','1\ta','260','/absStick on'];R=[l.split(',') for l in r.stdout.splitlines()]
o+=['1\tzl\tls(%s)'%R[0][5]]*24;prev=None
for f,z,y,b,s,a,*_ in R:
    t='\t'.join((['zl'] if z=='1' else [])+(['b'] if b=='1' else [])+(['y'] if y=='1' else []))
    sh=''
    if s=='1':
        rc=R.index([f,z,y,b,s,a,*_])+1<len(R) and R[int(f)-int(R[0][0])+1][3]=='1' and R[int(f)-int(R[0][0])+1][1]=='0'
        sh='al(3;3;0)\tgl(0;0;0;-3;-3;0)\t' if rc else 'ar(0;3;0)\tgr(0;0;0;-3;0;0)\t'
    o.append('1\t'+(t+'\t' if t else '')+sh+'ls(%s)'%a)
o.append('90');open(n+'.tsv','w').write('\n'.join(o)+'\n')
q=tas.tas_build(os.path.abspath(n+'.tsv'));d=tas.tas_deploy(q['output'],name=n+'.stas',overwrite=True);print(q['total_frames'],'F 配置',d['bytes'])
