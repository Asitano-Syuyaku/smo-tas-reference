from pathlib import Path
import csv,math,json
names='base8 sj1 r9 r94 r95 r96 r84 r85 r83 l10 l11 l12 l65 l7 l75 lf65 lf75 lf9 l103 l113 l123 lw1 lw2 lw3 mid1 mid2 mid3 mid4 mid5 mid6'.split()
with open('left-rock.csv','w',newline='') as out:
 w=csv.writer(out)
 w.writerow('trial,roll_ab,rc_frame,rc_ab,sj_frame,tj_input_frame,frame,state_fragment,x,y,z,vx,vy,vz,horizontal_speed,dist_xz_to_mark'.split(','))
 for n in names:
  rows=Path(n+'.tsv').read_text().split('/absStick on\n')[1].splitlines()
  f=412; presses=[]
  for row in rows:
   if row.startswith('/'):continue
   tokens=row.split()
   if 'b' in tokens:presses.append(f)
   f+=int(tokens[0])
  rc=412+int(rows[0].split()[0])
  for x in json.load(open(n+'.json')):
   if 469<=x['qtf']<=485:
    w.writerow([n,rows[0].split()[-1],rc,rows[3].split()[-1],*presses[2:4],x['qtf'],int(x['qts']).to_bytes(8,'little').rstrip(b'\0').decode(),*[round(x['qt'+k],4) for k in 'xyzuvw'],round(math.hypot(x['qtu'],x['qtw']),4),round(math.hypot(x['qtx']-10173.074,x['qtz']-2509.394),3)])
