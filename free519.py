"""Separate, inventory-free FO4 timer quest. Reuse WFS' PEX assembler."""
from pathlib import Path
import os
os.chdir(Path(__file__).parent)
spec=Path('prop507.py').read_text('utf-8-sig')
exec(spec[:spec.index('base=')])
base=0x1000800
script='WFSFree519'
keys=['Request','Status','Pulse','Mode','Replay']
props=[('Source','Form',base),('Activate','Idle',base+2)]+[(k,'GlobalVariable',base+5+i) for i,k in enumerate(keys)]
exec(spec[spec.index("vm=pack"):spec.index("esp=rec")].replace("WFS507_Equipment","WFS519_Visual"))
act=ed('WFS519_Source')+sub('OBND',pack('6h',-10,-2,-6,9,2,8))+string('MODL',r'Weapons\WFS\Terminal.nif')
name='WFS_Terminal_Activate'
exec(spec[spec.index(' idle=ed'):spec.index(' idles.append')].strip())
idle=ed('WFS519_Activate')+idle[len(ed(name)):]
esp=rec('TES4',0,sub('HEDR',pack('fII',1.,12,base%0x1000000+11))+string('CNAM','WFS')+string('MAST','Fallout4.esm')+sub('DATA',bytes(8)),0x200)
esp+=groups('GLOB',[(base+5+i,ed('WFS519_'+k)+sub('FLTV',bytes(4)),0) for i,k in enumerate(keys)])
esp+=group('ACTI',base,act)+group('IDLE',base+2,idle)+group('QUST',base+10,quest)
Path('WFS_Free.esp').write_bytes(esp)
Path('WFS_Free.seq').write_bytes(u(base+10))
idx(script);idx('')
persist=[('carrier','ObjectReference'),('token','Float'),('beat','Float'),('stale','Int'),('step','Int')]
exec(spec[spec.index('variables=h'):spec.index('ops=[',spec.index('first=handler'))])
ops=[
 get('Request','req'),eq('req',0.),yes('idle'),
 (25,'Game','GetPlayer','pl'),(14,'ok','pl'),no('lost'),call('IsDead','ok'),yes('lost'),
 get('Pulse','ping'),eq('step',0),no('live'),setv('token','req'),setv('beat','ping'),setv('stale',0),
 setv('step',1),status(2),
 call('PlaceAtMe','carrier',var('Source'),1,False,True,True),(14,'ok','carrier'),no('lost'),
 get('Request','check'),eq('check','token'),no('cleanup'),
 (23,'GetFormID','carrier','fid'),(1,'fid','fid',16777216),(14,'val','fid'),put('Mode','val'),
 (23,'EnableNoWait','carrier',void,False),go('next'),
 'live',eq('req','token'),no('cleanup'),eq('beat','ping'),no('fresh'),
 (1,'stale','stale',1),eq('stale',90),yes('lost'),go('state'),
 'fresh',setv('stale',0),setv('beat','ping'),
 'state',eq('step',1),no('armed'),
 (23,'Is3DLoaded','carrier','ok'),no('next'),status(13),setv('step',2),go('next'),
 'armed',eq('step',2),no('next'),get('Replay','val'),eq('val',24.),no('clip'),
 # Resolve the vanilla action dynamically so existing running quest saves need no new properties.
 (25,'Game','GetForm','asForm',0x46baf),(14,'stow524','asForm'),(14,'ok','stow524'),no('badStow'),
 get('Request','check'),eq('check','token'),no('cleanup'),
 call('PlayIdleAction','ok','stow524',None),no('badStow'),put('Replay',26.),go('next'),
 'badStow',put('Replay',-24.),go('next'),
 'clip',eq('val',1.),no('next'),
 get('Request','check'),eq('check','token'),no('cleanup'),setv('step',3),put('Replay',0.),
 call('PlayIdle','ok',var('Activate')),no('reject'),status(1),go('next'),
 'reject',status(-17),go('next'),
 'lost',status(-11),put('Request',0.),go('cleanup'),
 'idle',eq('step',0),no('cleanup'),get('Replay','val'),eq('val',25.),no('sleep'),
 (25,'Game','GetPlayer','pl'),(14,'ok','pl'),no('badDraw'),call('IsDead','ok'),yes('badDraw'),
 get('Request','check'),eq('check',0.),no('next'),get('Replay','val'),eq('val',25.),no('sleep'),
 call('IsWeaponDrawn','ok'),yes('drawSent'),call('DrawWeapon',void),
 'drawSent',put('Replay',27.),go('sleep'),'badDraw',put('Replay',-25.),go('sleep'),
 'cleanup',(14,'ok','carrier'),no('done'),(23,'IsDeleted','carrier','ok'),yes('done'),
 (23,'DisableNoWait','carrier',void,False),(23,'Delete','carrier',void),
 'done',setv('carrier',None),setv('token',0.),setv('step',0),status(0),
 'sleep',start(.10),(26,None),'next',start(.025),(26,None)]
exec(spec[spec.index("timer=handler"):].replace("('hi','Int')","('stow524','Action')"))
assert not any(k in pex for k in (b'EquipItem',b'AddItem',b'RemoveItem',b'UnequipItem'))


