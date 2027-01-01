// CPU-only acceptance probe. Link against the same revision's Game/*.o.
// No renderer, audio device, replay file or save directory is used.
#include "../../../Game/ChipReturn.hpp"
#include "../../../Game/ChipRelief.hpp"
#include <bit>
#include <cstdio>
#include <cstdlib>

using namespace alley;
namespace {
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"B / FAIL: %s\n",why);std::abort();}
}
bool finite3(V p){return std::isfinite(len2(p));}
void inspect(const Carving& mesh){
    check(!mesh.triangles.empty()&&mesh.triangles.size()%3==0,"triangle count");
    check(mesh.points.size()<=4608,"relief capacity");
    for(uint32_t k:mesh.triangles){
        check(k<mesh.points.size(),"relief index");
        const auto& t=mesh.points[k];
        V n=fracture::Crease::nrm(t);
        check(finite3(fracture::Crease::pos(t))&&finite3(n)&&
              std::isfinite(t.uv.x)&&std::isfinite(t.uv.y),"nonfinite vertex");
    }
}
void inspect(const FlyingPiece& c){
    check(finite3(c.pivot)&&finite3(c.speed)&&finite3(c.axis)&&
          std::isfinite(c.angle+c.spin+c.duration)&&c.duration>0,"nonfinite flight");
    if(!c.hull)return;
    const auto& h=*c.hull;
    check(h.inertia>0&&h.radius>0&&h.count>0&&h.count<=ChipHull::directions,"support capacity");
    check(h.obstacles>=0&&h.obstacles<=int(h.stops.size()),"stop capacity");
    if(c.age>=0){
        auto foot=fracture::lowest(h,c.pivot,fracture::turn(c.axis,c.angle));
        check(foot.lift<=.0011f,"support under pavement");
    }
}
void toy(Game& g,V position,float q){
    g.p=position;g.size=q;g.yaw=g.viewYaw=0;g.velocity=O;
    g.time=23;g.activeTime=19;g.streetTime=18;g.busTime=16;
    g.body=g.prior=Body::Toy;g.unlocked.set(int(Body::Toy));
    g.automatic=false;g.door=1;g.grounded=true;g.biting=-1;
    g.refreshNeighbors();
}
int site(const Scene& s,K type){
    int best=-1;float distance=1.e10f;
    for(int j=0;j<int(s.sites.size());++j){
        if(s.sites[j].kind!=type||s.patterns[j].groups<2)continue;
        float d=fabsf(s.sites[j].base.y-18.f);
        if(d<distance){distance=d;best=j;}
    }
    return best;
}

// First run the production collision, rig and partition paths, without
// changing even one mesh, location, binding or damage slot in the scene.
void actual(const Scene& scene){
    int hits=0,tracked=0,changed=0,offered=0,landed=0,ready=0;
    for(int id:{scene.sodaCrate,site(scene,K::Box),site(scene,K::Chair),site(scene,K::Fence),
                site(scene,K::Hydrant),site(scene,K::Sign),site(scene,K::Post),site(scene,K::Ice)}){
        if(id<0)continue;
        const Site& lot=scene.sites[id];
        for(float side:{-1.f,1.f}){
            Game g(scene);
            auto& st=g.town[id];
            float q=lot.need();
            V pos=st.pos-across(st.yaw)*side*(lot.half.x+q*.38f);
            pos.z=fracture::bed(pos);
            toy(g,pos,q);
            if(id==scene.sodaCrate)g.soda.lifted=g.time-1;
            g.yaw=g.viewYaw=st.yaw+side*pi*.5f;
            g.camera.eye=pos-heading(g.yaw)*q+Z*q*.55f;g.camera.forward=heading(g.yaw);
            g.strike(id,1,false,true);
            auto removed=st.removed;
            check(removed&&removed!=scene.patterns[id].full&&!st.gone(),"partial bite missing");
            int count=0,panels=0,slots=0;
            uint32_t detached=0;
            for(const auto& c:g.chips){
                inspect(c);
                const auto& part=g.cutPattern(id).fragments[c.fragment];
                check((detached&part.bit)==0,"duplicate cut bit");
                detached|=part.bit;
                if(!c.hull)continue;
                ++count;
                const auto& h=*c.hull;
                check(len2(h.hit-g.lastBite)<1.e-7f,"wrong contact origin");
                check(h.struck>=0&&(g.cutPattern(id).fragments[h.struck].bit&removed),"wrong struck cell");
                if(h.relief){inspect(*h.relief);++panels;}
                if(h.offered)++slots;
            }
            // A vehicle may now hand a real frame or tyre to the long-lived
            // solver. Its bit must leave the fast flight list, and the pane
            // must be a distinct piece strictly paired with that frame.
            uint32_t frames=0,windows=0;
            for(auto* pool:{&g.rubble,&g.spall})for(const auto& part:*pool){
                check(part.site==id&&unsigned(part.piece)<unsigned(g.cutPattern(id).groups),"wrong street owner");
                auto& cell=g.cutPattern(id).fragments[part.piece];
                check(part.issued&&part.invMass>0&&finite3(part.center)&&finite3(part.speed)&&finite3(part.omega),
                      "invalid released part");
                check(cell.next<0&&cell.bit&&(removed&cell.bit),"released outside detached set");
                if(part.stock==masonry::Stock::Pane){
                    check(part.shape&&!(windows&cell.bit),"duplicate side window");
                    windows|=cell.bit;continue;
                }
                if(part.stock==masonry::Stock::Tyre)check(!part.shape&&cell.draw.mesh==scene.wheel,"bad loose wheel");
                else {
                    check(part.stock==masonry::Stock::Frame&&part.shape,"bad released shell");
                    frames|=cell.bit;
                }
                check(!(detached&cell.bit),"duplicate flying and rolled piece");
                detached|=cell.bit;
            }
            check(!(windows&~frames),"loose window missing its frame");
            check(detached==removed,"orphan or duplicated detached piece");
            check(count<=5&&panels<=1&&slots<=1,"per-bite work cap");
            ++hits;tracked+=count;changed+=panels;offered+=slots;
            bool grounded=false,window=false;
            int first=-1,able=-1;
            for(int step=1;step<=216;++step){
                g.time+=stepTime;g.tickChips(stepTime);
                for(const auto& c:g.chips){
                    inspect(c);
                    if(!c.hull)continue;
                    if(!grounded&&c.bounced){grounded=true;first=step;}
                    if(!window&&fracture::ready(c,q)&&
                       fabsf(fracture::restingPoint(g,c,fracture::turn(c.axis,c.angle)).lift)<=.0018f){
                        window=true;able=step;
                    }
                }
                if(step==4||step==28||step==84||step==141){
                    Shot out;g.drawChips(out);g.drawSprays(out);
                    for(const auto& d:out.moving)for(auto col:d.transform.columns)
                        check(std::isfinite(simd_length(col)),"nonfinite moving draw");
                    for(const auto& d:out.carvings)for(auto col:d.transform.columns)
                        check(std::isfinite(simd_length(col)),"nonfinite carving draw");
                    check(out.carvings.size()<=1&&out.shadows.size()<=Shot::maxContacts,"draw cap");
                }
            }
            check(g.chips.empty()&&st.removed==removed,"persistent change during fall");
            landed+=grounded;ready+=window;
            std::printf("B lot=%d %s side=%+.0f mask=%08x hull=%d relief=%d keep=%d floor=%d ready=%d\n",
                        id,goods(lot.kind).name,side,unsigned(removed),count,panels,slots,first,able);
            g.strike(id,100,false,true);
            for(int step=0;step<200;step++){g.tickChips(stepTime);for(const auto& c:g.chips)inspect(c);}
            check(g.chips.empty(),"last bite retirement");
        }
    }
    std::printf("B actual hits=%d hulls=%d reshaped=%d retained=%d landedHits=%d readyHits=%d\n",
                hits,tracked,changed,offered,landed,ready);
    check(hits&&tracked&&offered&&landed&&ready,"real scene has no reachable ground phase");
    check(changed>0,"only synthetic slabs were deformed; inspect real lot meshes");
}

// Analytic fixtures below run only after the untouched scene pass, in
// local memory. They isolate a flat board from the street and other food.
CutPattern slab(Scene& scene,Mat material){
    int m=scene.model([&]{scene.block(O,v(.48f,.19f,.083f),material);});
    CutPattern cut;
    CutPiece piece{};
    piece.draw={m,matrix_identity_float4x4,V4{1,1,1,1}};
    piece.bounds=scene.meshes[m].bounds;piece.bit=1;
    piece.pivot=piece.bounds.center();piece.radius=len(piece.bounds.size())*.5f;
    cut.fragments.push_back(piece);
    cut.groups=1;cut.full=1;
    return cut;
}

std::shared_ptr<ChipHull> bend(const Scene& scene,const CutPattern& cut,Break type){
    biteskin::Contact face;
    V point=v(.137f,.012f,.0415f);
    check(biteskin::touched(scene,cut,0,point,&face)==1&&face.part==0,"surface recovery");
    check(biteskin::touched(scene,cut,1,point)==0,"reselecting an empty hole");
    check(fabsf(dotp(face.normal,Z))>.999f&&fabsf(dotp(face.grain,X))>.999f,"face / grain");
    if(face.normal.z<0)face.normal=-face.normal;
    auto h=std::make_shared<ChipHull>();
    h->struck=0;h->grain=face.grain;h->outward=face.normal;
    fracture::crease(*h,scene,cut,face,type,.7f);
    check(h->panel==0&&bool(h->relief),"closed slab was not reshaped");
    inspect(*h->relief);
    int core=0;
    for(const auto& t:h->relief->points){
        V p=fracture::Crease::pos(t);
        if(type==Break::Steel){
            if(fabsf(p.x)<.24f&&fabsf(p.y)<.095f&&p.z>0&&p.z<.04f)core++;
        }else if((t.color&0xffffffu)==(type==Break::Timber?0xeac081u:type==Break::Clay?0xffdeb1u:0xcfba98u))++core;
    }
    check(core>0,"dent or new core not found");
    std::printf("B synthetic material=%d vertices=%zu triangles=%zu newFace=%d\n",
                int(type),h->relief->points.size(),h->relief->triangles.size()/3,core);
    return h;
}

FlyingPiece board(const Game& g,int id,const std::shared_ptr<ChipHull>& form){
    FlyingPiece c{};
    c.initial=trans(v(0,-1,.27f));c.origin=c.pivot=pt(c.initial);
    c.axis=Z;c.speed=O;c.site=id;c.fragment=0;c.surface=Break::Timber;
    c.duration=1.49f;c.spin=0;c.pad=.04f;
    auto h=std::make_shared<ChipHull>(*form);
    check(fracture::trace(*h,c,*g.scene,g.cutPattern(id)),"support trace");
    h->offered=true;h->pullAt=1.227f;
    fracture::collectStops(g,c,*h);
    c.hull=std::move(h);
    return c;
}
float kinetic(const FlyingPiece& c){
    return len2(c.speed)+c.spin*c.spin*c.hull->inertia;
}
void fixture(Scene& s){
    int box=site(s,K::Box);
    check(box>=0,"no board fixture owner");
    bend(s,slab(s,steel()),Break::Steel);
    bend(s,slab(s,stone()),Break::Stone);
    bend(s,slab(s,Mat(0x924831,Glaze)),Break::Clay);
    auto woodCut=slab(s,wood());
    auto shape=bend(s,woodCut,Break::Timber);
    Game g(s);toy(g,v(0,-1.4f),.86f);
    g.nearby.clear();
    {
        auto seed=g.rng.state;
        V a=v(.1f,-1.f,.2f),b=v(.9f,-1.5f,.3f);
        g.breakSurface(a,Break::Stone,.41f);
        g.breakSurface(b,Break::Timber,.54f);
        g.breakSurface(b+X*.002f,Break::Timber,.54f);
        check(len2(g.sprays[1].origin-a)<1.e-8f&&g.sprays[0].material==Break::Timber&&
              g.rng.state==seed,"same-tick impacts overwrote a distinct patch");
    }
    g.town[box].removed=1;g.town[box].hp=0;g.town[box].eaten=0;
    auto savedCut=std::move(s.patterns[box]);
    s.patterns[box]=woodCut;
    auto savedWalls=std::move(s.walls);
    s.walls={Blocker{v(-.8f,-1.24f,0),v(.8f,-1.22f,.74f),true,s.shopID,1,0,fizz::Pocket}};

    auto c=board(g,box,shape);
    check(c.hull->obstacles>=1,"fixture stop not collected");
    auto sweep=c;
    sweep.speed=v(1.1f,-1.f);
    sweep.pivot+=v(.08f,-.241f);
    float before=kinetic(sweep);
    fracture::stopAtSides(g,sweep,*sweep.hull,c.pivot,0);
    check(sweep.pivot.y> -1.20f&&sweep.speed.x>0&&kinetic(sweep)<before+.0001f,
          "thin wall sweep, tangential slide or energy");
    for(int k=0;k<sweep.hull->count;k++)
        check((sweep.pivot+sweep.hull->support[k]).y>=-1.2201f,"tip crossed closed wall");

    g.chips={c};
    V sentinel=v(91,92,93),tip=sentinel;
    check(!g.biteChip(.72f,tip)&&len2(tip-sentinel)==0,"airborne pickup");
    bool bounced=false;
    for(int tick=0;tick<100;++tick){
        g.tickChips(stepTime);
        auto& b=g.chips.at(0);inspect(b);
        if(b.bounced&&b.speed.z>.1f)bounced=true;
    }
    check(bounced&&fracture::ready(g.chips[0],g.size),"missing rebound or landing");
    float atRest=g.chips[0].pivot.z;
    for(int k=0;k<9;k++)g.tickChips(stepTime);
    check(fabsf(g.chips[0].pivot.z-atRest)<.0003f,"persistent ground jitter");
    check(!g.biteChip(.72f,tip)&&len2(tip-sentinel)==0,"bite through closed wall");
    {
        // The animated lip is just beyond a jamb. A near strip of the
        // same splinter is visible, but the closest corner is blocked.
        const auto closed=s.walls[0];
        V lips=g.mouth();
        s.walls[0].lo.y=lips.y-.048f;s.walls[0].hi.y=lips.y-.027f;
        V hidden=lips-Z*.056f,edge=hidden-Y*.083f;
        fracture::Targets candidates(g.size,1.f);
        candidates.add(hidden+.01f*X,.017f);
        candidates.add(edge,.021f);
        candidates.add(hidden,.009f);
        check(candidates.count==2&&len2(candidates.list[0].tip-hidden)<1.e-8f,"distinct edges");
        int budget=24576;
        V end=O;
        check(!fracture::clearReturn(g,box,lips,candidates.list[0].tip,end,budget),"hidden edge");
        check(fracture::clearReturn(g,box,lips,candidates.list[1].tip,end,budget)&&
              end.y<s.walls[0].lo.y,"visible edge did not retract on near side");
        s.walls[0]=closed;
    }
    g.soda.lifted=g.time-1;
    auto open=c;
    open.speed=v(1.1f,-1.f);open.pivot+=v(.08f,-.241f);
    V expected=open.pivot;
    fracture::stopAtSides(g,open,*open.hull,c.pivot,0);
    check(len2(open.pivot-expected)<1.e-9f,"stale wall after opening");
    g.yaw=pi;
    check(!g.biteChip(.72f,tip),"backward bite");
    g.yaw=0;
    check(!g.biteChip(.06f,tip),"out-of-range bite");
    Game snapshot=g;
    int swallowed=g.swallowed,points=g.points,bites=g.bites;
    auto rng=g.rng.state;
    auto damage=g.town[box].removed;
    check(g.biteChip(.72f,tip)&&finite3(tip),"grounded directed bite");
    check(!g.biteChip(.72f,tip)&&snapshot.chips[0].hull->taken<0,"repeat or shared pickup");
    check(g.rng.state==rng&&g.swallowed==swallowed&&g.points==points&&
          g.bites==bites&&g.town[box].removed==damage,"pickup mutated gameplay");
    float nearest=1.e8f;
    const auto& taken=g.chips[0];
    const auto& tris=taken.hull->relief->triangles;
    auto get=[&](int k){return taken.pivot+fracture::Crease::pos(taken.hull->relief->points[tris[k]]);};
    for(int i=0;i<int(tris.size());i+=3)
        nearest=std::min(nearest,len(tip-biteskin::onTriangle(tip,get(i),get(i+1),get(i+2))));
    check(nearest<.00022f,"bite contact off the visible split");
    for(int i=0;i<28;++i){
        Shot out;g.drawChips(out);
        if(i<20)check(out.carvings.size()==1&&out.moving.empty(),"duplicated or missing replacement");
        if(i==0){
            V shown=pt(out.carvings[0].transform,tip-g.chips[0].pivot);
            check(len(shown-tip)<.00018f,"instantaneous jump on pickup");
        }
        g.tickChips(stepTime);
    }
    check(g.chips.empty(),"taken fragment didn't retire");
    for(int i=0;i<92;++i)snapshot.tickChips(stepTime);
    check(snapshot.chips.empty(),"ignored fragment didn't retire");

    // A temporary flat support must stop carrying a piece as soon as its
    // binding opens, even if the piece was already asleep.
    g.soda.lifted=-1;
    s.walls={Blocker{v(-.8f,-1.6f,0),v(.8f,-.4f,.12f),true,s.shopID,1,0,fizz::Pocket}};
    g.chips={board(g,box,shape)};
    for(int i=0;i<92;++i)g.tickChips(stepTime);
    float high=g.chips.at(0).pivot.z;
    check(high>atRest+.10f&&high<atRest+.13f,"missing upper support");
    g.soda.lifted=g.time-1;
    g.tickChips(stepTime);
    check(g.chips.at(0).pivot.z<high-.0001f,"stayed suspended over vanished support");
    std::printf("B fixture ground=%.5f upper=%.5f tipError=%.7f no duplicate, no score, no RNG\n",
                atRest,high,nearest);
    s.patterns[box]=std::move(savedCut);
    s.walls=std::move(savedWalls);
}
}
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    Scene scene;scene.build();
    actual(scene);
    fixture(scene);
    std::puts("B / debris checks complete");
}
