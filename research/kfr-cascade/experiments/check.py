import json,sys,math
for n in sys.argv[1:]:
 a=json.load(open(n+'.json'))
 x=next(x for x in a if x['qtf']==519)
 print(n,*(round(x['qt'+k],4) for k in 'xyz'),round(math.degrees(math.atan2(x['qtu'],x['qtw']))%360,2))
