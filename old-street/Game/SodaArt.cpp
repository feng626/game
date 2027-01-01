#include "Play.hpp"

namespace alley {
void Scene::sodaWorks(){
    using namespace fizz;
    auto& a=sodaArt;
    // The repair shop shares an aperture with this room, not a portal.
    auto wall=[&](V low,V high,int id=0){
        walls.push_back({low,high,true,shopID});walls.back().binding=id;
    };
    wall(v(inside,back,0),v(outside,front,lintel),Pocket);
    wall(v(outside-.037f,rear-.18f,0),v(farWall+.16f,rear,3.16));
    wall(v(farWall,rear,0),v(farWall+.17f,fizz::window,3.16));
    wall(v(outside-.037f,fizz::window,0),v(left,.102f,3.16));
    wall(v(right,fizz::window,0),v(6.346f,.102f,3.16));
    wall(v(left,fizz::window,lintel),v(right,.102f,3.16),StreetLintel);
    wall(v(left,fizz::window,0),v(right,.102f,lintel),Exit);
    Mat teak=wood(0xb8692d,.29f),gold=brass(0xffc56b),brown=brass(0x815132),
        blue=paint(0x186264,.358f),green=paint(0x248385,.451f),leaf=paint(0x345332),
        ochre=paint(0xe8a138,.316f),yellow=paint(0xffdd68,.301f),
        cream=Mat(0xffefce,Glaze,.27f,.36f),ruby=paint(0xd74422,.291f);
    auto shutter=[&](float width,bool streetSide){
        return model([&]{
            for(int i=0;i<13;i++){
                float z=.05f+.1f*i;
                block(Z*z,v(width+.002f,.041f,.101f),i%2?green:blue,.0027f);
                for(int sign:{-1,1}){
                    block(v(0,.022f*sign,z-.033f),v(width,.005f,.011f),blue);
                    for(int d:{-1,1})block(v((width*.5f-.047f)*d,.024f*sign,z),
                        v(.034f,.008f,.064f),i%2?blue:green,.002f);
                }
            }
            block(Z*.035f,v(width+.009f,.081f,.067f),teak,.003f);
            for(int side:{-1,1}){
                // Enamel soda-bubble emblem, repeated on the shop side.
                V hub=v(0,.026f*side,.712f);
                rod(hub,hub+Y*(.014f*side),.304f,cream,28,-1,true);
                ring(hub+Y*(.014f*side),Y,.278f,.006f,ruby,28,5);
                V q=hub+Y*(.016f*side);
                rod(q,q+Y*(.008f*side),.205f,ochre,26,-1,true);
                for(int i=0;i<8;i++){
                    V d=rot(Z,Y,i*pi*.25f+.062f);
                    rod(q+d*.018f+Y*(.008f*side),q+d*.179f+Y*(.008f*side),.004f,cream,5);
                }
                if(streetSide)for(int i=0;i<3;i++){
                    V center=q+rot(X,Y,-.66f-.204f*i)*(.386f+.089f*i);
                    ring(center,Y,.048f-.008f*i,.008f,cream,12,4);
                }
                for(float x:{-.157f,.157f})
                    rod(v(x,.026f*side,.187f),v(x,.075f*side,.187f),.016f,gold,8);
                rod(v(-.161f,.075f*side,.187f),v(.161f,.075f*side,.187f),.016f,gold,9,-1,true);
            }
        });
    };
    a.slats=shutter(front-back,false);
    a.shutter=shutter(right-left,true);
    a.belt=model([&]{
        block(v((inside+outside)*.5f,mouthY,-.025f),
            v(outside-inside+.002f,front-back,.05f),teak,.001f);
        for(int j:{-1,1})
            block(v((inside+outside)*.5f+.036f*j,mouthY,.0017f),
                v(.007f,front-back,.0034f),gold);
        // A brass chain rises from the latch at the back of the large crate.
        // The brass arrow pulls the eye from the chime toward the new passage.
        for(int d:{-1,1}){
            float y=mouthY+(front-back+.05f)*.5f*d;
            block(v(inside-.027f,y,.652f),v(.067f,.047f,1.304f),teak,.004f);
            block(v(inside-.061f,y,.68f),v(.012f,.022f,1.233f),gold,.002f);
        }
        V a=v(inside-.051f,front+.042f,1.194f),b=v(inside-.051f,mouthY,1.194f);
        rod(a,b,.011f,brown,8);
        rod(a,a-Z*.826f,.013f,ochre,7);
        block(b,v(.14,.59,.046),teak,.007f);
        for(int i=0;i<3;i++){
            float y=mouthY+(i-1)*.156f;
            rod(v(inside-.117f,y,1.073f),v(inside-.147f,y,1.073f),.055f,blue,16,-1,true);
            ring(v(inside-.15f,y,1.073f),X,.047f,.006f,gold,16,5);
        }
    });
    a.dial=model([&]{
        rod(-X*.013f,X*.013f,.036f,yellow,16,-1,true);
        rod(-X*.017f,X*.017f,.017f,cream,14,-1,true);
    });
    a.crank=model([&]{
        rod(-X*.026f,X*.029f,.109f,brown,20,-1,true);
        ring(O,X,.109f,.014f,gold,22,6);
        for(int i=0;i<5;i++)rod(-X*.031f,-X*.031f+rot(Y,X,i*tau/5)*.101f,.008f,gold,6);
        rod(-X*.045f,X*.037f,.022f,teak,10,-1,true);
    });
    a.meter=model([&]{
        for(int i=0;i<3;i++){
            V at=v(doorX+(i-1)*.182f,fizz::window-.042f,1.414f);
            rod(at,at-Y*.045f,.081f,blue,14,-1,true);
            ring(at-Y*.046f,Y,.071f,.009f,gold,14,6);
        }
        // Thin return strips at both ends keep the brass shooter on its lane.
        for(float x:{outside+.128f,farWall-.128f}){
            block(v(x,(fizz::window+rear)*.5f,.009f),v(.027f,fizz::window-rear,.018f),gold);
        }
        for(float y:{fizz::window-.128f,rear+.128f})
            block(v((farWall+outside)*.5f,y,.009f),v(farWall-outside,.027f,.018f),gold);
    });
    constexpr int glassTint[]={0x72d5b9,0xffae56,0xd68888};
    constexpr int enamel[]={0x2c8479,0xe37827,0xbc3925};
    for(int i=0;i<bottles;i++){
        Mat ink=paint(enamel[i],.25f);
        a.bottle[i]=model([&]{
            Mat pane=Mat(glassTint[i],Glass,1.f,.21f,.04f);
            spin(O,{{0,0},{.082f,0},{.111f,.009f},{footR,.032f},{.118f,.043f},
                   {.116f,.047f},{.115f,.054f},{.116f,.11f},{.115f,.128f},
                   {.109f,.158f},{.106f,.258f},{.113f,.301f},{.112f,.325f},
                   {.107f,.342f},{.099f,.364f},{.086f,.388f},{.066f,.409f},
                   {.052f,.426f},{.045f,.446f},{.04f,.49f},{.039f,.531f},
                   {.045f,.538f},{.045f,.554f},{.034f,.559f},{.028f,.549f},
                   {.028f,.481f},{0,.476f}},pane,32,true);
            ring(Z*.033f,Z,.116f,.004f,pane,32,5);
            // Pressed flutes catch the shutter reflection even when the
            // body is rolling on the ground. Leave the paper band smooth.
            for(int k=0;k<20;k++){
                V d=heading(k*tau/20);
                rod(d*.114f+Z*.053f,d*.115f+Z*.124f,.0035f,pane,5,.0021f);
            }
            ring(Z*.285f,Z,.112f,.003f,cream,24,4);
            ring(Z*.46f,Z,.044f,.005f,ink,18,5);
            cyl(Z*.477f,.028f,.007f,leaf,16);
            // The label follows the body, the lid leaves the neck when it pops.
            spin(O,{{.111f,.145f},{.113f,.15f},{.109f,.25f},{.11f,.263f}},cream,32);
            spin(O,{{.1138f,.151f},{.1135f,.158f}},ink,32);
            spin(O,{{.1101f,.247f},{.1104f,.254f}},ink,32);
            for(int k=0;k<4;k++){
                at(rz(k*pi*.5f),[&]{
                    // Eight citrus wedges echo the shop sign. A matching
                    // count of bubbles on each side marks the three lanes.
                    V c=v(0,-.116f,.202f);
                    rod(c+Y*.017f,c,.044f,ink,20,-1,true);
                    ring(c-Y*.001f,Y,.034f,.002f,cream,20,4);
                    for(int b=0;b<8;b++){
                        V p=c-Y*.0015f;
                        float a=b*tau/8;
                        tri(p+rot(X,-Y,a+.39f)*.0055f,p+rot(X,-Y,a+.07f)*.03f,
                            p+rot(X,-Y,a+.715f)*.03f,b%2?yellow:cream,-Y);
                    }
                    for(int sign:{-1,1})for(int b=0;b<=i;b++)
                        ball(v(.059f*sign,-.094f,.202f+(b-i*.5f)*.018f),.006f,ink,7,4);
                });
            }
        });
        a.stopper[i]=model([&]{
            cyl(Z*.563f,.05f,.024f,ink,20,.003f);
            for(int k=0;k<14;k++)block(heading(k*tau/14)*.049f+Z*.56f,v(.009,.009,.017),ink);
            ring(Z*.575f,Z,.039f,.003f,cream,16,5);
        });
        a.plate[i]=model([&]{
            cyl(Z*.007f,.162f,.014f,ink,20,.003f);
            ring(Z*.013f,Z,.142f,.003f,gold,20,4);
            // Inlaid brass and enamel point from the serving position to
            // the actual pivot. Only the fixed tray carries these marks.
            V toCue=xy(fizz::Sphere{}.p-fizz::spot(i));
            V u=unit(toCue),w=crossp(Z,u);
            auto tip=[&](V p,float k,Mat m){
                V nose=p-u*(.06f*k),tail=p+u*(.012f*k);
                V a=p+u*(.057f*k)+w*(.086f*k),b=a-w*(.172f*k);
                tri(nose,b,tail,m,Z);tri(nose,tail,a,m,Z);
            };
            for(int j=0;j<=i;j++){
                V p=u*(.318f+.166f*j)+Z*.002f;
                tip(p,1.f,gold);tip(p+Z*.001f,.734f,ink);
            }
            int n=std::max(1,int((len(toCue)-.67f-.166f*i)/.114f));
            for(int j=0;j<n;j++){
                V p=u*(.451f+.166f*i+.114f*j);
                cyl(p+Z*.0012f,.013f,.0024f,ink,10);
            }
        });
    }
    a.coil=model([&]{
        ring(O,Z,.174f,.004f,yellow,18,4);
        for(int k=0;k<4;k++)
            rod(heading(k*pi*.5f)*.187f,heading(k*pi*.5f)*.209f,.006f,cream,5);
    });
    a.ball=model([&]{
        ball(O,ballR,Mat(0x64cfcc,Glass,1.f,.21f,.04f),22,12);
        ring(O,Z,ballR,.005f,gold,24,5);
        for(float side:{-1.f,1.f}){
            V top=Z*(ballR*side);
            ring(Z*(.093f*side),Z,.082f,.005f,cream,19,5);
            rod(top*.94f,top*1.027f,.032f,ruby,15,-1,true);
            rod(top*1.03f,top*1.046f,.016f,cream,11,-1,true);
        }
    });
    a.round=model([&]{
        ball(O,1.f,Mat(0xffc041,Glass,1.f,.21f,.04f),16,10);
        ring(O,X,.98f,.063f,cream,16,4);
        ring(O,Z,.99f,.039f,blue,16,4);
    });
    a.shine=model([&]{ball(O,1.f,Mat(0xffed8b,Glaze,.23f,.26f),7,4);});
    a.ring=model([&]{ring(O,Z,1.f,.047f,cream,18,4);});
}
void Game::drawSoda(Shot& out)const{
    auto& a=scene->sodaArt;
    auto& list=out.moving;
    const auto& ball=soda.shot;
    if(ball.launched>=0&&time-ball.launched<2.1f){
        V f=unit(ball.speed);float r=ball.radius;
        if(ball.flying()){
            list.add(a.round,trans(ball.p)*rx((time-ball.launched)*11.f)*scale(r));
            for(int i=0;i<3;i++){
                float off=(i+1)*1.46f;
                V at=ball.p-f*r*off;
                if(at.z<ground(at.y))continue;
                list.add(a.shine,trans(at)*scale(r*(.42f-.097f*i)));
            }
            if(ball.p.z-ground(ball.p.y)<r*3)out.contact(road(ball.p.x,ball.p.y),r*1.14f);
        }else if(time-ball.pop<.236f){
            float t=clamp((time-ball.pop)/.236f);
            M burst=trans(ball.p)*rz(t*.42f);
            if(!relaxed)list.add(a.ring,burst*scale(r*(1.f+3.f*t))*scale(v(1.f,1.f,1-t)));
            for(int i=0;i<6;i++){
                V d=heading(i*2.399f)*(r*t*4.f)+Z*(r*(2.3f+.67f*(i%3))*sinf(t*pi));
                list.add(a.shine,burst*trans(d)*scale(std::max(.0001f,r*.379f*(1-t))));
            }
        }
    }
    if(brokenShop()||len2(p-v(3.77f,-1.81f))>42.f*42.f)return;
    const float open=soda.open(time),exit=soda.street(time);
    V4 normal={1,1,1,1},fade={1,1,1,2.25f};
    bool close=std::abs(p.x-2.685f)<1.61f&&p.y<.14f;
    bool street=std::abs(p.x-fizz::doorX)<1.2f&&std::abs(p.y)<1.62f;
    if(exit<1.f)list.add(a.shutter,trans(v(fizz::doorX,-.087f,exit*1.325f)),street?fade:normal);
    // The player may look back through the street door well past the
    // corner. Keep the interior visible, even when small objects retire.
    bool distant=p.y>5.f||size>4.71f;
    if(distant&&exit<=0.f)return;
    if(open<1.f)list.add(a.slats,trans(v(2.685f,fizz::mouthY,open*1.325f))*rz(pi*.5f),close?fade:normal);
    list.add(a.belt,matrix_identity_float4x4,close?fade:normal);
    list.add(a.crank,trans(v(fizz::inside-.102f,fizz::front+.045f,1.191f))*rx(open*3.71f));
    for(int i=0;i<3&&i<chime::load-trays[0].remaining();i++)
        list.add(a.dial,trans(v(fizz::inside-.162f,fizz::mouthY+(i-1)*.156f,1.073f)));
    if(soda.lifted<0)return;
    // Once either sightline is open this is the same room from both sides.
    // This single batch contains the floor as well as the ceiling. Use
    // the same floor-safe cut as the elevator so chase view cannot punch
    // a camera-shaped hole down to the cobbles beneath the workshop.
    V4 room=normal;
    if(nearSoda())room.w=2.21875f;
    list.add(a.room,matrix_identity_float4x4,room);
    if(distant&&len2(camera.eye-v(fizz::doorX,-.07f,1.02f))>14.f*14.f)return;
    list.add(a.meter,matrix_identity_float4x4,street?fade:normal);
    for(int i=0;i<fizz::bottles;i++){
        auto& pin=soda.pins[i];
        M tray=trans(fizz::spot(i));
        list.add(a.plate[i],tray);
        M m=fizz::tilt(i,pin);
        list.add(a.bottle[i],m,fade);
        if(pin.open<0){
            list.add(a.stopper[i],m,len2(camera.eye-pt(m,Z*.563f))<.0144f?fade:normal);
            if(!relaxed&&nearSoda())list.add(a.coil,tray*trans(Z*.011f)*scale(1.f+.055f*sinf(4.4f*time-i)));
        }else{
            M lamp=trans(v(fizz::doorX+(i-1)*.182f,fizz::window-.098f,1.414f))*rz(pi*.5f)*scale(1.6f);
            list.add(a.dial,lamp);
            float elapsed=time-pin.open;
            if(elapsed<.61f)for(int n=0;n<8;n++){
                float t=(elapsed-.027f*n)*2.38f;
                if(t<0||t>=1)continue;
                V at=pt(m,Z*.558f)+heading(n*2.39f)*(.083f*t)+Z*(.37f*t-.064f*t*t);
                list.add(a.shine,trans(at)*scale(.004f+.009f*sinf(t*pi)));
            }
        }
        if(nearSoda()){
            float tipped=smooth(.36f,1.48f,pin.angle);
            V shadow=mix(fizz::spot(i),xy(pt(m,Z*.159f)),tipped)+Z*(.014f*(1-tipped));
            out.contact(shadow,mix(.184f,.139f,tipped));
        }
    }
    const auto& b=soda.ball;
    float ang=b.angle;
    M turn=basis(rot(X,b.axis,ang),rot(Y,b.axis,ang),rot(Z,b.axis,ang),b.p);
    list.add(a.ball,turn,len2(camera.eye-b.p)<.0324f?fade:normal);
    if(nearSoda())out.contact(xy(b.p),fizz::ballR);
}
}
