from study import *
from math3 import *
from camera import fit,OBS,E
def parse(data):
    ts=[[],[]];attrs=[[],[]]
    for row in data.splitlines():
        v=row.split();model,i,surface,color=map(int,v[:4])
        assert len(ts[model])==i
        ts[model].append(tuple(tuple(map(float,v[j:j+3]))for j in (4,7,10)))
        attrs[model].append((surface,color))
    assert attrs[0][:1956]==attrs[1][:1956] and len(ts[0])==2016 and len(ts[1])==2306
    assert ts[0][:1956]==ts[1][:1956] and box(cloud(ts[0]))==box(cloud(ts[1]))
    return ts
def check(old,n):
    orig=n[:1956];delta=n[1956:]
    oldparts={'post':n[84:108],'disc':n[108:1866],'board':n[1866:1910],'panel':n[1910:1954],'name':n[1954:1956],'bars':old[1956:]}
    # The front brass/red eyelet sits in the enamel panel, beneath the unchanged name.
    newparts={'plate':n[1956:1968],'07':n[1968:1988],'map':n[1988:2122],'eyelet':n[2005:2085]}
    print('Relative to sign base, metres')
    for name,part in {**oldparts,**newparts}.items():print(name,len(part),bounds(cloud(part),6))
    assert min(hypot(*normal(t))for t in delta)>1.e-8
    pairs=list(parallel_faces(delta,delta))+list(parallel_faces(delta,orig))
    print('parallel overlaps below 0.35 mm',pairs[:12],len(pairs))
    assert not pairs
    def touches(x,y):
        assert next(intersections(x,y),None) is not None
    touches(newparts['plate'],oldparts['panel'])
    touches(newparts['eyelet'],oldparts['panel'])
    assert not overlap(box(cloud(oldparts['name'])),box(cloud(delta[:166])))
    for i in (2122,2214):
        rail=n[i:i+12];collar=n[i+36:i+80];band=n[i+80:i+92]
        print('strap',i,bounds(cloud(rail)),bounds(cloud(collar)),bounds(cloud(band)))
        touches(rail,oldparts['board']);touches(collar,oldparts['post']);touches(band,collar)
        touches(rail,collar)
        for j in (12,24):touches(n[i+j:i+j+12],rail)
        assert not overlap(box(cloud(collar)),box(cloud(oldparts['disc'])))
    print('mounts: board-strap, nuts-strap, strap-socket, post-socket, socket-band contacts PASS')
    ref={k:cloud(v)for k,v in oldparts.items()}
    for key in OBS:
        c,err=fit(key,ref)
        print('%s frame %s pitch %.4f tan %.4f observed edge RMS %.2f px'%(key,E[key]['tick'],c.pitch,c.tan,err))
        for k,pts in {**{q:ref[q]for q in OBS[key]},**({k:cloud(v)for k,v in newparts.items()}if key!='approach'else{'strap':cloud(rail)})}.items():
            x,y,z,w=c.rectangle(pts)
            print('  %-7s x %5.1f..%5.1f y %5.1f..%5.1f   %4.1f x %4.1f'%(k,x,y,z,w,y-x,w-z))
        assert err<2.25
    print('PASS: zero-fuzz patch and reverse, C++ syntax, bounds, mounted hardware, cell order, camera estimates')
if __name__=='__main__':
    audit(['Waterfront','Breakage','Toothprints'])
    print(lot())
    check(*parse(probe((HERE/'改动.patch').read_bytes())))
