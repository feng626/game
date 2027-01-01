#include "Play.hpp"
#include "ChipHull.hpp"
#include "LooseBoard.hpp"
#include "ShopFlakes.hpp"

namespace alley {
namespace {
// Two of the original flecks are thick enough to skip once. Their flight
// clock is analytical, so a frame drawn twice cannot advance a bounce.
struct Skip {
    float air,after,slide,hop,flat;
    Skip(V start,V speed,float age,Break material){
        const float gravity=9.81f;
        float up=speed.z-speed.y*tanf(descent(start.y));
        float z=fracture::bed(start);
        float impact=sqrtf(up*up+2*gravity*std::max(0.f,start.z-z));
        float t=(up+impact)/gravity;
        // A slat can cross the lip of the kerb in this short throw.
        V foot=start+xy(speed)*t;
        float rise=fracture::bed(foot)-z;
        if(fabsf(rise-t*(speed.z-up))>.003f){
            up=speed.z-rise/std::max(.001f,t);
            impact=sqrtf(up*up+2*gravity*std::max(0.f,start.z-z));
            t=(up+impact)/gravity;
        }
        air=std::min(age,t);
        after=age-air;
        bool metal=material==Break::Steel;
        float rebound=metal?.243f:material==Break::Timber?.281f:material==Break::Clay?.173f:.129f;
        float duration=std::min(.153f,2*rebound*impact/gravity);
        hop=.5f*gravity*after*std::max(0.f,duration-after);
        float stop=duration+(metal?.12f:.064f);
        float slip=std::min(stop,after);
        slide=(metal?.67f:.44f)*slip*(1-.5f*slip/stop);
        flat=smooth(0.f,stop,after);
    }
};

// Support the visible tips of the selected flake, including the back of a
// bent metal tab. The stone model is an eight-corner, twelve-triangle chip.
float footHeight(const Scene& scene,Break material,V p,const M& shape){
    float z=-1.e8f;
    auto rest=[&](V tip){
        V arm=vec(shape,tip);
        z=std::max(z,fracture::bed(p+arm)-arm.z);
    };
    if(material==Break::Stone){
        const auto& mesh=scene.meshes[scene.flakes[int(material)]];
        for(uint32_t i=mesh.start;i<mesh.start+mesh.count;i++){
            const auto& t=scene.vertices[scene.indices[i]].p;
            rest(v(t.x,t.y,t.z));
        }
    }else{
        const auto& stock=shavings::profile(material);
        for(int i=0;i<stock.n;i++){
            rest(stock.shell[i]);
            rest(stock.shell[i]-Z*stock.thickness);
        }
    }
    return z;
}

// The wedges turn back towards the teeth. Juice escaping between them
// keeps the old velocity instead, beads up in flight and spreads out at
// the first pavement contact. Two bursts, five beads each, no particle pool.
void juice(const Game& g,Draws& list,const BiteFeel::Jet& jet){
    const float age=g.time-jet.born;
    if(age<.023f||age>1.24f||jet.radius<=0)return;
    const float r=jet.radius;
    if(len2(g.camera.eye-jet.start)>r*r*16500.f)return;
    V axis=unit(xy(jet.normal));
    if(len2(axis)<.5f)axis=Y;
    V side=crossp(axis,Z);
    const float speed=sqrtf(r*9.81f);
    const auto& scene=*g.scene;
    for(int i=0;i<5;++i){
        float delay=.023f+.011f*i,t=age-delay;
        if(t<=0)break;
        float d=(i&1)?-1.f:1.f;
        V origin=jet.start+r*(side*(d*.107f)+Z*(.013f*i))+
                 jet.velocity*(delay*(1.f-delay/.224f));
        V v0=jet.velocity*.29f+speed*(side*(d*(.61f+.194f*i))+
             axis*(.42f-.096f*i)+Z*(.79f+.311f*(i%3)));
        float rise=v0.z-v0.y*tanf(descent(origin.y));
        float ground0=fracture::bed(origin);
        float impact=(rise+sqrtf(rise*rise+19.62f*std::max(.0f,origin.z-ground0)))/9.81f;
        // Let the first slope estimate choose a landing strip. Re-solve
        // once across a kerb instead of sliding a stain after it lands.
        V end=origin+v0*impact;
        float height=fracture::bed(end);
        impact=(v0.z+sqrtf(std::max(0.f,v0.z*v0.z+19.62f*(origin.z-height))))/9.81f;
        impact=std::max(.0f,impact);
        float flight=std::min(t,impact),wet=t-flight;
        if(wet>.627f)continue;
        V pos=origin+v0*flight-Z*(4.905f*flight*flight);
        float z=fracture::bed(pos);
        float depth=dotp(pos-g.camera.eye,g.camera.forward);
        float gauge=r*(.119f-.011f*i)*smooth(.0f,.026f,t)*smooth(1.87f*r,4.62f*r,depth);
        if(gauge<.0005f)continue;
        V4 tint=jet.red?V4{1.11f,.294f,.781f,1}:V4{1.f,.842f,.611f,1};
        if(t<impact){
            if(pos.z<z-.01f)continue;
            V velocity=v0-Z*9.81f*t,dir=unit(velocity);
            if(len2(dir)<.5f)dir=Z;
            float shape=1.f+.81f*smooth(.31f,1.54f,len(velocity)/speed);
            float width=gauge/sqrtf(shape);
            pos.z=std::max(pos.z,z+width*.61f);
            list.add(scene.biteDrop,along(pos-dir*.5f,pos+dir*.5f)*
                     scale(v(width,width,gauge*shape)),tint);
        }else{
            float spread=(1.f+1.836f*smooth(0,.073f,wet))*(1-smooth(.264f,.627f,wet));
            if(spread<.094f)continue;
            pos.z=z+.00091f;
            M bed=trans(pos)*rx(descent(pos.y))*rz(atan2f(v0.y,v0.x));
            float k=spread*gauge;
            list.add(scene.biteDrip,bed*scale(v(k,.637f*k,k*.75f)),tint);
        }
    }
}

// Two shavings fly off the meeting line of a newly acquired shell.
// Their timing follows the exact release of the axle or the ship's rig.
// Changing pages in the album and returning to a save cannot fire them.
void unfold(const Game& g,Draws& list){
    if(!g.hasMotion||g.shellChange<0||g.prior==g.body)return;
    float t=g.time-g.shellChange;
    if(t<.06f||t>1.08f)return;
    const bool home=g.body==Body::Workshop&&g.prior==Body::Coach&&g.brokenShop()&&
                    fabsf(g.town[g.scene->shopID].eaten-g.shellChange)<.001f;
    const bool bus=g.body==Body::Toy&&g.busTime==g.shellChange&&g.morphed<g.busTime;
    const float seam=home?.353f+.77f*.39f:bus?.239f:.54f*.39f;
    float delay=t-seam;
    if(delay<-.094f||delay>.429f)return;
    float width=home?.632f:g.body==Body::Coach||g.body==Body::Tram?.432f:.489f;
    M root=pose(g.p,g.yaw)*scale(g.size);
    for(int d:{-1,1}){
        float u=clamp((delay+.094f-(d>0?.048f:0.f))/(home?.472f:.408f));
        float curl=smooth(.0f,.25f,u)*(1-smooth(.454f,.998f,u));
        if(curl<.016f)continue;
        float radius=width*(.54f+.78f*smooth(.0f,.882f,u));
        float raise=.113f+(home?.47f:.296f)*u+.027f*d;
        float angle=-pi*.5f+d*(.46f+2.318f*smooth(.0f,.989f,u));
        float extent=radius*curl;
        M strip=root*trans(Z*raise)*rz(angle)*trans(X*radius)*rx(d*.214f)*
                scale(v(extent,extent,.84f*extent))*trans(-X);
        list.add(g.scene->biteStreak,strip,d>0?V4{1.14f,1.04f,.948f,1}:V4{.774f,1.147f,1.92f,1});
    }
}
}
// Only a cut at the lips ejected these fibres. Keep the two latest origins
// so that the first puff can drift out of the second bite. The visual seed
// never advances the food, vehicle, sound or decoration random sequences.
void Game::breakSurface(V at,Break material,float width){
    if(relaxed||size>10.5f||width<.112f||material==Break::Foam)return;
    V towards=unit(xy(p-at));
    if(len2(towards)<.5f)towards=-heading(yaw);
    towards=unit(towards-heading(yaw)*.258f);
    V grain=O;
    // Sample the cut once. The next bite may move the parent or change focus.
    int remaining=32;
    for(auto it=chips.rbegin();it!=chips.rend()&&remaining>0;++it,--remaining){
        if(!it->hull||it->age>=0||it->site!=focusID||it->surface!=material||
           len2(it->hull->hit-at)>1.e-8f)continue;
        grain=it->hull->grain;
        // A brass fastener flakes like metal even on a wooden box. The
        // attached board keeps its original mass, sound and damage type.
        switch(it->hull->skin){
            case BrightMetal:case WornSteel:material=Break::Steel;break;
            case Timber:case Boards:case Bark:material=Break::Timber;break;
            case Glaze:material=Break::Clay;break;
            case Paving:case Brick:material=Break::Stone;break;
            default:break;
        }
        V face=unit(xy(it->hull->outward));
        if(dotp(face,towards)>0)towards=unit(mix(towards,face,.51f));
        break;
    }
    if(material==Break::Timber&&len2(grain)<.5f){
        if(!joinery.chips.empty()&&joinery.chips.back().born==time){
            const auto& chip=joinery.chips.back();
            if(len2(pt(chip.origin,chip.shape->bounds.center())-at)<1.e-8f)
                grain=joinery.knock==time?unit(vec(chip.origin,Z)):X;
        }
        // Also recover the current long axis on a second bite of a loose board.
        if(len2(grain)<.5f&&at.y>0){
            float best=.89f*.89f;
            for(const auto& d:debris){
                if(!d.board||d.mesh<0||(d.age!=0&&d.taken!=d.age))continue;
                float distance=len2(d.p-at);
                if(distance>=best)continue;
                best=distance;
                grain=unit(vec(boardPose(*this,d,mouth()),X));
            }
        }
    }
    if(len2(grain)<.5f)grain=v(towards.y,-towards.x);
    // A marble or falling roof can strike a second object on the same
    // tick as the mouth. Merge only puffs on the very same patch.
    float patch=std::max(.023f,.108f*std::min(width,sprays[0].span));
    if(time-sprays[0].born>stepTime*.51f||len2(at-sprays[0].origin)>patch*patch)
        sprays[1]=sprays[0];
    sprays[0]={at,towards,time,clamp(width,.15f,3.28f),material,
               383421u+uint32_t(bites)*36787u+uint32_t(swallowed)*66491u,grain};
}

void Game::drawSprays(Shot& out)const{
    out.biteLight={};out.biteAir={};
    if(relaxed)return;
    unfold(*this,out.moving);
    for(const auto& jet:feeling.jets)juice(*this,out.moving,jet);
    for(int j=0;j<2;j++){
        const auto& e=sprays[j];
        float age=time-e.born;
        if(age<0.f||age>=.878f||e.span<=0.f)continue;
        float q=e.span,root=sqrtf(q),life=.297f+.307f*root;
        if(age>=life)continue;
        float depth=dotp(camera.forward,e.origin-camera.eye);
        if(depth<q*.149f||depth>q*24.f+2.8f)continue;
        float u=age/life;
        V side=v(e.outward.y,-e.outward.x);
        bool steel=e.material==Break::Steel,leaf=e.material==Break::Foliage;
        bool wood=e.material==Break::Timber,juice=e.material==Break::Juicy;
        bool stone=e.material==Break::Stone;
        // The cone follows the cut, never the camera. It expands much
        // sooner than it fades. Wet fruit and sheet metal shed no dust.
        if(!steel&&!juice){
            float radius=q*(.138f+.498f*smooth(0,.77f,u));
            V drift=Z*(.056f+.31f*u-.113f*u*u)+e.outward*(.096f+.262f*u);
            drift+=side*((e.seed%2?1.f:-1.f)*.187f*u);
            V center=e.origin+drift*q;
            float fade=smooth(0,.094f,u)*(1-smooth(.183f,1.f,u));
            fade*=smooth(.44f,1.26f,len(camera.eye-center)/radius);
            out.biteAir[j]=w4(center,radius);
            out.biteLight[j]=(stone?.164f:leaf?.084f:wood?.117f:.161f)*fade;
        }
        // Narrow end-grain splinters, dull metal coils, pips and clods
        // separate at the impact point before the larger chunks roll over.
        float plane=len(xy(e.grain));
        float direction=plane>.01f?atan2f(e.grain.y,e.grain.x):atan2f(side.y,side.x);
        float rake=-atan2f(e.grain.z,std::max(.001f,plane));
        Random r{e.seed};
        int count=wood||leaf?12:steel?5:8;
        for(int i=0;i<count;i++){
            float delay=root*r.rnd(.0f,.048f),t=age-delay;
            float span=root*r.rnd(.25f,.57f);
            float twitch=r.rnd(0,tau);
            float spin=r.rnd(-19,19)/root;
            float drift=r.rnd(.28f,1.41f);
            float along=r.rnd(.09f,1.21f);
            float kick=r.rnd(.51f,1.94f);
            float scale0=r.rnd(.65f,1.11f);
            bool solid=(i==0||i==3)&&!leaf&&!juice;
            span=solid?life-delay:std::min(span,life-delay);
            if(t<0||t>=span)continue;
            float fade=1-smooth(solid?.71f:.416f,1.f,t/span);
            V dir=side*((i%2?1.f:-1.f)*drift)+e.outward*along;
            if(solid){
                V speed=(dir*(steel?.54f:wood?.69f:.59f)+Z*kick*(stone?.38f:wood?.64f:.49f))*root;
                Skip motion(e.origin,speed,t,e.material);
                V center=e.origin+speed*motion.air+xy(speed)*motion.slide;
                center.z-=4.905f*motion.air*motion.air;
                fade*=smooth(.26f,.55f,dotp(center-camera.eye,camera.forward)/q);
                float k=scale0*q*fade;
                if(k<.017f)continue;
                float tilt=rake+spin*motion.air*.66f;
                float roll=twitch+spin*motion.air*.83f;
                tilt-=remainderf(tilt,pi)*motion.flat;
                roll-=remainderf(roll,pi)*motion.flat;
                V dims=wood?v(.662f,.699f,.55f):steel?v(.618f,.429f,.838f):
                       stone?v(.468f,.398f,.352f):v(.599f,.509f,.681f);
                float angle=direction+spin*.48f*(motion.air+motion.slide);
                M shape=rx(descent(center.y)*motion.flat)*rz(angle)*ry(tilt)*rx(roll)*scale(dims*k);
                if(motion.after>0||center.z<ground(center.y)+.14f+.088f*k){
                    float seat=footHeight(*scene,e.material,center,shape);
                    center.z=motion.after>0?seat+motion.hop:std::max(center.z,seat);
                }
                out.moving.add(scene->flakes[int(e.material)],trans(center)*shape);
                continue;
            }
            V center=e.origin+(dir+Z*kick)*(root*t)+Z*(-4.905f*t*t);
            if(center.z<floor(center)+.006f*q)continue;
            fade*=smooth(.26f,.55f,dotp(center-camera.eye,camera.forward)/q);
            float k=scale0*q*fade;
            if(k<.017f)continue;
            int mesh=scene->fx[steel?Pin:juice?Crumb:Chip];
            V dims=v(1.45f,.868f,.767f);
            if(steel)dims=v(3.47f,1.06f,1.58f);
            else if(juice)dims=v(1.58f,1.28f,.91f);
            else if(leaf&&i%3==1){mesh=scene->fx[LeafBit];dims=v(.734f,.542f,1);}
            else if(!wood&&!leaf){mesh=scene->flakes[int(e.material)];dims=v(.269f,.235f,.21f);}
            float yaw0=wood?direction+.063f*(twitch-pi):twitch;
            M local=rz(yaw0+t*spin)*ry((wood?rake:0.f)+t*spin*1.176f)*rx(twitch);
            out.moving.add(mesh,trans(center)*local*scale(dims*k));
        }
    }
}
}
