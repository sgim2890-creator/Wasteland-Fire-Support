# Each actor gets a separate timer. A latent path cannot block the main watchdog.
path=[(15,'ok','aiTimerID',1),(21,'ok','primary'),get('GSession','token')]+branch('token',0.,'donePath')
for i in range(30):
 k=str(i)
 path+=[(15,'ok','aiTimerID',2+i),(22,'ok','nextPath'+k),
  (15,'ok','owner'+k,'token'),(22,'ok','donePath'),(13,'who','ref'+k),(15,'ok','retry'+k,0),(22,'ok','walk'),(13,'retry'+k,-2),(20,'walk'),'nextPath'+k]
path += [(20,'donePath'),'walk',(14,'ok','who'),(22,'ok','donePath'),
 (14,'ok','rally'),(22,'ok','donePath'),call('who','IsDeleted',result='ok'),(21,'ok','donePath'),
 call('who','IsDead',result='ok'),(21,'ok','donePath'),call('who','IsQuestItem',result='ok'),(21,'ok','donePath'),
 call('who','IsPlayerTeammate',result='ok'),(21,'ok','donePath'),
 call('who','IsInCombat',result='ok'),(21,'ok','donePath'),
 call('who','Is3DLoaded',result='ok'),(22,'ok','retryPath'),
 call('who','PathToReference','rally',1.,result='ok'),(13,'reached','ok'),
 get('GSession','tmp'),(15,'ok','tmp','token'),(22,'ok','donePath'),
 (22,'reached','lostPath'),put('GAI','token'),(20,'attack'),'lostPath',(4,'tmp',0.,'token'),put('GAI','tmp'),
 (20,'retryPath'),'attack',(25,'Game','GetPlayer','hero'),call('who','IsDead',result='ok'),(21,'ok','donePath'),
 call('who','IsPlayerTeammate',result='ok'),(21,'ok','donePath'),call('who','IsQuestItem',result='ok'),(21,'ok','donePath'),
 call('who','IsHostileToActor','hero',result='ok'),(22,'ok','donePath'),call('who','StartCombat','hero',False),
 (20,'donePath'),'retryPath',get('GSession','tmp'),(15,'ok','tmp','token'),(22,'ok','donePath')]
for i in range(30):
 k=str(i)
 path+=[(15,'ok','aiTimerID',i+2),(22,'ok','noRetry'+k),(15,'ok','who','ref'+k),(22,'ok','donePath'),
        (15,'ok','retry'+k,-2),(22,'ok','donePath'),(13,'retry'+k,1),(20,'donePath'),'noRetry'+k]
path+=['donePath',(26,None),'primary']
ops=path+ops
# Locate the closest hostile that was already selected by the native scan.
auto=[(15,'ok','faction',7.),(22,'ok','haveFaction'),(13,'faction',0.),get('GTarget','tmp')]+branch('tmp',0.,'haveFaction')
auto+=[get('GT'+axis,'t'+axis.lower()) for axis in 'XYZ']
auto+=[(25,'Game','FindClosestActor','enemy','tx','ty','tz',200.),(14,'ok','enemy'),(22,'ok','haveFaction'),
 call('enemy','IsHostileToActor','hero',result='ok'),(22,'ok','haveFaction')]
for i in range(6):
 auto+=[call('enemy','IsInFaction',var('Team'+str(i)),result='ok'),(22,'ok','team'+str(i)),(13,'faction',float(i)),(20,'haveFaction'),'team'+str(i)]
auto+=['haveFaction']
ix=ops.index((13,'unitBase',None));ops[ix:ix]=auto
