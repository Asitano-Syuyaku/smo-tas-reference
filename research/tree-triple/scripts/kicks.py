import csv,os,sys
R=[r for r in csv.DictReader(open('data/%s.csv'%sys.argv[1])) if int(r['f'])>=845];p=None
W=0
for r in R:
    z,y=float(r['z']),float(r['y']);w=z>=3994.9 or (0<z<=3805.1)
    if w and not W:c=(int(r['f']),y)
    if W and not w:print('着壁%d y%.1f  → 離れた最初のF %d (y%.1f, 直前y%.1f) 壁に%dF'%(*c,int(r['f']),y,float(p['y']),int(r['f'])-c[0]))
    W=w;p=r
