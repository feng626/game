// Standalone CPU checks. Build against the latest Game objects, without
// a window, player files, media, generated assets, or a second game build.
#include "../../../Game/Breach.hpp"
#include "../../../Game/RubbleContact.hpp"
#include "../../../Game/Trials.hpp"
#include <cassert>
#include <chrono>
using namespace alley;
namespace {
using masonry::Block;
int lotOf(const Scene& scene,K k){
    for(int i=0;i<int(scene.sites.size());++i)
        if(scene.sites[i].kind==k&&scene.patterns[i].full)return i;
    std::abort();
}
bool healthy(V a){return std::isfinite(len2(a));}
double exterior(const Carving& shape){
    double area=0;
    assert(!shape.triangles.empty()&&shape.triangles.size()%3==0);
    for(size_t i=0;i<shape.triangles.size();i+=3){
        V vtx[3];
        for(int j=0;j<3;++j){
            auto index=shape.triangles[i+j];assert(index<shape.points.size());
            auto& vertex=shape.points[index];
            V p=v(vertex.p.x,vertex.p.y,vertex.p.z);assert(healthy(p));
            assert(len2(p-simd_clamp(p,shape.bounds.l,shape.bounds.h))<1.e-9f);
            vtx[j]=p;
        }
        auto material=shape.points[shape.triangles[i]].params&255u;
        if(material!=SplitBrick&&material!=SplitFibre&&material!=SplitGlaze)
            area+=.5*len(crossp(vtx[1]-vtx[0],vtx[2]-vtx[0]));
    }
    return area;
}
CarvingPtr board(Scene& s){
    auto id=s.model([&]{s.block(O,v(4,.36f,3),wood());});
    auto& m=s.meshes[id];
    CutPattern grid;
    grid.groups=grid.full=1;
    grid.fragments.push_back({{id,matrix_identity_float4x4,{1,1,1,1}},O,3,1,-1,m.bounds});
    CarvingPtr stock;
    double kept=0;
    for(float x:{-1.26f,-.05f,1.13f}){
        auto split=breach::grip(s,grid,0,v(x,-.18f,.017f),Y,1.67f,stock);
        assert(split&&split.rims>0);
        kept+=exterior(*split.serving);
        stock=split.rest;
        assert(fabs(kept+exterior(*stock)-29.04)<.0006);
    }
    auto sheet=std::make_shared<Carving>();
    sheet->bounds=m.bounds;
    for(uint32_t n=m.start;n<m.start+m.count;++n){
        sheet->triangles.push_back(uint32_t(sheet->points.size()));
        sheet->points.push_back(s.vertices[s.indices[n]]);
    }
    printf("Directed cuts: three local cuts, original exterior %.6f m2\n",kept+exterior(*stock));
    return sheet;
}
Block block(int site,V place,V half){
    Block b;
    b.site=site;b.piece=0;b.issued=true;
    b.center=place;b.half=half;b.radius=len(half);b.invMass=1;
    V squared=half*half;b.invMoment=3.f/(squared.yzx+squared.zxy);
    b.ttl=4;
    return b;
}
void step(Game& g,int count){
    int score=g.swallowed,chain=g.chain;
    for(int i=0;i<count;++i){
        g.time+=stepTime;g.tickRubble(stepTime);
        assert(g.swallowed==score&&g.chain==chain);
        assert(g.rubble.size()<=masonry::limit&&g.spall.size()<=masonry::flakeLimit);
        int flying=0;
        for(auto& f:g.wreckage.chips)if(f.age<f.life){
            ++flying;assert(healthy(f.at)&&healthy(f.speed));
        }
        assert(flying==g.wreckage.loose);
        for(auto* pool:{&g.rubble,&g.spall})for(auto& b:*pool){
            assert(healthy(b.speed)&&healthy(b.center)&&healthy(b.omega));
            assert(len(b.speed)<34.01f&&len(b.omega)<13.01f);
        }
    }
}
void hand(const Scene& s,CarvingPtr shape){
    Game g(s);assert(trialStart(g,RoofDash,{}));
    g.p=v(-61,46,13);g.size=5;g.yaw=0;g.nearby.clear();
    V mouth=g.mouth();
    Block b;
    masonry::releaseEnd(b,trans(mouth+Y*.211f),shape,1.f);
    b.site=lotOf(s,K::Home);b.piece=0;b.age=.38f;b.rest=.49f;b.impact=.16f;
    g.rubble.push_back(b);
    Game grip=g;
    assert(masonry::tug(grip,mouth,O,stepTime,false));
    assert(masonry::gripping(grip));
    V hit=masonry::tugPoint(grip);
    assert(len(hit-mouth)<.05f);
    grip.rubble.reserve(26); // addresses have changed
    assert(len(hit-masonry::tugPoint(grip))<.0001f);
    for(int k=0;k<12;++k){
        assert(masonry::tug(grip,mouth+X*.41f,2.f*X,stepTime,false));
        step(grip,1);
    }
    assert(grip.rubble.front().speed.x>.01f&&len(grip.rubble.front().omega)>.001f);
    V before=grip.rubble.front().speed;
    assert(masonry::tug(grip,mouth,5.f*Z,stepTime,true));
    assert(grip.rubble.front().speed.z>before.z);
    assert(!masonry::gripping(grip)&&len2(masonry::tugPoint(grip))==0);
    int score=g.swallowed;V contact=O;
    // A moving object held by its corner can be cut immediately. The
    // tapped position must stay on THIS object instead of a nearby prop.
    Game moving=g;
    moving.rubble.front().speed=X*4;
    moving.rubble.front().impact=-1;moving.rubble.front().rest=0;
    assert(masonry::tug(moving,mouth,O,stepTime,false));
    assert(moving.biteRubble(moving.size,contact)&&len(contact-hit)<.0001f);
    assert(!masonry::gripping(moving)&&moving.wreckage.recuts==1);
    assert(g.biteRubble(g.size,contact));
    assert(g.wreckage.recuts==1&&g.rubble.front().jaw);
    assert(g.roofScoops==1&&g.swallowed==score);
    assert(!g.biteRubble(g.size,contact));
    auto& changed=g.rubble.front();
    assert(fabs(exterior(*changed.shape)+exterior(*changed.jaw->piece)-exterior(*shape))<.0006);
    puts("Grip and bite: stable across relocation, torque at edge, one roof recharge, no food credit");
}
void rooms(const Scene& s){
    int closures=0,panes=0,sets=0,styles=0;
    CarvingPtr glass;int source=-1,cell=-1;
    for(int style=0;style<12;++style){
        int site=-1;
        for(size_t i=0;i<s.sites.size();++i)
            if(s.sites[i].nearID==s.districtHome[style][0]){site=int(i);break;}
        assert(site>=0);
        const auto& grid=s.patterns[site];
        bool used=false;
        for(int i=0;i<grid.groups;++i){
            auto out=breach::loosen(s,s.sites[site].nearID,grid,i,{},O,true,true);
            if(!out.frame)continue;
            size_t count=0;
            for(int j=i;j>=0;j=grid.fragments[j].next)count+=s.meshes[grid.fragments[j].draw.mesh].count;
            size_t after=0;
            for(auto& part:{out.frame,out.pane,out.fixture})if(part){
                after+=part->triangles.size();exterior(*part);
            }
            assert(count==after);
            if(out.pane){++panes;glass=out.pane;source=site;cell=i;}
            if(out.fixture)++sets;
            used=true;++closures;
        }
        styles+=used;
    }
    printf("Room transfer: %d styles, %d released cells, %d windows, %d furniture groups\n",
           styles,closures,panes,sets);
    assert(sets>0&&glass);
    Game g(s);assert(trialStart(g,RoofDash,{}));
    g.p=road(-48,81);g.nearby.clear();
    auto& f=g.spall.emplace_back();
    masonry::releaseEnd(f,trans(road(-53,81,3)-glass->bounds.center()),glass,1.f);
    f.site=source;f.piece=cell;f.stock=masonry::Stock::Pane;
    f.split=f.claimed=f.issued=true;
    for(int i=0;i<180&&!g.wreckage.glassBreaks;++i)step(g,1);
    assert(g.wreckage.glassBreaks==1&&g.spall.size()>=2);
    double area=0;
    for(auto& shard:g.spall){
        assert(shard.stock==masonry::Stock::Shard);
        area+=exterior(*shard.shape);
    }
    assert(fabs(area-exterior(*glass))<.00031);
    printf("Glass: %zu prisms, %.5f m2 original glaze retained\n",g.spall.size(),area);
}
void impact(const Scene& s){
    int wall=-1;
    for(int j=0;j<int(s.sites.size());++j){
        auto& a=s.sites[j];if(a.kind==K::Roof&&a.base.x>0&&a.base.y<4.f){wall=j;break;}
    }
    assert(wall>=0);
    const auto& f=s.sites[wall];V n=-across(f.yaw);
    for(bool spent:{false,true}){
        Game g(s);assert(trialStart(g,RoofDash,{}));
        g.nearby.clear();g.size=g.bonus=9;
        g.p=f.base+n*12;
        auto b=block(lotOf(s,K::Home),f.base+Z*1.67f+n*(f.half.x*.946f+1.23f),v(.57f,.58f,.46f));
        b.age=.28f;b.speed=-n*6.5f;g.rubble.push_back(b);
        if(spent)g.town[wall].hp=1;
        int hp=g.town[wall].hp;
        step(g,38);
        assert(g.wreckage.chainHits==int(!spent));
        assert(g.town[wall].hp==hp-int(!spent)&&!g.gone(wall));
    }
    puts("Neighbour: one transferred hit, protected last HP");
}
void water(const Scene& s){
    Game g(s);assert(trialStart(g,RoofDash,{}));
    g.p=road(62,134);g.nearby.clear();
    int timber=lotOf(s,K::Home),steel=lotOf(s,K::Car);
    for(int site:{timber,steel}){
        auto b=block(site,road(68,site==timber?134:137,1.93f),v(.61f,.32f,.23f));
        b.speed=-Z*.83f;b.omega=X*.4f;
        g.rubble.push_back(b);
    }
    step(g,204);
    assert(g.wreckage.entries==2);
    assert(g.rubble.size()==1&&g.rubble.front().site==timber&&g.rubble.front().floating);
    auto& floater=g.rubble.front();
    assert(fabsf(floater.center.z-waterZ)<.45f);
    printf("River: wooden section at %+.3f m, steel below surface\n",floater.center.z-waterZ);
}
void load(const Scene& s){
    Game g(s);assert(trialStart(g,RoofDash,{}));
    g.size=g.bonus=4;g.p=road(-115,82);g.nearby.clear();
    for(int i=0;i<masonry::limit+masonry::flakeLimit;++i){
        auto b=block(s.sodaCrate,road(-111+1.57f*i,82,.34f),v(.264f,.25f,.34f));
        b.age=.9f;b.ttl=3.73f;b.collision=0;
        if(i%5==3)b.rest=.5f;
        else b.speed=Y*1.4f;
        (i<masonry::limit?g.rubble:g.spall).push_back(b);
    }
    step(g,1);
    auto& field=g.wreckage;
    assert(field.fullRate>0&&field.lowRate>0&&field.asleep>0);
    printf("Bounded pools: %d full rate, %d reduced, %d asleep\n",
           field.fullRate,field.lowRate,field.asleep);
    assert(field.fullRate+field.lowRate+field.asleep==masonry::limit+masonry::flakeLimit);
    auto start=std::chrono::steady_clock::now();
    step(g,540);
    auto cost=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start);
    assert(g.rubble.empty()&&g.spall.empty());
    printf("All bodies retired, %.2f us/step including assertions and empty tail\n",cost.count()/540.);
}
}
int main(){
    setbuf(stdout,nullptr);
    Scene scene;scene.build();
    auto stock=board(scene);
    hand(scene,stock);
    rooms(scene);impact(scene);water(scene);load(scene);
}
