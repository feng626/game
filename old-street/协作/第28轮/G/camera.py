"""Estimate vertical FOV and pitch only. Eye and heading are recorded values.
No images are read by this script. Ranges are manually observed on old stills.
"""
from math import sin,cos,hypot,sqrt
from itertools import product
from csv import DictReader
from math3 import sub,box,dot,cross
from study import ROOT,sites
def read(n):
    with (ROOT/f'.work/round{n}/verify/index.csv').open()as f:return {q['event']:q for q in DictReader(f)}
E=read(21)
E['approach']=read(23)['approach']
S=sites()
BASE=(0,0,0)
class Camera:
    def __init__(self,key,pitch,tan,origin=BASE):
        row=E[key];self.key=key
        self.eye=sub(tuple(float(row['eye'+i])for i in 'XYZ'),origin)
        yaw=float(row['heading'])
        self.yaw=yaw;self.pitch=pitch;self.tan=tan
        self.right=cos(yaw),-sin(yaw),0
        self.forward=sin(yaw)*cos(pitch),cos(yaw)*cos(pitch),sin(pitch)
        self.up=cross(self.right,self.forward)
    def project(self,p):
        q=sub(p,self.eye);d=dot(q,self.forward)
        if d<.004:raise ValueError('behind eye')
        m=324/(d*self.tan)
        return 576+dot(q,self.right)*m,324-dot(q,self.up)*m
    def rectangle(self,pts):return tuple(q for pair in box([self.project(p)for p in pts])for q in pair)
def world(i,p):
    x,y,z,a=(float(S[i][key])for key in ('baseX','baseY','baseZ','angle'))
    u,v,w=p
    return x+cos(a)*u+sin(a)*v,y-sin(a)*u+cos(a)*v,z+w
def rect(i,side,j,k=0,frame=True):
    w=6.66 if side==2 else 6.22
    d=3.11 if side==2 else 3.33
    count=4 if i in (147,160) else 3
    pitch=(w-.36)/count;z=1.69+2.934*k
    sx,sy,sz,dep=(.408*pitch,.0625,.772,.041)if frame else(.3695*pitch,.042,.697,.099)
    a=(0,1.5707963,3.14159265,-1.57079633)[side]
    x0=pitch*(j+.5-count*.5)
    return [world(i,(cos(a)*u-sin(a)*v,sin(a)*u+cos(a)*v,h))for u,v,h in product((x0-sx,x0+sx),(-d-dep-sy,-d-dep+sy),(z-sz,z+sz))]
# Side 2 faces the market, side 3 faces the crossing. Rectangles come from
# hand readings of old frame edges. Skip the obscured edges of each opening.
OBS={
'chase':[(173,2,1,1,(866,954,139,211)),(173,2,2,1,(963,1074,136,218)),(173,2,2,0,(939,1043,274,356))],
'bend':[(173,2,1,1,(354,422,170,None)),(173,2,2,1,(435,496,169,None)),
        (160,2,0,1,(540,582,103,158)),(160,2,3,1,(678,716,108,159)),
        (160,2,2,0,(632,670,203,250)),(160,2,3,0,(675,710,201,248)),
        (147,2,0,0,(741,778,145,192)),(147,2,3,0,(846,878,146,189))],
'market':[(145,2,2,0,(None,1023,200,292)),(145,3,0,0,(1043,None,204,297))],
'approach':[(145,2,0,1,(136,211,73,157)),(145,2,1,1,(207,264,86,159)),(145,2,2,1,(261,306,97,160)),(78,2,0,0,(1025,1136,356,491))]}
# Two cameras have independent calibration on the station board (G27).
CAL={'market':(-.2370,.5349),'approach':(-.2571,.5280)}
def fit(key):
    obs=[(rect(*r[:-1]),r[-1])for r in OBS[key]]
    def score(args):
        c=Camera(key,*args);err=[]
        for pts,read in obs:
            err.extend(p-q for p,q in zip(c.rectangle(pts),read)if q is not None)
        return hypot(*err)/sqrt(len(err))
    if key in CAL:return Camera(key,*CAL[key]),score(CAL[key])
    ans=(-.28,.53)
    for r in (.025,.01,.005,.002,.001,.0004,.0001):
        for _ in range(9):
            best=min(((ans[0]+u*r,ans[1]+v*r)for u,v in product((-1,0,1),repeat=2)),key=score)
            if best==ans:break
            ans=best
    return Camera(key,*ans),score(ans)
if __name__=='__main__':
    for key in OBS:
        c,e=fit(key);print(key,c.pitch,c.tan,e)
        for o in OBS[key]:print(o[-1],tuple(round(v,1)for v in c.rectangle(rect(*o[:-1]))))
