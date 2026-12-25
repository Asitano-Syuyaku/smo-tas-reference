import sys,collections;sys.path.insert(0,'.');from show import load
Q=load();M=0xffffffff
def nx(s):
    t=(s[0]^(s[0]<<11))&M;return (s[1],s[2],s[3],((s[3]^(s[3]>>19))^(t^(t>>8)))&M)
def runs(q):
    q=[v for v in q if v.get('r3') is not None and v['tf']>=200];out={};prev=None
    for v in q:
        s=tuple(int(v['r%d'%k]) for k in range(4))
        if prev:
            f0,s0=prev;x=s0;n=None
            for i in range(4000):
                if x==s:n=i;break
                x=nx(x)
            out[v['tf']]=(n,v['tf']-f0)
        prev=(v['tf'],s)
    return {v['tf']:v for v in q},out
A,na=runs(Q[-2]);B,nb=runs(Q[-1]);F=[f for f in sorted(A) if f in B]
d=[f for f in F if any(A[f]['r%d'%k]!=B[f]['r%d'%k] for k in range(4))];print('共通F',F[0],F[-1],'乱数の状態が違うF',len(d),d[:5]);print('葉の角度が違うF',len([f for f in F if any(A[f]['l%d'%k]!=B[f]['l%d'%k] for k in range(6))]))
import math
print('位置の最大差',max(math.dist((A[f]['x'],A[f]['y'],A[f]['z']),(B[f]['x'],B[f]['y'],B[f]['z'])) for f in F))
last=None;st=None
def grp(n):
    r=[];
    for f in sorted(n):
        c=n[f][0]
        if r and r[-1][2]==c and r[-1][1]==f-1:r[-1][1]=f
        else:r.append([f,f,c])
    return r
print('1Fの消費(転がり開始=298)',[(a-297,b-297,c) for a,b,c in grp(nb)][:70])
print('葉の動き始め',{k:next((f-297 for f in sorted(B) if B[f]['l%d'%k]!=0),None) for k in range(6)});
for f in (510,525,535,543,550):
    if f in B:print(f-297,[round(B[f]['l%d'%k],3) for k in range(6)])
print('=====ずれ')
# A,B を同じ列の上の位置(累計)に直す: Aの最初の状態から数える
def cum(q,start):
    pos={};x=start;n=0;st={tuple(int(q[f]['r%d'%k]) for k in range(4)):f for f in q}
    order=sorted(q);i=0
    tgt=[tuple(int(q[f]['r%d'%k]) for k in range(4)) for f in order]
    for f,t in zip(order,tgt):
        c=0
        while x!=t and c<200000:x=nx(x);n+=1;c+=1
        pos[f]=n if x==t else None
        if x!=t:break
    return pos
f0=next(f for f in F if all(A[f]['r%d'%k]==B[f]['r%d'%k] for k in range(4)));s0=tuple(int(A[f0]['r%d'%k]) for k in range(4))
ca=cum({f:A[f] for f in F if f>=f0},s0);cb=cum({f:B[f] for f in F if f>=f0},s0);prev=0;o=[]
for f in sorted(ca):
    if ca.get(f) is None or cb.get(f) is None:
        print('数えられないF',f-297,ca.get(f),cb.get(f));break
    d=cb[f]-ca[f]
    if d!=prev:o.append((f-297,d));prev=d
print('累計の差(B-A)が変わったF',o[:60])

print('F150前後の累計',[(f-297,ca.get(f),cb.get(f)) for f in sorted(ca) if 145<=f-297<=160])
E=[f for f in sorted(ca) if ca.get(f) is not None and cb.get(f) is not None];print('最後に数えたF',E[-1]-297,ca[E[-1]],cb[E[-1]],'一致したF',sum(ca[f]==cb[f] for f in E),'/',len(E))
