#include "Track.hpp"
#include "VentureFrame.hpp"
#include "VentureSurface.hpp"
#include <set>
#include <memory>
using namespace run;

static float area(const Carving& shape){
    assert(!shape.points.empty()&&!shape.triangles.empty());
    assert(shape.triangles.size()%3==0);
    float result=0;
    auto point=[&](size_t i){
        auto id=shape.triangles[i];
        assert(id<shape.points.size());
        auto& a=shape.points[id];auto p=line::surface::position(a);
        assert(valid(p)&&std::isfinite(a.uv.x)&&std::isfinite(a.uv.y));
        assert(simd_all(p>=shape.bounds.l-.001f)&&simd_all(p<=shape.bounds.h+.001f));
        return p;
    };
    for(size_t i=0;i<shape.triangles.size();i+=3){
        V a=point(i),b=point(i+1),c=point(i+2);
        result+=.5f*len(crossp(b-a,c-a));
    }
    return result;
}
static void docks(const Scene& s){
    std::set<K> seen,shards,released;
    int portions=0,whole=0,visited=0;
    for(int j=0;j<int(s.sites.size());j++){
        auto& site=s.sites[j];
        if(!s.patterns[j].full||site.base.y<=quay||site.kind<K::Dock||site.kind>K::Liner||
           !seen.insert(site.kind).second)continue;
        int splits=0,loose=0;
        for(int side:{-1,1})for(float aim:{-.43f,.0f,.39f}){
            auto game=std::make_unique<Game>(s);
            auto& g=*game;
            const auto& a=g.town[j];
            g.size=site.need()*1.16f;g.hasMotion=true;
            g.p=a.pos+across(a.yaw)*((site.half.x+g.size*.3f)*side)+heading(a.yaw)*(aim*site.half.y);
            g.yaw=a.yaw-pi*.5f*side;
            g.strike(j,1,false,true);visited++;
            for(auto& body:g.rubble)if(body.site==j){
                ++loose;released.insert(site.kind);
                bool found=false;
                for(auto& c:g.chips)if(c.site==j&&c.fragment==body.piece){
                    require(bool(c.serving)&&bool(body.shape),"whole mesh in two solvers",j);
                    if(!c.serving||!body.shape)continue;
                    require(c.serving!=body.shape&&len2(c.origin-pt(c.initial,c.serving->bounds.center()))<.00001f,
                            "complementary intake",j);
                    assert(area(*c.serving)>1.e-8f&&area(*body.shape)>1.e-8f);
                    require(!found,"duplicate intake for loose hull",j);
                    found=true;++splits;++portions;shards.insert(site.kind);
                }
                if(!found)whole++;
            }
        }
        printf("water %-19s samples 6 loose %d paired %d\n",goods(site.kind).name,loose,splits);
    }
    printf("pier and ship: %d impacts, %d matched pairs across %zu types, %d whole parts left as debris across %zu types\n",
        visited,portions,shards.size(),whole,released.size());
    require(released.size()>=10&&shards.size()>=5&&portions>=30,"water contact coverage");
}

static void framesAndShells(const Scene& scene){
    auto game=std::make_unique<Game>(scene);Game& g=*game;
    auto& t=g.circuit;t.open(g,{line::Grocer,-1,R::Route,915778});
    auto& rack=t.props[t.stops[line::Grocer].hook[0]];
    V outside=rack.toWorld(v(0,-1,-.07f)),through=rack.toWorld(v(0,1,-.07f));
    require(t.visible(outside,through,-1),"look through shelf opening");
    V bottom=rack.toWorld(v(0,1,-.209f*rack.span.z*2));
    require(!t.visible(rack.toWorld(v(0,-1,-.209f*rack.span.z*2)),bottom,-1),"blocked by timber");
    V surface=line::joinery::closest(rack,rack.at);
    require(len(surface-rack.at)>.13f,"teeth do not bite air in the empty rack");
    std::set<P> tested,real,repeat;
    int tests=0,chips=0;
    for(int i=0;i<int(t.props.size());i++){
        const auto initial=t.props[i];
        auto part=initial.part;
        auto& spec=line::type(part);
        if(spec.bites<=1||part==P::Belt||part==P::Balloon||!tested.insert(part).second)continue;
        int hits=0,twice=0;
        for(V axis:{X,-Y,Z}){
            auto& b=t.props[i];b=initial;
            g.size=std::clamp(spec.need*1.19f,.33f,1.03f);
            V approach=b.at-vec(b.axes,axis)*4.f;
            V contact=line::surface::patch(scene,b,approach);
            t.splinters={};++tests;
            t.shave(g,i,contact,vec(b.axes,axis));
            if(!b.relief.piece)continue;
            auto old=b.relief.piece;
            assert(area(*old)>1.e-9f);
            auto& chip=t.splinters[0];
            assert(chip.patch&&area(*chip.patch)>1.e-9f);
            real.insert(part);++hits;++chips;
            if(spec.bites<=2)continue;
            V opposite=line::surface::patch(scene,b,b.at+vec(b.axes,axis)*4.f);
            t.shave(g,i,opposite,-vec(b.axes,axis));
            if(b.relief.piece!=old){
                assert(b.relief.count==2&&area(*b.relief.piece)>1.e-9f);
                assert(t.splinters[1].patch!=chip.patch&&area(*t.splinters[1].patch)>1.e-9f);
                repeat.insert(part);++twice;
            }
        }
        t.props[i]=initial;
        printf("  %s %d of 3 faces, repeat %d\n",spec.title,hits,twice);
    }
    printf("station model test: %d teeth, %d pieces, %zu/%zu types split, %zu multi-cut\n",tests,chips,real.size(),tested.size(),repeat.size());
    require(real.contains(P::Shelf)&&real.contains(P::Desk)&&real.contains(P::Jam)&&real.contains(P::Bottle)&&
           real.contains(P::Kettle)&&real.contains(P::Sofa)&&repeat.size()>=24&&real.size()>=58&&chips==tests,"interior on furniture and rounded props");
}
int main(){
    setvbuf(stdout,nullptr,_IOLBF,0);
    auto s=std::make_unique<Scene>();s->build();
    docks(*s);framesAndShells(*s);return summary();
}
