"""FO4 native IDLEs and private temporary prop. Reuse the WFS PEX 3.9 assembler."""
from pathlib import Path
import os
os.chdir(Path(__file__).resolve().parent)
b=Path('bridge.py').read_text(encoding='utf-8-sig')
exec(b[:b.index("script=")]+b[b.index("pool=[]"):b.index("idx(script);")])
def groups(k,records):
 data=b''.join(rec(k,i,v,f) for i,v,f in records)
 return b'GRUP'+u(len(data)+24)+k.encode()+u(0)*3+data
def string(k,v):return sub(k,v.encode()+b'\0')
base=0x1000800
# Right hand equip slot, melee motion tags. No ammo, projectiles, damage, value, OMODs or leveled lists.
data=bytearray(132)
for off,x in [(4,1.),(8,1.),(12,.8),(32,-1.),(106,1.),(128,3.402823466e38)]:struct.pack_into('<f',data,off,x)
data[49]=1;data[54]=1
model=r'Weapons\WFS\Terminal.nif'
weap=ed('WFS_TacticalTerminal')+sub('OBND',pack('6h',-10,-2,-6,9,2,8))+string('FULL','WFS Tactical Terminal')+string('MODL',model)+sub('ETYP',u(0x13f42))
weap+=sub('KSIZ',u(3))+sub('KWDA',pack('III',0x4a0a4,0x2b4b7,base+1))+sub('DESC',b'\0')+sub('STOP',b'')+string('MOD4',model)+sub('DNAM',data)
ids=['Activate','Slow','Hold']
idles=[]
for i,k in enumerate(ids):
 name='WFS_Terminal_'+k
 idle=ed(name)+string('DNAM',r'actors\Character\_1stPerson\Behaviors\RootBehavior.hkx')+string('ENAM','dyn_ActivationAllowMovement')+sub('ANAM',bytes(8))+sub('DATA',bytes([0,0,1,0,0,0]))+string('GNAM','Animations\\WFS\\'+name+'.hkx')
 idles.append((base+2+i,idle,0))
keys=['Request','Status','Pulse','Mode','Replay']
script='WFSProp507'
props=[('Prop','Weapon',base),('Stow','Action',0x46baf)]+[(k,'Idle',base+2+i) for i,k in enumerate(ids)]+[(k,'GlobalVariable',base+5+i) for i,k in enumerate(keys)]
vm=pack('HHH',6,2,1)+s(script)+bytes(1)+h(len(props))
for name,_,form in props:vm+=s(name)+pack('BBHHI',1,1,0,65535,form)
quest=ed('WFS507_Equipment')+sub('VMAD',vm)+sub('DNAM',pack('HBBII',0x11,25,0,0,0))+sub('NEXT',b'')+sub('ANAM',u(0))
esp=rec('TES4',0,sub('HEDR',pack('fII',1.,16,0x80b))+string('CNAM','WFS')+string('MAST','Fallout4.esm')+sub('DATA',bytes(8)),0x200)
esp+=group('KYWD',base+1,ed('WFS_NonCombatTerminal'))+groups('GLOB',[(base+5+i,ed('WFS507_'+k)+sub('FLTV',bytes(4)),0) for i,k in enumerate(keys)])
esp+=groups('WEAP',[(base,weap,0x40000000)])+groups('IDLE',idles)+group('QUST',base+10,quest)
Path('WFS_Terminal.esp').write_bytes(esp);Path('WFS_Terminal.seq').write_bytes(u(base+10))
idx(script);idx('')
persist=[('old','Weapon'),('drawn','Bool'),('owned','Bool'),('token','Float'),('beat','Float'),('stale','Int'),('step','Int'),('ticks','Int'),('nativeUnique','Bool')]
variables=h(len(props)+len(persist));properties=h(len(props))
for name,t,_ in props:
 variables+=idx(var(name))+idx(t)+u(0)+bytes(2)
 properties+=idx(name)+idx(t)+idx('')+u(0)+bytes([7])+idx(var(name))
for name,t in persist:variables+=idx(name)+idx(t)+u(0)+bytes(2)
void='::nonevar';prop=var('Prop')
def call(name,out,*args):return (23,name,'pl',out,*args)
def get(k,dst):return (23,'GetValue',var(k),dst)
def put(k,v):return (23,'SetValue',var(k),void,v)
def status(v):return put('Status',float(v))
def eq(a,b):return (15,'ok',a,b)
def yes(t):return (21,'ok',t)
def no(t):return (22,'ok',t)
def go(t):return (20,t)
def setv(k,v):return (13,k,v)
def count(x):return call('GetItemCount','num',x)
def equipped():return call('GetEquippedWeapon','nowW',0)
def start(t):return (23,'StartTimer','self',void,t,1)
first=handler('OnQuestInit',[],[(void,'None')],[start(.25),(26,None)])
ops=[
 get('Request','req'),eq('step',0),no('live'),eq('req',0.),yes('sleep'),
 setv('nativeUnique',False),setv('token','req'),get('Pulse','beat'),setv('stale',0),setv('step',1),status(2),go('next'),
 'live',(25,'Game','GetPlayer','pl'),(14,'ok','pl'),no('next'),
 eq('step',7),no('regular'),eq('req',-1.),no('sleep'),go('recover'),
 'regular',eq('step',6),yes('verify'),eq('step',5),no('active'),eq('req','token'),no('recover'),(1,'ticks','ticks',1),eq('ticks',12),yes('recover'),go('next'),'active',
 eq('token','req'),no('recover'),get('Pulse','ping'),eq('ping','beat'),no('fresh'),
 (1,'stale','stale',1),eq('stale',28),yes('watchdog'),go('next'),
 'fresh',setv('beat','ping'),setv('stale',0),call('IsDead','ok'),yes('dead'),
 eq('step',10),yes('proof'),eq('step',11),yes('proofAck'),eq('step',1),no('loaded'),call('IsSprinting','ok'),yes('sprint'),
 count(prop),eq('num',0),no('exists'),equipped(),setv('old','nowW'),call('IsWeaponDrawn','drawn'),
 (14,'ok','old'),no('add'),(14,'asForm','old'),count('asForm'),eq('num',0),yes('wantProof'),eq('num',1),no('ambiguous'),go('add'),
 'wantProof',setv('step',10),status(15),go('next'),
 'proof',get('Replay','val'),eq('val',0.),yes('next'),get('Mode','check'),
 (14,'hi','check'),(14,'lo','val'),(3,'lo','lo',65536),(5,'fid','hi',65536),(1,'fid','fid','lo'),
 (14,'asForm','old'),(23,'GetFormID','asForm','num'),eq('num','fid'),no('wrongForm'),
 setv('step',11),status(16),go('next'),
 'proofAck',get('Replay','val'),eq('val',0.),no('next'),equipped(),eq('nowW','old'),no('changed'),
 count(prop),eq('num',0),no('exists'),setv('nativeUnique',True),
 'add',get('Request','check'),eq('token','check'),no('recover'),
 setv('owned',True),setv('step',9),call('AddItem',void,prop,1,True),go('next'),'countAdded',
 count(prop),eq('num',1),no('missing'),status(10),setv('step',8),go('next'),
 'dispatch',equipped(),eq('nowW','old'),no('changed'),setv('step',2),status(11),
 call('EquipItem',void,prop,False,True),setv('ticks',0),go('next'),
 'loaded',eq('step',9),yes('countAdded'),eq('step',8),yes('dispatch'),eq('step',2),no('playing'),equipped(),eq('nowW',prop),no('next'),status(12),get('Mode','val'),eq('val',1.),yes('static'),
 call('IsWeaponDrawn','ok'),yes('settle'),eq('ticks',-1),yes('next'),call('DrawWeapon',void),setv('ticks',-1),go('next'),
 'settle',(1,'ticks','ticks',1),eq('ticks',2),no('next'),get('Mode','val'),eq('val',2.),yes('static'),go('play'),'static',setv('step',3),status(13),go('next'),
 'playing',equipped(),eq('nowW',prop),no('changed'),get('Replay','val'),eq('val',1.),no('next'),status(14),put('Replay',0.),
 'play',get('Mode','val'),eq('val',3.),yes('hold'),eq('val',6.),yes('slow'),
 call('PlayIdle','ok',var('Activate')),go('played'),
 'slow',call('PlayIdle','ok',var('Slow')),go('played'),
 'hold',call('PlayIdle','ok',var('Hold')),
 'played',no('idleFail'),setv('step',3),status(1),go('next'),
 'watchdog',status(-10),go('error'),'dead',status(-11),go('error'),'sprint',status(-12),go('error'),
 'exists',status(-13),go('error'),'ambiguous',status(-14),go('error'),'missing',status(-15),go('error'),
 'wrongForm',status(-19),go('error'),'changed',status(-16),go('error'),'idleFail',status(-17),'error',setv('ticks',0),setv('step',5),go('next'),
 'recover',(22,'owned','finish'),setv('step',6),setv('ticks',0),status(3),
 equipped(),eq('nowW',prop),no('remove'),call('UnequipItem',void,prop,False,True),
 'remove',count(prop),eq('num',1),no('restore'),call('RemoveItem',void,prop,1,True,None),
 'restore',(14,'ok','old'),no('next'),(14,'asForm','old'),count('asForm'),eq('num',1),yes('canRestore'),eq('num',0),no('next'),(22,'nativeUnique','next'),'canRestore',
 equipped(),(14,'ok','nowW'),no('equipOld'),eq('nowW',prop),no('next'),
 'equipOld',call('EquipItem',void,'asForm',False,True),go('next'),
 'verify',(1,'ticks','ticks',1),eq('ticks',40),yes('lost'),
 count(prop),eq('num',0),no('next'),equipped(),eq('nowW','old'),no('next'),
 call('IsWeaponDrawn','ok'),eq('ok','drawn'),yes('finish'),
 eq('ticks',3),no('next'),(22,'drawn','sheathe'),call('DrawWeapon',void),go('next'),
 'sheathe',call('PlayIdleAction','ok',var('Stow'),None),go('next'),
 'lost',status(-2),put('Request',0.),setv('step',7),go('sleep'),
 'finish',status(0),'reset',setv('step',0),setv('old',None),setv('owned',False),put('Request',0.),
 'sleep',start(.19),(26,None),'next',start(.045),(26,None)]
# Native inventory methods expect Form even when a Weapon was returned.
typed=[]
for inst in ops:
 if isinstance(inst,tuple) and inst[0]==23 and inst[1] in ('GetItemCount','EquipItem','UnequipItem','AddItem','RemoveItem') and inst[4]==prop:
  typed.append((14,'termForm',prop))
  inst=(*inst[:4],'termForm',*inst[5:])
 typed.append(inst)
ops=typed
timer=handler('OnTimer',[('aiTimerID','Int')],[(void,'None'),('pl','Actor'),('asForm','Form'),('termForm','Form'),('hi','Int'),('lo','Int'),('fid','Int'),('nowW','Weapon'),('num','Int'),('ok','Bool')]+[(k,'Float') for k in ['req','val','ping','check']],ops)
obj=idx('Quest')+idx('')+bytes(1)+u(0)+idx('')+h(0)+variables+properties+h(1)+idx('')+h(2)+first+timer
objects=h(1)+idx(script)+u(len(obj)+4)+obj
pex=pack('IBBHQ',0xFA57C0DE,3,9,2,0)+s(script+'.psc')+s('WFS')+s('build')
pex+=h(len(pool))+b''.join(map(s,pool))+bytes(1)+h(0)+objects
Path(script+'.pex').write_bytes(pex)
print('ESP',len(esp),'PEX',len(pex),'instructions',len(ops))

