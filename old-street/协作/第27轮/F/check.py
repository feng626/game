"""Single-core CPU probe. Read only the two recorded sequences and the named source snapshot."""
from pathlib import Path
from subprocess import check_output,run
from hashlib import sha256
from statistics import median
from math import sqrt
from itertools import product
from struct import unpack
from tempfile import TemporaryDirectory
from os import environ
import argparse,csv
here=Path(__file__).resolve().parent
r17=here.parents[2]/'.work/round17'
source=r17/'view-17g12uzb'
def get(path):
    p=source/path
    if not p.is_file():p=r17/'initial'/path
    return p
def table(name):
    with open(r17/name/'index.csv') as f:
        return {r['event']:r for r in csv.DictReader(f)}
old=table('midRoom')
now=table('skyRoom')
def intro():
    assert old.keys()==now.keys() and len(old)==111
    for n,a in old.items():
        assert all(a[k]==now[n][k] for k in a.keys()-{'triangles','batches','ms'}),n
    observed=[n for n in now if not n.endswith(('Start','Close'))]
    assert len(observed)==100
    for key in ('triangles','batches','ms'):
        a=[float(old[n][key]) for n in observed]
        b=[float(now[n][key]) for n in observed]
        delta=[y-x for x,y in zip(a,b)]
        print('%s paired min,median,max %.5f %.5f %.5f, positive %d/100, unpaired medians %.5f %.5f'%
              (key,min(delta),median(delta),max(delta),sum(t>0 for t in delta),median(a),median(b)))
    for n in ('boxStart','boxChip0','boxChip61','aisle408','boxinspect','photo97',
              'boxDoor115','boxDoor148','boxDoor178','boxDoor205','boxfinish','leafClose','mouseTurn-1'):
        a=old[n];b=now[n]
        cmp=(r17/'midRoom/stills'/(n+'.png')).read_bytes()==(r17/'skyRoom/stills'/(n+'.png')).read_bytes()
        print('%13s hero y %6s eye y %6s  +%6d triangles, +%2d batches %s'%
            (n,a['posY'],a['eyeY'],int(b['triangles'])-int(a['triangles']),int(b['batches'])-int(a['batches']),
             'identical PNG' if cmp else 'different'))
        if n in ('boxStart','boxChip0','boxDoor178','boxDoor205','boxfinish'):assert cmp
    return observed

def light_bounds():
    dx,dy=.215,.232
    b=sqrt(dx**2+dy**2);k=sqrt(1+b**2)
    axes=((-dy/b,dx/b,0),(dx/b/k,dy/b/k,-b/k),(-dx/k,-dy/k,-1/k))
    for label,ranges in (('receivers',((-5.82,-2.7425),(-5.44,-.27),(-.008,3.06))),
                         ('roof box',((-5.858,-2.746),(-2.578,-.273),(2.96,3.166)))):
        for name,N,depth in zip('uvz',axes,(6.63,6.63,5.26)):
            values=[.5+sum((a-t)*n for a,t,n in zip(p,(-4.27,-2.86,1.56),N))/depth for p in product(*ranges)]
            margin=min(min(values),1-max(values))
            radius=(2.37*.84+.5)/1024 if name!='z' else .000989
            remaining=margin-.0047/depth-radius
            assert remaining>0
            print('%s %s range %.5f %.5f, spare %.5f after offset and kernel'%(label,name,min(values),max(values),remaining))
    # Two possible lines of sight. The second goes through the original break rectangle;
    # remaining individual fragments or the actor may still obscure it.
    for name,a,b,i,bounds in (('street',(-3.53,3.65,.94),(-3.96,-1.52,0),1,(-.27,.102)),
                               ('shop',(-.48,-4.265,.45),(-3.55,-4.55,0),0,(-2.7425,-2.6275))):
        for plane in bounds:
            t=(plane-a[i])/(b[i]-a[i])
            x,y,z=(u+(v-u)*t for u,v in zip(a,b))
            assert (-3.99<x<-3.07 and 0<z<1.17) if i==1 else (-5.02<y<-3.51 and 0<z<1.48)
            print('%s ray at wall %.4f %.4f %.4f'%(name,x,y,z))
        if name=='street':
            h=(3.022-.055*(b[1]+.273))/(1+.055*dy)
            x,y=b[0]+dx*h,b[1]+dy*h
            assert -3.446<x<-2.925 and -1.038<y<-.362
            print('roof aperture intercept %.4f %.4f %.4f'%(x,y,h))

regions={
    'boxChip61':{'light behind breach':(388,241,450,261),'wall outside':(60,120,198,282),'player':(538,400,614,463)},
    'aisle408':{'boards,lit':(291,302,380,333),'boards,shaded':(616,299,677,336),'trolley':(283,232,341,245)},
    'boxinspect':{'caster':(519,366,617,384),'tiles':(692,388,765,407),'floor sun':(712,456,797,483)},
    'photo97':{'tile behind body':(774,483,830,522),'shadow':(587,533,633,553)},
    'boxDoor115':{'sky':(559,117,655,236),'door sill':(356,506,769,532),'tiles':(336,557,816,631)},
    'boxDoor130':{'bottom':(89,566,879,643)},'boxDoor148':{'bottom':(89,566,879,643)},
    'mouseTurn-1':{'boards':(220,251,345,281),'dark':(773,468,996,564)},
    'leafClose':{'bright portal':(602,466,650,492),'shadow':(486,451,560,484),'street':(65,182,272,427)},
    'facadeClose':{'tile':(479,422,516,443),'tree outside':(129,330,296,535)}
}
def photos():
    # Only decode these old PNGs to RGB bytes in memory. No filter or export.
    for name,boxes in regions.items():
        data=[]
        for d in ('midRoom','skyRoom'):
            path=r17/d/'stills'/(name+'.png')
            with path.open('rb') as f:assert unpack('>II',f.read(24)[16:24])==(1152,648)
            img=check_output(['ffmpeg','-nostdin','-v','error','-hwaccel','none','-threads','1','-filter_threads','1',
                              '-i',str(path),'-frames:v','1','-pix_fmt','rgb24','-threads','1','-f','rawvideo','pipe:1'])
            assert len(img)==1152*648*3
            data.append(img)
        for label,(x,y,r,b) in boxes.items():
            a,c=data
            A=B=delta=big=clipped=0;num=(r-x)*(b-y)
            for j in range(y,b):
                for i in range(3*(1152*j+x),3*(1152*j+r),3):
                    p=26*a[i]+62*a[i+1]+12*a[i+2]
                    q=26*c[i]+62*c[i+1]+12*c[i+2]
                    A+=p;B+=q;delta+=abs(p-q);big+=abs(p-q)>=800;clipped+=q>=25000
            print('%13s %21s mean %.2f -> %.2f  MAE %.2f  |dY|>=8 %.2f%%  Y>=250 %.2f%%'%
                  (name,label,A/num/100,B/num/100,delta/num/100,big*100/num,clipped*100/num))

def probe(observed):
    rev={'Assets/Street.metal':'0e7fc545c7799da0afeeca6bd4b21e2873720b8b33f2eba9c4dc4227ebaeee57',
         'Assets/GPU.hpp':'cbfc86cd0e9cad5992fe8878105b9e2a3295c7b9b60bb4d63b928be7a9e64378',
         'MacPlayer/Renderer.mm':'c566de4d12e5339e79befe4e6dd8a06dcf1ec6b15a2dad3eebb9fce6d3c1d7c3',
         'Game/StudioDraw.cpp':'6f4d55aa630865acbcb85f464b3a114811384fba496eaba003fe19ede6cc557b'}
    for key,h in rev.items():
        assert sha256(get(key).read_bytes()).hexdigest()==h,key+' changed, use the fixed view snapshot'
    street=get('Assets/Street.metal').read_text()
    assert 'out.focus=p;' in get('Game/Draw.cpp').read_text()
    assert 'p.x> -6.38f&&p.x< -1.14f&&p.y> -5.73f&&p.y<2.1f&&size<1.38f' in get('Game/StudioDraw.cpp').read_text()
    assert 'if(skylight)depthPass(cmd,4,frame.studioLight);' in get('MacPlayer/Renderer.mm').read_text()
    assert ',1024,1024)' in get('MacPlayer/Renderer.mm').read_text()
    fn=street[street.index('inline float3 lensLight('):street.index('inline Pixel paintTown(')]
    access=street[street.index('inline float lightAccess('):street.index('float boundary(float3')]
    assert access.count('sample_compare(')==5
    gate=street[street.index('    if(f.studio.w>='):street.index('    // A worn oval of speaker cloth')]
    assert gate.count('lightAccess(skyMap')==2 and gate.count('daylight')==3
    # The directional source and closed-form colour expression come from the
    # snapshot. Test both lit and blocked conditions without fabricating a depth map.
    before=gate[gate.index('            float plane='):gate.index('        }\n    }')]
    keys=observed+['leafClose','facadeClose']
    samples='\n'.join('assert(gain(v(%sf,%sf),%sf)==1.f);'%(now[k]['posX'],now[k]['posY'],now[k]['length']) for k in keys)
    def triple(k):return ','.join(now[k][p]+'f' for p in ['eyeX','eyeY','eyeZ'])
    photo='\n'.join('testDoor("%s",v(%s),%sf,%sf);'%(k,triple(k),now[k]['posY'],now[k]['heading']) for k in
                      ['boxDoor115','boxDoor130','boxDoor148','boxDoor178','boxDoor205','boxfinish'])
    art=get('Game/StudioArt.cpp').read_text()
    room=art[art.index('        studioFloor(*this);'):art.index('    });\n    a.rail')]
    program=r'''
#include "StudioGate.hpp"
#include <cassert>
using namespace alley;
using namespace alley::studio_gate;
#include "Studio.hpp"
#include "StudioFloor.hpp"
#include "BanyanWell.hpp"
#include "DarkroomWalls.hpp"
#include "StudioRoof.hpp"
#include "StoryShelf.hpp"
#include "KeepsakeBoard.hpp"
#include "StudioEntry.hpp"
#include "StudioLeaf.hpp"
struct LocalArt: Builder {
    void collect(float opening){
        using namespace alley::darkroom;
''' + room + r'''
        studioEntry(*this);
        for(int side:{-1,1})at(hinge(side,opening),[&]{studioLeaf(*this,side);});
    }
    V vertexAt(size_t j)const{
        auto p=vertices[indices[j]].p;
        return v(p.x,p.y,p.z);
    }
    void checkThroat()const{
        int hits=0;
        for(size_t j=0;j<indices.size();j+=3){
            Bounds box;
            for(int k=0;k<3;k++)box.add(vertexAt(j+k));
            hits+=touchesDoor(box.center(),box.size()*.5f);
        }
        printf("local triangles %zu, doorway box overlaps %d\n",indices.size()/3,hits);
        assert(hits==0);
    }
    // Segment against two-sided triangles; skip endpoints.
    bool blocked(V a,V b) const {
        V d=b-a;
        for(size_t j=0;j<indices.size();j+=3){
            V p=vertexAt(j),e=vertexAt(j+1)-p,f=vertexAt(j+2)-p;
            V h=crossp(d,f);float det=dotp(e,h);
            if(fabsf(det)<1.e-8f)continue;
            V s=a-p;
            float u=dotp(s,h)/det;
            if(u<0||u>1)continue;
            V q=crossp(s,e);
            float w=dotp(d,q)/det;
            if(w<0||u+w>1)continue;
            float t=dotp(f,q)/det;
            if(t>1.e-5f && t<.99999f)return true;
        }
        return false;
    }
};
void checkArt() {
    LocalArt local,closed;
    local.collect(1.f);
    closed.collect(0.f);
    local.checkThroat();
    V a=v(-3.53f,3.65f,.94f),b=v(-3.96f,-1.52f,0);
    V ray=v(.215f,.232f,1.f)*3.5f;
    assert(!local.blocked(a,b) && closed.blocked(a,b));
    assert(!local.blocked(b,b+ray));
    V jamb=v(-4.12f,-1.52f,0);
    assert(local.blocked(jamb,jamb+ray));
    printf("PASS local triangles: open sightline & roof, blocked shut door & adjacent mullion\n");
}
using float3=alley::V;
using std::min;
using std::max;
inline float saturate(float a){return alley::clamp(a);}
inline float smoothstep(float a,float b,float c){return smooth(a,b,c);}
inline float dot(float3 a,float3 b){return dotp(a,b);}
inline float3 reflect(float3 a,float3 n){return a-2.f*dot(a,n)*n;}
#define float3(...) alley::v(__VA_ARGS__)
''' + fn + r'''
float3 response(float3 p,float daylight,float cast) {
    // Test values for a rough horizontal patch, not recovered from an image.
    float3 eye=v(-3.53f,3.65f,.94f),V=unit(eye-p),N=Z,L=unit(v(.1596f,1.f,.564f)),sky=unit(v(.215f,.232f,1));
    float3 diff=v(.278f,.30f,.225f),indirect=v(.48f,.53f,.60f),reflection=v(.034f,.045f,.065f);
    float3 direct=O,F0=v(.04f,.04f,.04f);
    float ao=.91f,rough=.81f;
    float3 hdr=(diff*indirect+reflection)*ao+direct;
    hdr=lensLight(hdr,p,N,V,L,.0f,1.f,daylight,ao,diff,indirect,reflection,direct);
''' + before + r'''
    return hdr;
}
#undef float3
void testDoor(const char* event,V eye,float atY,float yaw) {
    int hit=0,total=0;
    for(float pitch:{-.31f,-.20f,-.09f,.025f})for(float tan:{.51f,.56f,.61f,.66f}){
        Camera c; c.eye=eye;c.tangent=tan;c.angle(yaw,pitch);total++;
        if(throughOpenDoor(c,v(-3.53f,atY),1.f)){
            ++hit;
            // Every intermediate ray lands in the opening as well.
            for(int x=-8;x<=8;x++)for(int y=-8;y<=8;y++){
                V ray=c.forward+(c.right*(float(x)*c.aspect)+c.up*float(y))*(tan/8.f);
                V end=c.eye+ray*((-.27f-c.eye.y)/ray.y);
                assert(ray.y>0.f && end.z>.024f && end.z<1.142f && fabsf(end.x+3.53f)<.436f);
            }
        }
        assert(!throughOpenDoor(c,v(-3.53f,atY),.99f));
    }
    printf("clear cone (model only) %s %d/%d\n",event,hit,total);
}
int main() {
    checkArt();
''' + samples + photo + r'''
    Camera c;c.eye=v(-3.61f,1.44f,.704f);c.angle(3.12f,.01f);
    assert(!misses(c)&&!throughOpenDoor(c,v(-3.53f,1.04f),1));
    c.angle(0,0);assert(misses(c));
    c.eye=v(-1.1f,-4.2f,.5f);c.angle(pi/2.f,0);assert(misses(c));c.angle(-pi/2.f,0);assert(!misses(c));
    assert(touchesDoor(v(-3.61f,-.27f,.704f),v(.02f,.01f,.01f)));
    assert(!touchesDoor(v(-3.61f,.10f,.704f),v(.02f,.01f,.01f)));
    // Sweep three positions/orientations. Reject a visible sample = test failure.
    int visible=0,skips=0;
    for(V pos:{v(-3.53f,.5f,.72f),v(-1.4f,-4.3f,.38f),v(-3.5f,-2.5f,.8f)})
    for(int i=0;i<64;i++)for(float pitch:{-.45f,0.f,.4f}) {
        c.eye=pos;c.angle(i*tau/64.f,pitch);
        bool rejected=misses(c);skips+=rejected;
        for(int xi=0;xi<=5;xi++)for(int yi=0;yi<=5;yi++)for(int zi=0;zi<=3;zi++){
            V point=v(-5.82f+3.0775f*xi/5,-5.44f+5.17f*yi/5,-.008f+3.068f*zi/3);
            V p=c.project(point);
            if(p.x>=0&&p.x<=1&&p.y>=0&&p.y<=1&&p.z>0){visible++;assert(!rejected);}
        }
    }
    printf("camera sweep: conservatively rejected %d poses out of 576, preserved %d visible points\n",skips,visible);
    // An in-bounds displacement of 2 cm across the old edge; run a denser
    // 1 cm sweep as well. LensLight + skylight change linearly in daylight.
    for(float occlusion:{.0f,.43f,1.f}){
        V p=v(-3.96f,-1.52f,0);
        V a=response(p,0,occlusion),b=response(p,1,occlusion);
        for(int i=0;i<=100;i++){
            float w=i*.01f; assert(len(response(p,w,occlusion)-mix(a,b,w))<1.e-6f);
        }
        printf("unit HDR through the door, cast %.2f: Y %.5f -> %.5f\n",occlusion,
         dot(a,v(.26f,.62f,.12f)),dot(b,v(.26f,.62f,.12f)));
    }
    for(int axis=0;axis<5;axis++) {
        auto at=[&](float t){
            V p=v(-3.53f,-2.f);float size=.465f;
            if(axis==0)p.y=2.10f-t;
            if(axis==1)p.x=-1.14f-t;
            if(axis==2)p.x=-6.38f+t;
            if(axis==3)p.y=-5.73f+t;
            if(axis==4)size=1.38f-t;
            return gain(p,size);
        };
        assert(at(-.01f)==0&&at(0.f)==0&&at(1.1f)==1);
        float worst=0;
        for(int i=0;i<110;i++){
            float d=at(.01f*(i+1))-at(.01f*i);
            assert(d>=0.f); worst=max(d,worst);
        }
        printf("gate %d weight jump per +/-1 cm: 1 -> %.6f, max per 1 cm %.6f\n",axis,at(.01f),worst);
    }
}
'''
    with TemporaryDirectory(dir=here) as d:
        env=dict(environ,LC_ALL='C',TMPDIR=d,CLANG_MODULE_CACHE_PATH=d+'/modules')
        run(['clang++','-std=c++20','-O0','-Wall','-Wextra','-Werror','-I',str(here),
             '-I',str(get('Game/Math.hpp').parent),'-x','c++','-','-o','probe'],input=program.encode(),cwd=d,env=env,check=True)
        run([d+'/probe'],cwd=d,env=env,check=True)
    print('PASS CPU checks, 100 active normal/branch shots + both reverse lenses retain gain=1.')
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--photos',action='store_true',help='read selected original frame pairs into memory via single-thread ffmpeg')
    args=ap.parse_args()
    keys=intro()
    light_bounds()
    if args.photos:photos()
    probe(keys)
