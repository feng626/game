#include "Play.hpp"
#include "BitePath.hpp"

namespace alley {
namespace chime {
M base(int station){
    return trans(road(x(station),y(station),.002f))*rx(descent(y(station)))*scale(unit(station));
}
static bool present(const Game& g,int shelf){
    if(shelf==0)return !g.brokenShop();
    return true;
}
// Semi-implicit rigid beam with a vertical centre coordinate and pitch.
// Normal impulses act at the two board corners and surviving leg joints.
// The hinge is not an animation. A new bite can remove a leg mid-swing.
static float settle(Tray& t,float gravity,float dt){
    constexpr float inertia=(end*end+.021f*.021f)/3.f;
    t.velocity-=gravity*dt;
    t.z+=t.velocity*dt;t.angle+=t.angular*dt;
    float knock=0;
    auto support=[&](float lever,float plane){
        float overlap=plane-t.surface(lever);
        if(overlap<=0)return;
        float r=lever*cosf(t.angle),inv=1.f/(1.f+r*r/inertia);
        float approach=t.velocity+r*t.angular;
        t.z+=overlap*inv;t.angle+=overlap*r*inv/inertia;
        if(approach>=0.f)return;
        knock=std::max(knock,-approach);
        float restitution=approach<-.53f?(plane<height?.28f:.127f):0.f;
        float impulse=-(1.f+restitution)*approach*inv;
        t.velocity+=impulse;
        t.angular+=impulse*r/inertia;
    };
    for(int pass=0;pass<6;++pass)for(int i:{0,1}){
        int side=sign(i^int(pass&1));
        if(!t.down(side>0))support(side*foot,height);
        support(side*end,.034f);
    }
    return knock;
}
static void release(Game& g,int shelf,Tray& t,Bead& bead,int side){
    if(bead.food>=0||g.food.size()>=768)return;
    auto kind=shelf==0?Marble:BigOrange;
    float u=unit(shelf),radius=ball*u;
    float direction=sign(side);
    M mount=base(shelf)*t.frame();
    V centre=pt(mount,v(0,direction*end,lip+ball));
    // The end spoon deflects the bead out of the rack, across the aisle.
    float gain=clamp(fabsf(bead.speed),.31f,2.75f);
    float speed=gain*(shelf?.71f:.56f);
    V velocity=vec(mount,v((shelf?1:-1)*speed,direction*gain*.71f,.065f));
    velocity.z+=u*(t.velocity+t.angular*direction*end*cosf(t.angle));
    Food f{centre-Z*(radius*(shelf?.92f:1.f)),kind,atan2f(velocity.x,velocity.y),radius/foodR[kind]};
    f.roll=bead.spin;f.velocity=velocity;f.rolling=f.thrown=true;
    bead.food=int(g.food.size());
    g.food.push_back(f);
    t.clang[side]=g.time;++t.knocks[side];
    if(len2(g.p-centre)<49.f){
        g.emit(shelf?Sound::LightBell:Sound::Ding,.21f+.13f*clamp(gain),
               .86f+.059f*float(t.knocks[side])+.086f*side,g.earPan(centre));
    }
}
}
void Game::crackStand(int n,int side,bool heavy){
    auto& t=trays[n];
    if(t.down(side))return;
    V peg=pt(chime::base(n),chime::anchor(side));
    t.bites[side]=std::min(2,t.bites[side]+(heavy?2:1));
    t.hit[side]=time;
    const bool gave=t.down(side);
    if(gave){
        t.cut[side]=time;
        t.angular-=chime::sign(side)*.412f;
        if(t.down(1-side)){
            // Taking both end stops frees even the bead at the centre.
            for(int i=0;i<chime::load;i++){
                auto& bead=t.beads[i];
                if(bead.food>=0)continue;
                float dir=fabsf(bead.speed)>.108f?copysignf(1.f,bead.speed):
                          bead.s==0?float(chime::sign(side)):copysignf(1.f,bead.s);
                bead.speed+=dir*(.485f+.364f*fabsf(bead.s));
            }
        }
    }
    emit(gave?Sound::Split:Sound::SnapDry,gave?.67f:.52f,n?.866f:1.173f,earPan(peg));
    breakSurface(peg,Break::Timber,(gave?.337f:.137f)*chime::unit(n));
    impact=std::max(impact,gave?.46f:.29f);
    if(chain>0)chainTTL=std::max(chainTTL,1.29f);
}
bool Game::biteTray(float reach,bool pound,V& target){
    if(onGallery()||dropping()||inYard()||toyHunt||ropeRide()||canopyRun)return false;
    int n=p.y>0;auto& t=trays[n];
    if(!chime::present(*this,n)||t.spent()||(n&&streetTime<0)||
       fabsf(p.x-chime::x(n))>reach+.139f||fabsf(p.y-chime::y(n))>reach+.91f)return false;
    float best=1.e4f;int hit=-1;
    float u=chime::unit(n);
    for(int side:{0,1}){
        if(t.down(side))continue;
        V peg=pt(chime::base(n),chime::anchor(side));
        V d=xy(peg-p);float dist=len(d),ahead=dotp(d,heading(yaw));
        if(dist>reach+u*.066f||p.z>peg.z+.159f*u||
           (!pound&&ahead<.364f*dist)||!bitepath::open(*this,peg))continue;
        float score=dist-.38f*ahead;
        if(score<best){best=score;hit=side;target=peg;}
    }
    if(hit<0)return false;
    crackStand(n,hit,pound||size>.566f*chime::unit(n));
    prepareCrunch({Sound::Wood,.346f,1.03f,earPan(target)},false);
    return true;
}
void Game::bumpTrays(V prior){
    if(p.y< -2.62f||p.y>7.19f||onGallery()||dropping()||inYard()||size>5.8f)return;
    int n=p.y>0;auto& t=trays[n];
    float u=chime::unit(n),r=radius()+u*.067f;
    if(!chime::present(*this,n)||t.spent()||
       fabsf(p.x-chime::x(n))>r+.001f||fabsf(p.y-chime::y(n))>r+u*.41f)return;
    for(int i:{0,1}){
        if(t.down(i))continue;
        V peg=pt(chime::base(n),chime::anchor(i));
        V d=xy(p-peg);float dist=len(d);
        if(dist>=r||p.z>peg.z+.19f*u||p.z+size*.46f<peg.z-.123f*u)continue;
        V normal=dist>.0001f?d/dist:alley::unit(xy(prior-peg));
        if(len2(normal)<.5f)normal=n?X:-X;
        float approach=-dotp(normal,velocity);
        if(big()||((approach>1.26f*u||boardSpeed>1.1f)&&size>.33f*u)){
            crackStand(n,i,true);continue;
        }
        // The feet are narrow enough to go between. Cover each contact
        // independently so the open side stays open after a single bite.
        if(dist<r&&r-dist<.087f){
            p+=normal*(r-dist);
            if(approach>0)velocity+=normal*approach;
        }
    }
}
void Game::tickTrays(float dt){
    for(int n=0;n<chime::stations;++n){
        auto& t=trays[n];if(!t.live()||!chime::present(*this,n))continue;
        bool empty=t.remaining()==0;
        if(empty&&std::max(t.cut[0],t.cut[1])+2.37f<time)continue;
        float u=chime::unit(n),slope=descent(chime::y(n));
        float gravity=9.81f/u;
        float knock=chime::settle(t,gravity*cosf(slope),dt);
        if(knock>1.16f&&len2(p-road(chime::x(n),chime::y(n)))<36.f)
            emit(Sound::Drop,.367f*clamp(knock*.417f),n?.836f:1.118f,earPan(road(chime::x(n),chime::y(n))));
        if(empty)continue;
        const float accel=-gravity*(5.f/7.f)*sinf(t.angle+slope);
        for(auto& b:t.beads)if(b.food<0){
            b.speed=clamp((b.speed+dt*(accel+b.s*t.angular*t.angular))*(1.f-.19f*dt),-3.83f,3.83f);
            b.s+=dt*b.speed;b.spin=wrap(b.spin-dt*b.speed/chime::ball);
        }
        // A one-dimensional hard-sphere contact chain. A collision converts
        // approach speed, not overlap, into impulse. No additional launch energy.
        for(int pass=0;pass<4;pass++)for(int j=1;j<chime::load;j++){
            auto& a=t.beads[j-1];auto& b=t.beads[j];
            if(a.food>=0||b.food>=0)continue;
            float overlap=2.f*chime::ball+a.s-b.s;
            if(overlap<=0)continue;
            a.s-=.5f*overlap;b.s+=.5f*overlap;
            float impulse=.904f*std::max(0.f,a.speed-b.speed);
            a.speed-=impulse;b.speed+=impulse;
        }
        for(auto& b:t.beads)if(b.food<0&&fabsf(b.s)>=chime::end)
            chime::release(*this,n,t,b,b.s>0);
    }
}
}
