#include "Play.hpp"
#include "VentureFrame.hpp"
#include "VentureSurface.hpp"
#include "BitePath.hpp"
namespace alley::venture {
namespace {
using P=Part;
using S=Substance;
using G=BiteFeel::Grain;
G texture(S mat){
    switch(mat){
        case S::Rope:case S::Wood:return G::Fibre;
        case S::Steel:return G::Tin;
        case S::Glass:case S::Porcelain:return G::China;
        case S::Rubber:return G::Rubber;
        case S::Water:case S::Fruit:return G::Pulp;
        case S::Rock:return G::Masonry;
        case S::Paper:return G::Leaf;
        default:return G::Soft;
    }
}
Sound impactSound(S mat,bool split){
    switch(mat){
        case S::Rope:case S::Paper:case S::Cloth:return Sound::Tear;
        case S::Wood:return split?Sound::Split:Sound::Wood;
        case S::Steel:return split?Sound::Dent:Sound::Metal;
        case S::Glass:case S::Porcelain:return split?Sound::Shear:Sound::China;
        case S::Rubber:return split?Sound::Pop:Sound::Spring;
        case S::Fruit:return split?Sound::Crunch:Sound::Fruit;
        case S::Water:return Sound::Splash;
        case S::Rock:return Sound::Rubble;
        default:return Sound::SnapDry;
    }
}
float spring(S m){
    switch(m){
        case S::Rubber:return .68f;
        case S::Crumb:case S::Fruit:case S::Paper:return .19f;
        case S::Steel:case S::Rock:return .98f;
        case S::Wood:case S::Rope:return .61f;
        default:return .43f;
    }
}
V limited(V x,float max){return len2(x)>max*max?unit(x)*max:x;}
}
bool State::eligible(const Game& g,const Prop& b)const{
    if(!b.available())return false;
    if(b.has(Prize)||route.rule==Rule::Open||b.frost>=g.time)return true;
    const auto& data=type(b.part);
    float need=data.need*sqrtf(b.norm);
    if(b.has(Support|Joint|Button|Breakaway|Hot)||stops[area].goal==b.stamp)need=std::min(need,.235f);
    if(b.has(Switch))need=std::min(need,.269f);
    if(b.part==P::Wire||b.part==P::Leg)return true;
    float worn=1-.27f*(1.f-b.hp/float(data.bites));
    return need*worn<=g.size+.004f;
}
bool State::pullable(const Prop& b)const{
    if(!b.available()||b.has(NoPush))return false;
    return b.free()||b.has(Joint|Breakaway|Rests|Rolling|Support|Hot)||
           b.part==P::Valve||b.part==P::Tube||b.part==P::Wire||b.part==P::Mast;
}
bool State::visible(V src,V q,int skip)const{
    if(len2(q-src)<.003f)return true;
    const auto& stop=stops[area];
    for(int j=stop.first;j<stop.end;j++){
        const auto& b=props[j];
        if(j==skip||!b.available()||b.radius<.28f||b.has(NoPush)||b.part==P::Wire)continue;
        V r=simd_max(b.span-v(.018f,.018f,.018f),v(.002f,.002f,.002f));
        V from=b.inverse(src),to=b.inverse(q);
        if(joinery::openFrame(b.part)){
            if(!bitepath::crosses(from,to,-b.span,b.span))continue;
            bool blocked=joinery::visit(b,[&](V c,V extent){
                V d=simd_max(extent-.003f,v(.002f,.002f,.002f));
                if(simd_all(simd_abs(from-c)<d))return false;
                return bitepath::crosses(from-c,to-c,-d,d);
            });
            if(blocked)return false;
        }else if(!simd_all(simd_abs(from)<r)&&bitepath::crosses(from,to,-r,r))return false;
    }
    return true;
}
int State::pick(const Game& g,V& hit,bool grab,bool slam)const{
    const auto& stage=stops[area];
    V lip=g.mouth(),dir=heading(g.yaw),right=across(g.yaw);
    V base=g.p;base.z=lip.z;
    float score=1e4f;
    int chosen=-1;
    float assistance=g.walkingBite?g.chainHelp:g.aimHelp;
    float spread=g.size*(.216f+assistance*.119f)+.091f;
    float radius=(grab?.93f:slam?1.09f:.86f)*g.size+.122f;
    for(int i=stage.first;i<stage.end;i++){
        const auto& b=props[i];if(!b.available()||(grab&&!pullable(b)))continue;
        if(len2(b.at-g.p)>(radius+b.radius+.26f)*(radius+b.radius+.26f))continue;
        V q=joinery::closest(b,slam?g.p:lip);
        V gap=q-g.p;
        float front=dotp(gap,dir),side=fabsf(dotp(gap,right));
        if(!slam&&(front<-.13f*g.size||side>spread))continue;
        if(len(xy(gap))>radius)continue;
        float height=g.size*(slam?.86f:.516f)+.131f;
        if(fabsf(q.z-lip.z)>height){
            // Tall rigs can bow to a flat wafer on their own floor.
            // A ledge or a slab still blocks the path up to the jaw.
            if(q.z>=lip.z||q.z<g.p.z-.039f||
               (len2(xy(q-lip))>.39f*g.size*g.size+.014f)||
               !visible(lip,q,i))continue;
        }
        float cost=len(q-lip)+side*.67f+std::max(.0f,-front)*2.f;
        if(!grab&&!eligible(g,b))cost+=.234f;
        if(b.has(Prize))cost*=.21f;
        if(i==candidate&&g.biting>=0)cost*=.84f;
        if(i==stage.goal)cost*=.78f;
        if(b.hp<type(b.part).bites)cost*=.91f;
        if(cost>=score||!visible(base,q,i))continue;
        chosen=i;score=cost;hit=q;
    }
    return chosen;
}
void State::eat(Game& g,int i,V at){
    if(i<0||i>=int(props.size()))return;
    auto& b=props[i];
    if(!b.available())return;
    auto& s=stops[b.zone];
    const auto& t=type(b.part);
    breakOff(g,i,at);
    b.flags|=Gone;b.gone=g.time;b.take=g.time;b.hp=0;
    biteRun::food(g,at,texture(t.surface));
    g.swallowed++;g.countBite();g.growth=1;g.pickup=t.title;
    if(g.time-b.pulled<3.8f||b.frost>=g.time)++links;
    if(t.bites>=2)++trophies;
    ++taste[int(b.part)];++forms[int(g.body)];
    ++count;++run;
    if(taste[int(b.part)]==1)++found;
    if(b.has(Secret))++secret;
    if(b.has(Shoved)||b.has(Nibbled))++chain;
    record(g,i);last=g.time;best=std::max(best,g.chain);
    float heft=clamp(.171f*sqrtf(b.weight),.105f,1.36f);
    int meal=int(std::round(8+heft*15.f))+std::min(g.chain*2,36);
    if(b.has(Secret))meal+=37;
    if(b.has(Prize))meal+=120;
    if(g.time-drop<.39f&&i==affected){meal+=43;++landings;g.flywheel.tension=g.time-.17f;}
    score+=meal;
    g.charge=std::min(1.f,g.charge+.092f+heft*.083f);
    g.intake.until=g.time+.22f+.31f*heft;
    g.prepareCrunch({impactSound(t.surface,true),.28f+.19f*heft,1.36f-.32f*heft,g.earPan(at)},false);
    if(b.part==P::SwiftPin){
        g.emit(Sound::LightBell,.44f,1.52f,g.earPan(at));
        note(taste[int(b.part)]==1?"找到了蓝燕车徽，已收进稀有图鉴":"又一枚蓝燕车徽",1.83f);
    }
    if(b.has(Prize)){
        s.stamped=g.time;stars++;g.charge=1;
        g.emit(Sound::LightBell,.63f,1.34f);g.emit(Sound::Ding,.5f,1.51f);
        g.flywheel.tension=g.time-.19f;
        if(s.tip>=0&&props[s.tip].available()&&route.rule==Rule::Remix)
            note("左后角的暗格里还有一颗珍珠",2.33f);
        else note(area==Reef?"通往江面的出口开了":"下一站开门了，往前走",1.84f);
    }
    float increase=.007f+.024f*heft+(b.has(Prize)?.036f:0.f);
    if(route.rule==Rule::Reverse)goal=std::max(.247f,goal-increase*1.13f);
    else goal=std::min(limit(),goal+increase);
    if(heft>.74f)g.bump=std::max(g.bump,.43f);
    if(route.rule==Rule::Light)goal=std::min(goal,.323f);
    if(g.chain>0&&g.chain%5==0)g.emit(Sound::Ding,.37f,1.08f+.022f*std::min(g.chain,17));
}
void State::touch(Game& g,int i,V q,bool slam,bool remote){
    if(i<0||i>=int(props.size()))return;
    auto& b=props[i];if(!b.available())return;
    const auto& data=type(b.part);
    if(!remote&&data.bites>1){
        V surfacePoint=surface::patch(*g.scene,b,q);
        if(len2(surfacePoint-q)<.178f+.061f*g.size*g.size)q=surfacePoint;
    }
    V normal=unit(q-g.p+Z*.006f);
    if(!remote){
        g.lastBite=contact=q;press=g.time;g.biting=0;g.bites++;
        if(g.firstBite<0)g.firstBite=g.time;
        if(g.tow.active()&&g.tow.id==i){
            g.tow.kind=Tow::Empty;g.tow.locked=true;g.tow.id=-1;g.tow.last=g.time;
        }
    }
    bool enough=eligible(g,b);
    int force=1;
    if(slam||route.rule==Rule::Open||g.size>data.need*2.92f||
       (g.body==Body::Clipper&&(data.surface==S::Rope||data.surface==S::Cloth)))++force;
    if(g.body==Body::Forklift&&b.has(Support|Weight))force++;
    if(b.frost>=g.time||(g.dash>0&&technique(g.body)==Trick::Rush))++force;
    // The drill's three distinct contacts use one layer per pulse even
    // on the open ticket. Nothing outside the mouth eats the final layer.
    if(remote&&gear.tool==Linkage::Auger&&gear.load[0]==i)force=1;
    if(remote)force=std::min(force,std::max(0,b.hp-1));
    if(!enough)force=0;
    float resistance=spring(data.surface);
    b.hp=std::max(0,b.hp-force);
    b.hit=g.time;b.hits++;b.flags|=Nibbled;
    b.end=b.inverse(q);
    if(enough&&b.hp>0&&!remote)shave(g,i,q,normal);
    if(!remote){
        g.feeling.contact(q,g.time,g.body,texture(data.surface),resistance,
          dotp(across(g.yaw),q-g.p)/(.38f*g.size),b.hp>0,!b.hp);
        if(g.dash<=0)g.velocity-=xy(normal)*(std::max(.0f,dotp(g.velocity,normal))*resistance*.64f);
        g.impact=std::max(g.impact,.27f+.36f*resistance);
        if(data.surface==S::Fruit)g.feeling.squeeze(b.at,b.span.x,g.mouth(),-normal,b.motion,g.time,b.part==P::Peach);
    }
    g.emit(impactSound(data.surface,b.hp==0),remote?.21f:.51f,
           clamp(1.29f-.016f*b.weight,.64f,1.39f),g.earPan(q));
    sprinkle(g,i,q,-normal+(slam?Z:.34f*Z),b.hp==0?13:enough?6:3);
    if(!enough){
        if(prompt<=0)note("还咬不动，先吃旁边的小件或拆掉支撑",1.88f);
        if(!b.has(Fixed))load(g,i,q,normal*b.weight*.41f,true);
        return;
    }
    if(b.has(Flies)&&!b.has(Shoved))b.hp=1;
    event(g,i,q,slam?3.4f:1.08f,true);
    if(b.hp<=0){
        if(!remote)eat(g,i,q);
        return;
    }
    if(b.has(Joint)&&b.part==P::Shelf)load(g,i,q,Y*b.weight*1.27f,true);
    else if(!b.has(Fixed))load(g,i,q,(normal*.64f+Z*.38f)*std::min(b.weight,6.f),false);
    if(b.part==P::Wire||b.part==P::Leg||b.part==P::Mast){
        g.safeTurn=.118f;g.lockAngle=atan2f(normal.x,normal.y);
        g.emit(Sound::Ratchet,.31f,.81f,g.earPan(q));
    }
}
void State::grip(Game& g,const Input& input,float dt){
    auto& jaw=g.tow;
    if(!input.grip)jaw.locked=false;
    if(!jaw.active()){
        if(!input.grip||jaw.locked||g.time-jaw.trial<.06f)return;
        jaw.trial=g.time;
        V q=O;int i=pick(g,q,true);
        if(i<0)return;
        auto& b=props[i];
        jaw.kind=Tow::Pavilion;jaw.id=i;jaw.began=g.time;jaw.grab=q;
        jaw.tension=0;jaw.load=clamp(.143f*sqrtf(b.weight),.14f,.94f);
        jaw.offset=b.inverse(q);jaw.previous=g.mouth();jaw.velocity=g.velocity;
        jaw.caught++;g.safeTurn=0;
        if(b.has(Rests))launch(g,i,q,O);
        g.emit(Sound::Clack,.43f,1.13f,g.earPan(q));
        return;
    }
    int i=jaw.id;
    auto unhook=[&]{
        jaw.kind=Tow::Empty;jaw.last=g.time;jaw.id=-1;jaw.locked=input.grip;jaw.tension=0;
    };
    if(i<0||i>=int(props.size())||!props[i].available()||props[i].zone!=area){unhook();return;}
    auto& b=props[i];
    jaw.grab=b.toWorld(jaw.offset);
    V lip=g.mouth(),delta=lip-jaw.grab;
    V mouthVelocity=limited((lip-jaw.previous)/dt,5.78f);
    jaw.velocity=mix(jaw.velocity,mouthVelocity,1.f-expf(-23.f*dt));
    jaw.previous=lip;
    float stretch=len(delta)/(.158f+.33f*g.size);
    jaw.tension=approach(jaw.tension,clamp(stretch+.043f*len(jaw.velocity)),18.f,dt);
    if(!input.grip||stretch>2.32f){
        if(!input.grip&&b.free()){
            V push=limited(xy(jaw.velocity),4.86f);
            float flick=smooth(.17f,1.39f,len(push));
            V away=(push*1.04f+Z*1.09f)*flick;
            // Preserve the moment arm. A short push through the middle
            // slides, the same push through one end sends a plank spinning.
            b.push(jaw.grab,away*b.weight);
            if(flick>.27f){drop=g.time;affected=i;pulled++;jaw.thrown++;g.emit(Sound::Wing,.34f,1.14f,g.earPan(jaw.grab));}
        }
        unhook();return;
    }
    if(b.has(Fixed)){
        float age=g.time-jaw.began;
        if(b.has(Joint)&&len2(b.joint)>.1f&&stretch>.31f){
            load(g,i,jaw.grab,b.joint*(b.weight*dt*7.f),age>.12f&&stretch>.64f);
        }
        if(age>.09f&&stretch>.48f){
            b.pressure+=dt*(stretch+.66f);
            if(b.pressure>.123f+.28f*jaw.load){
                b.pressure=0;
                b.hp=std::max(0,b.hp-1);b.flags|=Nibbled;
                b.hit=g.time;b.end=jaw.offset;
                if(b.hp>0)shave(g,i,jaw.grab,-unit(delta));
                sprinkle(g,i,jaw.grab,unit(delta),7);
                g.emit(impactSound(type(b.part).surface,true),.49f,.94f,g.earPan(jaw.grab));
                event(g,i,jaw.grab,1.45f,true);
                if(!b.hp){
                    breakOff(g,i,jaw.grab);
                    b.hp=1;launch(g,i,jaw.grab,unit(delta)*.48f);
                    jaw.load*=.61f;
                }
            }
        }
    }else{
        V impulse=limited(delta*677.f+(jaw.velocity-b.velocity(jaw.grab))*35.5f+Z*9.81f,98.f);
        float arm=len2(jaw.grab-b.at)/std::max(.0032f,len2(b.span)*.281f);
        b.push(jaw.grab,impulse*(b.weight*dt/(1+arm*.47f)));
        b.rest=0;
    }
}
}
