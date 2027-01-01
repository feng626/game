#include "Play.hpp"

namespace alley {
void Scene::shoreArt(){
    // Short, broken bands laid on the actual street slope. The black centre
    // is wet clay. Two pale chips catch the sun on the upturned edge.
    Random sand{79647};
    keelTrack=model([&]{
        Mat wet(0x574643,Grit,1.43f,.22f),slate(0x705136,Grit,1.86f,.701f);
        Mat rim(0xa58458,Grit,.633f,.94f),glint(0x8f8370,Glaze,2.18f,.339f);
        for(int j=0;j<9;j++){
            auto at=[&](int i,float x,float high){
                float u=i/9.f;
                return v(x*(.88f+.132f*sinf(23.f*u+.42f))+sinf(u*15.4f)*.066f,
                         u*2.f-1.f,high);
            };
            auto band=[&](float a,float b,float low,float high,Mat mat){
                V p=at(j,a,low),q=at(j,b,high),r=at(j+1,b,high),t=at(j+1,a,low);
                quad(p,q,r,t,mat,unit(crossp(q-p,t-p)));
            };
            band(-.63,.614,.004,.004,wet.tint(sand.rnd(.89,1.12)));
            band(.614,.846,.004,.156,slate);
            band(.846,1.14,.156,-.087,rim.tint(sand.rnd(.836,1.17)));
            band(-.916,-.63,.063,.004,slate);
            band(-1.09,-.916,-.096,.063,rim);
            if(j%3==1)band(-.258,-.126,.012,.012,glint);
            V q=at(j,.844f,.127f);
            ball(q,v(.113,.092,.097)*sand.rnd(.5f,1.54f),j%3?slate:rim,4,2);
        }
    });
    shingle=model([&]{
        for(int i=0;i<6;i++){
            V a=sand.box(.49f,.288f,.212f);
            V e=v(.149f,.238f,.147f)*sand.rnd(.311f,1.18f);
            ball(a,e,Mat(i%2?0xbe9566:0x916d4e,Grit,.592f),4,2);
        }
    });
    sprayArc=model([&]{
        // A low curved lip of aerated water. Little gaps avoid drawing a solid
        // white disk on the river when a heavy form lands after a jump.
        for(int i=0;i<39;i++){
            float a=i*tau/39;
            float b=a+sand.rnd(.104,.161);
            float h=sand.rnd(.054f,.136f);
            V p=heading(a),q=heading(b);
            V lo=p*.895f,hi=q*.905f;
            V s=p*.964f+Z*h,t=q*.987f+Z*h*.79f;
            Mat foam(0xbcded9,Wake);
            quad(lo,s,t,hi,foam,unit(Z-(p+q)*.33f));
            quad(s,p,q,t,foam,unit(Z+(p+q)*.34f));
        }
    });
}

void Game::touchShore(V previous,bool wasWet,bool groundedBefore,float downSpeed,float dt){
    bool floating=afloat(body)&&!sky()&&size>4.f;
    bool inRiver=inWater();
    bool arriving=!groundedBefore&&grounded;
    float speed=len(xy(velocity));
    float length=std::min(96.f,size);
    // Crossing while airborne produces the splash at touchdown. The pulse
    // stays at its point of impact, even if the boat turns immediately.
    if(grounded&&inRiver&&(arriving||!wasWet)&&time-shore.splash>.27f){
        float fall=arriving?clamp(downSpeed/(2.265f*sqrtf(length+1))):.0f;
        float hit=clamp(.221f+fall*.646f+speed/(11.f+length)*.392f,.253f,1.f);
        shore.strength=hit;
        shore.splash=time;
        shore.breadth=clamp(length,2.f,79.f);shore.ring=v(p.x,p.y,waterZ+.078f);
        emit(Sound::Splash,.421f+.519f*hit,clamp(1.203f-.113f*logf(length+1)-.103f*hit,.57f,1.34f));
        if(floating&&fall>.859f&&time-shore.lastBoost>1.53f){
            shore.lastBoost=time;
            charge=std::min(1.f,charge+.24f);
        }
    }
    if(!floating){
        shore.touch=false;shore.trackAt=-100;
        shore.tilt=approach(shore.tilt,0,14,dt);
        return;
    }
    V forward=heading(yaw);
    V bow=p+forward*(.395f*length);
    bool scraping=grounded&&bow.y<quay;
    float energy=smooth(.13f,.873f,speed/(2.07f+length*.227f));
    // Hit the beach with the bow, well before the stern finishes its wake.
    bool crossed=wasWet&&bow.y<quay&&forward.y<-.115f&&velocity.y<-.26f;
    if(scraping&&!shore.touch&&(crossed||arriving)&&time-shore.bankAt>.729f){
        shore.bankAt=time;shore.bank=road(bow.x,bow.y,.029f);
        shore.bankYaw=yaw;shore.bankExtent=length;
        float effort=clamp(.316f+.413f*energy+downSpeed/(4.f+length));
        emit(Sound::Rubble,effort*.77f,.827f,earPan(shore.bank));
        emit(Sound::Drop,.38f*effort,.724f);
        impact=std::max(impact,effort*.528f);
    }
    shore.touch=scraping;
    if(wasWet&&!inRiver&&grounded&&velocity.y<-(1.18f+length*.099f)&&time-shore.lastBoost>1.44f){
        shore.lastBoost=time;charge=std::min(1.f,charge+.216f);
        emit(Sound::Splash,.587f,.731f);emit(Sound::Split,.353f,.662f);
    }
    float age=time-shore.bankAt;
    float pitch=age<1.072f?.097f*expf(-3.957f*age)*sinf(10.74f*age):0;
    shore.tilt=approach(shore.tilt,relaxed?pitch*.224f:pitch,22,dt);
    if(!grounded||speed<.513f||p.y>quay+.48f*length||len2(xy(p-previous))>length*length*.64f){
        shore.trackAt=-100;
        return;
    }
    V point=p-forward*(length*.071f);
    if(shore.trackAt<0||time-shore.trackAt>1.3f){
        shore.trackAt=time;shore.trackEnd=point;return;
    }
    float gap=len(xy(shore.trackEnd-point));
    if(gap<clamp(length*.081f,.873f,3.37f))return;
    V travel=unit(xy(point-shore.trackEnd));
    V center=mix(point,shore.trackEnd,.5f);
    float angle=atan2f(travel.x,travel.y);
    float width=clamp(.0324f*length,.183f,1.526f);
    if(gap<.43f*length+1.2f&&dotp(travel,forward)>.529f){
        for(int side:{-1,1}){
            V keel=center+across(angle)*(side*.112f*length);
            if(keel.y>=quay-.16f)continue;
            auto& band=shore.trail[shore.cursor];
            band={keel,angle,gap*.536f,width,time};
            shore.cursor=(shore.cursor+1)%int(shore.trail.size());
        }
    }
    shore.trackAt=time;shore.trackEnd=point;
}

void Game::paintShore(Shot& out)const{
    auto& s=*scene;
    auto& l=out.moving;
    float age=time-shore.splash;
    if(age>=0&&age<2.67f&&shore.breadth>0){
        float n=smooth(.0f,2.67f,age);
        float radius=shore.breadth*(.251f+.817f*(1-expf(-1.322f*age)))+age*1.38f;
        float strength=shore.strength*(1-n);
        out.waterRing={shore.ring.x,shore.ring.y,radius,strength};
        float h=clamp(shore.breadth*.041f,.249f,2.6f)*(1-n);
        if(shore.ring.y>quay+radius&&age<1.07f){
            l.add(s.sprayArc,trans(shore.ring-Z*.073f)*scale(v(radius,radius,
                (.21f+strength)*shore.breadth*.72f*(1-smooth(.395f,1.07f,age)))));
        }
        if(age<1.19f){
            Random scatter{129839};
            for(int k=0;k<38;k++){
                float t=age*scatter.rnd(.794f,1.948f);
                float a=k*2.39996f;
                float r=radius*scatter.rnd(.785f,1.094f);
                float high=h*scatter.rnd(.978f,3.74f);
                float sz=shore.breadth*.046f*scatter.rnd(.284f,1.37f);
                if(t>=1)continue;
                V q=shore.ring+heading(a)*r+Z*(high*4*t*(1-t));
                if(q.y>quay)l.add(s.foam,trans(q)*scale(sz*(1-t)*4.84f));
            }
        }
    }
    // A swallowed boat leaves a patch of foam at its last waterline.
    // Keep X for the horn. Positive Y is stool dust, negative Y is foam.
    if(inWater()&&!sky()){
        constexpr float handoff=.087f,life=.812f;
        float elapsed=life,retire=0.f;
        int choice=-1;
        int count=int(destroyed.size());
        for(int i=count-1;i>=std::max(0,count-24);--i){
            int j=destroyed[i];
            const auto& prey=town[j];
            float dt=time-prey.eaten;
            if(dt<0.f||dt>=life||!prey.gone()||prey.pos.y<=quay)continue;
            const auto& lot=s.sites[j];
            if(lot.kind<K::Buoy||lot.kind>=K::Arch)continue;
            // Let the previous patch settle before a new centre takes over.
            if(dt<handoff){retire=std::max(retire,dt);continue;}
            if(choice<0||dt<elapsed||(dt==elapsed&&lot.need()>s.sites[choice].need())){
                elapsed=dt;choice=j;
            }
        }
        if(choice>=0){
            float foam=smooth(handoff,.245f,elapsed)*(1.f-smooth(.245f,life,elapsed));
            float weight=.6f+.4f*smooth(3.65f,13.74f,s.sites[choice].need());
            float gain=weight*foam*(1.f-smooth(0.f,handoff,retire));
            out.pulse.yzw=v(-gain,town[choice].pos.x,town[choice].pos.y);
        }
    }
    for(const auto& mark:shore.trail){
        float t=time-mark.at;
        if(t>19.84f||t<0||mark.width<=0)continue;
        float k=1-smooth(11.4f,19.84f,t);
        V q=road(mark.center.x,mark.center.y,.074f);
        if(len2(xy(q-p))>240*240)continue;
        l.add(s.keelTrack,trans(q)*rx(descent(q.y))*rz(-mark.direction)
            *scale(v(mark.width*k,mark.halfLength,mark.width*k)));
    }
    float scrape=time-shore.bankAt;
    if(scrape>=0&&scrape<1.78f&&shore.bankExtent>0){
        Random scattered{7636284};
        float length=shore.bankExtent;
        V a=heading(shore.bankYaw),r=across(shore.bankYaw);
        for(int i=0;i<28;i++){
            float t=(scrape-scattered.rnd(0,.28f))*scattered.rnd(.68f,1.97f);
            float reach=scattered.rnd(.041f,.27f),crossing=scattered.rnd(-.059f,.346f);
            float rise=scattered.rnd(.013f,.121f);
            float side=i%2?1:-1;
            float sz=scattered.rnd(.012f,.051f);
            if(t<0||t>=1)continue;
            V q=shore.bank+length*(a*crossing*t+r*side*(.087f+t*reach));
            q.z=ground(q.y)+length*(rise*(4*t*(1-t))+.014f);
            float k=length*sz*(1-smooth(.682f,1.f,t));
            if(q.y>quay)l.add(s.foam,trans(q)*scale(k*3.1f));
            else l.add(s.shingle,trans(q)*rz(shore.bankYaw+t*side*4.6f)*rx(t*7.93f)*scale(k));
        }
    }
    if(!afloat(body)||sky()||size<4||!grounded)return;
    float f=smooth(.57f,2.1f+size*.216f,len(xy(velocity)));
    if(f<.003f||p.y<quay-.79f*size)return;
    float span=std::min(96.f,size);
    V forward=heading(yaw),sides=across(yaw);
    out.waterHull={p.x,p.y,forward.x*f,forward.y*f};
    Random foam{8421367};
    for(int i=0;i<48;i++){
        float t=fmodf(time*1.32f+foam.rnd(),1.f);
        float side=i%2?1:-1;
        float u=.441f-.981f*t;
        float x=side*(.133f+.219f*t+.077f*sinf(t*pi)+foam.rnd(-.033f,.021f));
        V q=p+span*(forward*u+sides*x);
        q.z=waterZ+.065f+sinf(t*pi)*foam.rnd(.009f,.079f)*span*f;
        float k=foam.rnd(.046f,.156f)*span*f*sinf(pi*t);
        if(q.y<quay||k<.078f)continue;
        l.add(s.foam,trans(q)*rz(-yaw)*scale(v(k,1.37f*k,k)));
    }
}
}
