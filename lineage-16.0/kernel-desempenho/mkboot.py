# mkboot.py <original boot.img> <zImage> <sprdwl.ko> <out>: same header, DT and ramdisk; new kernel + Wi-Fi module
import sys,struct,gzip,hashlib
b=open(sys.argv[1],'rb').read();K=open(sys.argv[2],'rb').read();M=open(sys.argv[3],'rb').read()
u=lambda o:struct.unpack('<I',b[o:o+4])[0]
ks,rs,ss,ps,dt=u(8),u(16),u(24),u(36),u(40);R=lambda x:(x+ps-1)//ps*ps
o=ps;o+=R(ks);rd=b[o:o+rs];o+=R(rs)+R(ss);D=b[o:o+dt];tail=b[o+R(dt):]
c=gzip.decompress(rd);out=bytearray();p=0;n=0
al=lambda x:(x+3)//4*4
while True:
    h=c[p:p+110];assert h[:6]==b'070701'
    fs=int(h[54:62],16);nl=int(h[94:102],16);name=c[p+110:p+110+nl-1];ds=p+al(110+nl) if p%4==0 else 0
    data=c[ds:ds+fs];end=ds+al(fs)
    if name==b'lib/modules/sprdwl.ko':
        data=M;h=h[:54]+b'%08x'%len(M)+h[62:];n+=1
        out+=h+c[p+110:ds]+data+b'\0'*(al(len(data))-len(data))
    else: out+=c[p:end]
    p=end
    if name==b'TRAILER!!!':out+=c[p:];break
assert n==1
r=gzip.compress(bytes(out),9,mtime=0)
s=hashlib.sha1()
for x in(K,r,b'',D):s.update(x);s.update(struct.pack('<I',len(x)))
pad=lambda x:x+b'\0'*(R(len(x))-len(x))
H=bytearray(b[:ps]);H[8:12]=struct.pack('<I',len(K));H[16:20]=struct.pack('<I',len(r));
old=hashlib.sha1()
for x in(b[ps:ps+ks],rd,b'',D):old.update(x);old.update(struct.pack('<I',len(x)))
print('original id matches formula:',old.digest()==b[576:596]);H[576:608]=s.digest()+b'\0'*12
O=bytes(H)+pad(K)+pad(r)+pad(D)+tail
assert len(O)<=16777216;open(sys.argv[4],'wb').write(O);print(len(O),hashlib.sha256(O).hexdigest())
