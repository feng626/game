#include "Play.hpp"

namespace alley::venture {
namespace {
using T=Trick;using S=Substance;using P=Part;
bool mobile(const Prop& b){return b.free()||b.has(Rests|Joint|Breakaway|Button|Switch);}
float acrossMass(const Prop& b){return clamp(1.74f/sqrtf(std::max(1.f,b.weight)),.32f,1.1f);}
float sizeFactor(V d){return clamp(cbrtf(d.x*d.y*d.z),.083f,.68f);}
}
Trick technique(Body who){
    switch(who){
        case Body::Case:return T::Slice;
        case Body::Toy:case Body::Scoot:case Body::Melon:return T::Bounce;
        case Body::Popsicle:return T::Freeze;
        case Body::Pinwheel:return T::Suction;
        case Body::Fan:case Body::Cart:case Body::Magnet:case Body::Launch:return T::Suction;
        case Body::Post:case Body::Rocket:case Body::Dragon:case Body::Mono:case Body::Beacon:return T::Rush;
        case Body::Coach:case Body::Workshop:case Body::Lion:case Body::Arch:return T::Smash;
        case Body::Liner:case Body::Clock:case Body::Tram:return T::Chorus;
        case Body::Pavilion:case Body::Lantern:return T::Loft;
        case Body::Teapot:return T::Steam;
        default:return power(who).trick;
    }
}
const char* useLabel(Body who){
    if(who==Body::Fan||who==Body::Pinwheel)return "吹风回吸";
    if(worldPower::action(who)==worldPower::Move::Train)return "挂车";
    if(worldPower::action(who)==worldPower::Move::Bore)return "连钻";
    if(who==Body::Cable)return "吊运";
    if(who==Body::Magnet)return "吸铁";
    if(who==Body::Firetruck)return "水柱";
    if(who==Body::Forklift)return "挑起甩出";
    if(who==Body::Submarine)return "强流";
    switch(technique(who)){
        case T::Suction:return "吸附";
        case T::Smash:return "砸裂";
        case T::Rush:return "冲刺";
        case T::Chorus:return "三连响";
        case T::Flash:return "闪充";
        case T::Slice:return "剪切";
        case T::Steam:return "掀翻";
        case T::Bounce:return "弹跳";
        case T::Loft:return "上升";
        case T::Freeze:return "结霜";
        case T::Flight:return "俯冲";
        default:return "震动";
    }
}
void State::sprinkle(Game& g,int index,V point,V dir,int count,float scale){
    if(index<0||index>=int(props.size()))return;
    auto& art=g.scene->circuit;
    auto& source=props[index];
    auto& data=type(source.part);
    bool water=source.zone==Reef;
    float r=sizeFactor(source.span*2.f);
    float velocity=clamp(.91f+r*1.42f,.89f,1.94f)*scale;
    int space=std::min(count,144-(int)bits.size());
    for(int j=0;j<space;j++){
        Burst drop;
        float f=scale*random.rnd(.022f,.061f)*(.46f+r*1.44f);
        drop.p=point+random.box(f,f,f);
        drop.p.z=std::max(drop.p.z,.025f);
        drop.v=(unit(dir)*random.rnd(.49f,1.08f)+Z*random.rnd(.1f,1.38f)+random.box(.94f,.91f,.61f))*velocity+
               source.motion*.19f;
        drop.w=random.box(15,13,21);
        drop.born=g.time;drop.ttl=random.rnd(.381f,.857f);
        drop.drag=.71f;
        drop.tint=color(data.colour);
        if(source.has(Prize)){
            drop.mesh=art.confetti[random.integer(8)];drop.dim=v(.61f,.22f,.084f)*f;
            drop.tint=v(1,1,1);drop.ttl*=1.57f;drop.drag=1.81f;drop.gravity=3.74f;
        }else switch(data.surface){
            case S::Wood:case S::Rope:
                drop.mesh=j%3==0?art.curl:art.grain;
                drop.dim=v(.41f,.18f,1.84f)*f;
                drop.tint=j%3==0?color(0xeabe80):color(0xc3874e);
                break;
            case S::Steel:
                drop.mesh=j%4==0?art.foil:art.spark;
                drop.tint=j%4==0?color(0x956a4b):v(1,1,1);
                drop.dim=v(.33f,.21f,1.27f)*f;
                if(j%4){drop.v*=1.62f;drop.ttl*=.53f;}
                break;
            case S::Porcelain:case S::Glass:
                drop.mesh=j%2?art.glass:art.flake;drop.dim=v(.69f,.19f,1.28f)*f;
                drop.tint=j%2?v(.86f,1.f,1.f):mix(drop.tint,v(1,1,1),.39f);
                drop.v*=1.18f;
                break;
            case S::Rubber:
                drop.mesh=art.curl;drop.dim=v(.51f,.27f,1.15f)*f;
                drop.v*=1.23f;break;
            case S::Fruit:case S::Water:
                drop.mesh=j%4==0?art.peel:art.drop;
                drop.dim=v(.67f,.73f,1.39f)*f;
                if(j%4)drop.tint=source.part==P::Melon?color(0xf46149):mix(drop.tint,v(1,.92f,.58f),.43f);
                drop.w*=.31f;drop.wet=true;break;
            case S::Cloth:case S::Paper:
                drop.mesh=j%3?art.flake:art.thread;drop.dim=v(.86f,.1f,1.26f)*f;
                drop.gravity=3.91f;drop.drag=1.86f;drop.ttl*=1.46f;break;
            case S::Crumb:case S::Rock:
                drop.mesh=j%3?art.chip:art.powder;
                drop.tint=mix(drop.tint,color(0xf2c997),random.rnd(.13f,.32f));
                drop.dim=v(.62f,.83f,1.1f)*f;break;
        }
        if(water){drop.v*=.66f;drop.gravity*=.23f;drop.drag+=1.64f;drop.ttl*=1.44f;}
        bits.push_back(drop);
        ++fragments;
    }
}
void State::bitsTick(Game& g,float dt){
    for(int i=int(bits.size())-1;i>=0;--i){
        auto& bit=bits[i];
        float age=g.time-bit.born;
        if(age>bit.ttl){bit=bits.back();bits.pop_back();continue;}
        bit.v.z-=bit.gravity*dt;
        bit.v*=expf(-bit.drag*dt);
        bit.p+=dt*bit.v;
        if(bit.mesh==g.scene->circuit.flake)bit.v.x+=dt*.28f*cosf(11.3f*age);
        if(bit.p.z<.009f&&bit.v.z<0){
            bit.p.z=.009f;
            bit.v=xy(bit.v)*.68f-Z*(bit.v.z*(bit.wet?.03f:.31f));
            bit.w*=.54f;
            if(bit.wet){bit.dim.z*=.42f;bit.ttl=std::min(bit.ttl,age+.19f);}
        }
    }
    for(auto& bit:splinters){
        if(!bit.patch)continue;
        float t=g.time-bit.born;
        if(t>1.96f){bit.patch.reset();continue;}
        bit.p+=bit.velocity*dt;bit.velocity.z-=9.81f*dt;
        if(bit.p.z<bit.length){
            bit.p.z=bit.length;
            if(bit.velocity.z<-.58f){
                bit.velocity.z*=-.38f;bit.velocity*=.77f;
                bit.rate*=.74f;
            }else{bit.velocity*=expf(-dt*12.6f);bit.velocity.z=0;bit.rate*=expf(-dt*16.4f);}
        }
        if(fabsf(bit.rate)>.008f){
            auto turn=[&](V v){return rot(v,bit.axis,bit.rate*dt);};
            bit.attitude=basis(turn(X),turn(Y),turn(Z))*bit.attitude;
        }
    }
    if(pulses>0&&g.time>=echo){
        --pulses;echo=g.time+.166f;
        wave(g,pulsePoint,pulseDir,1.01f+.27f*(2-pulses));
        g.emit(Sound::Chime,.32f,.94f+.24f*(2-pulses));
    }
}
void State::wave(Game& g,V point,V dir,float force){
    const auto& st=stops[area];
    float reach=std::min(4.52f,(.78f+g.size*1.27f)*force);
    V origin=point+Z*.052f;
    for(int i=st.first;i<st.end;i++){
        auto& b=props[i];
        if(!b.available()||b.has(NoPush)||!mobile(b)||g.tow.id==i)continue;
        V q=b.closest(origin),delta=q-origin;
        float dist=len(delta);if(dist>reach||!visible(origin,q,i))continue;
        float d=force*2.57f*(.28f+.72f*(1-dist/reach))*acrossMass(b);
        V front=unit(xy(delta)+dir*.13f);
        b.pulled=g.time;
        load(g,i,q,b.weight*d*(front+Z*.44f),d>1.17f);
        if(d>1.14f&&b.has(Button|Switch|Joint))event(g,i,q,d,false);
        if(d>1.54f&&b.hp>1&&eligible(g,b))touch(g,i,q,false,true);
    }
}
void State::fire(Game& g,bool braking){
    if(gear.count&&(gear.tool==Linkage::Sling||gear.tool==Linkage::Drawbar)){
        releaseTool(g,true);
        g.hornLock=.31f;
        return;
    }
    const auto& spec=power(g.body);
    const auto form=g.body;
    const T trick=technique(form);
    bool hose=form==Body::Firetruck||form==Body::Submarine;
    bool magnet=form==Body::Magnet;
    bool fork=form==Body::Forklift||form==Body::Cable;
    bool wind=form==Body::Fan||form==Body::Pinwheel;
    float price=trick==T::Flash?.075f:magnet?.163f:trick==T::Freeze?.38f:trick==T::Smash?.35f:.239f;
    if(g.charge+.0001f<price){
        g.hornLock=.28f;
        if(prompt<.1f)note("再咬一口，补充能量",1.21f);
        return;
    }
    g.charge=std::max(.0f,g.charge-price);
    g.hornLock=trick==T::Flash?.68f:trick==T::Slice?.49f:magnet?.6f:1.07f;
    pulsePoint=g.mouth();pulseDir=heading(g.yaw);
    surge=g.time;action=trick;gust=wind&&!braking;
    if(armTool(g)){
        response[int(form)]+=gear.count;
        ++activated;
        g.impact=std::max(g.impact,.219f);
        return;
    }
    V from=g.p;from.z=pulsePoint.z;
    V dir=pulseDir;
    int worked=0;
    float reach=clamp((1.21f+g.size*1.42f)*spec.reach,.95f,4.32f);
    float push=1.34f+.28f*spec.damage;
    if(hose)reach=4.9f;
    if(fork)reach=std::min(2.14f,reach);
    if(magnet)reach=5.32f;
    if(wind)reach=std::max(3.38f,reach);
    bool radial=trick==T::Chorus||trick==T::Smash||trick==T::Steam;
    Sound sound=Sound::Horn;
    if(hose)sound=Sound::Sluice;
    else if(fork)sound=Sound::Ratchet;
    else switch(trick){
        case T::Smash:case T::Steam:case T::Chorus:
            sound=trick==T::Smash?Sound::Punch:trick==T::Chorus?Sound::Gong:Sound::Steam;
            wave(g,pulsePoint,dir,trick==T::Smash?1.83f:1.38f);
            if(trick==T::Chorus){pulses=2;echo=g.time+.173f;}
            ++worked;break;
        case T::Rush:case T::Flight:
            g.dash=trick==T::Rush?1.12f:.81f;
            g.velocity+=dir*1.55f;
            if(trick==T::Flight){g.jumpSpeed=g.grounded?2.96f:-4.22f;g.grounded=false;g.slam=.84f;}
            sound=Sound::Wing;++worked;break;
        case T::Flash:g.charge=std::min(1.f,g.charge+.316f);++worked;sound=Sound::Bloom;break;
        case T::Bounce:case T::Loft:
            g.grounded=false;g.jumpSpeed=trick==T::Loft?5.58f:4.23f;g.slam=1.48f;
            ++worked;sound=Sound::Spring;break;
        case T::Freeze:sound=Sound::China;freeze=g.time;break;
        case T::Slice:sound=Sound::Shear;break;
        case T::Suction:sound=magnet?Sound::Axle:Sound::Breeze;break;
        default:break;
    }
    if(!radial){
        auto& st=stops[area];
        for(int i=st.first;i<st.end;i++){
            auto& b=props[i];
            if(!b.available()||b.has(NoPush)||g.tow.id==i)continue;
            V hit=b.closest(pulsePoint);
            V delta=hit-from;
            float dist=len(delta);if(dist>reach)continue;
            float forward=dotp(delta,dir),lateral=fabsf(dotp(delta,across(g.yaw)));
            if(forward<-.17f*g.size)continue;
            if(!magnet&&lateral>std::max(.11f,g.size*.47f)+forward*(hose?.14f:trick==T::Slice?.17f:.52f))continue;
            if(!visible(from,hit,i))continue;
            const auto& info=type(b.part);
            if(magnet&&info.surface!=S::Steel)continue;
            V force=dir;
            float fall=1.f-.69f*clamp(dist/reach);
            if(hose){
                force=(dir+Z*.46f)*5.97f;
            }else if(fork){
                force=dir*1.86f+Z*5.7f;
            }else if(trick==T::Slice){
                bool thin=info.surface==S::Rope||info.surface==S::Cloth||info.surface==S::Paper||
                     b.has(Support)||b.part==P::Mast||b.part==P::Wire;
                if(thin&&eligible(g,b)){
                    // Shears disturb the support itself. Only a tooth inside
                    // the normal bite radius can swallow or award the part.
                    b.hp=std::max(1,b.hp-1);b.flags|=Nibbled;b.end=b.inverse(hit);
                    b.hit=g.time;sprinkle(g,i,hit,dir+Z*.46f,6);
                    if(b.has(Fixed)&&b.hp==1){
                        breakOff(g,i,hit);
                        int hp=b.hp;b.hp=0;event(g,i,hit,2.1f,true);b.hp=hp;
                        launch(g,i,hit,dir*.61f+Z*.37f);
                    }
                }else if(eligible(g,b))touch(g,i,hit,false,true);
                force=dir*.37f+Z*.28f;
            }else if(trick==T::Freeze){
                b.frost=g.time+3.31f;force=O;
                b.motion*=.12f;b.spin*=.08f;
            }else if(gust){
                if(!mobile(b))continue;
                // A jet spreads at the edges and pushes above the centre
                // of pressure. Light packaging tumbles; steel rolls lower.
                float lift=info.surface==S::Paper||info.surface==S::Cloth?1.11f:.41f;
                float side=dotp(delta,across(g.yaw));
                force=(dir+across(g.yaw)*clamp(side*.413f,-.34f,.34f)+Z*lift)*4.61f;
            }else if(trick==T::Suction){
                if(!mobile(b)||(wind&&b.has(Joint|Switch|Button)))continue;
                // Aim for a point under the lips. Remove the lateral
                // velocity first so bottles do not ricochet past the face.
                V aim=pulsePoint-dir*(g.size*.119f);
                V desired=aim-b.at;
                float speed=clamp(1.42f*len(desired)+.89f,.36f,magnet?6.7f:4.77f);
                force=unit(desired)*speed+Z*clamp(dist*.41f,.07f,.86f)-b.motion*.69f;
                fall=1.f;
            }else if(trick==T::Flash){
                if(!mobile(b))continue;
                b.frost=g.time+.74f;force=Z*1.43f;
            }else{
                if(!mobile(b))continue;
                force=(dir+Z*.28f)*push;
            }
            if(len2(force)>.01f){
                float mass=(trick==T::Suction&&!gust)||fork?1.f:acrossMass(b);
                V grip=trick==T::Suction?mix(b.at,hit,.28f):hit;
                if(gust&&!b.has(Joint))grip+=Z*(b.span.z*.18f);
                load(g,i,grip,b.weight*force*fall*mass,!magnet&&len(force)*fall*mass>1.24f);
                if(b.has(Button|Joint|Switch)&&len(force)*fall>1.18f)event(g,i,hit,len(force)*fall,false);
            }
            b.pulled=g.time;++worked;
        }
    }
    // Short bursts only. Ambient beds are mixed separately by the player.
    if(sound==Sound::Breeze)sound=Sound::Wing;
    if(worked){
        response[int(form)]+=worked;++activated;
        if(wind&&response[int(form)]==worked)
            note(gust?"顺风吹开，停下再按可以吸回":"逆风回吸，边走边按可以吹开",1.64f);
    }
    else if(prompt<=.15f)note(magnet?"对准铁制品再试一次":"靠近物件，正对着它用能力",1.62f);
    g.emit(sound,.44f,clamp(1.27f-.21f*g.size,.67f,1.31f));
    g.impact=std::max(g.impact,trick==T::Smash?.5f:.18f);
}
}
