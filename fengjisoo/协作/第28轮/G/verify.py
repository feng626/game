from study import *
from math3 import *
from itertools import combinations
from math import atan,cos,sin
import sys
from camera import world,fit,E,S,OBS
PROPS={}
def parse(data):
    triangles={(i,j):[]for i in (0,1)for j in range(4)}
    planes={}
    for line in data.splitlines():
        v=line.split();i,j=map(int,v[:2])
        if i==-2:
            PROPS.setdefault(j,[]).append(tuple(tuple(map(float,v[k:k+3]))for k in (2,5,8)))
            continue
        if i<0:
            p=tuple(map(float,v[2:5])),tuple(map(float,v[5:7 if j!=1 else 6]))
            assert j not in planes or p==planes[j]
            planes[j]=p
            continue
        out=triangles[i,j];assert int(v[2])==len(out)
        out.append(tuple(tuple(map(float,v[k:k+3]))for k in (5,8,11)))
    assert len(planes)==3
    return triangles,planes
def clipped(ts,n,d,below):
    out=[]
    for tri in ts:
        points=[]
        for a,b in zip(tri,tri[1:]+tri[:1]):
            u,v=dot(n,a)-d,dot(n,b)-d
            if (u<0)==below:points.append(a)
            if (u<0)!=(v<0):points.append(add(a,mul(sub(b,a),u/(u-v))))
        for k in range(1,len(points)-1):
            t=(points[0],points[k],points[k+1])
            if hypot(*normal(t))>1e-9:out.append(t)
    return out
def split(ts,planes):
    bins={0:ts}
    for i in range(3):
        n,steps=planes[i];more={}
        for key,b in bins.items():
            for j,d in enumerate(steps):
                tr=clipped(b,n,d,True)
                if tr:more[key*(len(steps)+1)+j]=tr
                b=clipped(b,n,d,False)
            if b:more[key*(len(steps)+1)+len(steps)]=b
        bins=more
    return bins
def connections(pieces):
    joined={-1};edges=set()
    for i,j in combinations(pieces,2):
        if next(intersections(pieces[i],pieces[j]),None):edges.add((i,j))
    for _ in range(len(pieces)):
        n=len(joined)
        for i,j in edges:
            if i in joined or j in joined:joined.update([i,j])
        if len(joined)==n:break
    return sorted(set(pieces)-joined)
def check(old,n,planes,j):
    assert len(old)==116 and len(n)==(128,268)[j]
    assert old[:44]==n[:44] and old[-12:]==n[-12:]
    assert box(cloud(old))==box(cloud(n))
    print('frame',j+2,'original + edited bounds',bounds(cloud(n),6))
    print('interior of opening',bounds(cloud(n[44:-12]),6))
    assert not list(parallel_faces(n,n))
    assert min(hypot(*normal(t))for t in n)>1.e-8
    parts={-1:n[:44]}
    if j==0:
        assert old[56:]==n[68:] and box(cloud(old[44:56]))==box(cloud(n[44:68]))
        area=lambda ts:sum(hypot(*normal(t))*.5 for t in ts)
        assert abs(area(old[44:56])-area(n[44:68]))<1.e-5
        parts[0]=n[44:68]
        for i in range(4):parts[1+i]=n[68+12*i:80+12*i]
        parts[15]=n[116:]
        print('fixed light: same solid surface area %.5f m2, jambs and sill exact'%area(parts[0]))
    else:
        k=44
        for i in range(16):
            count=44 if i==7 else 12
            parts[i]=n[k:k+count];k+=count
        assert k==len(n)
    assert not connections(parts)
    print('all members connected. No parallel overlaps at 0.35 mm.')
    cut={}
    for k,v in parts.items():
        for bin,ts in split(v,planes).items():cut.setdefault(bin,{})[k]=ts
    for bin,ts in sorted(cut.items()):
        missed=connections(ts)
        print('  cell',bin,len(ts),'members, unreachable from clipped frame',missed)
        assert not missed
    if j==0:parts.update({1:n[50:58],11:n[46:48],7:n[44:46]})
    return parts
def depth(y):
    if y<.005:return 0
    if y>24.5:
        assert y<86
        if y>=77:return -15.905
        return -2.78-.25*(y-24.5)
    return -.025*min(y*2,1.)-.145*max(0.,min(19.,y-1.1))
def placement(parts,j):
    trim=cloud(parts[0])if j==0 else[pt for i,p in parts.items()if 1<=i<=14 for pt in cloud(p)]
    sill=cloud(parts[15])
    axis=(1,0)[j];sign=(1,-1)[j]
    reach=lambda pts:max(p[axis]*sign for p in pts)
    print('side',j+2,'inset wrt old sill %.3f mm'%((reach(sill)-reach(trim))*1.e3))
    assert reach(sill)-reach(trim)>.0044
    # Use road elevation and apportion 2 mm of paving to the market apron.
    def gap(site,p):
        x,y,z=world(site,p)
        return z-depth(y)-(.002 if 25<y<60.72 and 3.99<=abs(x)<=14 else 0)
    h=[(min(gap(i,p)for p in trim),i)for i in lots()]
    assert len(h)==16
    print('min new detail height wrt road on 16 sites',min(h))
    for i in (145,173,78):
        print('  lot',i,'min trim %.4f min old sill %.4f'%(min(gap(i,p)for p in trim),min(gap(i,p)for p in sill)))
    assert min(h)[0]>.08
def far(old,n,parts,j):
    assert len(old)==12 and len(n)==18
    assert all(abs(a-b)<1e-6 for pair,other in zip(box(cloud(old)),box(cloud(n)))for a,b in zip(pair,other))
    assert not list(parallel_faces(n,n))
    # All five hand-cut panels tessellate the previous front. Four narrow
    # returns go to the old rear coordinate, just behind the wall surface.
    area=sum(hypot(*normal(t))*.5 for t in n[:10])
    w=(6.66,6.22)[j]
    assert abs(area-.897*w*1.29)<1.e-5
    print('far side',j+2,'front coverage %.5f / %.5f m2'%(area,.897*w*1.29))
    # Compare the exposed shutter edge and the seated upper fanlight,
    # including the forward offset at a three-quarter view.
    def uv(p):
        return ((-p[0],p[1])if j==0 else(-p[1],-p[0]))+(p[2],)
    def scan(points,a):
        return [uv(p)[0]*cos(a)+uv(p)[1]*sin(a)for p in points]
    from math import radians,sin,cos
    limit=35.7+1.392*hypot(6.66,6.22,7.1)*.5
    assert 43<limit<44
    print('nominal switch distance %.3f m'%limit)
    for a in (-55,0,55):
        r=radians(a);pixels=324/(.53*limit)
        tip=max if j==0 else min
        near=tip(scan(cloud(parts[11]),r))
        coarse=tip(scan(cloud(n[4:6]),r))
        print('  angle %+3d panel edge drift %.3f px (local tangent approximation)'%(a,abs(near-coarse)*pixels))
        assert abs(near-coarse)*pixels<2
def crosses(a,b,bb):
    l,h=0.,1.
    for x,y,(lo,hi)in zip(a,b,bb):
        if abs(y-x)<1e-8:
            if not lo<=x<=hi:return False
        else:
            i,j=sorted(((lo-x)/(y-x),(hi-x)/(y-x)))
            l=max(l,i);h=min(h,j)
            if h<l:return False
    return True
def occluder_point(obj,p):
    x,y,z=world(obj,p)
    if S[obj]['kind']=='33': # Game::lotRoot tilts the umbrella, but not the trunks
        base=float(S[obj]['baseY']);baseZ=float(S[obj]['baseZ'])
        a=atan((depth(base+.13)-depth(base-.13))/.26)
        dy,dz=y-base,z-baseZ
        return x,base+cos(a)*dy-sin(a)*dz,baseZ+sin(a)*dy+cos(a)*dz
    return x,y,z
def placement_check(key,site,j,parts):
    c,err=fit(key)
    assert err<1.5
    print(key,'frame',E[key]['tick'],'lot',site,'side',j+2,'pitch %.4f tan %.4f old edge RMS %.2f px'%(c.pitch,c.tan,err))
    sign0=tuple(float(S[51]['base'+i])for i in 'XYZ')
    board=tuple((x+l,x+h)for x,(l,h)in zip(sign0,[(-.382,.382),(-.0671,.03),(1.548,2.14)]))
    pole=tuple((x+l,x+h)for x,(l,h)in zip(sign0,[(-.038,.038),(-.038,.038),(0.,2.83)]))
    shown=[('fanlight',1),('jade wing',11),('apron',7)]if j==0 else[('fanlight',1),('moving leaf',11),('ledge',7),('brass pull',14)]
    for name,ks in [('frame',[-1])]+[(name,[k])for name,k in shown]+([('both leaves',[10,11])]if j else[]):
        points=[world(site,p)for k in ks for p in cloud(parts[k])]
        x,r,z,b=c.rectangle(points)
        print('  %-9s x %6.1f..%6.1f y %5.1f..%5.1f  %.1f x %.1f'%(name,x,r,z,b,r-x,b-z))
    if key=='bend':return # The kiosk roof dominates here and is not sampled.
    sources=[(124,0),(129,1),(146,1)]if site==145 else [(161,1),(174,2)]
    occluders={}
    for obj,mesh in sources:
        tris=[tuple(occluder_point(obj,p)for p in t)for t in PROPS[mesh]]
        occluders[obj]=box(cloud(tris)),[(box(t),t)for t in tris]
    # Geometric rays through the front of each part. Count clipping and the
    # plate/pole boxes and sample fixed nearby trunk and parasol triangles.
    for name,k in shown:
        points=cloud(parts[k])
        box3=box(points)
        def coord(idx,u):return box3[idx][0]+(box3[idx][1]-box3[idx][0])*u
        outside=blocked=0
        propHits={i:0 for i in occluders}
        for ix in range(12):
            for iz in range(6):
                u=(ix+.5)/12;v=(iz+.5)/6
                p=(coord(0,u),coord(1,1),coord(2,v))if j==0 else(coord(0,0),coord(1,u),coord(2,v))
                q=world(site,p);x,y=c.project(q)
                if not (0<=x<1152 and 0<=y<648):outside+=1
                elif crosses(c.eye,q,board)or crosses(c.eye,q,pole):blocked+=1
                else:
                    for obj,(area,triangles)in occluders.items():
                        if crosses(c.eye,q,area)and any(crosses(c.eye,q,b)and hit(c.eye,q,t)for b,t in triangles):
                            propHits[obj]+=1
                            break
        print('  %-12s n=72 outside %d sign %d sampled rigid props %s'%(name,outside,blocked,propHits))
        if k in (11,14,7):assert blocked==0
        if key=="market" and k==14:assert not any(propHits.values())
if __name__=='__main__':
    audit(['CityArt','MobileShop','SmallRigs','Merchandise','Breakage','Toothprints'])
    print('same mesh in ShapeMap',list(lots()))
    tri,planes=parse(probe((HERE/'改动.patch').read_bytes(),combo='--both'in sys.argv))
    for j in range(2):
        parts=check(tri[0,j],tri[1,j],planes,j)
        placement(parts,j)
        far(tri[0,j+2],tri[1,j+2],parts,j)
        placement_check('market',145,j,parts)
        if j==0:
            placement_check('chase',173,j,parts)
            placement_check('bend',173,j,parts)
            placement_check('approach',145,j,parts)
    print('PASS: syntax, zero fuzz apply/reverse, bounds, slot order, geometric attachment and sightlines.')
