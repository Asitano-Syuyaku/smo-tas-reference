import json,os,sys,struct,math
def load(n):
    Q=[{}];last=0
    for l in open('tt_%s.jsonl'%n):
        v=json.loads(l)['values'];t=v.get('tf') or 0
        if t and t<last-5:Q.append({})
        if t and v.get('vx') is not None:Q[-1][t-297]=v
        if t:last=t
    return [x for x in Q if len(x)>200][-1]
a,b=load(sys.argv[1]),load(sys.argv[2]);s=int(sys.argv[3])
for f in range(int(sys.argv[4]),int(sys.argv[5])):
    o=[]
    for q,g in((a,f),(b,f+s)):
        v=q.get(g)
        if not v:o.append('%d -'%g);continue
        st=struct.pack('<Q',int(v['st'])).split(b'\0')[0].decode('latin1')[:7];o.append('%d %s 帽(%.0f %.0f %.0f) 距離%.0f'%(g,st,v['cx'],v['cy'],v['cz'],math.dist((v['x'],v['y'],v['z']),(v['cx'],v['cy'],v['cz']))))
    print(' || '.join(o))
