import sys,re,subprocess
def score(txt):
    e=[];
    for l in txt.splitlines():
        if int(l.split()[0])>=104:break
        g=[float(x) for x in re.search(r'位置差(\S+),(\S+),(\S+) 速さ',l).group(1,2,3)];h=[float(x) for x in re.search(r'進行 (\S+)/(\S+)',l).groups()];p=sum(x*x for x in g)**.5;e.append((p,abs((h[0]-h[1]+180)%360-180),l))
    print('位置差>0.02:',sum(x[0]>.02 for x in e),'合計%.2f'%sum(x[0] for x in e),'最大%.2f'%max(x[0] for x in e),'向き差合計%.2f'%sum(x[1] for x in e),'/',len(e))
if __name__=='__main__':score(open(sys.argv[1]).read() if len(sys.argv)>1 else sys.stdin.read())
