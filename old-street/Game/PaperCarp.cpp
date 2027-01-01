#include "Play.hpp"

namespace alley {
namespace {
// Cross section of the paper tube. The folds are left visible so that the
// ink changes value at every crease as the fish turns in the wind.
constexpr float profile[]={.091f,.112f,.125f,.136f,.144f,.143f,.134f,.116f,.093f,.071f,.052f,.049f};
constexpr float interval=.061f,neck=interval*(std::size(profile)-1);
V skinAt(int k,float angle){
    float wave=profile[k];
    return v(.76f*wave*cosf(angle),-k*interval,wave*sinf(angle)+.024f*sinf(k*pi/11.f));
}
}
void Scene::buildPaperCarp(){
    auto& a=marqueeArt;
    const Mat red(0xe24926,Straw,.233f,.842f),scarlet(0xa2261d,Straw,.214f,.834f);
    const Mat cream(0xffe3a2,Straw,.314f,.811f),saffron(0xff963b,Straw,.291f,.816f);
    const Mat black=paint(0x191e1d,.281f),pine=paint(0x165352,.53f),gold=brass(0xe1ac5b);
    a.staff=model([&]{
        rod(O,Z,.021f,wood(0x9f532f),8,-1,true);
        for(float z:{.021f,.094f,.886f,.975f})
            rod(Z*z,Z*(z+.029f),.03f,gold,9,-1,true);
        ball(Z*1.036f,.051f,red,11,6);
        ball(Z*1.087f,.024f,gold,9,5);
    });
    a.carp=model([&]{
        // A three-way silk bridle makes a pivot at the tip of the pole.
        for(int k=0;k<3;k++)rod(Y*.152f,skinAt(0,tau*k/3.f),.0044f,cream,5);
        at(scale(v(.76f,1,1)),[&]{
            ring(O,Y,.091f,.011f,gold,18,5);
            ring(-Y*.018f,Y,.098f,.009f,cream,18,5);
        });
        for(int k=0;k<11;k++){
            for(int i=0;i<14;i++){
                float ang=i*tau/14.f;
                V l=skinAt(k,ang),r=skinAt(k,ang+tau/14.f);
                V u=skinAt(k+1,ang),w=skinAt(k+1,ang+tau/14.f);
                Mat base=(i>=8&&i<13)?cream:(i<2||i>=5)?red:scarlet;
                if(k==3||k==9)base=i!=10?saffron:cream;
                if(k==10)base=pine;
                float shade=.967f+.043f*(i%2);
                quad(l,r,w,u,base.tint(shade));
                if(k<3)quad(l,u,w,r,scarlet.tint(.69f));
            }
        }
        for(int sign:{-1,1}){
            V side=X*float(sign),eye=v(sign*.089f,-.114f,.041f);
            ball(eye,v(.017f,.058f,.056f),cream,13,7);
            ring(eye+side*.008f,side,.054f,.006f,black,14,5);
            V iris=eye+side*.016f+Y*.009f;
            ball(iris,v(.011f,.034f,.034f),black,12,7);
            ball(iris+side*.009f+Z*.014f+Y*.011f,.012f,Mat(0xffedbf,Lamp),8,4);
            V barb=skinAt(0,sign>0?-.46f:pi+.46f);
            V hook=barb+side*.051f-Y*.057f-Z*.044f;
            rod(barb,hook,.006f,gold,6);
            rod(hook,hook+side*.026f-Y*.1f+Z*.017f,.005f,gold,6);
        }
        V crest=v(0,-.413f,.23f);
        for(int k=3;k<9;k++){
            V l=skinAt(k,pi*.5f),r=skinAt(k+1,pi*.5f);
            tri(crest,r,l,k%2?saffron:scarlet);tri(crest,l,r,k%2?saffron:scarlet);
        }
        for(int k=1;k<=5;k++){
            V root=skinAt(k+3,pi*.5f);
            rod(root,crest,.0034f,cream,5);
        }
    });
    a.fin=model([&]{
        for(int i=0;i<8;i++){
            auto end=[&](int j){
                float t=j/8.f;
                return v(.081f+.069f*sinf(t*pi),-.187f+.117f*t,-.088f+.128f*t);
            };
            V b=end(i),c=end(i+1);
            Mat m=i%2?saffron:cream;
            tri(O,b,c,m);tri(O,c,b,m);
            rod(O,b,.0026f,red,5);
        }
    });
    a.tail=model([&]{
        for(int j:{-1,1}){
            auto rim=[&](float t){
                return v(.028f*sinf(t*pi*2.f)*j,-.129f-.134f*t,j*(.004f+.197f*t-.053f*sinf(t*pi)));
            };
            V root=v(0,.023f,j*.014f);
            for(int i=0;i<9;i++){
                V b=rim(i/9.f),c=rim((i+1)/9.f);
                Mat col=i==8?cream:i%3==1?saffron:red;
                tri(root,b,c,col);tri(root,c,b,col);
                rod(b,c,.0063f,cream,5);
                if(i%2==0)rod(root,b,.0031f,cream,5);
            }
            V curl=v(.042f*j,-.083f,.111f*j);
            tri(root,rim(1),curl,scarlet);tri(root,curl,rim(1),scarlet);
            rod(curl,rim(1),.0047f,gold,5);
        }
    });
    auto jewel=[&](bool lit){
        return model([&]{
            ring(O,X,.029f,.0049f,lit?gold:cream,12,5);
            ball(O,v(.01f,.027f,.026f),lit?Mat(0xffbf47,Glow):pine,11,5);
            if(lit)ball(v(.008f,.006f,.009f),.007f,Mat(0xffedab,Lamp),7,4);
        });
    };
    a.scaleOff=jewel(false);a.scaleGlow=jewel(true);
}

void Game::hangCarp(Draws& live,M mount,float length,float span,float bite)const{
    if(chute.bounce<0)return;
    float t=time-chute.bounce;
    if(t<.097f)return;
    const auto& a=scene->marqueeArt;
    float show=smooth(.097f,.502f,t);
    float wind=clamp(len(xy(velocity))/std::max(.71f,size*2.43f));
    float beat=4.94f*time+wheelSpin*.073f;
    float lean=.251f+.082f*steer+.061f*bite;
    V tip=unit(v(-lean,-.157f-.144f*wind,1.f))*length;
    M staff=mount*scale(show)*along(O,tip)*scale(v(span,span,length))*trans(-Z*.5f);
    live.add(a.staff,staff);
    float wave=relaxed?.323f:1.f;
    float flap=wave*(.238f+.578f*wind);
    float spin=-.582f-.527f*steer+flap*.47f*sinf(beat);
    float droop=.652f*(1.f-wind)-.079f+.13f*flap*cosf(beat)+.141f*bite;
    if(projecting())droop-=.235f*sinf(pi*reelLeft());
    float bank=.169f*sinf(beat*.433f)*wave-.396f*steer;
    M fish=mount*scale(show)*trans(tip)*rz(spin)*rx(droop)*ry(bank)*scale(span)*trans(-Y*.152f);
    live.add(a.carp,fish);
    float flick=flap*sinf(beat*1.638f-.92f);
    live.add(a.tail,fish*trans(-Y*neck)*rz(.647f*flick)*rx(.148f*sinf(beat-.48f)));
    for(int d:{-1,1}){
        M fin=fish*trans(v(.084f*d,-.214f,-.011f))*rx(.182f*flick)*ry(d*(.38f+.411f*flick));
        live.add(a.fin,fin*scale(v(float(d),1.f,1.f)));
    }
    if(chute.fruit<0||chute.fruit+5>int(food.size()))return;
    for(int i=0;i<5;i++){
        float age=food[chute.fruit+i].eaten;
        float pulse=age<0||age>.336f||relaxed?1.f:1.f+.431f*sinf(pi*age/.336f);
        for(int side:{-1,1}){
            V center=skinAt(4+i,side==1?0.f:pi)+X*(.002f*side);
            float tilt=atanf((profile[i+3]-profile[i+5])*.38f/interval);
            M pin=fish*trans(center)*rz(pi*(side<0)-tilt*side)*scale(pulse);
            live.add(age>=0?a.scaleGlow:a.scaleOff,pin);
        }
    }
}

// Grapple only loose, edible produce in the moving beam. A turn away from
// the fruit releases it into its normal ballistic flight with the speed it
// has already acquired. No extra simulated objects or scores are needed.
bool Game::pullFruit(Food& f,float dt){
    if(f.kind!=BigOrange&&f.kind!=Tangerine&&f.kind!=CartOrange&&f.kind!=FallenMelon)return false;
    if(!canEat(f)||!inLight(f.p)||streetTime<0)return false;
    if((f.p.y<=0)!=(p.y<=0)&&!brokenShop())return false;
    V target=mouth()-Z*(foodR[f.kind]*f.size*.81f);
    V delta=target-f.p;
    float gap=len(delta);
    float contact=size*.181f+foodR[f.kind]*f.size*.81f;
    if(gap<contact){
        if(biting<0||biting>.228f){biting=.042f;bites++;}
        swallow(f);
        return true;
    }
    float near=smooth(contact,2.93f*size,gap);
    float speed=std::min(21.6f,std::max(2.41f,size*4.107f));
    V aim=unit(delta+Z*(near*size*.449f))*speed;
    V swirl=across(yaw)*(.187f*near*speed*sinf(f.angle*13.6f+time*4.21f));
    f.velocity=mix(f.velocity,aim+swirl,1.f-expf(-dt*(13.9f+11.f*(1-near))));
    f.thrown=f.rolling=true;
    f.p+=f.velocity*dt;
    f.p.z=std::max(f.p.z,ground(f.p.y)+.002f);
    f.roll=wrap(f.roll+dt*(8.61f+near*7.18f));
    return true;
}
}
