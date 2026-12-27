from pathlib import Path
import os,sys,json
os.chdir(Path(__file__).parent)
Path('private').mkdir(exist_ok=True)
os.environ.setdefault('WR_NIFLY',str(Path(os.environ['APPDATA'])/'Blender Foundation/Blender/5.3/scripts/addons/io_scene_nifly'))
sys.path.insert(0,os.environ['WR_NIFLY'])
from pyn.pynifly import *
from shader import lighting
from bgsm import generate
from PIL import Image,ImageFont,ImageDraw
def display(i,title,tag):
 name='panel'+str(i)
 im=Image.new('RGB',(1024,748),(5,16,17));d=ImageDraw.Draw(im)
 if i:
  for x in range(0,1024,46):
   d.line((x,0,x,748),'#11322d');d.line((0,x,1024,x),'#11322d')
  d.rounded_rectangle((24,24,1000,724),18,outline='#478a72',width=4)
  for y,size,msg in [(119,45,'WFS   /   TAC-05                         II III'),(348,99,title),(486,43,tag),(637,30,'FIRE SUPPORT      •      SECURE CHANNEL  06')]:
   d.text((512,y),msg,font=ImageFont.truetype(os.environ.get('WFS_FONT','malgunbd.ttf'),size),anchor='mm',fill='#87ffcb')
  for y in range(0,748,6):d.line((0,y,1024,y),'#104632')
 for slot,a in [('d',im),('g',im),('n',Image.new('RGB',(16,16),(128,128,255))),('s',Image.new('RGB',(16,16),(20,35,0)))]:
  a.convert('RGBA').save('Data/Textures/WFS502/'+name+'_'+slot+'.dds')
 im.save('private/'+name+'.png')
 generate(name,name,.14,.32,0,True,bool(i))
for i,p in enumerate([('',''),('WFS','TACTICAL TERMINAL'),('전술 지원 연결 중','CONNECTING'),('포격 개시','FIRE SUPPORT AUTHORIZED'),('TACTICAL FEED','LINK ESTABLISHED')]):display(i,*p)
anchors,parts=json.loads(Path('model.json').read_text())
manual='--manual' in sys.argv
if manual:
 import shutil
 shutil.copytree('Data/Materials/WFS502','private/Data/Materials/WFS502',dirs_exist_ok=True)
dest=Path('private/Data/Meshes/Weapons/WFS/1stPersonTerminal.nif' if manual else 'Data/Meshes/Weapons/WFS/Terminal.nif').absolute();dest.parent.mkdir(parents=True,exist_ok=True)
f=NifFile();f.initialize('FO4',str(dest),root_name='WEAPON' if manual else 'WFS_Weapon');f.root.flags=14
def node(name,parent,p=(0,0,0),hidden=False):
 t=TransformBuf();t.set_identity();t.translation[:]=list(p)
 if manual and name=='WFS_Terminal_Root':
  # Grip center at the weapon pivot. Fixed asset transform, no runtime IK.
  import math
  c,s=math.cos(math.radians(65)),math.sin(math.radians(65))
  for j,row in enumerate(((c,-s,0),(s,c,0),(0,0,1))):t.rotation[j][:]=row
  t.translation[:]=[8.33*c,8.33*s,0]
 n=f.add_node(name,t,parent);n.flags=15 if hidden else 14;return n
root=node('WFS_Terminal_Root',f.root,hidden=False)
for name,p in anchors.items():
 n=node(name,root,[x*.07 for x in p])
 if name=='WFS_PDA_Dial':dial=n
for key,(v,ts,u,n) in parts.items():
 name,k=key.split();screen=name=='WFS_PDA_Screen'
 for i in range(5 if screen else 1):
  prop=NiShapeBuf();prop.bufType=PynBufferTypes.BSTriShapeBufType;prop.flags=14
  par=dial if name[8:] in ['Knurl','Drum','Cap','Index'] else root
  if screen:par=node('WFS_LCD'+str(i),root,hidden=i>0)
  sh=f.createShapeFromData(name+(str(i) if screen else ''),list(map(tuple,v)),list(map(tuple,ts)),[(x,1-y) for x,y in u],list(map(tuple,n)),props=prop,parent=par)
  lighting(f,sh,'panel'+str(i) if screen else k,skinned=False)
f.save()
a=NifFile(str(dest));assert len(a.shapes)==15 and not (a.nodes[root.name].flags&1)
assert all((Path('Data')/x.shader.name).is_file() and len(x.verts)<65535 for x in a.shapes)
assert sum(not(a.nodes['WFS_LCD'+str(i)].flags&1) for i in range(5))==1
print('PASS FO4',a.root.name,len(a.shapes),sum(len(x.tris) for x in a.shapes))

