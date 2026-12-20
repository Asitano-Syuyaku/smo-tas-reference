import sys
key=sys.argv[1]
a,b,c,rc,ang,delay,hold,dt=map(float,sys.argv[2:10])
rc,delay,hold,dt=map(int,(rc,delay,hold,dt))
s=open("v19.tsv").read().rsplit("15\tzl",1)[0]
boost=[561,576,593]
for i in range(523,rc):
 t=a if i<553 else b if i<587 else c
 s+='1\tzl\t'+('ar(0;3;0)\tgr(0;0;0;-3;0;0)\t' if i in boost else '')+f'ls({t})\n'
s+=f'1\tzl\tal(3;3;0)\tgl(0;0;0;-3;-3;0)\n1\tb\tls({ang})\n1\tls({ang-90})\n{delay-3}\tls({ang})\n1\tb\tls({ang})\n25\tls({ang})\n{hold}\tb\tls({ang})\n{dt-hold}\tls({ang})\n15\tb\tls(130)\n'
open('candidate.tsv','w').write(s)
sys.argv=sys.argv[:2]
exec(open('early.py').read().replace("good8.tsv","candidate.tsv").replace('f>=468','f>=535').replace('f in (477,478,479,518,519,520,521,522,523)','f in (630,640,660,670,680,686,687,688,689,690,691,692,693,694) or x["qtv"]>10 and prevv<0'))
