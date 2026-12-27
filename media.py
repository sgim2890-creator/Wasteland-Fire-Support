from pathlib import Path
import av,numpy as np,soundfile as sf,sys
from PIL import Image
folder=Path('../media');folder.mkdir(exist_ok=True)
master=Path(sys.argv[1])
with av.open(master) as c:
 assert c.duration==6000000 and len(c.streams.audio)==1
 for i,f in enumerate(c.decode(video=0)):
  assert f.pts*f.time_base*30==i
  f.to_image().save(folder/f'{i}.jpg',quality=92,subsampling=0)
 assert i==179
with av.open(master) as c:
 assert c.streams.audio[0].rate==48000
 x=np.concatenate([f.to_ndarray().T for f in c.decode(audio=0)])[:288000]
 assert x.shape==(288000,2) and np.max(abs(x))<1
 (folder/'Raven.pcm').write_bytes(np.rint(x*32767).astype('<i2').tobytes())
print('180 frames + 288000 stereo samples')
