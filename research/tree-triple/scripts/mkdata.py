# tree triple の試験入力を作って yuzu の SD へ置く。F はログと同じ数え方(tf-297)。
# TJの空中(276F〜)は TreeTJ.java、以降は CT → GP → Dive → CB →(CT)→ GP → Dive。
import sys,os,subprocess
sys.dont_write_bytecode=True
H=os.path.dirname(os.path.abspath(__file__))+'/..';OUT='data'
m=lambda ax,gx,gy:'al(%g;3;0)\tgl(0;0;0;%g;%g;0)'%(ax,gx,gy)
THROW={'y':'y','ur':m(3,-3,-3),'ul':m(-3,-3,3),'dr':m(3,3,-3),'dl':m(-3,3,3)}
def head():
    o=[]
    for l in open(H+'/tt_tj_vc.tsv').read().splitlines():
        c=l.split('\t')
        o+=['1\t'+'\t'.join(c[1:])]*int(c[0]) if c[0].isdigit() and int(c[0])<20 and len(c)>1 else [l]
    i=max(k for k,l in enumerate(o) if 'ls(155.0000000)' in l);return o[:i]       # 275F まで
_v={}
def tj(n,lx,lz,face):
    k=(n,lx,lz,face)
    if k not in _v:
        jar=os.environ['VC_JAR'];j='java'
        r=subprocess.run([j,'-Djava.awt.headless=true','-cp',os.environ['VC_CLASSES']+os.pathsep+jar,'com.vectorcalculator.TreeTJ',*map(str,k)],capture_output=True,text=True,check=True)
        _v[k]=[l.split(',')[1] for l in r.stdout.splitlines()[1:]]
    return _v[k]
def make(name,n=45,land=(478,6643),face=226.5,throw='ur',gp1=16,cb=46,gp2=18,st=None,st_gp=9,tail=70):
    """gp1: CT入力→GP入力 / cb: CT入力→CB のF / gp2: CB→GP入力(st があればSTの入力まで) / st: CB後の投げ / st_gp: ST入力→GP入力"""
    a='ls(%.4f)'%((face-90)%360);o=head();t=tj(n,*land,face)
    for i,s in enumerate(t):o.append('1\t%sls(%s)'%('b\t' if i<14 else '',s))
    def add(k,s=''):
        if k>0:o.append('%d\t%s%s'%(k,(s+'\t') if s else '',a))
    add(1,THROW[throw]);add(gp1-1,'y');add(1,'zl');add(1,'zl\ty');add(cb-gp1-2,'y');add(gp2)
    if st:add(1,THROW[st]);add(st_gp-1,'y')
    add(1,'zl');add(1,'zl\ty');add(tail)
    if not name:return o
    p='%s/%s.tsv'%(OUT,name);open(p,'w').write('\n'.join(o)+'\n')
    import tas
    r=tas.tas_build(p);tas.tas_deploy(r['output'],name='tt_'+name+'.stas',overwrite=True);print(name,r['total_frames'],'CT入力F',276+n)
def count(o):return sum(int(l.split('\t')[0]) for l in o if l.split('\t')[0].isdigit())
FAST=(1,225,4)                                          # このFの間だけ倍速(記録は飛ぶ)。None で等速
def fast(o):
    if not FAST:return o
    r=[];t=0
    for l in o:
        f=t+1-297
        if f==FAST[0]:r.append('/speed %d'%FAST[2])
        if f==FAST[1]:r.append('/speed 1')
        r.append(l);t+=int(l.split('\t')[0]) if l.split('\t')[0].isdigit() else 0
    assert sum(x.startswith('/speed') for x in r)==2;return r
def batch(name,trials):
    """trials: [(見出し, 行のリスト)] を1本につなぐ。各試験は + → Retry から始まる。境目を name.idx に書く"""
    out=['$independent_gyro = true'];off=0;ix=[]
    for label,o in trials:
        o=[l for l in o if not l.startswith('$')];ix.append('%d\t%s'%(off,label))
        out+=['/speed 1','/absStick off']+fast(o);off+=count(o)
    out.append('/speed 1')
    p='%s/%s.tsv'%(OUT,name);open(p,'w').write('\n'.join(out)+'\n');open(OUT+'/'+name+'.idx','w').write('\n'.join(ix)+'\n')
    import tas
    r=tas.tas_build(p);tas.tas_deploy(r['output'],name='tt_'+name+'.stas',overwrite=True);print(name,len(trials),'本',r['total_frames'],'F',off)
if __name__=='__main__':
    T=[]
    def t(**k):T.append((' '.join('%s=%s'%x for x in k.items()),make('',**k)))
    t(gp1=20,throw='ul')                                    # 単独の再生と一致するかの確認
    for g in (4,6,8,12,14,18,22,24):t(gp1=g,cb=60,gp2=1)    # CBのFと高さ(2回目のDiveはしない)
    batch('b1',T)
