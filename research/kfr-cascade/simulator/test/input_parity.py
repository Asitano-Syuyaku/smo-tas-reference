"""Check all course inputs frame for frame against STAS bytecode from an independent converter.
Usage: python3 test/input_parity.py DUMP_EXE /path/to/tsv-tas.py /path/to/unpacked/trials
Upstream: Asitano-Syuyaku/TSV-TAS-2-GUI @ 56809401f7de35e8965b5a206015315402b6d73f.
Neither converter nor game data is redistributed. Only supported full course scripts participate;
incoming corpus inventory/expected names are checked so empty input cannot pass.
"""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory


def compiled_frames(path):
    buf=path.read_bytes()
    if buf[:4]!=b'STAS':
        raise ValueError('bad converter output')
    last, = struct.unpack_from('<I',buf,24)
    pos=40
    for fmt in ('<H','<I','<I'):
        n,=struct.unpack_from(fmt,buf,pos)
        pos=(pos+struct.calcsize(fmt)+n+3)//4*4
    frame=-1
    absolute=0
    buttons=lx=ly=0
    motion=[[0.0]*6 for _ in range(2)]
    rows=[]
    def append():
        rows.append((frame+1,absolute,buttons,lx,ly,*motion[0],*motion[1]))
    while pos<len(buf):
        if pos+8>len(buf): raise ValueError('truncated command header')
        tag,=struct.unpack_from('<H',buf,pos)
        n=int.from_bytes(buf[pos+2:pos+8],'little')
        v=buf[pos+8:pos+8+n]
        if len(v)!=n: raise ValueError('truncated command payload')
        pos+=8+n
        if tag==0:
            if frame>=0: append()
            nxt,=struct.unpack('<I',v)
            if nxt!=frame+1: raise ValueError('nonsequential frame marker')
            frame=nxt
        elif tag==1 and v[0]==0:
            buttons=int.from_bytes(v[1:8],'little')
            lx,ly,rx,ry=struct.unpack_from('<4i',v,8)
            if rx or ry: raise ValueError('unexpected right stick')
        elif tag==2 and v[0]==0:
            hand=v[1]
            if hand not in (0,1,2): raise ValueError('unknown hand')
            vals=struct.unpack_from('<6f',v,4)
            for h in ([0,1] if hand==2 else [hand]):motion[h]=vals
        elif tag==0xc004:
            absolute=int(bool(v[0]))
        elif tag in (0xc005,1,2): # emulator speed or reset for controller 2
            pass
        else: raise ValueError('unexpected STAS command '+hex(tag))
    if frame>=0: append()
    if last+1!=len(rows): raise ValueError('STAS length mismatch')
    return rows


def full_route(file):
    n=0; switches=[]
    for line in file.read_text(encoding='utf-8-sig').splitlines():
        head=line.partition('\t')[0].strip()
        if head.startswith('/absStick'): switches.append((n+1,head))
        else:
            try:n+=int(head)
            except ValueError: pass
    return switches==[(412,'/absStick on')] and n>=412


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('dumper',type=Path);p.add_argument('converter',type=Path);p.add_argument('trials',type=Path)
    a=p.parse_args()
    files=[f for f in sorted(a.trials.glob('*.tsv')) if full_route(f)]
    required={'KFRCascade5','g15','rc232','sj1','base8','sj5','rcL','rc138','v19'}
    if not required.issubset({f.stem for f in files}): raise SystemExit('missing full reference scripts')
    count=0
    with TemporaryDirectory() as d:
        target=Path(d)/'single.stas'
        for file in files:
            subprocess.run([sys.executable,str(a.converter.resolve()),'-s',str(file.resolve()),str(target)],
                           check=True,stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL)
            if file.name=='KFRCascade5.tsv':
                # TSV-TAS defaults the STAS title to the input basename. g15.tsv is an identical
                # text file but its title (and hence whole-file hash) differs.
                if hashlib.sha256(target.read_bytes()).hexdigest() != 'e342c28322712f69f4d54853ba6ed2bba05bdd434434091b3f391764199bdcd7':
                    raise ValueError('archived disk baseline STAS hash mismatch')
            expected=compiled_frames(target)
            ours=subprocess.check_output([str(a.dumper.resolve()),str(file.resolve())],text=True).splitlines()
            if len(ours)!=len(expected):raise ValueError(f'{file.name}: frame count mismatch')
            for line,want in zip(ours,expected):
                # STAS frame marker starts at zero, our emitted frame number at one.
                got=tuple(map(float,line.split()))
                if got!=want: raise ValueError(f'{file.name} F{int(want[0])}: {got} != {want}')
            count+=len(expected)
    print(f'{len(files)} canonical scripts / {count} frames; all checked pad and motion fields match STAS')

if __name__=='__main__':main()
