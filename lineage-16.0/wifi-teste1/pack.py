#!/usr/bin/env python3
"""Repack an edited system.img into the original block-OTA zip."""
import sys, zipfile, brotli
orig_img, new_img, src_zip, dst_zip, build_prop = sys.argv[1:6]
label = sys.argv[6] if len(sys.argv) > 6 else "teste 7"
boot = sys.argv[7] if len(sys.argv) > 7 else None  # another kernel
BS = 4096
z = zipfile.ZipFile(src_zip)
L = z.read("system.transfer.list").decode().split("\n")
def parse(r):
    v = list(map(int, r.split(",")))[1:]; return list(zip(v[::2], v[1::2]))
def fmt(rs): return ",".join(map(str, [2*len(rs)] + [x for r in rs for x in r]))
cmds = [l.split() for l in L[4:] if l]
assert all(c in ("erase", "new", "zero") for c, _ in cmds)
covered = set()
for c, r in cmds:
    if c == "new":
        for a, b in parse(r): covered.update(range(a, b))
A, N = open(orig_img, "rb"), open(new_img, "rb")
extra, changed, i = [], 0, 0
while True:
    a, n = A.read(BS*256), N.read(BS*256)
    if not n: break
    if a != n:
        for k in range(0, len(n), BS):
            if a[k:k+BS] != n[k:k+BS]:
                changed += 1
                if i + k//BS not in covered: extra.append(i + k//BS)
    i += 256
rs = []
for b in extra:
    if rs and rs[-1][1] == b: rs[-1] = (rs[-1][0], b+1)
    else: rs.append((b, b+1))
print("changed blocks", changed, "outside original ranges", len(extra), rs)
out = [f"erase {r}" for c, r in cmds if c == "erase"] + [f"{c} {r}" for c, r in cmds if c != "erase"]
if rs: out.append("new " + fmt(rs))
tl = "\n".join([L[0], str(int(L[1]) + len(extra)), "0", "0"] + out) + "\n"
c = brotli.Compressor(quality=6, lgwin=22)
with zipfile.ZipFile(dst_zip, "w") as o:
    for zi in z.infolist():
        ni = zipfile.ZipInfo(zi.filename, zi.date_time); ni.compress_type = zi.compress_type; ni.external_attr = zi.external_attr
        if zi.filename == "system.new.dat.br":
            with o.open(ni, "w") as f:
                for l in out:
                    k, r = l.split()
                    if k != "new": continue
                    for a, b in parse(r):
                        N.seek(a*BS); f.write(c.process(N.read((b-a)*BS)))
                f.write(c.finish())
        elif zi.filename == "system.transfer.list": o.writestr(ni, tl)
        elif zi.filename == "system/build.prop": o.writestr(ni, open(build_prop, "rb").read())
        elif zi.filename == "boot.img" and boot: o.writestr(ni, open(boot, "rb").read())
        elif zi.filename.endswith("updater-script"):
            s = z.read(zi).decode()
            if s.startswith('ui_print("dataydes:'): s = s.split("\n", 1)[1]
            o.writestr(ni, f'ui_print("dataydes: v3 corrigido + F-Droid ({label})");\n' + s)
        else: o.writestr(ni, z.read(zi))
