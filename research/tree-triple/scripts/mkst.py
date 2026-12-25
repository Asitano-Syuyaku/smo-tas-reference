# 上投げRCのCappyを戻すF(Yを1Fだけ離すF)と、2投目(ST)が出る最速Fの試験。b3 = 戻すF、b4 = CT→GPの残りのF
import mkdata as M
def st(g):
    o=M.make('',cb=60,gp2=1);r=[];f=-10**9
    # 展開済みの行の先頭から F を数える(296行目が 0F)
    t=0
    for l in o:
        c=l.split('\t')
        if not c[0].isdigit():r.append(l);continue
        n=int(c[0]);f=t+1-297;t+=n
        if f>=321:break
        c=c[1:]
        if g and f==g:c=[x for x in c if x!='y']
        if f>=286 and (f-286)%5==0:c=[M.THROW['ur']]+[x for x in c if x!='b']
        r.append('%d\t%s'%(n,'\t'.join(c)))
    for f in range(321,391):r.append('1\t'+(M.THROW['ur']+'\t' if (f-286)%5==0 else '')+'ls(136.5)')
    return 'y_off=%s'%g,r
M.batch('b3x',[st(g) for g in (None,274,270,266,262,260,252,247,240,230,215,200,185)])
M.batch('b4',[('gp1=%d'%g,M.make('',gp1=g,cb=60,gp2=1)) for g in (11,13,15,17,19,21,23)])
