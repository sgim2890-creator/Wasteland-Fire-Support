"""Original procedural 3.0 test cues, mono PCM. No source recordings."""
import math, random, wave, array
from pathlib import Path
rng=random.Random(300)
rate=44100
for name,length in dict(Wind=2.2,Blast=1.6,Motor=1,Burst=.5,Spin=1,StopGun=.9,Ringing=1.7,Report=1.1,CannonFX=.42,Thrust=2.2).items():
    out=array.array('h')
    low=mid=0
    for i in range(round(rate*length)):
        t=i/rate
        u=t/length
        def tone(hz):return math.sin(math.tau*t*hz)
        noise=rng.uniform(-1,1)
        low+=.026*(noise-low)
        mid+=.22*(noise-mid)
        if name=='CannonFX':
            q=t*7%1
            y=(noise*.68+mid)*math.exp(-12*q)+(low*3+tone(82-42*q)*.71)*math.exp(-3*q)
        elif name=='Thrust':
            y=(.33+.6*u)*(low*3+mid*.45+.16*tone(104+28*u))
        elif name=='Wind':
            y=(.12+.86*u*u)*(mid*.72+low*2+.12*tone(390+240*u)+.08*tone(820-113*u))
        elif name=='Motor':
            beat=(.5+.5*tone(17))**4
            y=(.35+beat)*(.4*tone(68)+.24*tone(102)+low*1.6+mid*.24)+.08*tone(476)
        elif name=='Burst':
            f=(t*24)%1
            y=math.exp(-4*f)*(.62*noise+.57*tone(120)+.6*mid)+.2*tone(72)+.12*tone(960)+.14*low
        elif name in ('Spin','StopGun'):
            q=u if name=='Spin' else 1-u
            y=q*(.19*tone(124+320*q)+.1*tone(418+120*q)+.48*mid)
        elif name=='Ringing':y=.065*tone(3380)*math.exp(-3*u)
        else:
            y=(tone(43+50*math.exp(-12*t))*.55+low*3)*math.exp(-3*u)
            y+=mid*math.exp(-9*u)+.36*noise*math.exp(-40*t)
            if name=='Blast':y+=noise*.17*(max(0,tone(9))**24)*math.exp(-2*u)
            else:y*=.56
        out.append(round(11700*math.tanh(y)*min(1,t*500,(length-t)*70)))
    with wave.open(str(Path("sound")/(name+".wav")),"wb") as w:
        w.setparams((1,2,rate,0,"NONE","NONE"))
        w.writeframes(out.tobytes())
    assert 100<max(out)<12000
    print(name,len(out),min(out),max(out))
