# ttres.py 名前... : TT後の Cap Bounce のF・高さ、最高点、右奥の壁(z≒3995)に着くFと高さを表示。Xiivler は CB n292(+541=833) y4512、壁 n313(854) y4743
import csv,os,sys,subprocess
for n in sys.argv[1:]:
    subprocess.run(['python3','tods.py',n,'data'],check=True,capture_output=True)
    q=[r for r in csv.DictReader(open('data/%s.csv'%n)) if int(r['f'])>=823];p=None;cb=None
    for r in q:
        if p and p['state'].startswith('HeadSli') and r['state']=='Jump' and not cb:cb=r
        p=r
    w=next((r for r in q if float(r['z'])>=3992),None);pk=max(float(r['y']) for r in q if int(r['f'])<880)
    print(n,'CB',(cb['f'],'y%.0f'%float(cb['y']),'z%.0f'%float(cb['z'])) if cb else 'なし','最高点 %.0f'%pk,'壁',(w['f'],'y%.0f'%float(w['y']),'x%.0f'%float(w['x'])) if w else 'なし',flush=True)
