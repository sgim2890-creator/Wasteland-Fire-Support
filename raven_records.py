# Executed within world_quest.py before record serialization.
gsfields=('GSession GBeat GShield GVision GOrder GX GY GZ GFaction GReply GAlive GSquad GKeep GLoot GHealth GReady GClean GAI GTarget GTX GTY GTZ').split()
gprops=[(k,'GlobalVariable',0x1000810+len(fields)+i) for i,k in enumerate(gsfields)]
fields+=gsfields
gprops += [('WhiteLens','ImageSpaceModifier',0x100080c),('NightLens','ImageSpaceModifier',0x100080d),('Vital','ActorValue',0x2d4)]
for i,n in enumerate([0x2898b,0xde969,0x23d8c4,0x7533a,0x75337,0x106b07]):gprops.append(('Unit'+str(i),'ActorBase',n))
gprops.extend([('RallyBase','Form',0x3b),('Town','Keyword',0x22611),('WorkshopZone','Keyword',0x83c9a)])
for i,fid in enumerate([0x1cbed,0x58303,0x58305,0x5e558,0x77c6c,0x58304]):gprops.append(('Team'+str(i),'Faction',fid))
for i in range(9):
 if i!=4:gprops.append(('Mono'+str(i),'ImageSpaceModifier',0x1000900+i))
vm=pack('HHH',6,2,1)+s('WFSRaven')+bytes([0])+h(len(gprops))
for name,_,form in gprops:vm+=s(name)+pack('BBHHI',1,1,0,65535,form)
rquest=ed('WFS400_Raven')+sub('VMAD',vm)+sub('DNAM',pack('HBBII',0x11,25,0,0,0))+sub('NEXT',b'')+sub('ANAM',u(0))
cannon=ed('WFS400_Cannon33')+sub('OBND',bytes(12))+sub('MODL',b'Weapons\\Broadsider\\BroadsiderBaseExplosion.nif\0')+sub('MNAM',u(0x1f5ad))
cannon+=sub('DATA',pack('6I6fII',0,0x2fdb3,0,0,0,0,410.,120.,20.,175.,0.,.1,65,1)+bytes(28))
def lens(n,night,light=1.22,contrast=1.12):
 # Non-animating, two equal samples for every curve. No cross-fade stack manipulation.
 meta=[2]*63
 meta[:2]=[0,0x3f800000];meta[50:53]=[0,0x3f000000,0x3f000000];meta[56]=0
 b=ed(n)+sub('DNAM',pack('63I',*meta))
 def pair(k,v):return sub(k,pack('4f',0.,v,1.,v))
 b+=pair('BNAM',0)+pair('VNAM',0)
 color=(.32,.86,.49,.26) if night else (1.,1.,1.,0.)
 for k,rgba in [('TNAM',color),('NAM3',(1.,1.,1.,0.))]:b+=sub(k,pack('10f',0.,*rgba,1.,*rgba))
 for k in 'RNAM SNAM UNAM NAM1 NAM2 WNAM XNAM YNAM NAM5 NAM6 NAM4'.split():b+=pair(k,0)
 for i in range(21):
  mult={17:.66 if night else 0.,18:1.38 if night else light,19:contrast}.get(i,1.)
  b+=pair(chr(i)+'IAD',mult)+pair(chr(i+64)+'IAD',.085 if i==18 else 0.)
 return b
lenses=records('IMAD',(0x100080c,lens('WFS400_Mono',False)),(0x100080d,lens('WFS400_Scope',True)),*[(0x1000900+i,lens('WFS400_Mono'+str(i),False,[1.,1.22,1.48][i//3],[.94,1.12,1.3][i%3])) for i in range(9) if i!=4])
