#include "RiverTrip.hpp"
#include "GroveTour.hpp"
#include "Snapshot.hpp"
#include <string_view>
#include <cassert>
#include <cstdio>
static void tick(Game& g,Input in){g.step(in);g.cues.clear();}
static void sample(const Probe&,const char*,int);
static void route(const Scene& s){
    Probe g(s);g.focus(16.f/9);
    RiverTrip trip;
    for(int k=0;k<4389;k++)tick(g,trip.input(g));
    assert(fabsf(g.p.x+20.914f)<.001f&&g.swallowed==51);
    V root=g.town[2884].pos,c=root+Z*(1.71f*s.sites[2884].scale);
    auto copy=g.camera;
    V eye=c+heading(-1.9f+2*1.072f)*3.38f+Z*2.50f,d=c-eye;
    g.camera.eye=eye;g.camera.tangent=.56f;
    g.camera.angle(atan2f(d.x,d.y),atan2f(d.z,len(xy(d))));
    sample(g,"citrus",4389);g.camera=copy;
    Tour driver;int fall=-1;
    for(int k=4389;k<=4518;k++){
        if(g.town[2884].gone()&&fall<0)fall=k;
        if(k==4389||k==4429||k==4466||k==4518)sample(g,"picker",k);
        Input pad=driver.drive(g,root,.8f,1,true);
        if(fall>=0)pad=k-fall<=80?Input{}:Input{.y=.35f,.bite=true};
        tick(g,pad);
    }
    assert(fall==4452);
}
static V positionAt(const Scene& s,const Draw& d,unsigned k){
    auto& p=s.vertices[s.indices[k]].p;
    return pt(d.transform,v(p.x,p.y,p.z));
}
static float gap(const Scene& s,const Draw& d,V* base=nullptr){
    const auto& mesh=s.meshes[d.mesh];float low=1.e5;
    for(unsigned i=mesh.start;i<mesh.start+mesh.count;i++){
        V p=positionAt(s,d,i);float g=p.z-ground(p.y);
        if(g<low){low=g;if(base)*base=p;}
    }
    return low;
}
static float surface(const Scene& s,V p){
    // Sample the existing grass bed and paving triangles at a point.
    const Draw& land=s.hedgerows.front();auto& m=s.meshes[land.mesh];
    float z=-1.e6;
    auto cross=[](V a,V b){return a.x*b.y-b.x*a.y;};
    for(unsigned i=m.start;i<m.start+m.count;i+=3){
        V a=positionAt(s,land,i),u=positionAt(s,land,i+1)-a,v=positionAt(s,land,i+2)-a;
        float d=cross(u,v);if(fabsf(d)<1.e-9f)continue;
        float x=cross(p-a,v)/d,y=cross(u,p-a)/d;
        if(x>=0&&y>=0&&x+y<=1)z=std::max(z,a.z+x*u.z+y*v.z);
    }
    assert(z>-100);return z;
}
static V4 contactAt(const Shot& s,V q){
    for(auto b:s.shadows)if(len2(xy(b.xyz-q))<1.e-8f&&fabsf(b.z-q.z)<.08f)return b;
    return {};
}
static bool contact(const Shot& s,V q){return contactAt(s,q).w>0;}
static int pass(const Shot& shot){
    Frame f{};f.camera=shot.cam.view();return visibleContacts(f,shot);
}
static const Draw& findOrange(const Game& g,const Shot& s,int j){
    const auto& rig=g.scene->rig[int(Body::Mandarin)];
    for(auto& d:s.moving)if(d.mesh==rig.base){
        V q=pt(d.transform,Z*.437f);
        V expected=pt(g.lotRoot(j),Z*(.437f*propSize(Body::Mandarin).z));
        if(len2(q-expected)<1.e-8f)return d;
    }
    assert(false);return s.moving.front();
}
// Cull the sample points hidden behind this fruit before testing other draws.
static bool hits(const Scene& s,const Draw& fruit,V eye,V q){
    const auto& m=s.meshes[fruit.mesh];V ray=q-eye;
    for(unsigned i=m.start;i<m.start+m.count;i+=3){
        V a=positionAt(s,fruit,i),u=positionAt(s,fruit,i+1)-a,v=positionAt(s,fruit,i+2)-a;
        V r=crossp(ray,v);float det=dotp(u,r);
        if(fabsf(det)<1.e-10f)continue;
        float x=dotp(eye-a,r)/det;if(x<0||x>1)continue;
        V l=crossp(eye-a,u);float y=dotp(ray,l)/det;if(y<0||x+y>1)continue;
        float t=dotp(v,l)/det;if(t>0&&t<1)return true;
    }
    return false;
}
#include "../../第25轮/B/Geometry.hpp"
using namespace geometry;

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

static float term(V4 item,V sample){
    // Outdoor branch of Street.metal, before tone mapping.
    if(item.w<.002f)return 0;
    V q=(sample-item.xyz)/item.w;
    return .65f*clamp(1-len2(xy(q)))*clamp(1-fabsf(q.z));
}
static void sample(const Probe& g,const char* path,int k){
    auto unchanged=snapshot(g);
    Shot a,b;g.before(a);g.after(b);
    assert(snapshot(g)==unchanged);
    auto& s=*g.scene;
    printf("%s%d slots=%zu/%zu pass=%d/%d\n",path,k,a.shadows.size(),b.shadows.size(),pass(a),pass(b));
    for(int j:{2911,2912}){
        V root=g.town[j].pos;auto& d=findOrange(g,b,j);
        V foot=O;gap(s,d,&foot);
        V4 spot=contactAt(b,root);
        V pixel=g.camera.project(pt(d.transform,Z*.437f))*v(1152,648,1);
        if(!spot.w){assert(k==4389&&std::string_view(path)=="picker");continue;}
        struct Candidate{V q;float value;};
        std::vector<Candidate> choices;
        for(int i=0;i<16;i++)for(float arm:{.44f,.62f,.78f,.91f}){
            V x=spot.xyz+heading(tau*i/16)*(spot.w*arm);
            x.z=surface(s,x);
            V px=g.camera.project(x);
            if(px.z<=0||px.z>=19||px.x<0||px.x>1||px.y<0||px.y>1||hits(s,d,g.camera.eye,x))continue;
            choices.push_back({x,term(spot,x)});
        }
        std::sort(choices.begin(),choices.end(),[](Candidate x,Candidate y){return x.value>y.value;});
        float best=0,prev=0;
        for(auto& c:choices){
            if(!openTo(s,b,d,c.q+Z*.00031f))continue;
            for(auto& item:a.shadows)prev=std::max(prev,term(item,c.q));
            best=c.value;break;
        }
        printf(" #%d at %.0f %.0f d=%.3f surface=%.2f error=%.2f tip=%.2fmm r=%.3f clear-of-fruit=%zu/64 term=%.3f->%.3f\n",
            j,pixel.x,pixel.y,len(root-g.p),1000*(surface(s,root)-ground(root.y)),
            1000*(spot.z-surface(s,root)),1000*(foot.z-surface(s,foot)),spot.w,choices.size(),prev,best);
        assert(!contact(a,root)&&fabsf(spot.z-surface(s,root))<.009f);
        if(j==2911||std::string_view(path)=="citrus")assert(best-prev>.45f);
    }
}

struct Scan {
    int n=0,before=0,after=0,peakOld=0,peakNew=0,delta=0,add=0,focus=0,prior=0,missing=0,extended=0,last=-1;
    float change=0,totalChange=0,oldTotal=0,oldJump=0;
    int when=0,most=-1,tested=0;
    float err0=0,err1=0,worst=0;int badId=0;V badPos=O;
    std::vector<float> radii,former;
    void check(const Probe& g,int k){
        auto& s=*g.scene;
        if(radii.empty()){radii.resize(s.sites.size());former.resize(s.sites.size());}
        Shot a,b;g.before(a);g.after(b);
        assert(b.shadows.size()<=32&&a.moving.size()==b.moving.size()&&a.scenery.size()==b.scenery.size());
        auto same=[](const Draw& a,const Draw& b){
            if(a.mesh!=b.mesh||!simd_equal(a.tint,b.tint)||!simd_equal(a.mark,b.mark))return false;
            for(int k=0;k<4;k++)if(!simd_equal(a.transform.columns[k],b.transform.columns[k]))return false;
            return true;
        };
        assert(std::equal(a.moving.begin(),a.moving.end(),b.moving.begin(),same));
        assert(std::equal(a.scenery.begin(),a.scenery.end(),b.scenery.begin(),same));
        for(size_t i=0;i<3;i++)assert(simd_length(a.shadows.at(i)-b.shadows.at(i))<1.e-6f);
        int u=pass(a),v=pass(b);before+=u;after+=v;n++;
        peakOld=std::max(peakOld,u);peakNew=std::max(peakNew,v);delta=std::max(delta,v-u);
        int more=0;
        for(int j:g.routes){
            if(s.sites[j].kind!=K::Mandarin)continue;
            const auto& state=g.town[j];V at=state.pos;
            float was=contactAt(a,at).w,r=contactAt(b,at).w,d=len(at-g.p);
            if(state.gone()){assert(!r);continue;}
            if(was>0){prior++;if(r<was-.00001f)missing++;}
            if(r>0&&was==0)more++;
            if(k%13==0&&r>.2f&&at.y<16.7f&&at.y>-31.f&&at.x< -12.5f&&at.x> -54.f){
                float z=surface(s,at);
                float er=fabsf(z-contactAt(b,at).z);
                if(er>worst){worst=er;badId=j;badPos=at;}
                err0+=fabsf(z-ground(at.y)-.015f);err1+=er;tested++;
            }
            if(r>.20f&&d>9)extended++;
            if(d<5){focus++;assert(r>0);}
            if(k==last+1){
                float diff=fabsf(r-radii[j]),diff0=fabsf(was-former[j]);
                if(diff>change){change=diff;when=k;most=j;}
                oldJump=std::max(oldJump,diff0);totalChange+=diff;oldTotal+=diff0;
            }
            radii[j]=r;former[j]=was;
        }
        add=std::max(add,more);
        last=k;
    }
    void report(const char* which){
        assert(tested>200&&err1<.30f*err0&&worst<.03f);
        printf("land n=%d meanAbs %.2f->%.2f mm worst %.2f mm #%d (%.3f,%.3f)\n",tested,1000*err0/tested,1000*err1/tested,1000*worst,badId,badPos.x,badPos.y);
        assert(missing==0&&add<=4&&delta<=4&&peakNew<=peakOld);
        printf("%s k=%d frames=%d pass %.3f -> %.3f peak %d->%d inc<=%d add<=%d near=%d old=%d missing=%d 9m=%d maxDelta=%.4f->%.4f @%d#%d summed=%.2f->%.2f\n",which,last,n,before/float(n),after/float(n),peakOld,peakNew,delta,add,focus,prior,missing,extended,oldJump,change,when,most,oldTotal,totalChange);
    }
};
static void compare(const Scene& s){
    for(auto route:{grove_tour::Route::Bus,grove_tour::Route::Dent}){
        GroveTour tour(route);Probe g(s);g.focus(16.f/9);Scan record;
        for(int k=0;;k++){
            if(k>=2500)record.check(g,k);
            if(tour.done())break;
            tick(g,tour.input(g));
        }
        assert(record.change<.030f);
        record.report(route==grove_tour::Route::Bus?"Bus":"Dent");
    }
    Probe g(s);g.focus(16.f/9);RiverTrip trip;Scan grove;
    for(int k=0;k<=6145;k++){
        if(k>=4030)grove.check(g,k);
        tick(g,trip.input(g));
    }
    assert(grove.extended>250&&grove.change<.08f);
    grove.report("River");
}

int main(){setbuf(stdout,nullptr);Scene s{};s.build();route(s);compare(s);}
