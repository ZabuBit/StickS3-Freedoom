from pathlib import Path
from hashlib import sha256
import struct,zlib,sys
def decode(f,sd=None):
 b=sd or f
 magic,n,table=struct.unpack_from('<4sII',b)
 assert magic==b'IWAD' and bool(table&0x20000000)==bool(sd)
 table&=0x1fffffff
 assert len(b)==table+n*16
 result=[]
 for i in range(n):
  p,l,k=struct.unpack_from('<II8s',b,table+i*16)
  k=k.rstrip(b'\0')
  data=sd if p&0x20000000 else f
  off=p&0x1fffffff
  if p&0x40000000:
   size=struct.unpack_from('<I',data,off)[0]
   d=zlib.decompress(data[off+4:off+4+size],-15)
  else:d=data[off:off+l]
  assert len(d)==l
  result.append((k,d))
 return result
def verify(source,folder):
 orig=Path(source).read_bytes()
 sd=(Path(folder)/'EXTRA.DAT').read_bytes() if folder!='-' else None
 flash=Path('internal.dat').read_bytes()
 origlist=decode(orig)
 for full in ([False,True] if sd else [False]):
  actual=decode(flash,sd if full else None)
  expected=[]
  for i,(k,d) in enumerate(origlist):
   if k==b'DEHACKED' or (396<=i<1100 and k.startswith((b'DS',b'DP',b'D_',b'DEMO'))):continue
   if not full and (99<=i<396 or k in (b'PFUB1',b'PFUB2',b'BOSSBACK',b'ENDPIC',b'WIMAP1',b'WIMAP2')):continue
   expected.append((k,d))
  assert actual==expected
  for ep in range(1,5 if full else 2):
   for m in range(1,10):
    key=f'E{ep}M{m}'
    assert key.encode() in dict(actual)
    if not sd:continue
    track=(Path(folder)/(key+'.PCM')).read_bytes()
    assert len(track)>16000 and len(set(track))>90
  print('verified',len(actual),'resources',36 if full else 9,'maps')
def image(merged):
 fw=bytearray(Path(merged).read_bytes())
 assert len(fw)==0x800000 and fw[0]==fw[0x10000]==0xe9
 off,size=struct.unpack_from('<II',fw,0x8000+3*32+4)
 assert fw[0x8000+3*32+12:0x8000+3*32+17]==b'game\0'
 data=Path('internal.dat').read_bytes()
 assert off+size==len(fw) and len(data)<=size and all(i==255 for i in fw[off:])
 fw[off:off+len(data)]=data
 name='StickS3-Freedoom.bin'
 Path(name).write_bytes(fw)
 Path('SHA256SUMS').write_text(sha256(fw).hexdigest()+'  '+name+'\n')
 print('image verified',len(fw),'spare',size-len(data))
if __name__=='__main__':
 verify(sys.argv[1],sys.argv[2])
 if len(sys.argv)>3:image(sys.argv[3])
