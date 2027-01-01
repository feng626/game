#include "Play.hpp"
#include "OrangeSlat.hpp"

namespace alley {
namespace {
using namespace wicket;
float cutTop(int i){
    // A low slot through the middle keeps the sunlit street visible to
    // the little pencil case, even before the sprung doors open.
    float x=posterAt(i).x;
    return .913f-.052f*std::abs(x)-.64f*(1-smooth(.087f,.331f,fabsf(x)));
}
V plankPoint(int i){
    V q=posterAt(i);q.z=(cutTop(i)+.125f)*.5f;return q;
}
}
void Scene::shopSign(){
    using namespace wicket;
    Random r{8732811};
    for(int i=0;i<boards;i++)signPlank[i]=model([&]{
        workshop::orangeSlat(*this,i,boards,plankPoint(i),posterPitch,cutTop(i),r);
    });
    signWhole=joined(signPlank[0],signPlank[boards-1]);
}
void Game::flingBoard(int id,bool green,float force){
    using namespace wicket;
    Random gen{uint32_t(135843+7*id+(green?721:0))};
    V start=green?panel(id%columns,id/columns):plankPoint(id);
    float center=green?inset.markX:p.x;
    float lateral=clamp((start.x-center)*(green?3.4f:1.56f),-1,1);
    auto& fly=inset.boards.emplace_back();
    fly.id=id;fly.green=green;fly.start=fly.pos=start;
    fly.age=-std::abs(lateral)*.061f-gen.rnd(0,.026f);
    fly.ttl=gen.rnd(2.067f,3.873f);
    float lift=1.01f-.478f*fabsf(lateral);
    fly.speed=v(1.233f*lateral+gen.rnd(-.516f,.516f),gen.rnd(1.257f,2.09f)*lift,gen.rnd(.582f,1.37f))*force;
    fly.spin=gen.box(6.6f,6.1f,4.31f)+v(-3.27,1.414f*lateral,3.33f*lateral);
    fly.spin.y*=green?1.f:.41f;
}
void Game::hitDoor(bool sprint,float dt){
    using namespace wicket;
    if(brokenShop()||big()||toyHunt||onGallery()||dropping()||!unlockedSide())return;
    if(streetTime>=0){
        inset.wind=0;
        if(inset.departed<0||inset.strike>=0||fabsf(p.x)>.963f||p.y<.116f||p.y>1.13f||velocity.y>-.173f)return;
        if(p.y-size*.431f>posterY+.061f)return;
        inset.strike=time;
        for(int j=0;j<boards;j++){
            flingBoard(j,false,sprint?1.57f:1.041f);
            auto& panel=inset.boards.back();
            panel.speed.y*=-1;panel.spin.x*=-1;
        }
        spray(v(p.x,posterY,.312f),-Y+Z*.632f,Chip,17,1.241f);
        emit(Sound::Split,.687f,1.17f);impact=.642f;
        if(p.z<ledge-.01f&&grounded&&!beyondSill(p.x)){
            jumpSpeed=2.286f;grounded=false;requestedJump=0;
            velocity.y=std::min(velocity.y,-1.57f);dash=.196f;
        }
        return;
    }
    if(p.y< -2.3f||p.y>.438f){inset.wind=0;return;}
    // Collect run-up only on an actual approach. Rubbing against the wall
    // or holding Shift while standing still does not trigger a break.
    if(sprint&&velocity.y>.47f&&cosf(yaw)>.548f)
        inset.wind=std::min(.623f,inset.wind+dt*velocity.y);
    else inset.wind=std::max(0.f,inset.wind-dt*1.956f);
    bool charging=inset.wind>.274f&&sprint&&velocity.y>.54f;
    float front=p.y+size*.444f;
    if(isBus()&&(railReady||fractured>=4)&&inset.strike<0&&fabsf(p.x)<.949f&&front>=posterY-.045f&&velocity.y>.071f){
        float force=charging||usedRamp?2.09f:1.43f;
        inset.strike=time;
        for(int i=0;i<boards;i++)flingBoard(i,false,force);
        emit(Sound::Crate,.77f,.851f);emit(Sound::Punch,.434f,1.12f);
        spray(v(p.x,posterY,.389),Y+Z*.573f,Chip,22,1.78f);
        impact=.694f;bump=.45f;
        if(charging||usedRamp){
            velocity.y=std::max(velocity.y,2.82f);
            dash=std::max(dash,.316f);
        }
        return;
    }
    if(!charging||front<-.026f||p.y>0||p.x<low+.057f||p.x>high-.057f||p.z>.536f)return;
    // A dash only needs to break wood if this body would collide here.
    // Use the standing clearance tested by touchInset, including taller toys.
    if(fitsInset(p.x,p.z,radius()*.87f,insetHeight()))return;
    float pad=std::min(.45f,radius()+.078f);
    float heightNeed=std::min(.95f,p.z+size*1.08f+.106f);
    float center=clamp(p.x,low+pad,high-pad);
    inset.markX=center;int lost=0;
    for(int col=0;col<columns;col++){
        if(low+col*width>=center+pad||low+(col+1)*width<=center-pad)continue;
        for(int row=0;row<wicket::rows;row++){
            int id=slot(col,row);
            if(inset.missing(id)||row*wicket::height>heightNeed+((col+2*row)%4==0?.133f:0.f))continue;
            inset.gap[id/32]|=1u<<(id%32);
            flingBoard(id,true,1.65f);lost++;
        }
    }
    if(lost==0)return;
    if(inset.opened<0)inset.opened=time;
    inset.last=time;inset.wind=0;p.x=center;
    dash=.343f;velocity.x*=.471f;velocity.y=std::max(1.922f,velocity.y);
    bump=.667f;impact=.747f;
    // The crossing itself still promotes the toy, once its centre clears the jamb.
    emit(Sound::Split,.871f,.77f);emit(Sound::Spring,.416f,1.27f);
    spray(v(center,0,.31f),Y+Z*.711f,Chip,23,1.66f);
    scatterParts(v(center,0,.136f),.787f,1.68f);
}
void Game::tickBoards(float dt){
    using namespace wicket;
    for(auto& b:inset.boards){
        b.age+=dt;
        if(b.age<0)continue;
        if(b.taps<3){
            b.speed.z-=9.81f*dt;b.pos+=b.speed*dt;
            b.turn+=b.spin*dt;
            float slope=descent(b.pos.y);
            V n=vec(rx(slope),Z);
            V half=b.green?v(width,.063,wicket::height)*.5f:v(posterPitch,.031f,cutTop(b.id)-.125f)*.5f;
            M rotation=rz(b.turn.z)*ry(b.turn.y)*rx(b.turn.x);
            V up=v(dotp(vec(rotation,X),n),dotp(vec(rotation,Y),n),dotp(vec(rotation,Z),n));
            float contact=ground(b.pos.y)+.005f+dotp(simd_abs(up),half)/n.z;
            float impactSpeed=-dotp(b.speed,n);
            if(b.pos.z<contact&&impactSpeed>0){
                b.pos.z=contact;b.speed=(b.speed+n*impactSpeed*1.36f)*.718f;
                b.spin*=.584f;
                if(!b.taps&&impactSpeed>1.65f&&b.id%4==0)emit(Sound::Clack,.171f,.737f+.054f*(b.id%9),earPan(b.pos));
                b.taps++;
            }
        }
        if(b.taps>=3||b.age>1.57f){
            b.taps=3;
            float x=wrap(b.turn.x);
            b.turn.x=follow(x,x<0?-pi*.5f:pi*.5f,14.66f,dt);
            b.turn.y=follow(b.turn.y,0,14.66f,dt);
            b.pos.z=approach(b.pos.z,ground(b.pos.y)+(b.green?.038f:.021f)+.0013f*(b.id%4),14.f,dt);
        }
    }
    std::erase_if(inset.boards,[](auto& b){return b.age>=b.ttl;});
}
void Game::drawPanels(Shot& shot)const{
    using namespace wicket;
    if(inset.strike<0&&(streetTime<0||inset.departed>=0)){
        bool crosses=(shot.cam.eye.y<posterY)!=(p.y<posterY);
        shot.moving.add(scene->signWhole,matrix_identity_float4x4,V4{1,1,1,crosses?2.25f:1.f});
    }
    for(const auto& b:inset.boards){
        float age=std::max(0.f,b.age);
        float amount=1.f-smooth(b.ttl-.584f,b.ttl,age);
        if(amount<.017f)continue;
        M turn=rz(b.turn.z)*ry(b.turn.y)*rx(b.turn.x);
        if(b.taps>=3)turn=rx(descent(b.pos.y))*turn;
        M place=trans(b.pos)*turn*scale(amount)*trans(-b.start);
        shot.moving.add(b.green?scene->slat[b.id]:scene->signPlank[b.id],place);
        // On an immediate turn back through the door, splinters can still
        // cross the lens. Use the same local cutaway as the intact sign.
        if(b.age>=0&&b.taps<3)shot.moving.back().tint.w=2.f;
        if(age>.119f&&b.pos.y>0&&b.id%2==0&&shot.shadows.size()<28)shot.contact(road(b.pos.x,b.pos.y,.011f),b.green?.088f:.158f);
    }
}
}
