from wad import *
from pathlib import Path
import numpy as np
samples=dict(ls)
with Path('StickS3Doom/Effects.h').open('w') as f:
 for name in 'pistol shotgn sgcock doropn dorcls swtchn itemup wpnup plpain oof rxplod firsht telept pstart pstop posit1 podth1 punch plasma'.split():
  d=samples.get('DS'+name.upper())
  if not d:print('absent',name);continue
  rate=struct.unpack_from('<H',d,2)[0]
  a=np.frombuffer(d[24:-16],np.uint8).astype(float)-128
  y=np.interp(np.arange(0,min(len(a),rate*.61),rate/8000),np.arange(len(a)),a)
  y[-100:]*=np.linspace(1,0,100)
  print('static const int8_t fx_'+name+'[]={'+','.join(map(str,y.astype('int8')))+'};',file=f)
