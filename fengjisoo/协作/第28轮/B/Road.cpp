#include "Play.hpp"
#include "Snapshot.hpp"
#include "Tour.hpp"
#include "Geometry.hpp"
#include <map>
#include <string_view>
#include <cassert>
#include <cstdio>
using namespace alley;
using namespace geometry;

static bool old=false;
constexpr V pixels={1152,648,1};
static void tick(Game& g,Input in={.y=1,.bite=true}){g.step(in);g.cues.clear();}
static void saved(const Game& g){
    auto bytes=snapshot(g);
    Game copy(*g.scene);
    assert(resume(copy,bytes)&&snapshot(copy)==bytes);
}
static uint64_t hash(const Game& g){
    uint64_t result=14695981039346656037ull;
    for(auto c:snapshot(g))result=(result^uint8_t(c))*1099511628211ull;
    return result;
}

// Focus on the original market approach. Measure the submitted triangles,
// not a bounding box or the simulation's proxy point.
struct RoadSample{
    float z=1.e8f,high=-1.e8f;
    Bounds screen;
    V point=O;
    RoadSample(const Scene& s,const Camera& cam,const Draw& d){
        const auto& m=s.meshes[d.mesh];
        for(uint32_t i=m.start;i<m.start+m.count;i++){
            auto& a=s.vertices[s.indices[i]].p;
            V q=pt(d.transform,v(a.x,a.y,a.z));
            float gap=q.z-ground(q.y);
            if(gap<z){z=gap;point=q;}
            high=std::max(high,gap);
            screen.add(cam.project(q)*pixels);
        }
    }
    bool inView()const{return screen.h.x>0&&screen.l.x<1152&&screen.h.y>0&&screen.l.y<648&&screen.l.z>0;}
};
static int group(const Scene& s,int m){
    if(m==s.plankEnd)return 0;
    if(m==s.flakes[int(Break::Timber)])return 1;
    if(m==s.flakes[int(Break::Stone)])return 2;
    if(m==s.flakes[int(Break::Foam)])return 3;
    return -1;
}
static const char* label[]={"board","wood","stone","foam"};
static M original(const Broken& d,float k){
    if(d.mesh>=0){
        float t=d.stopped<0?d.age:d.stopped;
        float f=d.stopped<0?0:smooth(0,.123f,d.age-t);
        float roll=t*d.spin.x;
        return trans(d.p)*rx(descent(d.p.y)*f)*rz(d.azimuth+d.spin.z*t)*
               rx(wrap(roll)*(1-f))*ry(wrap(roll*.781f)*(1-f))*scale(k);
    }
    float a=d.bounces>2?0:d.age*d.spin.x;
    return trans(d.p)*rz(d.age*d.spin.z)*rx(a)*ry(a*.85)*scale(k);
}

// A conservative sight line for a few selected steps. Check both sides of
// triangles, treating even alpha-cutout meshes as opaque. This is not a render.
static bool openTo(const Scene& s,const Shot& shot,const Draw& skip,V point){
    V start=shot.cam.eye;
    Bounds ray;ray.add(start);ray.add(point);
    for(auto list:{&s.fixed,&shot.scenery,&shot.moving})for(auto& d:*list){
        if(&d==&skip)continue;
        auto& mesh=s.meshes[d.mesh];auto& b=mesh.bounds;
        V mid=pt(d.transform,b.center()),h=b.size()*.5f;
        V half=simd_abs(vec(d.transform,X*h.x))+simd_abs(vec(d.transform,Y*h.y))+simd_abs(vec(d.transform,Z*h.z));
        if(!overlaps(ray,{mid-half,mid+half}))continue;
        auto vert=[&](uint32_t i){
            const auto& p=s.vertices[s.indices[i]].p;
            return pt(d.transform,v(p.x,p.y,p.z));
        };
        for(uint32_t i=mesh.start;i<mesh.start+mesh.count;i+=3){
            Triangle t{vert(i),vert(i+1),vert(i+2),{}};
            if(through(start,point,t))return false;
        }
    }
    return true;
}
struct Stats{
    int n=0,seen=0,hidden=0,sink=0,touch=0,rest=0,recheck=0,moved=0;
    int peakStep=0,settledStep=0;
    float spin=0,peak=0,worst=0,high=0,pixel=0;
    V location=O;
    std::map<float,V> axes;
    void print(const char* name){
        printf(" %-5s %d projected=%d pierced=%d buried=%d max=%.3fmm %.2fpx k%d @%.0f,%.0f touch=%d err%.3fmm rest=%d max%.3fmm k%d yaw=%d/%d %.3fdeg\n",
            name,n,seen,sink,hidden,1000*peak,pixel,peakStep,location.x,location.y,touch,worst*1000,rest,high*1000,settledStep,moved,recheck,spin/deg);
    }
};
struct Run{
    Stats stats[4]{};
    int steps=0,checks=0,unchanged=0,indices=0,busiest=0;
    void scan(Game& g,int frame,int mode){
        auto& s=*g.scene;Shot shot{};
        g.compose(shot);
        // Choose a single, repeatable witness from the original geometry.
        int pick=mode==0?(frame==1578?2:frame==1697?3:frame==1725?0:-1):
                 mode==2?(frame==2064?1:frame==2156?0:-1):-1;
        const Draw* target=nullptr;float lowest=1.e6f;
        std::vector<const Draw*> emitted;
        for(auto& d:shot.moving)if(group(s,d.mesh)>=0)emitted.push_back(&d);
        size_t index=0;int reads=0;
        for(auto& d:g.debris){
            if(d.type<EffectTotal)continue;
            float k=d.size*(1-smooth(.73f,1,d.age/d.ttl));
            int m=d.mesh>=0?d.mesh:s.flakes[int(d.type)-EffectTotal];
            int j=group(s,m);
            if(j<0||k<=.001f)continue;
            const Draw& draw=*emitted.at(index++);
            assert(draw.mesh==m&&draw.mark.w==0&&draw.tint.w==1);
            assert(len(xy(pt(draw.transform)-d.p))<1.e-5f);
            assert(fabsf(len(vec(draw.transform,X))-k)<1.e-5f);
            checks++;
            M prior=original(d,k);
            if(old||fabsf(d.p.x)>=3.21f||d.p.y<=12.55f||d.p.y>=20.1f){
                assert(error(prior,draw.transform)<.00001f);unchanged++;
            }
            // Upper bound for the extra indexed support loop, including cases
            // skipped by the air-height and edge tests.
            if(!old&&j!=1&&(d.stopped<0||d.age-d.stopped<.123f)&&
               fabsf(d.p.x)<3.21f&&d.p.y>12.55f&&d.p.y<20.1f)
                reads+=s.meshes[m].count;
            if(fabsf(d.p.x)>2.8f||d.p.y<15.6f||d.p.y>19.75f)continue;
            if(pick==j){
                Draw was=draw;was.transform=prior;
                RoadSample before(s,shot.cam,was);
                if(before.inView()&&before.z<lowest){target=&draw;lowest=before.z;}
            }
            auto& st=stats[j];
            RoadSample here(s,g.camera,draw);st.n++;
            if(!old)assert(here.z>-.00001f);
            if(d.bounces&&fabsf(d.p.z-ground(d.p.y)-d.rest)<.00001f){
                st.touch++;
                st.worst=std::max(st.worst,fabsf(here.z));
                if(!old)assert(fabsf(here.z)<.00001f);
            }
            if(d.stopped>=0&&d.age-d.stopped>.125f){
                st.rest++;
                if(fabsf(here.z)>st.high){st.high=fabsf(here.z);st.settledStep=frame;}
                V x=unit(vec(draw.transform,X));
                if(st.axes.count(d.spin.x)){
                    float theta=2*asinf(clamp(.5f*len(x-st.axes.at(d.spin.x))));
                    st.recheck++;
                    if(theta>.0001f)st.moved++;
                    st.spin=std::max(st.spin,theta);
                    if(!old)assert(theta<.0001f);
                }
                st.axes[d.spin.x]=x;
            }
            if(!here.inView())continue;
            st.seen++;
            if(here.z<-.004f)st.sink++;
            if(here.high<-.001f)st.hidden++;
            if(-here.z-.001f>st.peak){
                st.peak=-here.z-.001f;st.peakStep=frame;
                V q=g.camera.project(here.point)*pixels;
                st.location=g.camera.project(here.point+Z*st.peak)*pixels;
                st.pixel=len(xy(q-st.location));
            }
        }
        assert(index==emitted.size());
        if(pick>=0){
            assert(target&&lowest<-.03f);
            RoadSample sample(s,shot.cam,*target);
            V at=sample.point,foot=road(at.x,at.y,.0005f);
            V q=shot.cam.project(foot)*pixels;
            assert(openTo(s,shot,*target,foot)&&openTo(s,shot,*target,pt(target->transform)));
            if(!old)assert(sample.z>=-.00001f&&sample.z<.0002f);
            printf(" witness k%d %s tip(%.3f,%.3f) screen(%.1f %.1f) grade=%.3fmm clear\n",
                   frame,label[pick],at.x,at.y,q.x,q.y,sample.z*1000);
        }
        indices+=reads;busiest=std::max(busiest,reads);steps++;
    }
};

static void route(Scene& s,int mode){
    Game g(s);g.focus(16.f/9);Tour tour;tour.route=mode==3;
    if(mode==1)g.aim(8.f*deg,0);
    printf("mode %d\n",mode);Run full;
    int stop[]={1780,1944,2220,2370,1850};
    for(int k=1;k<=stop[mode];k++){
        Input in={.y=1,.bite=true};
        if(mode==2||mode==3)in=tour.input(g);
        if(mode==4&&k>1658)in=k<=1714?Input{}:k<=1762?Input{.y=-1}:Input{};
        tick(g,in);
        if(g.p.y<14.63f)continue;
        for(int j=0;j<int(g.town.size());j++)if(g.town[j].hit==g.time){
            auto kind=s.sites[j].kind;
            if(kind==K::Box||kind==K::Fence||kind==K::Marker){
                printf(" k%d %s #%d hp=%d bit=%x\n",k,goods(kind).name,j,g.town[j].hp,g.town[j].removed);
                saved(g);
            }
        }
        if((mode==0||mode==4)&&k==1633){
            assert(fabsf(g.p.x-.375f)<.001f&&fabsf(g.p.y-18.227f)<.002f&&g.swallowed==23);
        }
        full.scan(g,k,mode);
    }
    for(int j=0;j<4;j++)full.stats[j].print(label[j]);
    constexpr uint64_t control[]={0x2be4515ffe17dafbull,0x36b254950090b9caull,
        0xaba01424dcd63922ull,0x6f0baec8e6a4b475ull,0x1101acc6295fc8d7ull};
    assert(hash(g)==control[mode]);
    if(mode==0){
        assert(full.stats[2].touch>600&&full.stats[0].rest>75);
        if(old)assert(full.stats[2].sink>470&&full.stats[2].moved>350);
    }
    if(mode==4)assert(g.town[132].hp==1&&g.swallowed==24);
    saved(g);
    printf("%d checks=%d fixed=%d steps=%d maxReadsTotal=%d peak=%d y=%.3f eaten=%d %llx\n",mode,full.checks,full.unchanged,full.steps,full.indices,full.busiest,g.p.y,g.swallowed,(unsigned long long)hash(g));
}
int main(int argc,char**argv){
    setbuf(stdout,nullptr);
    for(int i=1;i<argc;i++)old|=std::string_view(argv[i])=="--base";
    Scene s{};s.build();
    assert(s.meshes.size()==2807);
    printf("meshes=%zu\n",s.meshes.size());
    for(int mode:{0,1,2,3,4})route(s,mode);
}
