# 1回の collide ごとの要求移動・姿勢・掃引・押し戻し・接地フラグを CSV に出す
import sys,csv; sys.path.insert(0,'.'); import decode as dec
p,lo,hi,out=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]
_,r=dec.load(p); g=lambda v:'%.9g'%v
M=lambda pre:[f'{pre}_m{i}{j}' for i in range(3) for j in range(4)]
rows=[]; cur=None
for x in r:
    if not lo<=x['f']<=hi: continue
    k,F,U=x['k'],x['F'],x['U']
    if k=='UcIn': uc=F
    if k=='ColIn':
        cur=dict(watch_frame=x['f'],collider=hex(x['obj']),req_x=g(F[0]),req_y=g(F[1]),req_z=g(F[2]),start_x=g(F[3]),start_y=g(F[4]),start_z=g(F[5]),
                 shape_radius=g(F[18]),shape_scale=g(F[19]),fast_recovery_flags=hex(U[20]))
        cur.update({c:g(v) for c,v in zip(M('prev_pose'),F[6:18])}); sweeps=[]
    elif k=='FcpOut' and cur is not None:
        sweeps.append(dict(hit=U[0],step=F[1],curr=F[2],prev=F[3],pose=F[4:16]))
    elif k=='CrvaOut' and cur is not None:
        cur['push_static_min']=' '.join(g(v) for v in F[13:16]); cur['push_static_max']=' '.join(g(v) for v in F[16:19])
        cur['push_moving_min']=' '.join(g(v) for v in F[19:22]); cur['push_moving_max']=' '.join(g(v) for v in F[22:25])
    elif k=='ColOut' and cur is not None:
        cur.update(ret_x=g(F[0]),ret_y=g(F[1]),ret_z=g(F[2]),end_x=g(F[3]),end_y=g(F[4]),end_z=g(F[5]),ground_depth=g(F[7]),ground_frames=U[8],result_flags=hex(U[9]),
                   ground_normal=' '.join(g(v) for v in F[13:16]))
        cur.update({c:g(v) for c,v in zip(M('pose'),F[16:28])})
        cur['sweeps']=len(sweeps)
        for i,s in enumerate(sweeps[:3]):
            cur[f'sweep{i}_hit']=s['hit']; cur[f'sweep{i}_step']=g(s['step']); cur[f'sweep{i}_curr']=g(s['curr'])
            cur.update({f'sweep{i}_pose_m{a}{b}':g(s['pose'][a*4+b]) for a in range(3) for b in range(4)})
        rows.append(cur); cur=None
keys=[]
for rr in rows:
    for kk in rr:
        if kk not in keys: keys.append(kk)
w=csv.DictWriter(open(out,'w',newline=''),fieldnames=keys); w.writeheader(); [w.writerow(rr) for rr in rows]
print(len(rows),'collide calls')
