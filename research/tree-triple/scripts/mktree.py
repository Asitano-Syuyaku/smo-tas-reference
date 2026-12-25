# 木の上の3段の入力を1つずつ変えた台本。mktree.py 名前
import sys,mkdata as M
B=dict(fj=249,fa=107,sj=257,sa=227,turn=267,ta=120,tj=275,ja=155)
def trial(**k):
    c=dict(B,**k);o=M.head();pre=[];n=0                       # head は 275F まで。249F以降を置き換える
    base=297+0
    # 1行1Fに直してあるので、後ろから 27行(249〜275F)を落とす
    i=len(o)
    while n<27:i-=1;n+=int(o[i].split('\t')[0])
    assert n==27,n
    o=o[:i]
    for f in range(249,316):
        if f<c['fj']:s='y\tls(178.0025778)'
        elif f<c['sj']:s=('b\t' if f==c['fj'] else '')+'y\tls(%g)'%c['fa']
        elif f<c['turn']:s=('b\t' if f==c['sj'] else '')+'y\tls(%g)'%c['sa']
        elif f<c['tj']:s='y\tls(%g)'%c['ta']
        elif f<c['tj']+15:s='b\tls(%g)'%c['ja']
        else:s='ls(%g)'%c['ja']
        o.append('1\t'+s)
    return ' '.join('%s=%s'%x for x in k.items()) or 'base',o
S={'t1':[{}]+[{'fj':x} for x in(247,248,250,251)]+[{'sj':x} for x in(254,255,256,258,259,260)]+[{'tj':x} for x in(271,272,273,274,276,277,278)]+[{'turn':x} for x in(262,264,266,268,270)],
   't2':[{'fa':x} for x in(77,92,122,137,167)]+[{'sa':x} for x in(180,197,212,242,257)]+[{'ta':x} for x in(90,105,135,155,180)]+[{'ja':x} for x in(125,140,170)]+[{'fj':250,'sj':258},{'fj':248,'sj':256},{'fj':248,'sj':255},{'sj':256,'tj':274},{'sj':258,'tj':276},{'sj':259,'tj':277}]}
if __name__=="__main__":
  for n in sys.argv[1:]:M.batch(n,[trial(**k) for k in S[n]])
