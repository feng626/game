#include "Play.hpp"
#include "HillHorn.hpp"
#include "BitePath.hpp"

namespace alley {
namespace {
// The road follows a straight grade here. Reject fruit that would have to
// cross a standing hamper, the shop threshold or the line of stone rails.
bool inLane(const Game& g,V origin,V delta){
    V tail=origin+delta*1.36f;
    if(tail.y<.94f||tail.y>15.86f||fabsf(tail.x)>2.98f)return false;
    // The uphill end has no backstop in the citrus integrator. Reserve the
    // missed catch and first skip towards the shop as in hill::offer.
    if(delta.y<0.f&&origin.y+delta.y*2.06f<.94f)return false;
    for(const auto& b:g.baskets)if(b.hp>0){
        V gap=xy(b.base()-origin);
        float u=clamp(dotp(gap,delta)/std::max(.001f,len2(delta)),0.f,1.36f);
        if(len2(gap-delta*u)<.763f*.763f)return false;
    }
    return true;
}
}
bool Game::lionToss(float inner,bool braking){
    if(!lionCoach()||!grounded||size>5.83f||streetTime<0||ropeRide()||ropeAir()||
       canopyRun||toyHunt||onGallery()||atShop()||sky())return false;
    bool slope=!afterBarrier();
    if(slope&&(p.y<1.24f||p.y>15.86f||fabsf(p.x)>3.04f))return false;
    V front=heading(yaw),side=across(yaw);
    float range=slope?3.62f:inner+clamp(size*1.67f,1.81f,3.66f);
    int launches=0;
    // Apply one impulse to each real fruit. Aim a little left, then right,
    // then dead centre. Missed catches land, spin and roll as before.
    for(int i=0;i<3;i++){
        float t=stepTime*(39+17*i);
        // Releasing the stick on the honk coasts to rest with the same
        // damping as move(). Sum the future discrete steps once at launch.
        float coast=-stepTime*expm1f(-brakeDamping*t)/expm1f(brakeDamping*stepTime);
        V run=xy(velocity)*(braking?coast:t);
        float limit=std::min(1.55f,.82f*size+.37f);
        if(len2(run)>limit*limit)run=unit(run)*limit;
        V target=p+front*(.435f*size)+side*(i==0?-.083f:i==1?.074f:0.f)*size+run;
        target.z=ground(target.y)+clamp(size*.182f,.15f,.46f);
        Food* best=nullptr;
        float bestScore=1.e8f;
        V speed=O;
        for(int k=0;k<int(food.size());k++){
            auto& f=food[k];
            if(f.eaten>=0||f.thrown)continue;
            if(slope){
                if(!hill::citrus(f)||goldOrange(k)||f.p.y<1.06f||f.p.y>15.86f)continue;
            }else if(f.kind!=CartOrange&&f.kind!=FallenMelon)continue;
            V d=xy(f.p-p);
            if(len2(d)>range*range||len2(d)<inner*inner||len2(d)<.31f*size*size)continue;
            V delta=target-f.p;
            float score=len2(xy(delta))+.39f*std::max(0.f,-dotp(d,front));
            if(score>=bestScore||!canEat(f))continue;
            if(slope&&!inLane(*this,f.p,xy(delta)))continue;
            float gravity=slope?9.31f:9.81f;
            V impulse=delta/t+Z*(.5f*gravity*(t+stepTime));
            if(impulse.z<.85f||impulse.z>6.f||len2(xy(impulse))>(slope?79.f:144.f))continue;
            best=&f;bestScore=score;speed=impulse;
        }
        if(!best)continue;
        best->velocity=speed;
        best->thrown=best->rolling=true;
        launches++;
    }
    if(!launches)return false;
    emit(Sound::Spring,.216f+.061f*launches,1.113f);
    return true;
}
bool Game::catchLion(){
    if(!lionCoach()||hornLock<=0||echo<=.052f||echo>=.632f||size>5.83f||
       dropping()||movie.aboard||onGallery()||ropeRide()||ropeAir()||atShop())return false;
    V lip=mouth(),front=heading(yaw),right=across(yaw);
    Food *target=nullptr;
    float cost=1.e6f;
    for(auto& f:food){
        if(f.eaten>=0||!f.thrown||!hill::catchInAir(*this,f)||!canEat(f))continue;
        float r=foodR[f.kind]*f.size;
        V d=xy(f.p-p);
        float reach=size*.727f+.037f+r;
        if(dotp(d,front)<.063f*size||len2(d)>reach*reach||
           fabsf(dotp(d,right))>.381f*size+r||fabsf(f.p.z+r-lip.z)>.322f*size+r)continue;
        float score=len2(xy(f.p-lip))+.071f*std::max(0.f,f.p.z-p.z);
        if(score>=cost||!bitepath::open(*this,f.p+Z*r))continue;
        target=&f;cost=score;
    }
    if(!target)return false;
    // Do not turn the whole vehicle to face the first orange. The second
    // and third are still following the line the player chose on the honk.
    biting=airJaw>=0?.06f*chompAmount():0.f;
    ++bites;
    if(firstBite<0)firstBite=time;
    biteRun::food(*this,*target);swallow(*target);
    return true;
}
}
