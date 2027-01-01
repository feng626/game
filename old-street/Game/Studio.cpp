#include "Play.hpp"
#include <bit>

namespace alley {
namespace {
using namespace darkroom;
bool fits(const darkroom::State& room,float y,float half,float high){
    if(y-half<back||y+half>front||high>=rise*8)return false;
    for(int j=0;j<8&&j*rise<high;j++)for(int i=0;i<8;i++){
        if(back+span*i>=y+half||back+span*(i+1)<=y-half)continue;
        if(!room.missing(j*8+i))return false;
    }
    return true;
}
}
bool Game::nearStudio()const{
    return p.x<darkroom::inner&&p.x> -5.88f&&p.y<.46f&&p.y> -5.48f&&!brokenShop();
}
bool Game::studioBite(float reach,bool pound,bool pressed){
    using namespace darkroom;
    if(p.x> -1.63f||brokenShop()||big()||onGallery()||p.y>0||p.y< -5.42f)return false;
    V f=heading(yaw);
    auto bite=[&](V at){
        if(firstBite<0)firstBite=time;
        biting=0;++bites;
        if(!pound&&len2(velocity)<.04f&&len2(xy(at-p))>.002f){
            lockAngle=atan2f(at.x-p.x,at.y-p.y);safeTurn=.108f;
        }
    };
    auto& r=studio;
    float plane=p.x<(inner+outer)*.5f?outer:inner;
    float sign=plane==inner?1.f:-1.f;
    float dx=std::abs(p.x-plane);
    if(dx<=reach+.059f&&p.y>=back-.035f&&p.y<=front+.035f&&
       p.z<1.38f&&(pound||f.x*sign<-.275f)){
        // Trace the jaw to the actual struck part. Score rows in the same
        // irregular patch and peel the layers a few pieces at a time.
        float y=clamp(p.y+f.y*dx,back+.016f,front-.016f);
        float z=clamp(mouth().z+.103f,.223f,1.387f);
        V local=v(plane,y,z);
        float spanY=std::max(.408f,size*.71f+.146f);
        float spanZ=std::max(.576f,size*.75f+.31f);
        struct Candidate{float score;int id;};
        std::array<Candidate,64> list;
        int n=0;
        for(int i=0;i<64;++i){
            if(r.missing(i))continue;
            V d=middle(i)-local;
            float a=d.y/spanY,b=d.z/spanZ;
            if(a*a+b*b>1.06f&&!(std::abs(a)<.83f&&std::abs(b)<.63f))continue;
            float score=a*a+b*b*1.34f+.0096f*((31*i+2)%7);
            list[n++]={score,i};
        }
        if(n){
            std::sort(list.begin(),list.begin()+n,[](auto a,auto b){return a.score<b.score;});
            int biteWidth=std::min(n,pound?15:(r.intact()?3:(size<.423f?5:8)));
            if(r.intact()){r.first=time;r.origin=y;}
            r.hit=time;
            for(int i=0;i<biteWidth;++i)r.broken[list[i].id]=time;
            bite(local);
            emit(Sound::Rubble,.51f,.92f+float(list[0].id%6)*.051f,earPan(local));
            emit(Sound::Crate,.34f,1.26f,earPan(local));
            spray(local+X*(.023f*sign),unit(v(sign,0,.32f)),Chip,6,1.07f);
            impact=pound?.54f:.26f;
            if(fits(r,y,size*.39f+.015f,size*.511f+.108f)){
                if(hintTime>0&&r.first>=0&&time-r.first<1.67f)hintTime=0;
            }else if(r.first==time)notify("墙后有光，按住 J 咬开缺口",1.67f);
            return true;
        }
    }
    if(!nearStudio()||r.taken>=0||p.z>.82f)return false;
    V at=darkroom::stand;
    float d=len(xy(at-p));
    if(d>reach+(r.bent<0?.356f:.301f))return false;
    if(!pound&&d>.221f&&dotp(unit(xy(at-p)),f)<.20f)return false;
    if(r.bent<0){
        r.bent=time;bite(at);
        emit(Sound::Collapse,.69f,1.32f,earPan(at));
        spray(at+Z*.17f,unit(mouth()-at),Chip,12,1.04f);
        impact=.35f;return true;
    }
    if(time-r.bent<.278f)return false;
    bite(at);
    r.taken=time;
    // Arrival happens during the bite. Retire its pin in this same tick,
    // including a save made before the next map update.
    if(paper.pin==plan::Studio)paper={};
    if(!isBus()){
        busTime=time;radioBox.lift=radioBox.lift<0?time:radioBox.lift;
    }
    ++swallowed;countBite();pickup="折叠相机";growth=1;
    unlocked.set(int(Body::CameraBox));
    if(automatic){
        selectBody(Body::CameraBox,true);
        notify("玻璃门开向老街，按 B 洗出一张老照片",2.66f);
    }else{
        recipe=int(Body::CameraBox);recipeTime=time;
        notify("折叠相机已入藏   ·   按 G 可以变身",2.67f);
    }
    charge=1;emit(Sound::Eat,.57f,.95f);
    emit(Sound::Ratchet,.78f,1.14f);
    return true;
}

void Game::tickStudio(){
    using namespace darkroom;
    if(p.x> -2.50f||p.y< -5.46f||p.y>1.12f||big()||brokenShop())return;
    auto& r=studio;
    if(p.y<-.86f)return;
    if(std::abs(p.x-doorX)<.643f&&p.y<=0&&r.opened<0&&!r.intact()){
        r.opened=time;
        emit(Sound::Wood,.47f,.79f);
        emit(Sound::Click2,.29f,1.34f);
    }
    if(r.opened>=0&&p.y>.061f&&r.departed<0&&std::abs(p.x-doorX)<.55f){
        r.departed=time;
        if(!isBus()){
            busTime=time;growth=1;charge=1;
            radioBox.lift=radioBox.lift<0?time:radioBox.lift;
        }
    }
}
void Game::studioPower(){
    if((studio.taken>=0&&time-studio.taken<2.7f)||
       (studio.departed>=0&&streetTime>=0&&time-streetTime<2.83f))hintTime=0;
    studio.print=time;
    studio.scene=p.y<.26f?0:p.y<25.f?1:2;
    emit(Sound::Ratchet,.54f,1.33f);
    emit(Sound::Click,.56f,.79f);
}
Badge Game::studioLead(bool backToShop)const{
    using namespace darkroom;
    const float half=size*.39f+.015f, high=size*.511f+.108f;
    // A second, off-centre bite is allowed. Look first for a hole that
    // already fits this body, including when returning as a bigger camera.
    float y=studio.intact()?(front+back)*.5f:clamp(studio.origin,back+half,front-half);
    float desired=y,best=1.e5f;
    if(!studio.intact())for(int i=0;i<=32;i++){
        float q=back+span*(i*.25f);
        if(!fits(studio,q,half,high))continue;
        float d=fabsf(p.y-q)+.28f*fabsf(desired-q);
        if(d<best){best=d;y=q;}
    }
    if(!backToShop&&p.x>=inner){
        if(best>=1.e5f)return {v(inner,y,.25f),"咬开画片后的旧墙",true};
        return {v(aisle,y,.137f),"穿过墙洞",true};
    }
    if(backToShop){
        if(p.y> -2.86f&&p.x< -3.79f)return {v(aisle,-2.67f,.14f),"从榕树旁回去",true};
        if(best>=1.e5f)return {v(outer,y,.23f),"把墙洞咬宽一点",true};
        return {v(inner+.42f,y,.17f),"穿回修理铺",true};
    }
    if(p.y< -2.81f)return {v(aisle,-2.50f,.165f),"沿木廊往前",true};
    if(studio.taken<0)return {darkroom::stand+Z*(studio.bent<0?.307f:.17f),
                              studio.bent<0?"咬倒相机架":"吞下折叠相机",true};
    return {};
}
Badge Game::studioGuide()const{
    using namespace darkroom;
    if(p.x> -1.425f||p.y< -5.44f||p.y>.31f||onGallery()||big()||brokenShop()||
       manualGoal>=0||reelRun||toyHunt||canopyRun)return {};
    auto& r=studio;
    if(p.x>=inner){
        if(p.y<back-.05f||p.y>front+.12f||
           (heading(yaw).x>-.29f&&(r.hit<0||time-r.hit>1.1f)))return {};
        float center=r.intact()?(front+back)*.5f:clamp(p.y,back+.25f,front-.25f);
        if(!fits(r,center,size*.39f+.015f,size*.511f+.108f))
            return {v(inner,center,.25f),"咬开画片后的旧墙",true};
        return {v(aisle,center,.137f),"穿过墙洞",true};
    }
    if(p.y< -2.638f&&p.y>back-.12f&&heading(yaw).x>.55f)return {};
    if(p.x< -5.81f||p.y< -5.44f||(r.intact()&&r.opened<0))return {};
    if(p.y< -2.80f)return {v(aisle,-2.50f,.165f),"沿木廊往前",true};
    if(r.taken<0&&p.y<-.835f&&r.opened<0)
        return {darkroom::stand+Z*(r.bent<0?.307f:.17f),r.bent<0?"咬倒相机架":"吞下折叠相机",true};
    return {v(doorX,p.y<-.851f?-.71f:.79f,.171f),"推门上街",true};
}
}
