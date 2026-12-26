# capseq.py 名前... : 帽子を投げたF(SpinCapの開始)、手を離れたF、戻ったFを並べる
import json,os,sys,struct,math
for n in sys.argv[1:]:
    Q=[{}];last=0
    for l in open('tt_%s.jsonl'%n):
        v=json.loads(l)['values'];t=v.get('tf') or 0
        if t and t<last-5:Q.append({})
        if t and v.get('vx') is not None:Q[-1][t-297]=v
        if t:last=t
    q=[x for x in Q if len(x)>200][-1];p='';out=[];away=False
    for f in sorted(q):
        if f<430 or f>835:continue
        v=q[f];s=struct.pack('<Q',int(v['st'])).split(b'\0')[0].decode('latin1')[:7]
        if v.get('cx') is None:continue
        d=math.dist((v['x'],v['y'],v['z']),(v['cx'],v['cy'],v['cz']))
        if s=='SpinCap' and p!='SpinCap':out.append('投げ%d'%f)
        if not away and d>60:out.append('離れる%d'%f);away=True
        if away and d<35:out.append('戻る%d'%f);away=False
        p=s
    print(n,' '.join(out))
