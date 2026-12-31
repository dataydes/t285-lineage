#!/bin/bash
# pack.sh <boot.img> <title> <out.zip> [boot.img that may be replaced]...
# Without the last ones, the ZIP replaces any kernel (for the undo ZIP).
set -e
H=$(cd "$(dirname "$0")" && pwd)
python3 -I - "$1" "$2" "$3" "$H/update-binary" "${@:4}" <<'E'
import sys,zipfile,hashlib
b=open(sys.argv[1],'rb').read();b+=b'\0'*(-len(b)%4096);assert b[:8]==b'ANDROID!' and len(b)<=16777216
s=open(sys.argv[4]).read()
def known(f):
    d=open(f,'rb').read();d=d[:len(d)//4096*4096] # whole blocks: what follows the image on the tablet is unknown
    return '%d:%s'%(len(d)//4096,hashlib.md5(d).hexdigest())
K=' '.join(known(f) for f in sys.argv[5:])
for k,v in(('@CONHECIDOS@',K),('@TITULO@',sys.argv[2]),('@BYTES@',str(len(b))),('@BLOCOS@',str(len(b)//4096)),('@MD5@',hashlib.md5(b).hexdigest()),('pack.sh fills in @TITULO@ and @TIPO@.','Filled in by pack.sh.')):s=s.replace(k,v)
def add(z,n,d,m=0o644):
    i=zipfile.ZipInfo(n,(2026,12,30,0,0,0));i.external_attr=m<<16;i.compress_type=8;z.writestr(i,d)
with zipfile.ZipFile(sys.argv[3],'w') as z:
    add(z,'META-INF/com/google/android/update-binary',s,0o755);add(z,'META-INF/com/google/android/updater-script','# dummy\n');add(z,'boot.img',b)
E
