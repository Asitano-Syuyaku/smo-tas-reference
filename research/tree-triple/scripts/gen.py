# tree triple の試験スクリプトを作る。向きは世界の角度(0=+Z,90=+X)。スティックは 向き-90
import sys,json
SH='ar(0;3;0)\tgr(0;0;0;-3;0;0)'
def ls(d):return 'ls(%g)'%((d-90)%360)
def make(path,roll,tail,wait=260,crouch=25):
    o=['$independent_gyro = true','2','1\t+','4','1\tlsx(0; 32767)','4','1\ta','%d'%wait,'/absStick on']
    f=0;ang=lambda f:[d for s,d in roll['dir'] if f>=s][-1]
    ev={0:'y'};t=0
    for g in roll['gap']:t+=g+1;ev[t]='S'
    n=roll['len'];o+=['1\tzl\t'+ls(ang(0))]*crouch
    for f in range(n):
        e=ev.get(f);o.append('1\tzl\t'+(SH+'\t' if e=='S' else 'y\t' if e=='y' else '')+ls(ang(f)))
    if 'rc' in roll:o+=['1\tzl\tal(3;3;0)\tgl(0;0;0;-3;-3;0)']
    o+=tail;open(path,'w').write('\n'.join(o)+'\n')
if __name__=='__main__':
    c=json.load(open(sys.argv[1]));make(sys.argv[2],c['roll'],[('%d\t%s%s'%(n,(b+'\t') if b else '',ls(d) if d is not None else '')) for n,b,d in c['tail']],c.get('wait',260))
