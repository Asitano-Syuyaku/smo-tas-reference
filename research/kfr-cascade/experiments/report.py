import json,math,csv,sys
with open('cascade.csv','w') as out:
 w=csv.writer(out,lineterminator='\n')
 w.writerow('B_frames,frame,state_fragment,X,Y,Z,vX,vY,vZ,horizontal_speed,facing'.split(','))
 for b,fn in [(7,'seven65-121'),(8,'base8'),('8-QT',sys.argv[1])]:
  for x in json.load(open(fn+'.json')):
   if 473<=x['qtf']<=480 or 509<=x['qtf']<=524:
    w.writerow([b,x['qtf'],int(x['qts']).to_bytes(8,'little').rstrip(b'\0').decode(),*[round(x['qt'+k],5) for k in 'xyzuvw'],round(math.hypot(x['qtu'],x['qtw']),5),round(x['qta'],5)])
