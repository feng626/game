"""Measure fixed source images in memory. No GPU, no edited images, no game."""
from pathlib import Path
from subprocess import check_output
from statistics import mean
import struct,sys
here=Path(__file__).resolve().parent
root=here.parents[2]
frozen=root/'.work/round25/initial'
source=root/'.work/round25/studyWindow'
def rgb(path):
    with path.open('rb') as f:
        f.seek(16); w,h=struct.unpack('>2I',f.read(8))
    data=check_output(['ffmpeg','-nostdin','-v','error','-hwaccel','none','-threads','1','-filter_threads','1',
                       '-i',str(path),'-frames:v','1','-pix_fmt','rgb24','-threads','1','-f','rawvideo','pipe:1'])
    assert len(data)==w*h*3
    return w,h,data

# Measure unchanged PNGs only. The bright skill wave passes between these
# two frames. It is not a contact/shadow comparison with a new build.
def lamps(w,d):
    def rear(r,g,b):return r>234 and 70<g<158 and b<112
    def nose(r,g,b):return r>=247 and g>=240 and 145<b<228
    centers=[]
    for x0,x1,y0,y1,mask in [(328,380,345,377,rear),(410,470,345,377,rear),
                             (654,695,333,355,nose),(711,745,334,354,nose)]:
        p=[(x+.5,y+.5) for x in range(x0,x1) for y in range(y0,y1)
           if mask(*d[(y*w+x)*3:(y*w+x)*3+3])]
        assert len(p)>42
        centers.append(tuple(round(mean(q),3) for q in zip(*p)))
    return centers

def contact(w,d):
    # Fixed rear wheel/road band. No panel or painted bumper.
    px=[tuple(d[3*(y*w+x):3*(y*w+x)+3]) for x0 in (337,448) for x in range(x0,x0+15)
        for y in range(408,421)]
    flash=sum(r>=244 and g>=222 and r>b+20 for r,g,b in px)
    tyre=sum(max(r,g,b)<59 for r,g,b in px)
    return flash,tyre,len(px)

def read_lamps(path):
    out={}
    for tick in [4326,4360,4420]:
        frame=f'burst{tick}'
        w,h,d=rgb(path/(frame+'.png'))
        assert (w,h)==(1152,648)
        out[frame]=lamps(w,d)
        print(frame,'lamps',out[frame],'contact (gold, dark, total)',contact(w,d))
    return out

def shop(path):
    w,h,d=rgb(path/'turn2857.png')
    assert (w,h)==(1152,648)
    # Four samples inside the same ground-floor window, between the wood strips.
    # Record channels, not guesses about the sky or the true glass albedo.
    for y in [40,103,162]:
        row=[]
        for xa,xb in [(363,425),(464,525),(565,621),(662,712)]:
            pts=[d[(yy*w+x)*3:(yy*w+x)*3+3] for yy in range(y-8,y+9) for x in range(xa,xb)]
            row.append(tuple(round(mean(q),1) for q in zip(*pts)))
        print('turn2857 y',y,'four lower lights RGB',row)

if __name__=='__main__':
    folder=Path(sys.argv[1]) if len(sys.argv)>1 else source/'stills'
    shop(folder)
    if all((folder/f'burst{k}.png').exists() for k in [4326,4360,4420]):
        read_lamps(folder)
