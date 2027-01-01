// CPU fixtures only. Link with the current Game objects, no renderer or save.
// 1 = broken invariant. 2 = the selected real meshes did not cover a path.
#include "../../../../Game/CrashLife.hpp"
#include "../../../../Game/ChipHull.hpp"
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <optional>

using namespace alley;
namespace {
using masonry::Block;
using masonry::Stock;
int site=-1;
[[noreturn]] void failure(const char* expr,int line){
    std::fprintf(stderr,"FAIL lot %d, line %d, %s\n",site,line,expr);
    std::exit(1);
}
#define REQUIRE(expr) do{if(!(expr))failure(#expr,__LINE__);}while(false)
bool finite(V a){return std::isfinite(len2(a));}
V position(const Vertex& t){return v(t.p.x,t.p.y,t.p.z);}
struct Evidence {
    std::optional<Block> tyre,mate,window;
    int plates=0,scored=0,wood=0,lamp=0,supported=0,sprays=0;
    int misses=0;
    void need(bool ok,const char* name){
        if(!ok){++misses;std::fprintf(stderr,"MISS %s\n",name);}
    }
};
struct Reward {
    int points,swallowed,townCount,chain,scoops;
    explicit Reward(const Game& g):points(g.points),swallowed(g.swallowed),
        townCount(g.townCount),chain(g.chain),scoops(g.roofScoops){}
    bool operator==(const Reward&)const=default;
};
void step(Game& g){
    g.time+=stepTime;g.tickRubble(stepTime);
    REQUIRE(g.rubble.size()<=masonry::limit&&g.spall.size()<=masonry::flakeLimit);
    for(const auto* list:{&g.rubble,&g.spall})for(const auto& b:*list)
        REQUIRE(finite(b.center)&&finite(b.speed)&&finite(b.omega));
}
void place(Game& g,int j,float side){
    site=j;
    const auto& lot=g.scene->sites[j];
    const auto& a=g.town[j];
    g.size=lot.need();g.time=4.f;
    g.p=a.pos+across(a.yaw)*((lot.half.x+g.size*.29f)*side);
    g.yaw=a.yaw-side*pi*.5f;g.velocity=heading(g.yaw)*1.74f;
}
// The two fragments of a split triangle retain its UV area even when
// the pressed sheet or cracked edges have changed their physical area.
template<class Get> double glassArea(size_t count,Get get){
    REQUIRE(count&&count%3==0);
    double area=0;
    for(size_t i=0;i<count;i+=3){
        auto& t=get(i);
        if((t.params&255u)!=Glass)continue;
        auto a=get(i+1).uv-t.uv,b=get(i+2).uv-t.uv;
        area+=.5*std::abs(double(a.x)*b.y-double(a.y)*b.x);
    }
    return area;
}
double glassArea(const Carving& c){
    return glassArea(c.triangles.size(),[&](size_t i)->const Vertex&{
        return c.points.at(c.triangles[i]);
    });
}
double glassArea(const Scene& s,const Mesh& m){
    return glassArea(m.count,[&](size_t i)->const Vertex&{
        return s.vertices.at(s.indices[m.start+i]);
    });
}
void consistent(double actual,double original){
    REQUIRE(original>.000001);
    REQUIRE(std::abs(actual-original)<.00003+.0007*original);
}
bool checkShape(const Carving& c){
    REQUIRE(!c.points.empty()&&!c.triangles.empty()&&c.triangles.size()%3==0);
    for(auto i:c.triangles)REQUIRE(i<c.points.size());
    bool rim=false;
    for(auto& t:c.points){
        V q=position(t);
        REQUIRE(finite(q)&&finite(v(t.n.x,t.n.y,t.n.z)));
        REQUIRE(len2(simd_clamp(q,c.bounds.l,c.bounds.h)-q)<1.e-8f);
        rim|=(t.params&255u)==SplitGlaze;
    }
    return rim;
}
// Inspect immediately after strike, before any chip has timed out. A
// detachable window is the one sub-mesh that shares its parent's slot.
void owners(const Game& g,int j,Evidence& ev,bool inspect=true){
    const auto& s=*g.scene;
    auto& cut=g.cutPattern(j);
    uint32_t bits=0;
    int jaws=0;
    auto take=[&](int piece){
        REQUIRE(piece>=0&&piece<cut.groups);
        auto bit=cut.fragments[piece].bit;
        REQUIRE(std::has_single_bit(bit)&&!(bits&bit));
        bits|=bit;
    };
    for(auto& c:g.chips)if(c.site==j){
        ++jaws;take(c.fragment);
        if(c.hull&&c.hull->offered)REQUIRE(c.hull->taken<0);
        if(inspect&&c.gravity==6.91f)++ev.sprays;
    }
    REQUIRE(jaws>0);
    for(const auto* list:{&g.rubble,&g.spall})for(auto& b:*list)if(b.site==j){
        REQUIRE(b.piece>=0&&b.piece<cut.groups);
        REQUIRE(b.invMass>0&&simd_all(b.invMoment>0)&&finite(b.speed)&&finite(b.omega));
        REQUIRE(b.issued&&b.split&&b.collateral&&b.ttl>0);
        if(g.roofRun)REQUIRE(b.claimed);
        auto& f=cut.fragments[b.piece];
        REQUIRE(f.next<0);
        if(b.stock!=Stock::Pane)take(b.piece);
        if(b.stock==Stock::Tyre){
            REQUIRE(!b.shape&&f.draw.mesh==s.wheel);
            REQUIRE(len(b.local-pt(f.draw.transform))<1.e-5f);
            float speed=dotp(b.speed,vec(b.axes,Y)),spin=dotp(b.omega,vec(b.axes,X));
            REQUIRE(fabsf(speed+spin*b.half.z)<.0002f);
            // Also check the material point directly beneath the axle
            // in the release frame, including world-up launch on grades.
            V bottom=-vec(b.axes,Z)*b.half.z;
            REQUIRE(fabsf(dotp(b.velocityAt(bottom),vec(b.axes,Y)))<.0002f);
            if(inspect){
                if(!ev.tyre)ev.tyre=b;
                else if(!ev.mate&&ev.tyre->site!=b.site)ev.mate=b;
            }
            continue;
        }
        REQUIRE(b.shape);
        bool rim=checkShape(*b.shape);
        if(b.stock==Stock::Pane){
            auto plate=std::find_if(g.rubble.begin(),g.rubble.end(),[&](auto& parent){
                return parent.site==j&&parent.piece==b.piece&&parent.stock==Stock::Frame;
            });
            REQUIRE(plate!=g.rubble.end()&&plate->shape);
            const auto& m=s.meshes[f.draw.mesh];
            // New dent samples add metal triangles. Check only original
            // glazing for removal of one complete eight-ring assembly.
            size_t old=0,kept=0;
            for(size_t i=m.start;i<m.start+m.count;++i)old+=(s.vertices[s.indices[i]].params&255u)==Glass;
            for(auto id:plate->shape->triangles)kept+=(plate->shape->points[id].params&255u)==Glass;
            REQUIRE(old>kept&&(old-kept)%48==0&&(old-kept)/48>=12&&(old-kept)/48<=40);
            consistent(glassArea(*plate->shape)+glassArea(*b.shape),glassArea(s,m));
            REQUIRE(b.hanging()&&b.claimed);
            if(inspect){
                ev.scored+=rim;
                if(!ev.window||rim)ev.window=b;
            }
        }else if(inspect){
            if(b.stock==Stock::Frame)++ev.plates;
            if(b.stock==Stock::Fixture)++ev.wood;
            if(b.stock==Stock::End)++ev.lamp;
        }
    }
    REQUIRE(bits==g.town[j].removed);
}
int first(const Scene& s,K kind){
    int grouped=-1;
    for(int i=0;i<int(s.sites.size());++i){
        auto& a=s.sites[i];
        if(a.kind!=kind||a.base.y<=.54f||a.base.y>=quay||s.patterns[i].groups<2)continue;
        if(a.group<0)return i;
        if(grouped<0)grouped=i;
    }
    return grouped;
}
void vehicle(const Game& seed,int j,Evidence& ev){
    if(j<0)return;
    const auto& lot=seed.scene->sites[j];
    for(float side:{1.f,-1.f}){
        Game g=seed;
        place(g,j,side);
        g.compact=side<0;
        const float z=lot.kind==K::Bus||lot.kind==K::Tram?1.94f:.63f;
        V at=pt(g.lotRoot(j),v(side*lot.half.x/lot.scale,0,z));
        g.strike(j,goods(lot.kind).hp,false,false,&at);
        REQUIRE(g.town[j].gone()&&g.town[j].removed==g.cutPattern(j).full);
        REQUIRE(g.townCount==seed.townCount+1&&g.swallowed==seed.swallowed+1);
        owners(g,j,ev);
        auto reward=Reward(g);
        auto count=g.chips.size()+g.rubble.size()+g.spall.size();
        g.strike(j,1,false,false,&at);
        REQUIRE(reward==Reward(g)&&count==g.chips.size()+g.rubble.size()+g.spall.size());
        std::printf("lot %d compact %d chips %zu blocks %zu parts %zu\n",j,
                    int(g.compact),g.chips.size(),g.rubble.size(),g.spall.size());
    }
}
void protections(const Game& seed,int j,Evidence& ev){
    REQUIRE(j>=0);
    for(int test=0;test<3;test++){
        Game g=seed;place(g,j,1);
        if(test==0){g.rubble.resize(masonry::limit);g.spall.resize(masonry::flakeLimit);}
        if(test==2)g.roofRun=true;
        g.strike(j,goods(g.scene->sites[j].kind).hp,test==1,false);
        owners(g,j,ev,false);
        if(test<2)REQUIRE(g.chips.size()==size_t(g.cutPattern(j).groups));
        if(test==0)REQUIRE(g.rubble.size()==masonry::limit&&g.spall.size()==masonry::flakeLimit);
        if(test==1)REQUIRE(g.rubble.empty()&&g.spall.empty());
    }
}
// A deliberately sparse test coupon, with no source vertex under the
// tooth. This local scene is separate from the immutable built artwork.
void sparseDoor(const Game& seed){
    Scene s;
    s.wheel=-1;
    V centre=v(.89f,0,1.21f);
    int panel=s.model([&]{s.block(centre,v(.06f,1.89f,1.49f),lacquer(0x94472a),.012f);});
    auto& m=s.meshes[panel];
    const auto before=s.vertices.size();
    s.sites.resize(1);s.patterns.resize(1);
    auto& lot=s.sites[0];site=0;
    lot.kind=K::Car;lot.base=road(0,22);
    auto& cut=s.patterns[0];cut.groups=2;cut.full=3;
    for(int i=0;i<2;++i){
        M tf=trans(Y*(i*2.f));
        Bounds bounds;
        bounds.add(pt(tf,m.bounds.l));bounds.add(pt(tf,m.bounds.h));
        cut.fragments.push_back({{panel,tf,{1,1,1,1}},bounds.center(),1.f,1u<<i,-1,bounds});
    }
    Game g=seed;
    g.scene=&s;g.size=lot.need();g.town[0].pos=lot.base;g.town[0].removed=3;
    auto protectedHull=std::make_shared<ChipHull>();protectedHull->offered=true;
    for(int i=0;i<2;i++){
        FlyingPiece chip{};chip.initial=trans(lot.base);chip.site=0;chip.fragment=i;
        chip.origin=chip.pivot=pt(chip.initial,cut.fragments[i].pivot);
        chip.age=-.01f;chip.speed=O;
        if(i)chip.hull=protectedHull;
        g.chips.push_back(chip);
    }
    const Reward reward(g);
    crashlife::handoff(g,0,3,lot.base+centre+X*.03f,1);
    REQUIRE(g.chips.size()==1&&g.chips.front().hull==protectedHull);
    REQUIRE(g.rubble.size()==1&&g.spall.empty()&&g.rubble.front().shape);
    const auto& shape=*g.rubble.front().shape;
    checkShape(shape);
    REQUIRE(shape.triangles.size()>m.count&&shape.triangles.size()<=m.count+192u);
    float deepest=0;
    for(const auto& t:shape.points)if(t.n.x>.58f){
        V d=position(t)-centre;
        if(fabsf(d.y)<.2f&&fabsf(d.z)<.2f)deepest=std::max(deepest,.03f-d.x);
    }
    REQUIRE(deepest>.018f&&deepest<.15f);
    REQUIRE(before==s.vertices.size()&&reward==Reward(g)&&g.town[0].removed==3);
}
// Two bites in the same time slice intentionally leave negative ages in
// the first batch. The second bite must not transfer the first batch again.
void trunk(const Game& seed,int j,Evidence& ev){
    if(j<0)return;
    const auto& lot=seed.scene->sites[j];
    for(float z:{.31f,1.18f,2.12f}){
        Game g=seed;place(g,j,1);
        V at=pt(g.lotRoot(j),v(.08f,0,z));
        g.strike(j,1,false,false,&at);
        REQUIRE(!g.gone(j)&&g.town[j].removed&&g.townCount==seed.townCount);
        owners(g,j,ev);
        bool pin=!g.rubble.empty()&&g.rubble.front().hanging()&&g.rubble.front().pin->bearing;
        if(pin){
            auto& b=g.rubble.front();
            REQUIRE(!(b.pin->bearing&g.town[j].removed)&&b.pin->release>2*stepTime);
            Game intact=g;
            V anchor=b.localDir(b.pin->pivot-b.center);
            for(int i=1;i<=9&&i*stepTime<b.pin->release-.0001f;++i){
                step(intact);
                REQUIRE(!intact.rubble.empty());
                auto& limb=intact.rubble.front();
                REQUIRE(limb.hanging());
                REQUIRE(len(limb.center+vec(limb.axes,anchor)-b.pin->pivot)<.0001f);
            }
        }
        g.strike(j,goods(lot.kind).hp,false,false,&at);
        REQUIRE(g.gone(j)&&g.townCount==seed.townCount+1);
        owners(g,j,ev,false);
        if(pin){
            step(g);
            REQUIRE(!g.rubble.empty()&&!g.rubble.front().pin);
            ++ev.supported;
        }
    }
    Game shattered=seed;place(shattered,j,-1);
    shattered.strike(j,goods(lot.kind).hp);
    owners(shattered,j,ev);
}
float kinetic(const Block& b){
    V omega=b.localDir(b.omega);
    return .5f*(len2(b.speed)/b.invMass+dotp(omega,omega/b.invMoment));
}
void contact(const Block& original){
    site=original.site;
    for(float y:{22.f,38.f})for(bool reverse:{false,true}){
        std::optional<Block> ref;
        for(float phase:{0.f,.41f,1.19f,2.73f}){
            Block b=original;
            b.axes=rx(phase);
            b.center=road(0,y);
            b.center.z=fracture::bed(b.center)+b.half.z-.002f;
            b.speed=Y*1.63f-Z*.84f;b.omega=-X*2.1f;
            V tap=O;
            float before=kinetic(b);
            REQUIRE(crashlife::tread(b,tap,reverse)>0.f&&finite(tap));
            REQUIRE(kinetic(b)<=before*1.00001f+.000001f);
            if(ref){
                REQUIRE(len(ref->center-b.center)<.00005f);
                REQUIRE(len(ref->speed-b.speed)<.00005f&&len(ref->omega-b.omega)<.00005f);
            }else ref=b;
        }
    }
    Block flat=original;
    flat.axes=ry(pi*.5f);flat.center=road(0,22);
    flat.center.z=fracture::bed(flat.center)+flat.half.x-.002f;
    flat.speed=-Z;flat.omega=O;
    V tap=O;
    REQUIRE(crashlife::tread(flat,tap,true)>0&&finite(tap));
    REQUIRE(flat.center.z>=fracture::bed(flat.center)+flat.half.x-.00001f);
}
// Isolate the pair high over a level section and out of range of the cab.
void exchange(const Game& seed,Block a,Block b){
    site=a.site;
    Game g=seed;
    g.p=road(-31,22);g.nearby.clear();
    a.axes=b.axes=matrix_identity_float4x4;
    a.center=road(0,22,11);b.center=a.center+Y*(a.half.y+b.half.y+.001f);
    a.speed=Y*2.1f;b.speed=a.omega=b.omega=O;
    g.spall={a,b};
    step(g);
    REQUIRE(g.spall.size()==2&&g.spall[1].speed.y>.01f);
    float expected=a.speed.y/a.invMass;
    float actual=g.spall[0].speed.y/a.invMass+g.spall[1].speed.y/b.invMass;
    REQUIRE(fabsf(actual-expected)<.0001f+.0001f*fabsf(expected));
    REQUIRE(Reward(seed)==Reward(g));
}
void market(const Game& seed,const Block& wheel){
    site=wheel.site;
    for(auto kind:{CartOrange,FallenMelon}){
        Game g=seed;
        g.p=road(-31,22);g.nearby.clear();g.food.clear();
        auto b=wheel;
        b.axes=matrix_identity_float4x4;
        b.center=road(0,22,b.half.z+.001f);
        b.impact=.1f;b.age=.28f;
        b.speed=Y*2.15f;b.omega=-X*(b.speed.y/b.half.z);
        float r=kind==CartOrange?foodR[kind]:.199f;
        float h=b.half.z-r-.002f;
        float offset=sqrtf((r+b.half.z)*(r+b.half.z)-h*h)-.0043f;
        Food loose{road(0,22+offset,.003f),kind};
        g.food.assign(9,loose);
        g.chute.fruit=1;g.tow.kind=Tow::Fruit;g.tow.id=6;
        g.food[7].eaten=.71f;
        // In the forward, upper corner of the bounding box but clear of
        // the circular tread. A rectangular proxy would kick it.
        float q=.99f*b.half.z+.65f*r;
        g.food[8].p=b.center+Y*q+Z*(q-r);
        g.food[8].thrown=true;
        auto reward=Reward(g);
        Block direct=b;
        crashlife::rollFruit(g,direct);
        auto& fruit=g.food.front();
        REQUIRE(fruit.velocity.y>.02f&&fruit.rolling&&direct.speed.y<b.speed.y);
        REQUIRE(len((b.speed-direct.speed)/b.invMass-fruit.velocity*(r*r*r))<1.e-5f);
        REQUIRE(kinetic(direct)+.5f*r*r*r*len2(fruit.velocity)<=kinetic(b)+.00001f);
        for(size_t i=1;i<g.food.size();i++)REQUIRE(len2(g.food[i].velocity)==0.f);
        // Exercise the actual Solver::advance hook after first impact.
        g.food.front()=loose;
        g.spall.push_back(b);
        step(g);
        REQUIRE(g.food.front().rolling&&g.food.front().velocity.y>.02f);
        for(size_t i=1;i<g.food.size();i++)REQUIRE(len2(g.food[i].velocity)==0.f);
        REQUIRE(g.food.size()==9&&g.food.front().eaten<0&&reward==Reward(g));
    }
}
void bite(const Game& seed,Block wheel){
    site=wheel.site;
    Game g=seed;
    g.time=3;g.yaw=0;g.size=4.25f;g.p=road(-43,22,12);
    g.nearby.clear();
    wheel.axes=matrix_identity_float4x4;
    wheel.center=g.mouth()+Y*(wheel.half.y+.05f);
    wheel.age=.43f;wheel.impact=.17f;wheel.rest=.42f;wheel.speed=wheel.omega=O;
    g.spall.push_back(wheel);
    auto reward=Reward(g);V at=O;
    REQUIRE(g.biteRubble(g.size,at)&&finite(at)&&g.spall.front().meal>=0);
    REQUIRE(!g.biteRubble(g.size,at));
    for(int i=0;i<34;i++)step(g);
    REQUIRE(g.spall.empty()&&reward==Reward(g));
}
void impact(const Game& seed,Block window){
    site=window.site;
    Game g=seed;
    g.p=road(-31,22);g.nearby.clear();
    window.pin.reset();window.axes=matrix_identity_float4x4;
    window.center=road(0,22);window.center.z=fracture::bed(window.center)+window.half.z+.12f;
    window.speed=-Z*3.2f;window.omega=O;window.age=.17f;
    g.spall.push_back(window);
    for(int i=0;i<45&&g.wreckage.glassBreaks==0;i++)step(g);
    REQUIRE(g.wreckage.glassBreaks==1&&g.spall.size()>=2&&g.spall.size()<=3);
    double sum=0;float mass=0;
    for(auto& b:g.spall){
        REQUIRE(b.stock==Stock::Shard&&b.shape);
        checkShape(*b.shape);sum+=glassArea(*b.shape);mass+=1.f/b.invMass;
        REQUIRE(b.site==window.site&&b.piece==window.piece);
    }
    consistent(sum,glassArea(*window.shape));
    REQUIRE(fabsf(mass*window.invMass-1.f)<.0001f&&Reward(g)==Reward(seed));
}
}
int main(){
    Scene s;s.build();
    const Game seed(s);
    Evidence ev;
    sparseDoor(seed);
    for(int j:{s.busID,s.postID,first(s,K::Scooter),first(s,K::Ice),first(s,K::Car),first(s,K::Tram)})
        vehicle(seed,j,ev);
    protections(seed,s.busID,ev);
    for(K k:{K::Tree,K::Banyan,K::Pole,K::Lamp})trunk(seed,first(s,k),ev);
    if(ev.tyre){
        contact(*ev.tyre);
        bite(seed,*ev.tyre);
        market(seed,*ev.tyre);
        if(ev.mate)exchange(seed,*ev.tyre,*ev.mate);
    }
    if(ev.window)impact(seed,*ev.window);
    std::printf("body %d scored %d wheels %d wood %d lamp %d supports %d sprays %d\n",
                ev.plates,ev.scored,int(ev.tyre.has_value())+int(ev.mate.has_value()),
                ev.wood,ev.lamp,ev.supported,ev.sprays);
    ev.need(ev.tyre&&ev.mate,"two real wheel sources");
    ev.need(ev.plates>0,"pressed bodywork");
    ev.need(ev.window&&ev.scored>0,"original scored glass");
    ev.need(ev.wood>0&&ev.lamp>0,"wood and lamp");
    ev.need(ev.supported>0,"release on losing a bearing");
    if(ev.misses)return 2;
    std::puts("PASS CrashChecks");
}
