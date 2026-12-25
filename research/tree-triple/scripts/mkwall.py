# mkwall.py : lost_tree.kcl に、スイッチで出る壁(ClashWorldHomeTimer000FixParts000, -3600/3150/3900, yaw -90)を焼き込んだ lost_tree_wall.kcl を作る。スイッチを押した後専用
import sys,os,struct,math
S=os.path.abspath(os.path.join(os.path.dirname(__file__), '../../..')) + os.sep;sys.path[:0]=[S+'research/kfr-cascade/simulator/src',S+'tools/romfs'];sys.dont_write_bytecode=True
import geometry_export as g;from szs import Byml,yaz0,sarc
A=sarc(yaz0(open(sys.argv[1],'rb').read()));N='ClashWorldHomeTimer000FixParts000'
at=Byml(A[N+'Attribute.byml']).load();data,d,c=g.unpack_records(A[N+'.kcl'],len(at));print('三角形',len(data)//g.RECORD.size,at)
T=(-3600.,3150.,3900.);y=math.radians(-90);C,s=round(math.cos(y)),round(math.sin(y))
R=lambda v:(C*v[0]+s*v[2],v[1],-s*v[0]+C*v[2])
out=[];P=[];base=900000
for r in g.RECORD.iter_unpack(data):
    p,n,e1,e2,e3=r[0:3],r[3:6],r[6:9],r[9:12],r[12:15];q=tuple(a+b for a,b in zip(R(p),T));P.append((q,R(n)))
    out.append(g.RECORD.pack(*q,*R(n),*R(e1),*R(e2),*R(e3),r[15],base+r[16],r[17]))
for q,n in P:print('頂点(%.0f,%.0f,%.0f) 法線(%.2f,%.2f,%.2f)'%(*q,*n))
b=bytearray(open('lost_tree.kcl','rb').read());i,num=struct.unpack_from('<2I',b,12);assert i==0
end=12+8+48+num*72;struct.pack_into('<I',b,16,num+len(out));b[end:end]=b''.join(out);open('lost_tree_wall.kcl','wb').write(b)
