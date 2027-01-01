#include "Play.hpp"
#include "NeighboursPaths.hpp"

namespace alley::neighbours {
namespace {
// The fall of a beam can be well behind the current bite. Capture each
// origin once. Several pieces landing on the same tile share one ripple.
void ring(State& s,V point,float time,float reach){
    for(auto& w:s.waves)if(fabsf(time-w.stamp)<.105f&&len2(point-w.origin)<1.f){
        w.reach=std::max(w.reach,reach);
        return;
    }
    s.waves[s.cursor++%s.waves.size()]={point,time,reach};
}

void listen(const Game& g,State& s){
    // Sample the cooldown edge at input frequency. Holding B can't re-arm
    // it on each frame. A camera shutter carries less far than a bus horn.
    if(g.hornLock>s.lock+.02f&&g.isBus()&&g.hornLock>.7f&&!g.onGallery()){
        float reach=g.body==Body::CameraBox&&g.studio.taken>=0?4.5f:
                    std::min(23.f,9.8f+g.size*1.31f);
        ring(s,g.p,g.time,reach);
    }
    s.lock=g.hornLock;
    if(g.time-s.sampled<.032f)return;
    const float before=s.sampled;
    s.sampled=g.time;
    // The two short calls of the actual 07 as it presents the first fare.
    const int bus=g.scene->busID;
    if(g.streetTime>=0&&bus>=0&&!g.afterBarrier()&&!g.reelRun&&
       !g.has(Body::Coach)&&!g.gone(bus)&&g.route07.issued<0){
        for(float t:{.683f,.981f}){
            float stamp=g.streetTime+t;
            if(stamp>before&&stamp<=g.time)ring(s,g.town[bus].pos,stamp,5.7f);
        }
    }
    for(const auto& chips:g.sprays)if(chips.born>before&&chips.span>.18f)
        ring(s,chips.origin,chips.born,1.8f+1.42f*chips.span);
    int quota=8;
    for(auto it=g.destroyed.rbegin();it!=g.destroyed.rend()&&quota>0;++it,--quota){
        const auto& a=g.town[*it];
        if(a.eaten<=before)break;
        const auto& lot=g.scene->sites[*it];
        if(lot.need()<.8f)continue;
        ring(s,a.pos,a.eaten,std::min(18.f,2.6f+len(lot.half)*1.54f));
    }
    for(const auto& b:g.rubble){
        if(b.impact<0||b.energy<1.26f||b.meal>=0)continue;
        float age=b.age-b.impact;
        if(age<0||age>=g.time-before)continue;
        ring(s,b.impactPoint,g.time-age,clamp(2.2f+1.5f*b.radius+.59f*b.energy,3.f,15.f));
    }
}

struct Street {
    const Game& g;
    V centre,travel;
    float invTravel,scale;
    // Retain only the few airborne structural members about to meet
    // street level. A sleeping beam can block a footpath, never ring it.
    struct Drop {const masonry::Block* block; V lead;};
    std::array<Drop,4> falling;
    int count=0;
    explicit Street(const Game& game):g(game){
        scale=std::min(24.f,g.size);
        centre=g.p+heading(g.yaw)*(.125f*scale);
        travel=xy(g.velocity)*.52f;
        if(len2(travel)>49)travel=unit(travel)*7.f;
        invTravel=1.f/std::max(.0001f,len2(travel));
        for(const auto& b:g.rubble){
            if(b.meal>=0||b.hanging()||b.radius<.31f||b.age>=b.ttl-.66f||
               b.center.z-ground(b.center.y)>b.radius+4.6f||len2(xy(b.center-g.p))>45.f*45.f)continue;
            V lead=b.speed.z<-.41f?b.speed*.32f:O;
            falling[count++]={&b,lead};
            if(count==int(falling.size()))break;
        }
    }
    bool danger(V q,float buffer,V& cause)const{
        // Sound spreads across the slope from the struck surface, not
        // from wherever the player has driven in the meantime.
        V soon=centre+travel*clamp(dotp(q-centre,travel)*invTravel);
        float limit=buffer+.95f*scale;
        if(len2(xy(q-soon))<limit*limit&&fabsf(centre.z-q.z)<3.f+.49f*scale){
            cause=soon;
            return true;
        }
        for(int i=0;i<count;i++){
            const auto& d=falling[i];
            if(d.lead.z==0)continue;
            float reach=d.block->radius+1.84f;
            V predicted=d.block->center+d.lead;
            if(len2(q-predicted)>reach*reach)continue;
            V near=d.block->closest(q-d.lead)+d.lead;
            if(len2(q-near)<3.39f){cause=predicted;return true;}
        }
        for(const auto& w:g.neighbours.waves){
            float age=g.time-w.stamp;
            if(age<0||age>1.1f)continue;
            float d=len2(q-w.origin);
            if(d>w.reach*w.reach)continue;
            float elapsed=age-sqrtf(d)/26.f;
            if(elapsed<0||elapsed>.103f)continue;
            cause=w.origin;
            return true;
        }
        return false;
    }
    bool covered(V q)const{
        float radius=.67f*scale+.365f;
        return fabsf(q.z-centre.z)<1.81f+.34f*scale&&len2(xy(q-centre))<radius*radius;
    }
    bool blocked(V q,bool animal)const{
        V torso=q+Z*(animal?.25f:.68f);
        for(int i=0;i<count;i++){
            const auto& b=*falling[i].block;
            float span=b.radius+1.f;
            if(len2(torso-b.center)>=span*span)continue;
            if(len2(torso-b.closest(torso))<(animal?.084f:.17f))return true;
            V shin=q+Z*.168f;
            if(!animal&&len2(shin-b.closest(shin))<.086f)return true;
        }
        return false;
    }
};

// The car/post shuttles turn well before the centre of the junction.
// Only 07 enters this stripe. Reserve the whole walk including the
// acceleration from rest. Never change its offset, stops or ticket times.
bool clearCrossing(const Game& g){
    const int j=g.scene->busID;
    if(j<0||g.gone(j))return true;
    const auto& bus=g.town[j];
    const float dx=bus.pos.x-lanes[0].lane;
    const float gap=fabsf(dx)-g.scene->sites[j].half.y-.44f;
    if(gap<=0)return false;
    // Away on the straight: even at full boost the next turn is beyond
    // the reservation. Facing us: assume an immediate start from rest.
    if(dx*sinf(bus.yaw)>.75f*fabsf(dx))return true;
    return gap>3.35f*4.60f;
}

void walk(const Street& scene,int i,Walker& w,float dt){
    const auto& g=scene.g;
    const Walk& lane=lanes[i];
    const bool pet=lane.animal();
    const float end=lane.length(),a=lane.first(),b=lane.second();
    V q=lane.at(w.distance);
    if(len2(xy(q-g.p))>45.f*45.f){
        // 07 continues on its live clock. Never resume an old frozen
        // crossing in the middle of what may now be an occupied lane.
        if(i==0&&w.distance>a&&w.distance<b)w.distance=w.direction>0?b:a;
        w.wait=w.speed=w.alarm=w.settle=w.signal=0;
        w.waiting=w.away=false;
        return;
    }
    bool crossing=i==0&&w.distance>a&&w.distance<b;
    V cause=O;
    bool alarm=scene.danger(q,pet?2.04f:1.67f,cause);
    if(alarm){
        if(w.alarm<=0){
            // Once on the zebra crossing, finish towards the far kerb.
            // A frightened pedestrian never reverses into a bus lane.
            if(i==0&&!crossing)w.direction=w.distance<=a?-1:1;
            else if(i!=0){
                V forward=lane.at(std::min(end,w.distance+.69f));
                V back=lane.at(std::max(0.f,w.distance-.69f));
                w.direction=len2(forward-cause)>len2(back-cause)?1:-1;
            }
            w.wait=0;
        }
        w.alarm=pet?2.62f:2.17f;
    }else w.alarm=std::max(0.f,w.alarm-dt);
    // Lost behind a very large silhouette: stay out of sight until it has
    // passed. There is no swallow, impact effect or gameplay pickup.
    if(scene.covered(q)||scene.blocked(q,pet))w.away=true;
    else if(w.alarm<=0)w.away=false;
    w.settle=approach(w.settle,w.alarm>0?1.f:0.f,w.alarm>0?15.f:3.3f,dt);
    w.wait=std::max(0.f,w.wait-dt);
    bool atEnd=w.direction>0?w.distance>=end:w.distance<=0;
    if(atEnd&&w.alarm<=0&&w.wait<=0){
        w.direction=-w.direction;
        w.wait=.31f;
        atEnd=false;
    }
    bool stop=atEnd||w.wait>0;
    // A resting beam is still real scenery. Pause short of it rather
    // than walking through the timber. Keep the actual bus lane clear.
    if(!stop&&!crossing&&!w.away&&scene.count>0){
        V ahead=lane.at(clamp(w.distance+w.direction*.48f,0,end));
        if(scene.blocked(ahead,pet))stop=true;
    }
    bool entering=i==0&&!crossing&&((w.direction>0&&w.distance<=a)||(w.direction<0&&w.distance>=b));
    float gate=w.direction>0?a:b;
    w.waiting=entering&&fabsf(w.distance-gate)<.002f&&!clearCrossing(g);
    if(i==0)w.signal=approach(w.signal,w.waiting?1.f:0.f,7.f,dt);
    stop=stop||w.waiting;
    float pace=mix(lane.pace,pet?3.92f:3.07f,w.settle);
    if(crossing)pace=std::max(2.12f,pace);
    w.speed=approach(w.speed,stop?0.f:pace,stop?21.f:13.f,dt);
    float dest=stop?w.distance:clamp(w.distance+w.direction*w.speed*dt,0,end);
    if(entering&&w.direction*(dest-gate)>0&&!clearCrossing(g))dest=gate;
    float step=fabsf(dest-w.distance);
    w.stride=wrap(w.stride+step*(pet?10.6f:5.06f)/lane.size);
    if(step>0&&(dest<=0||dest>=end))w.wait=1.21f+.393f*(i%4);
    w.distance=dest;
    V face=lane.at(clamp(dest+w.direction*.235f,0,end))-q;
    if(w.waiting)face=Y*(.7f*w.direction)-heading(g.town[g.scene->busID].yaw)*.31f;
    if(atEnd&&alarm)face=cause-q;
    if(len2(xy(face))>.0001f)w.yaw=follow(w.yaw,atan2f(face.x,face.y),w.alarm>0?18.f:10.f,dt);
    // Look at the approaching vehicle, turn the torso only when moving.
    float glance=0;
    if(w.waiting){
        V bus=g.town[g.scene->busID].pos-q;
        glance=wrap(atan2f(bus.x,bus.y)-w.yaw);
    }else if(len2(xy(g.p-q))<36.f&&w.speed<1.6f)
        glance=wrap(atan2f(g.p.x-q.x,g.p.y-q.y)-w.yaw);
    w.look=approach(w.look,clamp(glance,-.77f,.77f),8.1f,dt);
}

// A dog sprinting across the paving can startle the doves even when
// the original tap was too far away to be heard on their patch of road.
bool flurry(const State& s,V q,V& cause){
    for(int i=0;i<walkers;i++){
        const auto& w=s.foot[i];
        if(w.away||w.settle<.48f||w.speed<1.77f)continue;
        V at=lanes[i].at(w.distance);
        if(len2(q-at)<7.84f){cause=at;return true;}
    }
    return false;
}

void scatter(const Street& street,int i,Flock& f,float dt){
    const auto& s=street.g.neighbours;
    V q=roosts[i].at(),cause=O;
    if(len2(xy(q-street.g.p))>44.f*44.f){f={};return;}
    if(street.danger(q,2.78f,cause)||flurry(s,q,cause)){
        if(f.lift==0){
            f.veer=clamp(.72f*(q.x-cause.x),-1.f,1.f);
            f.clock=0;
            f.climb=clamp(street.scale*.223f,0,3.8f);
        }else f.climb=std::max(f.climb,std::min(f.climb+2.9f*dt,std::min(3.8f,street.scale*.223f)));
        f.hold=2.37f+.173f*i;
    }else f.hold=std::max(0.f,f.hold-dt);
    if(f.hold<=0&&f.lift<=0)return;
    f.returning=f.hold<=0;
    f.rate=approach(f.rate,f.returning?-.551f:.96f,f.lift<=.01f?36.f:11.f,dt);
    f.lift=clamp(f.lift+dt*f.rate);
    if(f.lift==0||f.lift==1)f.rate=0;
    f.clock+=dt;
}

void shutter(const Street& street,int id,Blind& b,float dt){
    const auto& g=street.g;
    if(id<0)return;
    const auto& site=g.town[id];
    if(!supported(site)){b={};return;}
    if(len2(xy(site.pos-g.p))>47.f*47.f){b={};return;}
    V cause=O;
    if(street.danger(site.pos,2.56f,cause)||flurry(g.neighbours,site.pos,cause))
        b.hold=2.54f;
    else b.hold=std::max(0.f,b.hold-dt);
    if(b.hold<=0&&b.drop==0&&b.speed==0)return;
    // The weighted bamboo edge drops fast, seats in its channel and
    // unwinds gently. A second shock catches the blind mid-return.
    float target=b.hold>0?1.f:0.f;
    float rate=b.hold>0?13.4f:4.15f;
    float damping=b.hold>0&&!g.relaxed?1.41f:2.f;
    b.speed+=dt*rate*((target-b.drop)*rate-damping*b.speed);
    b.drop+=dt*b.speed;
    if(b.drop>1){b.drop=1;b.speed*=-.20f;}
    if(b.drop<0){b.drop=0;b.speed=0;}
    if(fabsf(b.drop-target)<.001f&&fabsf(b.speed)<.008f){b.drop=target;b.speed=0;}
}
}

void tick(Game& g,float dt){
    State& s=g.neighbours;
    if(dt<=0)return;
    if(g.circuit.indoors()||(g.streetTime<0&&g.p.y<-.65f)||g.p.y< -31.f||
       g.p.y>104||g.p.x< -61||g.p.x>79||g.p.z>34.f||g.size>43.f){
        s.active=false;
        return;
    }
    if(!s.active||g.time<s.sampled){
        s={};
        s.active=true;s.sampled=g.time;s.lock=g.hornLock;
        for(int i=0;i<walkers;i++){
            auto& w=s.foot[i];const auto& lane=lanes[i];
            w.distance=lane.start*lane.length();
            w.direction=(i%3==2)?-1:1;
            V ahead=lane.at(w.distance+w.direction*.045f)-lane.at(w.distance);
            w.yaw=atan2f(ahead.x,ahead.y);
        }
    }
    listen(g,s);
    Street street(g);
    dt=std::min(dt,.05f);
    for(int i=0;i<walkers;i++)walk(street,i,s.foot[i],dt);
    for(int i=0;i<flocks;i++)scatter(street,i,s.birds[i],dt);
    for(int i=0;i<shutters;i++)shutter(street,g.scene->neighbourArt.front[i].site,s.shops[i],dt);
}
}

namespace alley {
void Game::tickNeighbours(float dt){::alley::neighbours::tick(*this,dt);}
}
