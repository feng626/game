#include "Play.hpp"
#include "MarketGuide.hpp"
#include <limits>
namespace alley {
Goal Game::chapter()const{
    if(finishedTime<0&&!afterBarrier())return Goal::Intro;
    if(!afterBarrier())return Goal::Barrier;
    if(!has(Body::Coach))return lengthGoal()+.001<goods(K::Bus).required?Goal::Market:Goal::Chase;
    if(!brokenShop())return Goal::Return;
    if(!has(Body::Clock))return lengthGoal()+.001<goods(K::Clock).required?Goal::Blocks:Goal::Clock;
    if(!has(Body::Launch))return Goal::Wharf;
    if(!has(Body::Liner))return lengthGoal()+.001<goods(K::Liner).required?Goal::River:Goal::Liner;
    if(!has(Body::Arch))return Goal::Arch;
    if(!passed)return Goal::Channel;
    if(!parkOpen())return Goal::Park;
    if(!has(Body::Ferris))return Goal::Wheel;
    if(!has(Body::Seaplane))return Goal::Plane;
    if(rings<3)return Goal::Flying;
    if(!has(Body::Palace))return Goal::Palace;
    if(!has(Body::SkyWhale))return Goal::Finale;
    return Goal::Done;
}
const char* Game::chapterName()const{
    switch(chapter()){
        case Goal::Barrier:return available(scene->gateID)?"咬开坡底石栏":"吃到 79 厘米";
        case Goal::Market:return "吃遍集市，长到 3.95 米";
        case Goal::Chase:return "追上江桥 07 路";
        case Goal::Return:return "回头，吞掉江桥修理铺";
        case Goal::Blocks:return "吃楼房，长到 11.85 米";
        case Goal::Clock:return "咬下广场钟楼";
        case Goal::Wharf:return "下江，吞一艘小火轮";
        case Goal::River:return "横扫船队，长到 23.45 米";
        case Goal::Liner:return "吞下远航号";
        case Goal::Arch:return lengthGoal()<32?"长到 32 米":"咬下江桥的大红拱";
        case Goal::Channel:return "沿蓝浮标驶出江峡";
        case Goal::Park:return "集齐游园三宝";
        case Goal::Wheel:return lengthGoal()<55?"吃到 55 米":"吞下环江摩天轮";
        case Goal::Plane:return "去吃逐浪水上机";
        case Goal::Flying:return sky()?"飞过三道金环":"按空格起飞";
        case Goal::Palace:return !sky()?"按空格起飞去天宫":lengthGoal()<89?"吃到 89 米":"飞向云上天宫";
        case Goal::Finale:return sky()?"吞下驮城云鲸":"按空格起飞找云鲸";
        case Goal::Done:
            if(formCount()<bodyCount)return "收集剩余形态";
            if(keys<3)return "找齐三把铜钥匙";
            if(burstCount()<2)return "打破两个橘筐";
            if(buildingCount<50)return "再吃几栋楼";
            if(swallowed<1000)return "达成千口之旅";
            if(swallowed<1500)return "咬下第 1,500 件物品";
            if(bestChain<30)return "连续吞下 30 件";
            return "自由漫游";
        default:return "出发";
    }
}
const char* Game::chapterTip()const{
    if(chasingFish())return "跟着江上的七盏鲤鱼灯，按住 J 收灯，按 B 加速";
    if(followGrove()){
        if(irrigation()<3)return "跟着金色菱形开闸，咬穿茶篱就能抄近道";
        if(!has(Body::BucketWheel))return "顺着三条竹渠找水车，按 B 震落蜜橘";
        return "孔雀沿着水池绕圈，切到它前面按住 J";
    }
    switch(chapter()){
        case Goal::Barrier:return "按住 J 咬开石栏，打碎果筐还能吃到更多橘子";
        case Goal::Market:return "先吃路边摊，再咬邮车和雪糕车";
        case Goal::Chase:return route07.held>time?"车停了，贴近车身按住 J":
            town[scene->busID].hp<goods(K::Bus).hp?"对准车身按住 J，接着咬":
            route07.count()<3?"追上就能咬，捡齐三张车票还能让车停下":"在街口拦车，贴近车身按住 J";
        case Goal::Return:return "开回出发的修理铺，对准门面按住 J";
        case Goal::Blocks:return "现在房子也是食物，空格跳起再按一次下砸";
        case Goal::Clock:return "瞄准报时钟楼，多咬几次，或者用 B 震动地面";
        case Goal::Wharf:return "沿坡到码头，直接开进江里也能漂起来";
        case Goal::River:return "去追龙舟、帆船和江心的货轮，按住 ⇧ 加速";
        case Goal::Liner:return "长鸣汽笛，在江上寻找两座大烟囱";
        case Goal::Arch:return "吃饱后靠近红色钢桥，按住咬合键";
        case Goal::Channel:return "顺着蓝色浮标穿过峡谷，去游乐港";
        case Goal::Park:return "收集小火车、缆车和旋转木马，顺序随你";
        case Goal::Wheel:return "找到最高的摩天轮，按 B 接着按住 J";
        case Goal::Plane:return "沿着水上跑道去找黄色的水上飞机";
        case Goal::Flying:return sky()?"朝金环中心飞，飞行高度会自动调整":"按空格切换飞行，按 B 向前冲刺";
        case Goal::Palace:return "吞掉空中飞艇和列车，向云上天宫前进";
        case Goal::Finale:return "追上背着整座城市的云鲸，按住 J 咬住它";
        case Goal::Done:return compact?"按 Z 恢复体型，按 G 找未收集的形态":"按 Z 缩小体型回老街，按 G 选目标";
        default:return "按 G 翻开图鉴，切换已经收集的形态";
    }
}
float Game::nextLength()const{
    switch(chapter()){
        case Goal::Barrier:return toll;
        case Goal::Market:case Goal::Chase:return goods(K::Bus).required;
        case Goal::Return:return goods(K::Workshop).required;
        case Goal::Blocks:case Goal::Clock:return goods(K::Clock).required;
        case Goal::Wharf:return goods(K::Launch).required;
        case Goal::River:case Goal::Liner:return goods(K::Liner).required;
        case Goal::Arch:return goods(K::Arch).required;
        case Goal::Channel:case Goal::Park:case Goal::Wheel:return 55;
        case Goal::Plane:return 62;
        case Goal::Flying:case Goal::Palace:return 89;
        case Goal::Finale:return 101;
        default:return scaleLimit;
    }
}
const char* Game::district()const{
    if(nearSoda())return "叮当汽水铺";
    if(onGallery())return "走马灯阁";
    if(amongTrees())return "山坡橘园";
    if(p.y< -82.f)return "南坡里";
    if(inYard())return "发条天井";
    if(p.y>harborEdge){
        if(p.y<372)return "江峡航线";
        if(p.y<590)return p.x< -200?"西湾乐园":p.x>200?"东湾乐园":"江心游乐港";
        if(p.y<736)return "水上机场";
        if(p.y<988)return sky()?"晴空航线":"白浪航道";
        return sky()?"云鲸之城":"百灯湾";
    }
    if(p.y>quay){
        if(fabsf(p.x-bridgeX)<12)return "江桥主跨";
        return p.y>152?"远航航道":"竞渡水道";
    }
    if(p.y>75)return p.x>54?"东货场":p.x<-53?"西渡口":"江桥码头";
    if(p.x<-52)return p.y<20?"望江西山":"青石巷";
    if(p.x>52)return p.y<20?"东山新村":"电车总站";
    if(nearStudio()&&p.y<0)return "榕树照相馆";
    if(p.y<0)return atShop()||len(xy(p))<6?"江桥修理铺":"后山里";
    if(p.y<19.55&&fabsf(p.x)<10)return "江桥街";
    if(fabsf(p.x-signalX)<19&&fabsf(p.y-signalY)<15)return "钟楼广场";
    return p.y<26?"南站路":p.y>58?"滨江大道":"甜橘集市";
}
void Game::updateChapter(){
    if(returnRun)return;
    if(firstGate<0&&streetTime>=0&&p.y>17.12f){
        firstGate=time;
        if(finishedTime<0)finishedTime=time;
        notify(market::trickReady(*this)&&!canProject()&&power(body).trick==Trick::Pulse?
               "甜橘集市   ·   按 B 吞掉周围的小物件":"甜橘集市   ·   先吃路边摊，再咬小车",3.1);
    }
    if(manualGoal>=0&&gone(manualGoal))manualGoal=-1;
    if(hover>0&&body!=Body::Lantern&&power(body).trick!=Trick::Loft)hover=0;
    int next=int(chapter());
    if(progress!=next){
        progress=next;sectionTime=time;
        milestones[next]=activeTime;
        if(next==int(Goal::Chase))notify("能咬公交了！追上按住 J，集齐三张票还能停车",3.6f);
        if(next==int(Goal::Clock)){
            emit(Sound::Chime,.55f,1.f,clamp((signalX-p.x)/35,-1,1));
            notify("钟楼开始报时了，循着钟声找它",3.6f);
        }
        if(next==int(Goal::Liner))notify("远航号来了，看看江心的烟囱",3.6f);
        if(next>=int(Goal::Channel)&&win<0){
            win=time;winClock=activeTime;
            emit(Sound::Steam,.79f,.89f);
            hintTime=0;
        }
        if(next==int(Goal::Park))notify("游乐港开园了，去找缆车、火车和旋转木马",3.62);
        if(next==int(Goal::Wheel))notify("游园三宝集齐了，摩天轮可以吃了",2.89);
        if(next==int(Goal::Plane))notify("顺着明灯找到海上的起飞跑道",2.86);
        if(next==int(Goal::Flying))notify("按空格起飞，朝第一个金环飞过去",3.19);
        if(next==int(Goal::Palace))notify("三环穿越成功，天宫的入口打开了",2.91);
        if(next==int(Goal::Finale))notify("天宫收入囊中，驮城云鲸现身了",3.14);
        if(next==int(Goal::Done)&&finishedAt<0){
            finishedAt=time;finalClock=activeTime;emit(Sound::Steam,.85,.726);hintTime=0;
        }
    }
}
Badge Game::beacon(int id)const{
    if(id<0||gone(id))return {};
    const auto& spec=scene->sites[id];
    auto& state=town[id];
    V at=state.pos+Z*(spec.half.z*1.92f+.06f);
    if(spec.kind==K::Workshop)at=v(0,.255f,3.2);
    if(spec.kind==K::Arch)at.z=waterZ+23;
    return {at,goods(spec.kind).name,true};
}
int Game::guide()const{
    if(returnRun)return sailTarget();
    if(chasingFish())return -1;
    if(followGrove())return gardenGuide();
    auto next=chapter();
    if(next==Goal::Chase)return scene->busID;
    if(next==Goal::Channel||next==Goal::Flying)return -1;
    if(next==Goal::Park){
        float d=1e9;int id=-1;
        for(Body b:{Body::Loco,Body::Cable,Body::Carousel})if(!has(b)){
            int j=scene->rideID[int(b)];float n=len(xy(town[j].pos-p));
            if(n<d){d=n;id=j;}
        }
        return id;
    }
    if(next==Goal::Wheel&&lengthGoal()>=55.f)return scene->rideID[int(Body::Ferris)];
    if(next==Goal::Plane&&lengthGoal()>=62.f)return scene->rideID[int(Body::Seaplane)];
    if(next==Goal::Palace&&lengthGoal()>=89.f)return scene->rideID[int(Body::Palace)];
    if(next==Goal::Finale&&lengthGoal()>=101.f)return scene->rideID[int(Body::SkyWhale)];
    if(next==Goal::Done){
        int candidate=-1;float best=1e8;
        for(int n=0;n<bodyCount;n++)if(!has(Body(n))){
            int j=findForm(Body(n));if(j<0)continue;
            float distance=len2(xy(town[j].pos-p));
            if(distance<best){best=distance;candidate=j;}
        }
        if(candidate>=0)return candidate;
        if(keys<3||burstCount()<2)return -1;
        if(swallowed<1500||buildingCount<50||bestChain<30){
            // Keep the last stamp reachable even when the field guide is already complete.
            for(int i=0;i<int(town.size());i++){
                if(gone(i)||!available(i))continue;
                const auto& s=scene->sites[i];
                if(buildingCount<50&&!s.large()&&s.kind!=K::Pavilion&&s.kind!=K::Lighthouse)continue;
                float d=closeness(i,p);
                if(d<best){candidate=i;best=d;}
            }
        }
        return candidate;
    }
    if(next==Goal::Return)return scene->shopID;
    if(next==Goal::Clock)return scene->clockID;
    if(next==Goal::Liner)return scene->shipID;
    if(next==Goal::Arch&&lengthGoal()+.001>=goods(K::Arch).required)return scene->archID;
    int best=-1;float min=std::numeric_limits<float>::max();
    // A small bus needs a clear approach. Prefer a snack in this aisle
    // over a more valuable vehicle that is tucked behind the shopfront.
    market::Walls walls;
    if(next==Goal::Market&&market::local(*this))walls.gather(*this);
    // Before swimming, measure from the last legal position on the bank.
    // Use an ordinary bite (eatTown), so the route survives a boost expiring.
    const bool ashore=next==Goal::Blocks&&!compact&&size<floodLimit;
    const float biteY=ashore?quay-radius()+size*power(body).reach*mix(.764f,.588f,smooth(2,9,size))+.051f:0.f;
    for(int i=0;i<int(town.size());i++){
        auto& st=town[i];auto& s=scene->sites[i];K k=s.kind;
        if(st.gone()||!eligible(i))continue;
        if(next>=Goal::Wheel&&!s.beyond())continue;
        if(next<Goal::Channel&&s.beyond())continue;
        if(next==Goal::Barrier&&k!=K::Fence)continue;
        if(next==Goal::Wharf&&k!=K::Launch)continue;
        if(next==Goal::Done&&has(goods(k).form))continue;
        if(next==Goal::River&&(k<K::Buoy||k>K::Cargo))continue;
        if(next!=Goal::Wharf&&next!=Goal::Barrier&&next!=Goal::Done&&s.need()>lengthGoal()+.001)continue;
        if(next==Goal::Blocks&&s.need()<3)continue;
        // A dock may reach land. Only check orientation for borderline hulls.
        if(ashore&&st.pos.y>biteY){
            float gap=st.pos.y-biteY;
            if(gap>scene->envelope[i].planar||gap>s.extent(st.yaw).y)continue;
        }
        if(next==Goal::Market&&st.pos.y<17)continue;
        V diff=xy(st.pos-p);
        float d=std::max(.001f,len(diff));
        float preference=1.19f-.35f*dotp(unit(diff),heading(viewYaw));
        if(!has(goods(k).form))preference*=.65;
        float score=(d+size*.25f)*preference/(.044f+goods(k).nutrition);
        if(next==Goal::Barrier&&i==scene->gateID)score*=.38f;
        if(score<min&&walls.count&&walls.blocks(p,st.pos))score*=6.f;
        if(score<min){best=i;min=score;}
    }
    return best;
}
void Game::countBite(){
    chain=chainTTL>0?chain+1:1;chainTTL=2.74f;
    bestChain=std::max(bestChain,chain);
    flywheel.lastMeal=time;
    if(chain%10==0&&time-flywheel.tension>6.92f){
        flywheel.tension=time;
        flywheel.count=0;
        emit(Sound::Ratchet,.39f,1.34f);emit(Sound::Spring,.32f,1.24f);
        if(bestChain==10)praise("发条上满了，按住 J 加快连咬",1.79f);
    }else if(chain>=20&&chain%10==0){
        // Wind one more turn during a running burst. Keep the original
        // attack intact. A pile eaten on one tick cannot bank another full
        // burst or trigger a second wind-up on the same step.
        float age=time-flywheel.tension;
        if(age>.487f&&age<4.18f&&time!=flywheel.renewed){
            flywheel.tension+=std::min(.76f,age-.223f);
            flywheel.renewed=time;
            emit(Sound::Clack,.193f,1.262f);
        }
    }
    if(chain%10==0){
        comboPulse=chain;chainAt=time;
        if(chain%25==0||(chain<=60&&chain%20==0)){
            boostAt=time;
            if(afterBarrier())charge=std::min(1.f,charge+.33f);
            emit(Sound::Ding,.458f,1.147f+.052f*((chain/10)%5));
        }
    }
}
void Game::signal(float volume,bool morph){
    if(body==Body::CameraBox&&studio.taken>=0)emit(Sound::Ratchet,volume,1.05f);
    else if(windup(body))emit(body==Body::LionTrain?Sound::Whistle:body==Body::WindMouse?Sound::Squeak:Sound::Ratchet,volume*1.19f,1.06f+.041f*(int(body)%7));
    else if(body==Body::Tram||body==Body::Mono||body==Body::Scoot)emit(Sound::Ding,volume*1.22f,body==Body::Tram?.91f:1.19f);
    else if(body==Body::Clock||body==Body::Pavilion)emit(Sound::Chime,volume,body==Body::Clock?.884f:1.34f);
    else if(afloat(body)||inWater())emit(Sound::Steam,volume*.78f,body==Body::Launch?1.16f:body==Body::Dragon?1.37f:.89f);
    else if(body==Body::Melon||body==Body::Teapot||body==Body::Lantern||body==Body::Fan)emit(Sound::Pop,volume*.92f,1.03f);
    else emit(Sound::Horn,volume,morph?clamp(1.3f-.19f*logf(size+.6f),.53f,1.29f):
              big()?clamp(1.15f-.24f*logf(size+1),.48f,1.1f):prize>=0?1.14f:.9f);
}
void Game::selectBody(Body b,bool acquired){
    if(circuit.indoors()){
        if(circuit.route.rule==venture::Rule::Practice&&b!=body){
            circuit.note("本张试炼票只使用指定的形态",1.53f);
            return;
        }
        if((acquired||has(b))&&b!=body){circuit.choose(*this,b);circuit.manual=true;}
        return;
    }
    if((!isBus()&&!pocketForm(b)&&b!=Body::Case)||b==body)return;
    if(acquired)unlocked.set(int(b));
    if(!has(b))return;
    if(b!=body&&tow.active())dropJaw(false);
    if(!flightForm(b)&&flying){flying=false;landedAt=time;hover=0;}
    // Keep the height actually on screen if the player scrolls through
    // several ships before the first change is complete. The old rig can
    // still be completely hidden when the camera is halfway between them.
    float start=-1.f;
    const bool vessels=marineForm(body)&&marineForm(b)&&inBay();
    if(vessels&&time-morphed<.54f){
        float from=marineStart>=0.f?marineStart:
            float(towering(marineForm(prior)?prior:body));
        start=mix(from,float(towering(body)),smooth(0.f,.54f,time-morphed));
    }
    // The .16 s shell choice can change during a .54 s camera move.
    // Carry the current framing on a manual street page. This camera-only
    // slot is disjoint from ships and is cleared on leaving either set.
    auto small=[](Body f){return f==Body::Toy||f==Body::Case||pocketForm(f);};
    const bool inRoom=nearSoda()||(soda.lifted>=0&&fizz::passage(p,radius()+.12f));
    const bool streetPage=!acquired&&(streetTime>=0||inRoom)&&!inWater()&&small(body)&&small(b)&&
        (marineStart>=0.f||time-morphed>=(appliance(body)?1.071f:.54f));
    if(streetPage){
        // Same scale as focus(): case at 0, bus at .40, then rig height.
        float h=body==Body::Case?0.f:.40f;
        if(pocketForm(body))h+=propSize(body).z/propSize(body).y;
        start=marineStart<0.f?h:mix(marineStart,h,smooth(0.f,.54f,time-morphed));
    }
    marineStart=start;
    if(time-morphed>.16f)prior=body;
    shellChange=acquired&&time-shellChange>.707f?time:-10.f;
    body=b;morphed=time;growth=1;wheelSpin=0;
    // Keep existing recoil on these manual pages. Only a pickup adds more.
    if(acquired||(!vessels&&(!streetPage||streetTime<0))){bump=1;impact=.58f;}
    if(acquired){
        charge=1;
        signal(.46f,true);
        notify(powerTip()?powerTip():power(body).ability,2.02f);
    }else emit(Sound::Metal,.42,1.14);
    spray(p+Z*size*.31,Z,Glint,22,1.34f);
}
void Game::rotateBody(int dir){
    if(formCount()<2)return;
    int i=int(body);
    for(int n=0;n<bodyCount;n++){
        i=(i+dir+bodyCount)%bodyCount;
        if(has(Body(i))){selectBody(Body(i));if(!circuit.indoors())notify(powerTip()?powerTip():power(body).ability,1.8);return;}
    }
}
}
