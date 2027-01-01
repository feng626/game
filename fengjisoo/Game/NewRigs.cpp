#include "Craft.hpp"
#include "Muzzles.hpp"
#include "CameraLeather.hpp"
namespace alley {
void Models::makeCollectibles(){
    rotor=model([&]{Craft{*this,Body::Carousel,true}.pony();});
    cabin=model([&]{
        shell(v(0,0,-.448),v(.988,.953,.642),.117,.09,lacquer(0xda4736));
        shell(v(0,0,-.327),v(1.031,.992,.094),.142,.033,brass());
        shell(v(0,0,.072),v(.926,.901,.57),.112,.049,window(0x316378));
        for(int d:{-1,1})for(int s:{-1,1})
            rod(v(.407*d,.383*s,-.337),v(.407*d,.383*s,.49),.061,paint(0xffebbc));
        shell(Z*.461,v(1.13,1.09,.182),.136,.058,paint(0xf3dca7));
        rod(Z*.471,Z*.971,.072,steel());
        ball(Z*.96,.116,Mat(0xffbd4c,Glow));
    });
    for(int i=int(Body::Alarm);i<bodyCount;i++)buildCollectible(Body(i));
}
void Models::buildCollectible(Body form){
    if(appliance(form)){buildSet(form);return;}
    if(form==Body::ClipperShip){buildFortune();return;}
    if(windup(form)){buildWindup(form);return;}
    if(orchardForm(form)){buildProduce(form);return;}
    auto& rig=this->rig[int(form)];
    K k=exhibit(form);
    V dim=propSize(form);
    rig.height=dim.z/dim.y;rig.length=dim.y;
    rig.base=model([&]{Craft{*this,form,true}.body();});
    // The static, distant version needs neither drive train nor a second mouth.
    rig.farID=model([&]{at(scale(dim),[&]{Craft{*this,form,false}.body();});});
    int id=int(k);objectID[id]=rig.farID;distantID[id]=rig.farID;
    bool mechanism=form<=Body::Soda;
    bool curved=form>=Body::Pear&&form<=Body::Soda;
    int palette[]={0x398d85,0x773e28,0x235749,0x337d79,0xe8a227,0x753125,0x251c18,0x663529,0xb6271c,0x333839,0x387770,0xe0cbad};
    int stand=mechanism?palette[(int(form)-24)%12]:0x9f2619;
    Mat casing=form==Body::CameraBox?lacquer(0x315754,.55f):lacquer(stand,.48);
    auto modelPart=[&](auto build){
        begin();build();
        return indices.size()==pending.start?-1:finish();
    };
    rig.lid=modelPart([&]{
        if(form==Body::Clipper||form==Body::Glider)return;
        float w=mix(.806f,.57f,smooth(.84,1.378,dim.x/dim.y));
        if(flightForm(form))w*=.68f;
        Mat rim=form==Body::CameraBox?steel(0xbc915d,.52f):steel(0xe2bb7e,.46);
        if(!mechanism){
            if(auto f=muzzle(form);f.valid()){buildJaw(*this,f);return;}
            if(motor(form)){
                // A sprung bumper joins the lower teeth directly to the chassis.
                shell(v(0,.321,.114),v(.476,.279,.193),.051,.024,casing);
                shell(v(0,.445,.129),v(.681,.174,.111),.063,.016,rim);
                shell(v(0,.46,.146),v(.619,.144,.114),.043,.011,tire(0x542522));
                shell(v(0,.511,.068),v(.853,.208,.089),.093,.024,casing);
                jaw(v(0,.59,.099),.797,.081,7,false,.041);
                return;
            }
            shell(v(0,.305,.057),v(w,.409,.117),.096,.021,casing);
            shell(v(0,.361,.117),v(w*.932,.345,.048),.062,.014,tire(0x402023));
            jaw(v(0,.501,.132),.933*w,.115,w<.51?5:7,false,.071);
            for(int side:{-1,1})rod(v(w*.38*side,.123,.071),v(w*.38*side,.139,.287),.057,casing);
            return;
        }
        float radius=curved?.283f:.117f;
        if(form==Body::CameraBox)folding::pan(*this,w,casing,rim);
        else{
            shell(v(0,.022,.106),v(w+.027,.852,.099),radius,.02,casing);
            shell(v(0,.036,.148),v(w+.052,.866,.043),radius,.014,rim);
        }
        shell(v(0,.123,.177),v(w,.721,.056),radius,.01,tire(0x491e1c));
        ball(v(0,.246,.198),v(.182*w,.127,.024),lacquer(0xac3b37,.42),12,6);
        jaw(v(0,.431,.19),.871*w,.086,w<.526?5:7,false,curved?.091:.041);
        if(form==Body::CameraBox){
            // Work in body lengths. The lower plate stays with the wheels
            // while the camera and the upper teeth rock about the cross pin.
            at(scale(v(dim.y/dim.x,1,1/.69f)),[&]{
                const Mat shaft=steel(0x958574,.54f),bronze=steel(0xb78146,.51f),
                          iron=steel(0x394c49,.58f),pad=tire(0x382927);
                float halfTrack=std::min(dim.x*.437f/dim.y,.494f);
                for(float y:{-.287f,.287f}){
                    rod(v(-halfTrack,y,.103f),v(halfTrack,y,.103f),.022f,shaft,10);
                    for(float s:{-1.f,1.f}){
                        // Short sleeves clear the swept inner sidewall at full lock.
                        V seat=v(.372f*s,y,.103f);
                        block(seat,v(.061f,.087f,.065f),iron,.008f);
                        rod(seat,v(.418f*s,y,.103f),.036f,bronze,10);
                        rod(v(.418f*s,y,.103f),v(.425f*s,y,.103f),.036f,bronze,10,.021f);
                    }
                }
                V pin=v(0,-.259f,.235f);
                rod(pin-X*.4f,pin+X*.4f,.044f,iron,12);
                block(v(0,-.228f,.15f),v(.539f,.098f,.103f),pad,.013f);
                for(float s:{-1.f,1.f}){
                    V toe=v(.358f*s,-.287f,.103f),eye=pin+X*(.339f*s);
                    rod(toe,eye,.031f,iron,9,.025f);
                    // Two bronze ferrules leave the dark damper visible.
                    for(float u:{.195f,.422f}){
                        V a=mix(toe,eye,u),b=mix(toe,eye,u+.108f);
                        float h=.5f*len(b-a);
                        at(along(a,b),[&]{
                            spin(O,{{.024f,-h},{.042f,-h},{.042f,h},{.024f,h}},bronze,9);
                        });
                    }
                    rod(pin+X*(.386f*s),pin+X*(.408f*s),.048f,bronze,12,-1,true);
                    rod(pin+X*(.406f*s),pin+X*(.416f*s),.024f,shaft,10,-1,true);
                }
            });
            return;
        }
        for(int s:{-1,1}){
            rod(v(w*.423*s,-.211,.153),v(w*.423*s,-.273,.403),.044,rim);
            rod(v(w*.423*s,-.273,.372),v(w*.5*s,-.273,.372),.07,rim,14);
            rod(v(w*.5*s,-.273,.372),v(w*.52*s,-.273,.372),.039,steel(),14);
        }
        shell(v(0,-.2,.261),v(w*.92,.399,.285),.061,.029,casing);
    });
    rig.chin=modelPart([&]{
        if(form==Body::Clipper)return;
        if(form==Body::Glider){
            tri(v(0,.508,.576),v(.224,-.436,.292),v(-.224,-.436,.292),Mat(0xb77b49,Straw,.29));
            for(int d:{-1,1})tri(v(0,.508,.576),v(.224*d,-.436,.292),v(0,-.334,.161),Mat(0xffecc1,Straw,.29));
            return;
        }
        if(!mechanism)return;
        float w=mix(.789f,.541f,smooth(.84,1.378,dim.x/dim.y));
        bool ring=form==Body::Alarm||form==Body::Sewing||form==Body::Torch||form==Body::Robot;
        shell(v(0,-.014,.068),v(w+.044,.832,.174),curved?.262f:.116f,.038,casing,form==Body::CameraBox?2:5);
        if(ring)for(int d:{-1,1})block(v(w*.239*d,-.101,.146),v(.111,.422,.23),casing,.034);
        if(form!=Body::CameraBox)for(int d:{-1,1}){
            rod(v(w*.471*d,.213,.116),v(w*.523*d,.213,.116),.047,brass(),12);
            rod(v(w*.471*d,-.108,.116),v(w*.523*d,-.108,.116),.026,brass(),12);
        }
        jaw(v(0,.38,-.018),w*.868,.065,6,true,.052);
        if(form==Body::CameraBox){
            // All these fittings ride on the upper jaw. Match the coordinates of
            // the bellows without touching the street camera's fracture mesh.
            at(scale(v(1,1,dim.z/(dim.y*.64f))),[&]{
                const Mat hide=tire(0x66362a),cap=steel(0x3e4846,.57f),
                          brassTrim=steel(0xbb8c51,.54f),felt=tire(0x2d2724),
                          grip=wood(0x87472b,.36f),edge=steel(0x937141,.62f);
                folding::casework(*this,dim);
                // Leather dark slide, recessed ground glass and its brass lip.
                folding::rebate(*this,hide,felt);
                // UV origin is at top left when looking toward +Y.
                for(int j=0;j<=4;j++)for(int i=0;i<=6;i++){
                    float u=i/6.f,t=j/4.f,x=2*u-1,z=2*t-1;
                    float falloff=.29f*x*x+.23f*z*z;
                    int tone=blend(0xa09b78,0x679895,t);
                    Mat frost(blend(tone,0x274442,falloff),Glaze,1,.78f,.025f);
                    auto k=vertex(v(.229f*x,-.493f,.446f+.165f*z),-Y,uv(u,1-t),frost);
                    if(i&&j)quadI(k-8,k-7,k,k-1);
                }
                auto disc=[&](V p,float r,int n,Mat mat,V normal=Z){
                    auto point=[&](V q){return vertex(q,normal,flat(q,normal),mat);};
                    auto c=point(p);
                    for(int k=0;k<n;k++){
                        float a=normal.z*k*tau/n;
                        point(p+v(cosf(a),sinf(a))*r);
                    }
                    for(int k=0;k<n;k++)triI(c,c+1+k,c+1+(k+1)%n);
                };
                for(float s:{-1.f,1.f}){
                    block(v(.239f*s,-.492f,.446f),v(.021f,.018f,.375f),brassTrim);
                    block(v(0,-.491f,.446f+.175f*s),v(.469f,.016f,.021f),edge);
                    // Short focus marks at the corners leave the film area clear.
                    for(float t:{-1.f,1.f}){
                        Mat mark(0xd0c99e,Glaze,1,.73f);
                        V p=v(.199f*s,-.495f,.446f+.129f*t);
                        quad(p,p-X*(.044f*s),p-X*(.044f*s)-Z*(.007f*t),p-Z*(.007f*t),mark,-Y);
                        quad(p-Z*(.007f*t),p-X*(.005f*s)-Z*(.007f*t),
                             p-X*(.005f*s)-Z*(.05f*t),p-Z*(.05f*t),mark,-Y);
                    }
                    // Walnut slides with brass end stops and a ruby film peep.
                    block(v(.309f*s,-.487f,.446f),v(.076f,.021f,.385f),grip,.006f);
                    for(float h:{.294f,.598f})
                        block(v(.309f*s,-.495f,h),v(.086f,.016f,.034f),brassTrim);
                    at(trans(v(.309f*s,-.496f,.446f))*scale(v(dim.z/dim.x,dim.z/dim.y,1))*rx(pi*.5f),[&]{
                        spin(O,{{.044f,0},{.044f,.004f},{.03f,.009f}},edge,10);
                        disc(Z*.009f,.03f,10,Mat(s<0?0x872427:0x483a32,Glaze,1,.39f));
                    });
                    // Darken the chrome foot and turn a broad, satin winding knob.
                    block(v(.3f*s,-.139f,.775f),v(.235f,.381f,.064f),cap,.013f);
                    V hub=v(.299f*s,-.123f,.866f);
                    spin(hub,{{.094f,-.061f},{.094f,-.048f},{.087f,-.041f}},edge,14);
                    spin(hub,{{.087f,-.041f},{.085f,.002f}},cap,14,false);
                    spin(hub,{{.085f,.002f},{.066f,.013f}},brassTrim,14);
                    disc(hub+Z*.013f,.066f,14,brassTrim);
                    if(s>0){
                        V tip=v(.15f,-.352f,.883f);
                        beam(hub+Z*.02f,tip,.05f,.03f,brassTrim,.005f);
                        rod(tip-Z*.012f,tip+Z*.028f,.033f,grip,10);
                        disc(tip-Z*.012f,.033f,10,grip,-Z);
                        disc(tip+Z*.028f,.033f,10,grip);
                    }
                }
                block(v(0,-.259f,.821f),v(.167f,.036f,.145f),brassTrim,.008f);
                block(v(0,-.276f,.821f),v(.135f,.026f,.107f),Mat(0x24484d,Glass,1,.326f,.38f),.008f);
            });
        }
    });
    rig.extra=modelPart([&]{Craft{*this,form,true}.movement();});
    rig.pivot=v(0,-.259,.235);
}
void Models::drawCollectible(Draws& list,Body b,M root,float bite,float turn,float spin,float clock,bool alive)const{
    if(appliance(b)){drawSet(list,b,root,bite,turn,spin,clock,alive);return;}
    if(b==Body::ClipperShip){drawFortune(list,root,bite,turn,clock,alive);return;}
    if(orchardForm(b)){drawProduce(list,b,root,bite,turn,spin,clock,alive);return;}
    if(windup(b)){drawWindup(list,b,root,bite,turn,spin,clock,alive);return;}
    auto& r=rig[int(b)];
    V dim=propSize(b);
    M unit=root*scale(dim);
    M g=unit;
    if(b==Body::Clipper){
        M r0=unit*trans(v(0,.121,.501))*rz(.09f-.43f*bite)*trans(v(0,-.121,-.501));
        M r1=unit*trans(v(0,.121,.501))*rz(-.09f+.43f*bite)*trans(v(0,-.121,-.501));
        M bias=alive?trans(Z*(.008-.382f*dim.z)):matrix_identity_float4x4;
        list.add(r.base,bias*r0);list.add(r.extra,bias*r1);return;
    }
    if(b==Body::Glider){
        M root2=alive?root*trans(Z*dim.y*(.141f+.061f*sinf(clock*2.344f))):root;
        list.add(r.base,root2*scale(dim));
        list.add(r.chin,root2*scale(dim)*trans(v(0,-.326,.21))*rx(-bite*.33f)*trans(v(0,.326,-.21)));
        return;
    }
    if(alive&&b>Body::Soda){
        M torso=root*trans(Z*(motor(b)?.004f:.007f)*dim.y)*rx(.101f*bite);
        g=torso*scale(dim);
        if(auto f=muzzle(b);f.valid()){
            V pivot=(f.center-Y*f.radius.y)*dim;
            float gape=.021f+.014f*sinf(clock*3.7f)+f.angle*bite;
            list.add(r.lid,torso*trans(pivot)*rx(-gape)*trans(-pivot)*scale(dim));
        }else{
            M open;
            if(motor(b))open=root*trans(Y*.417f*dim.y)*rx(-.055f*bite)*trans(-Y*.417f*dim.y);
            else open=root*trans(Z*dim.y*.027f)*trans(v(0,dim.y*.108f,.118f*dim.z))*rx(-.091f*bite-.019f)*trans(v(0,-dim.y*.108f,-.118f*dim.z));
            list.add(r.lid,open*scale(v(dim.x,dim.y,dim.y*.63f)));
        }
    }
    if(alive&&b<=Body::Soda){
        bool wings=flightForm(b);
        M base=root*scale(v(dim.x,dim.y,dim.y*.69f));
        list.add(r.lid,base);
        V pivot=dim.y*r.pivot;
        float gape=.027+.421f*bite+.018f*sinf(clock*3.68f);
        M lift=root*trans(pivot)*rx(gape)*trans(-pivot)*trans(Z*dim.y*.23);
        list.add(r.chin,lift*scale(v(dim.x,dim.y,dim.y*.64)));
        g=lift*scale(dim);
        if(!wings&&(!motor(b)||b==Body::Loco)){
            float reach=std::min(dim.x*.437f,dim.y*.494f);
            int n=dim.y>10?3:2;
            // Wheel shaft wraps at 1,000 turns. Round the camera's
            // (.025 / .361) / .103 gearing to 672 whole turns per wrap.
            float roll=b==Body::CameraBox?spin*.672f:spin;
            for(int d:{-1,1})for(int j=0;j<n;j++){
                V q=v(reach*d,dim.y*.574f*(float(j)/(n-1)-.5f),dim.y*.103);
                list.add(wheel,root*trans(q)*rz(j==n-1?turn:0)*rx(-roll)*ry(d*pi*.5f)*scale(dim.y*.103/wheelR));
            }
        }
    }
    list.add(r.base,g);
    if(r.extra>=0){
        M extra=g;
        switch(b){
            case Body::Alarm:extra=g*trans(Z*.883f)*ry(sinf(clock*21.f)*.61f);break;
            case Body::Sewing:extra=g*trans(v(.406,0,.66))*rx(-clock*4.f);break;
            case Body::Candy:extra=g*trans(v(0,.089,.673))*scale(v(1,1,dim.x/dim.z))*ry(clock*2.21f);break;
            case Body::Sweeper:
                for(int s:{-1,1})list.add(r.extra,g*trans(v(.319f*s,.367,.077))*scale(v(1,dim.x/dim.y,1))*rz(s*clock*7.8f));
                return;
            case Body::MixerCar:extra=g*trans(v(0,-.138,.574))*rx(-.219f)*scale(v(1,1,dim.x/dim.z))*ry(clock*2.62f);break;
            case Body::Ferris:{
                float angle=clock*.204f;
                M m=g*trans(Z*.536f);
                extra=m*scale(v(.4,.407,.347))*rx(angle);
                for(int j=0;j<14;j++){
                    float t=j*tau/14.f-angle;
                    V q=v(0,sinf(t)*.407,cosf(t)*.347);
                    list.add(cabin,m*trans(q)*scale(v(.16,.078,.061))*trans(-Z),
                        j%3==0?V4{1,.84,.71,1}:j%3==1?V4{.66f,1.4f,1.7f,1}:V4{1,1,1,1});
                }
                break;
            }
            case Body::Carousel:{
                extra=g*rz(clock*.656f);
                for(int j=0;j<8;j++){
                    float z=.354f+.063f*sinf(clock*2.68f+j*pi);
                    list.add(rotor,extra*rz(tau*j/8)*trans(v(0,.335,z))*scale(v(.177,.185,.27)),
                        j%3==0?V4{.9f,.76f,.52f,1}:j%3==1?V4{.87f,1,1.28f,1}:V4{1,1,1,1});
                }
                break;
            }
            case Body::Paddle:
                for(int s:{-1,1})list.add(r.extra,g*trans(v(.431*s,-.08,.32))*scale(v(1,dim.z/dim.y,1))*rx(-clock*2.37f));
                return;
            case Body::Seaplane:
                for(int s:{-1,1})list.add(r.extra,g*trans(v(.241*s,.194,.531))*scale(v(1,1,dim.x/dim.z))*ry(clock*29.32f));
                return;
            case Body::Chopper:extra=g*trans(Z*.924f)*scale(v(1,dim.x/dim.y,1))*rz(clock*19.715f);break;
            case Body::Satellite:extra=g*trans(Z*.651f)*rx(-.661f-.312f*sinf(clock));break;
            case Body::Observatory:extra=g*trans(Z*.561f)*rz(clock*.357f);break;
            case Body::Kite:case Body::Pelican:case Body::SkyWhale:{
                float flap=sinf(clock*(b==Body::SkyWhale?1.73f:3.56f));
                for(int side:{-1,1})
                    list.add(r.extra,g*trans(v(.104*side,.013,.456))*ry(-side*flap*.36f)*scale(v(side,1,1)));
                return;
            }
            default:extra=g*rz(clock*1.24f);break;
        }
        list.add(r.extra,extra);
    }
    if(motor(b)){
        int axles=b==Body::Firetruck||b==Body::Loco||b==Body::MixerCar?3:2;
        for(int d:{-1,1})for(int k=0;k<axles;k++){
            bool front=k==axles-1;
            if(front&&(b==Body::Roller||(b==Body::Rickshaw&&d<0)))continue;
            float x=front&&b==Body::Rickshaw?0:.429f*d;
            float rad=dim.y*(b==Body::Loco?.073f:b==Body::Tractor&&!front?.151f:.094f);
            V p=v(dim.x*x,dim.y*(front?.306f:-.298f+k*.184f),rad);
            auto wmat=root;
            if(alive)wmat=root;
            list.add(wheel,wmat*trans(p)*rz(front?turn:0)*rx(-spin)*ry(d*pi*.5f)*scale(rad/wheelR));
        }
    }
}
}
