"""Edit the original Sound effects into gameplay one-shots and loops."""
import numpy as np
import soundfile as sf
from scipy.signal import resample_poly
from pathlib import Path
base=Path(__file__).resolve().parents[1]
raw=base/'Tools/Sound'
dst=base/'Assets/Audio'
def get(length):
    a,hz = sf.read(next(raw.glob('*-'+str(length)+'s-*.wav')))
    assert hz==48000
    return a
def export(name,a,peak):
    b=a*peak/(abs(a).max()+1e-8)
    sf.write(dst/(name+'.wav'),b,48000,subtype='PCM_16')
bed=get(30)
cut=48000*2
mix=np.linspace(0,np.pi/2,cut)[:,None]
amb=np.concatenate([bed[-cut:]*np.cos(mix)+bed[:cut]*np.sin(mix),bed[cut:-cut]])
export('lane',amb,.12)
rawset=get(18)
def section(a,b,scale=1):
    y=rawset[round(a*48000):round(b*48000)].copy()
    y[:254]*=np.linspace(0,1,254)[:,None]
    y[-2000:]*=np.linspace(1,0,2000)[:,None]
    return resample_poly(y,round(100*scale),100,axis=0)
for name,a,b,rate,gain in [
    ('snap',.125,.73,1.08,.39), ('screw',2.04,2.82,1,.5), ('wood',4.02,4.69,1.25,.5),
    ('snap2',6.04,6.8,.92,.42), ('drop',8.05,8.95,1.65,.56),
    ('horn',12,12.8,1,.38), ('hop',14.09,14.95,1,.42),
    ('fruit',14.11,14.64,.64,.56)]:
    export(name,section(a,b,rate),gain)
a=section(.125,.80,1.02); b=section(14.11,14.8,1.04)
b[0:len(a)]+=a*.42
export('eat',b,.52)


# New wooden impacts and a clockwork wheel loop.
rawset=get(3.5)
export('collapse',section(.469,2.71,.92),.73)
export('wood',section(1.40,2.04,.84),.43)
export('drop',section(.919,1.338,1.21),.52)
rawset=get(7.4)
wheel=rawset[round(.68*48000):round(3.72*48000)].copy()
cut=14392
mix=np.linspace(0,np.pi/2,cut)[:,None]
loop=np.concatenate([wheel[-cut:]*np.cos(mix)+wheel[:cut]*np.sin(mix),wheel[cut:-cut]])
loop-=loop.mean(axis=0)
export('wheels',loop,.27)
