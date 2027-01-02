#!/bin/bash
# pack.sh <new wifi-service.jar> <wifi-service.jar it replaces> <title> <out.zip>
set -e
python3 -I - "$1" "$2" "$3" "$4" "$(cd "$(dirname "$0")" && pwd)/update-binary" <<'P'
import sys,zipfile,hashlib
new,old=(open(f,'rb').read() for f in sys.argv[1:3]);s=open(sys.argv[5]).read()
for k,v in (('@MD5@',hashlib.md5(new).hexdigest()),('@ANTES@',hashlib.md5(old).hexdigest()),('@TITULO@',sys.argv[3])):s=s.replace(k,v)
with zipfile.ZipFile(sys.argv[4],'w') as z:
    for n,d,m in (('META-INF/com/google/android/update-binary',s,0o755),('META-INF/com/google/android/updater-script','# dummy\n',0o644),('wifi-service.jar',new,0o644)):
        i=zipfile.ZipInfo(n,(2027,1,2,0,0,0));i.external_attr=m<<16;i.compress_type=8;z.writestr(i,d)
P
