import statistics as S
R=[]
for l in open('jfout.txt'):
    a,b,c,d=[x.split() for x in l.split('|')];R.append((int(a[0]),a[1],[float(x) for x in b],[float(x) for x in c],[float(x) for x in d]))
def q(L):
    L=sorted(L);return '件数%5d 最速%d 上位1%%=%d 上位10%%=%d 中央%d'%(len(L),L[0],L[len(L)//100],L[len(L)//10],L[len(L)//2]) if L else 'なし'
g=lambda c:c[5]-c[3]        # Run1F目の3次元の速さ − 直前の水平の速さ
up=lambda c:c[1]>0
print('1回目(FJ→葉→SJ) 速さの増え方: 最小%.1f 中央%.1f 最大%.1f / 増え1以上'%(min(g(r[2]) for r in R),S.median(g(r[2]) for r in R),max(g(r[2]) for r in R)),sum(g(r[2])>1 for r in R),'/',len(R))
for n,f in(('増え1以上(JF)',lambda r:g(r[2])>1),('それ以外',lambda r:g(r[2])<=1)):print('  ',n,q([r[0] for r in R if f(r)]))
O=[r for r in R if r[3][0]!=r[2][0]]  # SJの後に別の葉へ着地してTJしたもの
print('SJの後、別の着地をはさまず続けて踏み切ったもの',len(R)-len(O))
print('2回目(SJ→葉→TJ)');
for n,f in(('上昇中に接触・速さ増(JF)',lambda c:up(c) and g(c)>.3),('上昇中だが増えない',lambda c:up(c) and g(c)<=.3),('下降中の普通の着地',lambda c:not up(c))):
    L=[r for r in O if f(r[3])];print('  ',n,q([r[0] for r in L]),'| TJ初速の中央%.2f 最大%.2f 直前のRun水平%.2f'%(S.median(r[4][2] for r in L),max(r[4][2] for r in L),S.median(r[3][4] for r in L)) if L else '')
h=[r[4] for r in R];print('踏切の初速の最大 FJ%.2f SJ%.2f TJ%.2f'%tuple(max(x[k] for x in h) for k in range(3)))
T=[r for r in R if r[0]<=386];print('386F以下',[(r[0],r[1],'1回目+%.1f'%g(r[2]),'2回目 縦%.1f 増%.2f'%(r[3][1],g(r[3])),'TJ%.2f'%r[4][2]) for r in T[:8]])
