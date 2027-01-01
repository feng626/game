#include "Play.hpp"
#include "ShopLamp.hpp"

namespace alley {
void Models::buildKeepsakes(){
    const Mat oak=wood(0xa35933,.741f),bronz=brass(0xcf9c56),edge=steel(0x79766a);
    const Mat rail=paint(0x33614d,.814f),red=paint(0xa13b29,.713f),bulb(0xffd875,Lamp);
    workshopRail=model([&]{
        // A child's toy railway on the sill under the big back window.
        block(v(0,-3.318,1.474),v(4.421,.657,.093),oak,.032);
        block(v(0,-3.61,1.49),v(4.526,.14,.147),rail,.016);
        for(float y:{-3.25f,-3.449f})rod(v(-2.13,y,1.58),v(2.13,y,1.58),.028,bronz,9);
        for(int j=-8;j<=8;j++){
            block(v(j*.246,-3.348,1.534),v(.149,.426,.049),oak.tint(j%2?.873f:1.048f),.006);
            rod(v(j*.246,-3.66,1.498),v(j*.246,-3.699,1.498),.026,bronz,7,-1,true);
        }
        for(int d:{-1,1}){
            V a=v(d*2.134,-3.34,1.679);
            block(a,v(.142,.456,.263),red,.016);
            rod(a+X*(.089f*d),a+X*(.089f*d)+Z*.416f,.026f,edge,9);
            ball(a+X*(.089f*d)+Z*.416f,.077,bulb,10,6);
            for(float x:{.839f,1.871f}){
                V p=v(d*x,-3.04,1.069);
                rod(p,p+v(0,-.458,.367),.049f,bronz,8);
            }
        }
    });
    workshopFrame=model([&]{
        block(v(0,-3.163,2.806),v(2.163,.163,1.283),rail,.048);
        block(v(0,-3.254,2.831),v(2.053,.042,.808),bronz,.016);
        for(int d:{-1,1}){
            rod(v(.987*d,-3.273,2.419),v(.987*d,-3.273,3.246),.031,oak,10);
            for(int j=0;j<3;j++)ball(v(1.029*d,-3.277,2.487+.335*j),.031,bulb,9,4);
        }
        for(int i:{-1,1}){
            block(v(0,-3.26,2.836+i*.437),v(2.093,.103,.061),oak,.019);
            for(int j=-5;j<=5;j++)rod(v(.175*j,-3.247,2.837+i*.531),v(.175*j,-3.271,2.837+i*.531),
                                    .031,bronz,7,-1,true);
        }
        // Roof saddle for the hand-cranked projector, supported at the ridge.
        for(int d:{-1,1})block(v(.26*d,.109,5.427),v(.102,.94,.211),oak,.01);
        block(v(0,.096,5.565),v(.73,1.117,.103),bronz,.021);
    });
    workshopMovie=model([&]{
        // Local coordinates share the upstairs reel. It is still watchable
        // from the chase camera long after that room has become a vehicle.
        V a=v(cinema::canvasL,0,cinema::deck),b=v(cinema::canvasR,0,cinema::deck);
        quad(a,b,b+Z*cinema::canvasH,a+Z*cinema::canvasH,Mat(0xffedca,ScreenPrint),-Y);
    });
}
void Game::carryKeepsakes(Shot& shot,M home,float jaw)const{
    auto& m=*scene;auto& l=shot.moving;
    // Pivot at the upper cord ends so the two festival lights hang
    // from the timber brackets even when the house itself is unfolding.
    float rush=smooth(.06f,1.09f,len(xy(velocity))/std::max(1.f,size*.87f));
    float elapsed=time-morphed;
    float unfold=morphed<0.f||body!=Body::Workshop?0.f:
                 smooth(.117f,.38f,elapsed)*(1.f-smooth(.52f,1.16f,elapsed));
    float swing=relaxed?0.f:1.f;
    float dusk=clamp(docks.dusk);
    for(int side:{-1,1}){
        float roll=.027f*rush*sinf(wheelSpin*.375f+.61f*side);
        float across=clamp(-.46f*steer-side*(.14f*jaw+.13f*unfold)+roll,-.375f,.375f);
        float aft=-.263f*rush-.087f*jaw-.149f*unfold;
        M hook=home*trans(shopLamp::hook(side))*rx(aft*swing)*ry(across*swing);
        M lamp=hook*scale(.914f+.012f*side)*trans(-Z*.791f);
        l.add(m.nightLamp,lamp,{.709f+.272f*dusk,.833f+.132f*dusk,.84f+.13f*dusk,1.f});
    }
    // Everything is attached in the local frame of the house. None of the
    // miniature objects is inserted into the bite list or counted twice.
    if(movie.all()){
        l.add(m.workshopFrame,home);
        M picture=home*trans(v(0,-3.288,2.833))*scale(.551f)*trans(v(.5315f,0,-cinema::deck-cinema::canvasH*.5f));
        l.add(m.workshopMovie,picture);
        M booth=home*trans(v(0,.115,5.623))*scale(2.473f);
        l.add(m.gallery.projectorKit,booth);
        for(int d:{-1,1}){
            auto drum=booth*trans(v(-.136f,d*.152f,.232f))*rx(time*(projecting()?18.72f:3.4f));
            l.add(m.gallery.disc,drum);
        }
    }
    hangCarp(l,home*trans(v(-2.55f,-2.767f,3.98f)),1.762f,1.859f,jaw);
    if(inset.departed>=0){
        // Patch the delivery door over the port-side lightning sign. The same
        // missing pieces let the original red paint show through.
        M panel=home*trans(v(-2.895f,1.023f,2.133f))*rz(pi*.5f)*scale(v(1.334f,1.24f,1.584f))*trans(-X*wicket::center);
        for(int i=0;i<wicket::total;i++)if(!inset.missing(i))l.add(m.slat[i],panel);
    }
    bool lion=has(Body::LionTrain),mouse=has(Body::WindMouse),bus=route07.count()>=3;
    if(!lion&&!mouse&&!bus)return;
    l.add(m.workshopRail,home);
    // A reversing shuttle. The speed follows the axles and then eases down
    // near the bump stops. During a bite its spring-loaded head nods too.
    float phase=wheelSpin*.0431f+time*.639f;
    float x=sinf(phase),speed=cosf(phase);
    float spin=x*13.14f;
    float facing=atanf(speed*7.21f)+.211f*sinf(phase*2.0f);
    float wobble=.021f*sinf(phase*9.54f);
    if(lion||mouse){
        Body model=lion?Body::LionTrain:Body::WindMouse;
        float k=(lion?.998f:.824f)/propSize(model).y;
        float dx=bus?-.885f+.514f*x:1.39f*x;
        M base=home*trans(v(dx,-3.361f,1.613f+fabsf(wobble)))*rz(facing)*ry(wobble)*scale(k);
        m.drawWindup(l,model,base,.069f+jaw*.56f,0,spin,time,true);
    }
    if(bus){
        float dx=lion||mouse?.894f+.582f*x:1.47f*x;
        M car=home*trans(v(dx,-3.361f,1.61f))*rz(facing)*scale(2.183f);
        m.drawBus(l,car,0,spin,jaw*.661f,true);
    }
}
}
