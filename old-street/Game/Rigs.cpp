#include "BitePose.hpp"
namespace alley {
#include "BiteArt.inc"
namespace {
constexpr float trafficatorArm=.154f;
V winchPin(int side,float length){return v(side*1.983f,-.5f*length+2.53f,4.443f);}
}

void Models::drawRig(Draws& list,Body form,M root,float bite,float turn,float spin,float time,bool alive)const{
    if(form>=Body::Alarm){drawCollectible(list,form,root,bite,turn,spin,time,alive);return;}
    auto& b=rig[int(form)];
    auto wheelsAt=[&](float x,float y,float r,float height=0,bool steering=false){
        for(int side:{-1,1}){
            V center=v(x*side,y,r+height);
            list.add(wheel,root*trans(center)*rz(steering?turn:0)*rx(-spin)*ry(side*pi/2)*scale(r/wheelR));
        }
    };
    auto lidAt=[&](float a){return root*trans(b.pivot)*rx(a)*trans(-b.pivot);};
    auto ventilator=[&](M t){
        list.add(fanBody,t);
        list.add(fan,t*trans(v(0,-.108,.405))*rx(pi/2)*rz(time*13.43f));
    };
    switch(form){
        case Body::Fan:{
            list.add(b.base,root);
            list.add(b.lid,lidAt(.072f+.57f*bite));
            ventilator(root*trans(v(0,-.086,.099))*rz(pi+.44f*sinf(time*2.36f)));
            for(int d:{-1,1})wheelsAt(.182,.182*d,.066,0,d>0);
            break;
        }
        case Body::Cart:{
            M bed=root;
            const V axle=v(0,-.063f,.41f);
            if(!alive){
                // Only the parked cart receives a passing nudge. Keep the
                // load, hinge and lip together while both wheels stay put.
                if(turn!=0.f)bed=root*trans(axle)*rx(turn)*trans(-axle);
                list.add(b.base,bed);
            }else{
                // Rock the bed about the big axle, leaving both wheel pairs
                // on the ground. A stopped cart holds its pose.
                float roll=.37f*spin,pull=clamp(bite);
                bed=root*trans(axle)*rx(.0045f*sinf(roll)+.012f*pull)*trans(-axle);
                list.add(openCart,bed,{1.f,.924f,.91f,1.f});
                list.add(rail,bed*trans(v(0,-.776f,.441f))*scale(v(2.29f,.86f,1.29f)),
                         {.67f,.64f,.58f,1.f});
                M shaft=root*trans(v(-.381f,-.583f,.158f))*ry(pi*.5f);
                list.add(linkage,shaft*scale(v(.028f,.028f,.762f)));
                list.add(capSpring,shaft*trans(Z*.395f)*scale(v(.03f,.03f,.304f/7.6f)));

                // The spill mesh already carries the lower 39 oranges.
                // Nest real citrus in its hollows, offset from the original
                // eight spill points. Only the player gets this loose layer.
                struct Seat {float x,y,z,r,yaw,green;};
                static constexpr Seat seats[]={
                    {-.034f,-.034f, .041f, .119f, 3.47f,  .76f},
                    { .032f,-.050f, .013f, .106f, -.82f,  .94f},
                    {-.017f, .020f,-.010f, .102f, 2.41f,  .91f},
                    { .038f,-.003f, .004f, .108f,  .65f,  .69f},
                    {-.044f, .051f, .008f, .109f,-2.46f,  .78f},
                    { .020f, .048f, .033f, .103f,-1.11f,  .95f},
                    {-.002f, .082f,-.022f, .103f, 3.05f,  .85f},
                    { .027f, .106f, .026f, .099f,  .19f,  .74f}
                };
                static_assert(std::size(seats)==std::tuple_size_v<decltype(fruitTop)>);
                for(int i=0;i<int(std::size(seats));++i){
                    auto q=seats[i];
                    float row=float(i/2),side=i%2?1.f:-1.f;
                    float sway=sinf(roll+.82f*row+.61f*side);
                    V p=fruitTop[i]+v(q.x,q.y,q.z);
                    p+=v(.009f*turn,.007f*sway+.006f*pull,
                         .004f*sway-(.007f-.0007f*row)*pull);
                    M fruit=bed*trans(p)*rx(.233f*sway-.16f*pull)*ry(.117f*side+.245f*turn);
                    fruit=fruit*rz(q.yaw)*scale(q.r/.074f)*trans(-Z*(.074f*.92f));
                    list.add(pickups[CartOrange],fruit,{1.f,q.green,.88f,1.f});
                }
            }
            list.add(b.lid,bed*trans(b.pivot)*rx(bite*.703)*trans(-b.pivot));
            for(int d:{-1,1})list.add(woodWheel,root*trans(v(.526*d,-.063,.41))*rx(-spin*.37)*ry(d*pi*.5f));
            if(alive)wheelsAt(.381,-.583,.158);
            break;
        }
        case Body::Scoot:{
            list.add(b.base,root);
            list.add(b.lid,root*trans(b.pivot)*rz(turn)*rx(.479*bite)*trans(-b.pivot));
            list.add(wheel,root*trans(v(0,.568,.199))*rz(turn)*rx(-spin)*ry(pi*.5)*scale(.20f/wheelR));
            list.add(wheel,root*trans(v(0,-.593,.20))*rx(-spin)*ry(-pi*.5)*scale(.20f/wheelR));
            break;
        }
        case Body::Post:case Body::Popsicle:{
            list.add(b.base,root);list.add(b.lid,lidAt(-.55f*bite));
            for(int d:{-1,1})wheelsAt(form==Body::Post?.668f:.786f,.297f*d*b.length,b.length*.081f,0,d>0);
            break;
        }
        case Body::Coach:case Body::Tram:{
            list.add(b.base,root);
            float open=alive?.036f+.664f*bite+.013f*sinf(time*3.12):0;
            list.add(b.lid,lidAt(open));
            const bool bus=form==Body::Coach;
            const float track=bus?1.026f:1.119f,span=b.length*.321f;
            if(!alive){
                for(int d:{-1,1})wheelsAt(track,span*d,.419f,0,d>0);
                break;
            }
            // Spin arrives in toy-wheel radians. Round to whole turns over
            // the 1000-revolution wrap. Only the outside wheel steers less.
            constexpr float radius=.419f;
            float drive=.001f*roundf(1000.f*wheelR*b.length/(busLength*radius));
            float tangent=tanf(turn);
            float outer=atan2f(tangent,1.f+fabsf(tangent)*track/span);
            M rolling=rx(-spin*drive);
            for(int d:{-1,1})for(int side:{-1,1}){
                V p=v(side*track,d*span,radius);
                float angle=d<0?0.f:(turn*side>0.f?outer:turn);
                list.add(wheel,root*trans(p)*rz(angle)*rolling*ry(side*pi*.5f)*scale(radius/wheelR));
            }
            // Both folding trafficators answer the jaw. The one on the
            // inside of a bend swings out past the rear pillar.
            for(int side:{-1,1}){
                float point=smooth(.031f,.393f,-turn*side);
                float signal=mix(.49f*clamp(bite),1.f,point);
                M post=root*trans(v(side*(bus?.936f:1.014f),-.5f*b.length,2.455f));
                M arm=post*ry(-side*(.066f+1.34f*signal))*trans(v(0,-.11f,-trafficatorArm));
                list.add(rail,arm*ry(pi*.5f)*scale(v(1.f,.86f,2.45f)),
                         {1.76f+.63f*signal,.69f+.51f*signal,.29f,1.f});
                list.add(sillNail,post*trans(-Y*.068f)*rx(pi*.5f)*scale(v(7.53f,7.53f,60.f)),
                         {1.13f,.93f,.64f,1.f});
            }
            break;
        }
        case Body::Workshop:{
            list.add(b.base,root);
            float h=2.052f+1.469f*bite+.062f*sinf(time*3.79f);
            constexpr float turnHeight=3.492f,lip=2.922f,bend=.256f;
            for(int i=0;i<17;i++){
                float rest=h+.101f+i*.135f-turnHeight;
                float angle=clamp(rest/bend,.0f,.5f*pi);
                float depth=lip-bend*(1-cosf(angle))-std::max(0.f,rest-.5f*pi*bend);
                float up=turnHeight+std::min(0.f,rest)+bend*sinf(angle);
                list.add(rollerLinks[i%2],root*trans(v(0,depth,up))*rx(angle));
            }
            list.add(b.extra,root*trans(v(0,lip,h)));
            if(alive){
                // Four axles under a stone plinth. Steer the bogies about
                // the second axle, with a shorter counter-steer at the back.
                constexpr float radius=.606f;
                float drive=.001f*roundf(1000.f*wheelR*b.length/(busLength*radius));
                M rolling=rx(-drive*spin);
                float tangent=tanf(turn);
                for(int j=0;j<4;j++){
                    float y=(j-1.5f)*1.415f;
                    float angle=atanf(.5f*(j-1)*tangent);
                    for(int side:{-1,1}){
                        M hub=root*trans(v(2.667f*side,y,radius))*rz(angle);
                        list.add(wheel,hub*rolling*ry(side*pi*.5f)*scale(radius/wheelR));
                    }
                }
            }else for(int j=0;j<4;j++)wheelsAt(2.667,(j-1.5f)*1.415f,.606,0,j==3);
            ventilator(root*trans(v(.821,-1.862,2.15))*rz(pi+.228f*sinf(time*2.61f))*scale(1.497f));
            list.add(thermos,root*trans(v(-.415,-1.991,2.137))*rz(pi)*scale(1.454f));
            list.add(ac,root*trans(v(2.804,-.062,3.674))*rz(pi*.5)*scale(.812));
            list.add(treePot,root*trans(v(-1.79,.267,1.206))*scale(1.61));
            list.add(crate,root*trans(v(1.727,-.171,1.23))*rz(.26)*scale(1.741));
            list.add(fruitCrate,root*trans(v(1.727,-.171,1.23))*rz(.26)*scale(1.741));
            break;
        }
        case Body::Clock:case Body::Pavilion:{
            M m=root;
            if(alive){
                list.add(gear,root*trans(Z*.64));
                list.add(shutterMouth,root*trans(-Z*bite*1.821));
                for(int j:{-1,0,1})wheelsAt(4.14,3.616*j,1.387,0,j>0);
                m=root*trans(Z*2.71);
            }
            list.add(b.base,m);
            if(form==Body::Clock)for(int j=0;j<4;j++)
                list.add(b.extra,m*rz(pi*.5f*j)*trans(v(0,-3.136,15.929))*rx(pi/2)*rz(-time*.133));
            break;
        }
        case Body::Dragon:case Body::Launch:case Body::Liner:{
            list.add(b.base,root);
            if(alive)list.add(b.lid,lidAt(-bite*(form==Body::Dragon?.277f:.431f)));
            if(alive&&form==Body::Launch){
                // A stern wheel from the orchard mill. The 16 paddles need a
                // slower shaft than the tyres; keep the 1000-turn wrap exact.
                const float stern=-.5f*b.length;
                V hub=v(0,stern-1.153f,.831f);
                list.add(rig[int(Body::BucketWheel)].extra,
                         root*trans(hub)*rx(-.28f*spin)*rz(-.5f*pi)*scale(v(2.39f,6.3f,2.39f)));
                // Blade ends at |x|=1.317, axle at 1.436. Only the axle
                // enters the cheeks, whose other ends sit in the transom.
                for(int d:{-1,1})
                    list.add(rail,root*trans(v(1.411f*d,stern-.52f,hub.z))*rz(.5f*pi)*
                             scale(v(4.48f,4.32f,12.45f)),{.73f,.77f,.85f,1.f});
            }else if(alive&&form==Body::Liner){
                // Use the exposed ends of sternWinch's brass cross-pin.
                // Opposite strokes under way, both handles hauled back to bite.
                float stroke=.245f*sinf(.65f*spin)-.35f*turn;
                for(int d:{-1,1}){
                    float haul=mix(.36f+d*stroke,1.19f,clamp(bite));
                    M lever=root*trans(winchPin(d,b.length))*rx(haul);
                    list.add(rail,lever*trans(Z*.519f)*ry(-.5f*pi)*scale(v(3.82f,7.92f,6.f)),
                             {2.18f,.59f,.33f,1.f});
                    list.add(linkage,lever*trans(v(-.052f*d,0,1.107f))*ry(.5f*pi*d)*
                             scale(v(.152f,.152f,.981f)));
                }
            }
            break;
        }
        case Body::Arch:{
            list.add(b.base,root*scale(v(2.53,.802,1.315))*trans(v(0,7.24,0)));
            list.add(archWagon,root);
            for(int i=-2;i<=2;i++)wheelsAt(7.732,i*18.94,6.062);
            list.add(shutterMouth,root*trans(v(0,45.6,2.1-bite*3.82))*scale(1.847f));
            break;
        }
        case Body::Rocket:case Body::Mono:case Body::Melon:case Body::Lantern:
        case Body::Teapot:case Body::Lion:{
            auto rotate=root;
            if(form==Body::Melon)rotate=root*trans(Z*.51)*rz(-spin*.217)*trans(-Z*.51);
            if(form==Body::Lantern)rotate=root*trans(Z*(.106f+.066f*sinf(time*3.45f)))*ry(.088f*cosf(time*2.51f));
            list.add(b.base,rotate);
            list.add(b.lid,rotate*trans(b.pivot)*rx(bite*.634f+.076f)*trans(-b.pivot));
            if(form==Body::Rocket)for(int i:{-1,1})wheelsAt(.219,.324*i,.104,0,i>0);
            if(form==Body::Mono)list.add(b.extra,root*trans(v(0,0,.478))*rz(turn)*rx(-spin)*ry(pi*.5));
            if(form==Body::Teapot)for(int i:{-1,1})wheelsAt(.241,.23*i,.128,0,i>0);
            break;
        }
        case Body::Beacon:case Body::Magnet:{
            list.add(gear,root*trans(Z*.711f));
            list.add(shutterMouth,root*trans(v(0,.209,0))*rx(-bite*.35f));
            for(int i:{-1,0,1})wheelsAt(4.034,3.388*i,1.31,0,i>0);
            M base=root*trans(Z*1.809f);
            list.add(b.base,base);
            if(alive&&form==Body::Magnet){
                // The rear winch follows the front jaw. Its red crossbar
                // stays between the backstays throughout the stroke.
                M drum=base*trans(b.pivot)*rx(pi*.5f)*rz((bite-.5f)*1.614f);
                list.add(b.extra,drum*scale(v(1.155f,1.155f,.74f)),{.67f,.78f,.87f,1});
                list.add(b.lid,drum*trans(Z*.329f)*rx(pi*.5f)*scale(v(.503f,1.4f,2.40f)),{1.69f,.59f,.43f,1});
            }
            if(form==Body::Beacon)list.add(lampRotor,base*rz(3.9*time));
            break;
        }
        default:break;
    }
}

namespace bitepose {
#include "WatchEyes.inc"
namespace {
void sprungCoach(const Game& g,Draws& list,Body form,M axle,float jaw,const Stroke& hit,float transfer){
    const auto& m=*g.scene;
    float relay=.47f*hit.press-.14f*hit.returning+.18f*hit.swallow+.56f*hit.aft+
                .27f*hit.throat+.57f*transfer;
    if(relay==0.f&&hit.press==0.f&&hit.returning==0.f&&hit.swallow==0.f){
        m.drawRig(list,form,axle,jaw,g.steer,g.wheelSpin,g.time,true);
        return;
    }
    // Compress the long suspension by less than a tyre tread, then
    // swing the semaphore about the existing rivet, even during a fold.
    float tilt=.0091f*(hit.press-.64f*hit.returning-.81f*hit.swallow+.41f*hit.aft-.56f*hit.throat);
    if(form==Body::Tram)tilt*=.71f;
    M cab=axle*trans(Z*.419f)*rx(tilt)*ry(.0039f*hit.press*hit.side)*trans(-Z*.419f);
    auto first=list.size();
    m.drawRig(list,form,matrix_identity_float4x4,jaw,g.steer,g.wheelSpin,g.time,true);
    for(auto i=first;i<list.size();++i){
        auto& part=list[i];
        M& a=part.transform;
        if(part.mesh==m.rail){
            V pin=pt(a,-X*trafficatorArm);
            float side=pin.x>0.f?1.f:-1.f;
            float room=1.f-smooth(.031f,.393f,-side*g.steer);
            float flick=clamp(relay+.11f*hit.press*side*hit.side,-.056f,.66f)*room;
            a=trans(pin)*ry(-side*flick)*trans(-pin)*a;
        }
        a=(part.mesh==m.wheel?axle:cab)*a;
    }
}

void shopLinks(const Game& g,Shot& sh,M home,float jaw,const Stroke& hit,float transfer){
    const auto& m=*g.scene;
    auto& list=sh.moving;
    // A hinged rain cap at the iron flue. From behind, the roof hides
    // the rolling shutter. The cap lifts on the same upstroke and its
    // brass weight gives one smaller kick as the load crosses the sill.
    float angle=.066f+(g.relaxed?.36f:.79f)*jaw+.24f*hit.press+
                .21f*hit.swallow+.51f*hit.aft+.24f*hit.throat+.36f*transfer;
    M pin=home*trans(v(-2.186f,-1.665f,6.05f));
    list.add(m.rail,pin*scale(v(.88f,2.33f,1.49f)),{.56f,.48f,.47f,1});
    M flap=pin*rx(clamp(angle,.043f,1.21f))*trans(v(0,.165f,.035f));
    list.add(m.sillNail,flap*scale(v(23.2f,23.2f,20.f)),{1.29f,1.04f,.66f,1});

    auto first=list.size();
    g.carryKeepsakes(sh,home,jaw);
    float tug=.142f*hit.press+.061f*hit.swallow+.156f*hit.aft-.046f*hit.returning+.082f*hit.throat;
    if(tug==0.f)return;
    // Rotate about the existing cord ends, after the steering and wind
    // deflections. Neither the projector nor the toy railway is displaced.
    int lamps=0;
    for(auto i=first;i<list.size()&&lamps<2;++i)if(list[i].mesh==m.nightLamp){
        M& lamp=list[i].transform;
        float side=lamps++==0?-1.f:1.f;
        M recoil=rx(-tug)*ry(-side*(.76f*tug+.064f*hit.swallow)-.078f*hit.side*hit.press);
        lamp=lamp*trans(Z*.791f)*recoil*trans(-Z*.791f);
    }
}

void sternSweeps(const Game& g,Draws& list,M hull,float jaw,const Stroke& hit){
    // The fixed paddles stop at the last bench. Only the helmsman's
    // two longer sweeps reach behind it. The shafts rotate in their
    // sockets on the rim, so the blades keep their length in a turn.
    float beat=g.relaxed?0.f:sinf(g.wheelSpin*.043f);
    for(int d:{-1,1}){
        float trail=.621f+.154f*d*g.steer+.067f*beat+.116f*hit.aft;
        float lift=(g.relaxed?.066f:.176f)*jaw+.107f*hit.press-.049f*hit.returning+
                   .069f*hit.swallow+.112f*hit.aft;
        float dip=clamp(.302f-lift+.026f*d*beat,.039f,.339f);
        M socket=hull*trans(v(d*.892f,-8.642f,.786f))*rz(-d*trail)*ry(d*dip);
        M shaft=socket*trans(X*(d*.976f))*ry(d*pi*.5f);
        list.add(g.scene->copperLink,shaft*scale(v(6.74f,6.74f,2.21f)),{.83f,.66f,.62f,1});
        M blade=socket*trans(X*(d*2.104f))*rx(d*(.29f-.26f*jaw));
        list.add(g.scene->rail,blade*scale(v(2.0f,6.44f,1.99f)),{2.28f,1.22f,.39f,1});
    }
}

void sternGear(const Game& g,Draws& list,Body form,M frame,float jaw,const Stroke& hit,float transfer){
    const auto& m=*g.scene;
    float kick=hit.press-.65f*hit.returning-.35f*hit.swallow-.98f*hit.aft-.38f*hit.throat;
    // The original hinge transforms and waterline stay authoritative.
    // Only the winch needs its local socket before the model scale is applied.
    bool winch=form==Body::Liner&&(kick!=0.f||transfer!=0.f);
    auto first=list.size();
    m.drawRig(list,form,winch?matrix_identity_float4x4:frame,jaw,g.steer,g.wheelSpin,g.time,true);
    if(form==Body::Dragon){
        sternSweeps(g,list,frame,jaw,hit);
        return;
    }
    if(g.relaxed||(!winch&&form==Body::Liner))return;
    bool raising=form==g.body&&g.shellChange>=0&&g.time-g.shellChange<.574f;
    if(form==Body::ClipperShip&&!raising&&transfer==0.f&&hit.press==0.f&&hit.returning==0.f&&
       hit.swallow==0.f&&hit.aft==0.f&&hit.throat==0.f)return;
    for(auto i=first;i<list.size();++i){
        auto& part=list[i];
        M& a=part.transform;
        if(winch){
            if(part.mesh==m.rail||part.mesh==m.linkage){
                int d=pt(a).x>0.f?1:-1;
                V pin=winchPin(d,m.rig[int(form)].length);
                float pull=.168f*kick+.226f*transfer+.067f*d*hit.side*hit.press;
                a=trans(pin)*rx(pull)*trans(-pin)*a;
            }
            a=frame*a;
        }else if(form==Body::Launch&&part.mesh==m.rig[int(Body::BucketWheel)].extra){
            // Y is the paddle axle in wheel space. X and Z scale equally.
            a=a*ry(-.154f*jaw-.162f*kick-.236f*transfer);
        }else if(form==Body::ClipperShip){
            // As the bow closes the load travels aft along the three
            // yards. Keep the heel of every mast at the original hub.
            for(int j=0;j<3;++j)if(part.mesh==m.redSails[j]){
                float fore=j*.5f;
                float drag=(.033f+.062f*fore)*hit.press-.039f*hit.returning-
                           (.019f+.069f*fore)*hit.swallow-(.111f-.087f*fore)*hit.aft;
                float furl=(.091f+.024f*fore)*transfer;
                if(form==g.body&&g.shellChange>=0){
                    float age=g.time-g.shellChange;
                    // Hoist from the bow aft. Every mast stays rooted in
                    // its own socket while its sails catch the wind.
                    float unfurl=smooth(.211f,.497f+.076f*(1.f-fore),age);
                    if(unfurl<1.f){
                        float canvas=.24f+.76f*unfurl;
                        float mast=.67f+.33f*unfurl;
                        a=a*scale(v(canvas,canvas,mast));
                        furl+=.45f*(1.f-unfurl);
                    }
                }
                drag-=.051f*hit.throat*(1.f-fore);
                a=a*rz(furl-drag);
                break;
            }
        }
    }
}
}

bool drawVehicle(const Game& g,Shot& sh,Body form,M frame,float bite){
    const bool coach=form==Body::Coach||form==Body::Tram;
    const bool ship=form==Body::Launch||form==Body::Dragon||form==Body::Liner||form==Body::ClipperShip;
    if(!coach&&form!=Body::Workshop&&!ship)return false;
    Stroke hit=form==g.body?read(g):Stroke{};
    auto first=sh.moving.size();
    float hand=cocked(g);
    if(coach)sprungCoach(g,sh.moving,form,frame,bite,hit,hand);
    else if(ship)sternGear(g,sh.moving,form,frame,bite,hit,hand);
    else{
        g.scene->drawRig(sh.moving,form,frame,bite,g.steer,g.wheelSpin,g.time,true);
        shopLinks(g,sh,frame,bite,hit,hand);
    }
    watch(g,sh.moving,form,first,bite,hit);
    return true;
}
}
}
