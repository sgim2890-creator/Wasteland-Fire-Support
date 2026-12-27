"""Original two-part sonar chirp. No samples or third-party modules."""
import math, wave, struct
from pathlib import Path
(Path(__file__).parent/'sound').mkdir(exist_ok=True)
rate=44100
def ping(t,start,duration,freq,sweep):
    u=t-start
    if u<0 or u>=duration: return 0
    env=(1-math.exp(-510*u))*math.exp(-18*u)*min(1,(duration-u)*80)
    phase=math.tau*(freq*u+0.5*sweep*u*u)
    return env*(math.sin(phase)+.14*math.sin(phase*2))
with wave.open(str(Path(__file__).parent/'sound'/'ScanPing.wav'),'wb') as out:
    out.setparams((1,2,rate,0,'NONE',''))
    def sample(t):
        return int(14500*(ping(t,0,.15,970,2300)+.82*ping(t,.112,.23,1460,-560)))
    out.writeframes(b''.join(struct.pack('<h',sample(n/rate)) for n in range(int(rate*.35))))

with wave.open(str(Path(__file__).parent/'sound'/'ConfirmTone.wav'),'wb') as out:
    out.setparams((1,2,rate,0,'NONE',''))
    out.writeframes(b''.join(struct.pack('<h',int(10500*ping(n/rate,0,.115,1175,0))) for n in range(int(rate*.115))))
