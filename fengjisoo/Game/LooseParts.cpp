#include "Play.hpp"
namespace alley {
namespace {
float massOf(ItemType kind){
    if(kind==Key||kind==Battery||kind==Spool)return 2.36f;
    if(kind==Button||kind==Cap)return .71f;
    return kind==Marble?1.26f:1.f;
}
float clearRadius(const Food& item){
    return std::min(.042f,foodR[item.kind]*item.size);
}
void deflect(Food& item,V normal,float distance,float recoil){
    item.p+=normal*distance;
    float approach=dotp(item.velocity,normal);
    if(approach<0)item.velocity-=normal*(approach*(1+recoil));
}
void knock(Food& f,V q,float distance,float rebound){
    V d=xy(f.p-q);
    float gap=len(d);
    if(gap<distance&&gap>.000001f)deflect(f,d/gap,distance-gap,rebound);
}
void radioSide(Food& f,V start,float r,float sign,float inner,float outer,float rear,float front){
    auto nearest=[&](V p){
        float x=clamp((p.x-radio::x)*sign,inner,outer);
        return v(radio::x+sign*x,clamp(p.y,rear,front));
    };
    V q=nearest(f.p);
    if(len2(xy(f.p-q))>1.e-12f){knock(f,q,r,.57f);return;}
    // A fast marble or a shove from a neighbour may have crossed the face
    // this step. Use its entry side instead of inventing an exit direction.
    V edge=nearest(start),n=unit(xy(start-edge));
    if(len2(n)>.5f)deflect(f,n,r-dotp(f.p-edge,n),.57f);
}
}
void Game::scatterParts(V at,float range,float push){
    if(!atShop()||big())return;
    for(auto& f:food){
        if(f.eaten>=0||f.kind>Key||f.p.y>=0||(at.y<sillY)!=(f.p.y<sillY)||throughSpeaker(f.p))continue;
        V d=xy(f.p-at);float dist=len(d);
        if(dist>range)continue;
        float power=(1.f-dist/range)*push/sqrtf(massOf(f.kind));
        f.velocity+=unit(d+X*.004f)*power+Z*(power*.782f);
        f.thrown=f.rolling=true;
    }
}
void Game::rollParts(Food& f,float dt){
    bool glass=f.kind==Marble;
    float r=clearRadius(f);
    bool onFloor=f.p.z<=.0021f&&fabsf(f.velocity.z)<.096f;
    V start=f.p;
    f.velocity.z-=9.73f*dt;
    f.p+=f.velocity*dt;
    if(start.x>fizz::outside&&f.kind==Cap&&soda.lifted>=0){
        // Raised beading keeps ejected caps in the soda shop. Reusing the
        // old wall clamp here would pull them back through the east wall.
        if(f.p.x<fizz::outside+.08f+r)deflect(f,X,fizz::outside+.08f+r-f.p.x,.55f);
        if(f.p.x>fizz::farWall-.15f-r)deflect(f,-X,f.p.x-fizz::farWall+.15f+r,.5f);
        if(f.p.y<fizz::rear+.12f+r)deflect(f,Y,fizz::rear+.12f+r-f.p.y,.56f);
        if(f.p.y>fizz::window-.09f-r)deflect(f,-Y,f.p.y-fizz::window+.09f+r,.42f);
    }else if(fabsf(f.p.x)+r>2.451f){
        float sign=f.p.x>0?-1:1;
        deflect(f,X*sign,fabsf(f.p.x)+r-2.451f,.57f);
    }
    if(f.p.y>-.096f-r)deflect(f,-Y,f.p.y+.096f+r,.63f);
    if(f.p.y<yardEnd+.072f+r)deflect(f,Y,yardEnd+.072f+r-f.p.y,.57f);
    if(fabsf(f.p.y-sillY)<.042f+r){
        int slot=std::clamp(int(std::round(f.p.x/.149f))+4,0,bars-1);
        if(!yard.open(slot)||fabsf(f.p.x)>hatchHalf-.06f){
            int side=start.y>sillY?1:-1;
            deflect(f,Y*side,.044f+r-(f.p.y-sillY)*side,.63f);
        }
    }
    if(receiver()&&radioBox.lift<0&&fabsf(f.p.y-radio::y)<r+.005f&&fabsf(f.p.x-radio::x)<radio::half+r&&
       !grilleOpen(f.p.x,f.p.z,r,r*1.7f)){
        float side=start.y>radio::y?1.f:-1.f;
        deflect(f,Y*side,r+.006f-(f.p.y-radio::y)*side,.62f);
    }
    if(!brokenShop())for(auto& b:scene->walls){
        if(!liveWall(b)||f.p.z>b.hi.z||f.p.z+2*r<b.lo.z)continue;
        V a=b.s?b.local(f.p):f.p;
        if(a.x<b.lo.x-r||a.x>b.hi.x+r||a.y<b.lo.y-r||a.y>b.hi.y+r)continue;
        knock(f,b.nearest(f.p),r,.57f);
    }
    if(fall<.2f&&f.p.z<.29f)for(int i=0;i<4;i++)knock(f,foot(i),r+.03f,.51f);
    if(f.p.z<.002f&&f.velocity.z<0){
        f.p.z=.002f;
        f.velocity.z*=(glass?-.589f:-.332f);
        if(!onFloor){
            f.velocity.xy*=glass?.896f:.639f;
            if(f.velocity.z>.413f&&len2(f.p-p)<9.f)emit(glass?Sound::Ding:f.kind==Pencil?Sound::Wood:Sound::Metal,
                .102f*clamp(f.velocity.z,.31f,1.29f),1.341f+.122f*sinf(f.angle),clamp(dotp(f.p-p,across(viewYaw)),-.9f,.9f));
        }
        if(f.velocity.z<.176f)f.velocity.z=0;
    }
    if(onFloor){
        V h=xy(f.velocity);
        float speed=len(h);
        if(speed>.00001f)f.velocity-=h*std::min(1.f,dt*(glass?.584f:2.25f)/speed);
    }
    if(glass&&f.p.y<backWall&&f.p.z<.25f&&yard.activated<0&&len2(xy(f.velocity))>.231f){
        for(int k=0;k<dominoCount;k++){
            auto q=tileBase(k);
            if(len2(xy(q-f.p))<.0087f){domino(k);knock(f,q,r+.075f,.42f);break;}
        }
    }
    if(len2(xy(f.velocity))>.037f&&!magnetic())for(auto& b:food){
        if(&b==&f||b.eaten>=0||b.kind>Key||b.p.y>=0||fabsf(f.p.z-b.p.z)>r+clearRadius(b))continue;
        V d=xy(f.p-b.p);
        float span=clearRadius(b)+r;
        if(len2(d)>=span*span||len2(d)<1e-9f)continue;
        V n=unit(d);
        float impact=dotp(f.velocity-b.velocity,n);
        if(impact>=-.031f)continue;
        float wa=1/massOf(f.kind),wb=1/massOf(b.kind);
        float impulse=-(glass?1.59f:1.24f)*impact/(wa+wb);
        f.velocity+=n*(impulse*wa);
        b.velocity-=n*(impulse*wb);
        f.p+=n*((span-len(d))*.5f);
        b.thrown=b.rolling=true;
    }
    // The grille lifts independently of the two tuning assemblies. Keep
    // the same open back and side lanes as clampToRadio, even after a shove.
    float dx=f.p.x-radio::x;
    if(f.kind<=Key&&f.p.z<.625f&&fabsf(dx)>.4015f-r&&fabsf(dx)<.5545f+r&&
       f.p.y>radio::back-r&&f.p.y<radio::y+.027f+r&&receiver()&&radioBox.pulled[dx>0]<0){
        float sign=dx>0?1.f:-1.f;
        radioSide(f,start,r,sign,.411f,.5545f,radio::back,radio::y+.027f);
        // The low Bakelite foot projects 9.5 mm farther into the case.
        if(f.p.z<.0665f)
            radioSide(f,start,r,sign,.4015f,.5405f,radio::y-.6335f,radio::y-.0865f);
    }
    float speed=len(xy(f.velocity));
    if(glass){
        if(speed>.025f)f.angle=atan2f(f.velocity.x,f.velocity.y);
        f.roll=wrap(f.roll-speed*dt/std::max(.01f,r));
    }else f.angle=wrap(f.angle+len(f.velocity)*dt*5.73f);
    if(f.p.z<=.0021f&&f.velocity.z==0&&speed<.025f){
        f.thrown=f.rolling=false;f.velocity=O;
    }
}
}
