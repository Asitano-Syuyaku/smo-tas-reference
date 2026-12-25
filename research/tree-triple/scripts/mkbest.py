# post.py の候補を入力にする。ST は S-2..S-9 に motion を先に入れ、Yを1F離すFで Cappy を戻す
import sys,mkdata as M
# 実測: Yを離すF → STが始まるF
REL={323:275,322:274,316:270,311:266,305:262,302:260,290:252}
def rel(S):
    a=max(s for s in REL if s<=S);b=min((s for s in REL if s>=S),default=a)
    return REL[a] if a==b else int(REL[a]+(S-a)*(REL[b]-REL[a])/(b-a))   # 早めに戻す側へ切り捨て
def best(n,h,cb,k,face,off=None,tail=40,throw='ur',pre=2):
    S=276+n;off=off or rel(S);o=M.head();t=M.tj(n,478,6643,face);a='ls(%.4f)'%((face-90)%360)
    r=[];f=-296-1;c0=0
    for l in o:
        c=l.split('\t')
        if c[0].isdigit():
            c0+=int(c[0])
            if c0-297==off:c=[x for x in c if x!='y']
        r.append('\t'.join(c))
    # F: 入力F と記録F は同じ。SpinCapの最初のF S の入力行に motion が要るのは S-pre 以前
    for f in range(276,S+cb+k+4+tail):
        i=f-276;b=[]
        if f==S-pre:b.append(M.THROW[throw])
        elif f<290:b.append('b')
        if f>S-pre and f<S+cb and f!=S+h-H0:b.append('y')
        if f in(S+h-H0,S+h-H0+1,S+cb+k-H0,S+cb+k-H0+1):b.append('zl')
        if f==S+cb+k-H0+1:b.append('y')
        r.append('1\t'+''.join(x+'\t' for x in b)+('ls(%s)'%t[i] if i<n else a))
    return 'n=%d h=%d k=%d off=%d pre=%d'%(n,h,k,off,pre),r
H0=0                                                     # GP入力F → HipDrop のF の差
if __name__=='__main__':
    B=lambda *a,**k:(lambda x:(x[0]+' '+k.get('throw','ur'),x[1]))(best(*a,**k))
    M.batch('c2',[B(45,10,38,14,226.59,throw='y',pre=1),B(44,8,37,17,226.61,throw='y',pre=1)]
      +[B(45,h,60,1,226.59,throw=t,pre=1) for t in('ur','ul') for h in(9,12,16,20)])
