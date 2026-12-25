# spincheck.py 名前... : 台本のスティックから Spin 判定の成立F(MASTER §7.1)を計算
import math,sys
def check(name):
    t=0;S={}
    for l in open('cand/%s.tsv'%name):
        p=l.rstrip('\n').split('\t')
        if not p[0].isdigit():continue
        n=int(p[0]);a=[x for x in p[1:] if x.startswith('ls(')]
        for k in range(n):r=math.radians(float(a[0][3:-1])) if a else 0;S[t+k-296]=(math.cos(r),math.sin(r)) if a else (0,0)
        t+=n
    F=sorted(S);use=0;out=[]
    for i,f in enumerate(F):
        use=min(use+1,128);s=0
        for k in range(0,min(70,use-1,i)):
            a,b=S[F[i-k-1]],S[F[i-k]]
            if k>=30 and abs(s)>=5 and b[0]*S[f][0]+b[1]*S[f][1]>.7:out.append((f,'CCW' if s>0 else 'CW'));use=0;break
            s+=(a[0]*b[1]-a[1]*b[0])/2
    return out
if __name__=='__main__':
    for n in sys.argv[1:]:print(n,[x for x in check(n) if x[0]>560])
