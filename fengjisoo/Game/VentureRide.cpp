#include "Play.hpp"
#include "VentureFrame.hpp"
#include "BitePath.hpp"
namespace alley::venture {
namespace {
using P=Part;
using S=Substance;
constexpr float minimum[]={
    .274f,.394f,.423f,.47f,.53f,.574f,.605f,.63f,.665f,.713f
};
float easing(float a,float b,float span,float dt){return approach(a,b,(a<b?6.66f:11.86f)*span,dt);}
float yDoor(int i){return start(i)+bay-.16f;}
float yardStart(int n){return start(n)+.57f;}
V eased(V a,V b,float k,float dt){return mix(a,b,1-expf(-k*dt));}
V bound(V force,float max){return len2(force)>max*max?unit(force)*max:force;}
}
float State::limit()const{
    switch(route.rule){
        case Rule::Light:return .323f;
        case Rule::Reverse:return 1.83f;
        case Rule::Open:return 2.35f;
        case Rule::Practice:return 1.41f;
        default:return std::min(1.69f,.584f+.134f*area);
    }
}
void State::open(Game& g,const Route& choice){
    Route ticket=choice;
    *this=State{};
    route=ticket;route.start=std::clamp(route.start,0,stations-1);
    if(int(route.rule)<0||int(route.rule)>=rules)route.rule=Rule::Route;
    if(route.shape<0||route.shape>=bodyCount)route.shape=int(recommended(route.rule,route.start));
    second=route.rule==Rule::Remix;
    onboard=true;area=route.start;visits=1<<area;
    random.state=route.seed?route.seed:971;
    if(outdoors()){newStreet(g);return;}
    order=taskFor(route);
    quota=order.need;aim=order.type;
    if(route.rule==Rule::Clock)until=120;
    layout();
    g.food.clear();g.debris.clear();g.cues.clear();g.hasMotion=true;
    g.p=here(area,0,1.036f,.0f);g.velocity=O;g.jumpSpeed=0;g.grounded=true;
    g.viewYaw=g.yaw=g.bank=g.steer=g.tilt=g.viewPitch=0;
    g.size=goal=route.rule==Rule::Reverse?1.74f:route.rule==Rule::Light?.289f:
                route.rule==Rule::Open?.83f:minimum[area];
    if(route.rule==Rule::Practice)goal=g.size=std::max(.572f,goal);
    g.swallowed=0;g.travel=0;g.bites=0;g.chain=g.bestChain=0;g.chainTTL=0;
    g.automatic=true;g.didJump=g.didBite=false;g.pickup="";
    g.time=0;g.activeTime=0;g.charge=1;g.morphed=-10;g.biting=-1;g.points=0;
    g.streetTime=-1;g.firstGate=-1;g.flying=false;
    g.tow={};g.paper={};g.streak={};g.tools={};g.hintTime=0;
    g.radioBox.active=false;g.movie.enabled=false;g.movie.upstairs=false;
    g.unlocked.set(int(Body::Case));g.unlocked.set(int(Body::Toy));
    if(route.rule==Rule::Open)for(int i=0;i<bodyCount;i++)g.unlocked.set(i);
    g.unlocked.set(route.shape);
    choose(g,Body(route.shape),true);
    stops[area].arrived=g.time;
    guide=tracking(g);target=mark(g);focus=g.p;
    camera(g,{},0);
    note(order.type>0?order.title:mission(area),2.72f);
}
void State::choose(Game& g,Body kind,bool instant){
    if(int(kind)>=bodyCount)return;
    if(!instant&&g.body==kind)return;
    if(g.tow.active()){
        g.tow.kind=Tow::Empty;g.tow.id=-1;g.tow.locked=true;g.tow.last=g.time;
    }
    gear={};pulses=0;surge=-10;gust=false;
    g.prior=instant?kind:g.body;g.body=kind;g.unlocked.set(int(kind));
    g.morphed=g.shellChange=instant?-10.f:g.time;
    g.busTime=kind==Body::Case?-1.f:0.f;
    if(!instant){
        ++scales;g.emit(Sound::Spring,.46f,.93f);g.impact=std::max(.31f,g.impact);
        note(useLabel(kind),1.47f);
    }
}
int State::tracking(const Game& g)const{
    const auto& st=stops[area];
    if(outdoors())return house(g,area);
    bool task=route.rule==Rule::Practice&&progress()<order.need;
    bool linked=order.type==Special&&links<order.need;
    bool tool=order.type==TrickCount&&activated<order.need;
    if((task||linked||tool)&&area==route.start){
        float best=INFINITY;int lock=-1;
        for(int j=st.first;j<st.end;++j){
            auto& b=props[j];
            if(!b.available()||b.has(NoPush)||!eligible(g,b))continue;
            if(task&&b.part!=order.food)continue;
            if((tool||linked)&&!b.free())continue;
            if(g.body==Body::Magnet&&type(b.part).surface!=Substance::Steel)continue;
            float d=len(xy(b.at-g.p));
            if(g.time-b.pulled<3.8f)d*=.32f;
            if(b.stamp==guide)d*=.74f;
            if(d<best){best=d;lock=j;}
        }
        if(lock>=0)return lock;
    }
    if(st.stamped>=0)return -1;
    if(st.done())return st.prize;
    if(st.goal>=0&&props[st.goal].available())return st.goal;
    for(int id:st.hook)if(id>=0&&props[id].available()&&props[id].has(Switch|Button|Support))return id;
    return -1;
}
V State::mark(const Game& g)const{
    if(outdoors()){
        int j=house(g,area);
        return j>=0?g.town[j].pos:g.p;
    }
    const auto& s=stops[area];
    int cue=tracking(g);
    if(cue>=0)return joinery::closest(props[cue],g.mouth());
    if(s.stamped>=0)return here(area,0,11.87f,.29f);
    return here(area,0,9.74f,.24f);
}
int State::badges()const{
    return std::min(3,int(stars>=1)+int(best>=8||crashes>=3)+int(secret>=3||landings>0));
}
const char* State::progressText()const{
    if(outdoors()){
        if(!done)return route.rule==Rule::Sprint?"抢在钟响前打开沿街暗道":"跟着橙灯找齐十个入口";
        if(stars>=stations)return route.rule==Rule::Sprint?"百秒拆遍老街":"十盏灯，照亮回家的路";
        return stars>=7?"城里亮起了万家灯":"老街的钟响了";
    }
    if(done){
        if(route.rule==Rule::Clock)return stars>=3?"抢在汽笛声前":"末班车到站";
        if(route.rule==Rule::Practice||route.rule==Rule::Relay){
            if(progress()<targetAmount()||(order.power&&!activated))return "本次委托还差一点";
            return route.rule==Rule::Practice?"拿下形态印章":"委托完成";
        }
        if(route.rule==Rule::Reverse)return goal<=.25f?"回到口袋":"小小归航";
        if(route.rule==Rule::Remix&&secret>=10)return "密柜里的航海图";
        return stars>=10&&secret>=3?"金铃归航":stars>=10?"最后一班到了":"回到江面";
    }
    auto& s=stops[area];
    if(s.stamped>=0)return area==Reef?"穿过最后的门，回到江面":"向前走，去下一站";
    if(s.done())return "咬下门口的星章";
    if(s.goal>=0&&props[s.goal].available()){
        auto kind=props[s.goal].part;
        if(kind==P::Bell&&area==Kitchen)return "敲响桌边的铃，看看冰箱";
        if(kind==P::Gate)return "撞开红闸门，或者咬断它";
        if(kind==P::Signal)return "撞响道岔信号灯";
        if(kind==P::Treasure)return "打开船长留下的铜箱";
        if(kind==P::Bridge)return "拆开脚下的桥面";
        if(kind==P::Lid)return "把井盖顶起来";
    }
    return mission(area);
}
void State::finish(Game& g){
    if(done)return;
    done=true;
    g.emit(Sound::Gong,.43f,.92f);g.emit(Sound::LightBell,.52f,1.29f);
    g.velocity=O;g.jumpSpeed=0;
    if(g.tow.active()&&!indoors())g.dropJaw(false);
    g.tow.kind=Tow::Empty;g.tow.id=-1;g.tow.locked=false;g.tow.velocity=O;
    gear={};pulses=0;bonus=g.time;g.airJaw=-1;
}
void State::control(Game& g,const Input& pad,float dt){
    g.aim(pad.turn*dt*2.4f,pad.look*dt*1.45f);
    if(pad.align){g.viewYaw=g.yaw;g.viewPitch=0;g.manualLook=1.8f;g.zoom=1;g.quickTurn=0;}
    if(g.quickTurn>0){
        float delta=std::min(g.quickTurn,dt*5.79f);
        g.viewYaw=wrap(g.viewYaw+delta);g.quickTurn-=delta;g.manualLook=1.64f;
    }
    if(!g.manualLook&&!g.tow.active()&&pad.y>.4f&&fabsf(pad.x)<.55f&&g.viewYaw!=0&&cosf(g.viewYaw)>.43f)
        g.viewYaw=follow(g.viewYaw,0,.83f*g.viewResponse,dt);
    V desired=heading(g.viewYaw)*pad.y+across(g.viewYaw)*pad.x;
    float strength=std::min(1.f,len(desired));
    bool held=g.tow.active();
    if(held){
        g.tow.turn=approach(g.tow.turn,clamp(pad.x+pad.turn,-1,1),17,dt);
        g.yaw=wrap(g.yaw+g.tow.turn*dt*(pad.sprint?5.44f:3.79f));
        desired=heading(g.yaw)*pad.y+across(g.yaw)*(.61f*pad.x);
        strength=std::min(1.f,len(desired));
    }else if(strength>.038f||g.safeTurn>0){
        float y=g.safeTurn>0?g.lockAngle:atan2f(desired.x,desired.y);
        float diff=wrap(y-g.yaw);
        g.yaw=follow(g.yaw,y,15.8f/(.71f+.46f*g.size),dt);
        g.steer=approach(g.steer,clamp(-diff,-.52f,.52f),11.f,dt);
    }else g.steer=approach(g.steer,0,9.4f,dt);
    g.bank=approach(g.bank,held?-.056f*g.tow.turn:-g.steer*.112f,11.f,dt);
    bool wet=area==Reef;
    float speed=(1.54f+1.11f*sqrtf(g.size))*clamp(power(g.body).speed,.83f,1.41f);
    speed*=pad.sprint?1.54f:1.f;
    if(held)speed*=1.f-.21f*g.tow.tension-.2f*g.tow.load;
    if(g.dash>0)speed*=1.67f;
    if(slow>0)speed*=.61f+.27f*(1.f-clamp(slow/.13f));
    float damping=wet?5.8f:g.grounded?(strength>.05f?13.8f:19.6f):5.1f;
    g.velocity=eased(g.velocity,unit(desired)*strength*speed,damping,dt);
    if(wet){
        g.jumpSpeed=approach(g.jumpSpeed,pad.jump?1.39f:-.614f,6.f,dt);
        if(g.p.z>=2.31f)g.jumpSpeed=std::min(0.f,g.jumpSpeed);
        g.grounded=false;
    }else{
        if(pad.jump&&!g.didJump){
            if(g.grounded){
                g.jumpSpeed=(2.96f+.68f*sqrtf(g.size))*clamp(power(g.body).jump,.87f,1.36f);
                g.grounded=false;g.emit(Sound::Hop,.37f,1.18f);
            }else{g.jumpSpeed=-5.43f;g.slam=.58f;}
        }
        g.jumpSpeed-=dt*9.81f;
    }
    g.didJump=pad.jump;
    V prior=g.p;
    g.p+=dt*(g.velocity+Z*g.jumpSpeed);
    g.p.z=std::min(g.p.z,2.82f);
    float r=g.size*.283f;
    g.p.x=clamp(g.p.x,-half+r+.06f,half-r-.06f);
    if(g.p.y<yardStart(0)-.31f){g.p.y=yardStart(0)-.31f;g.velocity.y=std::max(.0f,g.velocity.y);}
    auto& stage=stops[area];
    float groundZ=0;
    for(int i=stage.first;i<stage.end;i++){
        auto& b=props[i];
        if(!b.available()||b.has(NoPush)||(g.tow.active()&&g.tow.id==i))continue;
        float z=b.support(Z);
        if(b.at.z-z>g.p.z+.48f*g.size+.055f||b.at.z+z<g.p.z-.09f)continue;
        V q=b.closest(g.p+Z*(g.size*.177f));
        V d=xy(g.p-q);float gap=len(d);
        if(gap>r+.012f)continue;
        V normal=gap<.0001f?unit(xy(prior-b.at)):d/gap;
        if(len2(normal)<.1f)normal=-heading(g.yaw);
        float top=b.at.z+z;
        bool belt=b.part==P::Belt;
        bool ramp=belt||b.part==P::Plank||b.part==P::Top||b.part==P::Bridge||b.part==P::Rail||b.part==P::Lid||
                  (b.part==P::Shelf&&b.angle>1.28f);
        if(ramp&&g.p.z+std::max(.173f,g.size*.24f)>=top&&g.jumpSpeed<=.27f){
            groundZ=std::max(groundZ,top);
            if(belt&&stage.started>=0&&stage.light>.5f&&g.p.z<=top+.037f)
                g.p.y+=dt*1.85f;
            continue;
        }
        if(ramp&&top>prior.z+.12f&&prior.z>=top-.077f&&g.jumpSpeed<=0){
            groundZ=std::max(groundZ,top);continue;
        }
        if(b.part==P::Wire||b.part==P::Rail||b.part==P::Tie||b.part==P::Paper||b.part==P::Cookie)continue;
        float in=-dotp(g.velocity,normal);
        if(in>.32f&&g.time-b.cool>.127f){
            float impulse=std::max(1.f,g.size*13.f)*in*(pad.sprint?1.34f:.71f);
            if(b.has(Joint)&&in>1.05f)load(g,i,q,-normal*impulse,true);
            else if(b.free()||b.has(Rests|Breakaway))load(g,i,q,(-normal+Z*.08f)*impulse*.57f,false);
            if(b.has(Switch|Button|Joint)&&in>1.08f){b.cool=g.time;event(g,i,q,in,false);}
            if(in>1.64f&&b.weight>7&&!g.relaxed)g.impact=std::max(g.impact,.28f);
        }
        if(b.free()&&b.weight<5.f+g.size*6.1f)continue;
        if(b.has(Cargo)&&b.radius<.21f)continue;
        g.p+=normal*std::max(0.f,r-gap);
        if(in>0)g.velocity+=normal*in*.96f;
    }
    bool wasGrounded=g.grounded;g.grounded=false;
    if(g.p.z<=groundZ+.006f&&g.jumpSpeed<=.05f){
        if(!wasGrounded&&!wet&&g.jumpSpeed<-.8f){
            g.landing=clamp(-g.jumpSpeed*.18f);
            if(g.slam>0){
                V point;
                int i=pick(g,point,false,true);
                if(i>=0)touch(g,i,point,true);
                wave(g,g.p,Y,1.64f);g.impact=.7f;g.slam=0;
            }
        }
        g.p.z=groundZ;g.jumpSpeed=0;g.grounded=!wet;
    }
    float edge=yDoor(area);
    bool pass=stage.shutter>.65f;
    if(g.p.y>edge-r*.96f&&(!pass||fabsf(g.p.x)>throat-r)){
        g.p.y=edge-r*.96f;g.velocity.y=std::min(.0f,g.velocity.y);
        if(!pass&&g.time-cue>2.64f){cue=g.time;note(progressText(),1.74f);}
    }
    if(area>0&&g.p.y<start(area)+.06f+r&&fabsf(g.p.x)>throat-r){
        g.p.y=start(area)+.06f+r;g.velocity.y=std::max(0.f,g.velocity.y);
    }
    if(g.p.y>start(stations)-.018f&&pass&&area==Reef){finish(g);return;}
    int next=room(g.p.y);
    if(next!=area){
        bool fresh=!(visits&(1<<next));
        if(next<area)stops[next].shutter=1;
        gear={};pulses=0;surge=-10;gust=false;
        area=next;visits|=1<<area;
        if(stops[area].arrived<0)stops[area].arrived=g.time;
        if(g.tow.active()){
            g.tow.kind=Tow::Empty;g.tow.id=-1;g.tow.locked=true;
            g.tow.last=g.time;g.tow.tension=0;
        }
        candidate=-1;guide=stops[area].goal;
        auto form=lineForm(area);
        if(fresh){
            if(route.rule!=Rule::Light&&route.rule!=Rule::Reverse)goal=std::min(limit(),std::max(goal,minimum[area]));
            if(!manual&&route.rule!=Rule::Practice&&route.rule!=Rule::Relay&&route.rule!=Rule::Open)
                choose(g,form);
            else g.unlocked.set(int(form));
            g.emit(Sound::Ding,.39f,1.23f);
        }
        if(area==Reef)g.emit(Sound::Splash,.55f,.85f);
        note(mission(area),2.28f);
    }
    float step=len(xy(g.p-prior));
    g.travel+=step;g.wheelSpin=wrap(g.wheelSpin-step/(g.size*.076f));g.bob=wrap(g.bob+step*5.67f/g.size);
}

void State::camera(Game& g,const Input& pad,float dt){
    float length=std::max(.31f,g.size);
    auto& c=g.camera;
    float view=g.viewYaw;
    float pace=g.relaxed?.79f:1.f;
    front=dt>0?approach(front,pad.faceCamera?1.f:0.f,6.7f*pace,dt):0.f;
    float portrait=wrap(g.yaw+pi-.45f-view);
    if(front>.002f){
        float d=wrap(tauEye-view);
        if(front>.27f&&fabsf(d)>.1f&&d*portrait<0&&fabsf(portrait)>2.64f)
            portrait-=std::copysign(tau,portrait);
        view=wrap(view+portrait*front);
    }
    tauEye=view;
    V dir=heading(view);
    float back=clamp(.682f+2.17f*length,1.37f,4.46f)*g.zoom;
    float vertical=.331f+.971f*length;
    float high=clamp(g.p.z+.21f*length,.112f,2.87f);
    V aim=g.p+dir*(.39f*length);aim.z=high;
    if(g.tow.active())aim=mix(aim,g.tow.grab,.25f);
    if(g.time-press<.49f)aim=mix(aim,contact,.17f*(1.f-smooth(.16f,.49f,g.time-press)));
    if(!dt)focus=aim;
    else focus=eased(focus,aim,16.f*g.viewResponse*pace,dt);
    focus=aim+bound(focus-aim,.341f*length);
    float pitch=clamp(.441f-g.viewPitch,-.24f,.97f);
    float distance=std::min(back,5.46f);
    float ceiling=3.46f;
    auto watch=[&](V from,V to){
        V diff=to-from;
        float hit=1.f;
        auto face=[&](float amount,float travel){
            if(travel>.000001f)hit=std::min(hit,std::max(.0f,amount/travel));
        };
        face(half-.088f-from.x,diff.x);face(from.x+half-.088f,-diff.x);
        face(ceiling-from.z,diff.z);face(from.z-.108f,-diff.z);
        if(area==0)face(from.y-first-.084f,-diff.y);
        auto& s=stops[area];
        for(float end:{start(area),yDoor(area)}){
            if((from.y>end)==(to.y>end)||fabsf(diff.y)<.00001f)continue;
            float ratio=clamp((end-from.y)/diff.y);
            V q=mix(from,to,ratio);
            bool closed=end==yDoor(area)&&s.shutter<.69f;
            if(fabsf(q.x)>throat-.111f||closed||q.z>2.75f)
                hit=std::min(hit,clamp(ratio-.067f));
        }
        for(int i=s.first;i<s.end;i++){
            const auto& b=props[i];if(!b.available()||b.radius<.51f||b.has(NoPush)||g.tow.id==i)continue;
            V lo=-b.span-.052f,hi=b.span+.052f;
            V a=b.inverse(from),v=b.inverse(to)-a;
            if(simd_all(a>lo)&&simd_all(a<hi))continue;
            float enter=0.f,leave=hit;
            for(int k=0;k<3;k++){
                if(fabsf(v[k])<1.e-6f){if(a[k]<lo[k]||a[k]>hi[k]){leave=0;break;}continue;}
                float t1=(lo[k]-a[k])/v[k],t2=(hi[k]-a[k])/v[k];
                enter=std::max(enter,std::min(t1,t2));leave=std::min(leave,std::max(t1,t2));
            }
            if(enter<leave)hit=std::min(hit,std::max(.04f,enter-.037f));
        }
        return hit;
    };
    // A short camera arm first climbs the wall. If there is no overhead
    // space, use a slightly wider lens until the obstruction clears.
    V arm=-dir*(cosf(pitch)*distance)+Z*(sinf(pitch)*vertical*1.86f);
    float reach=watch(focus,focus+arm);
    if(reach<.82f){
        float recover=smooth(.82f,.29f,reach);
        V alternate=-dir*std::min(distance*.83f,std::max(.22f,distance*reach*.86f))+
                    Z*std::min(ceiling-focus.z,vertical*(1.2f+.49f*recover));
        float free=watch(focus,focus+alternate);
        if(alternate.z>0&&free>.68f&&len2(alternate)*free*free>len2(arm)*reach*reach){
            arm=mix(arm,alternate,recover);
            reach=watch(focus,focus+arm);
        }
    }
    float allowance=std::max(.08f,len(arm)*reach);
    nearView=!dt?allowance:std::min(allowance,easing(nearView,allowance,g.viewResponse,dt));
    V eye=focus+unit(arm)*nearView;
    float poseHeight=std::min(ceiling,high+.189f*length);
    eye.z=clamp(eye.z,.119f,ceiling);
    if(len(xy(eye-g.p))<.49f*length)eye.z=std::max(eye.z,poseHeight+.27f*length);
    eye.z=std::min(ceiling,eye.z);
    V to=focus-eye;
    float shake=g.relaxed?0.f:g.impact*g.impact*g.shakePower;
    c.eye=eye+Z*(.009f*shake*sinf(g.time*38.f));
    // Aim above the contact patch when the arm is clear. At toy scale
    // this keeps the load on the table (and its falling path) in shot.
    // The arm still sweeps from the body, even when looking up at a jar.
    float room=smooth(.26f,.82f,nearView/back);
    float small=1.f-smooth(.33f,.96f,length);
    float lift=(.063f+.094f*small)*room*(1.f-.68f*front);
    float follow=1.f-.57f*smooth(.07f,.34f,fabsf(g.viewPitch));
    float tilt=atan2f(to.z,std::max(.012f,len(xy(to))));
    c.angle(view,clamp(tilt+lift*follow,-1.442f,.74f));
    c.tangent=.544f+.018f*small+.147f*(1.f-room)+.008f*shake;
    c.nearZ=.018f;c.farZ=53.f;
    g.cameraDistance=nearView;
}
void State::playfield(Game& g,float dt){
    auto& s=stops[area];guide=tracking(g);
    target=guide<0?here(area,0,s.stamped>=0?11.87f:9.74f,.24f):joinery::closest(props[guide],g.mouth());
    if(g.time-cue>5.43f&&g.idle>3.37f&&prompt<.09f&&!s.done()){
        cue=g.time;note(detail(area),3.15f);
    }
    if(route.rule==Rule::Clock){
        until=std::max(0.f,120.f-elapsed);
        if(until<=0.f)finish(g);
    }
    if((route.rule==Rule::Relay||route.rule==Rule::Practice)&&progress()>=targetAmount()&&
        (!order.power||response[route.shape]>0.f))finish(g);
    if(route.rule==Rule::Reverse&&goal<=.25f)finish(g);
    if(!done&&s.stamped>=0&&area==Reef&&g.p.y>=start(stations)-.04f)finish(g);
}
void State::tick(Game& g,const Input& raw,float dt){
    if(!onboard||!(dt>0.f))return;
    g.time+=dt;
    if(done){
        if(g.time-bonus<1.4f){
            g.biting=-1;g.impact=0;g.chewClock(dt);physics(g,dt);
            g.tickSmall(dt);camera(g,{},dt);
        }
        return;
    }
    Input pad=raw;
    if(pad.grip&&pad.assistedBite)pad.assistedBite=pad.bite=false;
    auto drain=[&](float& f,float k=1.f){f=std::max(.0f,f-dt*k);};
    bool hasInput=pad.x||pad.y||pad.grip||pad.bite||pad.honk||pad.jump||pad.sprint;
    if(hasInput||elapsed>0){elapsed+=dt;g.activeTime=elapsed;}
    g.idle=hasInput?0:g.idle+dt;
    drain(g.impact,3.84f);drain(g.growth,1.78f);drain(g.bump,2.09f);drain(g.slam);
    drain(g.landing,4.88f);drain(g.hornLock);drain(g.manualLook);drain(g.safeTurn);
    drain(g.hintTime);drain(g.chainTTL);drain(g.dash);drain(prompt);drain(slow);
    drain(g.airDelay);drain(cool);drain(brake);
    if(g.chainTTL<=0)g.chain=0;
    g.charge=std::min(1.f,g.charge+dt*.139f);
    g.size=approach(g.size,goal,6.3f,dt);
    g.walkingBite=pad.assistedBite;
    g.chewClock(dt);
    g.tickSmall(dt);
    control(g,pad,dt);
    if(done)return;
    if(g.tow.active()||pad.grip||g.tow.locked)grip(g,pad,dt);
    if((pad.honk||pad.fizzShot)&&g.hornLock<=0)
        fire(g,pad.x*pad.x+pad.y*pad.y<.0064f&&g.dash<=0);
    if(gear.count)stepTool(g,dt);
    physics(g,dt);
    if(g.biting>=0){
        g.biting+=dt*g.jawTempo();
        if(g.biting>.289f)g.biting=-1;
    }
    if(g.airJaw>=0){g.airJaw+=dt;if(g.airJaw>.273f)g.airJaw=-1;}
    V hit=O;
    candidate=pick(g,hit);
    if(pad.bite&&(!g.tow.active()||!pad.assistedBite)&&(g.biting<0||
       ((!g.didBite||pad.bitePulse)&&g.biting>Game::reopen))){
        if(g.tow.active()){
            int i=g.tow.id;
            if(i>=0&&i<int(props.size()))touch(g,i,g.tow.grab);
        }else if(candidate>=0)touch(g,candidate,hit);
        else if(g.airDelay<=0){g.airJaw=0;g.airDelay=.31f;g.emit(Sound::Click,.19f,1.14f);}
    }
    g.didBite=pad.bite;g.heldJaw=pad.bite&&!pad.assistedBite;
    if(candidate>=0&&!props[candidate].available())candidate=-1;
    float bend=0;
    if(!g.tow.active()&&(candidate>=0||g.time-press<.19f)){
        float floor=g.time-press<.19f?contact.z:hit.z;
        float drop=(g.mouth().z-floor)/std::max(.19f,g.size);
        bend=(g.relaxed?-.092f:-.21f)*smooth(.361f,.68f,drop);
    }
    g.tilt=approach(g.tilt,bend,bend<g.tilt?19.f:13.f,dt);
    if(g.tow.active())g.feeling.look=g.tow.grab;
    else if(candidate>=0)g.feeling.look=hit;
    playfield(g,dt);
    g.linkBites(dt);
    camera(g,pad,dt);
}
}

