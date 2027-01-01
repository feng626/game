// The eyes use the moving, already loaded cover. They cannot detach from a
// rod, screen or clockwork head when a new body unfolds under the camera.
namespace {
struct Mount {float x=0,y=0,z=0,r=0,angle=0;};
Mount sockets(Body b){
    // Centres of the sight glasses moulded into the clockwork toys.
    switch(b){
        case Body::WindMouse:return {.153f,.345f,.607f,.077f,.22f};
        case Body::Hopper:return {.154f,.371f,.565f,.061f};
        case Body::TapeSnail:return {.173f,.378f,.667f,.061f};
        case Body::TinBug:return {.146f,.409f,.656f,.083f};
        case Body::HatCat:return {.157f,.372f,.705f,.062f};
        case Body::TinTiger:return {.157f,.437f,.654f,.089f};
        case Body::SailCart:return {.141f,.371f,.326f,.066f};
        case Body::Cuckoo:return {.138f,.333f,.523f,.063f};
        case Body::Skates:return {.171f,.413f,.421f,.076f};
        case Body::Drummer:return {.16f,.384f,.629f,.078f};
        case Body::ParaBird:return {.126f,.425f,.474f,.061f};
        case Body::LionTrain:return {.182f,.392f,.652f,.104f};
        case Body::Pear:return {.141f,.433f,.337f,.047f,.29f};
        case Body::Pine:return {.146f,.395f,.34f,.057f,.28f};
        case Body::Hotpot:return {.144f,.403f,.43f,.051f,.44f};
        case Body::Bun:return {.158f,.46f,.42f,.061f,.26f};
        case Body::Corn:return {.117f,.445f,.51f,.082f,.147f};
        case Body::Bamboo:return {.134f,.411f,.404f,.054f,.43f};
        case Body::Sundae:return {.117f,.37f,.659f,.044f,.29f};
        case Body::Cake:return {.139f,.408f,.15f,.054f,.26f};
        case Body::Soda:return {.106f,.339f,.632f,.056f,.29f};
        case Body::Jelly:return {.126f,.427f,.726f,.057f,.246f};
        case Body::Turtle:return {.081f,.446f,.319f,.038f,.493f};
        case Body::Squid:return {.123f,.291f,.632f,.076f,.461f};
        default:return {};
    }
}
}

void watch(const Game& g,Draws& list,Body form,size_t first,float gape,const Stroke& hit){
    if(!g.hasMotion||first>=list.size())return;
    if((form==Body::Toy||form==Body::Case)&&g.body==Body::Toy&&g.busTime>=0.f&&
       g.morphed<g.busTime&&g.time-g.busTime<.43f){
        float car=smooth(.08f,.43f,g.time-g.busTime);
        if((form==Body::Toy)!=(car+.16f*sinf(pi*car)>=1.f-.945f*car))return;
    }
    const auto& m=*g.scene;
    const Rig& r=m.rig[int(form)];
    const Mount mount=sockets(form);
    int id=r.lid;
    switch(form){
        case Body::Case:id=m.lid;break;
        case Body::Toy:id=m.bus;break;
        case Body::Coach:case Body::Tram:case Body::Cart:case Body::Fan:
        case Body::ClipperShip:break;
        case Body::Workshop:id=r.base;break;
        default:
            if(mount.r<=0)return;
            if(!windup(form))id=r.base;
    }
    auto i=first;
    while(i<list.size()&&list[i].mesh!=id)++i;
    if(i==list.size()||id<0||m.eyeCup<0)return;
    M cover=list[i].transform;
    V gaze=g.relaxed?O:g.feeling.eyes;
    float ready=cocked(g);
    float blink=0;
    if(!g.relaxed){
        float phase=fmodf(g.time+1.047f,6.773f);
        blink=std::max(stroke(phase,.01f,.067f,.183f),stroke(phase,3.796f,3.857f,3.971f));
        blink*=1.f-smooth(.017f,.44f,gape+hit.effort);
    }
    for(int d:{-1,1}){
        float inward=.094f;
        M lens;
        switch(form){
            case Body::Case:
                // A pair of small red gimbals on the shoulders of the tin.
                // Face out and up as well as forwards, visible from behind.
                lens=cover*trans(v(d*.0426f,.068f,.0508f))*rz(-d*1.153f)*rx(.544f)*
                    scale(v(.0145f,.0131f,.0145f));
                inward=.224f;break;
            case Body::Toy:
                lens=cover*trans(v(d*.0518f,.1783f,.078f))*scale(v(.00875f,.0063f,.00875f));
                break;
            case Body::Coach:case Body::Tram:{
                float w=form==Body::Tram?2.34f:2.175f;
                lens=cover*trans(v(d*.37f*w,r.length*.5f+.103f,1.212f))*scale(v(.11f,.076f,.11f));
                break;
            }
            case Body::Workshop:
                lens=cover*trans(v(d*2.372f,2.865f,3.17f))*rz(-d*.175f)*scale(v(.244f,.186f,.244f));
                break;
            case Body::Fan:
                lens=cover*trans(v(d*.117f,.294f,.178f))*rz(-d*.46f)*rx(.29f)*scale(.034f);
                break;
            case Body::Cart:
                lens=cover*trans(v(d*.29f,.858f,.849f))*rz(-d*.37f)*rx(.296f)*scale(.074f);
                break;
            case Body::ClipperShip:{
                // Same section and bolt offset as the painted luck eyes.
                constexpr float t=.875f;
                float arch=powf(t,5.2f)*2.12f+1.28f*powf(1-t,7);
                float beam=8.88f*(1.f-.585f*powf(t,7.95f)-.257f*powf(1-t,4.98f));
                V pin=v(d*beam*mix(.984f,1.019f,.284f),19.5f,
                        3.887f+arch+mix(.51f,.93f,.284f)*(4.5f+1.3f*arch));
                lens=cover*trans(pin)*rz(d*.452f)*trans(X*(d*.724f))*
                     rz(-d*pi*.5f)*scale(v(1.584f,.94f,1.584f));
                inward=.247f;break;
            }
            default:
                lens=cover*trans(v(d*mount.x,mount.y,mount.z))*rz(-d*mount.angle)*
                    trans(Y*(mount.r*.391f))*scale(v(.96f,.971f,1.025f)*mount.r);
                break;
        }
        float strain=hit.effort*(.86f+.14f*d*hit.side);
        float tilt=-d*(inward+.066f*gaze.y)+gaze.x*.369f;
        float elevation=gaze.z*.327f-.191f*gape+.124f*hit.throat-.045f*hit.returning;
        float aperture=.767f+.27f*gape+.124f*hit.attention-.722f*strain-.506f*hit.throat;
        aperture=mix(aperture,-1.313f,std::max(blink,ready));
        list.add(m.eyeCup,lens);
        list.add(m.eyeDot,lens*rz(-tilt)*rx(elevation));
        list.add(m.eyeLid,lens*ry(-d*(.041f+.24f*strain))*rx(aperture));
    }
}
