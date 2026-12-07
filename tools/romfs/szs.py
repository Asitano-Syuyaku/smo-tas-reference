"""Minimal Yaz0 + SARC + BYML (v2/v3) reader. Usage:
  python3 -I szs.py <file.szs> list
  python3 -I szs.py <file.szs> dump <name-substring>
"""
import struct, sys, json


def yaz0(data):
    if data[:4] != b'Yaz0':
        return data
    size = struct.unpack('>I', data[4:8])[0]
    out = bytearray()
    src = 16
    while len(out) < size:
        code = data[src]; src += 1
        for bit in range(8):
            if len(out) >= size:
                break
            if code & (0x80 >> bit):
                out.append(data[src]); src += 1
            else:
                b1, b2 = data[src], data[src + 1]; src += 2
                dist = ((b1 & 0x0F) << 8 | b2) + 1
                n = b1 >> 4
                if n == 0:
                    n = data[src] + 0x12; src += 1
                else:
                    n += 2
                start = len(out) - dist
                for i in range(n):
                    out.append(out[start + i])
    return bytes(out)


def sarc(data):
    assert data[:4] == b'SARC'
    bom = data[6:8]
    e = '<' if bom == b'\xff\xfe' else '>'
    data_off = struct.unpack(e + 'I', data[0xC:0x10])[0]
    sfat = 0x14
    count = struct.unpack(e + 'H', data[sfat + 6:sfat + 8])[0]
    nodes = []
    for i in range(count):
        o = sfat + 0xC + i * 0x10
        _h, attr, s, t = struct.unpack(e + 'IIII', data[o:o + 16])
        nodes.append((attr, s, t))
    sfnt = sfat + 0xC + count * 0x10
    names_base = sfnt + 8
    files = {}
    for attr, s, t in nodes:
        name = ''
        if attr & 0x01000000:
            no = names_base + (attr & 0xFFFF) * 4
            name = data[no:data.index(b'\0', no)].decode('utf-8', 'replace')
        files[name] = data[data_off + s:data_off + t]
    return files


class Byml:
    def __init__(self, d):
        self.d = d
        self.e = '<' if d[:2] == b'YB' else '>'
        self.keys = self._strtab(self.u32(4))
        self.strs = self._strtab(self.u32(8))
        self.root = self.u32(12)

    def u32(self, o):
        return struct.unpack(self.e + 'I', self.d[o:o + 4])[0]

    def _strtab(self, o):
        if o == 0:
            return []
        n = struct.unpack(self.e + 'I', b'\0' + self.d[o + 1:o + 4] if self.e == '>' else self.d[o + 1:o + 4] + b'\0')[0]
        res = []
        for i in range(n):
            so = o + self.u32(o + 4 + 4 * i)
            res.append(self.d[so:self.d.index(b'\0', so)].decode('utf-8', 'replace'))
        return res

    def u24(self, o):
        b = self.d[o:o + 3]
        return struct.unpack(self.e + 'I', (b'\0' + b) if self.e == '>' else (b + b'\0'))[0]

    def node(self, t, v):
        if t == 0xA0: return self.strs[v]
        if t == 0xD0: return bool(v)
        if t == 0xD1: return struct.unpack(self.e + 'i', struct.pack(self.e + 'I', v))[0]
        if t == 0xD2: return struct.unpack(self.e + 'f', struct.pack(self.e + 'I', v))[0]
        if t == 0xD3: return v
        if t == 0xD4: return struct.unpack(self.e + 'q', self.d[v:v + 8])[0]
        if t == 0xD5: return struct.unpack(self.e + 'Q', self.d[v:v + 8])[0]
        if t == 0xD6: return struct.unpack(self.e + 'd', self.d[v:v + 8])[0]
        if t == 0xC0: return self.arr(v)
        if t == 0xC1: return self.dic(v)
        if t == 0xFF: return None
        return f'<type {t:#x}>'

    def arr(self, o):
        n = self.u24(o + 1)
        types = self.d[o + 4:o + 4 + n]
        vo = o + 4 + ((n + 3) & ~3)
        return [self.node(types[i], self.u32(vo + 4 * i)) for i in range(n)]

    def dic(self, o):
        n = self.u24(o + 1)
        r = {}
        for i in range(n):
            eo = o + 4 + 8 * i
            k = self.u24(eo)
            t = self.d[eo + 3]
            r[self.keys[k]] = self.node(t, self.u32(eo + 4))
        return r

    def load(self):
        t = self.d[self.root]
        return self.node(t, self.root)


if __name__ == '__main__':
    files = sarc(yaz0(open(sys.argv[1], 'rb').read()))
    if sys.argv[2] == 'list':
        for k, v in files.items():
            print(len(v), k)
    else:
        for k, v in files.items():
            if sys.argv[3] in k and v[:2] in (b'BY', b'YB'):
                print('==', k)
                print(json.dumps(Byml(v).load(), ensure_ascii=False, indent=1))
