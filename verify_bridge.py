"""Structural and semantic smoke test. Does not run the Bethesda VM."""
import struct,io,json
from pathlib import Path
esp=Path('WFS_Support.esp').read_bytes()
pos=24+int.from_bytes(esp[4:8],'little')
assert esp[:4]==b'TES4' and int.from_bytes(esp[8:12],'little')==512
records={}
while pos<len(esp):
 group,size,label=struct.unpack_from('<4sI4s',esp,pos)
 assert group==b'GRUP'
 k=pos+24
 while k<pos+size:
  tag,n,flags,fid=struct.unpack_from('<4sIII',esp,k)
  assert tag==label and fid>>24==1 and fid not in records
  records[fid]=esp[k+24:k+24+n];k+=24+n
 assert k==pos+size
 pos+=size
assert len(records)==131 and b'Flight304.nif' in records[0x1000809]
assert struct.unpack_from('<II',esp,34)==(len(records)+5,(max(records)&0xffffff)+1)
for fid,body in records.items():
 if fid<0x1000810 or fid>=0x1000900:continue
 name=body[6:].split(b'\0')[0].removeprefix(b'WFS301_')
 quest=records[0x100080b if name.startswith(b"G") and name!=b"Go" else 0x1000807 if name.startswith(b'Rocket') else 0x1000805]
 assert struct.pack('<H',len(name))+name+struct.pack('<BBHHI',1,1,0,65535,fid) in quest,name
for fid,damage,radius in [(0x1000802,200,1000),(0x1000803,240,165)]:
 data=records[fid].split(b'DATA')[1][2:]
 assert len(data)==84 and struct.unpack_from('<3f',data,28)==(damage,0,radius)
assert b'LS_VertibirdFlying.nif' in records[0x1000804]
assert b'WFSWorld' in records[0x1000805]
assert Path('WFS_Support.seq').read_bytes()==struct.pack('<IIII',0x1000801,0x1000805,0x1000807,0x100080b)
assert b'Rocket01Projectile.nif' in records[0x1000806]
assert records[0x1000808].endswith(b'DATA'+struct.pack('<H',84)+bytes(84))
assert pos==len(esp)
f=io.BytesIO(Path('WFSWorkshopCheck.pex').read_bytes())
def read(fmt):return struct.unpack('<'+fmt,f.read(struct.calcsize('<'+fmt)))[0]
def st():return f.read(read('H')).decode()
assert read('I')==0xfa57c0de and read('H')==0x0903 and read('H')==2
read('Q');st();st();st()
strings=[st() for _ in range(read('H'))]
def key():return strings[read('H')]
assert read('B')==read('H')==0 and read('H')==1 and key()=='WFSWorkshopCheck'
assert len(f.getvalue())-f.tell()==read('I')
assert key()=='Quest' and key()=='' and read('B')==read('I')==0 and key()=='' and read('H')==0
props={}
for _ in range(read('H')):
 name=key();props[name]=key();assert read('I')==read('H')==0
for _ in range(read('H')):
 name=key();assert key()==props['::'+name+'_var'] and key()=='' and read('I')==0 and read('B')==7 and key()=='::'+name+'_var'
assert read('H')==1 and key()=='' and read('H')==2
def val():
 t=read('B')
 return {0:lambda:None,1:key,3:lambda:read('i'),4:lambda:read('f')}[t]()
def parse(event):
 assert key()==event and key()=='None' and key()=='' and read('I')==read('B')==0
 for _ in range(2):
  for j in range(read('H')):key();key()
 ops=[]
 for j in range(read('H')):
  op=read('B')
  args=[val() for _ in range({3:3,13:2,14:2,15:3,16:3,21:2,22:2,23:3,25:3,26:1,28:3,31:2,32:3}[op])]
  if op in (23,25):args.extend([val() for _ in range(val())])
  ops.append((op,*args))
 return ops
assert parse('OnQuestInit')[0][1]=='StartTimer'
ops=parse('OnTimer')
assert not f.read()
def simulate(sites,ticket=-3):
 v={'::Piece_var':0x18863a,'::Gate_var':ticket}
 def get(k):return v.get(k,k)
 pc=0
 for _ in range(5000):
  op,*a=ops[pc];pc+=1
  if op==26: return v['::Gate_var']
  x,y=a[:2]
  if op in (21,22):
   if bool(get(x))==(op==21):pc+=y-1
  elif op==28:v[a[2]]=sites if x=='Workshops' else get(y)[0]
  elif op==31:v[x]=len(get(y))
  elif op==32:v[x]=get(y)[get(a[2])]
  elif op==3:v[x]=get(y)-get(a[2])
  elif op==16:v[x]=get(y)<get(a[2])
  elif op==15:v[x]=get(y)==get(a[2])
  elif op in (13,14):v[x]=get(y)
  elif op in (23,25):
   z=a[2]
   if x=='GetValue':v[z]=get(y)
   elif x=='SetValue':v[y]=get(a[3])
   elif op==25 and x=='Game' and y=='GetForm':v[z]=0x336
   elif x=='GetWorkshopResourceObjects':v[z]=get(y)[1]
   elif x=='GetBaseObject':v[z]=get(y)[0]
   elif x=='IsDisabled':v[z]=get(y)[1]
   elif x=='IsDeleted':v[z]=get(y)[2]
   else:assert x=='StartTimer'
 raise AssertionError('handler did not finish')
gun=(0x18863a,False,False)
sites=[(False,[gun]),(True,[None,(1,False,False),(gun[0],True,False),(gun[0],False,True)])]
assert simulate([])==simulate(sites)==0
sites[1][1].append(gun)
assert simulate(sites)==1
sites[1][1].pop()
assert simulate(sites)==0
assert simulate(sites,1)==1
folder=Path('MCM/Config/WastelandFireSupport')
ids=[x['id'].split(':')[0] for x in json.loads((folder/'config.json').read_text(encoding='utf8'))['content'] if 'id'in x]
assert len(set(ids))==len(ids)==162 and sorted(ids)==sorted(x.split('=')[0] for x in (folder/'settings.ini').read_text().splitlines() if '=' in x)
print('PASS light plugin records, PEX decode and mock timer, ownership, construction, removal, disabled/deleted, 162 MCM fields')
