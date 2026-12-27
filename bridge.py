"""WFS-only Fallout 4 light plugin and quest bytecode. No game files required."""
from pathlib import Path
import struct
def pack(fmt,*args):return struct.pack('<'+fmt,*args)
def h(x):return pack('H',x)
def u(x):return pack('I',x)
def s(x):return h(len(x))+x.encode()
def sub(k,b):return k.encode()+h(len(b))+b
def ed(n):return sub('EDID',n.encode()+b'\0')
def rec(k,id,b,flags=0):
 return k.encode()+pack('IIIII',len(b),flags,id,0,131)+b
def group(k,id,b):
 item=rec(k,id,b)
 return b'GRUP'+u(24+len(item))+k.encode()+u(0)*3+item
script='WFSWorkshopCheck'
props=[('ParentQuest','WorkshopParentScript',0x2058e),('Piece','Form',0x18863a),
       ('Gate','GlobalVariable',0x01000800),('Resource','ActorValue',0x129a8c)]
vm=pack('HHH',6,2,1)+s(script)+bytes([0])+h(len(props))
for name,_,form in props:vm+=s(name)+pack('BBHHI',1,1,0,65535,form)
header=sub('HEDR',pack('fII',1.,7,0x804))+sub('CNAM',b'WFS\0')+sub('MAST',b'Fallout4.esm\0')+sub('DATA',bytes(8))
# Light-flagged ESP. All new records. Only references to Fallout4.esm.
esp=rec('TES4',0,header,0x200)
esp+=group('GLOB',0x01000800,ed('WFS030_BatterySignal')+sub('FLTV',pack('f',0.)))
# Standalone WFS effect, references installed mortar model, light, sounds and impact.
effect=ed('WFS030_Impact')+sub('OBND',bytes(12))+sub('MODL',b'ammo\\largemortar\\ArtilleryStrikeExplosion.nif\0')
effect+=sub('MNAM',u(0x85942))
effect+=sub('DATA',pack('6I6fII',0x23d3a,0x628f6,0,0x1f5b0,0x2498f1,0,2000.,200.,0.,1000.,10000.,.3,121,3)+bytes(28))
gun=ed('WFS300_Strafe')+sub('OBND',bytes(12))+sub('MODL',b'effects\\fxemptyexplosion01.nif\0')
gun+=sub('DATA',pack('6I6fII',0,0,0,0,0,0,30.,240.,0.,165.,0.,.3,121,3)+bytes(28))
effects=rec('EXPL',0x01000802,effect)+rec('EXPL',0x01000803,gun)
esp+=b'GRUP'+u(24+len(effects))+b'EXPL'+u(0)*3+effects
quest=ed('WFS030_WorkshopMonitor')+sub('VMAD',vm)+sub('DNAM',pack('HBBII',0x11,25,0,0,0))+sub('NEXT',b'')+sub('ANAM',u(0))
esp+=group('QUST',0x01000801,quest)
Path('WFS_Support.esp').write_bytes(esp)
Path('WFS_Support.seq').write_bytes(u(0x01000801))

# Small assembler for the two event handlers below (FO4 PEX 3.9).
pool=[]
def idx(v):
 if v not in pool:pool.append(v)
 return h(pool.index(v))
def value(v):
 if v is None:return bytes(1)
 if isinstance(v,bool):return bytes([5,int(v)])
 if isinstance(v,str):return b'\1'+idx(v)
 if isinstance(v,float):return b'\4'+pack('f',v)
 return b'\3'+pack('i',v)
def table(items):return h(len(items))+b''.join(idx(k)+idx(t) for k,t in items)
def handler(name,args,locals_,ins):
 pos={};ops=[]
 for op in ins:
  if isinstance(op,str):pos[op]=len(ops)
  else:ops.append(op)
 body=idx(name)+idx('None')+idx('')+u(0)+bytes(1)+table(args)+table(locals_)+h(len(ops))
 for i,(code,*args) in enumerate(ops):
  if code in (20,21,22):args[-1]=pos[args[-1]]-i
  if code in (23,25):args.insert(3,len(args)-3)
  body+=bytes([code])+b''.join(value(a) for a in args)
 return body
def var(k):return '::'+k+'_var'
idx(script);idx('')
variables=h(len(props));properties=h(len(props))
for name,t,_ in props:
 variables+=idx(var(name))+idx(t)+u(0)+bytes(2)
 properties+=idx(name)+idx(t)+idx('')+u(0)+bytes([7])+idx(var(name))
void='::nonevar'
again=(23,'StartTimer','self',void,.65,1)
first=handler('OnQuestInit',[],[(void,'None')],[again,(26,None)])
gate=var('Gate')
# Negative request number from WFS. Return 1 only for a live base-game
# artillery reference at a player-owned workshop. No changes to workshops.
timer=handler('OnTimer',[('aiTimerID','Int')],[(void,'None'),('ticket','Float'),('current','Float'),('ok','Bool'),
 ('sites','WorkshopScript[]'),('site','WorkshopScript'),('refs','ObjectReference[]'),('ref','ObjectReference'),
 ('av','ActorValue'),('baseForm','Form'),('i','Int'),('j','Int'),('result','Float')],[
 (23,'GetValue',gate,'ticket'),(16,'ok','ticket',0.),(22,'ok','finish'),
 (13,'result',0.),(28,'Workshops',var('ParentQuest'),'sites'),(14,'ok','sites'),(22,'ok','publish'),
 # The vanilla gun has resource AV 0x336. Use the general workshop resource AV if unavailable.
 (25,'Game','GetForm','baseForm',0x336),(14,'av','baseForm'),(14,'ok','av'),(21,'ok','haveAV'),
 (13,'av',var('Resource')),'haveAV',
 (31,'i','sites'),'outer',(3,'i','i',1),(16,'ok','i',0),(21,'ok','publish'),
 (32,'site','sites','i'),(14,'ok','site'),(22,'ok','outer'),(28,'OwnedByPlayer','site','ok'),(22,'ok','outer'),
 (23,'GetWorkshopResourceObjects','site','refs','av',0),(14,'ok','refs'),(22,'ok','outer'),
 (31,'j','refs'),'inner',(3,'j','j',1),(16,'ok','j',0),(21,'ok','outer'),
 (32,'ref','refs','j'),(14,'ok','ref'),(22,'ok','inner'),(23,'GetBaseObject','ref','baseForm'),
 (15,'ok','baseForm',var('Piece')),(22,'ok','inner'),
 (23,'IsDisabled','ref','ok'),(21,'ok','inner'),(23,'IsDeleted','ref','ok'),(21,'ok','inner'),
 (13,'result',1.),'publish',(23,'GetValue',gate,'current'),(15,'ok','current','ticket'),(22,'ok','finish'),
 (23,'SetValue',gate,void,'result'),'finish',again,(26,None)])
obj=idx('Quest')+idx('')+bytes(1)+u(0)+idx('')+h(0)+variables+properties+h(1)+idx('')+h(2)+first+timer
objects=h(1)+idx(script)+u(len(obj)+4)+obj
pex=pack('IBBHQ',0xFA57C0DE,3,9,2,0)+s(script+'.psc')+s('WFS')+s('build')
pex+=h(len(pool))+b''.join(map(s,pool))+bytes(1)+h(0)+objects
Path(script+'.pex').write_bytes(pex)
exec(Path('world_quest.py').read_text('utf-8-sig'))
