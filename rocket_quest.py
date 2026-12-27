script='WFSRocket'
props=rocketProps
pool=[]
idx(script);idx('')
saved=[('rocket','ObjectReference'),('token','Float'),('lastBeat','Float'),('stale','Int')]
variables=h(len(props)+len(saved));properties=h(len(props))
for name,t,_ in props:
 variables+=idx(var(name))+idx(t)+u(0)+bytes(2)
 properties+=idx(name)+idx(t)+idx('')+u(0)+bytes([7])+idx(var(name))
for name,t in saved:variables+=idx(name)+idx(t)+u(0)+bytes(2)

def removeRocket(tag):
 return [(14,'ok','rocket'),(22,'ok',tag),call('rocket','IsDeleted',result='ok'),(21,'ok',tag),
         call('rocket','DisableNoWait',False),call('rocket','Delete'),tag,(13,'rocket',None),(13,'token',0.),(13,'stale',0)]
first=handler('OnQuestInit',[],[(void,'None')],[schedule(.2),(26,None)])
locals_=[(void,'None'),('ok','Bool'),('playerRef','Actor')]+[(k,'Float') for k in 'cmd beat x y z scale tmp delay'.split()]
ops=[(13,'delay',.2),get('RocketCmd','cmd')]+branch('cmd',0.,'idle')
ops += [(13,'delay',.016),get('RocketBeat','beat')]+[get('Rocket'+k,k.lower()) for k in 'XYZ']
ops += branch('cmd','token','active')+removeRocket('replaced')
ops += [(13,'token','cmd'),(13,'lastBeat','beat'),(25,'Game','GetPlayer','playerRef'),(14,'ok','playerRef'),(22,'ok','fail'),
 call('playerRef','PlaceAtMe',var('Missile'),1,False,True,True,result='rocket'),(14,'ok','rocket'),(22,'ok','fail'),
 get('RocketSize','scale'),call('rocket','SetScale','scale'),call('rocket','SetAngle',72.2553,0.,0.),
 call('rocket','SetPosition','x','y','z'),get('RocketCmd','tmp'),(15,'ok','tmp','token'),(22,'ok','stop'),
 call('rocket','EnableNoWait',False),(20,'check'),'active']+branch('lastBeat','beat','same')
ops += [(13,'lastBeat','beat'),(13,'stale',0),(20,'check'),'same',(1,'stale','stale',1),(16,'ok','stale',120),(22,'ok','fail'),
 'check',call('rocket','IsDeleted',result='ok'),(21,'ok','fail'),call('rocket','Is3DLoaded',result='ok'),(22,'ok','wait'),
 get('RocketCmd','tmp'),(15,'ok','tmp','token'),(22,'ok','stop'),put('RocketReady','token'),
 get('RocketVM','tmp'),(15,'ok','tmp','token'),(22,'ok','end'),
 get('RocketCmd','tmp'),(15,'ok','tmp','token'),(22,'ok','end'),call('rocket','SetPosition','x','y','z'),(20,'end'),
 'wait',put('RocketReady',-2.),(20,'end'),'fail',put('RocketReady',-1.),get('RocketCmd','tmp'),(15,'ok','tmp','token'),(22,'ok','stop'),
 put('RocketCmd',0.),(20,'stop'),'idle',(14,'ok','token'),(22,'ok','end'),put('RocketReady',0.),'stop']+removeRocket('removed')
ops += ['end',schedule('delay'),(26,None)]
timer=handler('OnTimer',[('aiTimerID','Int')],locals_,ops)
obj=idx('Quest')+idx('')+bytes(1)+u(0)+idx('')+h(0)+variables+properties+h(1)+idx('')+h(2)+first+timer
objects=h(1)+idx(script)+u(len(obj)+4)+obj
pex=pack('IBBHQ',0xFA57C0DE,3,9,2,0)+s(script+'.psc')+s('WFS')+s('build')
pex+=h(len(pool))+b''.join(map(s,pool))+bytes(1)+h(0)+objects
Path(script+'.pex').write_bytes(pex)
