#include "World.hpp"
#include "Play.hpp"
#include "Cumulus.hpp"
namespace alley {
void Scene::routeArt(){
    Random rng{257257};
    Mat softWhite=Mat(0xfff2df,Solid,1,.86),lantern=Mat(0xffca52,Glow),
        edge=Mat(0xe69b32,Enamel,.92,.32),sunlight=Mat(0xffde74,Lamp),copper=brass(0xe09135);
    for(int k=0;k<4;k++)clouds[k]=model([&]{skyline::cumulus(*this,rng,k);});
    smoke=model([&]{
        ball(O,v(.876,.778,.86),softWhite,9,5);
        ball(v(.427,.37,.573),.457,softWhite,8,4);
        ball(v(-.37,.273,.448),.621,softWhite,7,4);
    });
    trailPart=model([&]{
        spin(O,{{0,-.65},{.25,-.52},{.42,-.115},{.49,.27},{.343,.427},{0,.5}},Mat(0xfaecd5,Solid),6);
    });
    goldRing=model([&]{
        ring(O,Y,1,.036,copper,72,9);
        ring(O,Y,.952,.023,lantern,72,7);
        ring(O,Y,1.082,.012,edge,72,6);
        for(int j=0;j<48;j++){
            float a=tau*j/48;
            V p=rot(Z,Y,a);
            at(trans(p*1.038f)*ry(a),[&]{
                block(O,v(.029,.052,j%3?.072:.129),j%2?edge:sunlight);
                if(j%3==0){
                    ball(Z*.046,.043,lantern,9,5);
                    rod(Z*.053,Z*.174,.036,edge,6,.001,true);
                }
            });
        }
    });
    ringGem=model([&]{
        for(int d:{-1,1}){
            V a=Z*(.146*d);
            for(int i=0;i<4;i++)tri(a,heading(i*pi/2)*.068,heading((i+1)*pi/2)*.068,lantern);
        }
    });
    flareArc=model([&]{ring(O,Y,1,.0143,Mat(0xffec7b,Glow),80,6);});
    runwayLight=model([&]{
        spin(O,{{0,-1},{1.61,-.6},{1.31,.717},{.695,1.16},{0,1.31}},paint(0xbe3a25),12);
        cyl(Z*1.52,.411,1.81,steel());
        cyl(Z*2.43,.721,.632,lacquer(0x304860));
        ball(Z*3.1,v(.631,.631,.81),Mat(0xffffff,Glow),9,5);
        ring(Z*.081,Z,1.51,.091,Mat(0xe3ecee,Wake),19,4);
    });
    balloonLight=model([&]{
        spin(O,{{0,-.63},{.416,-.436},{.537,.371},{.457,.682},{0,.717}},Mat(0xfb6b19,Lamp),8);
        cyl(Z*.656,.434,.146,paint(0x932a1c),12);
        cyl(Z*.683,.347,.156,Mat(0xffb835,Glow),8);
        cyl(-Z*.598,.305,.102,wood(0x633a17),9);
    });
    pennantLine=model([&]{
        for(int d:{-1,1})at(trans(X*2.44*d)*rz(d*.718),[&]{
            shell(O,v(1.536,7.41,.316),.476,.109,Mat(0xffbd4e,Glow));
        });
    });
}
namespace {
bool seen(const Camera& c,V p,float extent,float limit){
    V axis=p-c.eye;
    if(len2(axis)>limit*limit)return false;
    float reach=dotp(c.forward,axis);
    if(reach<-extent)return false;
    return fabsf(dotp(c.right,axis))<=reach*c.aspect*c.tangent+extent*1.71f&&
        fabsf(dotp(c.up,axis))<=reach*c.tangent+extent*1.38f;
}
float phase(float t){return t-floorf(t);}
}
void Game::drawBay(Shot& out)const{
    const Scene& s=*scene;
    Draws& l=out.moving;Draws& st=out.scenery;
    auto steam=[&](V source,float factor,V air){
        for(int i=0;i<9;i++){
            float u=phase(time*.709f+.113f*i);
            V pos=source+factor*(air*u+Z*(.92*u)+X*.064f*sinf(6*u+time));
            float r=(.046f+.097f*u)*(1-smooth(.59,1,u));
            if(r>.009)l.add(s.smoke,trans(pos)*scale(factor*r));
        }
    };
    auto effects=[&](Body form,V origin,float facing,float length,bool hero){
        V dim=propSize(form)*(length/propSize(form).y);
        V dir=heading(facing),side=across(facing);
        V center=origin+Z*(hero&&form<=Body::Soda?length*.24f:0);
        if(form==Body::Hotpot||form==Body::Bamboo||form==Body::FlaskCar)
            steam(center+Z*(dim.z*1.016f),length*.69,-dir*(hero?.36f:.089f));
        if(form==Body::Loco)
            steam(center+Z*dim.z+dir*dim.y*.239,length*.691,-dir*.897f);
        if(form==Body::Paddle)
            for(int d:{-1,1})steam(center+Z*dim.z+side*dim.x*.151*d-dir*dim.y*.133,length*.314,-dir*.619f);
    };
    if(body>=Body::Alarm)effects(body,p,yaw,size,true);
    if(p.y<89)for(int j:nearby){
        auto& a=town[j];auto& site=s.sites[j];
        if(!a.gone()&&site.trophy()&&site.base.y<88&&len2(p-a.pos)<225)
            effects(goods(site.kind).form,a.pos,a.yaw,site.half.y*2,false);
    }
    if(p.y<54&&size<7)return;
    st.add(s.secondShore);
    auto island=[&](const Draw& d,float maxDist){
        auto& box=s.meshes[d.mesh].bounds;
        V q=pt(d.transform,box.center());
        float r=.54f*len(box.size())*std::max({len(vec(d.transform,X)),len(vec(d.transform,Y)),len(vec(d.transform,Z))});
        if(!seen(camera,q,r,maxDist+r))return;
        st.add(d.mesh,d.transform,d.tint);
    };
    for(auto& d:s.archipelago)island(d,998.f);
    if(p.y>176)for(auto& d:s.spires)island(d,1350.f);
    auto ride=[&](Body f){return s.rideID[int(f)];};
    st.add(s.pierMesh[0]);
    // Keep the welcome boards at both stations when approaching. On the
    // way out the poles and signs may pass directly across the toy's face.
    st.add(s.pierMesh[1],matrix_identity_float4x4,V4{1,1,1,2.f});
    if(!gone(ride(Body::Ferris)))st.add(s.pierMesh[2]);
    if(!gone(ride(Body::Chopper)))st.add(s.pierMesh[3]);
    if(!gone(ride(Body::Cable)))st.add(s.cableLoop);
    if(!gone(ride(Body::Loco)))st.add(s.track);
    if(!gone(ride(Body::Carousel)))st.add(s.turntable);
    for(Body b:{Body::Loco,Body::Paddle}){
        int id=ride(b);auto& a=town[id];
        if(!a.gone()&&len2(camera.eye-a.pos)<332*332)effects(b,a.pos,a.yaw,s.sites[id].half.y*2,false);
    }
    for(int side:{-1,1})for(int k=0;k<11;k++){
        V q=road(passX+side*(33.14f+.53f*k),207+k*12.33f,.166*sinf(1.31*time+k));
        if(seen(camera,q,6,530)){
            l.add(s.runwayLight,trans(q)*scale(1.26),V4{.266f,.803f,1.f,1});
            float a=phase(time*.633f-.095f*k);
            if(a<.46)l.add(s.spark,trans(q+Z*(4.81+a*11.f))*scale(17*(1-a*2)),V4{.166f,.762f,1,1});
        }
    }
    if(p.y<98)return;
    // Runway edge lights ripple toward the floating take-off point.
    for(int side:{-1,1})for(int k=0;k<17;k++){
        V q=road(11+side*46.6f,602+11.67f*k,.189*cosf(time*1.52f+k*.41));
        if(seen(camera,q,6,610)){
            float u=phase(time*.573f-.059f*k);
            l.add(s.runwayLight,trans(q)*scale(1.56),V4{.389f+u*.608f,1,.762f,1});
            if(u<.27)l.add(s.spark,trans(q+Z*(5.73+18*u))*scale(21*(1-3.66*u)),V4{.84f,1,.261f,1});
        }
    }
    if(chapter()==Goal::Plane||chapter()==Goal::Flying){
        for(int j=0;j<4;j++){
            float t=phase(time*.271f+.25*j);
            V q=road(11+61*t,699+41*t,1+15*t);
            l.add(s.pennantLine,trans(q)*rz(-.964f)*scale(1.4f+.7f*sinf(t*pi)));
        }
    }
    if(has(Body::Ferris)&&p.y>319){
        for(int i=0;i<3;i++){
            V anchor=gates[i];
            bool active=i==rings&&has(Body::Seaplane);
            float age=time-flare;
            bool pass=i==rings-1&&age<1.37f;
            if(i>rings||(i<rings&&!pass)||!seen(camera,anchor,76,962))continue;
            V from=i==0?v(13,696,waterZ+3):gates[i-1];
            float yaw=atan2f(anchor.x-from.x,anchor.y-from.y);
            float scale0=active?48.91f:44.1f;
            M ring=pose(anchor,yaw);
            if(pass){
                V4 safe={1,1,1,2.25f};
                if(age<.929f)l.add(s.flareArc,ring*scale(scale0*(1+age*1.79f)),safe);
                for(int k=0;k<29;k++){
                    float a=k*tau/29;
                    V p=v(sinf(a),.347*age,cosf(a))*scale0*(1+age*.88f);
                    l.add(s.spark,ring*trans(p)*ry(a)*scale((1.37f-age)*39.f),safe);
                }
            }else{
                V4 tint=active?V4{1,1,1,2.25f}:V4{.421f,.512f,.728f,2.25f};
                l.add(s.goldRing,ring*ry(-time*.244f)*scale(scale0),tint);
                if(active)for(int k=0;k<6;k++){
                    float a=k*tau/6+time*.821;
                    l.add(s.ringGem,ring*ry(a)*trans(Z*57.4)*rz(a*2)*scale(44),tint);
                }
            }
        }
    }
    // A bank of moving clouds stays above the flight path.
    if(p.y>258){
        Random noise{921};
        for(int k=0;k<79;k++){
            V q=v(noise.rnd(-1080,1080),noise.rnd(132,1780),noise.rnd(111,204));
            float r=noise.rnd(19,118);
            q.x+=cosf(time*.041+k)*36.2;
            if(!seen(camera,q,r,1370))continue;
            if(fabsf(q.x)<520&&q.y<1270&&q.z<159)continue;
            if(len2(q-camera.eye)<r*r*2.31f)continue;
            if(fabsf(dotp(q-camera.eye,camera.up))<.54*r&&len(xy(q-p))<276)continue;
            l.add(s.clouds[k%4],trans(q)*scale(v(r,r*.761,r*.537)));
        }
        if(p.y>376)for(int j=0;j<61;j++){
            float phase0=phase(j*.7811f+time*.0291);
            V pos=v(414*sinf(22*j+1.43),814+344*cosf(1.332*j),9+136*phase0);
            pos+=v(7.7f*sinf(j*9.33f+time*.274),13.f*cosf(time*.069f+4.11*j));
            if(!seen(camera,pos,7,466)||len2(pos-camera.eye)<65*65)continue;
            float scale0=1.81f+1.31f*phase(j*.153f);
            l.add(s.balloonLight,trans(pos)*rz(phase0*5+j)*scale(scale0*sinf(pi*phase0)));
        }
    }
    if(completed()&&time-finishedAt<13){
        for(int i=0;i<18;i++){
            Random rng{uint32_t(1411+i*8591)};
            float t=(time-finishedAt-.487f*i)/2.16f;
            if(t<0||t>1)continue;
            V foot=p+heading(viewYaw)*(size*(.741f+.61f*(i%4)))+Z*size*(.61f+.31f*(i%3))+across(viewYaw)*size*rng.rnd(-2.03f,2.03f);
            int tint=std::array<int,5>{0xff7f51,0xcc3c17,0x67e9a5,0xb63cce,0xffe79d}[i%5];
            for(int k=0;k<66;k++){
                V d=unit(rng.box());
                V q=foot+d*(size*rng.rnd(.293,.841)*(1-expf(-4.82*t)))-Z*size*(.451*t*t);
                float r=(1-t)*size*.167f;
                l.add(s.spark,along(q-d,q+d)*scale(v(r,r,r*1.461f)),w4(color(tint),1));
            }
        }
    }
    if(sky()){
        V d=heading(yaw),a=across(yaw);
        V bounds=propSize(body)*(size/propSize(body).y);
        float pace=clamp(len(velocity)/43.f);
        if(pace>.1f)for(float side:{-1.f,1.f})for(int i=0;i<15;i++){
            float t=phase(i*.071f+time*1.47f);
            float shift=(body==Body::Seaplane?.421f:body==Body::SkyWhale?.361f:.261f);
            V q=p+a*side*shift*bounds.x+Z*(bounds.z*(.49+.086*t))-d*(size*(.059+.871*t));
            q+=a*size*(sinf(13*t+time*4)*.0087f);
            float r=size*(.0041f+t*.014f)*pace*(1-smooth(.47,.997,t));
            if(r>.041)l.add(s.trailPart,along(q-d,q+d)*scale(v(r,r,r*4.93f)));
        }
    }
}
}
