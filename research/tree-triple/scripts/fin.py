import csv,os,sys,subprocess,math
n,a=sys.argv[1],int(sys.argv[2]);subprocess.run(['python3','tods.py',n,'data'],check=True,capture_output=True)
for r in csv.DictReader(open('data/%s.csv'%n)):
    f=int(r['f'])
    if a<=f<=1135:
        x,y,z=[float(r[k]) for k in 'xyz'];print(f,r['state'],'%.1f %.1f %.1f'%(x,y,z),'h%.2f vy%.2f'%(math.hypot(float(r['vx']),float(r['vz'])),float(r['vy'])),'ゴールまで%.0f'%math.hypot(x+2750,z-4550))
        if float(r['vx'])==0 and f>1100:break
