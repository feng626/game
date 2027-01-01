#include "Play.hpp"
namespace alley::venture {
namespace {
using P=Part;using B=Body;
constexpr Recipe recipes[]={
    {P::Cookie,P::Orange,P::Cookie,B::Cake,"橙香夹心"},
    {P::Milk,P::Juice,P::Milk,B::Sundae,"半杯桃奶"},
    {P::Capsule,P::Die,P::Capsule,B::Candy,"扭蛋奇兵"},
    {P::Book,P::Chalk,P::Book,B::Glider,"作业变纸翼"},
    {P::Can,P::Coil,P::Can,B::MixerCar,"一罐发条"},
    {P::Traffic,P::Brick,P::Traffic,B::Roller,"围起一座桥"},
    {P::Tie,P::Wheel,P::Tie,B::SkyTrain,"列车出发"},
    {P::Beet,P::Corn,P::Beet,B::Scarecrow,"红心玉米"},
    {P::Float,P::Can,P::Float,B::Paddle,"两轮一船"},
    {P::Starfish,P::FloatGlass,P::Starfish,B::Orca,"潮间微光"}
};
static_assert(std::size(recipes)==courseRecipes);
}
const Recipe& dish(int i){return recipes[std::clamp(i,0,courseRecipes-1)];}
Task taskFor(const Route& route){
    auto rule=route.rule;
    if(rule==Rule::Practice){
        int shape=std::clamp(route.shape,0,bodyCount-1);
        B who=Body(shape);
        auto motion=technique(who);
        // Each ticket has an attainable order placed beside the first
        // five objects. Metal-only pickups include the electromagnet.
        constexpr P goods[]={P::Cake,P::Orange,P::Pear,P::Bottle,P::Cookie,P::Mug,P::Juice,P::Cereal,
            P::Coin,P::Capsule,P::Wheel,P::Die,P::Book,P::Chalk,P::Coil,P::RubberBall,
            P::Shell,P::Corn,P::Beet,P::Flag,P::Paper,P::Can,P::Box,P::Balloon,P::Pearl,P::Starfish};
        int need=2+shape/27;
        P item=goods[(shape*11+shape/27)%int(std::size(goods))];
        if(who==B::Magnet)item=P::Coil;
        else if(who==B::Clipper)item=P::Wire;
        else if(who==B::Forklift)item=P::Crate;
        else if(who==B::Firetruck)item=P::RubberBall;
        else if(who==B::Loco)item=P::Wagon;
        else if(who==B::Case)item=P::Leg;
        else if(who==B::Fan)item=P::Paper;
        else if(who==B::Submarine)item=P::FloatGlass;
        else if(motion==Trick::Slice&&need==2)item=P::Ruler;
        return {Specific,need,item,type(item).title,true};
    }
    if(rule==Rule::Relay){
        Random r{route.seed?route.seed:117};
        int bonus=r.integer(4);
        switch(r.integer(7)){
            case 0:return {Meals,7+bonus,P::Cookie,"一口接一口"};
            case 1:return {Variety,5+bonus,P::Cookie,"尝到不同种类"};
            case 2:return {Combo,3+bonus,P::Cookie,"单段最高连吃"};
            case 3:return {Heavy,3+bonus/2,P::Cookie,"咬下多口的大件"};
            case 4:return {Doors,1,P::Star,"打开机关拿星章"};
            case 5:return {TrickCount,3+bonus,P::Cookie,"让特技生效"};
            default:return {Special,2+bonus/2,P::Cookie,"吃掉刚被能力碰过的物件"};
        }
    }
    return {Travel,1,P::Star,mission(route.start)};
}
const char* State::challenge()const{
    if(route.rule==Rule::Practice&&response[route.shape]<=0)return "让指定形态的特技生效";
    return order.title;
}
int State::targetAmount()const{return order.need;}
int State::progress()const{
    switch(order.type){
        case Meals:return count;
        case Variety:return found;
        case Combo:return best;
        case Special:return links;
        case Heavy:return trophies;
        case Specific:return taste[int(order.food)];
        case Discover:return secret;
        case Air:return landings;
        case Doors:return stars;
        case TrickCount:return activated;
        default:return finished;
    }
}
void State::record(Game& g,int index){
    int food=int(props[index].part);
    if(g.chain>=3&&previousFood>=0&&lastFood>=0){
        for(int i=0;i<courseRecipes;i++){
            auto& receipt=recipes[i];
            if(previousFood!=int(receipt.a)||lastFood!=int(receipt.b)||food!=int(receipt.c))continue;
            if(dishes&(1u<<i))continue;
            dishes|=1u<<i;
            lastDish=i;dishAt=g.time;
            score+=92;g.charge=1.f;
            if(route.rule!=Rule::Practice)g.unlocked.set(int(receipt.gift));
            g.emit(Sound::Bloom,.36f,1.14f);
            g.emit(Sound::LightBell,.41f,1.41f);
            note(receipt.name,2.431f);
            break;
        }
    }
    previousFood=lastFood;lastFood=food;
}
void State::nextSize(Game& g){
    if(route.rule!=Rule::Open){
        note("在「随心吞」中可以切换体型",1.983f);return;
    }
    goal=goal<.43f?.83f:goal<1.22f?1.58f:goal<2.28f?2.35f:.254f;
    g.impact=.24f;g.emit(Sound::Spring,.49f,1.34f-.21f*goal);
    const auto& st=stops[area];
    if(goal<g.size)return;
    float lip=goal*.297f;
    g.p.x=clamp(g.p.x,-half+lip+.11f,half-lip-.11f);
    if(fabsf(g.p.x)+lip>throat||st.shutter<.65f)
        g.p.y=clamp(g.p.y,start(area)+lip+.14f,start(area+1)-lip-.24f);
}
}
