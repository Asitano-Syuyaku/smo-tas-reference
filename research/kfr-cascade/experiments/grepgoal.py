import sys,json,math
for x in json.load(open(sys.argv[1]+'.json')):
 f=x['qtf']
 if int(sys.argv[2])<=f<=int(sys.argv[3]):
  print(f,*[round(x['qt'+k],1) for k in 'xyzv'],round(math.degrees(math.atan2(x['qtu'],x['qtw']))%360,1),round(math.hypot(x['qtu'],x['qtw']),2))
