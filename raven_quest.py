# Persistent private handles. No world-wide deletion or faction changes.
script='WFSRaven';props=gprops;pool=[]
idx(script);idx('')
saved=[('rally','ObjectReference'),('rallyToken','Float'),('applied','ImageSpaceModifier'),('shielded','Bool'),('beatWas','Float'),('stalled','Int'),('cursor','Int'),('totalLive','Int')]
for i in range(30):
 saved.extend([('ref%d'%i,'Actor'),('retry%d'%i,'Int')])
 saved.extend((k+str(i),'Float') for k in 'owner squad born px py pz deadAt keepFor lootFor'.split())
variables=h(len(props)+len(saved));properties=h(len(props))
for name,t,_ in props:
 variables+=idx(var(name))+idx(t)+u(0)+bytes(2)
 properties+=idx(name)+idx(t)+idx('')+u(0)+bytes([7])+idx(var(name))
for name,t in saved:variables+=idx(name)+idx(t)+u(0)+bytes(2)
first=handler('OnQuestInit',[],[(void,'None')],[schedule(.2),(26,None)])
local=[('enemy','Actor'),('zone','Location'),('reached','Bool'),('moveID','Int'),('tx','Float'),('ty','Float'),('tz','Float'),(void,'None'),('ok','Bool'),('hero','Actor'),('who','Actor'),('placed','ObjectReference'),('unitBase','ActorBase'),('desired','ImageSpaceModifier')]
local.extend((n,'Float') for n in 'token beat x y z tmp waitTime vision order faction clockNow offset'.split())
ops=[(13,'waitTime',.35),(25,'Game','GetPlayer','hero'),(14,'ok','hero'),(22,'ok','end'),
 get('GSession','token'),get('GBeat','beat'),(13,'desired',None)]+branch('token',0.,'offline')
ops+=branch('beat','beatWas','repeated')+[(13,'stalled',0),(13,'beatWas','beat'),(20,'valid'),
 'repeated',(1,'stalled','stalled',1),(16,'ok','stalled',20),(22,'ok','offline'),'valid',
 call('hero','IsDead',result='ok'),(21,'ok','offline'),(13,'waitTime',.09),
 get('GVision','vision'),(15,'ok','vision',1.),(22,'ok','night'),(13,'desired',var('WhiteLens')),
 'night',(15,'ok','vision',2.),(22,'ok','presets'),(13,'desired',var('NightLens')),'presets',
 'shield',get('GShield','tmp'),(15,'ok','tmp',1.),(22,'ok','release'),
 (21,'shielded','image'),call('hero','IsGhost',result='ok'),(21,'ok','image'),
 call('hero','SetGhost',True),(13,'shielded',True),(20,'image'),
 'offline',(13,'token',0.),'release',(22,'shielded','image'),call('hero','IsGhost',result='ok'),(22,'ok','clearShield'),
 call('hero','SetGhost',False),'clearShield',(13,'shielded',False),
 'image',(15,'ok','applied','desired'),(21,'ok','stable'),(14,'ok','applied'),(22,'ok','apply'),
 call('applied','Remove'),'apply',(13,'applied','desired'),(14,'ok','applied'),(22,'ok','stable'),call('applied','Apply',1.),
 'stable',(15,'ok','rallyToken','token'),(21,'ok','rallyOK'),(14,'ok','rally'),(22,'ok','resetRally'),
 call('rally','Delete'),'resetRally',(13,'rally',None),(13,'rallyToken','token'),'rallyOK',put('GReady','token'),(25,'Utility','GetCurrentRealTime','clockNow')]
for i in range(9):
 if i==4:continue
 index=ops.index('shield')
 ops[index:index]=[(15,'ok','vision',float(i+3)),(22,'ok','mono'+str(i)),(13,'desired',var('Mono'+str(i))),'mono'+str(i)]
# Visit a single owned slot per timer, including after the session ends.
for i in range(30):
 k=str(i);r='ref'+k;D='deadAt'+k
 ops+=[(15,'ok','cursor',i),(22,'ok','n'+k),(13,'cursor',(i+1)%30),(14,'ok',r),(22,'ok','checked'),
  call(r,'IsDeleted',result='ok'),(21,'ok','free'+k),call(r,'IsQuestItem',result='ok'),(21,'ok','checked'),
  call(r,'IsPlayerTeammate',result='ok'),(21,'ok','checked'),call(r,'IsInScene',result='ok'),(21,'ok','checked'),
  call(r,'IsEssential',result='ok'),(21,'ok','checked'),call(r,'IsDead',result='ok'),(22,'ok','alive'+k),
  (15,'ok',D,0.),(22,'ok','elapsed'+k),(13,D,'clockNow'),(3,'totalLive','totalLive',1),(20,'checked'),
  'elapsed'+k,(16,'ok','clockNow',D),(22,'ok','since'+k),(13,D,'clockNow'),'since'+k,
  (2,'tmp',D,'lootFor'+k),(16,'ok','clockNow','tmp'),(21,'ok','checked'),(20,'remove'+k),
  'alive'+k,call(r,'IsInCombat',result='ok'),(21,'ok','checked'),
  (15,'ok','owner'+k,'token'),(22,'ok','away'+k),call(r,'Is3DLoaded',result='ok'),(22,'ok','checked'),
  call(r,'IsHostileToActor','hero',result='ok'),(22,'ok','checked'),
  (16,'ok',0,'retry'+k),(22,'ok','checked'),(13,'retry'+k,-1),call('self','StartTimer',.1,2+i),(20,'checked'),
  'away'+k,(15,'ok','keepFor'+k,0.),(21,'ok','remove'+k),call(r,'GetDistance','hero',result='tmp'),
  (16,'ok','tmp',21000.),(21,'ok','checked'),
  'remove'+k,call(r,'DisableNoWait',False),call(r,'Delete'),put('GClean','clockNow'),
  'free'+k,(13,r,None),(15,'ok',D,0.),(22,'ok','checked'),(3,'totalLive','totalLive',1),(20,'checked'),'n'+k]
ops+=['checked',(14,'tmp','totalLive'),put('GAlive','tmp')]+branch('token',0.,'end')
ops+=[call('hero','GetValuePercentage',var('Vital'),result='tmp'),put('GHealth','tmp'),get('GOrder','order')]+branch('order',0.,'end')
ops+=[get('G'+k,k.lower()) for k in 'XYZ']+[get('GFaction','faction'),(13,'unitBase',None)]
for i in range(6):ops+=[(15,'ok','faction',float(i)),(22,'ok','f'+str(i)),(13,'unitBase',var('Unit'+str(i))),'f'+str(i)]
ops+=[(14,'ok','unitBase'),(22,'ok','fail'),call('unitBase','IsUnique',result='ok'),(21,'ok','fail'),
 call('unitBase','IsProtected',result='ok'),(21,'ok','fail'),call('unitBase','IsEssential',result='ok'),(21,'ok','fail')]
for i in range(30):ops+=[(14,'ok','ref'+str(i)),(22,'ok','room')]
ops+=[(20,'fail'),'room',get('GSession','tmp'),(15,'ok','tmp','token'),(22,'ok','end'),
 (14,'ok','rally'),(21,'ok','haveRally'),call('hero','PlaceAtMe',var('RallyBase'),1,False,False,True,result='rally'),
 (14,'ok','rally'),(22,'ok','fail'),'haveRally',call('hero','PlaceAtMe','unitBase',1,False,True,True,result='placed'),(14,'who','placed'),(14,'ok','who'),(22,'ok','fail'),
 call('who','SetPosition','x','y','z'),call('who','MoveToNearestNavmeshLocation')]
for k in 'XYZ':
 ops+=[call('who','GetPosition'+k,result='tmp'),(4,'offset','tmp',k.lower()),(16,'ok','offset',-56.),(21,'ok','reject'),(16,'ok',56.,'offset'),(21,'ok','reject')]
ops+=[get('GSession','tmp'),(15,'ok','tmp','token'),(22,'ok','reject'),get('GOrder','tmp'),(15,'ok','tmp','order'),(22,'ok','reject'),
 call('who','GetCurrentLocation',result='zone'),(14,'ok','zone'),(22,'ok','noZone'),
 call('zone','HasKeyword',var('Town'),result='ok'),(21,'ok','reject'),
 call('zone','HasKeyword',var('WorkshopZone'),result='ok'),(21,'ok','reject'),'noZone',call('who','IsInInterior',result='ok'),(21,'ok','reject'),call('who','IsEssential',result='ok'),(21,'ok','reject')]
for i in range(30):
 k=str(i);r='ref'+k
 ops+=[(14,'ok',r),(21,'ok','taken'+k),(13,r,'who'),(13,'owner'+k,'token'),get('GSquad','squad'+k),
  (13,'retry'+k,0),(13,'born'+k,'clockNow'),(13,'deadAt'+k,0.),get('GKeep','keepFor'+k),get('GLoot','lootFor'+k)]
 ops+=[(13,'p'+a+k,a) for a in 'xyz']+[(13,'moveID',2+i),(20,'go'),'taken'+k]
ops+=['reject',call('who','DisableNoWait',False),call('who','Delete'),'fail',(4,'order',0.,'order'),(20,'reply'),
 'go',(1,'totalLive','totalLive',1),(14,'tmp','totalLive'),put('GAlive','tmp'),call('who','EnableNoWait',False),
 get('GSession','tmp'),(15,'ok','tmp','token'),(22,'ok','end'),call('self','StartTimer',.35,'moveID'),
 'reply',get('GSession','tmp'),(15,'ok','tmp','token'),(22,'ok','end'),put('GReply','order'),put('GOrder',0.),
 'end',schedule('waitTime'),(26,None)]
exec(Path('raven_path.py').read_text('utf-8-sig'))
timer=handler('OnTimer',[('aiTimerID','Int')],local,ops)
obj=idx('Quest')+idx('')+bytes(1)+u(0)+idx('')+h(0)+variables+properties+h(1)+idx('')+h(2)+first+timer
objects=h(1)+idx(script)+u(len(obj)+4)+obj
pex=pack('IBBHQ',0xFA57C0DE,3,9,2,0)+s(script+'.psc')+s('WFS')+s('build')
pex+=h(len(pool))+b''.join(map(s,pool))+bytes(1)+h(0)+objects
Path(script+'.pex').write_bytes(pex)
