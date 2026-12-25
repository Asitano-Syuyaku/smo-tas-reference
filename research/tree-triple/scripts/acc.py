import csv,os,sys,math
M={}
for l in open(sys.argv[2]):
    if l.startswith('R '):
        x=l.split();M[int(x[1])]=[float(a) for a in x[2:5]]+[float(x[7][2:]) if x[7].startswith('向き') else 0]
R={int(r['f']):r for r in csv.DictReader(open('data/%s.csv'%sys.argv[1]))}
for f in map(int,sys.argv[3].split(',')):
    if f in M and f in R:
        r=[float(R[f][k]) for k in 'xyz'];print(f,R[f]['state'],'横の差 %.1f 高さの差 %+.1f'%(math.hypot(M[f][0]-r[0],M[f][2]-r[2]),M[f][1]-r[1]))
