#include "Play.hpp"
#include "BitePath.hpp"
#include "HillHorn.hpp"

namespace alley::biteRun {
namespace {
// Measure from the last legal input. SmallBites keeps a fading mesh
// for another 450 ms after the end is no longer edible.
constexpr float offcutFade=.45f;
constexpr float beat=Game::reopen;
constexpr float lead=4.f*beat;
constexpr float mealGap=2.74f; // Journey::countBite
constexpr float volleyGap=1.12f; // another horn cycle, including its descent
constexpr float cueLife=.89f;
constexpr int shownChain=5;

Grain texture(ItemType k){
    // Same groupings as Game::taste. A reduced-motion run deliberately
    // skips taste(), so its visual snapshot cannot be the source of truth.
    switch(k){
        case Eraser:return Grain::Rubber;
        case Pencil:case LegPiece:case RailPiece:return Grain::Fibre;
        case Button:case Marble:return Grain::China;
        case Nut:case Cap:case Screw:case Spool:case Battery:case Key:
        case Tin:case CableDrum:case Basin:return Grain::Tin;
        case Tangerine:case BigOrange:case CartOrange:case FallenMelon:return Grain::Pulp;
        default:return Grain::Soft;
    }
}
V centre(const Food& f){
    bool citrus=hill::citrus(f)||f.kind==CartOrange;
    return f.p+Z*(foodR[f.kind]*f.size*(citrus?.92f:1.f));
}
Contact begin(const Game& g,Source source,V point,Grain grain){
    Contact c;
    c.source=source;c.point=point;c.stamp=g.time;c.scale=g.size;
    c.prior=g.swallowed;c.grain=grain;
    c.linked=g.chain>0&&g.chainTTL>0;
    c.late=c.linked&&g.chain>=shownChain&&g.chainTTL<=beat/g.jawTempo();
    return c;
}
void stage(Game& g,const Contact& c){
    auto& p=g.streak.pending;
    if(p.source==Source::None||p.stamp!=c.stamp)p=c;
}
}
void food(Game& g,const Food& f){
    if(f.eaten>=0||f.size<=0||unsigned(f.kind)>=ItemTotal)return;
    auto c=begin(g,Source::Morsel,centre(f),texture(f.kind));
    // eatHeld drops the spring before swallow, which also sets thrown.
    // During a live horn that flag alone could turn a transfer into a volley.
    bool held=g.tow.locked&&g.tow.last==g.time&&len2(g.lastBite-g.tow.grab)<1.e-8f;
    if(held)c.point=g.tow.grab;
    c.air=!held&&hill::catchInAir(g,f);
    stage(g,c);
}
void food(Game& g,V point,Grain grain){
    if(grain!=Grain::None)stage(g,begin(g,Source::Morsel,point,grain));
}
void site(Game& g,int j,V point,Break surface,bool untouched,std::size_t firstLoose){
    if(j<0||j>=int(g.town.size()))return;
    // A hard stop can keep the old chain alive. It is neither another
    // fruit catch nor a free entry into the three-material sequence.
    if(g.town[j].hp>0){g.streak.air=0;return;}
    auto c=begin(g,Source::Site,point,BiteFeel::from(surface));
    const auto& lot=g.scene->sites[j];
    // A difficult bite has appreciable volume as well as a high intake
    // threshold. This excludes thin poles and the sign at the market.
    // Authored whole buildings can have no single collision box.
    const float span=.32f*lot.need();
    const bool bulky=lot.large()||lot.half.x*lot.half.y*lot.half.z>=span*span*span;
    c.whole=untouched&&bulky&&lot.need()>1.392f&&lot.need()>=.48f*g.size&&goods(lot.kind).hp>=3;
    if(lot.large()){
        int first=-1;
        for(std::size_t i=firstLoose;i<g.rubble.size();++i){
            const auto& b=g.rubble[i];
            if(b.site!=j||b.piece<0||b.claimed||b.collateral||b.jaw||
               b.stock!=masonry::Stock::Frame)continue;
            if(first>=0&&first!=b.piece){c.collapse=true;break;}
            first=b.piece;
        }
    }
    stage(g,c);
}
void end(Game& g,V point,const masonry::Block& b){
    if(!b.shape||b.meal>=0||b.impact<0||b.age<.17f||b.age>b.ttl-offcutFade)return;
    auto c=begin(g,Source::Offcut,point,Grain::None);
    c.late=b.ttl-offcutFade-b.age<=beat/g.jawTempo();
    stage(g,c);
}
void roof(Game& g,V point,const masonry::Block& b){
    if(b.meal>=0||b.claimed||b.split||b.impact>=0||b.speed.z>-.62f)return;
    auto c=begin(g,Source::Roof,point,Grain::Masonry);
    c.air=true;c.prior=g.roofCatches;
    stage(g,c);
}
namespace {
// Grant a few return strokes beyond an existing boost. The same ten-item
// burst or caught roof still has its own attack, reach and charge rules.
// A second reward chooses the longer tail, never banks a stack of timers.
void wind(Game& g,int strokes){
    if(!strokes)return;
    auto& s=g.streak;
    float taper=std::max(g.flywheel.tension+3.28f,g.flywheel.offcut+1.431f);
    float tail=std::max({g.time,g.flywheel.tension+4.18f,g.flywheel.offcut+1.86f});
    float until=tail+beat*strokes;
    if(until<=s.until)return;
    if(s.until<=g.time)s.start=std::max(g.time,taper-.064f);
    s.until=until;
}
void commit(Game& g,const Contact& c){
    auto& s=g.streak;
    bool meal=c.source==Source::Morsel||c.source==Source::Site;
    if(meal&&(g.swallowed<=c.prior||g.chain<1||g.chainTTL<=0))return;
    if(c.source==Source::Offcut&&g.flywheel.offcut!=c.stamp)return;
    if(c.source==Source::Roof&&(g.lastCatch!=c.stamp||g.roofCatches<=c.prior))return;
    if(c.air){
        if(c.stamp-s.lastAir>volleyGap)s.air=0;
        s.air=uint8_t(std::min(4,int(s.air)+1));
        s.lastAir=c.stamp;
    }else s.air=0;

    Cue mark;
    mark.at=c.stamp;mark.point=c.point;mark.scale=c.scale;
    bool trio=false;
    if(meal){
        // Only primary meals participate. Repeating a material moves the
        // window by one. A successful group spends all three, not just one.
        if(!c.linked||c.stamp-s.lastMeal>mealGap)s.pair={};
        s.lastMeal=c.stamp;
        auto [a,b]=s.pair;
        trio=a!=Grain::None&&b!=Grain::None&&a!=b&&a!=c.grain&&b!=c.grain;
        if(trio){mark.colours={a,b,c.grain};s.pair={};}
        else s.pair={b,c.grain};
        // The physical shear point is known only after grabSmall ran.
        // Never use a coincident secondary contact to decide the combo.
        const auto& touch=g.feeling.touch;
        if(c.source==Source::Morsel&&touch.started==c.stamp&&touch.finished&&
           touch.grain==c.grain&&len2(touch.world-c.point)<.25f*c.scale*c.scale)
            mark.point=touch.world;
    }

    // Keep the most specific readout. The reward is the strongest one
    // earned on this stroke, even for a last-moment catch of a third taste.
    // The first catch already winds the motor in the underlying game.
    int strokes=0;
    auto offer=[&](Link link,int returns){
        if(mark.link==Link::None)mark.link=link;
        strokes=std::max(strokes,returns);
    };
    if(c.air&&s.air>=2)offer(Link::Air,s.air==2?4:8);
    if(c.late&&c.source==Source::Offcut)offer(Link::Edge,5);
    if(c.late&&meal)offer(Link::Last,5);
    if(trio)offer(Link::Trio,7);
    if(c.whole)offer(Link::Whole,5);
    if(c.collapse)offer(Link::Fall,6);
    if(c.air)offer(Link::Air,0);
    if(mark.link==Link::None)return;
    if(mark.link==Link::Air)mark.count=s.air;
    if(mark.link!=Link::Trio)mark.colours.fill(c.grain);
    wind(g,strokes);
    s.cue=mark;
}

bool countDown(const Game& g){
    return g.chain>=shownChain&&g.chainTTL>0&&g.chainTTL<=lead&&
           !g.tow.active()&&!g.onGallery()&&!g.dropping();
}
bool pairReady(const Game& g){
    auto [a,b]=g.streak.pair;
    return a!=Grain::None&&b!=Grain::None&&a!=b&&g.chain>=2&&g.chainTTL>0&&
           g.time-g.streak.lastMeal<=mealGap&&!g.tow.active()&&!g.onGallery()&&!g.dropping();
}
bool ahead(const Game& g,const Food& f,V forward,float reach){
    if(f.eaten>=0||f.size<=0||unsigned(f.kind)>=ItemTotal||(f.p.y<0)!=(g.p.y<0))return false;
    V d=f.p-g.p;
    float limit=reach+foodR[f.kind]*f.size,depth=dotp(d,forward);
    float planar=len2(xy(d));
    if(depth<=0||depth*depth<.49f*planar||planar>limit*limit||
       fabsf(d.z)>g.size*.58f+.09f)return false;
    return (!g.atShop()||(g.p.y<sillY)==(f.p.y<sillY))&&g.canEat(f);
}
void watch(Game& g){
    auto& s=g.streak;
    if(g.relaxed||!g.hasMotion||g.big()||g.food.empty()||(!countDown(g)&&!pairReady(g))){
        s.watched=-1;s.lookAgain=-1;return;
    }
    if(g.time<s.lookAgain)return;
    s.lookAgain=g.time+.081f;
    s.watched=-1;
    V forward=heading(g.yaw),lip=g.mouth();
    float reach=g.biteReach(),best=1.e8f;
    for(int i=0;i<int(g.food.size());++i){
        auto& f=g.food[i];
        if(!ahead(g,f,forward,reach))continue;
        float cost=len2(centre(f)-lip);
        if(cost<best){best=cost;s.watched=i;}
    }
    // Only one architecture query per search. A closed panel or an
    // ambiguous doorway sends the cue back to the jaw, never through it.
    if(s.watched>=0&&!bitepath::open(g,g.food[s.watched].p+Z*.016f))s.watched=-1;
}
const Food* nextFood(const Game& g){
    int i=g.streak.watched;
    if(i>=0&&i<int(g.food.size())){
        auto& f=g.food[i];
        if(ahead(g,f,heading(g.yaw),g.biteReach()))return &f;
    }
    return nullptr;
}
V crown(const Food& f){return centre(f)+Z*(foodR[f.kind]*f.size*.74f);}
V nextPoint(const Game& g){
    if(auto f=nextFood(g))return crown(*f);
    return g.mouth();
}
const char* label(const Cue& c){
    switch(c.link){
        case Link::Edge:return "极限补咬";
        case Link::Last:return "压秒续咬";
        case Link::Trio:return "三味连咬";
        case Link::Whole:return "一口整吞";
        case Link::Fall:return "拆梁连倒";
        case Link::Air:
            return c.count==1?nullptr:c.count==2?"二连空接":c.count==3?"三连空接":"空接不断";
        default:return nullptr;
    }
}
}
Hint hint(const Game& g){
    const auto& c=g.streak.cue;
    float age=g.time-c.at;
    if(age>=0&&age<cueLife){
        if(auto text=label(c)){
            float a=smooth(0,.053f,age)*smooth(0,.216f,cueLife-age);
            return {text,c.point,a,c.link};
        }
    }
    if(countDown(g)){
        float a=smooth(0,.103f,lead-g.chainTTL)*smooth(0,.063f,g.chainTTL);
        return {"续一口",nextPoint(g),a,Link::Warning};
    }
    return {};
}
static void advance(Game& g,float dt){
    auto& s=g.streak;
    if(dt<=0)return;
    // A manual roof volley samples the pose the player saw, just BEFORE
    // Motion advances time. All normal swallows land after the advance.
    auto& c=s.pending;
    if(c.source!=Source::None){
        if(c.stamp==g.time||(c.source==Source::Roof&&c.stamp<=g.time&&c.stamp+dt>=g.time))
            commit(g,c);
        c={};
    }
    if(!g.chain||g.chainTTL<=0)s.pair={};
    if(g.time-s.lastAir>volleyGap)s.air=0;
    watch(g);
}
namespace {
// These are real, depth-tested glints, not screen annotations. They use
// the existing warm lamp geometry. The tint compensates for its amber base.
V4 colour(Grain m){
    switch(m){
        case Grain::Tin:return {.46f,1.22f,3.28f,1};
        case Grain::Fibre:return {1.32f,.89f,.52f,1};
        case Grain::China:return {1.14f,.73f,2.6f,1};
        case Grain::Rubber:return {1.33f,.48f,1.13f,1};
        case Grain::Leaf:return {.46f,1.29f,1.38f,1};
        case Grain::Pulp:return {1.48f,.60f,.32f,1};
        case Grain::Masonry:return {.87f,1.19f,2.42f,1};
        default:return {1.29f,1.19f,1.15f,1};
    }
}
void glint(const Game& g,Shot& out,V p,V dir,float scaleOfMark,V4 tint){
    if(scaleOfMark<=.0001f||dotp(p-g.camera.eye,g.camera.forward)<=g.camera.nearZ)return;
    // The stock glint measures 6 by 6 by 10 mm. Stretch its long axis
    // along the return stroke while keeping its full, rounded section.
    out.moving.add(g.scene->fx[Glint],along(p-dir,p+dir)*
                   scale(v(3.f,3.f,6.f)*scaleOfMark),tint);
}
void closeIn(const Game& g,Shot& out,V point,float remaining){
    float k=clamp(remaining/lead);
    float envelope=smooth(.0f,.12f,k)*smooth(.0f,.19f,1-k);
    float pinch=smooth(0.f,.82f,k);
    for(int side:{-1,1}){
        V outside=g.camera.right*float(side),up=g.camera.up;
        V q=point+g.size*(up*.041f+outside*(.047f+.091f*pinch));
        glint(g,out,q,up+outside*.54f,g.size*envelope*(.81f-.31f*pinch),
              V4{1.37f,1.13f,.86f,1});
    }
}
bool finalEnd(const Game& g,Shot& out){
    // Reuse drawSmall's exact triangle/occlusion result and its carving
    // id. A second nearest-centre search could point at another pencil.
    int index=out.catchEdge.carving;
    if(out.catchMark.w!=2||index<0||index>=int(out.carvings.size()))return false;
    const auto& cut=out.carvings[index].object;
    for(const auto& bit:g.handful){
        auto& b=bit.offcut;
        if(!b.shape||b.shape!=cut||b.meal>=0)continue;
        float left=b.ttl-offcutFade-b.age;
        if(left<=0||left>lead)return false;
        closeIn(g,out,out.catchMark.xyz,left);
        return true;
    }
    return false;
}
void draw(const Game& g,Shot& out){
    if(g.relaxed||!g.hasMotion)return;
    if(finalEnd(g,out))return;
    const auto& c=g.streak.cue;
    float age=g.time-c.at;
    if(c.link!=Link::None&&age>=0&&age<.389f){
        // A small fan closes in towards the original tooth mark. Its root
        // moves only slightly with the lip. Driving on leaves it behind.
        float u=age/.389f;
        float fan=std::sin(pi*u);
        int n=c.link==Link::Trio?3:c.link==Link::Air?std::min(3,int(c.count)):2;
        V right=g.camera.right,up=g.camera.up;
        V drift=g.mouth()-c.point;
        float follow=std::min(1.f,.19f*c.scale/std::max(.001f,len(drift)));
        V root=c.point+drift*(follow*smooth(.18f,.91f,u));
        for(int i=0;i<n;++i){
            float across=float(i)-.5f*float(n-1);
            V dir=up+right*(across*.83f);
            V q=root+c.scale*(dir*(.039f+.114f*fan)+up*(.053f*u)+right*(.041f*across));
            glint(g,out,q,dir,c.scale*fan,colour(c.colours[i]));
        }
    }else if(out.catchMark.w==0&&countDown(g)){
        closeIn(g,out,nextPoint(g),g.chainTTL);
    }else if(out.catchMark.w==0&&pairReady(g)){
        // Two flecks on a third reachable texture teach the combination.
        // Never steer the jaw or scan past a closer, ordinary morsel.
        auto f=nextFood(g);
        if(!f)return;
        auto [a,b]=g.streak.pair;
        Grain third=texture(f->kind);
        if(third==a||third==b)return;
        float k=smooth(.11f,.27f,g.time-g.streak.lastMeal)*smooth(0.f,.18f,g.chainTTL);
        V crest=crown(*f)+g.camera.up*(.027f*g.size);
        float span=.038f*g.size+.23f*foodR[f->kind]*f->size;
        for(int i:{-1,1}){
            V wing=g.camera.right*float(i);
            glint(g,out,crest+wing*span,g.camera.up+wing*.74f,.42f*g.size*k,colour(i<0?a:b));
        }
    }
}
}
} // namespace alley::biteRun

namespace alley {
void Game::linkBites(float dt){biteRun::advance(*this,dt);}
void Game::drawLinks(Shot& out)const{biteRun::draw(*this,out);}
}
