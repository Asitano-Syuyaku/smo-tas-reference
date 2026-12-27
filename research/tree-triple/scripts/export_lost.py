import sys,os,struct,math,json
from pathlib import Path
root = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(root / "research/kfr-cascade/simulator/src"), str(root / "tools/romfs")]
sys.dont_write_bytecode = True
import geometry_export as g;from szs import Byml,yaz0,sarc
R=sys.argv[1];arc=lambda d,n:sarc(yaz0(open(f'{R}/{d}/{n}.szs','rb').read()))
sc=Byml(arc('StageData','ClashWorldHomeStageMap')['ClashWorldHomeStageMap.byml']).load()[5]
m=arc('ObjectData','ClashWorldHomeGround000');at=Byml(m['ClashWorldHomeGround000Attribute.byml']).load();data,d,c=g.unpack_records(m['ClashWorldHomeGround000.kcl'],len(at))
gr=[o for o in sc['ObjectList'] if o.get('UnitConfigName')=='ClashWorldHomeGround000'];print(len(gr),[(o['Translate'],o['Rotate'],o['Scale']) for o in gr],len(data)//g.RECORD.size,'三角形',len(at),'属性')
o=gr[0];t=[o['Translate'][k] for k in 'XYZ'];y=math.radians(o['Rotate']['Y'])
open(sys.argv[2],'wb').write(b'KFRKCL1\0'+struct.pack('<I',1)+g.OBJHDR.pack(0,len(data)//g.RECORD.size,*t,math.cos(y),math.sin(y))+data)
Path(sys.argv[2]).with_name("attr.json").write_text(json.dumps(at, ensure_ascii=False), encoding="utf-8")
