"""Generate a separate start-game-enabled flight quest with the project's FO4 PEX assembler.
No source or runtime assets are extracted from the game. Called by bridge.py."""
model=b'LoadScreenArt\\LS_VertibirdFlying.nif\0'
prefix='WFS301_'
fields=['Command','Count','Angle','Speed','Status','Go','Beat','ReadX','ReadY','ReadZ','Combat']
fields += [axis+str(i) for i in range(3) for axis in ('X','Y','Z','EndX','EndY','EndZ')]
slots=8
fields += [key+str(i) for i in range(slots) for key in ('State','High','Low','Before','After','Dead')]
fields.extend(['FallbackPower','Released'])
script='WFSWorld'
props=[('Aircraft','Form',0x1000804),('Health','ActorValue',0x2d4)]+[(name,'GlobalVariable',0x1000810+i) for i,name in enumerate(fields)]
worldvm=pack('HHH',6,2,1)+s(script)+bytes([0])+h(len(props))
for name,_,form in props:worldvm+=s(name)+pack('BBHHI',1,1,0,65535,form)
def records(k,*pairs):
 data=b''.join(rec(k,num,body) for num,body in pairs)
 return b'GRUP'+u(24+len(data))+k.encode()+u(0)*3+data
rocketFields=['RocketCmd','RocketX','RocketY','RocketZ','RocketSize','RocketReady','RocketBeat','RocketVM']
rocketProps=[('Missile','Form',0x1000806)]+[(n,'GlobalVariable',0x1000810+len(fields)+i) for i,n in enumerate(rocketFields)]
fields+=rocketFields
exec(Path('raven_records.py').read_text('utf-8-sig'))
rocketVM=pack('HHH',6,2,1)+s('WFSRocket')+bytes([0])+h(len(rocketProps))
for name,_,form in rocketProps:rocketVM+=s(name)+pack('BBHHI',1,1,0,65535,form)
rocketBase=ed('WFS302_Missile')+sub('OBND',pack('6h',-5,0,-5,5,34,5))+sub('MODL',b'Effects\\Rocket01Projectile.nif\0')
rocketQuest=ed('WFS302_RocketQuest')+sub('VMAD',rocketVM)+sub('DNAM',pack('HBBII',0x11,25,0,0,0))+sub('NEXT',b'')+sub('ANAM',u(0))
spark=ed('WFS302_Spark')+sub('OBND',bytes(12))+sub('MODL',b'Effects\\ExplosiveProjectileExplosion.nif\0')+sub('DATA',bytes(84))
glob=[(0x1000800,ed('WFS030_BatterySignal')+sub('FLTV',pack('f',0.)))]
for i,name in enumerate(fields):glob.append((0x1000810+i,ed(prefix+name)+sub('FLTV',pack('f',0.))))
base=ed('WFS301_Airframe')+sub('OBND',pack('6h',-850,-870,0,850,870,860))+sub('MODL',model)
world=ed('WFS301_Controller')+sub('VMAD',worldvm)+sub('DNAM',pack('HBBII',0x11,25,0,0,0))+sub('NEXT',b'')+sub('ANAM',u(0))
header=header.replace(pack('fII',1.,7,0x804),pack('fII',1.,27+len(fields),0x909))
animated=ed('WFS303_Rotors')+sub('OBND',pack('6h',-850,-870,0,850,870,860))+sub('MODL',b'WastelandFireSupport\\Flight304.nif\0')
esp=rec('TES4',0,header,0x200)+records('GLOB',*glob)+records('ACTI',(0x1000804,base),(0x1000806,rocketBase),(0x1000809,animated))+records('EXPL',(0x1000802,effect),(0x1000803,gun),(0x1000808,spark),(0x100080a,cannon))+lenses+records('QUST',(0x1000801,quest),(0x1000805,world),(0x1000807,rocketQuest),(0x100080b,rquest))
Path('WFS_Support.esp').write_bytes(esp)
Path('WFS_Support.seq').write_bytes(u(0x1000801)+u(0x1000805)+u(0x1000807)+u(0x100080b))
Path('channel_ids.h').write_text('#pragma once\nnamespace bus {\nenum Index { '+', '.join(fields)+', Size };\nconstexpr const char* names[]={'+','.join('"'+prefix+x+'"' for x in fields)+'};\n}\n')
pool=[]
idx(script);idx('')
saved=[('bird'+str(i),'ObjectReference') for i in range(3)]+[('token','Float'),('lastBeat','Float'),('stale','Int'),('moving','Bool')]
variables=h(len(props)+len(saved));properties=h(len(props))
for name,t,_ in props:
 variables+=idx(var(name))+idx(t)+u(0)+bytes(2)
 properties+=idx(name)+idx(t)+idx('')+u(0)+bytes([7])+idx(var(name))
for name,t in saved:variables+=idx(name)+idx(t)+u(0)+bytes(2)
def call(ref,k,*args,result=void):return (23,k,ref,result,*args)
def get(k,out):return call(var(k),'GetValue',result=out)
def put(k,v):return call(var(k),'SetValue',v)
def schedule(dt):return call('self','StartTimer',dt,1)
def branch(a,b,label):return [(15,'ok',a,b),(21,'ok',label)]
def cleanup(tag):
 seq=[]
 for i in range(3):
  r='bird'+str(i);end=tag+str(i)
  seq += [(14,'ok',r),(22,'ok',end),call(r,'IsDeleted',result='ok'),(21,'ok',end),
          call(r,'StopTranslation'),call(r,'DisableNoWait',False),call(r,'Delete'),end,(13,r,None)]
 return seq+[put('Released','token'),(13,'moving',False),(13,'token',0.),(13,'stale',0)]
first=handler('OnQuestInit',[],[(void,'None')],[schedule(.1),(26,None)])
locals_=[(void,'None'),('ok','Bool'),('playerRef','Actor'),('actorRef','Actor'),('baseActor','ActorBase'),('power','Float'),('formRef','Form'),('hi','Int'),('lo','Int'),('fid','Int')]
locals_ += [(n,'Float') for n in 'cmd beat count angle speed x y z tmp delay combat state hp'.split()]
ops=[(13,'delay',.25),get('Command','cmd')]+branch('cmd',0.,'idle')
ops += [(13,'delay',.05),get('Count','count'),get('Angle','angle'),get('Speed','speed'),get('Beat','beat')]
ops += branch('token','cmd','existing')+cleanup('replace')
ops += [(13,'token','cmd'),(13,'lastBeat','beat'),(25,'Game','GetPlayer','playerRef'),(14,'ok','playerRef'),(22,'ok','failed')]
ops += [(13,'formRef',var('Aircraft')),(16,'ok','angle',360.),(21,'ok','selected'),
        (2,'angle','angle',-360.),call(var('Aircraft'),'GetFormID',result='fid'),(1,'fid','fid',5),
        (25,'Game','GetForm','formRef','fid'),(14,'ok','formRef'),(21,'ok','selected'),(13,'formRef',var('Aircraft')),'selected']
for i in range(3):
 k=str(i);r='bird'+k
 ops += [(16,'ok','count',float(i+1)),(21,'ok','check'),get('X'+k,'x'),get('Y'+k,'y'),get('Z'+k,'z'),
         call('playerRef','PlaceAtMe','formRef',1,False,True,True,result=r),(14,'ok',r),(22,'ok','failed'),
         call(r,'SetPosition','x','y','z'),call(r,'SetAngle',0.,0.,'angle'),call(r,'EnableNoWait',False)]
ops += [(20,'check'),'existing',(16,'ok','angle',360.),(21,'ok','normalized'),(2,'angle','angle',-360.),'normalized']+branch('beat','lastBeat','aging')+[(13,'lastBeat','beat'),(13,'stale',0),(20,'check'),
         'aging',(1,'stale','stale',1),(16,'ok','stale',60),(22,'ok','expired'),'check']
for i in range(3):
 k=str(i);r='bird'+k
 ops += [(16,'ok','count',float(i+1)),(21,'ok','ready'),(14,'ok',r),(22,'ok','failed'),call(r,'IsDeleted',result='ok'),
         (21,'ok','failed'),call(r,'Is3DLoaded',result='ok'),(22,'ok','waiting')]
ops += ['ready',get('Command','tmp'),(15,'ok','tmp','token'),(22,'ok','stop')]
for axis in 'XYZ':ops += [call('bird0','GetPosition'+axis,result='tmp'),put('Read'+axis,'tmp')]
ops += [put('Status','token'),(21,'moving','combatStart'),get('Go','tmp'),(15,'ok','tmp','token'),(22,'ok','combatStart'),
        (13,'moving',True),(16,'ok','speed',1.),(21,'ok','combatStart')]
for i in range(3):
 k=str(i);r='bird'+k
 ops += [(16,'ok','count',float(i+1)),(21,'ok','combatStart'),get('EndX'+k,'x'),get('EndY'+k,'y'),get('EndZ'+k,'z'),
         call(r,'TranslateTo','x','y','z',0.,0.,'angle','speed',0.)]
ops += [(20,'combatStart'),'waiting',put('Status',-2.),(20,'combatStart'),
        'failed',put('Status',-1.),(20,'reject'),'expired',put('Status',-3.),'reject',put('Command',0.),(20,'stop'),
        'idle',(14,'ok','token'),(22,'ok','combatStart'),put('Status',0.),'stop']+cleanup('release')
ops += ['combatStart',get('Combat','combat')]+branch('combat',0.,'end')+[(13,'delay',.04)]
for i in range(slots):
 k=str(i);nxt='next'+k;bad='bad'+k
 ops += [get('State'+k,'state')]+branch('state',1.,'resolve'+k)+branch('state',3.,'resolve'+k)+branch('state',5.,'resolve'+k)+[(20,nxt),'resolve'+k]
 ops += [get('High'+k,'tmp'),(14,'hi','tmp'),get('Low'+k,'tmp'),(14,'lo','tmp'),(5,'fid','hi',65536),(1,'fid','fid','lo'),
         (25,'Game','GetForm','formRef','fid'),(14,'actorRef','formRef'),(14,'ok','actorRef'),(22,'ok',bad),
         call('actorRef','GetValue',var('Health'),result='hp'),get('Combat','tmp'),(15,'ok','tmp','combat'),(22,'ok','end'),
         get('State'+k,'tmp'),(15,'ok','tmp','state'),(22,'ok',nxt)]
 # An explicit, single retry only on unchanged HP and a still valid hostile.
 skip='skip'+k;done='done'+k
 ops += [(15,'ok','state',5.),(22,'ok','normal'+k),get('Before'+k,'tmp'),(15,'ok','hp','tmp'),(22,'ok',skip),
    get('FallbackPower','power'),(16,'ok',0.,'power'),(22,'ok',skip),(16,'ok',0.,'hp'),(22,'ok',skip),
    (25,'Game','GetPlayer','playerRef'),(14,'ok','playerRef'),(22,'ok',skip),(15,'ok','playerRef','actorRef'),(21,'ok',skip)]
 for guard in ('IsDisabled','IsDeleted','IsDead','IsEssential','IsProtected','IsChild','IsBleedingOut','IsPlayerTeammate'):
  ops += [call('actorRef',guard,result='ok'),(21,'ok',skip)]
 ops += [call('actorRef','IsHostileToActor','playerRef',result='ok'),(22,'ok',skip),
    call('actorRef','GetBaseObject',result='formRef'),(14,'baseActor','formRef'),(14,'ok','baseActor'),(22,'ok',skip),
    call('baseActor','IsInvulnerable',result='ok'),(21,'ok',skip),
    get('Combat','tmp'),(15,'ok','tmp','combat'),(22,'ok','end'),get('State'+k,'tmp'),(15,'ok','tmp',5.),(22,'ok',nxt),
    call('actorRef','GetValue',var('Health'),result='tmp'),(15,'ok','tmp','hp'),(22,'ok',skip),
    (16,'ok','power','hp'),(22,'ok','lethal'+k),
    call('actorRef','DamageValue',var('Health'),'power'),(20,done),'lethal'+k,
    call('actorRef','Kill','playerRef'),done,put('State'+k,6.),(20,nxt),skip,put('State'+k,7.),(20,nxt),'normal'+k]
 ops += branch('state',3.,'after'+k)+[put('Before'+k,'hp'),put('State'+k,2.),(20,nxt),'after'+k,
     call('actorRef','IsDead',result='ok'),(14,'tmp','ok'),put('Dead'+k,'tmp'),put('After'+k,'hp'),put('State'+k,4.),(20,nxt),bad,put('State'+k,-1.),nxt]
ops += ['end',schedule('delay'),(26,None)]
timer=handler('OnTimer',[('aiTimerID','Int')],locals_,ops)
obj=idx('Quest')+idx('')+bytes(1)+u(0)+idx('')+h(0)+variables+properties+h(1)+idx('')+h(2)+first+timer
objects=h(1)+idx(script)+u(len(obj)+4)+obj
pex=pack('IBBHQ',0xFA57C0DE,3,9,2,0)+s(script+'.psc')+s('WFS')+s('build')
pex+=h(len(pool))+b''.join(map(s,pool))+bytes(1)+h(0)+objects
Path(script+'.pex').write_bytes(pex)
print('WFS world quest',len(fields),'globals',len(esp),'ESP bytes',len(pex),'PEX bytes')

exec(Path('rocket_quest.py').read_text('utf8'))
exec(Path('raven_quest.py').read_text('utf-8-sig'))
