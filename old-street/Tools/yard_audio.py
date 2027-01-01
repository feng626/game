"""Cut the original clockwork and destruction Foley recordings. Requires only standard Python."""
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
sound("ratchet",15.3,.051,1.47,.414)
sound("clack",15.3,2.58,2.79,.63,tail=.033)
sound("spring",15.3,5.035,5.48,.49)
sound("gong",15.3,7.492,9.399,.56)
sound("squeak",15.3,10.292,10.748,.33)
sound("whistle",15.3,12.83,13.947,.45)
sound("split",16.7,.153,1.434,.61)
sound("china",16.7,2.847,3.951,.47)
sound("dent",16.7,5.597,6.21,.63)
sound("crunch",16.7,8.36,8.971,.56)
sound("snapdry",16.7,11.133,11.74,.49)
sound("crate",16.7,13.906,15.477,.68)
