# 風のseedを変えた確認用の台本。中身は同じで、s2・s3 の名前だけ分ける(seed はゲーム側の設定を変えて流す)
import mkdata as M, mktree as T
M.FAST=(1,150,4)                                         # 風の開始(154F〜)は等速で記録する
def old(n,last):
    o=[];t=0
    for l in open(M.H+'/'+n+'.tsv').read().splitlines():
        c=l.split('\t')
        if not c[0].isdigit():o.append(l);continue
        k=int(c[0])
        for i in range(k if k<100 else 1):
            m=1 if k<100 else k
            if t+m-297>last:return n,o
            o.append('\t'.join([str(m)]+c[1:]));t+=m
    return n,o
tr=[T.trial(**k) for k in({},{'fj':250},{'sj':256},{'sj':258},{'tj':274})]+[old('tt_x',330),old('tt_cross',330)]
for n in('s2','s3'):M.batch(n,tr)
