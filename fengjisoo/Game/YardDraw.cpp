#include "Play.hpp"
namespace alley {
void Game::drawYard(Shot& shot)const{
    if(brokenShop()||p.y>4.5||fabsf(p.x)>7||p.y<yardEnd-6)return;
    auto& s=*scene;
    auto& fixed=shot.scenery;
    auto& live=shot.moving;
    // A front view of the player can look through the cabinet even when
    // the steering yaw points out to the street. Include the court behind
    // the opening and the surviving slats together in that view.
    bool seesHatch=false;
    if(p.y>=-2.99f&&p.y<.34f&&fabsf(p.x)<3.22f){
        const auto& c=shot.cam;
        V d=v(0,sillY,.428f)-c.eye;
        constexpr float radius=.81f; // encloses the 1.344 x .856 opening
        float farSide=dotp(d,c.forward)+radius;
        seesHatch=farSide>c.nearZ&&fabsf(dotp(d,c.right))<radius+farSide*c.tangent*c.aspect&&
                  fabsf(dotp(d,c.up))<radius+farSide*c.tangent;
    }
    if(seesHatch||p.y< -2.27f||(p.y<0&&cosf(viewYaw)<.15f)){
        fixed.insert(fixed.end(),s.festival.begin(),s.festival.end());
        if(p.y<-2.27f)shot.lightingKey+=222211u;
        V gong=courtGong();
        // From the hit, swing away from the tile, then meet its stop with
        // progressively less travel. A different arrival time cannot pre-tilt it.
        float age=parade()?std::max(0.f,time-yard.release):0.f;
        float sway=yard.drum>0?.32f*yard.drum*yard.drum*fabsf(sinf(age*8.4f)):0.f;
        live.add(s.festivalDrum,pose(gong,tileYaw(dominoCount-1))*trans(v(0,.152f,.414f))*rx(sway));
        for(int i=0;i<dominoCount;i++){
            auto q=tileBase(i);
            float a=yard.swing[i],kick=clamp(fabsf(a)/1.344f);
            live.add(s.domino[(i+2)%5],pose(q,tileYaw(i))*trans(Z*(.023f*kick))*rx(-a));
            if(len(p-q)<2.6)shot.contact(q,.115);
        }
        float open=smooth(0,.467,age);
        M cloth=trans(v(0,-9.841,open*.972))*scale(v(1,1,1-open*.95));
        V hem=pt(cloth,Z*.1055f);
        // Once fully wound, all remaining cloth and cord are inside the
        // top roller and the two end ferrules. Keep the solid key visible.
        if(open<1.f)live.add(s.curtain,cloth);
        live.add(s.turnKey,trans(hem));
        float turn=(hem.z-.1055f)/.079f;
        for(int k:{-1,1})live.add(s.windVane,trans(v(k*.397f,-9.748f,.972f/.95f))*ry(k*turn));
        if(yard.activated<0&&inYard()){
            for(int j:{0,9,18})live.add(s.fx[Glint],trans(tileBase(j)+Z*(.465+.041*sinf(time*3.61+j)))*scale(2.75));
        }
    }
    if(seesHatch||p.y< -2.99f||cosf(viewYaw)<.03f){
        for(int j=0;j<bars;j++){
            M place=trans(v(barCenter(j),sillY,0));
            for(int k=0;k<3;k++){
                int n=plankID(j,k),id=s.woodChip[n];
                if(!yard.missing(j,k)){live.add(id,place);continue;}
                float u=time-yard.strikeAt[n];if(u>1.113f)continue;
                V mid=s.meshes[id].bounds.center();
                float t=clamp(u/1.113f),a=1-smooth(.737f,1.113f,u);
                float side=1-2*(n&1);
                float impact=chipFall(mid.z);
                float h=u<impact?mid.z+1.284f*u-u*u*4.91f:.026f+.095f*fabsf(sinf((u-impact)*14))*expf(-7.62f*(u-impact));
                float drift=1-expf(-5.6f*u);
                V q=v(side*.108f*drift,(n%3==1?1:-1)*(.42f+.1f*side)*drift,std::max(.025f,h));
                float roll=std::min(u,impact)*7.145f;
                float lay=clamp(u/impact);
                live.add(id,place*trans(q)*rz(roll*side)*rx(lay*pi*.5f)*ry((1-lay)*roll)*scale(std::max(.003f,a))*trans(-mid));
                if(t>.38f&&t<.94f)shot.contact(pt(place,q),.134f*a);
            }
        }
    }
    if(!atShop())return;
    for(int i=seaLayout;i<clockLayout;i++)if(!gone(i)&&scene->sites[i].kind!=K::LionTrain){
        V q=town[i].pos;float dist=len(p-q);
        if(dist>4.5f)continue;
        shot.contact(xy(q),.126f);
        if(windup(scene->sites[i].kind)&&dist<2.77f){
            float t=sinf(i*1.37f+time*1.951f);
            float k=2.1f*smooth(.53,1,t);
            if(k>.04f)live.add(s.fx[Glint],trans(q+v(.063,-.031,.079f+scene->sites[i].half.z*2))*scale(k));
        }
    }
    if(yard.crank>0||yard.rush>0){
        for(int j=0;j<8;j++){
            V q=p+heading(j*tau/8+time*5.78f)*size*.62f+Z*.087f;
            live.add(s.fx[Glint],trans(q)*scale(1.76f));
        }
    }
}
}
