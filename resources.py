from pathlib import Path
from hashlib import sha256
import struct,sys,zlib,zopfli.zlib
from concurrent.futures import ThreadPoolExecutor
def encode(d):
 z=zlib.compress(d,9)[2:-4]
 if len(z)>128:z=min(z,zopfli.zlib.compress(d,numiterations=4)[2:-4],key=len)
 return struct.pack('<I',len(z))+z if len(z)+4<len(d) else d
def pack(path,target):
 b=Path(path).read_bytes()
 assert sha256(b).hexdigest()=='7323bcc168c5a45ff10749b339960e98314740a734c30d4b9f3337001f9e703d'
 n,o=struct.unpack_from('<II',b,4)
 lumps=[]
 for i in range(n):
  a,l,k=struct.unpack_from('<II8s',b,o+i*16)
  k=k.rstrip(b'\0')
  if k==b'DEHACKED' or (396<=i<1100 and k.startswith((b'DS',b'DP',b'D_',b'DEMO'))):continue
  extra=99<=i<396 or k in (b'PFUB1',b'PFUB2',b'BOSSBACK',b'ENDPIC',b'WIMAP1',b'WIMAP2')
  lumps.append((extra,k,b[a:a+l]))
 unique=list(dict.fromkeys(d for extra,k,d in lumps if not extra))
 flash=bytearray(12);sd=bytearray(12);dirs=[bytearray(),bytearray()]
 seen={}
 with ThreadPoolExecutor(4) as pool:
  for d,x in zip(unique,pool.map(encode,unique)):
   if x!=d:assert zlib.decompress(x[4:],-15)==d
   seen[d]=len(flash)|(0 if x==d else 0x40000000)
   flash+=x
 for extra,k,d in lumps:
  if extra:
   p=len(sd)|0x20000000;sd+=d
  else:p=seen[d]
  entry=struct.pack('<II8s',p,len(d),k)
  if not extra:dirs[0]+=entry
  dirs[1]+=entry
 for i,data in enumerate((flash,sd)):
  struct.pack_into('<4sII',data,0,b'IWAD',len(dirs[i])//16,len(data)|(i<<29))
  data+=dirs[i]
 Path('internal.dat').write_bytes(flash)
 Path(target).write_bytes(sd)
 Path('StickS3Doom/CardHash.h').write_text('static const size_t cardBytes='+str(len(sd))+';\nstatic const uint8_t cardHash[32]={'+','.join(map(str,sha256(sd).digest()))+'};\n')
 print('flash',len(flash),'sd',len(sd),'app space',hex((0x800000-len(flash))//4096*4096-0x10000))
if __name__=='__main__':pack(*sys.argv[1:])
