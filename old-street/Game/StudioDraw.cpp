#include "Play.hpp"
#include "CameraStand.hpp"
#include "CameraFall.hpp"

namespace alley {
namespace {
using namespace darkroom;
void looseLime(const Game& g,Shot& out,int i){
    const auto& a=g.scene->studio;
    float age=g.time-g.studio.broken[i];
    if(age<0.f||age>9.f)return;
    V c=middle(i);
    bool shopSide=g.p.x>(inner+outer)*.5f;
    float toward=shopSide?1.f:-1.f;
    float dt=smooth(.022f,.297f,age);
    if(dt<1.f){
        // Raise the near edge before it is pulled in. The outline of the
        // new hole is from the neighbouring moulds, never a black sticker.
        V p=mix(c,g.mouth(),dt)+Z*(.056f*sinf(pi*dt));
        M motion=trans(p)*rx(sinf(i*7.7f)*.71f*dt)*ry(toward*dt*1.08f)*scale(1.f-dt)*trans(-c);
        out.moving.add(a.section[i],motion);out.moving.back().tint.w=1.75f;
    }
    // A flake keeps the pale coat and dark backing visible on the floor.
    // Bounce twice under gravity before resting flat beside the passage.
    Random r{uint32_t(7331+i*109)};
    float start=c.z+r.rnd(-.048f,.037f);
    float sign=(i%4==1)?-1.f:1.f;
    V dir=v(r.rnd(.341f,.947f)*sign,r.rnd(-.573f,.572f));
    float lift=r.rnd(.374f,1.361f);
    float fall=sqrtf(lift*lift+19.62f*start);
    float first=(lift+fall)/9.81f;
    float bounce=.29f*fall,second=first+2.f*bounce/9.81f;
    float t=age,up=lift,base=start;
    if(age>first){t-=first;up=bounce;base=0;}
    if(age>second){t=age-second;up*=.29f;}
    float h=std::max(0.f,base+t*(up-4.905f*t));
    float u=std::min(age,first)+.433f*clamp(age-first,0.f,second-first)+.087f*clamp(age-second,0.f,.166f);
    V pos=c+dir*u;
    float m=smooth(7.87f,9.f,age);
    float size=(1.f-m)*r.rnd(.61f,1.27f);
    pos.z=.0054f*size+h;
    float roll=.47f*sinf(age*24.6f+i)*smooth(.003f,.124f,h);
    out.moving.add(a.chip,trans(pos)*rz(i*1.443f+u*9.71f)*rx(roll)*scale(size));
    if(age>.91f||g.relaxed||len2(g.p-c)>5.1f)return;
    // Several finer splinters leave the edge at different speeds. These
    // are local deterministic motes, never new food or saved objects.
    for(int j=0;j<4;j++){
        float t=age-.0167f*j;
        if(t<0.f)continue;
        float vz=r.rnd(.39f,1.44f);
        V a0=c+r.box(.037f,.078f,.066f);
        V launch=v(r.rnd(.249f,1.18f)*((i+j)%3?1:-1),r.rnd(-.97f,.97f),vz);
        float duration=(vz+sqrtf(vz*vz+19.62f*a0.z))/9.81f;
        float spin=r.rnd(-24.f,23.f);
        float extent=r.rnd(.221f,.519f)*(1.f-smooth(.43f,.82f,t));
        if(extent<.018f)continue;
        float move=t<duration?t:duration+.19f*(t-duration);
        V q=a0+xy(launch)*move;
        float after=t-duration;
        q.z=.006f*extent+std::max(0.f,t<duration?a0.z+t*(vz-4.905f*t):
               after*((duration*9.81f-vz)*.223f-4.905f*after));
        float tilt=smooth(.002f,.09f,q.z)*spin*move;
        out.moving.add(a.chip,trans(q)*rz(i+j+.93f*move*spin)*ry(tilt)*scale(extent));
    }
}
}
void Game::drawStudio(Shot& out)const{
    using namespace darkroom;
    const auto& a=scene->studio;
    const auto& r=studio;
    auto& moving=out.moving;
    // As the bellows release, a miniature print rises above the camera.
    // Keep the illustration upright for the player, even during a turn.
    float age=time-r.print;
    // A shutter flash can swallow a whole market stall and change form
    // in the same tick. Finish the already exposed print across the change.
    if(r.print>=0.f&&age>=0.f&&age<1.705f){
        float t=smooth(.016f,.438f,age),away=smooth(1.093f,1.705f,age);
        float show=t*(1.f-away);
        float front=smooth(0.f,1.f,portraitMix);
        float door=r.opened<0.f?0.f:smooth(-.82f,-.31f,p.y)*(1.f-smooth(.16f,.73f,p.y))*
                   (1.f-smooth(.13f,.44f,std::abs(p.x-darkroom::doorX)));
        V at=p+size*(Z*(.705f+(.408f-.37f*front+.178f*door)*t+.069f*away)+
                     camera.right*((.782f+.083f*front-.149f*door)*t+.217f*away));
        // In portrait view the orbit passes behind the control axis. Keep
        // the print on the visible shoulder and out of the centre of the face.
        float depth=camera.project(at).z;
        V ray=camera.forward+2.f*camera.tangent*(camera.right*(.366f*camera.aspect)+camera.up*.277f);
        at=mix(at,camera.eye+ray*(depth*.93f),front*t);
        // Present the print in front of a narrow doorway. Recede along
        // the same ray and reduce scale together to preserve its image size.
        float threshold=(1.f-smooth(.65f,1.49f,std::abs(p.y)))*
                        (1.f-smooth(.49f,1.13f,std::abs(p.x-darkroom::doorX)));
        float clearance=1.f-.327f*threshold*t;
        at=mix(camera.eye,at,clearance);
        V normal=unit(camera.eye-at);
        float pitch=atan2f(normal.z,len(xy(normal)));
        M face=rz(atan2f(normal.x,-normal.y))*rx(-pitch-.26f*(1.f-t));
        if(show>.002f)moving.add(a.print[r.scene],trans(at)*face*ry(.061f+.092f*cosf(age*6.f))*scale(size*show*3.67f*clearance*(1.f-.60f*front)));
    }
    if(len2(p-darkroom::stand)>92.f*92.f)return;
    if(brokenShop()){
        // The studio is the west wing of the existing shop. Keep its walls,
        // the open doors and the empty hole continuous until the last bite.
        // Draw the same geometry as loose sections, never restore eaten parts.
        float lapse=time-town[scene->shopID].eaten;
        if(lapse<0.f||lapse>1.32f)return;
        const auto first=moving.size();
        const V jaw=workshopIntake(mouth());
        auto section=[&](int i,V center){
            float t=clamp((lapse-.011f*(i*5%13))/(1.04f+.021f*(i%6)));
            const float end=smooth(.14f,.989f,t);
            const float shrink=1.f-smooth(.021f,.984f,t);
            float phi=i*2.41f;
            V fall=v(cosf(phi)*.67f,sinf(phi)*.61f,.39f+.44f*sinf(phi*.7f));
            V q=mix(center,jaw,end)+fall*sinf(pi*t);
            q.z+=.44f*sinf(pi*end);
            M turn=rz(.59f*t*sinf(phi))*ry(.36f*t*cosf(phi));
            return trans(q)*turn*scale(std::max(.00008f,shrink))*trans(-center);
        };
        for(int i=0;i<7;++i){
            int part=a.inside[i];
            moving.add(part,section(i,scene->meshes[part].bounds.center()));
        }
        M street=section(7,v(-4.22f,-.13f,1.32f));
        moving.add(a.frontage,street);
        for(int sign:{-1,1})moving.add(a.leaf[sign>0],street*darkroom::hinge(sign,r.swing(time)));
        M wall=section(8,v(inner,.5f*(back+front),.74f));
        if(r.intact()){moving.add(a.whole,wall);moving.add(a.frame,wall);}
        else for(int i=0;i<64;i++)if(!r.missing(i))moving.add(a.section[i],wall);
        M table=section(9,darkroom::stand+Z*.25f)*pose(darkroom::stand,standYaw);
        if(r.bent<0)moving.add(a.rail,table);
        else trolley::place(moving,scene->pieces[a.rail],table,trolley::spill(.316f));
        if(r.taken<0){
            table=table*trans(Z*(r.bent<0?.35f:0.f))*scale(.58f/propSize(Body::CameraBox).x);
            scene->drawRig(moving,Body::CameraBox,table,0,0,0,time,true);
        }
        for(auto i=first;i<moving.size();i++)moving[i].tint.w=2.25f;
        return;
    }
    float open=r.swing(time);
    if(!r.intact()&&p.x> -6.38f&&p.x< -1.14f&&p.y> -5.73f&&p.y<2.1f&&size<1.38f)
        out.studioOpen=open;
    if(out.studioOpen>=0&&r.hit>=0&&time-r.hit<1.27f&&!relaxed){
        V center=O;
        int count=0;
        for(int j=0;j<64;j++)if(r.broken[j]==r.hit){center+=middle(j);count++;}
        if(count>0)out.plaster=w4(center/float(count),time-r.hit);
    }
    auto& still=out.scenery;
    still.add(a.room);
    if(!r.intact()&&p.x<inner&&camera.eye.x>outer-.057f&&p.y<-.48f&&!big())
        still.back().tint.w=2.15625f;
    // The two frames pivot into the street. During an outside orbit the
    // post and either open leaf may briefly lie between the lens and the car.
    bool crossing=streetTime>=0.f&&!big()&&p.y>.117f&&p.y<4.6f&&camera.eye.y<.59f&&
        std::abs(p.x-darkroom::doorX)<2.23f;
    still.add(a.frontage);
    if(crossing)still.back().tint.w=2.25f;
    for(int side:{-1,1}){
        moving.add(a.leaf[side>0],darkroom::hinge(side,open));
        if(crossing)moving.back().tint.w=2.25f;
    }
    if(r.intact()){
        still.add(a.whole);still.add(a.frame);
    }else{
        size_t start=still.size();
        uint64_t mask=0;
        for(int j=0;j<8;j++){
            int bits=0;
            for(int i=0;i<8;i++)bits|=int(r.missing(8*j+i))<<i;
            if(!bits){still.add(a.row[j]);continue;}
            mask|=uint64_t(bits)<<(8*j);
            for(int i=0;i<8;i++){
                int k=j*8+i;
                if(!r.missing(k))still.add(a.section[k]);
                else looseLime(*this,out,k);
            }
        }
        if(std::abs(p.x-inner)<1.63f&&p.y>back-1.07f&&p.y<front+1.42f&&!big())
            for(auto i=start;i<still.size();i++)still[i].tint.w=2.15625f;
        out.lightingKey^=mask*0x9e3779b97f4a7c15ULL;
    }
    if(len2(p-darkroom::stand)>32.f*32.f)return;
    M table=pose(darkroom::stand,standYaw);
    if(r.bent<0){
        moving.add(a.rail,table);
        if(nearStudio())out.contact(darkroom::stand,.367f);
    }else if(time-r.bent<.316f){
        trolley::place(moving,scene->pieces[a.rail],table,trolley::spill(time-r.bent));
    }else{
        static const auto rest=trolley::spill(.316f);
        trolley::place(moving,scene->pieces[a.rail],table,rest);
    }
    if(r.taken<0||time-r.taken<.309f){
        V dim=propSize(Body::CameraBox);
        float full=.58f/dim.x;
        CameraLanding landed;
        if(r.bent>=0)landed=cameraLanding(*scene,dim*full,std::max(0.f,time-r.bent));
        float into=r.taken<0?0.f:smooth(.028f,.309f,time-r.taken);
        V at=mix(darkroom::stand+Z*landed.z,mouth(),into)+Z*(.097f*sinf(pi*into));
        // During auto-switch the visible body is still growing out of the
        // prior shell. Finish inside the shared pivot. A reach from further
        // out must carry the prop over the folded legs before it shrinks.
        if(into>.23f&&body==Body::CameraBox&&morphed==r.taken){
            float lift=.071f*smooth(.30f,.436f,len(xy(p-darkroom::stand)));
            at=mix(at,p+Z*(.079f*size+lift),smooth(.23f,.92f,into));
        }
        float scaleFactor=(1.f-into)*full;
        M mount=pose(at,standYaw-into*.607f)*rx(.341f*sinf(into*pi));
        if(landed.roll!=0)mount=mount*ry(landed.roll*(1.f-into));
        if(scaleFactor>.001f)scene->drawRig(moving,Body::CameraBox,mount*scale(scaleFactor),0,0,0,time,true);
    }
}
}
