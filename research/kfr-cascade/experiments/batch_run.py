# usage: python3 batch_run.py OUTDIR TSV... ; plays each TSV in yuzu via LunaKit and stores watch JSON
import json,subprocess,os,sys,time,shutil,math
from pathlib import Path
p=subprocess.Popen([sys.executable,'-B',os.environ['KFR_YUZU_SERVER']],stdin=-1,stdout=-1,text=True)
def rpc(m,**kw):
    print(json.dumps(dict(jsonrpc='2.0',id=1,method=m,params=kw)),file=p.stdin,flush=True)
    return json.loads(p.stdout.readline())['result']
rpc('initialize')
def call(t,**kw):
    r=rpc('tools/call',name=t,arguments=kw)['structuredContent']
    assert 'error' not in r and not r.get('result'),r
    return r
out=Path(sys.argv[1]);out.mkdir(exist_ok=True)
file='kfr_qt.stas'
dest=Path(os.environ['KFR_SCRIPTS'])/file
for tsv in map(Path,sys.argv[2:]):
    z=call('yuzu_lunakit_status')
    while z['running'] or z['pending']:
        time.sleep(.5);z=call('yuzu_lunakit_status')
    subprocess.run(['python3',os.environ['KFR_TSV_TAS'],'-s',str(tsv),str(out/file)],check=True,stdout=subprocess.DEVNULL)
    shutil.copyfile(out/file,dest)
    call('yuzu_lunakit_refresh');call('yuzu_lunakit_load',name=file)
    base=int(z['address_hex'],16);ids=[]
    try:
        for k,o in zip('favsxyzuw',[436,760,752,792,736,740,744,748,756]):
            call('yuzu_watch_add',id='qt'+k,address=hex(base+o),type={'f':'u32','s':'u64'}.get(k,'f32'));ids.append('qt'+k)
        # 以前の試走の watch 履歴を今回のフレームで上書きして混ぜない。
        page=call('yuzu_watch_read',limit=4096)
        while len(page['samples']) == 4096:
            page=call('yuzu_watch_read',since=page['next'],limit=4096)
        n=page['next']
        call('yuzu_lunakit_start');time.sleep(1)
        for i in range(600):
            z=call('yuzu_lunakit_status')
            if not z['running'] and not z['pending']:break
            time.sleep(.25)
        samples=[];
        while True:
            r=call('yuzu_watch_read',since=n,limit=4096);samples+=r['samples']
            if not r['samples']:break
            n=r['next']
    finally:
        for k in ids:call('yuzu_watch_remove',id=k)
    if os.environ.get('KFR_RAW_WATCH') == '1':
        with (out/(tsv.stem+'.raw')).open('w') as log:
            json.dump([(x['frame'],x['values']) for x in samples if 'qtf' in x['values']],log)
    t={}
    for x in samples:
        v=x['values']
        if 'qtx' in v and v.get('qtf') is not None and 0<v['qtf']<2000:t[v['qtf']]=v
    json.dump(t,open(out/(tsv.stem+'.json'),'w'))
    h=lambda f:round(math.hypot(t[f]['qtu'],t[f]['qtw']),3) if f in t else None
    st=lambda f:int(t[f]['qts']).to_bytes(8,'little')[:8] if f in t else None
    print(tsv.stem,'F524',h(524),'F527',h(527),'F528',h(528),'F530',h(530),'max527_545',max([h(f) for f in range(527,546) if f in t] or [0]),st(527),flush=True)
