import json,sys
for n in sys.argv[1:]:
 a=json.load(open(n+'.json'))
 print(n)
 for x in a:
  if x['qtf'] in [470,473,477,478,479,480]: print(x['qtf'],*[round(x['qt'+k],2) for k in 'xyzva'],int(x['qts']).to_bytes(8,'little'))
