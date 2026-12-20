import sys,io,re,shutil

from wad import *
from pathlib import Path
import numpy as np,mido,tinysoundfont as ts
root=Path(sys.argv[3])
root.mkdir(parents=True,exist_ok=True)

for k,d in ls:
 if not re.fullmatch('D_E[1-4]M[1-9]',k):continue
 out=root/(k[2:]+'.PCM')
 if out.exists(): continue
 s=ts.Synth(samplerate=16000)
 s.sfload(sys.argv[2])
 for c in range(16):s.program_change(c,0,c==9)
 buf=bytearray();t=0;last=0
 for m in mido.MidiFile(file=io.BytesIO(d),clip=True):
  t+=m.time
  n=round(t*16000)-last
  if n:buf.extend(s.generate(n));last+=n
  if m.is_meta:continue
  c=getattr(m,'channel',0)
  if m.type=='note_on' and m.velocity:s.noteon(c,m.note,m.velocity)
  elif m.type in ('note_off','note_on'):s.noteoff(c,m.note)
  elif m.type=='program_change':
   try:s.program_change(c,m.program,c==9)
   except Exception:s.program_change(c,0,c==9)
  elif m.type=='control_change':s.control_change(c,m.control,m.value)
  elif m.type=='pitchwheel':s.pitchbend(c,m.pitch+8192)
 x=np.frombuffer(buf,np.float32).reshape(-1,2).mean(axis=1)
 assert np.isfinite(x).all() and x.std()>0
 (np.tanh(x*(0.17/x.std()))*119).round().astype('int8').tofile(out)
 print(out,len(x),flush=True)
