#include "Play.hpp"
#include "BitePath.hpp"
#include <bit>

namespace alley {
namespace fizz {
enum class Touch {None,Wall,Lot,Crate,Foot,Shooter,Slab,Fruit};
struct Sweep {
    V start,step;
    float radius;
    float fraction=1.001f;
    Touch kind=Touch::None;
    int index=-1;
    V normal=Z;
    void box(M pose,V l,V h,Touch type,int id=-1){
        // Orthonormal contact frames, with half-widths in metres. Sweep the
        // whole centre segment instead of checking just the last position.
        M inv=simd_transpose(pose);
        V a=vec(inv,start-pt(pose)),d=vec(inv,step);
        l-=radius;h+=radius;
        if(simd_any(simd_min(a,a+d)>h)||simd_any(simd_max(a,a+d)<l))return;
        float begin=0,end=1;V n=O;
        for(int k=0;k<3;k++){
            if(fabsf(d[k])<.0000001f){if(a[k]<l[k]||a[k]>h[k])return;continue;}
            float u=(l[k]-a[k])/d[k],v=(h[k]-a[k])/d[k];
            if(u>v)std::swap(u,v);
            if(u>=begin){begin=u;n=O;n[k]=d[k]>0?-1.f:1.f;}
            end=std::min(end,v);
            if(end<begin)return;
        }
        if(begin>=fraction)return;
        if(len2(n)<.5f){
            // Born on a face or nudged into a rail by the previous hit.
            // A separating shot should leave freely.
            V gaps=simd_min(a-l,h-a);
            int k=gaps.x<=gaps.y?0:1;if(gaps.z<gaps[k])k=2;
            n[k]=(a[k]-l[k]<h[k]-a[k])?-1:1;
            if(dotp(d,n)>=0)return;
        }
        fraction=begin;kind=type;index=id;normal=vec(pose,n);
    }
    void sphere(V pos,float r,Touch type,int id=-1){
        V q=start-pos;float dd=len2(step),m=dotp(q,step);
        if(dd<1.e-10f||m>=0)return;
        float disc=m*m-dd*(len2(q)-(r+radius)*(r+radius));
        if(disc<0)return;
        float u=std::max(0.f,(-m-sqrtf(disc))/dd);
        if(u>=fraction||u>1.f)return;
        fraction=u;normal=unit(q+step*u);kind=type;index=id;
    }
};
static void trace(Game& g,Sweep& hit){
    V p=hit.start;
    float r=hit.radius+len(hit.step);
    auto& s=*g.scene;
    if(p.y<1.2f+r&&p.y>yardEnd-r&&fabsf(p.x)<6.6f+r&&!g.brokenShop()){
        for(auto& wall:s.walls){
            if(!g.liveWall(wall)||wall.hi.z<p.z-r||wall.lo.z>p.z+r)continue;
            V c=wall.centre();
            if(simd_any(simd_abs(p-c)>wall.worldHalf()+r))continue;
            M frame=basis(v(wall.c,-wall.s),v(wall.s,wall.c),Z,c);
            hit.box(frame,wall.lo-c,wall.hi-c,Touch::Wall);
        }
        if(fabsf(p.x)<1.1f+r&&fabsf(p.y)<.74f+r){
            for(int d:{-1,1}){
                M panel=hingePose(d,g.door);
                hit.box(panel,v(d<0?0:-shutterWidth,-.035f,0),
                    v(d<0?shutterWidth:0,.035f,2.7f),Touch::Wall);
            }
        }
        if(fabsf(p.y)<r+.041f&&p.x>wicket::low-r&&p.x<wicket::high+r){
            for(int i=0;i<wicket::total;i++)if(!g.inset.missing(i)){
                V mid=wicket::panel(i%wicket::columns,i/wicket::columns);
                V span=v(wicket::width*.5f,.031f,wicket::height*.5f);
                hit.box(trans(mid),-span,span,Touch::Wall);
            }
        }
        if(g.soda.lifted>=0)hit.sphere(g.soda.ball.p,ballR,Touch::Shooter);
    }
    for(int shelf:{0,1}){
        if(!shelf&&g.brokenShop())continue;
        float u=chime::unit(shelf),y=chime::y(shelf);
        if(fabsf(p.y-y)>r+u*.55f||fabsf(p.x-chime::x(shelf))>r+u*.23f)continue;
        for(int side:{0,1})if(!g.trays[shelf].down(side)){
            V q=pt(chime::base(shelf),chime::anchor(side));
            V half=v(.048f,.04f,.142f)*u;
            hit.box(trans(q)*rx(descent(y)),-half,half,Touch::Foot,2*shelf+side);
        }
    }
    if(g.streetTime>=0&&p.y>12.f-r&&p.y<14.72f+r)for(int i=0;i<2;i++){
        const auto& crate=g.baskets[i];if(!crate.hp)continue;
        M f=crate.poseOnStreet();
        hit.box(basis(unit(vec(f,X)),unit(vec(f,Y)),unit(vec(f,Z)),pt(f)),
           v(-.3225f,-.2345f,0)*1.54f,v(.3225f,.2345f,.366f)*1.54f,Touch::Crate,i);
    }
    for(int i=0;i<int(g.rubble.size());i++){
        const auto& b=g.rubble[i];if(b.meal>=0||b.age>b.ttl-.68f)continue;
        if(len2(p-b.center)>(r+b.radius)*(r+b.radius))continue;
        hit.box(trans(b.center)*b.axes,-b.half,b.half,Touch::Slab,i);
    }
    if(!g.big()&&p.y>.06f&&g.streetTime>=0)for(int i=0;i<int(g.food.size());++i){
        auto& f=g.food[i];
        if(f.eaten>=0||!(f.kind==Tangerine||f.kind==BigOrange))continue;
        float rr=foodR[f.kind]*f.size;
        hit.sphere(f.p+Z*rr,rr,Touch::Fruit,i);
    }
    if(p.y<.37f&&!g.brokenShop())return;
    // A ball from the smallest coach can travel well outside the cached
    // player neighbourhood. Query the swept region and keep stable lot
    // order for coincident faces, including vehicles that have just arrived.
    g.around(p+hit.step*.5f,hit.radius+.5f*len(hit.step)+1.51f,g.shotLots);
    for(int word=0;word<int(g.shotLots.size());++word)
    for(uint64_t bits=g.shotLots[word];bits;bits&=bits-1){
        int j=word*64+std::countr_zero(bits);
        const auto& site=s.sites[j];auto& lot=g.town[j];
        if(lot.gone()||!site.collision||site.kind==K::Workshop||windup(site.kind))continue;
        float span=s.envelope[j].radius*(lot.removed?1.5f:1.f)+r;
        if(len2(xy(p-lot.pos))>span*span)continue;
        if(!lot.removed||!g.fragmented(j)){
            hit.box(pose(lot.pos,lot.yaw),-xy(site.half),site.half+Z*site.half.z,Touch::Lot,j);
            continue;
        }
        auto& cut=g.cutPattern(j);
        M frame=g.lotRoot(j);
        M root=basis(unit(vec(frame,X)),unit(vec(frame,Y)),unit(vec(frame,Z)),pt(frame));
        for(auto& cell:cut.fragments)if(!(cell.bit&lot.removed))
            hit.box(root,cell.bounds.l*site.scale,cell.bounds.h*site.scale,Touch::Lot,j);
    }
}
}
void Game::fireSoda(float dt,bool press){
    using namespace fizz;
    auto& b=soda.shot;
    const bool ready=press&&fizzPressure()>=1.f&&!onGallery()&&!dropping()&&!ropeRide();
    if(ready&&!big()&&!fizzMounted()&&pocketForm(body))
        selectBody(isBus()&&has(Body::Toy)?Body::Toy:Body::Case);
    if(ready&&fizzMounted()){
        b={};
        b.launched=soda.fired=time;
        b.radius=shotRadius(size);
        b.p=fizzMuzzle();
        V f=heading(yaw);
        float speed=clamp(4.86f+size*2.75f,5.f,22.f);
        b.speed=f*speed+Z*(.57f-.13f*smooth(.52f,1.5f,size))+xy(velocity)*.18f;
        // Tilt the barrel down when it is already lined up with a close
        // orange on a slope. Keep horizontal aim and gravity, so a shot
        // can still miss moving fruit and cannot cross a barrier.
        if(!big()&&streetTime>=0){
            V travel=xy(b.speed);float vv=len2(travel),first=.44f;
            if(vv>.5f)for(auto& fruit:food){
                if(fruit.eaten>=0||(fruit.kind!=Tangerine&&fruit.kind!=BigOrange))continue;
                V gap=xy(fruit.p-b.p);float t=dotp(gap,travel)/vv;
                if(t<.045f||t>=first)continue;
                float r=foodR[fruit.kind]*fruit.size;
                if(len2(gap-travel*t)>(r+b.radius)*(r+b.radius))continue;
                b.speed.z=clamp((fruit.p.z+r-b.p.z)/t+3.57f*(t+stepTime),-3.97f,.86f);first=t;
            }
        }
        // Even at point blank the launch must not jump through a closed door.
        Sweep first{p+Z*(b.p.z-p.z),xy(b.p-p),b.radius};
        trace(*this,first);
        if(first.kind!=Touch::None)b.p=first.start+first.step*first.fraction+first.normal*.003f;
        emit(Sound::Pop,.614f,1.27f,earPan(b.p));
    }
    if(!b.flying())return;
    if(time-b.launched>1.79f){b.pop=time;return;}
    b.speed.z-=dt*7.14f;
    Sweep hit{b.p,b.speed*dt,b.radius};trace(*this,hit);
    auto pop=[&](){
        b.pop=time;
        emit(Sound::Marbles,.34f,1.306f,earPan(b.p));
    };
    if(hit.kind!=Touch::None){
        b.p=hit.start+hit.step*hit.fraction+hit.normal*.003f;
        V at=b.p-hit.normal*b.radius;
        if(hit.kind==Touch::Fruit){
            auto& f=food[hit.index];
            V delta=xy(p-f.p);
            f.velocity=unit(delta)*clamp(len(delta)*.99f,1.08f,4.34f)+Z*2.08f;
            f.thrown=f.rolling=true;pop();return;
        }else if(hit.kind==Touch::Crate){
            hitBasket(baskets[hit.index],1,false,&at);
            pop();return;
        }else if(hit.kind==Touch::Foot){
            if(hit.index<2||streetTime>=0)crackStand(hit.index/2,hit.index%2,true);
            pop();return;
        }else if(hit.kind==Touch::Shooter){
            soda.ball.speed=unit(xy(b.speed))*5.14f+Z*.23f;
            soda.ball.knocked=time;pop();return;
        }else if(hit.kind==Touch::Slab){
            auto& piece=rubble[hit.index];
            piece.pin.reset(); // a projectile can knock a loose joist off its last nail
            piece.kick(at-piece.center,unit(b.speed)*(clamp(b.radius/piece.radius,.056f,.51f)*6.1f/piece.invMass));
            pop();return;
        }else if(hit.kind==Touch::Lot){
            auto j=hit.index;
            auto& site=scene->sites[j];
            // A shot can loosen a reachable structure. Leave the last piece
            // for the actual mouth, and preserve all progression gates.
            if(town[j].hp>1&&available(j)&&scene->patterns[j].full&&site.kind!=K::Ferris&&
               site.kind!=K::Arch&&site.kind!=K::Workshop){
                strike(j,1,true,false,&at);
                breakSurface(at,goods(site.kind).material,std::min(site.need(),1.45f));
                emit(Sound::Clack,.412f,.92f,earPan(at));
                pop();return;
            }
        }
        b.speed=(b.speed-2.f*hit.normal*dotp(b.speed,hit.normal))*.746f;
        ++b.banks;
        emit(Sound::LightBell,.28f,1.07f+.087f*b.banks,earPan(at));
        if(b.banks>=3){pop();return;}
    }else b.p+=hit.step;
    float low=floor(b.p)+b.radius;
    if(b.p.z<low){
        b.p.z=low;
        if(b.speed.z<-.77f){
            b.speed.z*=-.53f;
            emit(Sound::Clack,.16f,1.31f,earPan(b.p));
        }else b.speed.z=0;
    }

}
}
