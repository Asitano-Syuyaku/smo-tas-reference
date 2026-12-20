from pathlib import Path
a=Path("good8.tsv").read_text().splitlines()
b=[i for i,r in enumerate(a) if 'ar(' in r or '\ty\tzl' in r]
print(b)
for n in [1,2]:
 c=a.copy()
 for i in b:c[i-n],c[i]=c[i],c[i-n]
 Path(f'shift{n}.tsv').write_text('\n'.join(c)+'\n')
