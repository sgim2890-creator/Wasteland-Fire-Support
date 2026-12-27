from pathlib import Path
import io,struct
base=0x1000800
test=Path('verify_prop507.py').read_text()
exec(test[test.index("blob="):test.index("assert set(records)")].replace("WFS_Terminal","WFS_Free"))
assert set(records)=={base,base+2,*range(base+5,base+11)}
assert b'WEAP' not in blob and b'Weapons\\WFS\\Terminal.nif' in records[base]
assert b'WFS_Terminal_Activate.hkx' in records[base+2] and b'CTDA' not in records[base+2]
assert Path('WFS_Free.seq').read_bytes()==struct.pack('<I',base+10)
exec(test[test.index("src=Path"):test.index("def simulate(duplicates")].replace("WFSProp507","WFSFree519"))
assert {op[1] for op in ops if op[0]==23}==set('GetValue SetValue IsDead PlaceAtMe GetFormID EnableNoWait Is3DLoaded PlayIdle PlayIdleAction DrawWeapon IsWeaponDrawn IsDeleted DisableNoWait Delete StartTimer'.split())
def check(stop,fail,direct=False,native=False):
 g=dict(Request=71.,Status=0.,Pulse=0.,Replay=0.,Mode=0.)
 v={k:k[2:-4] if k.startswith('::') else 0 for k in props}
 v['carrier']=None
 def get(x):return v.get(x,x)
 stows=draws=calls=adds=removes=0
 for t in range(140):
  if t==stop:g['Request']=0.
  if t<6 or fail!='stall':g['Pulse']+=1.
  if direct and fail=='normal' and 4<=t<stop:assert g['Status']==13 and g['Replay']==0 and adds==1 and removes==0
  if native:
   if t==4:g['Replay']=24.
   if t==7 and g['Replay']==26:g['Replay']=1.
   if t==stop+2:g['Replay']=25.
  elif not direct and (g['Status']==13 or calls):g['Replay']=1.
  pc=0
  for _ in range(160):
   op,*a=ops[pc];pc+=1
   if op==26:break
   if op==20:pc+=a[0]-1
   elif op in (21,22):
    if bool(get(a[0]))==(op==21):pc+=a[1]-1
   elif op==1:v[a[0]]=get(a[1])+get(a[2])
   elif op==13:v[a[0]]=get(a[1])
   elif op==14:v[a[0]]=(bool if a[0]=='ok' else int if a[0]=='stow524' else float)(get(a[1]))
   elif op==15:v[a[0]]=get(a[1])==get(a[2])
   elif op==25:v[a[2]]='player' if a[1]=='GetPlayer' else a[3]
   elif op==23:
    method,obj,dest,*args=a;obj=get(obj);args=list(map(get,args))
    if method=='GetValue':v[dest]=g[obj]
    elif method=='SetValue':g[obj]=args[0]
    elif method=='IsDead':v[dest]=fail=='death' and t>=5
    elif method=='PlaceAtMe':
     assert args==['Source',1,False,True,True]
     v[dest]=None if fail=='spawn' else -12345
     adds+=int(bool(v[dest]))
    elif method=='GetFormID':v[dest]=obj
    elif method=='Is3DLoaded':v[dest]=t>=3 and fail!='load'
    elif method=='PlayIdleAction':
     assert args==[0x46baf,None] and not calls
     stows+=1;v[dest]=fail!='reject'
    elif method=='IsWeaponDrawn':v[dest]=False
    elif method=='DrawWeapon':draws+=1;assert t>stop and not v['carrier']
    elif method=='PlayIdle':
     assert args==['Activate'] and t<stop and g['Mode']==16777216-12345
     calls+=1;v[dest]=fail!='idle'
    elif method=='IsDeleted':v[dest]=False
    elif method=='Delete':removes+=1
   else:raise AssertionError(op)
  else:raise AssertionError('loop')
 if native:
  assert (stows,calls,draws)==(1,int(fail!='reject' and stop>7),1) and removes==adds==1
  return
 assert calls==int(not direct and stop>4 and fail not in ('load','spawn')) and adds==removes<=1 and g['Status']==0 and not v['carrier'],(stop,fail,calls,g)
for stop in [*range(1,13),115]:
 for fail in ('normal','load','spawn','idle','death','stall'):check(stop,fail)
for stop in (6,10,80):
 for fail in ('normal','reject'):check(stop,fail,native=True)
print('PASS 524 decoded stow/draw dispatch, rejection, cancellation, no repeat')
print('PASS decoded WFSFree519 ESP + PEX, 78 visual cycles, no inventory natives, no duplicate idle, one-shot cleanup')

for stop in [*range(1,13),115]:
 for fail in ('normal','load','spawn','death','stall'):check(stop,fail,True)
print('PASS 520 direct lease, VM13 without PlayIdle, 65 cycles including cancel, death and expiry')
