import struct,sys,hashlib
b=open(sys.argv[1],'rb').read()
assert hashlib.sha256(b).hexdigest()=='7323bcc168c5a45ff10749b339960e98314740a734c30d4b9f3337001f9e703d'
n,o=struct.unpack_from('<II',b,4)
ls=[]
for i in range(n):
 a,l,k=struct.unpack_from('<II8s',b,o+i*16)
 ls.append((k.rstrip(b'\0').decode(),b[a:a+l]))
