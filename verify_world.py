"""Read generated PEX bytecode and execute against a small native-call test double."""
import io,struct
from pathlib import Path
from verify_bridge import records
buf=io.BytesIO(Path('WFSWorld.pex').read_bytes())
def read(fmt):return struct.unpack('<'+fmt,buf.read(struct.calcsize('<'+fmt)))[0]
def string():return buf.read(read('H')).decode()
assert read('I')==0xfa57c0de and read('H')==0x903 and read('H')==2
read('Q');string();string();string()
pool=[string() for _ in range(read('H'))]
def key():return pool[read('H')]
assert not read('B') and not read('H') and read('H')==1 and key()=='WFSWorld'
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
  op=read('B');args=[arg() for i in range({1:3,2:3,5:3,13:2,14:2,15:3,16:3,20:1,21:2,22:2,23:3,25:3,26:1}[op])]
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
  elif op in (1,2,5,15,16):
   b,c=val(y),val(rest[0]);v[x]={1:lambda:b+c,2:lambda:b+c,5:lambda:b*c,15:lambda:b==c,16:lambda:b<c}[op]()
  else:
   z=rest[0];args=list(map(val,rest[1:]));r=val(y);calls.append(x)
   if op==25:
    if y=='GetPlayer':v[z]='player'
    elif args[0]==0x1000809:v[z]='Animated'
    else:assert y=='GetForm' and args[0]&0xffffffff==0xff001234;v[z]='actor'
   elif x=='GetValue':v[z]=hp if r=='actor' else g.get(r,0)
   elif x=='SetValue':g[r]=args[0]
   elif x=='GetFormID':v[z]=0x1000804
   elif x=='PlaceAtMe':
    assert args==['Animated' if g['Angle']>=360 else 'Aircraft',1,False,True,True]
    v[z]=None if fail else {'id':len(refs)}
    if not fail:refs.append(v[z])
   elif x=='SetPosition':r['pos']=args
   elif x=='SetAngle':r['yaw']=args[-1]
   elif x=='EnableNoWait':r['enabled']=True
   elif x=='DisableNoWait':r['enabled']=False
   elif x=='Delete':assert not r['enabled'];r['deleted']=True
   elif x=='Is3DLoaded':v[z]=loaded
   elif x=='IsDeleted':v[z]=False if r=='actor' else r.get('deleted',False)
   elif x.startswith('GetPosition'):v[z]=r['pos']['XYZ'.index(x[-1])]
   elif x=='TranslateTo':assert args[5]==r['yaw'] and 0<=args[5]<360;r['pos']=args[:3]
   elif x=='IsHostileToActor':v[z]=True
   elif x in ('IsEssential','IsProtected','IsChild','IsBleedingOut','IsPlayerTeammate','IsDisabled','IsInvulnerable'):v[z]=False
   elif x=='GetBaseObject':v[z]='base'
   elif x=='DamageValue':assert args==['Health',40]
   elif x=='Kill':assert args==['player']
   elif x=='IsDead':v[z]=hp<=0
   else:assert x in ('StopTranslation','StartTimer')
 raise AssertionError('loop')
for n in [1,3]:
 g.update(Command=n,Count=n,Angle=450 if n==3 else 90,Speed=560,Go=0)
 for j in range(n):g.update({'X'+str(j):j*900,'EndX'+str(j):2000+j*900})
 loaded=False;run();assert g['Status']==-2 and len(refs)==n
 loaded=True;run();assert all(r['yaw']==90 for r in refs);assert g['Status']==n and not calls.count('TranslateTo')
 g['Go']=n;run();run();assert calls.count('TranslateTo')==n and g['ReadX']==2000
 g['Command']=0;run();run();assert g['Released']==n and calls.count('Delete')==n and all(r['deleted'] for r in refs)
 refs.clear();calls.clear()
fail=True;g['Command']=4;run();assert g['Status']==-1 and g['Command']==0
fail=False;g['Command']=5;run()
for _ in range(65):run()
assert g['Status']==-3 and all(r['deleted'] for r in refs)
g.update(Combat=99,State0=1,High0=-256,Low0=0x1234);run()
assert g['Before0']==112 and g['State0']==2
g.update(State0=5,FallbackPower=40);run();assert g['State0']==6 and calls.count('DamageValue')==1
g.update(State0=5,FallbackPower=120);run();assert g['State0']==6 and calls.count('Kill')==1
hp=89;g.update(State0=5);run();assert g['State0']==7 and calls.count('Kill')==1
hp=0;g['State0']=3;run()
assert g['After0']==0 and g['Dead0']==1 and g['State0']==4
print('PASS decoded WFSWorld PEX jumps, 1/3 spawn, 3D gate, move, cleanup, failure, watchdog, signed FormID and HP handshake')
