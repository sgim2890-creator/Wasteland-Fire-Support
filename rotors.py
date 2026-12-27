"""Generate an offline, personal loose mod. Never write into the game or an installed mod."""
from pathlib import Path
import hashlib,io,math,struct,sys,zlib
from zipfile import ZipFile
def pack(fmt,*x):return struct.pack('<'+fmt,*x)
def u(i):return pack('I',i)
def h(i):return pack('H',i)
def strings(items):return b''.join(u(len(x))+x for x in items)
def parse(data):
 b=io.BytesIO(data);b.seek(48)
 def read(k=4):return int.from_bytes(b.read(k),'little')
 n=read();assert read()==130
 for _ in range(4):b.read(read(1))
 prefix=data[:b.tell()]
 types=[b.read(read()) for _ in range(read(2))]
 indices=[read(2) for _ in range(n)]
 sizes=[read() for _ in range(n)]
 count=read();read()
 names=[b.read(read()) for _ in range(count)]
 assert not read()
 blocks=[b.read(k) for k in sizes]
 assert b.read()==u(1)+u(0)
 return prefix,types,indices,names,blocks
def source(archive):
 with archive.open('rb') as f:
  tag,ver,kind,count,offset=struct.unpack('<4sI4sIQ',f.read(24))
  assert tag==b'BTDX' and kind==b'GNRL'
  f.seek(offset)
  for i in range(count):
   path=f.read(int.from_bytes(f.read(2),'little')).lower()
   if path==b'meshes\\loadscreenart\\ls_vertibirdflying.nif':break
  else:raise ValueError('Flight NIF missing')
  f.seek(24+36*i+16)
  start,packed,size=struct.unpack('<QII',f.read(16))
  assert size==845734
  f.seek(start);data=f.read(packed or size)
  if packed:data=zlib.decompress(data)
 if hashlib.sha256(data).hexdigest()!='8b181f95d32b1c80dbf2e36068724db443b369f198c863d4370400933a801063':
  raise ValueError('Unrecognized flight mesh. Keep the static version.')
 return data
def animate(data,rpm=228):
 prefix,types,ids,names,blocks=parse(data)
 types.extend([b'NiTransformController',b'NiTransformInterpolator',b'NiTransformData'])
 def name(s):
  names.append(s.encode());return u(len(names)-1)
 def add(k,b):
  ids.append(types.index(k.encode()));blocks.append(b)
 body=blocks[20]
 verts=[body[118+i*20:138+i*20] for i in range(6008)]
 tris=list(struct.iter_unpack('<3H',body[118+20*6008:]))
 def part(indices,offset,shader):
  lookup={k:i for i,k in enumerate(indices)}
  faces=[t for t in tris if t[0] in lookup]
  vs=[]
  for i in indices:
   vec=struct.unpack_from('<3e',verts[i])
   vs.append(pack('3e',*(x-y for x,y in zip(vec,offset)))+verts[i][6:])
  raw=b''.join(vs)+b''.join(pack('3H',*(lookup[k] for k in t)) for t in faces)
  return body[:92]+u(shader)+body[96:108]+pack('IHI',len(faces),len(vs),len(raw))+raw
 blocks[20]=part([i for i in range(6008) if not 3710<=i<5152],(0,0,0),21)
 blocks[1]=blocks[1][:4]+u(0x83)
 root=blocks[0]
 children=[]
 for side,lo in [(1,3710),(-1,4431)]:
  idx=len(blocks);children.append(u(idx))
  pivot=(-271,side*490,450)
  node=name('WFSRotor'+str(side))+u(0)+u(idx+1)+u(14)+pack('3f',*pivot)+body[28:72]+u(1)+u(idx+4)
  assert len(node)==80
  add('NiNode',node)
  period=60/rpm
  add('NiTransformController',pack('iH4fII',-1,0x48,1,0,0,period,idx,idx+2))
  add('NiTransformInterpolator',u(0xff7fffff)*8+u(idx+3))
  keys=b''.join(pack('5f',period*k/12,math.cos(math.pi*k/12),side*math.sin(math.pi*k/12),0,0) for k in range(13))
  add('NiTransformData',u(13)+u(1)+keys+u(0)*2)
  shape=part(range(lo,lo+721),pivot,idx+5)
  assert struct.unpack_from('<I',shape,108)[0]==756
  add('BSTriShape',name('WFSBlade'+str(side))+shape[4:72]+pack('4f',0,0,0,375)+shape[88:])
  add('BSLightingShaderProperty',blocks[21][:40]+u(idx+6)+blocks[21][44:])
  add('BSShaderTextureSet',blocks[22])
 blocks[0]=root[:76]+u(9)+root[80:]+b''.join(children)
 out=prefix[:48]+u(len(blocks))+prefix[52:]+h(len(types))+strings(types)+b''.join(map(h,ids))
 out+=b''.join(u(len(b)) for b in blocks)+u(len(names))+u(max(map(len,names)))+strings(names)+u(0)
 out+=b''.join(blocks)+u(1)+u(0)
 assert parse(out)[-1]==blocks and len(blocks)==37
 assert sum(struct.unpack_from('<I',blocks[i],108)[0] for i in [20,27,34])==len(tris)
 return out
if __name__=='__main__':
 archive,package,dest=map(Path,sys.argv[1:])
 mesh=animate(source(archive))
 with ZipFile(package) as z:
  esp=z.read('WFS_Support.esp')
  old=rb'LoadScreenArt\LS_VertibirdFlying.nif'
  new=rb'WastelandFireSupport\Vertibird01.nif'
  assert esp.count(old)==1 and len(new)==len(old)
  dest.mkdir(parents=True,exist_ok=False)
  for key in z.namelist():
   path=dest/key
   if not path.resolve().is_relative_to(dest.resolve()):raise ValueError(key)
   path.parent.mkdir(parents=True,exist_ok=True)
   path.write_bytes(esp.replace(old,new) if key=='WFS_Support.esp' else z.read(key))
  path=dest/'Meshes'/new.decode()
  path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(mesh)
 print('PASS personal build, two opposed 228 rpm X tracks, 1512 rotor triangles, 37 NIF blocks',dest)
