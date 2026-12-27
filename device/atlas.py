from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import numpy as np
from struct import pack
import os
os.chdir(Path(__file__).parent)
out=Path("Data/Textures/WFS502");out.mkdir(parents=True,exist_ok=True)
rng=np.random.default_rng(502)
d=Image.new('RGB',(2048,2048));g=Image.new('RGB',d.size);s=Image.new('RGB',d.size)
colors=['#59603d','#242925','#9c9d8b','#142426','#75ffb7','#ffad42','#d5c69e','#384135','#883a23']
for i,c in enumerate(colors):
 x,y=i%3*680,i//3*680
 tile=Image.new('RGB',(680,680),c);pen=ImageDraw.Draw(tile)
 if i==3:
  for a in range(0,680,34):
   pen.line((0,a,680,a),fill='#203637');pen.line((a,0,a,680),fill='#203637')
  for a in range(4):
   pen.arc((176,176,504,504),a*90+4,a*90+86,fill='#54977a',width=3)
  for a in range(52,630,26):pen.line((a,42,a,54),fill='#6aaa8c',width=3)
  for xx,yy,txt,size in [(258,282,'WFS',72),(211,375,'TACTICAL  /  05',30),(36,590,'LINK    01      //      STANDBY',23)]:
   pen.text((xx,yy),txt,font=ImageFont.truetype(os.environ.get('WFS_MONO_FONT','consolab.ttf'),size),fill='#85e9ba')
 if i in (0,1,7):
  for _ in range(145):
   a,b=rng.integers(0,680,2).tolist();pen.line((a,b,a+int(rng.integers(-14,14)),b+4),fill='#85846b' if i==0 else '#484941')
 t=np.array(tile).astype(float)+rng.normal(0,4 if i!=3 else 1,(680,680,1))
 d.paste(Image.fromarray(np.clip(t,0,255).astype('uint8')),(x,y))
 if i in (3,4,5):g.paste(tile,(x,y))
 s.paste((90,80,0) if i!=2 else (185,155,0),(x,y,x+680,y+680))
n=np.full((2048,2048,3),255,np.uint8);n[:,:,:2]=np.clip(rng.normal(128,3,(2048,2048,2)),0,255)
for k,img in zip('dnsg',[d,Image.fromarray(n),s,g]):
 # uncompressed BGRA8 with complete mip chain
 with (out/f'field_{k}.dds').open('wb') as f:
  f.write(b'DDS '+pack('<31I',124,0x2100f,2048,2048,8192,0,12,*([0]*11),32,0x41,0,32,0xff0000,0xff00,255,0xff000000,0x401008,0,0,0,0))
  for level in range(12):
   f.write(img.convert('RGBA').tobytes('raw','BGRA'))
   if level<11:img=img.resize((img.width//2,img.height//2),Image.Resampling.BOX)
d.save('preview.png')
