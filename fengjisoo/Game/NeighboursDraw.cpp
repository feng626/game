#include "Play.hpp"
#include "NeighboursPaths.hpp"

namespace alley::neighbours {
namespace {
// Keep the smaller actors out of the particle and hero lists. Reject a
// whole group before deriving its articulated transforms or contact mark.
bool visible(const Camera& cam,V q,float radius,float distance){
    V d=q-cam.eye;
    if(len2(d)>distance*distance)return false;
    float t=dotp(d,cam.forward);
    if(t+radius<cam.nearZ||t-radius>cam.farZ)return false;
    float y=std::max(0.f,t)*cam.tangent;
    return fabsf(dotp(d,cam.right))<y*cam.aspect+1.8f*radius&&
           fabsf(dotp(d,cam.up))<y+1.46f*radius;
}

float foreground(const Game& g,const Camera& cam,V q,float radius){
    V ray=g.p+Z*(g.size*.34f)-cam.eye,d=q-cam.eye;
    float t=dotp(d,ray)/std::max(.01f,len2(ray));
    if(t>=1||t<0)return 1.f;
    float gap=radius+g.size*.51f;
    return len2(d-ray*t)<gap*gap?1.75f:1.f;
}

// Feet follow the actual grade. Body axes stay vertical on the steep
// market street, where rotating a standing figure with the road looks odd.
M grade(V point,float yaw){
    float slope=(ground(point.y+.04f)-ground(point.y-.04f))/.08f;
    return basis(X+Z*(slope*across(yaw).y),Y+Z*(slope*heading(yaw).y),Z);
}

void shopper(Draws& list,const Game& g,int i,M root,M roadPlane,V4 tint,bool detail){
    const auto& w=g.neighbours.foot[i];
    const Art& a=g.scene->neighbourArt;
    bool basket=lanes[i].guest==Guest::Basket;
    const auto& body=a.shopper[basket?0:1];
    float motion=smooth(.08f,1.05f,w.speed);
    float swing=sinf(w.stride),feet=cosf(w.stride);
    float breath=g.relaxed?0.f:.007f*sinf(g.time*2.6f+i);
    float rise=(.021f+.014f*w.settle)*motion*feet*feet;
    if(!detail){
        list.add(body.far,root*roadPlane*ry(.027f*motion*swing),tint);
        return;
    }
    M waist=root*trans(Z*(hip+rise+breath));
    M shoulders=waist*rz(.079f*swing*motion)*rx(-.117f*w.settle);
    list.add(body.torso,shoulders,tint);
    float nod=.083f*w.settle-.02f*motion*feet;
    list.add(body.head,shoulders*trans(Z*.591f)*rz(-w.look)*rx(nod),tint);
    for(float side:{-1.f,1.f}){
        float stride=motion*(.196f+.049f*w.settle);
        float step=(.106f+.084f*w.settle)*motion*std::max(0.f,feet*side);
        V socket=v(.108f*side,0,hip+rise+breath);
        V sole=pt(roadPlane,v(socket.x,stride*swing*side,step));
        list.add(a.trouser,root*basis(vec(roadPlane,X),vec(roadPlane,Y),(socket-sole)/hip,socket),tint);
        bool carry=basket&&side>0;
        float swingArm=-side*swing*motion*(carry?.216f:.41f);
        float wave=side<0?.89f*w.signal:.0f;
        M arm=shoulders*trans(shoulder(side))*ry(-side*(carry?.32f:.165f))*rx(swingArm+wave);
        list.add(body.arm,arm,tint);
        if(carry){
            V hand=pt(arm,v(0,.074f,-.433f));
            // The handle rotates in the hand. The bottom of the basket
            // trails the arm instead of tipping over with the shoulder.
            M bag=pose(hand,w.yaw)*scale(lanes[i].size);
            list.add(a.bag,bag*rx(-.104f*motion*sinf(w.stride-.62f)),tint);
        }
    }
}

void pet(Draws& list,const Game& g,int i,M floor,V4 tint,bool detail){
    const Walker& w=g.neighbours.foot[i];
    const bool dog=lanes[i].guest==Guest::Dog;
    const auto& animal=g.scene->neighbourArt.pet[dog?1:0];
    if(!detail){list.add(animal.far,floor,tint);return;}
    float walk=smooth(.05f,.74f,w.speed),cycle=w.stride;
    float wag=(g.relaxed?.48f:1.f)*(dog?.57f:.23f)*sinf(g.time*(dog?7.4f:2.65f)+i);
    float bound=.03f*walk*std::abs(cosf(cycle));
    float bob=.17f*(1-walk)*sinf(g.time*2.1f+.7f*i);
    M torso=floor*trans(Z*bound);
    list.add(animal.coat,torso,tint);
    list.add(animal.face,torso*trans(muzzle)*rz(-.58f*w.look)*rx(bob+.084f*w.settle),tint);
    list.add(animal.tail,torso*trans(tail)*rz(wag)*rx((dog?-.35f:.45f)*w.settle),tint);
    // Opposite paws pair off in a trot, then stretch into a bounding gait.
    for(float x:{-1.f,1.f})for(float y:{-1.f,1.f}){
        float phase=cycle+(x*y<0?pi:0.f)+w.settle*y*.81f;
        float step=walk*(.092f+.041f*w.settle)*sinf(phase);
        float lift=walk*std::max(.0f,cosf(phase))*.082f;
        V joint=v(x*.068f,y*.141f,paw+bound);
        V lower=v(0,-step,paw+bound-lift);
        list.add(animal.leg,floor*basis(X,Y,lower/paw,joint),tint);
    }
}

void passers(const Game& g,Shot& out,size_t limit){
    auto& list=out.moving;
    for(int i=0;i<walkers&&list.size()<limit;i++){
        const Walker& w=g.neighbours.foot[i];
        if(w.away)continue;
        const Walk& lane=lanes[i];
        const bool animal=lane.animal();
        V foot=lane.at(w.distance);
        if(len2(xy(foot-g.p))>42.f*42.f)continue;
        V centre=foot+Z*(animal?.28f:.81f)*lane.size;
        float extent=(animal?.65f:1.05f)*lane.size;
        if(!visible(out.cam,centre,extent,animal?25.f:36.f))continue;
        float range=len2(centre-out.cam.eye);
        if(range<.18f*extent*extent)continue;
        bool detail=range<(animal?11.f*11.f:16.f*16.f)&&list.size()+7<=limit;
        M root=pose(foot,w.yaw)*scale(lane.size);
        M floor=grade(foot,w.yaw);
        V4 tint={1,1,1,foreground(g,out.cam,centre,extent)};
        if(i==2||i==7)tint.xyz=v(.86f,.93f,1.04f);
        if(animal)pet(list,g,i,root*floor,tint,detail);
        else shopper(list,g,i,root,floor,tint,detail);
        if(detail)out.contact(foot+Z*.014f,animal?.25f:.314f);
    }
}

// Sweep a banked oval over clear paving, then descend to the original
// stone. Staggering the wing pairs avoids a single expanding particle fan.
V flight(const Flock& f,int group,int j,V stone,float lift,float clock){
    float a=1.94f*clock+1.32f*j;
    float spread=.86f+.094f*j;
    float drift=group==0?-.50f:group==3?29.5f:0.f;
    float x=drift+.48f*f.veer+spread*sinf(a);
    float y=stone.y+roosts[group].escape*(4.28f+1.42f*cosf(a));
    float h=2.75f+.311f*j+f.climb+.22f*sinf(2*a);
    float blend=smooth(0,1,lift);
    V p=mix(stone,v(x,y),blend);
    p.z=ground(p.y)+mix(roosts[group].z,h,blend*(2.f-blend));
    return p;
}

void flock(const Game& g,Shot& out,int group,size_t limit){
    const Roost& perch=roosts[group];
    const Flock& f=g.neighbours.birds[group];
    V base=perch.at();
    if(len2(xy(base-g.p))>41.f*41.f)return;
    if(!visible(out.cam,base,f.lift>0?10.f:1.12f,f.lift>0?40.f:21.f))return;
    constexpr V delta[]={{-.28f,-.23f,0},{.406f,.192f,0},{-.418f,.415f,0},{.104f,-.431f,0}};
    const Art& a=g.scene->neighbourArt;
    auto& list=out.moving;
    for(int j=0;j<brood&&list.size()<limit;j++){
        V q=base+delta[j];q.z=ground(q.y)+perch.z;
        float phase=f.lift-.052f*j;
        float lift=clamp(phase*1.192f);
        bool air=lift>.019f;
        float idle=group*1.45f+2.197f*j;
        float scale0=.947f+.071f*(j%3);
        V p=air?flight(f,group,j,q,lift,f.clock):q;
        // If a giant has already covered the roost when this district
        // wakes, do not make birds emerge from the inside of its mouth.
        float clearance=.59f*g.size+.21f;
        if(p.z>g.p.z-.42f&&p.z<g.p.z+g.size*.87f&&len2(xy(p-g.p))<clearance*clearance)
            continue;
        if(!air){
            if(!visible(out.cam,q+Z*.15f,.35f,21.f))continue;
            float peck=.5f+.5f*sinf(4.35f*g.time+idle);
            float angle=idle+.39f*sinf(g.time*1.2f+idle);
            M floor=pose(q,angle)*grade(q,angle)*scale(scale0);
            float bend=(g.relaxed?.19f:.46f)*peck*peck*peck*peck;
            list.add(a.rest,floor*rx(-bend),{1,1,1,foreground(g,out.cam,q,.36f)});
            if(len2(out.cam.eye-q)<9.f*9.f)out.contact(q+Z*.012f,.143f);
            continue;
        }
        if(!visible(out.cam,p,.55f,32.f))continue;
        float next=clamp((phase+f.rate*.027f)*1.192f);
        V dir=flight(f,group,j,q,next,f.clock+.027f)-p;
        float yaw=atan2f(dir.x,dir.y);
        float bank=.31f*sinf(1.94f*f.clock+1.32f*j)*smooth(.3f,.94f,lift);
        float pitch=.332f*f.rate*(1-smooth(.28f,.91f,lift));
        float open=smooth(.02f,.138f,lift);
        M root=pose(p,yaw)*scale(scale0)*trans(Z*.159f)*rx(pitch)*ry(bank)*trans(-Z*.159f);
        V4 tint={1,1,1,foreground(g,out.cam,p,.42f)};
        if(len2(p-out.cam.eye)>17.f*17.f||list.size()+3>limit){
            list.add(a.glide,root,tint);continue;
        }
        list.add(a.dove,root,tint);
        float beat=sinf(f.clock*(g.relaxed?16.4f:29.5f)+.729f*j);
        float flap=.196f+beat*open*(g.relaxed?.48f:.798f);
        for(int side=0;side<2;side++){
            float sign=side?1.f:-1.f;
            list.add(a.wing[side],root*trans(wingRoot(sign))*ry(-sign*flap),tint);
        }
    }
}

// Follow the kiosk's cutaway. Otherwise a hook and a strip of bamboo
// would float in front of the mouth when the lens passes inside the booth.
float boothTag(const Game& g,int id,const Camera& cam){
    V q=g.town[id].pos,half=g.scene->sites[id].half,focus=q+Z*half.z;
    V arm=g.p+Z*(g.size*.341f)-cam.eye;
    float reach=len(half)*1.93f+g.size*5.4f;
    if(g.streetTime<0||len2(focus-cam.eye)>reach*reach)return 1;
    float t=clamp(dotp(focus-cam.eye,arm)/std::max(.01f,len2(arm)));
    if(len(xy(cam.eye+t*arm-focus))>=len(xy(half))+.76f+.69f*g.size)return 1;
    float pad=g.size*.126f;
    if(half.z>.137f*g.size)for(float f:{0.f,.19f,.37f,.55f,.723f}){
        V eye=cam.eye+arm*f;
        if(eye.z>q.z-1.89f&&eye.z<q.z+half.z*2+1.224f+pad&&g.closeness(id,eye)<pad+.52f)
            return 3;
    }
    return 2;
}

void booths(const Game& g,Shot& out,size_t limit){
    const auto& a=g.scene->neighbourArt;
    auto& list=out.moving;
    for(int i=0;i<shutters;i++){
        int id=a.front[i].site;
        if(id<0||!supported(g.town[id]))continue;
        V q=g.town[id].pos+Z*1.79f;
        if(len2(xy(q-g.p))>45.f*45.f||!visible(out.cam,q,2.59f,36.f))continue;
        float side=a.front[i].side;
        const auto& b=g.neighbours.shops[i];
        float tag=boothTag(g,id,out.cam);
        const V4 tint={1,1,1,tag};
        M root=g.lotRoot(id);
        V eye=vec(simd_transpose(root),out.cam.eye-q);
        // The shutter sits outside the kettle but short of the old red
        // lantern. A separate side return faces the market's uphill view.
        auto blind=[&](M lintel,float drop){
            if(list.size()+2>limit)return;
            list.add(a.blind,lintel*scale(v(1,1,drop)),tint);
            list.add(a.rail,lintel*trans(-Z*drop),tint);
        };
        // Roof underside is 2.297. Embed even the fully rolled fabric
        // by 8 mm. The closing weight seats on the 1.156 counter.
        if(eye.y<.43f)blind(root*trans(v(-.213f,-1.297f,2.305f)),.165f+.922f*b.drop);
        if(eye.x*side>-.44f)
            blind(root*trans(v(1.57f*side,0,2.305f))*rz(.5f*pi*side)*scale(v(.838f,1,1)),
                  .216f+.87f*smooth(.09f,1,b.drop));
        if(list.size()>=limit)continue;
        float swing=g.relaxed?0.f:clamp(.052f*b.speed,-.195f,.195f);
        float light=.492f+.564f*g.docks.dusk;
        list.add(a.lamp,root*trans(v(1.698f*side,1.103f,2.31f))*rx(swing),
                 {light,light,light,tag});
    }
}
}

void draw(const Game& g,Shot& out){
    if(!g.neighbours.active||g.circuit.indoors()||out.backdrop!=Backdrop::Town)return;
    // Never crowd the last few hundred slots needed by player effects,
    // tickets, events and the existing lanterns. Distant actors use one
    // instance; no partially emitted people, wing pairs or weighted blinds.
    size_t limit=std::min(out.moving.size()+64,size_t(maxInstances-256));
    if(limit<=out.moving.size())return;
    passers(g,out,limit);
    for(int i=0;i<flocks;i++)flock(g,out,i,limit);
    booths(g,out,limit);
}
}

namespace alley {
void Game::drawNeighbours(Shot& out)const{::alley::neighbours::draw(*this,out);}
}
