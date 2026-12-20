import sys,shutil,pathlib,lunakit as l,time
p=pathlib.Path
n=sys.argv[1]
d=p(__import__("os").environ["KFR_SCRIPTS"])
for i in range(220):
 if not l.yuzu_lunakit_status()['running']:break
 time.sleep(.1)
assert not l.yuzu_lunakit_status()['running']
for ext in ('tsv','stas'):
 src=p(n+'.'+ext)
 shutil.copyfile(src,'KFRCascade5.tsv' if ext=='tsv' else 'test.stas')
 if ext=='stas':
  shutil.copyfile(src,d/'KFRCascade5.stas')
  assert src.read_bytes()==(d/'KFRCascade5.stas').read_bytes()
print(l.yuzu_lunakit_load('KFRCascade5.stas')['result'])
