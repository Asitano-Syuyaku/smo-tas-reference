import json,math,sys
for name in sys.argv[1:]:
 a={x['qtf']:x for x in json.load(open(name+'.json')) if 473<=x['qtf']<=483}
 b=min(a.values(),key=lambda x:math.hypot(x['qtx']-10173.07,x['qtz']-2509.39))
 print(name,b['qtf'],round(math.hypot(b['qtx']-10173.07,b['qtz']-2509.39),1),round(b['qty'],2),round(max(math.hypot(x['qtu'],x['qtw']) for x in a.values()),2),[x['qtf'] for x in a.values() if x['qtv']==25])
