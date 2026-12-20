import sys,math,csv; sys.path.insert(0,'.'); import decode as dec
def results(p,frames):
    _,r=dec.load(p); arrows={}; out=[]; cur=None; sweep=0; col=0
    for x in r:
        if x['f'] not in frames: continue
        k=x['k']
        if k=='ColIn': col+=1; sweep=0
        if k=='FcpIn': sweep+=1
        if k=='ArrowOut': arrows[x['obj']]=(x['raw'][96:104].split(b'\0')[0].decode(),x['F'][2:5],x['F'][5:8])
        if k=='CbIn': cur=x
        if k=='CbOut' and cur:
            U=x['U'];F=x['F']; sp=U[3]|(U[4]<<32)
            if U[5]:
                leg,s,e=arrows.get(sp,('?',None,None)); d=F[17]
                if s:
                    L=math.dist(s,e); hp=[e[i]-(e[i]-s[i])*(d/L) for i in range(3)]
                else: hp=[None]*3
                out.append(dict(watch_frame=x['f'],collide=col,sweep=sweep,leg=leg,kind='regular' if U[5]==1 else 'support',
                    face_triIndex=cur['U'][4],depth=d,hit_x=F[18],hit_x_from_arrow=hp[0],hit_y_from_arrow=hp[1],hit_z_from_arrow=hp[2],
                    kcl_header=hex(cur['U'][5]|(cur['U'][6]<<32))))
    return out
if __name__=='__main__':
    res=results(sys.argv[1],set(range(int(sys.argv[2]),int(sys.argv[3])+1)))
    if len(sys.argv)>4:
        w=csv.DictWriter(open(sys.argv[4],'w',newline=''),fieldnames=list(res[0])); w.writeheader()
        for h in res: w.writerow({k:('%.9g'%v if isinstance(v,float) else v) for k,v in h.items()})
    for h in res: print(h['watch_frame'],h['collide'],h['sweep'],h['leg'],h['kind'],h['face_triIndex'],'%.5f'%h['depth'],'x=%.3f'%h['hit_x'],'arrow=(%.3f,%.3f,%.3f)'%(h['hit_x_from_arrow'],h['hit_y_from_arrow'],h['hit_z_from_arrow']),h['kcl_header'])
