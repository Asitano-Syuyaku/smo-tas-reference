import os
import json,math,subprocess,pathlib
P=pathlib.Path
for fn,f in [('e4',477),('e2',478),('base8',479)]:
 x=next(x for x in json.load(open(fn+'.json')) if x['qtf']==f)
 a=math.degrees(math.atan2(x['qtw'],x['qtu']))%360
 for side in ['true','false']:
  k=fn+side
  xml=P('vc7.xml').read_text().replace('>7<','>8<').replace('>34<','>42<').replace('>212.77<',f'>{a}<').replace('<rightVector>false','<rightVector>'+side)
  for old,t in zip(['10211.24','527.01','2351.58'],'xyz'):xml=xml.replace(old,str(x['qt'+t]))
  P(k+'.xml').write_text(xml)
  subprocess.run(['java','-Djava.awt.headless=true','-cp',os.environ['KFR_VC_JAR'],'com.vectorcalculator.Cli']+[k+'.xml',k+'.tsv'],check=True,stdout=subprocess.DEVNULL)
  rows=P(k+'.tsv.frames').read_text().splitlines()
  print(k,P(k+'.tsv').read_text().splitlines()[1],rows[518-f])
