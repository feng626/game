#include "Passport.hpp"
#include <numeric>

namespace alley::passes {
using P=venture::Part;
namespace {
template<class Range> bool validScores(const Range& a){
    return std::all_of(std::begin(a),std::end(a),[](int i){return i>=0&&i<=99'999'999;});
}
constexpr int lowBits(int count){return (1<<count)-1;}
int ticks(float f){return int(clamp(f*100.f,1.f,99'999'999.f));}
void mark(int& previous,int count){
    if(previous==0||previous>count)previous=count;
}
}
int Record::discovered(int a,int b)const{
    a=std::clamp(a,0,entries);b=std::clamp(b,a,entries);
    return int(std::count_if(items.begin()+a,items.begin()+b,[](int i){return i>0;}));
}
int Record::seals()const{
    return int(std::count_if(emblems.begin(),emblems.end(),[](int i){return i>0;}));
}
int Record::journeys()const{return std::popcount(unsigned(places));}
bool Record::valid()const{
    int limits[]={finished,eaten,best,rare,fastest,crashes,doors,throws,changes};
    return !(places&~lowBits(venture::stations))&&!(medals&~lowBits(StampCount))&&
        !(dishes&~lowBits(venture::courseRecipes))&&validScores(limits)&&validScores(items)&&
        validScores(emblems)&&validScores(high);
}
void Record::see(const Game& g,bool won){
    auto earn=[&](int i,bool condition){if(condition)medals|=1<<i;};
    if(g.streak.cue.link==biteRun::Link::Trio)earn(Horizon,true);
    earn(Handful,g.tow.thrown>0);
    throws=std::max(throws,g.tow.thrown);
    if(!g.circuit.indoors()){
        std::array<int,ItemTotal> tasted{};
        for(auto& f:g.food){
            if(f.eaten>=0&&unsigned(f.kind)<ItemTotal)++tasted[int(f.kind)];
        }
        for(int i=0;i<ItemTotal;i++)items[i]=std::max(items[i],tasted[i]);
        for(int i=0;i<kindCount;i++)items[ItemTotal+i]=std::max(items[ItemTotal+i],g.caught[i]);
        best=std::max(best,g.bestChain);
        eaten=std::max(eaten,g.swallowed);
        int strikes=g.wreckage.chainHits;
        crashes=std::max(crashes,strikes);
        earn(LightHouse,strikes>=1);earn(UnderBridge,strikes>=3);earn(Updraft,strikes>=8);
        if(g.circuit.outdoors()){
            int mode=int(g.circuit.route.rule);
            high[mode]=std::max(high[mode],g.circuit.score);
            if(won&&g.circuit.done)finished=std::min(99'999'999,finished+1);
        }
        return;
    }
    const auto& line=g.circuit;
    for(int i=0;i<venture::kinds;i++)
        items[shops+i]=std::max(items[shops+i],line.taste[i]);
    for(int i=0;i<venture::stations;i++)if(line.stops[i].stamped>=0)places|=1<<i;
    dishes|=line.dishes;
    earn(OldTrick,line.dishes!=0);
    rare=std::max(rare,line.secret);
    doors=std::max(doors,line.stars);changes=std::max(changes,line.scales);
    best=std::max(best,line.best);
    eaten=std::max(eaten,line.count);
    earn(DayTrip,line.stars>=1);earn(AllAboard,journeys()==venture::stations);
    Rule rule=line.route.rule;
    int game=int(rule);
    if(game<0||game>=venture::rules)return;
    high[game]=std::max(high[game],line.score);
    earn(InTime,rule==Rule::Clock&&line.stars>=2&&line.elapsed<=120.1f);
    earn(LowRoof,rule==Rule::Light&&line.stars>=3);
    if(!won||!line.done)return;
    if(rule==Rule::Practice||rule==Rule::Relay){
        if(line.progress()<line.targetAmount()||(line.order.power&&line.activated<1))return;
        if(rule==Rule::Practice){
            if(unsigned(line.route.shape)<bodyCount)mark(emblems[line.route.shape],ticks(line.elapsed));
            earn(Round,true);
        }else earn(Glide,true);
    }
    if(rule==Rule::Reverse)earn(Curve,line.goal<=.25f);
    earn(Loop,rule==Rule::Remix&&line.secret>=10);
    if(line.stars==venture::stations&&rule!=Rule::Open){
        earn(WholeRoute,true);earn(NewWave,line.secret>=3);
        if(rule==Rule::Route&&line.route.start==0)mark(fastest,ticks(line.elapsed));
    }
    finished=std::min(99'999'999,finished+1);
}
const char* Record::name(int i){
    if(i<0||i>=entries)return "";
    if(i<ItemTotal)return nameOf(ItemType(i));
    if(i<shops)return catalog[i-ItemTotal].name;
    return venture::type(P(i-shops)).title;
}
int Record::station(int i){
    if(i<shops||i>=entries)return -1;
    P p=P(i-shops);
    if(p==P::Peach||p==P::Pear)return venture::Grocer;
    if(p<=P::Kettle||p==P::Bottle||p==P::Pot||p==P::Fridge||p==P::Leg||p==P::Top||
       p==P::Drawer||p==P::Tap||p==P::Bell||p==P::Coin||p==P::Ruler||p==P::Star)return venture::Kitchen;
    if(p==P::Melon||p==P::Tractor||p==P::Bushel||p==P::Corn||p==P::Hay||p==P::Beet||p==P::Tank)return venture::Farm;
    if(p<=P::Cereal||p==P::Shelf||p==P::Crate)return venture::Grocer;
    if(p==P::Paper||p<=P::Flag||p==P::Balloon||p==P::Sofa||p==P::SwiftPin)return venture::Toys;
    if(p<=P::Desk||p==P::Strut)return venture::School;
    if(p==P::Wire||p==P::Gate||p==P::Locker||p==P::Coil||p==P::Gear||p==P::Belt||p==P::Beam||p==P::Drum||p==P::Hook)
        return venture::Foundry;
    if(p==P::Signal||p==P::Rail||p==P::Tie)return venture::Trains;
    if(p==P::Lid||p==P::Valve||p==P::Tube||p==P::Float)return venture::Drain;
    if(p>=P::SeaFan)return venture::Reef;
    return venture::Works;
}
const char* Record::source(int i){
    if(i<0||i>=entries)return "";
    if(i<shops){
        if(i<ItemTotal)return i==CartOrange?"甜橘摊":i==FallenMelon?"瓜果街":"江桥修理铺";
        auto k=K(i-ItemTotal);
        if(k<=K::Fan)return "江桥修理铺";
        if(windup(k))return "发条天井";
        if(garden(k))return "山坡橘园";
        auto b=goods(k).form;
        if(flightForm(b)||b==Body::SkyWhale||b==Body::Palace)return "晴空航线";
        if(marineForm(b))return "江心游乐港";
        if(k>=K::Dock&&k<=K::Arch)return "码头与江面";
        return "江桥街区";
    }
    return venture::name(station(i));
}
bool Record::rareItem(int i){
    if(unsigned(i)>=entries)return false;
    if(i<ItemTotal)return i==Key||i==FallenMelon;
    if(i<shops){auto k=K(i-ItemTotal);return windup(k)||garden(k)||goods(k).hp>=8||k==K::Liner;}
    P p=P(i-shops);return p==P::Pearl||p==P::Star||p==P::Coin||p==P::Capsule||p==P::Treasure||p==P::SwiftPin;
}
const char* Record::material(int i){
    if(i<0||i>=entries)return "";
    if(i<ItemTotal){
        constexpr const char* labels[]={"钢铁","树脂","木料","橡胶","金属","钢铁","漆木","玻璃",
            "金属","黄铜","果肉","果肉","铁皮","木料","木料","铜线","搪瓷","果肉","果肉"};
        return labels[i];
    }
    if(i<shops){
        constexpr const char* labels[]={"木料","陶瓷","金属","树木","果肉","软料","石材"};
        return labels[int(catalog[i-ItemTotal].material)];
    }
    constexpr const char* labels[]={"木料","金属","玻璃","陶瓷","织物","橡胶","果肉","糕点","纸张","绳线","水","石材"};
    return labels[int(venture::type(P(i-shops)).surface)];
}
float Record::length(int i){
    if(i<0||i>=entries)return 0;
    if(i<ItemTotal)return foodR[i]*2.f;
    if(i<shops)return catalog[i-ItemTotal].required;
    return simd_reduce_max(venture::type(P(i-shops)).size);
}
ModelList::ModelList(const Game& g,int filter,const Record* stamps){
    for(int i=0;i<bodyCount;i++){
        Body b=Body(i);
        bool wet=(b>=Body::Launch&&b<=Body::Liner)||(b>=Body::Swan&&b<=Body::Submarine)||b==Body::Paddle;
        bool sky=flightForm(b)||b==Body::Lantern||b==Body::Rocket||b==Body::Palace||b==Body::SkyWhale;
        bool kitchen=windup(b)||appliance(b)||b==Body::Case||b==Body::Toy||b==Body::Fan||b==Body::CameraBox;
        bool certified=stamps&&stamps->emblems[i];
        bool include=filter==All||(filter==Unlocked&&g.has(b))||(filter==Missing&&!g.has(b))||
            (filter==Certified&&certified)||(filter==New&&!certified)||(filter==Water&&wet)||
            (filter==Sky&&sky)||(filter==Workshop&&kitchen)||(filter==Land&&!wet&&!sky&&!kitchen);
        if(include)ids[count++]=i;
    }
}
int ModelList::row(int key)const{
    for(int i=0;i<count;i++)if(ids[i]==key)return i;
    return 0;
}
void Index::list(const Record& book){
    total=0;
    for(int i=0;i<entries;i++){
        bool from=group==0||(group==1&&i<ItemTotal)||(group==2&&i>=ItemTotal&&i<shops)||
                  (group==3&&i>=shops)||(group==4&&Record::rareItem(i));
        if(!from)continue;
        if(filter!=0&&book.owns(i)!=(filter==1))continue;
        matches[total++]=i;
    }
    page=std::clamp(page,0,pages()-1);
    int offset=page*perPage,limit=std::min(total,offset+perPage);
    if(!total||std::find(matches.begin()+offset,matches.begin()+limit,chosen)==matches.begin()+limit)
        chosen=at(offset);
}
void Index::next(int advance){
    page=(page+pages()+(advance%pages()))%pages();chosen=at(page*perPage);
}
void Pass::seed(uint32_t value){
    if(value==0)value=3849;
    code=int(value%999983u)+1;
    ticket.seed=uint32_t(code);
}
void Pass::reroll(bool shuffle){
    Random random{uint32_t(code)*69557u+613u};
    seed(random.get());
    if(shuffle){
        ticket.cellar=-1;
        ticket.start=random.integer(venture::stations);
        ticket.shape=random.integer(bodyCount);
        ticket.rule=Rule::Relay;
    }
}
// The report previews one concrete ticket. Derive it from the run, not
// from a pending menu edit or how often the report happens to redraw.
Ticket Pass::onward(const Ticket& previous)const{
    Random rng{previous.seed*69557u+613u};
    Ticket next;
    next.seed=rng.get()%999983u+1;
    next.keep=previous.keep;
    switch(previous.rule){
        case Rule::Practice:{
            next.rule=Rule::Practice;
            for(int i=1;i<=bodyCount;++i){
                int shape=(std::max(0,previous.shape)+i)%bodyCount;
                if(!record.emblems[shape]&&shape!=previous.shape){
                    next.shape=shape;next.start=(shape*13+shape/10)%venture::stations;
                    break;
                }
            }
            if(next.shape<0)next.rule=Rule::Relay;
            break;
        }
        case Rule::Sprint:next.rule=Rule::NightWalk;next.start=rng.integer(venture::stations);break;
        case Rule::NightWalk:next.rule=Rule::Remix;break;
        case Rule::Route:next.rule=Rule::Remix;break;
        case Rule::Remix:next.rule=Rule::Light;break;
        case Rule::Light:next.rule=Rule::Reverse;break;
        case Rule::Reverse:next.rule=Rule::Clock;break;
        case Rule::Clock:next.rule=Rule::Sprint;break;
        case Rule::Relay:next.rule=Rule::Relay;break;
        default:next.rule=Rule::Route;break;
    }
    if(next.rule==Rule::Relay){
        next.start=rng.integer(venture::stations);
        next.shape=rng.integer(bodyCount);
        if(previous.shape==next.shape)next.shape=(next.shape+1)%bodyCount;
    }
    if(next.shape<0)next.shape=int(venture::recommended(next.rule,next.start));
    return next;
}
Ticket Pass::pick()const{
    auto result=ticket;
    if(result.shape<0||result.shape>=bodyCount)result.shape=int(venture::recommended(result.rule,result.start));
    return result;
}
}
