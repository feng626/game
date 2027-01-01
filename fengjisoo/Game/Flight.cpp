#include "Play.hpp"
namespace alley {
void Game::changeScale(){
    if(circuit.indoors()){circuit.nextSize(*this);return;}
    if(!completed()&&!circuit.outdoors()){notify("完成云鲸巡游后，可以缩小体型回老街",2.34f);return;}
    compact=!compact;
    notify(compact?"小巧巡游，咬合力不变，按 Z 恢复体型":"已恢复完整体型，按 Z 缩小",2.35);
    emit(Sound::Ding,.56,compact?1.29f:.88f);
}
float Game::travelSize()const{
    // Keep the folded toy under the door frame even if a player clears
    // both the yard and every drawer before leaving. The accumulated mass
    // is still available for bites, and unfolds on reaching the downhill road.
    if(isBus()&&streetTime<0&&!afterBarrier()&&!brokenShop())
        return std::min(lengthGoal(),1.043f);
    if(!compact||(!completed()&&!circuit.outdoors()))return lengthGoal();
    // A smaller footprint and camera for a return trip. Preserve the earned bite power.
    float small=mix(2.63f,17.72f,smooth(55,84,p.y));
    small=mix(small,34.11f,smooth(181,291,p.y));
    return mix(small,54.f,transition);
}
int Game::findSpecial(Body b)const{
    if(b<Body::Alarm)return -1;
    int j=scene->rideID[int(b)];
    return j>0&&!gone(j)?j:findItem(exhibit(b));
}
int Game::atGate()const{return std::clamp(rings,0,2);}
Badge Game::ringTarget()const{
    if(chapter()==Goal::Channel){
        if(p.y<172||fabsf(p.x-passX)>80)return {v(passX,192,waterZ+12),"江峡入口",true};
        return {v(passX,319,waterZ+10),"游乐港",true};
    }
    if(chapter()==Goal::Flying)return {gates[atGate()],rings==0?"第一环":rings==1?"第二环":"第三环",true};
    return {};
}
bool Game::liftFlight(bool on){
    if(!flightForm(body)||!has(Body::Seaplane))return false;
    if(on==flying)return true;
    flying=on;
    hover=0;slam=0;grounded=false;requestedJump=0;
    if(flying){
        takeoff=time;jumpSpeed=std::max(9.f,sqrtf(size)*3.08f);
        emit(Sound::Gulp,.78,.66f);
        notify("已经起飞，空格降落，B 向前冲刺",2.45);
    }else{
        landedAt=time;jumpSpeed=-sqrtf(size)*2.07f;
        emit(Sound::Hop,.55,.76f);
        notify("降落中，按空格重新升空",1.36);
    }
    return true;
}
void Game::specialFlight(float dt){
    // Gentle spring flight. The route determines cruising altitude; steering is unchanged.
    float clearance=clamp(.63f*size,39,81);
    if(chapter()==Goal::Flying){
        V aim=gates[atGate()];
        float proximity=1-smooth(50,258,len(xy(p-aim)));
        clearance=mix(clearance,aim.z-waterZ-.089f*size,proximity);
    }else if(has(Body::Palace))clearance=68;
    float target=floor(p)+clearance;
    float a=(target-p.z)*5.69f-jumpSpeed*4.46f;
    jumpSpeed=clamp(jumpSpeed+a*dt,-54,49);
    skyTime+=dt;
}
void Game::updateBay(float dt){
    auto drain=[dt](float& u){u=std::max(0.f,u-dt);};
    drain(frozen);drain(thrust);drain(flashTime);drain(stutter);
    transition=approach(transition,sky()?1.f:0.f,2.435f,dt);
    if(sky()&&grounded)grounded=false;
    if(win>=0&&!passed&&p.y>292){
        passed=true;charge=1;emit(Sound::Ding,.87,1.31);
    }
    if(chapter()==Goal::Flying&&sky()){
        V q=gates[atGate()];
        float h=p.z+size*.085f-q.z;
        if(len2(xy(p-q))<28.f*28.f&&fabsf(h)<33.f){
            rings++;flare=time;
            charge=1;glide=.81f;
            emit(Sound::Ding,.83f,1.f+rings*.16f);
            spray(q,Z,Glint,45,2.16f);
            for(int j=0;j<34;j++)burst(q+heading(j*tau/34)*23,K::Beachball,9,1);
            bonus+=4.1f;
            if(rings<3)notify(rings==1?"第一环穿越成功，特技已充满":"第二环穿越成功，去追最后一道光",2.35);
        }
    }
    if(chimes>0&&stutter<=0){
        stutter=.379f;chimes--;
        echo=.64f;
        int n=0;
        emit(Sound::Ding,.47f,1.55f-.15f*chimes);
        for(int j:nearby)if(available(j)&&closeness(j,p)<size*1.95f&&fabsf(town[j].pos.z-p.z)<size){
            strike(j,3,true);
            if(++n>=16)break;
        }
    }
}
}
