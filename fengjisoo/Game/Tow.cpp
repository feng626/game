#include "Play.hpp"
#include "LooseBoard.hpp"
#include "BitePath.hpp"

namespace alley {
namespace {
V capped(V a,float limit){
    float q=len2(a);
    return q>limit*limit?a*(limit/sqrtf(q)):a;
}
Broken *board(Game& g){
    for(auto& d:g.debris)if(d.clamped&&d.board&&d.taken<0)return &d;
    return nullptr;
}
bool small(const Food& item){return item.kind<=Key&&item.p.y<0;}
bool juice(const Food& item){
    return item.kind==Tangerine||item.kind==BigOrange||item.kind>=CartOrange;
}
float weight(const Food& f){
    switch(f.kind){
        case Key:case Spool:case Battery:return .61f;
        case FallenMelon:return .85f;
        case Screw:case Cap:case Button:return .11f;
        case Eraser:return .25f;
        default:return juice(f)?.44f:.31f;
    }
}
V center(const Food& f){
    float rise=juice(f)?.91f:f.kind==Button?.16f:f.kind==Marble?.96f:.36f;
    return f.p+Z*(foodR[f.kind]*f.size*rise);
}
// Apply the same spring to the point where a tooth met the surface. The lip
// is a moving target; a hard positional weld would tow objects through jambs.
V adjust(V delta,V speed,V motion,float mass,float size,float dt){
    float hz=mix(37.f,21.f,mass);
    float damp=1.64f*hz;
    V force=delta*(hz*hz)+(motion-speed)*damp+Z*9.66f;
    return capped(speed+capped(force,(1.74f+sqrtf(size))*54.f)*dt,3.9f+2.2f*sqrtf(size));
}
}
void Game::gripInput(const Input& in,float dt){
    if(!in.grip){
        if(tow.active())dropJaw(true);
        tow.locked=false;tow.trial=-10;
        return;
    }
    if(onGallery()||movie.aboard||dropping()||ropeRide()||sky()){
        if(tow.active())dropJaw(false);
        return;
    }
    if(tow.active()||tow.locked)return;
    if(time-tow.trial<.048f)return;
    tow.trial=time;
    V lip=mouth(),face=heading(yaw);
    float span=size*.354f+.038f;
    float best=span*span;
    int index=-1;
    V hit=O,local=O;
    float load=0;
    Tow::Kind kind=Tow::Empty;
    auto better=[&](V q,float score){
        if(score>=best||fabsf(q.z-lip.z)>size*.33f+.058f)return false;
        V d=xy(q-p);
        if(dotp(d,face)<.097f*size||fabsf(dotp(d,across(yaw)))>.276f*size+.028f)return false;
        return bitepath::open(*this,q);
    };
    V at=O;
    if(int n=dialTarget(lip,at,true);n>=0){
        best=len2(lip-at)*.54f;
        hit=at;kind=Tow::Dial;index=n;
        local=pt(simd_inverse(dial.frame(n)),at);
        load=dial.open(n)?.32f:.68f;
    }
    if(size<5.4f)for(auto& d:debris){
        if(!d.board||d.taken>=0||d.mesh<0||boardSize(d)<.41f||!isBus()||
            len2(d.p-p)>(size+1)*(size+1))continue;
        M frame=boardPose(*this,d,lip);
        const auto& b=scene->meshes[d.mesh].bounds;
        V part=simd_clamp(pt(simd_inverse(frame),lip),b.l,b.h);
        V q=pt(frame,part);float score=len2(q-lip)*.81f;
        if(!better(q,score))continue;
        best=score;hit=q;kind=Tow::Timber;local=part;load=.74f;
        index=int(&d-debris.data());
    }
    if(size<5.4f)for(auto& f:food){
        if(f.eaten>=0||(!small(f)&&!juice(f))||len2(f.p-p)>(size+.35f)*(size+.35f)||
           !canEat(f)||(f.kind>=Tangerine&&streetTime<0))continue;
        V mid=center(f);
        float r=foodR[f.kind]*f.size;
        float arm=(f.kind==Pencil?.75f:.55f)*r;
        V offset=unit(lip-mid)*std::min(len(lip-mid),arm);
        V q=mid+offset;
        float score=len2(q-lip);
        if(!better(q,score))continue;
        best=score;hit=q;kind=Tow::Fruit;index=int(&f-food.data());load=weight(f);
        local=offset;
    }
    if(kind==Tow::Empty&&(!rubble.empty()||!spall.empty())&&
       masonry::tug(*this,lip,velocity,dt,false)){
        kind=Tow::Block;hit=masonry::tugPoint(*this);load=.92f;
    }
    if(kind==Tow::Empty){
        if(time-tow.miss>1.2f){
            tow.miss=time;
            emit(Sound::Click,.217f,1.23f);
            if(airJaw<0)airJaw=0;
        }
        return;
    }
    if(kind==Tow::Timber){
        auto& d=debris[index];d.clamped=true;
        // Restore a settled board at the attitude shown to the player.
        float t=d.stopped>=0?d.stopped:d.age;
        d.size=boardSize(d);
        d.azimuth+=t*d.spin.z;
        float roll=t*d.spin.x;
        if(d.stopped>=0)roll+=remainderf(.5f*pi-roll,pi)*smooth(0,.123f,d.age-t);
        d.stopped=-1;d.bounces=0;
        d.spin=v(roll,0,0);d.age=1;d.ttl=4.1f;
    }
    tow.kind=kind;tow.id=index;tow.grab=hit;tow.offset=local;tow.previous=lip;
    tow.restYaw=yaw;tow.velocity=velocity;tow.turn=0;tow.load=load;
    tow.tension=0;tow.began=time;tow.caught++;
    safeTurn=0;airJaw=-1;impact=std::max(impact,.17f);
    auto texture=kind==Tow::Block?BiteFeel::Grain::Masonry:BiteFeel::Grain::Fibre;
    if(kind==Tow::Fruit)texture=juice(food[index])?BiteFeel::Grain::Pulp:BiteFeel::Grain::Soft;
    feeling.contact(hit,time,body,texture,.31f+.32f*load,dotp(hit-p,across(yaw))/size,true,false);
    emit(kind==Tow::Timber?Sound::Wood:Sound::Clack,.41f,1.19f-.37f*load,earPan(hit));
    if(tow.caught==1&&hintTime<=0)notify("咬住了！S 后拉，左右摆动，松开甩出",2.08f);
}
void Game::holdJaw(float dt){
    if(!tow.active()||dt<=0)return;
    V lip=mouth();
    float limit=2.97f+2.52f*sqrtf(size);
    V instantaneous=capped((lip-tow.previous)/dt,limit);
    tow.previous=lip;
    tow.velocity=mix(tow.velocity,instantaneous,1-expf(-dt*24.f));
    // Decouple vertical breath and jaw animation from the swing.
    V speed=tow.velocity;
    if(grounded)speed.z=clamp(speed.z,-.36f,.45f);
    if(tow.kind==Tow::Block){
        if(!masonry::gripping(*this)||!masonry::tug(*this,lip,speed,dt,false)){
            dropJaw(false);return;
        }
        tow.grab=masonry::tugPoint(*this);
    }else if(tow.kind==Tow::Dial){
        tugDial(dt);
        if(!tow.active())return;
    }else if(tow.kind==Tow::Timber){
        auto* d=board(*this);
        if(!d||!isBus()){dropJaw(false);return;}
        d->age=1;
        M frame=boardPose(*this,*d,lip);
        tow.grab=pt(frame,tow.offset);
        V arm=tow.grab-d->p;
        V delta=lip-tow.grab;
        V pull=adjust(delta,d->speed,speed,tow.load,size,dt)-d->speed;
        float torque=crossp(arm,pull).z/(.051f+len2(arm));
        d->spin.z=clamp(d->spin.z*expf(-6.f*dt)+torque,-5.7f,5.7f);
        // Keep the accumulated yaw in azimuth. boardPose uses one second
        // of spin while pinned, so subtract the phase change exactly once.
        float a=atan2f(-frame.columns[0].y,frame.columns[0].x*cosf(descent(d->p.y)));
        d->azimuth=wrap(-a+d->spin.z*(dt-1));
        d->speed+=pull*.88f;
        d->speed.z=std::max(-.64f,d->speed.z);
        d->p+=d->speed*dt;
        d->p.z=std::max(floor(d->p)+d->rest,d->p.z);
        tow.grab=pt(boardPose(*this,*d,lip),tow.offset);
    }else if(tow.kind==Tow::Fruit){
        if(tow.id<0||tow.id>=int(food.size())||!canEat(food[tow.id])){
            dropJaw(false);return;
        }
        auto& f=food[tow.id];
        if((small(f)&&p.y>=-.043f)||(juice(f)&&f.kind<CartOrange&&(p.y<.071f||p.y>16.71f))){
            dropJaw(false);return;
        }
        tow.grab=center(f)+vec(rz(tow.restYaw-yaw),tow.offset);
        f.velocity=adjust(lip-tow.grab,f.velocity,speed,tow.load,size,dt);
        f.thrown=f.rolling=true;
        if(!juice(f)&&f.kind!=Marble)f.angle=follow(f.angle,yaw+pi*.5f,13,dt);
    }
    float span=.27f*size+.045f;
    float pull=len(tow.grab-lip)/span;
    float effort=clamp(pull+.18f*tow.load*len(speed)/sqrtf(size));
    tow.tension=approach(tow.tension,effort,19.f,dt);
    if(pull>2.08f||!bitepath::open(*this,tow.grab)){
        dropJaw(false);return;
    }
    if(time-tow.began>.16f&&time-tow.contact>.31f&&tow.tension>.71f){
        emit(tow.kind==Tow::Block?Sound::Rubble:Sound::Squeak,.137f,.84f+.17f*tow.tension,earPan(tow.grab));
        tow.contact=time;
    }
}
void Game::dropJaw(bool launch){
    if(!tow.active())return;
    float ramp=smooth(.019f,.141f,time-tow.began);
    float push=launch?ramp*smooth(.19f,1.12f,len(xy(tow.velocity))/sqrtf(size)):0;
    V toss=capped(tow.velocity,1.63f+1.65f*sqrtf(size));
    if(grounded)toss.z=0;
    // A stationary release drops straight down. A sweep follows the actual
    // velocity of the mouth, including a sideways flick while standing still.
    V impulse=(toss*(1.19f-.44f*tow.load)+Z*sqrtf(size)*(1.43f-.33f*tow.load))*push;
    if(tow.kind==Tow::Block){
        if(masonry::gripping(*this))masonry::tug(*this,mouth(),launch?impulse+toss:O,stepTime,true);
    }else if(tow.kind==Tow::Dial){
        if(tow.id>=0&&tow.id<dial::count&&dial.open(tow.id)&&!dial.missing(tow.id)){
            auto& a=dial.part[tow.id];
            a.v=capped(a.v+impulse,4.15f);
            a.w=capped(a.w+crossp(tow.grab-a.p,impulse)*147.f,31.f);
        }
    }else if(tow.kind==Tow::Timber){
        if(auto* d=board(*this)){
            d->speed=capped(d->speed+impulse,7.1f);
            d->clamped=false;d->bounces=0;d->stopped=-1;
            d->azimuth=wrap(d->azimuth+d->spin.z);
            d->spin.z=clamp(d->spin.z+crossp(tow.grab-d->p,impulse).z*11.f,-12.f,12.f);
            d->azimuth-=d->spin.z;
        }
    }else if(tow.kind==Tow::Fruit&&tow.id>=0&&tow.id<int(food.size())){
        auto& f=food[tow.id];
        if(f.eaten<0){
            f.thrown=f.rolling=true;
            f.velocity=capped(f.velocity+impulse,small(f)?3.84f:7.44f);
        }
    }
    if(push>.25f){
        tow.thrown++;
        emit(Sound::Wing,.202f+.18f*push,1.25f-.27f*tow.load,earPan(tow.grab));
    }
    if(launch){airJaw=.07f;airDelay=.214f;}
    tow.kind=Tow::Empty;tow.id=-1;tow.locked=true;tow.last=time;tow.tension=0;
}
bool Game::eatHeld(){
    auto kind=tow.kind;
    int n=tow.id;
    V point=tow.grab;
    auto d=kind==Tow::Timber?board(*this):nullptr;
    if(kind==Tow::Dial){
        dropJaw(false);
        if(!biteDial(false,n))return false;
    }else if(kind==Tow::Fruit&&n>=0&&n<int(food.size())&&canEat(food[n])){
        dropJaw(false);biting=0;bites++;lastBite=point;
        if(firstBite<0)firstBite=time;
        biteRun::food(*this,food[n]);swallow(food[n]);
    }else if(d){
        dropJaw(false);
        d->taken=d->age;d->ttl=d->age+.169f/jawTempo();
        lastBite=point;biting=0;bites++;
        emit(Sound::Wood,.34f,.84f,earPan(point));
        prepareCrunch({Sound::SnapDry,.47f,1.16f,earPan(point)});
        breakSurface(point,Break::Timber,.229f);
    }else{
        // Resolve the original contact while its identity is still pinned.
        V at=point;
        bool ok=kind==Tow::Block&&biteRubble(biteReach(),at);
        dropJaw(false);
        if(!ok)return false;
        biting=0;lastBite=at;bites++;
        prepareCrunch({Sound::Rubble,.42f,.91f,earPan(at)});
    }
    tow.swallowed++;
    return true;
}
}
