"""Cut the original port Sound recordings. Requires only standard Python."""
from pathlib import Path
from array import array
import math
import wave
root=Path(__file__).resolve().parents[1]
src=root/"Tools/Sound"
out=root/"Assets/Audio"
hz=48000

def read(length, start=0, end=None):
    path=next(src.glob(f"*-{length}s-*.wav"))
    with wave.open(str(path),"rb") as w:
        assert (w.getnchannels(),w.getframerate(),w.getsampwidth())==(2,hz,2)
        begin=round(hz*start)
        w.setpos(begin)
        return array("h",w.readframes(round(hz*(end or length))-begin))

def sound(track, length, a, b, peak, fade=.004, tail=.091, cross=0):
    d=read(length,a,b)
    if cross:
        n=round(cross*hz)*2
        for i in range(n):
            t=(i//2)/(n//2-1)*math.pi*.5
            d[i]=round(d[-n+i]*math.cos(t)+d[i]*math.sin(t))
        del d[-n:]
    else:
        for i in range(round(fade*hz)*2):
            d[i]=int(d[i]*(i//2)/(fade*hz))
        for i in range(round(tail*hz)*2):
            d[-i-1]=int(d[-i-1]*(i//2)/(tail*hz))
    f=32767*peak/max(abs(min(d)),max(d))
    data=array("h",(round(x*f) for x in d))
    with wave.open(str(out/(track+".wav")),"wb") as w:
        w.setparams((2,2,hz,0,"NONE","not compressed"))
        w.writeframes(data)
    print(track,round(len(data)/(2*hz),2),peak)

sound("steam",14.1,.081,2.69,.41)
sound("chime",14.1,4.657,7.99,.51)
sound("ding",14.1,9.644,10.79,.46)
sound("rubble",13.8,.094,1.51,.67)
sound("splash",13.8,3.301,4.61,.61)
sound("gulp",13.8,6.681,7.57,.58)
sound("pop",13.8,10.12,11.42,.49)
sound("river",26.4,.41,25.32,.22,cross=1.76)
sound("steps",68.7,0,68.7,.291,fade=.011,tail=.94)
# The repeated pizzicato phrase just before the coda is aligned to the loop head.
sound("breeze",17.5,.24,17.26,.191,cross=1.43)
sound("clouds",63.4,0,58.353,.307,cross=.422)
