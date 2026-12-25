# 境目の判定(248〜250F)の答え合わせ用。基準の入力を2回。seedはゲーム側で変えて流す
import mkdata as M, mktree as T
M.FAST=(1,150,4)
for n in('p4','p5','p6'):M.batch(n,[T.trial(),T.trial()])
