#include "Play.hpp"
#include "BitePath.hpp"
#include "Muzzles.hpp"
#include "HillHorn.hpp"
#include "WorkshopGuide.hpp"
#include "MarketGuide.hpp"

namespace alley {
static constexpr const char* names[]={"六角螺母","红纽扣","半截铅笔","橡皮擦","汽水瓶盖","螺钉","铜线轴","玻璃珠","干电池","铜钥匙","砂糖橘","蜜橘","铁皮罐","断凳腿","凳横档","大铜线轴","搪瓷盆","甜橘","滚落的西瓜"};
static constexpr int gains[]={1,1,2,2,1,1,3,1,2,2,1,2,3,3,3,6,5,1,2};
static_assert(std::size(names)==ItemTotal&&std::size(gains)==ItemTotal);

const char* nameOf(ItemType k){return names[int(k)];}
Game::Game(const Scene& s):scene(&s){
    food.reserve(256);
    auto put=[&](ItemType k,float x,float y,float a=0,float scale=1){
        food.push_back({road(x,y,.00071f),k,a,scale});
    };
    // The first little cluster frames the player. A curved trail beyond it leads to the stool.
    put(Pencil,-.275,-3.42,-.61);
    put(Nut,-.318,-3.328,-.23,1.19);
    put(Nut,-.276,-3.287,.71,1.13);
    put(Button,.148,-3.346,.21,1.18);
    put(Screw,.102,-3.202,.62);
    put(Marble,-.023,-3.092,.07);
    put(Nut,-.158,-3.016,.425);
    put(Cap,.145,-2.974,-.351);
    put(Pencil,.048,-2.854,-.45);
    put(Eraser,-.226,-2.778,.19);
    put(Button,-.078,-2.67,.35);
    put(Battery,.221,-2.646,.42);
    put(Nut,-.277,-2.517,.62,1.33);
    put(Screw,-.131,-2.434,.02);
    put(Spool,.423,-2.32,.24,.76);
    put(Cap,-.455,-2.096,.41);
    put(Spool,-.692,-1.61,.87);
    put(Button,.703,-1.456,.76);
    put(Eraser,-.361,-1.204,-.12);
    put(Nut,.512,-.765,.7,1.16);
    put(Pencil,-.564,-.465,.6);
    put(Spool,.623,-.56,.4,.83);
    put(Battery,.356,-.22,1.43);
    put(CableDrum,-1.155,-2.035);
    put(Basin,.984,-2.77);
    put(Key,-.899,-2.869,.44,1.12);
    put(Key,.91,-.467,-.42,1.16);
    put(Key,-2.00,3.21,.17,1.83);
    for(int i=0;i<22;i++){
        float x=rng.rnd(-1.89,1.89),y=rng.rnd(-4.89,-4.18);
        put(ItemType(rng.integer(9)),x,y,rng.rnd(-pi,pi),rng.rnd(.9,1.43));
    }
    put(Tin,1.239,-.616,.05,.85);
    put(Tin,-1.404,-3.136,.05,.69);
    for(int i=0;i<11;i++)put(i%3?Tangerine:BigOrange,(i?.77f*sinf(i*.834f):-.69f)+rng.rnd(-.19,.19),.86+i*.881,rng.rnd());
    for(int i=0;i<18;i++){
        put(i%3?BigOrange:Tangerine,rng.rnd(-2.6,2.6),rng.rnd(6.8,15.87),rng.rnd(),rng.rnd(.83,1.36));
    }
    for(int i=0;i<6;i++)put(Tin,1.45*(i%2?1:-1),2.57+i*2.11,rng.rnd(-1,1),.9+i*.099);
    populate();
    focus(16.f/9);
}
Stage Game::stage()const{
    if(finishedTime>=0||afterBarrier())return Stage::Complete;
    if(streetTime>=0)return Stage::Market;
    if(isBus())return freeExit()?Stage::Exit:Stage::Ramp;
    if(fall>=0)return fall<.79?Stage::WaitForFall:Stage::GetBus;
    return points<meal?Stage::Find:Stage::BiteWood;
}
int Game::weakest()const{
    int k=0;float best=1e4;
    for(int i=0;i<4;i++){
        float cost=len(xy(foot(i)-p))+.18f*legHealth[i];
        if(cost<best){k=i;best=cost;}
    }
    return k;
}
const char* Game::objective()const{
    if(roofRun){
        if(!caught[int(K::Home)])return "先咬垮一座吊脚楼";
        if(!caught[int(K::Manor)])return lengthGoal()+.001f<goods(K::Manor).required?"吃到 8.10 米，找花园洋房":"吞下花园洋房";
        if(!caught[int(K::Tower)])return lengthGoal()+.001f<goods(K::Tower).required?"吃到 10.35 米，找百货大楼":"咬垮百货大楼";
        return "三种街屋都尝过了";
    }
    if(sodaRun){
        if(soda.lifted<0)return "咬断支脚，敲响铜铃";
        if(!gone(scene->sodaCrate))return "咬穿木箱";
        if(soda.unlocked>=0)return "穿过卷门上街";
        if(!nearSoda())return "钻进汽水铺";
    }
    if(plan::valid(paper.pin)&&paper.waypoint.valid)return plan::keys[paper.pin].place;
    if(ropeRide())return line.progress>.592f?"跳下去，追 07 路":"摆筐咬果串";
    if(atBasket())return "按空格搭运果筐";
    if(showBasket())return "搭索道回集市";
    if(ropeAir()||treetopRun)return has(Body::Coach)?"追上了！":lengthGoal()<3.95f?"在集市吃到 3.95 米":"追上 07 路公交";
    if(canopyRun)return chute.cast<0?"从金鱼画报飞出去":chute.bounce<0?"落在条纹布篷上":"追齐五个发光金橘";
    if(returnRun){
        if(!has(Body::Ferris))return "从海面扑向摩天轮";
        if(!gone(scene->archID))return p.y>253?"穿江峡，回老街":"咬下红拱桥";
        return !brokenShop()?"冲上岸，吞下修理铺":"红帆到家了";
    }
    if(onGallery())return reelTitle();
    if(dropping())return "落回修理铺";
    if(liftReady())return "按空格上走马灯阁";
    if(needReels())return movie.broken>=0?"捡起掉下的电影盘":"回黄铜升降台上楼";
    if(reelRun&&!has(Body::Toy))return fall<0?"撞倒木凳，拿小巴":"接住红白小巴";
    if(starting())return radioBox.unlatched<0?"咬开收音机的布网":"钻到光里面去";
    if(auto goal=sodaGuide();goal.valid)return goal.name;
    if(auto goal=studioGuide();goal.valid)return goal.name;
    if(sideGoal())return outgrewInset()?"换个矮形态或走正门":
        !unlockedSide()?"先吃零件和发条玩具":insetLane().clear?"从绿门的缺口出去":
        inset.opened<0?"咬穿绿门上的橘子":"再咬宽一点，就能钻过去";
    if(toyHunt){
        if(miniatures()==toyCount)return "玩具到齐了";
        if(points<2)return "先吃地上的零件";
        if(inYard()&&!parade())return yard.activated>=0?"等金锣响":"撞倒彩色积木";
        return target().name;
    }
    if(chasingFish())return "追灯鲤，按住 J";
    if(followGrove())return gardenTitle();
    if(cabinetSide()){
        if(!yard.passable()&&!inYard())return "咬开柜底木栅";
        if(!inYard())return yard.entered<0?"钻进发条天井":"返回木凳";
        if(yard.activated<0)return "撞倒一块彩色积木";
        if(!parade())return "积木正在敲锣";
        if(!has(Body::LionTrain))return lengthGoal()<.345?"吃玩具，长到 35 厘米":"追上醒狮小火车";
        return "看完天井，回去找木凳";
    }
    switch(stage()){
        case Stage::Find:return "吞零件长大";
        case Stage::BiteWood:return "咬断一条凳腿";
        case Stage::WaitForFall:return "接住掉下来的玩具";
        case Stage::GetBus:return "吞下红白公交";
        case Stage::Ramp:return facingThreshold(*this)?"咬开门槛":"推凳板，搭个坡";
        case Stage::Exit:return railReady?"冲上木板，开出店门":"从缺口开出去";
        case Stage::Market:return "追上滚下坡的橘子";
        default:return chapterName();
    }
}
const char* Game::subline()const{
    if(roofRun)return body==Body::Workshop&&caught[int(K::Home)]==0?
        "按 ] 换红帆，按住 J 咬低处":"等屋檐落地后转身点 J 补满特技";
    if(sodaRun&&soda.lifted<0)return "向前走，按住 J 咬断红漆支脚";
    if(plan::valid(paper.pin)&&paper.waypoint.valid)return plan::keys[paper.pin].clue;
    if(ropeRide())return "A D 左右摆筐，按住 J 咬果串，空格跳下";
    if(showBasket()||atBasket())return "回原来大筒车的位置，站进竹筐按空格";
    if(ropeAir())return "方向键修正落点，按空格俯冲";
    if(canopyRun)return chute.cast<0?"沿铜轨往前，按住 J 或 ⇧ 冲出窗户":chute.bounce<0?"快落地时按空格，弹得更远":"只有带金光的五个计分，按住 J 一路追";
    if(returnRun)return !has(Body::Ferris)?"按住 J 咬合，按 B 借风突进":!gone(scene->archID)?"顺着两排蓝浮标回江面，右转去大桥":"上岸后也能行船，按住 8 看正面";
    if(onGallery())return reelHint();
    if(dropping())return "落地后按住 J 接住小巴";
    if(liftReady())return "去找鎏金电影盘，给玩具小巴装放映机";
    if(missingShot()&&p.y>.19f)return "按 B 倒带回去收齐，计时和进度都会保留";
    if(needReels())return movie.broken<0?"升降台在工作台左侧，砸穿木板也算":"靠近滚下来的金盘，按住 J 吃掉";
    if(starting())return radioBox.unlatched<0?"朝发亮的网布按住 J 或鼠标左键":"沿着亮处往前走，光后面有一只发条鼠";
    if(sodaGuide().valid){
        if(nearSoda())return soda.unlocked<0?"对准大弹珠按 J 弹出去，也能冲过去撞倒瓶子":"从卷帘门出去，按回车发射弹珠";
        return soda.lifted<0?"咬断红漆支脚，玻璃珠会敲响铜铃":"木箱的锁松了，咬穿它找汽水铺";
    }
    if(studioGuide().valid)return nearStudio()?(studio.taken<0?"沿榕树旁的木廊找相机，按住 J":"朝玻璃门走，按 B 可以拍照"):"靠近墙上的老相机画片，按住 J";
    if(sideGoal())return outgrewInset()?"绿门太小，换个矮形态或走正门":
        !unlockedSide()?"吃够零件再抓一只发条玩具，或者找红白公交":"按住 J 咬穿，或后退两步按住 ⇧ 冲过去";
    if(toyHunt)return inYard()?"追赶金色标记，按 B 发动玩具特技":"追金色标记，按 X 转身，柜子下有密道";
    if(cabinetSide()){
        if(inYard())return !parade()?"朝彩色积木撞过去，让最后一块敲响金锣":"玩具都能变身，按 G 选一个追，按 F 朝向店门";
        if(yard.passable())return "按 F 对准店门，沿桌子中间开回去";
        return "按住 J 咬开相邻的木条，钻到另一边";
    }
    switch(stage()){
        case Stage::Find:return "靠近零件，按住 J 或鼠标左键";
        case Stage::BiteWood:return "靠近凳脚，按住咬合键连续啃";
        case Stage::WaitForFall:return "小心，车滚下来了";
        case Stage::GetBus:return "靠近它，按住 J 或鼠标左键";
        case Stage::Ramp:return facingThreshold(*this)?"对准门槛，按住 J 咬开缺口":"朝店门顶着木板走，也能直接咬开门槛";
        case Stage::Exit:return railReady?"对准坡道加速，按住 ⇧ 更快":fractured>=4?"从你咬开的缺口驶出去":"加速穿过右边的绿门";
        case Stage::Market:return "吃下八个橘子，看看还能长多大";
        default:return chapterTip();
    }
}
Badge Game::target()const {
    if(roofRun)return roofLead();
    if(sodaRun){
        if(soda.lifted<0){
            int side=trays[0].down(0)?1:0;
            return {pt(chime::base(0),chime::anchor(side)),"红漆支脚",true};
        }
        if(!gone(scene->sodaCrate))return {v(1.366f,-2.42f,.227f),"松动的木箱",true};
        if(soda.unlocked>=0)return {v(fizz::doorX,.37f,.21f),"卷门出口",true};
        if(!nearSoda())return {v(3.256f,fizz::mouthY,.152f),"侧门",true};
    }
    if(plan::valid(paper.pin)&&paper.waypoint.valid)return paper.waypoint;
    if(ropeRide()||showBasket()||atBasket())return lineGoal();
    if((ropeAir()||treetopRun)&&available(scene->busID)&&!gone(scene->busID))return beacon(scene->busID);
    if(canopyRun)return chute.cast<0?windowLead():goldMarker();
    if(chute.cast>=0&&chute.bounce<0&&time-chute.cast<1.23f)return goldMarker();
    if(chute.bounce>=0&&time-chute.bounce<3.12f&&goldCount()<5&&manualGoal<0)return goldMarker();
    if(returnRun)return sailMarker();
    if(onGallery()||liftReady()||needReels())return filmGoal();
    if(reelRun&&!has(Body::Toy))return fall<0?Badge{foot(weakest())+Z*.112f,"木凳",true}:Badge{toy()+Z*.17f,"红白小巴",true};
    if(starting()&&manualGoal<0){
        if(radioBox.unlatched>=0)return {v(radioBox.tornX,radio::y+.32f,.117f),"钻出收音机",true};
        return {v(radio::x,radio::y,.121f),"喇叭布",true};
    }
    if(auto goal=sodaGuide();goal.valid)return goal;
    if(auto goal=studioGuide();goal.valid)return goal;
    if(sideGoal()&&unlockedSide()){
        auto lane=insetLane();
        return {v(lane.x,lane.clear?.402f:-.021f,.227f),lane.clear?"绿门出口":inset.opened>=0?"咬宽缺口":"送货小门",true};
    }
    if(toyHunt)return toyTarget();
    if(chasingFish())return {lampPoint(docks.lanterns)+Z*3.5f,"金灯鲤",true};
    if(followGrove())return gardenGoal();
    if(streetTime<0&&atShop()&&((manualGoal>=seaLayout&&manualGoal<clockLayout)||inYard()||(cabinetSide()&&yard.entered<0)))return toyTarget();
    auto closest=[&](bool key,bool fruit)->Badge{
        const Food *best=nullptr;float d=10000;
        for(const auto& f:food){
            if(f.eaten>=0)continue;
            if(key&&f.kind!=Key)continue;
            if(fruit&&f.kind!=Tangerine&&f.kind!=BigOrange)continue;
            if(!key&&!fruit&&(f.p.y>=.0||f.kind==Tin||f.kind==Spool||!canEat(f)))continue;
            V delta=xy(f.p-p);
            float score=len(delta)*(1.39f-.38f*dotp(heading(viewYaw),unit(delta)));
            if(delta.y<-.19&&!key&&!fruit)score+=.77;
            if(score<d){best=&f;d=score;}
        }
        if(best)return {best->p+Z*(foodR[best->kind]*1.5f+.034f),nameOf(best->kind),true};
        return {};
    };
    switch(stage()){
        case Stage::Find:return closest(false,false);
        case Stage::BiteWood:return {foot(workshopPost(*this))+Z*.135f,"凳腿",true};
        case Stage::WaitForFall:case Stage::GetBus:return {toy()+Z*.206f,"玩具公交",true};
        case Stage::Ramp:
            if(facingThreshold(*this))return {v(0,0,.18),"咬开门槛",true};
            else return {v(0,boardY,.118),"顶着走",true};
        case Stage::Exit:
            if(!railReady&&fractured<4&&inset.opened>=0){
                auto lane=insetLane();
                return {v(lane.x,lane.clear?.38f:-.021f,.214f),lane.clear?"绿门出口":"咬宽缺口",true};
            }
            return {v(!railReady&&fractured>=4?joinery.gap:0,.18f,.255f),"出门",true};
        case Stage::Market:return closest(false,true);
        default:{
            auto routeTo=[&](int id){
                auto target=beacon(id);
                if(win<0||!target.valid)return target;
                // Keep pins across the two maps pointed at the navigable channel until through.
                if(target.point.y<=harborEdge&&p.y>253&&(p.y>323||fabsf(p.x-passX)>47))
                    return Badge{v(passX,245,waterZ+14),"返回江峡",true};
                if(target.point.y>harborEdge+35&&p.y<232&&fabsf(p.x-passX)>57)
                    return Badge{v(passX,205,waterZ+11),"江峡入口",true};
                return target;
            };
            if(manualGoal>=0&&!gone(manualGoal))return routeTo(manualGoal);
            if(chapter()==Goal::Channel||chapter()==Goal::Flying)return ringTarget();
            if(!afterBarrier()&&lengthGoal()+.001f<toll){
                auto fruit=closest(false,true);
                if(fruit.valid)return fruit;
                for(auto& basket:baskets)if(basket.hp)return {basket.base()+Z*.74f,"橘筐",true};
            }
            int next=guide();
            if(next>=0)return market::aroundCorner(*this,next,routeTo(next));
            if(keys<3)return closest(true,false);
            for(auto& box:baskets)if(box.hp)return {box.base()+Z*.71f,"橘筐",true};
            return {};
        }
    }
}
V Game::foot(int j)const{return pt(pose(stoolCenter(),stoolYaw),legOffset(j));}
float Game::lengthGoal()const{
    if(isBus())return std::min(scaleLimit,bonus+std::min(1.64f,.465f+.027f*oranges+.011f*carried));
    return playerLength+.015f*std::min(points,10)+.003f*std::min(std::max(points-10,0),9);
}
V Game::mouth()const{
    const float jaw=tow.active()?BiteFeel::holding(chompAmount(),tow.tension):chompAmount();
    if(body==Body::Case||body==Body::Toy){
        bool toy=body==Body::Toy;
        float a=jaw;
        float nose=toy?.449f:.454f;
        float base=toy?.174f:.139f;
        return p+size*(heading(yaw)*(nose-.039f*a)+Z*(base+(toy?.172f:.181f)*a));
    }
    if(appliance(body)){
        bool tv=body==Body::Telly;
        float b=jaw;
        float high=(tv?.238f:.228f)*propSize(body).z/propSize(body).y;
        return p+size*(heading(yaw)*(.417f-.062f*b)+Z*(high+.186f*b));
    }
    if(body==Body::Workshop){
        float h=2.052f+1.469f*jaw+.062f*sinf(time*3.79f);
        return p+size*(heading(yaw)*.441f+Z*((1.563f+h-.412f)/(2.f*6.55f)));
    }
    if(body==Body::Coach||body==Body::Tram){
        const auto& car=scene->rig[int(body)];
        float arc=.036f+.664f*jaw;
        float rise=car.pivot.z+.736f*sinf(arc);
        return p+size*(heading(yaw)*(.481f-.033f*jaw)+Z*(rise/car.length));
    }
    if(body==Body::ClipperShip){
        float arc=jaw;
        return p+size*(heading(yaw)*(.451f-.024f*arc)+Z*(.135f+.159f*arc));
    }
    if(auto f=muzzle(body);f.valid()){
        V dim=propSize(body);
        float h=(f.center.z+f.radius.z*.52f)*dim.z/dim.y;
        V jaw=v(0,f.center.y+.47f*f.radius.y,h+.02f);
        if(circuit.indoors())jaw=vec(rx(tilt),jaw)+Z*(big()?fabsf(sinf(tilt))*.042f:0.f);
        return p+(heading(yaw)*jaw.y+Z*jaw.z)*size;
    }
    return p+heading(yaw)*(.465f*size)+Z*(size*(isBus()?.137f:.145f));
}
V Game::toy()const{
    if(fall<0)return pt(seatPose(),v(.038,0,.025));
    float t=smooth(.02,1.04,fall);
    V start=pt(pose(stoolCenter(),stoolYaw),v(.038,0,topZ+.022));
    V end=v(stoolX+throwSide*.471,stoolY-.215,.0009);
    V q=mix(start,end,t);
    float f=std::max(0.f,fall-.045f);
    q.z=std::max(.018f*(1-t),start.z-1.33f*f*f);
    if(fall>.528)q.z=.0008f+fabsf(sinf((fall-.528f)*13))*expf(-7.9f*(fall-.528f))*.081f;
    return q;
}
void Game::spray(V point,V direction,Effect effect,int n,float strength){
    for(int i=0;i<n&&debris.size()<230;i++){
        V d=unit(rng.box()+direction*.83+Z*.31f);
        d.z=.23f+.72f*fabsf(d.z);
        Broken part;
        part.type=effect;part.p=point+rng.box(.02,.018,.005);
        part.speed=d*rng.rnd(.38f,1.5f)*strength;part.spin=rng.box(19,19,19);
        part.size=rng.rnd(.33f,1.05f)*std::min(1.66f,strength*1.05f);
        if(big()&&(effect==Dust||effect==Glint)){
            part.size*=clamp(size*1.9f,1.f,71.f);part.speed*=sqrtf(std::max(1.f,size));
        }
        part.ttl=rng.rnd(.44f,1.9f)*(effect==Glint?.51f:1);
        debris.push_back(part);
    }
}
void Game::swallow(Food& f){
    bool caught=hill::catchInAir(*this,f);
    countBite();f.eaten=0;swallowed++;points+=gains[f.kind];pickup=nameOf(f.kind);
    if(isBus())carried+=gains[f.kind];
    if(size<.97f&&f.kind<=Battery&&f.kind!=Marble)grabSmall(f);
    taste(f);
    bool fruit=(f.kind==Tangerine||f.kind==BigOrange||f.kind>=CartOrange);
    bool wood=f.kind==Pencil||f.kind==LegPiece||f.kind==RailPiece;
    bool metal=(f.kind==CableDrum||f.kind==Basin||f.kind==Nut||f.kind==Screw||f.kind==Key||f.kind==Battery||f.kind==Cap);
    if(fruit&&f.kind<CartOrange)oranges++;
    if(caught){
        if(lionCoach()){
            pickup=f.kind==FallenMelon?"橘狮接瓜  ·  快咬":"橘狮接果  ·  快咬";
            if(afterBarrier())charge=std::min(1.f,charge+.154f);
        }else{
            pickup="空接橘子  ·  快咬";
            echo=0;
        }
        flywheel.tension=time-.218f;
        emit(Sound::Ratchet,.34f,1.17f,earPan(f.p));
        emit(Sound::Ding,.39f,1.33f,earPan(f.p));
    }
    V fleck=f.p+Z*.028f,away=-heading(yaw);
    if(fruit){
        const bool melon=f.kind==FallenMelon;
        float r=foodR[f.kind]*f.size;
        V center=f.p+Z*r*(melon?1.f:.92f);
        M frame=pose(center,f.angle)*rx(f.roll);
        if(melon)frame=frame*scale(v(r,r*1.178f,r))*rx(-pi*.5f);
        else frame=frame*scale(v(r,r,r*.938f));
        if(f.kind==Tangerine||f.kind==BigOrange){
            // A rolling orange bursts where its skin meets the lip. The pieces
            // inherit the roll in peel(), the crumbs leave the same surface.
            V direction=unit(mouth()-center);
            if(len2(direction)>.5f)away=direction;
            lastBite=fleck=center+away*r;
        }
        peel(-1-int(&f-food.data()),melon,frame,f.velocity);
    }
    if(f.kind>=CartOrange)bonus+=f.kind==FallenMelon?.007f:.003f;
    if(f.kind==Key){
        keys++;
        if(keys==3){
            prize=time;notify("找齐铜钥匙，车顶装上了发条",2.63f);
            emit(Sound::Horn,.59f,1.13f);bump=.82f;
            spray(p+Z*.25,Z,Glint,45,1.98);
        }else notify(keys==1?"铜钥匙  ·  1 / 3":"铜钥匙  ·  2 / 3",1.74f);
    }
    Sound chew=fruit?(swallowed%3==2?Sound::Fruit:Sound::Crunch):metal?(f.kind==Basin||f.kind==CableDrum?Sound::Dent:Sound::Metal):
                wood?(f.kind==LegPiece?Sound::Split:Sound::SnapDry):Sound::Eat;
    prepareCrunch({chew,fruit?.681f:.72f,rng.rnd(.93,1.1)+.018f*std::min(points,9),
                   clamp(dotp(xy(f.p-p),camera.right)/std::max(.26f,size),-.8f,.8f)});
    if(!toyHunt&&points>=meal&&points-gains[f.kind]<meal){notify(miniatures()?"能咬断凳腿了，也能咬穿右边的绿门":"现在能咬断凳腿了",2.45);bump=std::max(bump,.31f);}
    growth=1;impact=.29;
    if(f.kind==Marble)polish(int(&f-food.data()));
    if(goldOrange(int(&f-food.data()))){
        int count=goldCount();
        pickup="布篷金橘";
        emit(Sound::Ding,.52f,.84f+.143f*count,earPan(f.p));
        if(count==5){
            charge=1;flywheel.tension=time;
            spray(p+Z*size*.54f,Z,Glint,24,1.57f);
            notify(canopyRun?"金鳞全亮了！":"金鳞全亮了！按 B 放电影，把水果吸过来",3.52f);
        }
    }
    spray(fleck,away,fruit?Crumb:metal?Pin:Chip,fruit?13:6,.71);
    spray(mouth(),Z,Glint,f.kind==Key?18:5,.84);
    if(oranges>=8&&streetTime>=0&&finishedTime<0){
        finishedTime=time;
        if(goldCount()!=5||canopyRun)
            notify(available(scene->gateID)?"橘子集齐了，按住 J 咬开石栏":"橘子集齐了，吃到 79 厘米就能咬开石栏",2.7f);
        emit(Sound::Horn,.69f,1.11f);
        spray(p+Z*.25,Z,Glint,39,2.04);
    }
}
void Game::collapse(int i){
    fall=0;brokenLeg=i;throwSide=(i&1)?1:-1;
    spray(foot(i)+Z*.074,-heading(yaw),Chip,22,1.74);
    emit(Sound::Collapse,.84,.79);
    impact=.85;bump=.46;hintTime=0;
}
void Game::transform(){
    Body previous=body;
    if(pocketForm(body)||morphed>=0){prior=body;morphed=time;}
    bool late=isBus();
    if(!late||automatic)body=Body::Toy;
    if(body!=previous)shellChange=time;
    unlocked.set(int(Body::Toy));countBite();if(!late)busTime=time;swallowed++;growth=1;pickup="红白公交";
    bump=1;impact=.52;hintTime=0;
    emit(Sound::Horn,.56,1.26);emit(Sound::Eat,.44,.84);
    spray(toy()+Z*.117,Z,Glint,34,1.54);
    wheelSpin=0;
    if(movie.all()&&body==Body::Toy){
        charge=1;
        notify("放映小巴   ·   按 B 用光束定住前方的车",2.75f);
    }
}
void Game::chew(bool pressed,bool pound){
    if(movie.aboard||dropping())return;
    if(ropeRide()){biteNet(pressed);return;}
    if(onGallery()){
        if(!filmBite(size*(pound?1.177f:.73f)+.045f,pound,pressed)&&!pressed)biting=.211f;
        return;
    }
    if(hasLoft()&&movie.broken>=0&&!movie.all()&&atShop()&&!big()&&filmBite(size*.739f+.041f,pound,pressed))return;
    auto go=[&](V q){
        V d=xy(q-p);
        if(len(d)>.052f&&(len(velocity)<.29f||!isBus())){
            lockAngle=atan2f(d.x,d.y);
            if(starting()&&len2(velocity)>.003f){
                // The side pick-ups can reach the jaw without whipping the
                // whole case around just as the grille starts to open.
                float travelAngle=atan2f(velocity.x,velocity.y);
                lockAngle=wrap(travelAngle+clamp(wrap(lockAngle-travelAngle),-.53f,.53f));
            }else if(!isBus()&&dotp(heading(yaw),unit(d))<-.5f&&len(velocity)>.29f)lockAngle=yaw;
            float assistance=walkingBite?chainHelp:aimHelp;
            if(assistance<1.f)lockAngle=wrap(yaw+wrap(lockAngle-yaw)*assistance);
            safeTurn=.116f*assistance;
        }
        biting=0;bites++;
        if(firstBite<0)firstBite=time;
    };
    float reach=pound?size*1.06f*power(body).reach*(1.f+.113f*hotBite())+.037f:biteReach();
    const V forward=heading(yaw);
    if(fall>=0&&!has(Body::Toy)&&atShop()){
        V bus=toy(),delta=xy(bus-p);
        // A held bite can meet the bus on the way down or on its first bounce.
        // Once it settles, keep the generous pickup even if it rolled past us.
        bool catchable=fall>.39f&&bus.z<=mouth().z+.031f&&dotp(delta,forward)>0.f;
        if((fall>.69f||catchable)&&len(delta)<reach+.13f){
            go(bus);transform();return;
        }
    }
    if(studioBite(reach,pound,pressed))return;
    if(biteDial(pound))return;
    if(chewSpeaker(pound,reach))return;
    if(biteInset(reach,pound,pressed))return;
    // The jaw is wide enough to graze a post at close range. Farther out, favour
    // the post we're facing, not a damaged post behind us. A stomp is radial.
    int post=-1;
    if(!toyHunt&&atShop()&&!big()&&fall<0&&p.z<topZ){
        float best=1e4f;
        for(int i=0;i<4;i++){
            V delta=xy(foot(i)-p);
            float dist=len(delta),ahead=dotp(forward,delta);
            if(dist>reach+.047f)continue;
            if(!pound&&ahead<dist*mix(.16f,.4f,smooth(radius()+.059f,reach+.045f,dist)))continue;
            float score=dist+(pound?0.f:.68f*(dist-ahead))+.028f*legHealth[i];
            if(score<best){best=score;post=i;}
        }
    }
    bool grabbingPost=post>=0&&points>=meal&&
        ((post==joinery.touched&&time-joinery.knock<.44f)||
         (manualGoal<0&&dotp(unit(xy(foot(post)-p)),forward)>.78f));
    if(!grabbingPost&&(fall<0||isBus()||p.y<stoolY-.88f)&&biteToys(reach,pound,pressed))return;
    if(pullDrawer(reach,pound))return;
    if(post>=0&&points>=meal){
        go(foot(post));
        if(chain>0)chainTTL=std::max(chainTTL,1.07f);
        safeTurn=.19f;
        legHealth[post]-=(pound||yard.force>0)?2:1;impact=.54;
        carveLeg(post);
        // Edge bites are lighter and higher. The support still needs four
        // ordinary cuts; only the approach and the shrinking core colour the hit.
        float graze=pound?0.f:1.f-smooth(.24f,.95f,dotp(unit(xy(foot(post)-p)),forward));
        emit(Sound::Wood,.84f-.22f*graze,.78f+.061f*legHealth[post]+.106f*graze,earPan(foot(post)));
        if(legHealth[post]<=0)collapse(post);
        return;
    }
    if(!big()&&biteSoda(reach,pound))return;
    V peg{};
    if(!big()&&biteTray(reach,pound,peg)){
        go(peg);lastBite=peg;
        return;
    }
    if(pressed&&!walkingBite&&!pound&&!rubble.empty()&&volley(reach))return;
    // A deliberate tap on a roof during the relay replenishes the
    // ability. Holding the key keeps the jaw on the next building.
    if(roofRun&&pressed&&!pound&&!walkingBite&&(!rubble.empty()||!spall.empty())){
        V at=O;
        if(biteRubble(reach,at)){
            go(at);lastBite=at;impact=std::max(impact,.32f);
            emit(Sound::Rubble,.277f,1.36f,earPan(at));
            prepareCrunch({Sound::Crunch,.384f,.91f,earPan(at)*.43f},false);
            return;
        }
    }
    if(isBus()&&big()&&eatTown(pound,pressed))return;
    Basket *crate=nullptr;
    V contact=O;
    const bool onFruitRun=isBus()&&!big()&&streetTime>=0&&p.y>.14f&&p.y<17.5f;
    const V jaw=isBus()?mouth():p;
    if(isBus())for(auto &basket:baskets)if(basket.hp){
        V to=xy(basket.base()-p);
        if(len2(to)>(reach+.8f)*(reach+.8f)||p.z-ground(p.y)>.66f)continue;
        // Measure to the actual slats in the tilted crate's own frame.
        // A passing bumper or a bite facing away should leave the crate intact.
        M frame=basket.poseOnStreet();
        V q=pt(simd_inverse(frame),jaw);
        V edge=pt(frame,simd_clamp(q,v(-.3225f,-.2345f,0),v(.3225f,.2345f,.366f)));
        if(len(xy(edge-p))>reach+.054f)continue;
        if(!pound&&!big()&&dotp(forward,unit(to))<.21f)continue;
        crate=&basket;contact=edge;break;
    }
    float inward=p.y<0?forward.y:-forward.y;
    bool atSill=isBus()&&!brokenShop()&&!big()&&fabsf(p.y)<reach+.045f&&fabsf(p.x)<1.02f&&
        fractured<4&&!railReady&&p.z<ledge+.024f&&(pound||inward>.16f);
    auto biteSill=[&](){
        go(v(clamp(p.x,-.747f,.747f),0));
        carveSill(pound?2:1);
        // Stop the approach impulse when the teeth seat in the wood.
        // Otherwise a released tap coasts the front wheels over the cut.
        if(fractured<4&&body==Body::Toy&&streetTime<0&&grounded&&p.y<0&&!pound){
            velocity.y=std::min(0.f,velocity.y);
            velocity.x*=.37f;
        }
    };
    // The battery beside the door can wait while the teeth are in the same cut.
    const auto& lip=joinery.sill;
    if(atSill&&lip.count&&inward>.42f&&fabsf(p.x-lip.stroke[lip.count-1].center.x)<.35f){
        biteSill();return;
    }
    // A second food swept up by a stomp must have the same clear path as the
    // first. Test where the path crosses the wall, even if another exit is open.
    auto blocked=[&](const Food& f){
        if(!bitepath::open(*this,f.p+Z*.016f))return true;
        if(atShop()&&(p.y<sillY)!=(f.p.y<sillY))return true;
        if((p.y<0)==(f.p.y<0)||big()||brokenShop())return false;
        float t=p.y/(p.y-f.p.y);
        float x=mix(p.x,f.p.x,t),z=mix(p.z,f.p.z,t);
        if(fabsf(x)<=doorHalf)
            return z<ledge&&!beyondSill(x)&&!(railReady&&fabsf(x)<.325f);
        if(x>fizz::left&&x<fizz::right)return soda.solid(fizz::Exit,time);
        return !fitsInset(x,z,.013f,.027f);
    };
    auto prized=[&](const Food& f){return f.kind==Key||goldOrange(int(&f-food.data()));};
    Food *choice=nullptr; float score=100;
    for(auto& f:food){
        if(!canEat(f)||(size>1.68f&&f.kind<CartOrange&&f.p.y<0&&!brokenShop()&&!atShop()))continue;
        V d=xy(f.p-p);
        float l=len(d);
        if(l>reach+foodR[f.kind]*f.size||fabsf(f.p.z-p.z)>size*.58f+.09f||blocked(f))continue;
        float facing=dotp(unit(d),forward);
        if(!pound){
            float assist=(pressed&&!walkingBite)?aimHelp:chainHelp;
            if(assist<1.f&&l>size*.126f&&facing<.62f-1.62f*assist)continue;
        }
        if(pressed&&!pound&&!walkingBite&&isBus()&&!onFruitRun){
            float coast=clamp(dotp(velocity-f.velocity,forward)*.056f,.0f,.174f*size);
            if(dotp(d,forward)<-foodR[f.kind]*f.size-coast-.023f*size)continue;
        }
        if(atSill&&!pound&&inward>.65f&&facing<.38f)continue;
        float value=l*(1.18f-.35f*facing);
        if(pressed&&!pound&&!walkingBite&&!onFruitRun&&body!=Body::Fan){
            float miss=std::max(0.f,fabsf(dotp(d,across(yaw)))-foodR[f.kind]*f.size);
            // Score at the actual lip, including the spring case. Very
            // close pieces can still be taken while standing over them.
            float fromEdge=std::max(.0f,len(xy(f.p-mouth()))-foodR[f.kind]*f.size);
            value=.64f*value+.36f*fromEdge+.18f*miss;
        }
        if(onFruitRun&&!pound&&prized(f)){
            // A key or an airborne gold orange at the lip still wins over the trail.
            if(facing>.65f&&len2(xy(f.p-jaw))<size*size*.10f)value*=.49f;
        }else if(onFruitRun&&!pound&&(f.kind==Tangerine||f.kind==BigOrange||f.kind==Tin)){
            // Let a fast pass finish under the wheels, within the ordinary
            // reach test. Stopping or turning away ends the forward overlap.
            float closing=std::max(.0f,dotp(velocity-f.velocity,forward));
            float trail=f.kind==Tin?0.f:std::min(.41f*size,.11f*closing);
            float r=foodR[f.kind]*f.size;
            if(dotp(d,forward)<-r-trail)continue;
            if(facing<.08f&&fabsf(dotp(d,across(yaw)))>size*.49f+r)continue;
            float toLip=len(xy(f.p-jaw));
            value=.66f*l+.34f*toLip;
            if(f.kind!=Tin&&oranges<8)value*=.72f;
        }
        if(value<score){score=value;choice=&f;}
    }
    if(crate){
        // Continue a cut while facing the slats. Steering away releases it.
        bool continuing=crate->hp<3&&dotp(forward,unit(xy(contact-p)))>.35f;
        bool prize=choice&&prized(*choice);
        bool nibble=choice&&(choice->kind==Tangerine||choice->kind==BigOrange)&&
                    len(xy(choice->p-jaw))<size*.48f;
        if(pound||big()||(!prize&&(!nibble||continuing))){
            go(contact);hitBasket(*crate,pound?3:1,true);return;
        }
    }
    // A small mouth can catch a strand on the near face. A deliberate
    // bite aimed at the reel has priority over a stray nut behind the jaw.
    // The wood remains solid and keeps its ordinary meal and size threshold.
    if(atShop()&&!onGallery()&&!big()&&!pound&&!walkingBite&&p.x<-.41f&&p.y< -1.25f&&p.y> -2.82f){
        for(auto& f:food)if(f.kind==CableDrum&&f.eaten<0&&!canEat(f)&&!blocked(f)&&!throughSpeaker(f.p)){
            int k=winding::pulled(f.roll);
            if(k>=winding::pulls)break;
            V d=xy(f.p-p);
            float dist=len(d);
            // A long toy stops on its two bumper circles. Measure the same
            // reach from the front bumper instead of its wider centre alone.
            float gap=dist-radius();
            if(isBus())gap=std::min(gap,len(d-forward*size*.303f)-size*.222f);
            if(p.z>f.p.z+.38f||gap>.276f||dotp(forward,d)<.61f*dist)break;
            if(choice){
                V near=xy(choice->p-p);
                if(dotp(near,forward)>.48f*len(near)&&len(near)<dist-.13f)break;
            }
            go(f.p);
            f.roll=winding::travel(++k);
            leaveMark(-1,int(&f-food.data()),true);
            if(k==winding::pulls){
                flywheel.tension=std::max(flywheel.tension,time-.218f);
                emit(Sound::Ding,.43f,1.33f,earPan(f.p));
                notify("铜线拉满，快咬启动",1.84f);
            }else notify(k==1?"咬住铜线  1 / 3":"再拉一口  2 / 3",1.47f);
            return;
        }
    }
    if(pressed&&!walkingBite&&!pound&&size<.96f&&atShop()&&(!choice||!prized(*choice))){
        // Only a deliberate re-press on an end at the lips can outrank a
        // fresh pickup. A held or assisted bite still clears the trail.
        V fragment=O;
        if(biteSmall(reach,fragment,true)){
            go(fragment);lastBite=fragment;return;
        }
    }
    if(choice){
        go(choice->p);biteRun::food(*this,*choice);swallow(*choice);
        if(pound||size>1.41f||body==Body::Fan)for(auto& f:food){
            if(!canEat(f)||len(f.p-p)>=reach||blocked(f))continue;
            if(pressed&&!pound&&body!=Body::Fan){
                if(dotp(xy(f.p-p),forward)<-.078f*size)continue;
                if(!walkingBite&&!onFruitRun&&len2(xy(f.p-mouth()))>.067f*size*size)continue;
            }
            if(brokenShop()||size<1.68f||f.p.y>0||f.kind>=CartOrange)swallow(f);
        }
        return;
    }
    if(atSill){biteSill();return;}
    if(isBus()&&!big()&&eatTown(pound,pressed))return;
    // Holding the jaw while approaching hard material should make the first
    // contact audible. Only deliberate taps should repeat the blocked sound.
    if(post>=0&&(pressed||pound||!joinery.legs[post].count)){
        go(foot(post));
        if(!joinery.legs[post].count)carveLeg(post,true);
        else emit(Sound::SnapDry,.28f,1.27f,earPan(foot(post)));
        impact=.24f;
        notify("只啃下一层漆，再吃几个零件",1.55f);
        return;
    }
    if(size<.71f&&atShop())for(const auto& f:food){
        if(f.eaten>=0||(f.kind!=CableDrum&&f.kind!=Basin)||blocked(f)||throughSpeaker(f.p))continue;
        V delta=xy(f.p-p);float dist=len(delta);
        if(dist>=radius()+.294f||(!pound&&dotp(forward,delta)<.16f*dist)||
           p.z>f.p.z+(f.kind==Basin?.143f:.38f))continue;
        int id=int(&f-food.data());
        auto mark=std::find_if(marks.begin(),marks.end(),[&](const auto& m){return m.loose==id;});
        if(mark!=marks.end()&&!pressed&&!pound)continue;
        go(f.p);
        if(mark!=marks.end()&&time-mark->bitten<.93f)emit(Sound::Dent,.25f,1.08f,earPan(f.p));
        else leaveMark(-1,id);
        impact=.24f;
        notify("长到 71 厘米再来试试",1.7f);
        return;
    }
    if(pressed||pound){
        go(p);
        // A deliberate follow-up can take a settled piece. Keep the same
        // game clock, random draw and aim as an otherwise empty tap.
        float pitch=rng.rnd(.95,1.06);
        V fragment{};
        if(biteBoard(pound,fragment)){
            lastBite=fragment;
            prepareCrunch({Sound::SnapDry,.465f,1.23f*pitch,earPan(fragment)});
            breakSurface(fragment,Break::Timber,.267f);
        }else if(pressed&&!walkingBite&&!pound&&biteSmall(reach,fragment)){
            lastBite=fragment;
        }else if(pressed&&!pound&&potsherds.pick(*this,reach,bitepath::open,fragment)){
            lastBite=fragment;
            emit(Sound::China,.31f,pitch*1.16f,earPan(fragment));
            prepareCrunch({Sound::Clack,.216f,1.31f*pitch,earPan(fragment)*.32f},false);
        }else if(pressed&&!pound&&biteRubble(reach,fragment)){
            lastBite=fragment;
            emit(Sound::Rubble,.277f,pitch*1.36f,earPan(fragment));
            prepareCrunch({Sound::Crunch,.384f,pitch*.91f,earPan(fragment)*.43f},false);
            impact=std::max(impact,.32f);
        }else if(pressed&&!pound&&biteChip(reach,fragment)){
            lastBite=fragment;
            prepareCrunch({Sound::Crunch,.342f,pitch*1.08f,earPan(fragment)},false);
            impact=std::max(impact,.272f);
        }else if(!pound&&hill::inFlight(*this)){
            // Anticipation is visual only. Do not spend the first catch on
            // a full empty bite if J arrived just before the first orange.
            biting=.214f;airJaw=0;airDelay=.246f;
        }else emit(bites%2?Sound::Click:Sound::Click2,.44f,pitch);
    }else biting=.214f;
}
}
