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
        print('%-15s %-11s (%4d,%3d)–(%4d,%3d) RGB %5.1f/%5.1f/%5.1f Y %6.2f P10-90 %6.2f..%6.2f d4 %.2f H %.2f red>=250 %5.1f%%'%
              (frame.stem,name,x,y,r,b,*map(mean,zip(*p)),mean(l),pct(l,.1),pct(l,.9),mean(d),mean(hf),sum(c[0]>=250 for c in p)*100/len(p)))
boxes={
 'grove-entry':[('dark',366,232,401,253),('sun',488,147,508,163)],
 'grove-arch':[('upper',315,243,358,258),('lower',315,285,358,299),('sun',477,151,493,166)],
 'grove-fruit':[('upper',90,309,157,324),('mid',90,326,157,350),('lower',90,354,157,378),('sun',169,256,200,270)],
 'ride3240':[('shadow',345,287,397,312)],
 'grove-cut2':[('shadow',344,283,392,319)],
 'teaClose3342':[('inspect',220,231,275,269)],
 'grove-pieces':[('rolling',351,315,399,338)],
 'small3443':[('contact',384,342,450,371),('low',383,398,449,424)],
 'small3456':[('peel',411,347,443,366),('pulp',394,406,418,423),('pith',393,442,406,446)],
 'angle3517':[('dark',205,343,263,386),('sun',554,174,574,191)],
 'small3511':[('player-dark',507,345,599,374),('player-sun',515,452,571,475)],
 'orchard4158':[('player-top',522,309,614,347),('player-low',528,405,614,435)],
 'orchard4620':[('small',841,363,862,382)],
 'orchard5544':[('sun',269,574,285,584)]}
if __name__=='__main__':
    folder=Path(sys.argv[1]) if len(sys.argv)>1 else source/'stills'
    for frame,rects in boxes.items():
        path=folder/(frame+'.png')
        if path.is_file():report(path,rects)
        else:print('No view:',path)
