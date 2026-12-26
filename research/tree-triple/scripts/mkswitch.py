# mkswitch.py HipDropSwitch.szs : lost_tree.kcl にスイッチ(HipDropSwitchTimer -4450,3150,3900)の当たり判定を足した lost_tree_sw.kcl を作る。押す前専用
import sys,os,struct
S=os.path.abspath(os.path.join(os.path.dirname(__file__), '../../..')) + os.sep;sys.path[:0]=[S+'research/kfr-cascade/simulator/src',S+'tools/romfs'];sys.dont_write_bytecode=True
import geometry_export as g;from szs import Byml,yaz0,sarc
A=sarc(yaz0(open(sys.argv[1],'rb').read()));T=(-4450.,3150.,3900.);out=[];base=910000
for n in('HipDropSwitch','HipDropSwitch_Body'):
    k=[a for a in(n+'Attribute.byml','HipDropSwitchAttribute.byml') if a in A][0];at=Byml(A[k]).load();data,d,c=g.unpack_records(A[n+'.kcl'],max(len(at),64));ys=[];xs=[];tops=set()
    for r in g.RECORD.iter_unpack(data):
        q=tuple(a+b for a,b in zip(r[0:3],T));ys.append(q[1]);xs.append(abs(r[0]))
        if r[4]>.9:tops.add(round(q[1],1))
        out.append(g.RECORD.pack(*q,*r[3:15],r[15],base+len(out),0))
    print(n,'三角形',len(data)//g.RECORD.size,'高さ',round(min(ys),1),round(max(ys),1),'横の広がり',round(max(xs),1),'上向きの面の高さ',sorted(tops)[:8])
b=bytearray(open('lost_tree.kcl','rb').read());i,num=struct.unpack_from('<2I',b,12);end=12+8+48+num*72;struct.pack_into('<I',b,16,num+len(out));b[end:end]=b''.join(out);open('lost_tree_sw.kcl','wb').write(b)
