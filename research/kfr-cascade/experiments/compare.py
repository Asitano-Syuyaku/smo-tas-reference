import sys,json,math
for n in sys.argv[1:]:
 a={x['qtf']:x for x in json.load(open(n+'.json'))}
 print(n, *[f"{math.degrees(math.atan2(a[f]['qtu'],a[f]['qtw']))%360:.2f}/{math.hypot(a[f]['qtu'],a[f]['qtw']):.2f}" for f in (442,447,473,476,478)],*[round(a[473]['qt'+k],1) for k in 'xz'])
