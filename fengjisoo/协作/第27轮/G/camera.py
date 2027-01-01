"""Estimate vertical FOV and pitch only. Eye and heading are recorded values.
No images are read by this script. Ranges are manually observed on old stills.
"""
from math import sin,cos,hypot,sqrt
from itertools import product
from csv import DictReader
from math3 import sub,box,dot,cross
from study import ROOT,lot
def read(n):
    with (ROOT/f'.work/round{n}/verify/index.csv').open()as f:return {q['event']:q for q in DictReader(f)}
E=read(21)
E['approach']=read(23)['approach']
BASE=tuple(float(lot()['base'+i])for i in 'XYZ')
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
OBS={
'market':{'board':(869,997,117,211),'name':(880,990,125,161),'bars':(889,973,170,198),'disc':(886,1006,None,98)},
'slat':{'board':(490,548,162,207),'disc':(489,545,93,153),'bars':(498,540,187,202)},
'orange':{'board':(659,691,212,236),'disc':(661,690,179,207)},
'hill':{'board':(638,663,227,246),'disc':(639,663,200,224)},
'approach':{'board':(513,533,176,193),'disc':(512,532,153,173)}}
def fit(key,ref):
    pts={k:list(set(ref[k]))for k in OBS[key]}
    def score(args):
        c=Camera(key,*args);err=[]
        for k,target in OBS[key].items():
            actual=c.rectangle(pts[k])
            err.extend(x-y for x,y in zip(actual,target)if y is not None)
        return hypot(*err)/sqrt(len(err))
    ans=(-.28,.53)
    for r in (.025,.01,.005,.002,.001,.0004,.0001):
        for _ in range(9):
            best=min(((ans[0]+u*r,ans[1]+v*r)for u,v in product((-1,0,1),repeat=2)),key=score)
            if best==ans:break
            ans=best
    return Camera(key,*ans),score(ans)
