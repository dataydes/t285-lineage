#!/usr/bin/env python3
"""Make the factory browser icon of Trebuchet name Jelly's screen directly, in the slot known to work.

usage: hotseat.py <TrebuchetQuickStep.apk> <unsigned output.apk> [slot]
Only res/xml/dw_phone_hotseat.xml changes. Align and sign the output afterwards."""
import struct, sys, zipfile
NS = "http://schemas.android.com/apk/res-auto/com.android.launcher3"
XML = "res/xml/dw_phone_hotseat.xml"
NONE = 0xFFFFFFFF

def parse(d):
    _, head, size = struct.unpack_from("<HHI", d); assert size == len(d)
    out, o = [], head
    while o < size:
        t, h, n = struct.unpack_from("<HHI", d, o); out.append((t, h, d[o:o+n])); o += n
    return out

def strings(c):
    n, styles, flags, start = struct.unpack_from("<IIII", c, 8); assert flags & 0x100 and not styles
    res = []
    for off in struct.unpack_from(f"<{n}I", c, 28):
        p = start + off
        for _ in range(2): v = c[p]; p += 1 + (v >> 7); n2 = v if v < 128 else ((v & 127) << 8 | c[p-1])
        res.append(c[p:p+n2].decode())
    return res

def pool(ss):
    def ln(v): return bytes([v]) if v < 128 else bytes([0x80 | v >> 8, v & 255])
    off, data = [], b""
    for s in ss:
        off.append(len(data)); b = s.encode(); data += ln(len(s)) + ln(len(b)) + b + b"\0"
    data += b"\0" * (-len(data) % 4); start = 28 + 4*len(ss)
    return struct.pack("<HHIIIIII", 1, 28, start + len(data), len(ss), 0, 0x100, start, 0) + struct.pack(f"<{len(ss)}I", *off) + data

def edit(d, slot):
    ch = parse(d); ss = strings(ch[0][2])
    def sid(s):
        if s not in ss: ss.append(s)
        return ss.index(s)
    def name(c): return ss[struct.unpack_from("<I", c, 20)[0]]
    def attrs(c):
        n = struct.unpack_from("<H", c, 28)[0]
        return [struct.unpack_from("<IIIHBBI", c, 36 + 20*i) for i in range(n)]
    def value(c, key): return next((ss[a[2]] if a[2] != NONE else a[6] for a in attrs(c) if ss[a[1]] == key), None)
    body = ch[1:]
    target = next(i for i, (t, h, c) in enumerate(body) if t == 0x102 and name(c) == "favorite" and "APP_BROWSER" in str(value(c, "uri")))
    group = target - 1; assert name(body[group][2]) == "resolve"
    # 1. the icon's slot
    g = bytearray(body[group][2])
    for i, a in enumerate(attrs(g)):
        if ss[a[1]] in ("screen", "x"):
            new = str(slot)
            raw = sid(new) if a[2] != NONE else NONE
            data = raw if a[5] == 3 else slot
            struct.pack_into("<IIIHBBI", g, 36 + 20*i, a[0], a[1], raw, a[3], a[4], a[5], data)
    body[group] = (0x102, 16, bytes(g))
    # 2. the first choice names the exact screen; the original http fallback stays after it
    t, h, c = body[target]; ns = sid(NS)
    at = b"".join(struct.pack("<IIIHBBI", ns, sid(k), sid(v), 8, 0, 3, sid(v))
                  for k, v in (("className", "org.lineageos.jelly.MainActivity"), ("packageName", "org.lineageos.jelly")))
    new = bytearray(c[:36]) + at
    struct.pack_into("<I", new, 4, len(new)); struct.pack_into("<H", new, 28, 2)
    body[target] = (t, h, bytes(new))
    rest = pool(ss) + b"".join(c for _, _, c in body)
    return struct.pack("<HHI", 3, 8, 8 + len(rest)) + rest

if __name__ == "__main__":
    src, dst = sys.argv[1:3]; slot = int(sys.argv[3]) if len(sys.argv) > 3 else 5
    z = zipfile.ZipFile(src)
    with zipfile.ZipFile(dst, "w") as o:
        for i in z.infolist():
            if i.filename.startswith("META-INF/") and i.filename.rsplit(".")[-1] in ("SF", "RSA", "MF"): continue
            n = zipfile.ZipInfo(i.filename, i.date_time); n.compress_type = i.compress_type; n.external_attr = i.external_attr
            o.writestr(n, edit(z.read(i), slot) if i.filename == XML else z.read(i))
