import numpy as np,soundfile as sf,json
from scipy import signal as sig
from pathlib import Path
root=Path(__file__).parent
out=root/'mix';out.mkdir(exist_ok=True)
names=["WFS_PDA_Draw","WFS_PDA_Grip","WFS_PDA_Dial_A","WFS_PDA_Dial_B","WFS_PDA_PowerOn","WFS_PDA_Touch","WFS_PDA_Confirm","WFS_PDA_RadioOpen","WFS_PDA_SignalTransition","WFS_PDA_Stow","WFS_HUD_Select","WFS_HUD_Denied"]
length=[.33,.16,.11,.18,.36,.09,.29,.31,.29,.34,.07,.24]
volume=[55,35,70,70,45,65,75,55,60,45,35,42]
start=[.30,.77,.97,1.125,.98,1.48,1.61,1.94,2.10,2.26]
r=24000;preview=np.zeros(r*3);report={}
for i,name in enumerate(names):
 x,sr=sf.read(root/'raw'/(name+'.mp3'));x=x.mean(axis=1)
 x=sig.sosfilt(sig.butter(2,[72,9900],fs=sr,btype='bandpass',output='sos'),x)
 y=sig.resample_poly(x,80,147)
 pos=max(0,np.where(abs(y)>max(abs(y))*.035)[0][0]-24)
 y=y[pos:]; n=int(length[i]*r)
 nz=np.where(abs(y)>max(abs(y))*.017)[0]
 if i in [4,6,7,8,11] and nz[-1]>n:y=sig.resample(y[:nz[-1]+90],n)
 y=np.pad(y[:n],(0,max(0,n-len(y))))
 y[:20]*=np.linspace(0,1,20);y[-280:]*=np.linspace(1,0,280)
 if i==6:
  t=np.arange(n)/r;y*=np.clip((abs(t-.14)-.017)/.009,0,1)
 rms=max(np.sqrt((s*s).mean()) for s in np.array_split(y,max(1,n//720)))
 y*=min(.72/max(abs(y)),.19/rms)
 assert np.isfinite(y).all() and .01<max(abs(y))<.73
 sf.write(out/(name+'.wav'),y,r,subtype='PCM_16')
 if i<10:
  a=int(start[i]*r);preview[a:a+n]+=y*volume[i]*.01
 report[name]=dict(length=n/r,trim=float(pos/r),peak=float(max(abs(y))),volume=volume[i])
assert max(abs(preview))<.99
sf.write(root/'WFS_RC3_Preview.wav',preview,r,subtype='PCM_16')
(root/'QA.json').write_text(json.dumps(report,indent=2))
(root/'WFS_Foley.ini').write_text('[Foley]\nEnabled=1\nDiagnostics=0\n'+''.join(f'{n}={v}\n' for n,v in zip(names,volume)))
print('PASS',len(report),'peak',max(abs(preview)))
