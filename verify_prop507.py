"""Decode emitted bytes, simulate Papyrus natives. Does not start the engine."""
from pathlib import Path
import io,struct
base=0x1000800
blob=Path('WFS_Terminal.esp').read_bytes()
assert blob[:4]==b'TES4' and blob[8:12]==struct.pack('<I',512)
pos=24+int.from_bytes(blob[4:8],'little');records={}
while pos<len(blob):
 sig,n,kind=struct.unpack_from('<4sI4s',blob,pos);assert sig==b'GRUP';j=pos+24
 while j<pos+n:
  k,l,flags,fid=struct.unpack_from('<4sIII',blob,j);assert k==kind and fid not in records
  records[fid]=blob[j+24:j+24+l];j+=24+l
  if k==b'WEAP':assert flags==0x40000000
 assert j==pos+n;pos=j
assert set(records)==set(range(base,base+11))
w=records[base];assert w.count(b'Weapons\\WFS\\Terminal.nif')==2 and b'WFS_TacticalTerminal' in w
d=w.split(b'DNAM')[1][2:];assert len(d)==132 and not any(d[59:73]) and not any(d[77:93])
for i,k in enumerate('Activate Slow Hold'.split()):
 p=records[base+2+i].split(b'GNAM')[1][2:-1].decode()
 assert p.endswith(k+'.hkx') and p.startswith('Animations\\WFS\\')
assert Path('WFS_Terminal.seq').read_bytes()==struct.pack('<I',base+10)
# Share the existing decoder, independently from the writer.
src=Path('verify_bridge.py').read_text()
part=src[src.index('f=io.BytesIO'):src.index('def simulate')]
exec(part.replace('WFSWorkshopCheck','WFSProp507').replace('4:lambda:',"5:lambda:bool(read('B')),4:lambda:").replace('{3:3,','{1:3,5:3,20:1,3:3,'))
assert all(0<=i+a[-1]<len(ops) for i,(op,*a) in enumerate(ops) if op in (20,21,22))
def simulate(duplicates=1,drawn=True,mode=2,cancel=10,fail='',dead=999):
 v={k:k[2:-4] if k.startswith('::') else 0 for k in props}
 v.update(old=None,owned=False)
 g=dict(Request=81.,Pulse=0.,Mode=float(mode),Replay=0.,Status=0.)
 old=(0xfe0c048f-2**32) if duplicates else None
 equipped=old;out=drawn;inv={old:duplicates,'Prop':0};started=0;added=0
 def get(x):return v.get(x,x)
 statuses=[];clips=[]
 for t in range(115):
  statuses.append(g['Status'])
  if g['Status']==15 and fail!='timeout':
   g['Mode']=float(old>>16);g['Replay']=float(65536+(old&65535)+(fail=='wrong'))
  elif g['Status']==16:g['Mode']=float(mode);g['Replay']=0.
  if fail in ('replay','settled') and t==12:
   assert (g['Status']==13 and not clips) if fail=='settled' else (g['Status']==1 and clips==['Hold'])
   g['Mode']=4.;g['Replay']=1.
  if t==cancel:g['Request']=0.
  if g['Status']==-2:
   assert fail=='retry'
   g['Request']=-1.
  
  if fail!='stall' or t<8:g['Pulse']+=1
  pc=0
  for _ in range(250):
   op,*a=ops[pc];pc+=1
   if op==26:break
   if op==20:pc+=a[0]-1
   elif op in (21,22):
    if bool(get(a[0]))==(op==21):pc+=a[1]-1
   elif op==1:v[a[0]]=get(a[1])+get(a[2])
   elif op==3:v[a[0]]=get(a[1])-get(a[2])
   elif op==5:v[a[0]]=get(a[1])*get(a[2])
   elif op==13:v[a[0]]=get(a[1])
   elif op==14:v[a[0]]=(bool if a[0]=='ok' else int if a[0] in ('hi','lo') else lambda t:t)(get(a[1]))
   elif op==15:v[a[0]]=get(a[1])==get(a[2])
   elif op==25:assert a[:2]==['Game','GetPlayer'];v[a[2]]='player'
   elif op==23:
    method,obj,dest,*args=a;obj=get(obj);args=list(map(get,args))
    if method=='GetValue':v[dest]=g[obj]
    elif method=='SetValue':
     g[obj]=args[0]
     if obj=='Status':statuses.append(args[0])
    elif method=='IsDead':v[dest]=t>=dead
    elif method=='IsSprinting':v[dest]=fail=='sprint'
    elif method=='GetFormID':v[dest]=obj
    elif method=='GetItemCount':v[dest]=0 if args[0]==old and fail in ('zero','wrong','timeout') else inv[args[0]]
    elif method=='GetEquippedWeapon':v[dest]=equipped
    elif method=='IsWeaponDrawn':v[dest]=out
    elif method=='AddItem':assert args==['Prop',1,True];inv['Prop']+=int(fail!='missing');added+=1
    elif method=='EquipItem':
     if fail=='retry' and args[0]==old and t<40:pass
     elif fail!='equip' or args[0]!='Prop':equipped=args[0]
    elif method=='DrawWeapon':out=True
    elif method=='PlayIdle':
     clips.append(args[0]);assert args[0]=={3:'Hold',4:'Activate',5:'Activate',6:'Slow'}[g['Mode']];started+=1;v[dest]=fail!='idle'
    elif method=='UnequipItem':assert equipped=='Prop';equipped=None
    elif method=='RemoveItem':assert args[0]=='Prop';inv['Prop']-=1
    elif method=='PlayIdleAction':assert args[0]=='Stow';out=False;v[dest]=True
    else:assert method=='StartTimer',method
   else:raise Exception(op)
  else:raise AssertionError('loop')
  if t>0 and g['Request']==g['Status']==0 and v['step']==0:break
 assert g['Status']==g['Request']==inv['Prop']==0 and inv[old]==duplicates and equipped==old and out==drawn,(v,g)
 assert added<=1 and started<=1+int(fail=='replay')
 if fail=='wrong':assert -19 in statuses and added==0
 if fail=='timeout':assert added==0
 if fail=='zero' and cancel>=14:assert added==1 and 16 in statuses and 13 in statuses
 if fail=='settled':assert clips==['Activate'] and statuses.index(13)<statuses.index(14)<statuses.index(1)
 if fail=='replay':assert clips==['Hold','Activate'] and all(x in statuses for x in (2,10,11,12,1))
 if fail in ('missing','sprint','idle','stall'):assert {'sprint':-12,'missing':-15,'idle':-17,'stall':-10}[fail] in statuses
 if duplicates>1 and cancel>4:assert -14 in statuses
 if duplicates>1:assert added==0
 if not fail and duplicates<=1 and cancel>8 and dead>8:assert started==int(mode>2)
for m in range(1,7):
 for count in (0,1,2):
  for drawn in (True,False):
   for stop in range(1,16):simulate(count,drawn,m,stop)
for err in ('stall','idle','equip'):simulate(mode=4,fail=err,cancel=80 if err=='stall' else 13)
simulate(dead=6)
simulate(fail='retry')
simulate(mode=3,fail='replay',cancel=18)
for drawn514 in (False,True):simulate(mode=2,drawn=drawn514,fail='settled',cancel=20)
simulate(fail='sprint')
simulate(fail='missing')
for stop in range(1,21):simulate(fail='zero',cancel=stop)
simulate(fail='wrong',cancel=16)
simulate(fail='timeout',cancel=16)
print('PASS 572 equipment VM simulations, 11 records, IDLE links, unique-stack guard, no original deletion')



