"""Original first-person action. Author in skeleton space; export FO4 native spline tracks."""
import sys,os,numpy as np,json
from pathlib import Path as P
from scipy.spatial.transform import Rotation as R
from scipy.interpolate import PchipInterpolator
from archive import index,read
os.chdir(P(__file__).parent)
sys.path.insert(0,os.path.join(os.environ['WR_NIFLY'],'hkx'))
import anim_fo4 as h
from scipy.interpolate import CubicSpline
from scipy.ndimage import gaussian_filter1d
from zipfile import ZipFile,ZIP_DEFLATED
import configparser
settings=configparser.ConfigParser();settings.read('motion512.ini',encoding='utf-8-sig')
def option(k,low,high):
 v=settings.getfloat('Bake',k)
 if not low<=v<=high:raise ValueError(k)
 return v
speed=option('Speed',.25,1.5)
lift,dial,wipe=[option(k,.75,1.35) for k in ['Lift','Dial','Swipe']]
inertia=option('Inertia',0,1.5);blend=option('Blend',0,1)
offset=np.array([option(k,-1,1) for k in ['Right','Forward','Up']])
tilt=np.array([option(k,-5,5) for k in ['Pitch','Roll','Yaw']])
fp=P('private/fp517.hkx')
if len(sys.argv)>1 and '--quick' not in sys.argv:
 arc=P(sys.argv[1]);fp.parent.mkdir(parents=True,exist_ok=True)
 fp.write_bytes(read(arc,dict(index(arc))['meshes/actors/character/_1stperson/characterassets/skeleton.hkx']))
s=h.load_fo4_skeleton(str(fp));assert len(s.bones)==94
dest=P('private/517/Meshes/Animations/WFS');dest.mkdir(parents=True,exist_ok=True)
def unit(v):return v/np.linalg.norm(v)
def axes(x,z):
 x=unit(x);y=unit(np.cross(z,x));return np.stack((x,y,np.cross(x,y)),axis=1)
def X(p,r=np.eye(3)):
 m=np.eye(4);m[:3,:3]=r;m[:3,3]=p;return m
def pos(t):return t[:3,3]
def rot(t):return t[:3,:3]
bind={};parent={}
for i,n in enumerate(s.bones):
 o=s.reference_pose[i];parent[n]=s.bones[s.parents[i]] if i else ''
 bind[n]=bind.get(parent[n],np.eye(4))@X(o.translation,R.from_quat(o.rotation).as_matrix())
def dist(n):return np.linalg.norm(pos(bind[n])-pos(bind[parent[n]]))
def bend(a,b,l,m,pole):
 v=b-a;d=np.linalg.norm(v);x=unit(v);y=unit(pole-x*(x@pole))
 r=(l*l-m*m+d*d)/(2*d)
 if not abs(l-m)<d<l+m:raise ValueError((d,l,m,a,b))
 return a+x*r+y*np.sqrt(max(0,l*l-r*r))
anchors=json.loads(P('model.json').read_text())[0]
grip=np.array(anchors['WFS_LeftGrip'])*.07
center=np.array(anchors['WFS_RightDialTarget'])*.07
from tap517 import tap,glassNormal
def ease(t,a,b):
 x=np.clip((t-a)/(b-a),0,1);return x**3*(10+x*(-15+6*x))
def track(rows):
 v=np.array(rows);return CubicSpline(v[:,0],v[:,1:],bc_type='clamped')
liftPath=track([[0,-3.7,14,101,17,-10,-8],[.24,-3.7,14,101,17,-10,-8],[.43,-3,15.3,101,16,-9,-7],[.63,-1,18.2,113,7,-3,-2],[.78,-.1,18.78,117.5,3,0,0],[.95,0,18.85,117.75,2.7,0,0],[1.25,.04,18.9,117.8,2.9,0,0],[1.62,-.14,18.8,117.65,2.6,-.6,0],[1.90,0,18.83,117.76,2.8,0,0],[1.98,0,18.83,117.12,3,0,0],[2.4,-3.7,14,101,17,-10,-8]])
parts=json.loads(P('model.json').read_text())[1]
radius=max(np.linalg.norm(np.array(parts['WFS_PDA_Knurl case'][0])[:,[0,2]],axis=1))
glass=min(np.array(parts['WFS_PDA_Screen lit'][0])[:,1])
# Local MCP, PIP, DIP angles in degrees. The bind pose already flexes the fingers.
# Relaxed, Reach, Pinch, Rotate, Point, Withdraw, Relaxed
keys=[0,.47,.756,.88,.97,1.125,1.22,1.345,1.635,1.82,2.13,2.4]
shapes=np.array([[20,24,11],[20,24,11],[9,14,7],[25,28,6],[25,28,6],[25,28,6],[19,36,14],[6,8,3],[6,8,3],[14,18,8],[20,24,11],[20,24,11]])
indexPose=PchipInterpolator(keys,shapes)
otherPose=PchipInterpolator(keys,[[17,24,10],[17,24,10],[10,16,7],[44,48,14],[44,48,15],[44,48,15],[16,26,11],[40,48,17],[40,48,17],[14,19,8],[17,24,10],[17,24,10]])
def digits(i,angles):
 k='RArm_Finger'+str(i)
 m=X(pos(np.linalg.inv(bind['RArm_Hand'])@bind[k+'1']))
 vals=[]
 for j,v in enumerate(angles):
  if j:m=m@X([dist(k+str(j+1)),0,0])
  m=m@X([0,0,0],R.from_euler('yz',[(i-3)*-2 if not j else 0,-v],degrees=True).as_matrix())
  vals.append(m)
 return vals
def frame(t):
 w=bind.copy()
 p=liftPath(t)
 rise=ease(t,.25,.79)*(1-ease(t,2.015,2.4))
 bump=np.exp(-((t-.825)/.083)**2)
 click=sum(np.exp(-((t-v)/.037)**2) for v in [.963,1.116])
 p[2]+=inertia*(.39*bump-.078*click)
 p[3]+=inertia*(-.83*bump+.36*click)
 p[1]+=inertia*.105*ease(t,1.28,1.4)*(1-ease(t,1.51,1.74))
 # Shared recoil of the terminal and its grip, in screen-normal space.
 pressure=ease(t,40/30,42/30)*(1-ease(t,43/30,46/30))
 p[1]+=.047*pressure-.013*ease(t,44/30,46/30)*(1-ease(t,46/30,49/30))
 pad=X(p[:3]+offset*rise,R.from_euler('xyz',p[3:]+tilt*rise,degrees=True).as_matrix())
 u=ease(t,.54,.88)*(1-ease(t,1.126,1.31))
 spin=.36*ease(t,.88,.97)+.38*ease(t,1.035,1.125)
 turn=R.from_rotvec([0,-spin,0]).as_matrix()
 radial=turn@unit(np.array([-.97,0,.24]))
 rim=center+[0,.22,0]
 pinch=rim+[0,-.58,0]+radial*(radius+.42)
 rest=np.array([16.,-5.,-4.8])
 tip=rest+(pinch-rest)*ease(t,.565,.88)
 tip[1]-=1.25*np.exp(-((t-.72)/.065)**2)
 # Target expressed in PDA space. Fingertip pad extends .51 past its centre.
 hover=tap+glassNormal*2.14
 tip+=(hover-tip)*ease(t,34/30,39/30)
 tip+=glassNormal*(1.28*np.sin(np.pi*ease(t,34/30,39/30))**2)
 tip-=glassNormal*1.585*ease(t,39/30,41/30)
 tip+=glassNormal*1.98*ease(t,43/30,46/30)
 tip+=(rest-tip)*ease(t,46/30,52/30)
 tip+=glassNormal*1.45*np.sin(np.pi*ease(t,46/30,52/30))**2
 for side,sign in [('L',-1),('R',1)]:
  a=side+'Arm_';U=a+'UpperArm';F=a+'ForeArm';H=a+'Hand'
  if sign<0:hand=pad@X(grip+[-2.15,-6.28,-.13],axes([.082,1,.025],[0,0,1]))
  else:
   pointing=ease(t,1.15,1.345)*(1-ease(t,46/30,52/30))
   roll=spin*.48*(1-ease(t,1.13,1.4))
   # Preserve the 514 thumb-up reference in terminal space. Anatomical
   # radial direction comes from the actual metacarpal span, not a mirrored left basis.
   span=rot(bind[H]).T@(pos(bind[a+'Finger21'])-pos(bind[a+'Finger51']))
   radialLocal=axes([1,0,0],span)
   forward=[-.64-.12*pointing-.05*u,.82,.185+.06*pointing]
   aim=axes(forward,[0,0,1])
   basis=R.from_rotvec([0,-roll,0]).as_matrix()@aim@radialLocal.T@R.from_euler("x",.36*u).as_matrix()
   chain=digits(2,indexPose(t)+pressure*np.array([1.,4.,2.]))
   # Distal pad centre is 0.93 units along the final phalanx.
   hand=pad@X(tip-basis@pos(chain[-1]@X([.93,0,0])),basis)
  sh=pos(bind[U]);wr=pos(hand);el=bend(sh,wr,dist(F+'1'),sum(dist(i) for i in [F+'2',F+'3',H]),np.array([sign*.88+(.12*ease(t,.48,.79)*(1-ease(t,1.54,1.92)) if sign>0 else 0),.12,-1.12]))
  normal=unit(np.cross(el-sh,wr-el))
  w[U]=X(sh,axes(el-sh,-normal))
  fore=axes(wr-el,-normal)
  # Distribute roll between forearm twist segments.
  neutral=rot(bind[H]).T@rot(bind[F+'3']) if sign>0 else R.from_euler("x",58,degrees=True).as_matrix()
  target=axes(wr-el,(rot(hand)@neutral)[:,2])
  delta=R.from_matrix(fore.T@target).as_rotvec()
  if sign>0:
   # Project relative quaternion onto the forearm longitudinal axis.
   # Unlike projected Z, this cannot flip as the wrist passes perpendicular.
   q=R.from_matrix(fore.T@rot(hand)@neutral).as_quat()
   twist=2*np.arctan2(q[0],q[3])
   delta=np.array([np.arctan2(np.sin(twist),np.cos(twist)),0.,0.])
  for j,share in enumerate((0,.46,.91)):
   w[F+str(j+1)]=X(el+(wr-el)*j/3,fore@R.from_rotvec(delta*share).as_matrix())
  w[H]=hand
  for i in range(1,6):
   k=a+'Finger'+str(i);p=pos(hand@np.linalg.inv(bind[H])@bind[k+'1'])
   lengths=dist(k+'2'),dist(k+'3')
   if sign>0 and i>=2:
    angles=otherPose(max(t-.012*(i-2),0))*(1+.085*(i-3))
    for j,m in enumerate(chain if i==2 else digits(i,angles)):w[k+str(j+1)]=hand@m
    continue
   if sign>0:
    contactThumb=pos(pad@X(rim-radial*(radius+.49)+[0,-.85,0]))
    restThumb=p+rot(hand)@np.array([3.96,-1.94,-1.38-.45*ease(t,.49,.73)])
    point=restThumb+(contactThumb-restThumb)*u
    goal=p+unit(point-p)*(4.82+.95*u)
   elif sign<0:
    point=pos(pad@X(grip+([.93,-1.68,1.33] if i==1 else [1.27,1.32,[0,0,2.31,.61,-1.14,-2.57][i]])))
    goal=p+unit(point-p)*min(sum(lengths)*.96,np.linalg.norm(point-p))

   pole=rot(hand)@np.array([.6,.8,-.6 if i==1 else 0])
   if sign>0:pole=rot(hand)@np.array([.2,.48,-1.])
   if sign<0 and i>=2:pole=np.cross(rot(hand)[:,2],goal-p)
   if sign>0 and i==2:pole=np.cross(rot(hand)[:,2],goal-p)
   mid=bend(p,goal,*lengths,pole)
   for j,(point,v) in enumerate([(p,mid-p),(mid,goal-mid),(goal,goal-mid)]):
    # The thumb's bind roll is different from the other four digits.
    normal=rot(hand)[:,2] if i!=1 else rot(hand)@unit(np.array([-.17,sign*.81,.59]))
    basis=axes(v,normal)
    if j==2:basis=basis@R.from_euler("z",-.18 if i==1 else -.25 if sign<0 else -.085).as_matrix()
    w[k+str(j+1)]=X(point,basis)
 w['Weapon']=pad
 # Preserve original local channels on every unaffected joint.
 out=[]
 for n in s.bones:
  tree=w if not np.array_equal(w[n],bind[n]) else bind
  local=np.linalg.inv(tree.get(parent[n],np.eye(4)))@tree[n]
  out.append([*pos(local),*R.from_matrix(rot(local)).as_quat()])
 return out
events=[(.24,'TerminalDraw'),(.73,'TerminalVisible'),(.88,'DialGrab'),(.97,'DialClick01'),(1.125,'DialClick02'),(1.13,'ScreenOn'),(34/30,'TapApproach'),(41/30,'TapContact'),(41/30,'Authorized'),(43/30,'TapRelease'),(2.1,'SignalStart'),(2.27,'SupportTransition'),(2.39,'TerminalComplete')]
phase=np.array([0,.25,.8,1.16,1.66,2.1,2.4])
clock=np.r_[0,np.cumsum(np.diff(phase)/[1,lift,dial,wipe,1,1])]/speed
duration=round(clock[-1]*30)/30;clock*=duration/clock[-1]
timeline=PchipInterpolator(clock,phase)
def bake(key,times):
 poses=np.array([frame(t) for t in times])
 for j,name in enumerate(s.bones):
  if 'Arm_' not in name or name.startswith('LArm_Finger'):continue
  q=poses[:,j,3:]
  for i in range(1,len(q)):
   if q[i-1]@q[i]<0:q[i]*=-1
  if blend and 'Finger' in name:
   q[:]=gaussian_filter1d(q,(.35+blend*(0.55 if name.startswith("RArm_Finger1") else .18))/speed*(len(times)-1)/(duration*30),axis=0,mode='nearest')
   q[:]/=np.linalg.norm(q,axis=1)[:,None]
 dur=(len(times)-1)/30.
 tracks=[]
 for v in poses.transpose(1,0,2):
  for i in range(1,len(v)):
   if v[i,3:]@v[i-1,3:]<0:v[i,3:]*=-1
  tracks.append(h.TrackData(v[:,:3].tolist(),v[:,3:].tolist(),[[1.,1.,1.]]*len(v)))
 ann=[h.Annotation(float(np.interp(t,times,np.arange(len(times))/30)),'WFS_'+n) for t,n in events if t<=times[-1]]
 m=h.AnimationData(duration=dur,num_frames=len(times),num_tracks=len(tracks),tracks=tracks,annotations=ann,original_skeleton_name='Root',track_to_bone_indices=list(range(94)))
 file=str(dest/('WFS_Terminal_'+key+'.hkx'));h.write_fo4_animation(file,m);q=h.load_fo4_animation(file)
 assert q.num_tracks==94 and q.num_frames==len(times) and abs(q.duration-dur)<.001 and len(q.annotations)==len(ann)
 wp=np.array(q.tracks[28].translations)
 err=np.max(np.abs(wp-poses[:,28,:3]));assert err<.2,err
 print(key,len(times),dur,'s',len(q.annotations),'events weapon max error',round(err,5))
 if key=='Activate':
  P('private/poses517.json').write_text(json.dumps([s.bones,s.parents,poses.tolist(),[bind[n].tolist() for n in s.bones]]))
if '--quick' in sys.argv:
 P('private/poses517.json').write_text(json.dumps([s.bones,s.parents,[frame(t) for t in np.linspace(0,2.4,73)],[bind[n].tolist() for n in s.bones]]))
 sys.exit()
ts=timeline(np.linspace(0,duration,round(duration*30)+1))
bake('Activate',ts)
target=P('../Release_517/Variants');target.mkdir(parents=True,exist_ok=True)
for rate in [1,.5,.25]:
 path=dest/'WFS_Terminal_Activate.hkx'
 if rate!=1:
  # Resample the authored curves at 30 Hz instead of stretching the physics clock.
  import shutil
  dest=P('private/517-'+str(rate));dest.mkdir(exist_ok=True)
  bake('Preview',timeline(np.linspace(0,duration,round(duration*30/rate)+1)))
  path=dest/'WFS_Terminal_Preview.hkx'
 ini='[Motion]\nDuration='+str(duration/rate)+'\n'+'\n'.join(f'K{i}={t/rate:.6f}' for i,t in enumerate(clock))+'\n'
 if rate==1:P('private/517/Motion.ini').write_text(ini)
 with ZipFile(target/('B-'+str(rate)+'x.zip'),'w',ZIP_DEFLATED) as z:
  z.write(path,'Meshes/Animations/WFS/WFS_Terminal_Activate.hkx')
  z.writestr('F4SE/Plugins/WFS_Motion.ini',ini)











