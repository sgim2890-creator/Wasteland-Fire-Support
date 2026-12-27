"""Read generated PEX bytecode and execute against a small native-call test double."""
import io,struct
from pathlib import Path
from verify_bridge import records
buf=io.BytesIO(Path('WFSRocket.pex').read_bytes())
def read(fmt):return struct.unpack('<'+fmt,buf.read(struct.calcsize('<'+fmt)))[0]
def string():return buf.read(read('H')).decode()
assert read('I')==0xfa57c0de and read('H')==0x903 and read('H')==2
read('Q');string();string();string()
pool=[string() for _ in range(read('H'))]
def key():return pool[read('H')]
assert not read('B') and not read('H') and read('H')==1 and key()=='WFSRocket'
assert len(buf.getvalue())-buf.tell()==read('I') and key()=='Quest'
assert key()=='' and not read('B') and not read('I') and key()=='' and not read('H')
types={}
for _ in range(read('H')):
 n=key();types[n]=key();assert not read('I') and not read('H')
v={}
for _ in range(read('H')):
 name=key();assert key()==types['::'+name+'_var'] and key()=='' and not read('I') and read('B')==7
 v[key()]=name
assert read('H')==1 and not key() and read('H')==2
def arg():return {0:lambda:None,1:key,3:lambda:read('i'),4:lambda:read('f'),5:lambda:bool(read('B'))}[read('B')]()
for event in ['OnQuestInit','OnTimer']:
 assert key()==event and key()=='None' and not key() and not read('I') and not read('B')
 for _ in range(2):
  for j in range(read('H')):
   k=key();types[k]=key()
 ops=[]
 for _ in range(read('H')):
  op=read('B');args=[arg() for i in range({1:3,5:3,13:2,14:2,15:3,16:3,20:1,21:2,22:2,23:3,25:3,26:1}[op])]
  if op in (23,25):args.extend(arg() for i in range(arg()))
  ops.append((op,*args))
 if event=='OnQuestInit':assert ops[0][1]=='StartTimer'
assert not buf.read()
for i,(op,*a) in enumerate(ops):
 if op in (20,21,22):assert 0<=i+a[-1]<len(ops)
g={};refs=[];calls=[];loaded=True;fail=False;hp=112
def run():
 def val(k):return v.get(k,0) if isinstance(k,str) else k
 pc=0
 for step in range(4000):
  op,*a=ops[pc];pc+=1
  if op==26:return
  if op==20:pc+=a[0]-1;continue
  x,y,*rest=a
  if op in (21,22):
   if bool(val(x))==(op==21):pc+=y-1
  elif op==13:v[x]=val(y)
  elif op==14:v[x]={'Int':int,'Float':float,'Bool':bool}.get(types[x],lambda o:o)(val(y))
  elif op in (1,5,15,16):
   b,c=val(y),val(rest[0]);v[x]={1:lambda:b+c,5:lambda:b*c,15:lambda:b==c,16:lambda:b<c}[op]()
  else:
   z=rest[0];args=list(map(val,rest[1:]));r=val(y);calls.append(x)
   if op==25:
    if y=='GetPlayer':v[z]='player'
    else:assert y=='GetForm' and args[0]&0xffffffff==0xff001234;v[z]='actor'
   elif x=='GetValue':v[z]=hp if r=='actor' else g.get(r,0)
   elif x=='SetValue':g[r]=args[0]
   elif x=='PlaceAtMe':
    assert args==['Missile',1,False,True,True]
    v[z]=None if fail else {'id':len(refs)}
    if not fail:refs.append(v[z])
   elif x=='SetScale':r['size']=args[0]
   elif x=='SetPosition':r['pos']=args
   elif x=='SetAngle':r['yaw']=args[-1]
   elif x=='EnableNoWait':r['enabled']=True
   elif x=='DisableNoWait':r['enabled']=False
   elif x=='Delete':assert not r['enabled'];r['deleted']=True
   elif x=='Is3DLoaded':v[z]=loaded
   elif x=='IsDeleted':v[z]=False if r=='actor' else r.get('deleted',False)
   elif x.startswith('GetPosition'):v[z]=r['pos']['XYZ'.index(x[-1])]
   elif x=='TranslateTo':r['pos']=args[:3]
   elif x=='IsHostileToActor':v[z]=True
   elif x in ('IsEssential','IsProtected','IsChild','IsBleedingOut','IsPlayerTeammate','IsDisabled','IsInvulnerable'):v[z]=False
   elif x=='GetBaseObject':v[z]='base'
   elif x=='DamageValue':assert args==['Health',40]
   elif x=='Kill':assert args==['player']
   elif x=='IsDead':v[z]=hp<=0
   else:assert x in ('StopTranslation','StartTimer')
 raise AssertionError('loop')

for i in range(1,121):
 loaded=False
 g.update(RocketCmd=i,RocketSize=3,RocketBeat=i,RocketX=10,RocketY=20,RocketZ=100)
 run()
 assert g['RocketReady']==-2 and refs[-1]['pos']==[10,20,100] and refs[-1]['size']==3
 loaded=True
 run()
 assert g['RocketReady']==i
 g.update(RocketVM=i,RocketY=40,RocketZ=10)
 run()
 assert refs[-1]['pos']==[10,40,10]
 if i%2:g['RocketCmd']=0
 else:
  for _ in range(120):run()
 run()
 assert refs[-1]['deleted'] and not refs[-1]['enabled']
fail=True
g['RocketCmd']=190
run()
assert g['RocketReady']==-1 and not g['RocketCmd']
assert len(refs)==calls.count('Delete')==120 and not {'DamageValue','Kill','FireWeapon'}.intersection(calls)
print('PASS decoded WFSRocket 120 lifecycles, 3D delay, creation failure, stale command, no damage op')
