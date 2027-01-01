#include "Play.hpp"
#include "PowerField.hpp"
#include "ChipReturn.hpp"

namespace alley::worldPower {
using masonry::Block;

bool Sight::clear(int source,V end){
    if(lines<=0||triangles<0)return false;
    --lines;
    V aim=O;
    // Use the original mouth, door, moving wall and surviving triangle tests.
    // A site is struck at its visible boundary, never at the building centre.
    return fracture::clearReturn(g,source,g.mouth(),end,aim,triangles);
}

static V flow(const Game& g,V q){
    const auto& s=g.tools;
    V outward=unit(xy(q-s.origin));
    if(drawsIn(s))return unit(xy(g.mouth()-q));
    if(s.move==Move::Hose&&s.owner!=Body::Sprinkler)return s.axis;
    if(s.move==Move::Wind&&s.owner!=Body::Chopper)return unit(s.axis+.38f*outward);
    if(s.move==Move::Wake){
        if(bow(s.owner))return unit(s.axis+outward*.72f);
        V port=v(-s.axis.y,s.axis.x);
        return unit(outward*.58f+port*copysignf(1.f,dotp(port,outward)));
    }
    return outward;
}

static bool light(const Block& b,bool river=false){
    // castOff has already accounted for the boat's reward. A drifting
    // timber may still feel water drag or a wake, but isn't a fresh prize.
    return b.site>=0&&b.piece>=0&&b.invMass>0&&b.meal<0&&!b.hook&&
           (!b.claimed||(river&&b.floating))&&
           !b.jaw&&!b.hanging()&&b.ttl>b.age+.05f;
}

static void push(Block& b,V arm,V delta){
    float speed=len(delta);
    if(speed<.0001f)return;
    V dir=delta/speed;
    // Work in contact velocity, rather than applying the same force to a
    // window splinter and the whole brick face it came out of.
    b.kick(arm,delta/std::max(.0001f,b.weightAt(arm,dir)));
    b.speed=clipped(b.speed,29.f);
    b.omega=clipped(b.omega,11.f);
}

static void scatter(Game& g,Sight& sight,float power){
    const auto& s=g.tools;
    int cap=g.compact?3:6;
    for(auto* group:{&g.rubble,&g.spall})for(auto& b:*group){
        if(cap<=0||sight.lines<=0)return;
        if(!light(b,s.move==Move::Frost||s.move==Move::Wake)||
           b.radius>s.length*1.26f||b.site>=int(g.scene->sites.size()))continue;
        V q=b.closest(g.mouth());
        if(!covers(s,q))continue;
        if(s.move==Move::Magnet&&goods(g.scene->sites[b.site].kind).material!=Break::Steel)continue;
        if(s.move==Move::Frost&&(!b.floating||q.y<=quay))continue;
        if(!sight.clear(-1,q))continue;
        if(s.move==Move::Frost){
            b.speed.xy*=.18f;b.omega*=.25f;
        }else{
            float lift=s.move==Move::Steam||s.move==Move::Lift?.92f:
                       s.move==Move::Wake?.46f:s.move==Move::Hose?.12f:.28f;
            float falloff=1.f-.48f*clamp(len(xy(q-s.origin))/s.reach);
            V delta=(flow(g,q)+Z*lift)*power*falloff;
            push(b,(q-b.center)*.52f,delta);
        }
        --cap;
    }
}

static void catchFood(Game& g,Sight& sight,bool first){
    const auto& s=g.tools;
    const bool pull=drawsIn(s);
    if((!first&&!pull&&s.move!=Move::Hose)||s.move==Move::Frost||s.move==Move::Hoist)return;
    int left=g.compact?4:8;
    // Newly dislodged fruit can grow the vector. Reacquire by index, and
    // never revisit new fruit produced by this very swallow.
    int n=int(g.food.size());
    for(int i=0;i<n&&left&&sight.lines>0;++i){
        auto& f=g.food[i];
        if(f.eaten>=0||g.goldOrange(i)||(g.tow.kind==Tow::Fruit&&g.tow.id==i)||
           !covers(s,f.p)||!g.canEat(f)||(s.move==Move::Magnet&&!metal(f.kind)))continue;
        if(!g.atShop()&&f.p.y<=0&&!g.brokenShop())continue;
        bool rolling=fruit(f.kind)&&(f.kind>=CartOrange||(g.streetTime>=0&&f.p.y>.32f));
        bool parts=f.p.y<0&&f.kind<=Key;
        // A loose drinks tin is Food, whereas a market can is a town lot.
        // The former has no rolling update outside and needs a surface slide.
        bool tin=pull&&f.kind==Tin&&f.p.y>.53f&&g.p.y>.53f&&
                 fabsf(f.p.z-ground(f.p.y))<.09f;
        float bite=foodR[f.kind]*f.size+(.46f*s.length+.057f);
        bool near=len2(f.p-g.mouth())<=bite*bite||
                  (pull&&len2(f.p-g.p)<.091f*s.length*s.length);
        if(!near&&!(rolling||parts||tin))continue;
        if(!sight.clear(-1,f.p))continue;
        if(near&&(pull||(s.move!=Move::Hose&&s.move!=Move::Wind&&s.move!=Move::Wake))){
            g.swallow(f);
            if(!live(g))return;
        }else if(tin){
            V v0=xy(g.p-f.p);
            V q=f.p+clipped(v0,std::min(.58f,.38f*s.length));
            q.z+=ground(q.y)-ground(f.p.y);
            f.roll=wrap(f.roll-len(q-f.p)/std::max(.03f,foodR[f.kind]*f.size));
            f.p=q;
        }else if(rolling||parts){
            V dir=flow(g,f.p);
            float strength=clamp(s.length*1.82f+.9f,1.34f,parts?1.37f:5.62f);
            if(s.move==Move::Hose)strength*=1.19f;
            if(pull)strength=std::min(strength,len(xy(f.p-g.mouth()))*5.28f);
            V v0=xy(f.velocity)*(pull?.19f:.35f)+dir*strength;
            // The hill solver already has side and downhill rails, but no
            // upstream rail. A gust must not make a required orange vanish
            // through the workshop sill or fly into the locked shop.
            if(f.kind==Tangerine||f.kind==BigOrange)
                v0.y=std::max(v0.y,-std::max(0.f,f.p.y-.43f)*1.12f);
            float lift=first?(parts?.37f:pull?.53f:1.07f):.16f;
            f.velocity=clipped(v0,parts?1.79f:6.12f)+Z*std::max(f.velocity.z,lift);
            f.thrown=f.rolling=true;
        }
        --left;
    }
}

static void rustle(Game& g,Sight& sight,float strength){
    auto& s=g.tools;
    if(s.move!=Move::Hose&&s.move!=Move::Wind&&s.move!=Move::Wake&&s.move!=Move::Vacuum)return;
    int leaves=g.compact?3:7;
    for(auto& b:g.debris){
        if(!leaves||sight.lines<=0)break;
        if(b.taken>=0||b.clamped||b.board||b.age>=b.ttl||
           (b.type!=LeafBit&&b.type!=Effect(EffectTotal+int(Break::Foliage))&&
            (b.mesh<0||b.mesh!=g.scene->leafSwirl))||
           !covers(s,b.p)||!sight.clear(-1,b.p))continue;
        b.speed=clipped(b.speed*.38f+(flow(g,b.p)+Z*.67f)*strength,7.48f);
        b.spin+=v(-s.axis.y,s.axis.x,.36f)*3.f;
        b.stopped=-1;
        --leaves;
    }
    if(g.relaxed||s.origin.y<.45f||s.origin.y>59.f||fabsf(s.origin.x)>12.f)return;
    // Curb weeds and fallen leaves already read this short-lived pressure
    // buffer. Keep it local, and point the stream backwards when sucking.
    float gap=std::min(s.reach*.28f,1.21f);
    for(int i=1;i<=3&&sight.lines>0;++i){
        V q=s.origin+s.axis*(gap*i);
        q.z=ground(q.y)+.09f;
        if(!sight.clear(-1,q))break;
        V d=flow(g,q);
        auto& wind=g.streetWind;
        wind.samples[wind.cursor++%wind.samples.size()]={w4(q,g.time),V4{d.x,d.y,.56f+.47f*gap,.95f}};
        wind.last=g.time;
    }
}

void blowLoose(Game& g,Sight& sight,bool first){
    float strength=clamp(1.43f+sqrtf(g.tools.length)*1.06f,1.29f,7.91f);
    catchFood(g,sight,first);
    if(!live(g))return;
    if(!first)strength*=.51f;
    if(g.tools.move!=Move::Hoist)scatter(g,sight,strength);
    rustle(g,sight,strength);
}

V boom(const Game& g){
    const auto& s=g.tools;
    float t=smooth(.0f,.54f,g.time-s.birth);
    float high=s.owner==Body::Cable?1.18f:.89f;
    return g.p+(heading(g.yaw)*(.56f+.13f*t)+Z*mix(.31f,high,t))*s.length;
}
void hookLoose(Game& g,Sight& sight){
    auto& s=g.tools;
    float best=s.reach*s.reach;
    for(auto* pool:{&g.rubble,&g.spall})for(auto& b:*pool){
        if(!light(b)||b.age+.88f>b.ttl||b.radius>.83f*s.length||
           b.stock==masonry::Stock::Shard||b.stock==masonry::Stock::Pane)continue;
        V q=b.closest(g.mouth());
        float d=len2(q-g.mouth());
        if(d>=best||!covers(s,q)||!sight.clear(-1,q))continue;
        best=d;
        s.load={b.site,b.piece,b.local,q,g.time-b.age,b.radius,pool==&g.spall};
    }
}
void swing(Game& g,float dt){
    auto& s=g.tools;auto& key=s.load;
    if(key.site<0)return;
    Block* found=nullptr;
    for(auto& b:key.spall?g.spall:g.rubble){
        if(b.site!=key.site||b.piece!=key.piece||b.radius!=key.radius||
           len2(b.local-key.local)>.000001f||fabsf((g.time-b.age)-key.birth)>.043f||!light(b))continue;
        if(found){key={};return;}
        found=&b;
    }
    if(!found||len2(g.p-found->center)>s.reach*s.reach*1.44f){key={};return;}
    Block& b=*found;
    V hook=boom(g),arm=(b.closest(hook)-b.center)*.32f;
    key.point=b.center+arm;
    float age=g.time-s.birth;
    bool release=age>=(s.owner==Body::Cable?.87f:.72f);
    if(g.time>=s.next||release){
        Sight sight{g,6144,1};
        if(!sight.clear(-1,key.point)){key={};return;}
        s.next=g.time+.064f;
    }
    float speed=clamp(5.f*sqrtf(s.length),4.83f,22.f);
    if(release){
        V arc=heading(g.yaw);
        V tangent=arc-s.axis*dotp(arc,s.axis);
        V cast=unit(arc+tangent*.44f+Z*.36f)*speed;
        push(b,arm,cast-b.velocityAt(arm)*.38f);
        g.emit(Sound::Clack,.49f,.87f,g.earPan(key.point));
        key={};
        return;
    }
    // Pull at a real point on the free end; let the masonry solver decide
    // whether it can move. A long arm can twist a timber against the ground.
    V gap=hook-key.point-Z*(.18f*b.radius);
    V desired=clipped(gap*8.4f+g.velocity*.73f,speed)+Z*.69f;
    push(b,arm,clipped((desired-b.velocityAt(arm))*(1.f-expf(-dt*18.f)),dt*(32.f+speed*3.f)));
}
}
