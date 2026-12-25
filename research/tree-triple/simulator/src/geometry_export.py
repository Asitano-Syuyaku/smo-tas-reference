#!/usr/bin/env python3
"""Export private course assets to a local KFRKCL1 cache. No game asset is distributed.

Run from the external repo checkout or specify --romfs-tools (the directory with
szs.py from tools/romfs). Uses only Python's standard library.
"""
import argparse
import json
import math
import os
from pathlib import Path
import struct
import sys
import tempfile

GROUND = "WaterfallWorldHomeGround000"
PLATFORM = "WaterfallWorldBreakParts006"
STAGE = "WaterfallWorldHomeStageMap"
F3 = struct.Struct("<3f")
PRISM = struct.Struct("<f6HI")
RECORD = struct.Struct("<16f2I")
OBJHDR = struct.Struct("<2I5f")  # object index, count, translate, cos(yaw), sin(yaw)


def unpack_records(b, nattributes):
    if len(b) < 16:
        raise ValueError("short KCL")
    version, _, table, count = struct.unpack_from("<4I", b)
    if version != 0x202 or not count or table + count * 4 > len(b):
        raise ValueError("not a KCL 0x0202 model")
    rows = {}
    duplicates = cyclic_copies = 0
    for (off,) in struct.iter_unpack("<I", b[table:table + count * 4]):
        p, n, t, end = struct.unpack_from("<4I", b, off)
        if not (0 <= p <= n <= t <= end <= len(b) - off) or (n-p)%12 or (t-n)%12 or (end-t)%20:
            raise ValueError("malformed inner KCL model")
        pts = list(F3.iter_unpack(memoryview(b)[off+p:off+n]))
        normals = list(F3.iter_unpack(memoryview(b)[off+n:off+t]))
        for length, pi, ni, e1, e2, e3, mat, face in PRISM.iter_unpack(memoryview(b)[off+t:off+end]):
            if mat >= nattributes or pi >= len(pts) or max(ni,e1,e2,e3) >= len(normals):
                raise ValueError(f"prism reference out of bounds: {face}")
            vals = pts[pi] + normals[ni] + normals[e1] + normals[e2] + normals[e3] + (length,)
            if not all(map(math.isfinite, vals)) or not length > 0:
                raise ValueError(f"invalid prism: {face}")
            record = RECORD.pack(*vals, face, mat)
            prior = rows.setdefault(face, record)
            if prior != record:
                # Neighboring KCL inner models can encode the same triangle from
                # a cyclically permuted anchor; canonicalize first occurrence,
                # as cascade.terrain does. Never double-count its contacts.
                old=RECORD.unpack(prior)
                if old[3:6] != vals[3:6] or old[-1] != mat:
                    raise ValueError(f"KCL models disagree on normal/material of {face}")
                cyclic_copies += 1
            duplicates += int(prior is not record)
    return b"".join(rows[k] for k in sorted(rows)), duplicates, cyclic_copies


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("romfs", type=Path)
    parser.add_argument("output", type=Path, help="private cache, not for redistribution")
    parser.add_argument("--romfs-tools", type=Path, help="path to repository tools/romfs")
    parser.add_argument("--manifest", type=Path, help="optional local object, material and placement list")
    args = parser.parse_args()
    candidates = ([args.romfs_tools] if args.romfs_tools else []) + [
        Path.cwd() / "tools/romfs", *[p / "tools/romfs" for p in Path(__file__).resolve().parents]]
    source = next((p for p in candidates if (p / "szs.py").is_file()), None)
    if source is None:
        parser.error("need --romfs-tools <directory containing the repository's szs.py>")
    sys.path.insert(0, str(source.resolve()))
    from szs import Byml, yaz0, sarc

    def archive(folder, name):
        data = (args.romfs / folder / (name + ".szs")).read_bytes()
        return sarc(yaz0(data))

    scene = Byml(archive("StageData", STAGE)[STAGE + ".byml"]).load()[4]
    inventory = {}
    for name in (GROUND, PLATFORM):
        members = archive("ObjectData",name)
        attributes = Byml(members[name+"Attribute.byml"]).load()
        data, duplicates, cyclic_copies = unpack_records(members[name+".kcl"],len(attributes))
        inventory[name] = (data, attributes, duplicates, cyclic_copies)
    ground = [o for o in scene["ObjectList"] if o.get("UnitConfigName") == GROUND]
    platforms = [o for o in scene["ObjectList"] if o.get("UnitConfigName") == PLATFORM]
    if len(ground) != 1 or not platforms:
        raise ValueError("scenario 5 does not contain the expected ground and platforms")
    manifest = dict(format="KFRKCL1", scenario=5, objects=[], shapes={
        name:dict(triangles=len(data)//RECORD.size, duplicates_removed=dups, alternate_encodings=alt, attributes=attrs)
        for name,(data,attrs,dups,alt) in inventory.items()})
    placements = ground + platforms
    args.output.parent.mkdir(parents=True,exist_ok=True)
    # Never leave a partial cache under a previously good cache's name.
    temp = None
    try:
        with tempfile.NamedTemporaryFile(dir=args.output.parent, delete=False) as out:
            temp = Path(out.name)
            out.write(b"KFRKCL1\0"+struct.pack("<I",len(placements)))
            for idx,o in enumerate(placements):
                rot=o["Rotate"]; scale=o["Scale"]
                if rot["X"] != 0 or rot["Z"] != 0 or not all(scale[k]==1 for k in "XYZ"):
                    raise ValueError("this course importer requires yaw-only unit-scale placements")
                yaw=math.radians(rot["Y"]); xyz=[o["Translate"][k] for k in "XYZ"]
                data=inventory[o["UnitConfigName"]][0]
                out.write(OBJHDR.pack(idx,len(data)//RECORD.size,*xyz,math.cos(yaw),math.sin(yaw)));out.write(data)
                manifest["objects"].append(dict(object=idx,actor=o.get("Id"),shape=o["UnitConfigName"],
                                                 translate=xyz,yaw_degrees=rot["Y"]))
        os.replace(temp,args.output);temp=None
    finally:
        if temp is not None:
            temp.unlink(missing_ok=True)
    if args.manifest:
        args.manifest.write_text(json.dumps(manifest,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print(f'{args.output}: {len(placements)} placed objects; ' + ", ".join(
        f'{n}: {d["triangles"]} unique prisms' for n,d in manifest["shapes"].items()))
if __name__=="__main__":
    main()

