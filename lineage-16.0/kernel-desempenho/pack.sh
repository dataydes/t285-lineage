#!/bin/bash
# pack.sh <boot.img> <title> <out.zip>
set -e
H=$(cd "$(dirname "$0")" && pwd)
python3 -I - "$1" "$2" "$3" "$H/update-binary" <<'E'
import sys,zipfile,hashlib
b=open(sys.argv[1],'rb').read();b+=b'\0'*(-len(b)%4096);assert b[:8]==b'ANDROID!' and len(b)<=16777216
s=open(sys.argv[4]).read()
for k,v in(('@TITULO@',sys.argv[2]),('@BYTES@',str(len(b))),('@BLOCOS@',str(len(b)//4096)),('@MD5@',hashlib.md5(b).hexdigest()),('pack.sh fills in @TITULO@ and @TIPO@.','Filled in by pack.sh.')):s=s.replace(k,v)
def add(z,n,d,m=0o644):
    i=zipfile.ZipInfo(n,(2026,12,30,0,0,0));i.external_attr=m<<16;i.compress_type=8;z.writestr(i,d)
with zipfile.ZipFile(sys.argv[3],'w') as z:
    add(z,'META-INF/com/google/android/update-binary',s,0o755);add(z,'META-INF/com/google/android/updater-script','# dummy\n');add(z,'boot.img',b)
E
