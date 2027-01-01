#include "BellRun.hpp"
#include "../Game/BitePath.hpp"
#include "../MacPlayer/LightBounds.hpp"
#include "../MacPlayer/Foreground.hpp"
#include "../MacPlayer/RoomSight.hpp"
#include <bit>
#include <cassert>
#include <cstdio>
#include <utility>

using namespace alley;
namespace {
bool finite(V p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
int saves=0,invalid=0;
void recover(const Game& g,Game& again){
    auto bytes=snapshot(g);
    if(!resume(again,bytes)){
        std::fprintf(stderr,"Snapshot rejected at %.5f, x=%.4f y=%.4f size=%.4f, soda %.3f/%d, %zu foods\n",
          g.time,g.p.x,g.p.y,g.size,g.soda.lifted,g.soda.down(),g.food.size());std::abort();
    }
    assert(snapshot(again)==bytes);++saves;
}
void reject(const Game& bad){
    Game clean(*bad.scene);auto bytes=snapshot(clean);
    assert(!resume(clean,snapshot(bad)));
    assert(snapshot(clean)==bytes);++invalid;
}
void stands(const Scene& s){
    int released=0,legs=0;
    for(int n:{0,1})for(int side:{0,1})for(int both:{-1,0,7,24,61,134}){
        Game g(s),again(s);
        g.time=3.71f;
        float u=chime::unit(n);
        V peg=pt(chime::base(n),chime::anchor(side));
        if(n){g.busTime=g.streetTime=.5f;g.size=.487f;g.door=1;}
        g.p=road(peg.x+(n?1:-1)*u*.186f,peg.y);
        g.yaw=g.viewYaw=n?pi*.5f:-pi*.5f;
        g.hasMotion=true;V contact=O;
        assert(!g.biteTray(.28f*u,false,contact));
        g.yaw=g.viewYaw=wrap(g.yaw+pi);
        auto& t=g.trays[n];
        const int count=int(g.food.size());
        assert(g.biteTray(.28f*u,false,contact)&&t.bites[side]==1&&len(contact-peg)<.0001f);
        assert(!t.live()&&int(g.food.size())==count);
        recover(g,again);
        for(int j=0;j<6;j++){g.time+=stepTime;g.tickTrays(stepTime);}
        assert(g.biteTray(.28f*u,false,contact)&&t.down(side));
        assert(!g.biteTray(.28f*u,false,contact));
        ++legs;
        for(int k=0;k<772;k++){
            if(both==k){g.crackStand(n,1-side,true);++legs;}
            g.time+=stepTime;g.tickTrays(stepTime);g.tickSoda(stepTime,false);
            if(k==16&&both<0)assert(t.angle*chime::sign(side)<-.013f);
            assert(std::abs(t.angle)<1.35f&&t.z>0&&std::isfinite(t.velocity+t.angular));
            assert(t.remaining()+t.knocks[0]+t.knocks[1]==chime::load);
            if(k==0||k==23||k==42||k==71||k==163||k==449){
                recover(g,again);
                const auto restored=again.trays[n];
                Game clone=g;
                for(int j=0;j<35;j++){
                    again.time+=stepTime;clone.time+=stepTime;
                    again.tickTrays(stepTime);clone.tickTrays(stepTime);
                    auto& live=clone.trays[n];auto& loaded=again.trays[n];
                    assert(loaded.remaining()==live.remaining()&&clone.food.size()==again.food.size());
                    assert(fabsf(loaded.angle-live.angle)<.00001f);
                    for(int h=0;h<chime::load;h++){
                        auto a=live.beads[h],b=loaded.beads[h];
                        assert(a.food==b.food&&fabsf(a.s-b.s)<.0001f);
                    }
                }
                assert(t.remaining()==restored.remaining());
            }
        }
        if(t.remaining())printf("Stand %d side %d delay %d left %d angle %.4f\n",n,side,both,t.remaining(),t.angle);
        assert(t.remaining()==0&&g.food.size()==size_t(count+5));
        if(both<0)assert(t.knocks[side]==5);
        if(!n)assert(g.soda.lifted>=0);
        assert(g.swallowed==0&&g.chain==0);
        for(auto& b:t.beads){
            assert(b.food>=count&&finite(g.food[b.food].p)&&finite(g.food[b.food].velocity));
            assert(g.food[b.food].kind==(n?BigOrange:Marble));released++;
        }
        Game broken=g;
        broken.trays[n].beads[1].food=t.beads[2].food;reject(broken);
        broken=g;broken.trays[n].beads[2].speed=39;reject(broken);
        broken=g;broken.trays[n].knocks[0]++;reject(broken);
    }
    printf("Stands: 24 releases on both sides of two grades, %d legs, %d unique transfers, no free bites\n",legs,released);
}
void deck(const Scene& s){
    using namespace cinema;
    float furthest=0;int hit=0;
    for(V point:{heart,heart+X*.487f,heart-Y*.391f,heart+v(-.442f,.21f)}){
        Game g(s),again(s);
        g.movie.hits=3;g.movie.broken=2.f;g.movie.cracked=1.72f;g.movie.hammer=point;
        g.time=2.f;g.hasMotion=true;
        for(int k=0;k<168;k++){
            float elapsed=k*stepTime;g.time=2.f+elapsed;
            g.advanceBoards(elapsed,false);
            assert(g.stageFall.wood.size()==cinema::parts);
            for(auto& b:g.stageFall.wood){
                assert(finite(b.center)&&finite(b.omega)&&finite(b.speed));
                assert(fabsf(dotp(crossp(vec(b.axes,X),vec(b.axes,Y)),vec(b.axes,Z))-1)<.0005f);
                assert(b.center.z+b.furthest(-Z).z>=-.0025f);
                furthest=std::max(furthest,len(b.center-b.local));
            }
            if(k==29||k==77||k==107||k==151){
                recover(g,again);
                auto& copy=again.stageFall;
                assert(copy.steps==g.stageFall.steps&&copy.wood.size()==parts);
                for(int k=0;k<parts;k++){
                    auto& a=g.stageFall.wood[k];auto& b=copy.wood[k];
                    assert(len(b.center-a.center)<.0001f&&len(b.speed-a.speed)<.0001f);
                }
            }
        }
        int old=int(g.food.size());g.landBoards();g.landBoards();
        for(auto& b:g.stageFall.wood)hit+=b.impact>=0;
        assert(g.movie.fallen==old&&g.food.size()==size_t(old+keep));
        for(int k=0;k<keep;k++)assert(g.food[old+k].kind==RailPiece&&g.food[old+k].p.z>.03f);
        recover(g,again);
    }
    assert(furthest>1.35f&&hit>cinema::parts*2);
    printf("Gallery: four load positions, %d boards, %d first floor contacts, six collectible boards per landing\n",4*cinema::parts,hit);
}
void buildings(const Scene& s){
    int collapsed=0,checks=0,slabs=0,retaken=0,late=0;
    int testedEnds=0,returnedEnds=0,alternate=0;
    float maxLift=0;
    for(auto k:{K::Home,K::Manor,K::Tower,K::Kiosk,K::News,K::Stand,K::Roof}){
        int j=-1;
        for(int n=0;n<int(s.sites.size());++n)if(s.sites[n].kind==k&&s.sites[n].base.y<quay&&s.patterns[n].full){
            j=n;break;
        }
        assert(j>=0);
        auto& lot=s.sites[j];auto& grid=s.patterns[j];
        for(int face=0;face<4;face++){
            Game g(s),again(s);
            assert(trialStart(g,RoofDash,{}));g.hasMotion=true;g.roofRun=false;
            g.size=lot.need();g.bonus=g.size;g.time=18;
            V toward=heading(lot.yaw+pi*.5f*face);
            g.p=lot.base+toward*(.28f*g.size+(face%2?lot.half.x:lot.half.y));
            g.yaw=g.viewYaw=atan2f(-toward.x,-toward.y);
            auto& a=g.town[j];int received=g.swallowed;
            for(int cycle=0;cycle<5&&!g.gone(j);cycle++){
                uint32_t prior=a.removed;
                int force=cycle<3?std::max(1,goods(k).hp/3):20;
                int health=a.hp;size_t old=g.rubble.size();
                g.strike(j,force,false,true);
                assert((a.removed&prior)==prior&&a.hp==std::max(0,health-force));
                assert(a.gone()||a.removed!=grid.full);
                uint32_t set=0;
                for(auto& x:g.rubble)if(x.site==j){
                    uint32_t bit=grid.fragments[x.piece].bit;
                    assert((set&bit)==0&&(a.removed&bit));
                    for(auto& c:g.chips)if(c.site==j)assert(c.fragment!=x.piece);
                    set|=bit;
                }
                assert(g.rubble.size()<=masonry::limit);
                int added=int(g.rubble.size()-old);
                if(!a.gone())collapsed+=added;
                slabs+=added;checks++;
                recover(g,again);
                assert(again.town[j].removed==a.removed&&again.rubble.empty());
                if(!a.gone())assert(len(a.rest-again.town[j].rest)<.0003f);
                if(g.gone(j))break;
                for(int n=0;n<34;n++){
                    g.time+=stepTime;g.tickChips(stepTime);g.tickRubble(stepTime);
                }
            }
            assert(g.gone(j)&&g.swallowed==received+1);
            for(int n=0;n<855;n++){
                g.time+=stepTime;g.tickRubble(stepTime);g.tickChips(stepTime);
                assert(g.rubble.size()<=masonry::limit);
                for(auto& b:g.rubble){
                    assert(finite(b.center)&&finite(b.omega)&&finite(b.speed));
                    assert(len(b.speed)<=34.001f&&len(b.omega)<=11.001f);
                    float orth=dotp(crossp(vec(b.axes,X),vec(b.axes,Y)),vec(b.axes,Z));
                    assert(fabsf(orth-1.f)<.0002f);
                    for(int corner=0;corner<8;corner++){
                        V q=b.center+vec(b.axes,b.half*v(corner&1?1:-1,corner&2?1:-1,corner&4?1:-1));
                        if(ground(q.y)-q.z>std::max(.0064f,maxLift))printf("Sink test=%d lot=%d age=%.4f rest=%.4f frame=%d at %.4f %.4f %.4f depth=%.5f\n",j,b.site,b.age,b.rest,n,q.x,q.y,q.z,ground(q.y)-q.z);
                        maxLift=std::max(maxLift,ground(q.y)-q.z);
                    }
                    if(n==258&&b.impact>=0)late++;
                }
                if(n%43==0){
                    Shot shot;g.drawRubble(shot);
                    for(auto& d:shot.moving)for(auto& c:d.transform.columns)
                        assert(finite(c.xyz)&&std::isfinite(c.w));
                }
                if(n==303){
                    // Both pools now own real surfaces. A separate end
                    // may be in front when the main slab is behind us.
                    auto checkDirection=[&](const masonry::Block& b,bool end){
                        if(b.impact<0)return;
                        Game sub=g;
                        sub.rubble.clear();sub.spall.clear();
                        (end?sub.spall:sub.rubble).push_back(b);
                        sub.size=std::max(2.f,2.8f*b.radius);
                        sub.p=b.center-Y*(sub.size*.49f);sub.p.z=ground(sub.p.y);
                        V hit=O;sub.yaw=pi;
                        assert(!sub.biteRubble(sub.size*.9f,hit));
                        if(end)++testedEnds;
                        sub.yaw=0;
                        if(sub.biteRubble(sub.size*.9f,hit)){
                            assert(dotp(hit-sub.p,heading(sub.yaw))>=0.f);
                            assert(!sub.biteRubble(sub.size*.9f,hit));
                            assert(sub.swallowed==g.swallowed&&sub.chain==g.chain);
                            if(end)++returnedEnds;else ++retaken;
                        }
                        if(!end&&!g.spall.empty()){
                            Game pair=g;pair.rubble={b};
                            pair.yaw=pi;pair.p=sub.p;pair.size=sub.size;
                            if(pair.biteRubble(pair.size*.9f,hit)){
                                assert(pair.rubble.front().meal<0);
                                assert(dotp(hit-pair.p,heading(pair.yaw))>=0.f);
                                assert(std::count_if(pair.spall.begin(),pair.spall.end(),
                                        [](const auto& e){return e.meal>=0;})==1);
                                assert(!pair.biteRubble(pair.size*.9f,hit));
                                assert(pair.swallowed==g.swallowed&&pair.chain==g.chain);
                                ++alternate;
                            }
                        }
                    };
                    if(!g.rubble.empty())checkDirection(g.rubble.front(),false);
                    for(auto& end:g.spall)checkDirection(end,true);
                }
            }
            assert(g.rubble.empty()&&g.swallowed==received+1);
        }
    }
    printf("Structural: %d cuts, %d load losses, %d detached bodies, %d still around 2s later, %d re-bites, max floor penetration %.6fm\n",
           checks,collapsed,slabs,late,retaken,maxLift);
    assert(collapsed>4&&retaken>4&&late>12&&maxLift<.0065f);
    printf("Ends: %d reverse tests, %d retakes, %d valid forward alternatives with a slab behind\n",
           testedEnds,returnedEnds,alternate);
    assert(testedEnds>4&&returnedEnds>0);
}
void neighbourWalls(const Scene& s){
    int wall=-1;
    for(int j=0;j<int(s.sites.size());++j){
        auto& a=s.sites[j];if(a.kind==K::Roof&&a.base.x>0&&a.base.y<4.f){wall=j;break;}
    }
    assert(wall>=0);
    for(int mode=0;mode<3;++mode){
        Game g(s);
        auto& f=s.sites[wall];
        V face=across(f.yaw)*(f.base.x>0?-1.f:1.f);
        masonry::Block b;
        b.site=s.sodaCrate;b.center=f.base+Z*1.66f+face*(f.half.x*.946f+(mode==2?.031f:.623f));
        b.invMass=1;b.invMoment=v(6,6,6);b.half=v(.194f,.157f,.13f);
        b.radius=len(b.half);b.speed=face*(mode==2?4.f:-4.f);b.ttl=5;
        b.collision=0;g.rubble.push_back(b);
        int hp=g.town[wall].hp;
        if(mode==1)g.town[wall].removed=1;
        float offset=0;
        for(int k=0;k<30;++k){
            g.time+=stepTime;g.tickRubble(stepTime);
            auto& hit=g.rubble[0];
            offset=dotp(hit.center-f.base,face)-f.half.x*.946f;
            if(!mode)assert(offset>.115f);
            assert((g.town[wall].hp==hp)&&g.swallowed==0);
        }
        if(!mode)assert(g.rubble[0].wallContacts>0&&offset>.153f);
        else if(mode==1)assert(!g.rubble[0].wallContacts&&offset<-.202f);
        else assert(!g.rubble[0].wallContacts&&offset>.821f);
    }
    puts("Neighbour: deflection by intact shop, no phantom wall at damaged shop, no impulse on shared cornice");
}
void apertures(const Scene& s){
    Shot shot;Game g(s);g.focus(16.f/9);g.compose(shot);
    RoomSight room;room.set(shot,s);assert(room.active);
    auto restore=shot.cam.eye;
    shot.cam.eye.x=fizz::inside-.069f;room.set(shot,s);assert(!room.active);
    shot.cam.eye=restore;shot.shop=0;room.set(shot,s);assert(!room.active);
    shot.shop=1;room.set(shot,s);assert(room.active);
    assert(!room.visible(v(0,-8,2.74f),v(.18f,.12f,.09f)));
    assert(!room.visible(v(3.7f,-4,1.f),v(.13f,.18f,.12f)));
    Random rng{89937};int rays=0;
    for(int j=0;j<180;++j){
        room.eye=v(rng.rnd(-2.53f,2.53f),rng.rnd(-5.38f,-.091f),rng.rnd(.07f,3.06f));
        for(int k=0;k<160;++k){
            const V ends[]={
                v(rng.rnd(-doorHalf,wicket::high),0,rng.rnd(0,3.18f)),
                v(rng.rnd(-shopHalf,shopHalf),0,rng.rnd(1.06f,3.18f)),
                v(rng.rnd(-hatchHalf,hatchHalf),backWall,rng.rnd(0,.857f)),
                v(darkroom::inner,rng.rnd(darkroom::back,darkroom::front),rng.rnd(0,1.48f)),
                v(fizz::inside,rng.rnd(fizz::back,fizz::front),rng.rnd(0,fizz::lintel))
            };
            for(V end:ends){
                V point=room.eye+(end-room.eye)*rng.rnd(1.f,37.f);
                V h=simd_abs(rng.box(1.5f,1.1f,2.7f));
                assert(room.visible(point+rng.box()*h,h));++rays;
            }
        }
    }
    printf("Room: %d ray-linked boxes retained through front, windows, hatch and two side doors, fail-open at walls\n",rays);
}
void shadows(){
    // Construct visible receivers and casters with a true ray in common.
    // The caster can be arbitrarily far outside the camera; none may be lost.
    Random rng{71293};
    int kept=0,removed=0;
    for(int n=0;n<160;n++){
        Camera cam;cam.eye=rng.box(11,16,7);
        cam.tangent=rng.rnd(.22f,.84f);cam.aspect=rng.rnd(.81f,2.45f);
        cam.angle(rng.rnd(-pi,pi),rng.rnd(-1.15f,1.15f));cam.farZ=128;
        V sun=unit(rng.box(.62f,.85f,.3f)+Z*.6f);
        V x=unit(crossp(-sun,Y)),y=crossp(sun,x);
        M map=rows(w4(x/12,0),w4(y/12,0),w4(-sun/44,.5f),V4{0,0,0,1});
        LightBounds test(cam.view(),map,1536,.016f);
        for(int i=0;i<260;i++){
            float t=rng.rnd(.014f,111.4f);
            V q=cam.eye+t*(cam.forward+(cam.right*(cam.aspect*rng.rnd(-1,1))+cam.up*rng.rnd(-1,1))*cam.tangent);
            V h=simd_abs(rng.box(.86f,1.8f,2.63f));
            V caster=q+sun*rng.rnd(.0f,43.9f)+h*rng.box();
            assert(test.reaches(caster,h));kept++;
            if(!test.reaches(cam.eye+rng.box(54,54,34),h))removed++;
        }
    }
    assert(removed>kept/8);
    printf("Directional shadows: %d/41600 ray-linked boxes retained, %d disjoint probes rejected\n",kept,removed);
}
void eastWing(const Scene& s){
    assert(s.sodaCrate>=0&&s.sodaArt.room>=0&&s.sodaArt.ball>=0);
    int runs=0,hit=0,reentry=0,transfers=0;
    for(float aspect:{16.f/9.f,16.f/10.f,4.f/3.f})for(bool relaxed:{false,true})for(bool alt:{false,true}){
        Game g(s),replay(s);
        g.camera.aspect=aspect;g.relaxed=relaxed;replay.relaxed=relaxed;
        BellRun run;run.tail=alt;run.scenic=relaxed;
        if(!alt){g.pinRoom(plan::Soda);assert(g.paper.pin==plan::Soda);recover(g,replay);}
        float door=-1,launchRadius=-1;bool collected=false;
        for(int n=0;n<120*54;n++){
            auto in=run.input(g);
            if(in.fizzShot)launchRadius=fizz::shotRadius(g.size);
            g.step(in);g.cues.clear();
            if(g.soda.lifted>=0&&door<0)door=g.time;
            if(g.nearSoda()&&g.p.x>3.28f){
                assert(g.planVisible()&&g.floorNumber()==0);
                if(g.soda.departed<0&&!alt)assert(g.paper.pin==plan::Soda&&g.paper.waypoint.valid);
            }
            if(door<0)assert(g.soda.entered<0);
            assert(finite(g.p)&&finite(g.camera.eye)&&finite(g.camera.forward));
            if(n%113==21||g.soda.lifted==g.time||g.soda.fired==g.time||
               g.soda.unlocked==g.time||g.soda.entered==g.time){
                recover(g,replay);
                if(g.trays[0].used()){
                    assert(replay.soda.down()==g.soda.down());
                    assert(replay.trays[0].remaining()==g.trays[0].remaining());
                    if(g.soda.shot.flying()){
                        Game other=g;
                        for(int k=0;k<24;k++){
                            replay.step({});other.step({});
                            assert(replay.soda.shot.banks==other.soda.shot.banks);
                            assert(len(replay.soda.shot.p-other.soda.shot.p)<.00036f);
                        }
                    }
                }
            }
            if(n%31==0){
                Shot shot;g.compose(shot);
                assert(shot.biteLight.z>=1.f&&shot.biteLight.z<=2.f&&shot.biteLight.w>=0&&shot.biteLight.w<=1);
                for(auto& d:shot.moving)assert(d.mesh>=0&&int(s.meshes.size())>d.mesh&&finite(pt(d.transform)));
            }
            if(g.soda.fired>=0&&g.time-g.soda.fired>.38f){collected=true;break;}
        }
        if(!collected){
            auto in=run.input(g);
            fprintf(stderr,"Soda body %s %.3f, unlocked %.3f, departed %.3f, fired %.3f, pad %d, timer %.3f, onboard %d\n",power(g.body).name,g.size,g.soda.unlocked,g.soda.departed,g.soda.fired,int(in.fizzShot),g.time-run.changed,int(g.fizzMounted()));
            fprintf(stderr,"Soda stalled in phase %d at %.2f %.2f, yaw %.2f goal %.3f %.3f, side %d, lift %.2f, box %d, pins %d, shop %d bus %.2f hp %d\n",run.phase,
              g.p.x,g.p.y,g.yaw,run.goal.x,run.goal.y,int(alt),g.soda.lifted,g.gone(s.sodaCrate),
              g.soda.down(),g.atShop(),g.busTime,g.town[s.sodaCrate].hp);
        }
        assert(g.paper.pin<0);
        assert(collected&&g.soda.down()==3&&g.soda.unlocked>=0&&g.soda.entered>=0&&g.streetTime>=0);
        assert(g.soda.departed>=0&&g.gone(s.sodaCrate)&&g.trays[0].remaining()==0);
        assert(launchRadius>0&&fabsf(g.soda.shot.radius-launchRadius)<.0001f);
        for(auto& pin:g.soda.pins){
            assert(g.food[pin.cap].kind==Cap&&pin.open>=0&&pin.hit>=0);
            transfers++;
        }
        hit+=g.soda.ball.knocked>=0;
        float last=g.soda.fired;
        g.fireSoda(stepTime,true);assert(g.soda.fired==last);
        recover(g,replay);
        Game bad=g;
        bad.soda.pins[2].cap=bad.soda.pins[0].cap;reject(bad);
        bad=g;bad.soda.fired=g.time+.5f;reject(bad);
        bad=g;bad.soda.ball.axis=Y*3;reject(bad);
        bad=g;bad.soda.shot.radius=4;reject(bad);
        // Drive back through the street door with the same steering axes.
        int phase=0;
        for(int n=0;n<2400&&!(g.nearSoda()&&g.p.y<-.45f);n++){
            V target=phase==0?v(3.116f,.552f):phase==1?v(fizz::doorX,.457f):v(fizz::doorX,-1.102f);
            V d=xy(target-g.p),dir=unit(d);
            if(len(d)<.121f&&phase<2)phase++;
            Input a{};a.x=dotp(dir,across(g.viewYaw));a.y=dotp(dir,heading(g.viewYaw));
            a.turn=clamp(1.43f*wrap(atan2f(d.x,d.y)-g.viewYaw),-1,1);
            g.step(a);g.cues.clear();
        }
        reentry+=g.nearSoda()&&g.p.y<-.45f;runs++;
    }
    printf("Soda: %d fresh control runs, %d shooter strikes, %d caps, %d returns through the same door\n",runs,hit,transfers,reentry);
    assert(hit>=6&&reentry==runs);
}
void shopUpgrade(const Scene& s){
    Game g(s),restored(s);
    int moved=0;
    // Simulate a previous game with the fixed tree, pot and pole in
    // their legacy locations. Preserve all ownership and bite records.
    std::vector<int> ids;
    for(int j=0;j<int(s.sites.size());j++){
        auto& site=s.sites[j];auto& st=g.town[j];
        if(site.kind==K::Banyan&&fabsf(site.base.x-4.84f)<.001f&&site.base.y<0){
            assert(site.base.y<fizz::rear-1.f);
            st.pos=road(4.84f,-4.53f);
        }else if(site.kind==K::Pot&&site.base.x>0&&site.base.y>0&&site.base.y<1.1f){
            st.pos.x=3.814f;
        }else if(site.kind==K::Pot&&site.base.x>2.f&&fabsf(site.base.y+.66f)<.001f){
            st.pos=v(2.275f,-.389f);
            auto& pot=s.groups[site.group].front();
            const auto& m=s.meshes[pot.mesh];
            for(unsigned n=0;n<m.count;++n){
                auto p=s.vertices[s.indices[m.start+n]].p;
                V a=pt(pot.transform,v(p.x,p.y,p.z));
                assert(a.x<fizz::inside&&a.y<-.1f);
            }
        }else if(site.kind==K::Bike&&site.group>=0&&site.base.y>0&&site.base.y<10.f){
            st.pos.z=ground(st.pos.y)+(st.pos.x>0?.093f:.109f);
        }else if(site.kind==K::Pole&&site.base.x>0&&fabsf(site.base.y-1.26f)<.002f){
            st.pos.x=3.525f;
        }else continue;
        ids.push_back(j);moved++;
    }
    assert(moved==6&&resume(restored,snapshot(g)));
    for(int j:ids){
        auto& st=restored.town[j];
        assert(len(st.pos-s.sites[j].base)<.00001f);
        assert(st.hp==g.town[j].hp&&st.removed==g.town[j].removed);
    }
    recover(restored,g);
    puts("East shop: 6 legacy poses restored, every indoor plant vertex clear of wall");
}
void pressure(const Scene& s){
    int legs=0,rolls=0,banks=0,crates=0;
    for(Body form:{Body::Case,Body::Toy,Body::Coach}){
        auto place=[&](Game& g,V at,float yaw=0.f){
            g.time=12.f;g.streetTime=g.busTime=.75f;
            g.body=g.prior=form;g.unlocked.set(int(form));
            g.grounded=true;g.size=.47f;g.yaw=g.viewYaw=yaw;
            g.p=road(at.x,at.y);g.velocity=O;
            // Aim a roof-mounted cannon down its own line, preserving the
            // offset at the muzzle on each vehicle.
            g.fireSoda(stepTime,true);
            assert(!g.soda.shot.flying()&&g.soda.fired<0);
            g.soda.unlocked=g.soda.lifted=3.f;
            g.p-=across(yaw)*dotp(g.fizzMuzzle()-g.p,across(yaw));
            g.p.z=ground(g.p.y);
            g.neighborOrigin=v(-993,-993);g.refreshNeighbors();
        };
        auto shoot=[&](Game& g){
            assert(g.fizzMounted()&&g.fizzPressure()==1);
            int count=g.swallowed;int points=g.points;
            g.fireSoda(stepTime,true);
            auto& b=g.soda.shot;
            assert(b.launched==g.time&&b.radius==fizz::shotRadius(g.size));
            for(int n=0;n<260&&b.flying();++n){
                g.time+=stepTime;g.fireSoda(stepTime,n%8==0);
                assert(b.launched==12.f&&finite(b.p)&&finite(b.speed));
                assert(b.banks>=0&&b.banks<=3);
            }
            assert(!b.flying()&&b.pop>=b.launched);
            assert(count==g.swallowed&&g.points==points);
            g.time=b.launched+fizz::recharge-.031f;g.fireSoda(stepTime,true);
            assert(g.soda.fired==12.f);
            g.time+=.04f;assert(g.fizzPressure()==1.f);
        };
        for(int i:{0,1}){
            Game g(s);
            V target=pt(chime::base(1),chime::anchor(i));
            place(g,target+X*1.14f,-.5f*pi);
            shoot(g);
            if(!g.trays[1].down(i)){
                auto at=g.fizzMuzzle(),q=g.soda.shot.p;
                printf("Pressure miss %d lane %d need %.3f %.3f %.3f muzzle %.3f %.3f %.3f end %.3f %.3f %.3f banks %d t%.3f\n",int(form),i,target.x,target.y,target.z,at.x,at.y,at.z,q.x,q.y,q.z,g.soda.shot.banks,g.soda.shot.pop-12);
            }
            assert(g.trays[1].down(i)&&!g.trays[1].down(1-i));++legs;
            Game a(s);
            place(a,a.baskets[i].base()-Y*1.25f);
            int hp=a.baskets[i].hp;shoot(a);
            assert(hp>1&&a.baskets[i].hp==hp-1);++crates;
        }
        Game g(s);
        place(g,v(4.977f,-3.139f),pi*.5f);
        shoot(g);assert(g.soda.shot.banks>0);banks+=g.soda.shot.banks;
        // No player follows the shot. Check the same out-of-range fence
        // twice, with its progression gate locked and then open. Isolate
        // this span of the street by starting the shot just before it.
        for(bool opened:{false,true}){
            Game far(s);place(far,v(1.98f,7.821f));
            far.bonus=2.61f;far.oranges=opened?10:0;
            far.finishedTime=opened?1.f:-1.f;
            int lot=-1;
            for(int i=0;i<int(s.sites.size());++i)if(s.sites[i].kind==K::Fence&&s.sites[i].base.x>0)lot=i;
            assert(lot>=0&&far.available(lot)==opened);
            auto near=far.nearby;
            assert(std::find(near.begin(),near.end(),lot)==near.end());
            auto& b=far.soda.shot;
            b.speed=Y*7.06f;b.radius=.044f;b.launched=far.soda.fired=far.time;
            b.p=road(2.02f,16.31f,.197f);
            int hp=far.town[lot].hp;
            for(int k=0;k<18&&b.flying()&&b.banks==0;++k){far.time+=stepTime;far.fireSoda(stepTime,false);}
            assert(near==far.nearby&&far.swallowed==0&&far.town[lot].hp==hp-int(opened));
            assert(opened?!b.flying():(b.banks==1&&b.speed.y<0));
        }
        Game a(s);
        place(a,road(.26f,9.102f));
        int j=int(a.food.size());
        Food pick{};pick.p=road(.26f,10.148f);pick.kind=BigOrange;pick.size=1.f;
        a.food.push_back(pick);shoot(a);
        if(!a.food[j].thrown){
            auto at=a.fizzMuzzle(),q=a.soda.shot.p;auto& o=a.food[j];
            printf("Orange miss %d fruit %.3f %.3f %.3f r %.3f muzzle %.3f %.3f %.3f end %.3f %.3f %.3f banks %d t%.3f\n",int(form),o.p.x,o.p.y,o.p.z,foodR[o.kind],at.x,at.y,at.z,q.x,q.y,q.z,a.soda.shot.banks,a.soda.shot.pop-12);
        }
        assert(a.food[j].thrown&&a.food[j].velocity.y<0&&a.food[j].eaten<0);++rolls;
    }
    printf("Pressure: 3 rigs, %d leg hits, %d baskets, %d wall banks, %d fruit returns, reload lock and no free XP\n",legs,crates,banks,rolls);
}
void slopeDetails(const Scene& s){
    int wheels=0,beds=0;
    float maxGap=0,nearest=99;
    for(const auto& lot:s.sites){
        if(lot.group<0||lot.base.y<.1f||lot.base.y>19.f)continue;
        if(lot.kind==K::Bike){
            const M& place=s.groups[lot.group].front().transform;
            for(float x:{-.531f,.531f}){
                V hub=pt(place,v(x,0,.328f));
                float height=cosf(descent(hub.y))*(hub.z-ground(hub.y)-.105f);
                maxGap=std::max(maxGap,fabsf(height-.329f*len(vec(place,X))));
                ++wheels;
            }
        }else if(lot.kind==K::Pot){
            for(int n:s.treeID){
                nearest=std::min(nearest,len(xy(s.sites[n].base-lot.base)));
            }
            ++beds;
        }
    }
    assert(wheels==4&&maxGap<.001f&&beds==19&&nearest>.71f);
    printf("Verge: %d wheels, max slope gap %.6f m, %d pots, nearest trunk %.3f m\n",wheels,maxGap,beds,nearest);
}
void foregroundSweep(){
    int protectedViews=0,fades=0;
    for(float length:{.4f,1.94f,4.5f,7.46f,23.f,91.f}){
        for(bool crown:{false,true})for(int j=0;j<24;j++){
            V axis=unit(heading(j*tau/24)-Z*.31f),at=v(-2.3f,41.7f,9.04f),arm=axis*(2.f*length);
            V h=v(.32f,.15f,.51f)*length;
            auto weight=[&](float t,V shift){
                return foreground::obstruction(at,at+arm,length,at+arm*t+shift,h,crown);
            };
            float prior=weight(0,O);
            for(int k=1;k<=256;k++){
                float t=k/200.f;
                float w=weight(t,O);
                assert(std::isfinite(w)&&w>=0.f&&w<=1.f);
                assert(w<=prior+.0001f&&prior-w<.061f);
                assert(weight(t,across(j*tau/24)*(1.69f*length))==0);
                if(t>=.82f||length<=2.81f)assert(w==0);
                if(w==1.f)++fades;
                if(w==0.f)++protectedViews;
                prior=w;
            }
        }
    }
    assert(fades>0);
    printf("Foreground: 73728 centre and 73728 side samples, %d clear, %d fully yielded, no fade behind player\n",protectedViews,fades);
}
void pressAndRelease(const Scene& s){
    Game g(s);assert(trialStart(g,RoofDash,{}));
    int id=-1;
    for(int j=0;j<int(g.town.size());j++)if(s.sites[j].kind==K::Home){id=j;break;}
    assert(id>=0);g.nearby={id};
    auto& lot=s.sites[id];V front=heading(lot.yaw);
    g.size=7.33f;
    g.p=lot.base+front*(lot.half.y+.413f*g.size);
    g.p.z=ground(g.p.y);
    g.yaw=lot.yaw;g.velocity=O;
    int prior=g.town[id].hp;assert(!g.eatTown(false,true)&&g.town[id].hp==prior);
    g.yaw=wrap(g.yaw+pi);assert(g.eatTown(false,true));
    int hp=g.town[id].hp;assert(hp>0&&hp<prior);
    g.yaw=lot.yaw;assert(!g.eatTown(false,true)&&g.town[id].hp==hp);
    g.yaw=wrap(g.yaw+pi);assert(g.eatTown(false,true)&&g.town[id].hp<hp);
    printf("Turning: rear wall intact before and after a front bite, release and re-engagement confirmed\n");
}
}
int main(int argc,char** argv){
    std::setvbuf(stdout,nullptr,_IOLBF,0);
    Scene s;s.build();
    if(argc>1){
        if(*argv[1]=='e')eastWing(s);
        else if(*argv[1]=='p')pressure(s);
        else if(*argv[1]=='b'){buildings(s);neighbourWalls(s);}
        else return 64;
        return 0;
    }
    slopeDetails(s);foregroundSweep();apertures(s);shadows();stands(s);deck(s);buildings(s);neighbourWalls(s);pressAndRelease(s);pressure(s);shopUpgrade(s);eastWing(s);
    printf("Century PASS: %d exact reloads, %d invalid states rejected without side effects\n",saves,invalid);
}
