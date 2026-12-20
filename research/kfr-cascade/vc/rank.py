import json,math,csv
for name,f in [('e4',477),('e2',478),('base8',479)]:
 x=next(x for x in json.load(open('../'+name+'.json')) if x['qtf']==f)
 a=math.atan2(x['qtw'],x['qtu'])
 n=518-f
 rows=[]
 for r in csv.reader(open(f'grid{n}.csv')):
  _,i,j,k,h,d,v=map(float,r)
  X=x['qtx']+h*math.cos(a)-d*math.sin(a)
  Z=x['qtz']+h*math.sin(a)+d*math.cos(a)
  rows.append((X,Z,(-math.degrees(a)-i)%360,(-math.degrees(a)-j)%360,k,v))
 for z in [1790,1830,1870,1910]:
  print(name,z,*[round(t,2) for t in min(rows,key=lambda p:abs(p[1]-z))])
