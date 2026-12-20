import sys
key=sys.argv[1]
d,rc,dj,tj,ang=map(float,sys.argv[2:7])
rc,dj,tj=map(int,(rc,dj,tj))
s=open('good8.tsv').read().split('/absStick on')[0].replace('/speed 1\n','')
s+='/absStick on\n'
def add(n,x):
 global s
 if n:s+=str(n)+'\t'+x.replace(' ','\t')+'\n'
add(rc-412,f'zl ls({114+d})')
add(1,'zl m-uu')
add(1,f'b zl ls({134.7+d})')
add(1,f'zl ls({ang})')
add(2,f'ls({134.7+d})')
add(1,f'b ls({134.7+d})')
add(8,f'ls({134.7+d})')
add(dj-rc-20,f'ls({133.32+d})')
add(1,f'ls({154.86+d})')
add(1,f'ls(0.11;{19.94+d})')
add(1,f'ls({176.06+d})')
add(3,f'ls({170.96+d})')
add(1,f'b ls({170.96+d})')
add(tj-dj-1,f'ls({226.84+d})')
add(1,f'b ls({226.84+d})')
add(7,'b ls(140)')
add(38,'ls(110)')
s+='/speed 1\n'
open('probe.tsv','w').write(s)
sys.argv=sys.argv[:2]
exec(open('early.py').read().replace('good8.tsv','probe.tsv').replace('f>=468','f>=465').replace('477,478,479,518,519,520,521,522,523','dj,dj+3,dj+4,dj+5,tj,tj+1,519'))
