#include "Play.hpp"
#include "HillHorn.hpp"
namespace alley {
namespace {
// Periodic shuttle with eased stops. The turning ends use a half circle instead of teleporting.
V shuttle(float time,float length,float speed,float radius,float pause,float& yaw){
    float run=(length*2)/speed,turn=pi*radius/speed;
    float f=fmodf(time,(run+turn+pause)*2);
    int reverse=f>=run+turn+pause;
    if(reverse)f-=run+turn+pause;
    float u=f;
    if(pause>0){
        float xa=run*.5f;
        float ta=clamp((f-xa+.74f)/.74f),tb=clamp((f-xa-pause)/.74f);
        u=f<xa?f-.37f*ta*ta:xa-.37f+std::max(.0f,f-xa-pause-.74f)+.37f*tb*tb;
        u+=.37f;
    }
    V q=O;
    if(u<run){q=v(length-speed*u,-radius);yaw=-pi/2;}
    else{
        float a=pi*clamp((u-run)/turn);
        q=v(-length-radius*sinf(a),-radius*cosf(a));yaw=-pi/2+a;
    }
    if(reverse){q=-q;yaw+=pi;}
    return q;
}
}
void Game::populate(){
    town.reserve(scene->sites.size());routes.reserve(100);nearby.reserve(96);
    for(auto &s:scene->sites){
        if(s.moving())routes.push_back((int)town.size());
        State st;
        st.pos=s.base;st.yaw=s.yaw;st.hp=goods(s.kind).hp;
        town.push_back(st);
    }
    tickTown(0);
    refreshNeighbors();
}
void Game::tickTown(float dt){
    auto decay=[dt](float& f){f=std::max(0.f,f-dt);};
    decay(knockTime);decay(chainTTL);decay(echo);decay(glide);decay(hover);decay(focusTime);
    if(focusTime<=0)focusID=-1;
    if(chainTTL<=0)chain=0;
    charge=std::min(1.f,charge+dt*(body==Body::Magnet?.562f:prize>=0?.38f:.251f));
    float streetClock=streetTime<0?0.f:time-streetTime;
    if(afterBarrier())visitGarden(dt);
    for(int j:routes){
        auto& s=scene->sites[j];auto& a=town[j];
        if(a.gone())continue;
        bool stopped=(frozen>0&&len2(xy(a.pos-p))<size*size*25)||inLight(a.pos)||powerHolds(j);
        if(s.route==Route::Windup){if(!stopped)tickWindup(j,dt);continue;}
        if(garden(s.kind)){if(!stopped)driveGarden(j,streetClock,dt);continue;}
        float trip=routeClock(j,streetClock,dt,stopped);
        // Advance the offset above, then keep the parked coach exactly still.
        if(stopped||(s.kind==K::Bus&&route07.held>time))continue;
        V delta=O;
        float yaw=s.yaw;
        float t=float(j%17)*3.257f;
        switch(s.route){
            case Route::Bus:delta=shuttle(trip+3.79f,19.6f,3.7f,1.415f,4.6f,yaw);break;
            case Route::Car:delta=shuttle(trip+t,18.6f+7.f*(j%3),3.14f+j%3,.947f,.42f,yaw);break;
            case Route::Post:delta=shuttle(trip+t,23.4f,3.43f,1.13f,2.31f,yaw);break;
            case Route::Tram:delta=shuttle(trip+t,112.5f,5.04f,1.65f,2.65f,yaw);break;
            case Route::Steam:delta=shuttle(trip+t,27,2.61f,5.32f,0,yaw);break;
            case Route::Dragon:delta=shuttle(trip+t,62.f,5.23f,5.84f,0,yaw);break;
            case Route::Ship:delta=shuttle(trip+15.75f,64.f,2.53f,15.72f,0,yaw);break;
            case Route::Trot:delta=shuttle(trip+t,42.f,5.2f,3.4f,1.71f,yaw);break;
            case Route::Crossing:delta=shuttle(trip*.92f+t,59,9.f,9.3f,2.6f,yaw);break;
            case Route::Broadway:delta=shuttle(trip+t,97,10.4f,13.7f,1.6f,yaw);break;
            case Route::FastLane:delta=shuttle(trip+t,131,15.8f,25.7f,0,yaw);break;
            case Route::Air:delta=shuttle(trip+t,114,13.8f,32.41f,0,yaw);break;
            case Route::Whale:delta=shuttle(trip+t,214,19.46f,39.1f,0,yaw);break;
            case Route::Drift:delta=v(.38f*sinf(trip*.31f+t),.22f*cosf(trip*.61f+t));yaw+=.089f*sinf(trip*.459f+t);break;
            default:break;
        }
        if(a.hp<goods(s.kind).hp&&a.hit>=0&&time-a.hit<2.92f)continue;
        V next=s.base+delta;
        if(a.hit>=0&&len(xy(next-a.pos))>.8f&&dt>0){
            next=mix(a.pos,next,1-expf(-dt*1.20f));
            yaw=follow(a.yaw,yaw,1.44f,dt);
        }
        if(dt>0&&afterBarrier())giveWay(j,dt,next,yaw);
        next.z=s.base.z+ground(next.y)-ground(s.base.y);
        if(s.base.y>quay)next.z+=clamp(s.half.y*.029f,.047f,.186f)*sinf(time*1.24f+t);
        if(s.beyond()&&s.base.z>waterZ+11)next.z+=2.27f*sinf(time*.81+j*1.421);
        if(s.kind==K::Cable||s.kind==K::Loco)next.z=s.base.z;
        if(s.kind==K::Bus&&dt>0&&afterBarrier()&&available(j)&&!a.removed&&a.hp==goods(s.kind).hp&&
           len2(xy(p-next))<18.f*18.f)
            dropFare(next-heading(yaw)*s.half.y,yaw);
        a.pos=next;a.yaw=yaw;
    }
    if(streetTime>=0&&!afterBarrier()&&!reelRun)meetBus(dt);
    if(route07.issued>0)tickFares(dt);
    if(afterBarrier()&&size>1.37&&len(velocity)>1&&grounded&&time-wakeTime>.091){
        wakeTime=time;
        if(inWater()||body==Body::Workshop||body==Body::Coach){
            V back=p-heading(yaw)*size*.38;
            for(int side:{-1,1})spray(back+across(yaw)*side*size*.17f,-heading(yaw)+across(yaw)*side*.64f,inWater()?Glint:Dust,2,1.32);
        }
    }
}
// Unbroken objects use one oriented box. A damaged object exposes its remaining pieces.
V Game::nearestEdge(int j,V point)const{
    if(fragmented(j))return nearestPiece(j,point+Z*(size*.232f));
    auto &s=scene->sites[j];auto& a=town[j];
    V r=across(a.yaw),d=heading(a.yaw);
    V diff=point-a.pos;
    V edge=a.pos+r*clamp(dotp(diff,r),-s.half.x,s.half.x)+d*clamp(dotp(diff,d),-s.half.y,s.half.y);
    if(j==scene->shopID&&point.x< -2.69f){
        // The studio shares the shop's walls and damage budget. Its west
        // brick face is the first thing a returning player can actually hit.
        V wing=v(clamp(point.x,-5.88f,darkroom::inner),clamp(point.y,-5.52f,.102f),a.pos.z);
        if(len2(xy(wing-point))<len2(xy(edge-point)))return wing;
    }
    return edge;
}
float Game::closeness(int j,V point)const{return len(xy(nearestEdge(j,point)-point));}
bool Game::eligible(int j)const{
    if(gone(j))return false;
    if(windup(scene->sites[j].kind)){
        if(brokenShop())return true;
        if(!atShop()||big()||((p.y<sillY)!=(town[j].pos.y<sillY)))return false;
        return scene->sites[j].kind!=K::LionTrain||parade();
    }
    if(!isBus())return false;
    const Site& s=scene->sites[j];
    K k=s.kind;
    if(s.base.y<0&&fabsf(s.base.x)<2.6f&&k!=K::Workshop&&k!=K::Roof&&p.y>.395f&&!brokenShop())return false;
    if(!afterBarrier()&&s.base.y>=19.2f&&p.y<16.82f)return false;
    if(s.beyond()&&win<0)return false;
    if(garden(k)){
        if(!afterBarrier())return false;
        if(k==K::BucketWheel)return irrigation()==3;
        if(k==K::Peafowl)return has(Body::BucketWheel);
        return true;
    }
    if(k>=K::Chopper&&!has(Body::Seaplane))return false;
    if(k>=K::Chopper&&k!=K::Chopper&&s.base.z>waterZ+23&&!sky())return false;
    switch(k){
        case K::Ferris:return parkOpen();
        case K::Seaplane:return has(Body::Ferris);
        case K::Palace:return rings>=3;
        case K::SkyWhale:return has(Body::Palace);
        case K::Fence:return finishedTime>=0||afterBarrier();
        case K::Workshop:return returnRun?gone(scene->archID):has(Body::Coach);
        case K::Clock:return brokenShop();
        case K::Launch:return has(Body::Clock);
        case K::Liner:return has(Body::Launch);
        case K::Arch:return returnRun?has(Body::Ferris):has(Body::Liner);
        default:return true;
    }
}
bool Game::available(int j)const{return eligible(j)&&scene->sites[j].need()<lengthGoal()+.001f;}
void Game::contactTown(float radius){
    bool smallInside=!isBus()&&p.y<0;
    if(smallInside&&(soda.lifted<0||!fragmented(scene->sodaCrate)))return;
    for(int j:nearby){
        if(smallInside&&j!=scene->sodaCrate)continue;
        if(gone(j))continue;
        const auto& s=scene->sites[j];
        const auto& a=town[j];
        if((!s.collision&&!fragmented(j))||s.kind==K::Arch||s.kind==K::Workshop||(s.kind==K::Peafowl&&!has(Body::BucketWheel)))continue;
        bool fractured=fragmented(j);
        if(!fractured&&(p.z>a.pos.z+s.half.z*2+.038f||p.z+size*.69f<a.pos.z-.14))continue;
        if(s.kind==K::Fence&&p.y<16&&size<1.36f)continue;
        float r=radius;
        if(s.need()<size*.63f&&!s.large()&&s.kind!=K::Fence)continue;
        if(s.kind==K::Fence&&size>1.25f)r*=.86f;
        auto span=scene->envelope[j];
        float bound=r+(fractured?span.radius*1.48f:span.planar)+.02f;
        if(len2(xy(a.pos-p))>bound*bound)continue;
        V n=O;float d=0;
        if(fractured){
            if(!remnantContact(j,r,n,d))continue;
        }else{
        V diff=xy(p-nearestEdge(j,p));
        d=len(diff); if(d>r+.001f)continue;
        if(d<.00001f){
            // A moving obstacle can arrive over the player. Push out through the shallowest side.
            V rel=p-a.pos;V u=across(a.yaw),v1=heading(a.yaw);
            float x=dotp(rel,u),y=dotp(rel,v1);
            float dx=s.half.x-fabsf(x),dy=s.half.y-fabsf(y);
            d=-std::min(dx,dy);n=dx<dy?(x<0?-u:u):(y<0?-v1:v1);
        }else n=diff/d;
        }
        // At a flat bumper carry the blocked part of a head-on input along
        // its nearest side. Letting go of the controls leaves the toy still.
        bool traffic=s.route==Route::Bus||s.route==Route::Car||s.route==Route::Post||s.route==Route::Tram;
        if(traffic&&!fractured&&size<s.need()&&dotp(n,heading(a.yaw))>.82f){
            V side=across(a.yaw);
            float blocked=std::max(.0f,-dotp(velocity,n));
            float toRight=dotp(xy(p-a.pos),side);
            float sliding=dotp(velocity,side);
            float sign=fabsf(sliding)>.19f?(sliding>0?1.f:-1.f):(toRight>0.f?1.f:-1.f);
            velocity+=side*(blocked*sign*.81f);
        }
        p+=n*(r-d+.0002f);
        velocity-=n*std::min(.0f,dotp(velocity,n));
        if(hintDelay<=0&&s.kind==K::Fence&&!afterBarrier()&&p.y>14.95){
            if(finishedTime<0)notify("先找八个橘子，坡边的果筐也能咬开");
            else if(!available(j))notify("吃到 79 厘米就能咬开石栏");
            else notify("按住 J 咬开石栏",1.6);
            hintDelay=4.0;
        }
    }
    if(size<floodLimit&&!compact&&p.y>quay-radius){
        p.y=quay-radius;velocity.y=std::min(0.f,velocity.y);
        if(hintDelay<=0){notify("长到 12.6 米就能下水",2);hintDelay=3;}
    }
    float pad=std::min(6.f,radius);
    float release=win<0?0.f:smooth(289,467,p.y);
    float center=win<0?0.f:passX*smooth(191,225,p.y)*(1-release);
    float width=win<0?townEast:mix(mix(townEast,78.f,smooth(197,222,p.y)),seaWidth,release);
    float north=win<0?townNorth:seaLimit;
    float edge=width-pad;
    if(p.x<center-edge||p.x>center+edge||p.y<townSouth+pad||p.y>north-pad){
        p.x=clamp(p.x,center-edge,center+edge);
        p.y=clamp(p.y,townSouth+pad,north-pad);
        if(hintDelay<=0){
            if(win>=0&&p.y>191&&p.y<422)praise("蓝色浮标之间是进出江峡的航道",1.63);
            else if(p.y>north-9)praise(win<0?"先吃红拱桥才能出江峡":"飞到海的尽头了，回头看看吧",1.93);
            else praise("到边界了，换个方向转转",1.61);
            hintDelay=6;
        }
    }
}
void Game::special(bool braking){
    if(lionCoach()&&!afterBarrier()){
        if(echo<=0&&lionToss(0.f,braking))echo=.74f;
        return;
    }
    if(hill::juggling(*this)){
        auto toss=hill::offer(*this);
        if(toss.fruit>=0){
            Food& f=food[toss.fruit];
            f.velocity=toss.speed;
            f.thrown=f.rolling=true;
            echo=.74f;
            emit(Sound::Fruit,.41f,1.23f,earPan(f.p));
        }
        return;
    }
    if(projectorBus()&&charge>=.999f&&echo<=0){
        movie.burst=time;
        charge=0;echo=.74f;impact=.37f;
        emit(Sound::Search,.432f,.836f);
        emit(Sound::Ratchet,.488f,1.076f);
        spray(mouth(),heading(yaw),Glint,12,1.128f);
        return;
    }
    if(body==Body::CameraBox&&studio.taken>=0&&isBus()&&charge>=.999f&&echo<=0){
        studioPower();
        if(!afterBarrier()){
            // Before the market the flash acts as a short camera shutter.
            // Keep the downhill puzzle and the existing street power separate.
            echo=.66f;charge=.72f;flashTime=.269f;
            return;
        }
    }
    if(echo>0||charge<.999f||!isBus()||(!afterBarrier()&&body!=Body::Fan))return;
    if(usePower(braking))return;
    echo=.74f;charge=0;impact=.51f;
    if(projectorShop()||projectorTV()){
        movie.burst=time;
        emit(Sound::Search,.414f,.723f);emit(Sound::Ratchet,.34f,.816f);
    }
    emit(Sound::Gulp,.56f,body==Body::Rocket?1.43f:.91f);
    Trick style=power(body).trick;
    if(body==Body::Rocket||body==Body::Beacon||style==Trick::Rush||style==Trick::Flight)glide=1.86f;
    if(style==Trick::Chorus){chimes=2;stutter=.38f;}
    if(style==Trick::Rush||style==Trick::Flight)thrust=1.15f;
    if(style==Trick::Flash){if(!projectorTV())charge=.72f;flashTime=.37f;}
    if(style==Trick::Bounce){jumpSpeed=4.59f*sqrtf(size);grounded=false;slam=1.89f;}
    if(style==Trick::Freeze)frozen=3.9f;
    if(body==Body::Lantern||style==Trick::Loft){grounded=false;hover=2.65f;jumpSpeed=size*1.77f;}
    int n=0;float radius=size*(body==Body::Fan?3.21f:body==Body::Magnet?3.18f:body==Body::Teapot?2.66f:2.27f)*power(body).reach;
    if(style==Trick::Steam||style==Trick::Suction)radius*=1.49f;
    if(style==Trick::Slice)radius*=1.46f;
    for(int j:nearby)if(available(j)){
        if(style==Trick::Slice&&dotp(unit(xy(town[j].pos-p)),heading(yaw))<.41f)continue;
        if(closeness(j,p)>radius||fabsf(town[j].pos.z-p.z)>radius*.84f)continue;
        int force=scene->sites[j].need()<size*.82f?5:power(body).damage+1;
        if(style==Trick::Smash||style==Trick::Slice)force+=5;
        strike(j,force,n>0);
        if(++n>=(compact?6:body==Body::Clock||body==Body::Arch?48:24))break;
    }
    for(auto& a:baskets)if(a.hp&&len(a.base()-p)<radius)hitBasket(a,3);
    for(auto& f:food)if(canEat(f)&&len(f.p-p)<radius&&(atShop()||f.p.y>0||brokenShop()))swallow(f);
    if(lionCoach())lionToss(radius,braking);
    if(n)biting=0;
}
}
