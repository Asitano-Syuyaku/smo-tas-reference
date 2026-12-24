import json
D=json.load(open('results_wide.json')); print('調べた組み合わせ %.3g 通り'%D['combos'])
for h,a,b,t in D['tab']:
    s={float(k):v for k,v in t.items() if v}; print('TJ',h,'見込みの踏切Z',a,b,'確実',(min(s),max(s)) if s else None,'引きの最大幅',{r:max((v[r][2] for v in s.values() if r in v),default=0) for r in('0.55','0.6','0.7','0.8','0.9','1.0')})
for h3 in sorted({r['k'][2] for r in D['res']}):
    S=sorted((r for r in D['res'] if r['k'][2]==h3 and r['sure']),key=lambda r:(-r['pos'],-r['run'])); print('TJ',h3,'確実な組',len(S),'見込み含む組',sum(r['k'][2]==h3 for r in D['res']),'確実',sum(r['sure'] for r in S),'見込み',sum(r['tot'] for r in D['res'] if r['k'][2]==h3))
    print('  FJ,SJ:開始位置/助走/SJ待ち/TJ待ち',' '.join('%d,%d:%d/%d/%d/%d'%(*r['k'][:2],r['pos'],r['run'],r['sj'],r['tj']) for r in S))
