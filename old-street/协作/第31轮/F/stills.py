"""Measure fixed source images in memory. No GPU, no edited images, no game."""
from pathlib import Path
from subprocess import check_output
import struct,sys
here=Path(__file__).resolve().parent
root=here.parents[2]
source=root/'.work/round25/studyWindow'
def rgb(path):
    with path.open('rb') as f:
        f.seek(16); w,h=struct.unpack('>2I',f.read(8))
    data=check_output(['ffmpeg','-nostdin','-v','error','-hwaccel','none','-threads','1','-filter_threads','1',
                       '-i',str(path),'-frames:v','1','-pix_fmt','rgb24','-threads','1','-f','rawvideo','pipe:1'])
    assert len(data)==w*h*3
    return w,h,data

# These columns cross only the buttress; the pulse and the print lie outside.
marks={'slide2807':(886,924,476),'slide2823':(856,920,407),
       'slide2824':(855,920,407),'slide2896':(298,352,404)}
def probe(path,box):
    w,h,data=rgb(path)
    assert (w,h)==(1152,648)
    a,b,y=box
    def row(j):
        u=3*(w*j+a)
        return tuple(sum(data[u+k:u+3*(b-a):3])/(b-a) for k in range(3))
    def color(j):
        r,g,_=row(j)
        return r-g
    strength,line=max((color(j)-color(j-1),j) for j in range(y-4,y+5))
    print(path.parent.parent.name,path.stem,'x',a,b,'row',line,'d(R-G) %.2f'%strength,
          'RGB±2',*(tuple(round(k,1) for k in row(j)) for j in [y-2,y+2]))
    return line,strength
if __name__=='__main__':
    if len(sys.argv)>1:
        for name,box in marks.items():
            file=Path(sys.argv[1])/(name+'.png')
            if file.is_file():probe(file,box)
    else:
        for name,box in marks.items():
            line,size=probe(source/'stills'/(name+'.png'),box)
            assert line==box[2] and size>12
        line,size=probe(source.parent/'oldWindow/stills/slide2824.png',marks['slide2824'])
        assert line==407 and size>12
