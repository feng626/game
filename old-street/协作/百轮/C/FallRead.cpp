// FallRead loft|drag|project|rubble [16:9|16:10|4:3] [calm] [trace]
// CPU geometry only. Read the actual transforms submitted by drawCinema
// and drawRubble/drawChips. No renderer, altered poses, profiles or scene edits.
#include "SodaWatch.hpp"
#include "RiverTrip.hpp"
#include <iterator>
#include <span>
#include <string_view>

namespace {
using namespace alley;

// Only classify the fully cut interior of the two known material tags.
// Leave every transition pixel and unsupported tag for visual review.
bool cutInterior(const Game& g,V point,float tag){
    V line=g.p+Z*(g.size*.341f)-g.camera.eye,rel=point-g.camera.eye;
    float t=dotp(rel,line)/std::max(.01f,len2(line));
    float r=len(rel-t*line)/std::max(.1f,g.size);
    if(tag==2.25f)
        return t<.291f||(t<.973f&&r<.73f+.68f*(1.f-smooth(.28f,.93f,t)));
    // The actual subject depth and whole-module fade only apply in
    // the colour pass. Keep the conservative near-plane guard here.
    if(tag==2.09375f&&g.size>2.81f)return t<.196f;
    if(tag==2.f||tag==2.03125f||tag==2.09375f){
        float street=smooth(1.19f,2.1f,g.size)*(1.f-smooth(9.f,17.f,g.size));
        return t<.196f||(t<.847f&&r<mix(.674f,.062f+.598f*clamp(t),street));
    }
    return false;
}

struct Touch {
    bool raw=false,review=false,near=false;
    int mesh=-1;
    void read(const Game& g,const M& inverse,V point,int id,float tag,const Bounds& bounds,
              std::span<const Vertex> points,std::span<const uint32_t> indices){
        V a=pt(inverse,g.camera.eye),b=pt(inverse,point);
        if(!bitepath::crosses(a,b,bounds.l-.00001f,bounds.h+.00001f))return;
        V ray=b-a;
        float depth=dotp(point-g.camera.eye,g.camera.forward);
        if(depth<=g.camera.nearZ)return;
        auto vertex=[&](uint32_t i){
            auto q=points[indices[i]].p;
            return v(q.x,q.y,q.z);
        };
        for(uint32_t i=0;i+2<indices.size();i+=3){
            V o=vertex(i),u=vertex(i+1)-o,w=vertex(i+2)-o;
            V h=crossp(ray,w),k=crossp(a-o,u);
            float det=dotp(u,h);
            if(fabsf(det)<1.e-10f)continue;
            float x=dotp(a-o,h)/det,y=dotp(ray,k)/det,t=dotp(w,k)/det;
            if(x<0.f||x>1.f||y<0.f||x+y>1.f||t<=0.f||t>=1.f)continue;
            if(t*depth<g.camera.nearZ)continue;
            raw=true;
            if(cutInterior(g,mix(g.camera.eye,point,t),tag))continue;
            if(!review)mesh=id;
            review=true;
            near|=t*depth<g.camera.nearZ+.13f*g.size;
        }
    }
};
struct Totals {
    int raw=0,review=0,near=0,first=-1,mesh=-1,run=0,longest=0,last=-2;
    void take(Touch s,int tick){
        raw+=s.raw;review+=s.review;near+=s.near;
        if(!s.review)return;
        if(first<0){first=tick;mesh=s.mesh;}
        run=last==tick-1?run+1:1;last=tick;longest=std::max(run,longest);
    }
    void print(const char* name)const{
        std::printf(" %s(raw/review/near)=%d/%d/%d run=%d first=%d mesh=%d",
                    name,raw,review,near,longest,first,mesh);
    }
};
struct FallScan {
    Shot shot;
    sodaqa::Peak move,angle,change,downStep,dragStep;
    sodaqa::Screen core,lip,top,bus;
    Totals hits[3]{};
    int count=0,bad=0,maxWood=0,maxLoose=0,maxChips=0,carved=0,midair=0,drawn=0,last=-2;
    Camera prev{};
    V where=O;
    float oldArm=1.f;
    void sample(const Game& g,int tick,bool rubble,bool drag,bool trace){
        ++count;
        const Camera& c=g.camera;
        if(!sodaqa::Watch::finite(c.eye)||!sodaqa::Watch::finite(c.forward)||
           !sodaqa::Watch::finite(c.up)||!sodaqa::Watch::finite(c.right)||
           !std::isfinite(g.cameraDistance+c.tangent+c.nearZ+g.size)||
           c.nearZ<=0.f||g.size<=0.f||c.tangent<=0.f||g.cameraDistance<0.f||
           g.cameraDistance>1.001f||fabsf(len(c.forward)-1.f)>.002f){++bad;return;}
        float step=0.f,turn=0.f;
        if(last==tick-1){
            step=len((c.eye-g.p)-(prev.eye-where))/g.size;
            turn=atan2f(len(crossp(c.forward,prev.forward)),dotp(c.forward,prev.forward))/deg;
            move.take(step,tick);angle.take(turn,tick);change.take(oldArm-g.cameraDistance,tick);
            if(g.dropping())downStep.take(step,tick);
            if(drag)dragStep.take(step,tick);
        }
        prev=c;where=g.p;last=tick;
        V centre=g.p+Z*(g.size*.341f),mouth=g.mouth();
        float h=g.body==Body::Telly?.88f*propSize(Body::Telly).z/propSize(Body::Telly).y:.51f;
        V crown=g.p+Z*(h*g.size);
        V marks[]={centre,mouth,crown};
        bool on=core.sample(c,centre);
        lip.sample(c,mouth);
        if(!rubble&&g.body==Body::Telly)top.sample(c,crown);
        if(g.dropping()){
            ++midair;
            if(!g.has(Body::Toy))bus.sample(c,g.toy()+Z*.044f);
        }
        shot.moving.clear();shot.shadows.clear();shot.carvings.clear();shot.cam=c;
        if(rubble){g.drawRubble(shot);g.drawChips(shot);}
        else g.drawCinema(shot);
        Touch rays[3]{};
        const auto& wood=g.scene->gallery.wood;
        int blocks=0;
        for(const auto& d:shot.moving){
            if(!rubble&&std::find(std::begin(wood),std::end(wood),d.mesh)==std::end(wood))continue;
            ++blocks;
            if(d.mesh<0||d.mesh>=int(g.scene->meshes.size())){++bad;continue;}
            auto& mesh=g.scene->meshes[d.mesh];
            if(!mesh.count)continue;
            M inv=simd_inverse(d.transform);
            if(!sodaqa::Watch::finite(pt(inv))){++bad;continue;}
            auto all=std::span<const uint32_t>(g.scene->indices);
            for(int i=0;i<3;i++)rays[i].read(g,inv,marks[i],d.mesh,d.tint.w,mesh.bounds,
                g.scene->vertices,all.subspan(mesh.start,mesh.count));
        }
        for(const auto& d:shot.carvings){
            if(!d.object||d.object->triangles.empty())continue;
            ++blocks;++carved;
            M inv=simd_inverse(d.transform);
            if(!sodaqa::Watch::finite(pt(inv))){++bad;continue;}
            for(int i=0;i<3;i++)rays[i].read(g,inv,marks[i],-2,d.tint.w,
                d.object->bounds,d.object->points,d.object->triangles);
        }
        if(blocks)++drawn;
        if(rubble){
            maxLoose=std::max(maxLoose,int(g.rubble.size()));
            maxChips=std::max(maxChips,int(g.chips.size()));
        }
        else maxWood=std::max(maxWood,blocks);
        for(int i=0;i<3;i++)hits[i].take(rays[i],tick);
        if(trace||drag)std::printf(
          "fall @%d t=%.4f z=%.4f age=%.4f air=%d n=%d hand=%.4f drag=%d "
          "eye=%.4f,%.4f,%.4f arm=%.4f rel=%.5f deg=%.5f core=%d "
          "raw=%d%d%d review=%d%d%d\n",tick,g.time,g.p.z,g.time-g.movie.dropped,
          int(g.dropping()),blocks,g.manualLook,int(drag),c.eye.x,c.eye.y,c.eye.z,
          g.cameraDistance,step,turn,int(on),int(rays[0].raw),int(rays[1].raw),int(rays[2].raw),
          int(rays[0].review),int(rays[1].review),int(rays[2].review));
    }
    void print()const{
        std::printf("fall n=%d sampledGeometry=%d bad=%d boardMax=%d rubbleMax=%d chipsMax=%d carved=%d air=%d",
                    count,drawn,bad,maxWood,maxLoose,maxChips,carved,midair);
        move.print("rigL");angle.print("deg");change.print("pull");downStep.print("downL");
        dragStep.print("dragL");core.print("core");lip.print("lip");top.print("tvTop");bus.print("toy");
        hits[0].print("centre");hits[1].print("jaw");hits[2].print("upper");
        std::printf("\n");
    }
};
}
int main(int argc,char** argv){
    using namespace alley;
    std::string_view mode=argc>1?argv[1]:"";
    bool town=mode=="rubble",drag=mode=="drag",project=mode=="project";
    bool legal=mode=="loft"||town||drag||project,calm=false,trace=false;
    float aspect=16.f/9.f;
    for(int n=2;n<argc;++n){
        std::string_view a=argv[n];
        if(a=="16:9")aspect=16.f/9.f;
        else if(a=="16:10")aspect=1.6f;
        else if(a=="4:3")aspect=4.f/3.f;
        else if(a=="calm")calm=true;
        else if(a=="trace")trace=true;
        else legal=false;
    }
    if(!legal){
        std::fprintf(stderr,"FallRead loft|drag|project|rubble [16:9|16:10|4:3] [calm] [trace]\n");
        return 64;
    }
    Scene scene;scene.build();Game g(scene);g.relaxed=calm;g.focus(aspect);
    ShopRoutes shop;shop.path=project?ShopRoutes::Projector:ShopRoutes::CrackFloor;
    RiverTrip journey;
    FallScan scan;
    bool nudged=false,ready=false,ended=false;
    int anchor=-1;
    std::printf("FallRead %s aspect=%.5f calm=%d\n",argv[1],aspect,int(calm));
    for(int tick=0;tick<(town?145:58)*120;++tick){
        Input a{};
        if(town)a=journey.input(g);
        else{
            // Let a previous turn finish before cracking the boards. Both
            // runs wait the same time and differ by one horizontal pixel.
            bool wait=!project&&g.movie.all()&&g.movie.upstairs&&!g.movie.hits&&
                      cinema::fragile(g.p,.041f)&&(g.manualLook>0.f||g.time-g.movie.film<1.15f);
            if(!wait)a=shop.input(g);
        }
        bool touch=drag&&!nudged&&g.dropping()&&g.time-g.movie.dropped>=.174f;
        if(touch){
            ready=g.manualLook<=0.f&&g.body==Body::Telly&&g.movie.all()&&!g.isBus();
            g.aim(.0062f,0.f);nudged=true;
        }
        g.step(a);g.cues.clear();
        if(touch&&trace){
            // Isolate what a zero-time focus reconstruction loses on the
            // first frame of the pan. Keep the live journey untouched.
            Game frozen(g);
            frozen.focus(aspect,0.f);
            V from=g.camera.forward,to=frozen.camera.forward;
            float angle=atan2f(len(crossp(from,to)),dotp(from,to))/deg;
            std::printf("reframe @%d dz=%.6f rel=%.6f deg=%.5f\n",tick,
                frozen.camera.eye.z-g.camera.eye.z,len(frozen.camera.eye-g.camera.eye)/g.size,angle);
        }
        if(town){
            if(g.afterBarrier()&&(!g.rubble.empty()||!g.chips.empty()))scan.sample(g,tick,true,false,trace);
            if(g.has(Body::Clock)&&anchor<0)anchor=tick;
            if(anchor>=0&&tick-anchor>180){ended=true;break;}
        }else{
            if(g.movie.hits>=3)scan.sample(g,tick,false,touch,trace);
            if(g.movie.broken>=0.f&&anchor<0)anchor=tick;
            if(g.movie.landing>=0.f&&g.movie.fallen>=0&&g.time-g.movie.broken>1.55f){
                ended=true;break;
            }
        }
        if(scan.bad)break;
    }
    scan.print();
    bool coverage=ended&&anchor>=0&&scan.drawn>0;
    if(town)coverage&=scan.maxLoose>0;
    else coverage&=scan.maxWood==cinema::parts&&scan.midair>0&&(!drag||(nudged&&ready));
    if(!coverage)std::printf("MISS anchor=%d end=%d hits=%d landing=%.3f drag=%d ready=%d\n",
        anchor,int(ended),g.movie.hits,g.movie.landing,int(nudged),int(ready));
    return (scan.bad?1:0)|(coverage?0:2);
}
