"""Measure fixed source images in memory. No GPU, no edited images, no game."""
from pathlib import Path
from subprocess import check_output
from statistics import mean
import struct,sys
here=Path(__file__).resolve().parent
root=here.parents[2]
frozen=root/'.work/round21/initial'
source=root/'.work/round21/oldGrove'
def rgb(path):
    with path.open('rb') as f:
        f.seek(16); w,h=struct.unpack('>2I',f.read(8))
    data=check_output(['ffmpeg','-nostdin','-v','error','-hwaccel','none','-threads','1','-filter_threads','1',
                       '-i',str(path),'-frames:v','1','-pix_fmt','rgb24','-threads','1','-f','rawvideo','pipe:1'])
    assert len(data)==w*h*3
    return w,h,data
def report(frame,rects):
    w,h,data=rgb(frame)
    assert (w,h)==(1152,648)
    def pixel(x,y):
        a=(y*w+x)*3
        return data[a:a+3]
    def Y(c): return .26*c[0]+.62*c[1]+.12*c[2]
    def pct(a,p):return sorted(a)[int((len(a)-1)*p)]
    for name,x,y,r,b in rects:
        p=[pixel(i,j) for j in range(y,b) for i in range(x,r)]
        l=[Y(q) for q in p]
        def lap(i,j):
            c=Y(pixel(i,j))
            return abs(c-.25*sum(Y(pixel(i+dx,j+dy)) for dx,dy in ((1,0),(-1,0),(0,1),(0,-1))))
        hf=[lap(i,j) for j in range(y+1,b-1) for i in range(x+1,r-1)]
        d=[abs(Y(pixel(i,j))-Y(pixel(i+4,j))) for j in range(y,b) for i in range(x,r-4)]
        print('%-15s %-11s (%4d,%3d)–(%4d,%3d) RGB %5.1f/%5.1f/%5.1f Y %6.2f P10-90 %6.2f..%6.2f d4 %.2f H %.2f R>=180&G>=190 %5.1f%%'%
              (frame.stem,name,x,y,r,b,*map(mean,zip(*p)),mean(l),pct(l,.1),pct(l,.9),mean(d),mean(hf),sum(c[0]>=180 and c[1]>=190 for c in p)*100/len(p)))
boxes={
 'ride3240':[('side',1021,354,1090,425),('upper',972,362,1088,395),('lower',1027,451,1147,510),('sprout',879,320,932,346),('shadow',646,303,672,321)],
 'grove-cut2':[('side',1021,354,1090,425),('upper',972,362,1088,395),('lower',1027,451,1147,510),('sprout',879,320,932,346),('mid',963,416,1008,443),('wood',661,365,707,385)],
 'teaClose3342':[('top',912,497,1023,554),('sprout',735,516,783,548),('chip',473,320,501,342)],
 'grove-pieces':[('side',1021,365,1085,450),('front',611,425,655,455),('sprout',861,328,896,352),('wood',718,328,742,348)],
 'angle3517':[('side',461,369,521,414),('lower',542,482,606,534),('sprout',548,370,603,406),('shadow',635,458,672,478),('dark-tip',661,498,683,524),('flower',621,286,633,297)],
 'orchard4389':[('player-lit',429,372,504,407),('player-dark',591,507,665,549),('sprout',451,310,477,336),('distant',638,183,685,212)]}
if __name__=='__main__':
    folder=Path(sys.argv[1]) if len(sys.argv)>1 else source/'stills'
    for frame,rects in boxes.items():
        path=folder/(frame+'.png')
        if path.is_file():report(path,rects)
        else:print('No view:',path)
