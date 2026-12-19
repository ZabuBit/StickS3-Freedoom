"""python pack.py freedoom1.wad build/StickS3Doom.ino.merged.bin"""
from pathlib import Path
from hashlib import sha256
import struct, sys, zlib
b=Path(sys.argv[1]).read_bytes()
assert sha256(b).hexdigest()=='7323bcc168c5a45ff10749b339960e98314740a734c30d4b9f3337001f9e703d'
n,o=struct.unpack_from('<II',b,4)
raw=bytearray(12)
directory=bytearray()
seen={}
check=[]
for i in range(n):
 a,l,k=struct.unpack_from('<II8s',b,o+i*16)
 k=k.rstrip(b'\0').decode()
 d=b[a:a+l]
 if 99<=i<396: continue
 if k.startswith(('DS','DP','D_','DEMO')) and 396<=i<1100:continue
 if k in ('PFUB1','PFUB2','BOSSBACK','ENDPIC','WIMAP1','WIMAP2','DEHACKED'):continue
 if d not in seen:
  z=zlib.compress(d,9)[2:-4]
  if len(z)+4<len(d):
   seen[d]=len(raw)|0x40000000
   raw+=struct.pack('<I',len(z))+z
  else:
   seen[d]=len(raw)
   raw+=d
 directory+=struct.pack('<II8s',seen[d],len(d),k.encode())
 check.append((k,d))
struct.pack_into('<4sII',raw,0,b'IWAD',len(directory)//16,len(raw))
raw+=directory
for i,(k,d) in enumerate(check):
 p,l,key=struct.unpack_from('<II8s',directory,i*16)
 if p&0x40000000:
  p&=0x3fffffff
  size=struct.unpack_from('<I',raw,p)[0]
  restored=zlib.decompress(raw[p+4:p+4+size],-15)
 else: restored=raw[p:p+l]
 assert restored==d and len(d)==l
assert len(raw)<=0x650000
print(len(check),'lumps verified, bytes',len(raw))
if len(sys.argv)==2:sys.exit(0)
fw=bytearray(Path(sys.argv[2]).read_bytes())
assert len(fw)==0x800000 and fw[0]==fw[0x10000]==0xe9
assert b'game\0' in fw[0x8000:0x9000] and all(x==255 for x in fw[0x1b0000:])
fw[0x1b0000:0x1b0000+len(raw)]=raw
Path('StickS3-Freedoom.bin').write_bytes(fw)
print(sha256(fw).hexdigest())
