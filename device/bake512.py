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
fp=P('private/fp507.hkx')
if len(sys.argv)>1:
 arc=P(sys.argv[1]);fp.parent.mkdir(parents=True,exist_ok=True)
 fp.write_bytes(read(arc,dict(index(arc))['meshes/actors/character/_1stperson/characterassets/skeleton.hkx']))
s=h.load_fo4_skeleton(str(fp));assert len(s.bones)==94
dest=P('private/512/Meshes/Animations/WFS');dest.mkdir(parents=True,exist_ok=True)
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
start,end=[np.array(anchors[k])*.07 for k in ('WFS_SwipeStart','WFS_SwipeEnd')]
def ease(t,a,b):
 x=np.clip((t-a)/(b-a),0,1);return x**3*(10+x*(-15+6*x))
def track(rows):
 v=np.array(rows);return CubicSpline(v[:,0],v[:,1:],bc_type='clamped')
liftPath=track([[0,-3.7,14,99,19,-10,-8],[.24,-3.7,14,99,19,-10,-8],[.43,-3,15.3,101,16,-9,-7],[.63,-1,18.2,113,7,-3,-2],[.78,-.1,18.78,117.5,3,0,0],[.95,0,18.85,117.75,2.7,0,0],[1.25,.04,18.9,117.8,2.9,0,0],[1.62,-.14,18.8,117.65,2.6,-.6,0],[1.94,0,18.83,117.76,2.8,0,0],[2.015,0,18.83,117.68,3,0,0],[2.4,-3.7,14,99,19,-10,-8]])
def frame(t):
 w=bind.copy()
 p=liftPath(t)
 rise=ease(t,.25,.79)*(1-ease(t,2.015,2.4))
 bump=np.exp(-((t-.825)/.083)**2)
 click=sum(np.exp(-((t-v)/.037)**2) for v in [.963,1.116])
 p[2]+=inertia*(.39*bump-.078*click)
 p[3]+=inertia*(-.83*bump+.36*click)
 p[1]+=inertia*.105*ease(t,1.28,1.4)*(1-ease(t,1.51,1.74))
 pad=X(p[:3]+offset*rise,R.from_euler('xyz',p[3:]+tilt*rise,degrees=True).as_matrix())
 u=ease(t,.52,.89)*(1-ease(t,1.075,1.40))
 spin=.36*ease(t,.88,.97)+.38*ease(t,1.035,1.125)
 turn=R.from_rotvec([0,-spin,0]).as_matrix()
 pinch=center+turn@np.array([.90,-.41,.39])
 rest=np.array([15.,-2.,-.7])
 tip=rest+(pinch-rest)*ease(t,.54,.89)
 contact=start+(end-start)*ease(t,1.345,1.635)
 contact[1]=-1.94
 tip+=(contact-tip)*ease(t,1.15,1.345)
 tip[1]-=1.12*np.exp(-((t-1.245)/.054)**2)
 tip+=(rest-tip)*ease(t,1.635,2.095)
 tip[1]-=2.15*ease(t,1.628,1.77)*(1-ease(t,1.81,2.1))
 for side,sign in [('L',-1),('R',1)]:
  a=side+'Arm_';U=a+'UpperArm';F=a+'ForeArm';H=a+'Hand'
  if sign<0:hand=pad@X(grip+[-2.27,-5.75,-.15],axes([.04,1,.05],[0,0,1]))
  else:
   basis=R.from_rotvec([0,-spin*u*.64,0]).as_matrix()@axes([-.64,.72,.28],[0,0,-1])
   finger=unit(np.array([-.27,.95,.12])*(1-u)+np.array([.98,.035,.22])*u)
   hand=pad@X(tip-basis@np.array([7.502,.43,-2.278])-finger*(4.63-.36*u),basis)
  sh=pos(bind[U]);wr=pos(hand);el=bend(sh,wr,dist(F+'1'),sum(dist(i) for i in [F+'2',F+'3',H]),np.array([sign*.92,.17,-1]))
  normal=unit(np.cross(el-sh,wr-el))
  w[U]=X(sh,axes(el-sh,-normal))
  fore=axes(wr-el,-normal)
  # Distribute roll between forearm twist segments.
  target=axes(wr-el,rot(hand)[:,2])
  delta=R.from_matrix(fore.T@target).as_rotvec()
  for j in range(3):w[F+str(j+1)]=X(el+(wr-el)*j/3,fore@R.from_rotvec(delta*j/3).as_matrix())
  w[H]=hand
  for i in range(1,6):
   k=a+'Finger'+str(i);p=pos(hand@np.linalg.inv(bind[H])@bind[k+'1'])
   lengths=dist(k+'2'),dist(k+'3')
   if sign>0 and i==2:goal=pos(pad@X(tip))
   elif sign>0 and i==1:
    point=pos(pad@X(center+turn@np.array([-.43,-.72,-.69])))
    goal=p+unit(point-p)*min(5.94,np.linalg.norm(point-p))
   elif sign<0:
    point=pos(pad@X(grip+([.44,-1.73,1.27] if i==1 else [1.43,.54,[0,0,2.08,.48,-1.1,-2.54][i]])))
    goal=p+unit(point-p)*min(sum(lengths)*.96,np.linalg.norm(point-p))
   else:goal=p+rot(hand)@np.array([-.15,.48,.035])*sum(lengths)
   pole=rot(hand)@np.array([.6,.8,-.6 if i==1 else 0])
   if sign>0 and i>=3:pole=rot(hand)@np.array([1,.15,0])
   if sign>0 and i==2:pole=np.cross(rot(hand)[:,2],goal-p)
   mid=bend(p,goal,*lengths,pole)
   for j,(point,v) in enumerate([(p,mid-p),(mid,goal-mid),(goal,goal-mid)]):
    w[k+str(j+1)]=X(point,axes(v,rot(hand)[:,2]))
 w['Weapon']=pad
 # Preserve original local channels on every unaffected joint.
 out=[]
 for n in s.bones:
  tree=w if not np.array_equal(w[n],bind[n]) else bind
  local=np.linalg.inv(tree.get(parent[n],np.eye(4)))@tree[n]
  out.append([*pos(local),*R.from_matrix(rot(local)).as_quat()])
 return out
events=[(.24,'TerminalDraw'),(.73,'TerminalVisible'),(.88,'DialGrab'),(.97,'DialClick01'),(1.125,'DialClick02'),(1.13,'ScreenOn'),(1.16,'SwipeBegin'),(1.345,'SwipeContact'),(1.635,'SwipeEnd'),(1.66,'Authorized'),(2.1,'SignalStart'),(2.27,'SupportTransition'),(2.39,'TerminalComplete')]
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
   q[:]=gaussian_filter1d(q,(.35+blend*1.25)/speed,axis=0,mode='nearest')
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
  P('private/poses512.json').write_text(json.dumps([s.bones,s.parents,poses.tolist(),[bind[n].tolist() for n in s.bones]]))
ts=timeline(np.linspace(0,duration,round(duration*30)+1))
bake('Activate',ts)
target=P('../Release_512/Variants');target.mkdir(parents=True,exist_ok=True)
for rate in [1,.5,.25]:
 path=dest/'WFS_Terminal_Activate.hkx'
 if rate!=1:
  # Resample the authored curves at 30 Hz instead of stretching the physics clock.
  import shutil
  dest=P('private/512-'+str(rate));dest.mkdir(exist_ok=True)
  bake('Preview',timeline(np.linspace(0,duration,round(duration*30/rate)+1)))
  path=dest/'WFS_Terminal_Preview.hkx'
 ini='[Motion]\nDuration='+str(duration/rate)+'\n'+'\n'.join(f'K{i}={t/rate:.6f}' for i,t in enumerate(clock))+'\n'
 if rate==1:P('private/512/Motion.ini').write_text(ini)
 with ZipFile(target/('B-'+str(rate)+'x.zip'),'w',ZIP_DEFLATED) as z:
  z.write(path,'Meshes/Animations/WFS/WFS_Terminal_Activate.hkx')
  z.writestr('F4SE/Plugins/WFS_Motion.ini',ini)

