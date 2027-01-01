#include "Play.hpp"

namespace alley {
namespace {
float tubeTop(const Game& g){
    if(pocketForm(g.body))return clamp(g.size*g.scene->rig[int(g.body)].height,.12f,.71f);
    return g.size*(g.isBus()?.60f:.44f);
}
float plateHeight(float t){return smooth(0,1.324f,t);}
}
bool Game::liftReady()const{
    if(!hasLoft()||toyHunt||big()||size>.81f||movie.aboard||!grounded||time-movie.arrived<.63f)return false;
    if(!cinema::onLift(p,.049f))return false;
    return movie.upstairs?movie.level>.994f:p.z<.12f&&movie.level<.01f;
}
bool Game::boardLift(){
    if(!liftReady())return false;
    movie.aboard=true;movie.down=movie.upstairs;
    movie.change=movie.depart=time;
    velocity=O;dash=hover=yard.rush=slam=jumpSpeed=requestedJump=0;grounded=true;
    emit(Sound::Ratchet,.59f,movie.down?.82f:1.08f);
    emit(Sound::Drawer,.38f,.703f);
    hintTime=.0f;safeTurn=0;
    return true;
}
V Game::reelPosition(int id)const{
    V pos=cinema::can[id];
    float passed=movie.collected[id]>=0?movie.collected[id]:time;
    pos.z+=.054f+.009f*sinf(passed*4.611f+id);
    if(reelRun&&id<2&&movie.broken>=0&&passed>movie.broken){
        float wait=id==0?.114f:.327f;
        float slide=passed-movie.broken-wait;
        float roll=clamp(slide/.515f);
        V lip=v(id==0?-.418f:.374f,-2.694f,cinema::deck+.063f);
        pos=mix(pos,lip,roll*roll);
        pos.z+=.051f*sinf(roll*pi);
        if(slide>.515f){
            float fall=slide-.515f;
            V goal=id==0?v(-.817f,-2.224f,.052f):v(.861f,-1.746f,.052f);
            float t=clamp(fall/.951f);
            pos=mix(lip,goal,1-(1-t)*(1-t));
            pos.z=fall<.561f?std::max(.052f,lip.z-5.07f*fall*fall):
                .052f+.177f*fabsf(sinf((fall-.561f)*13.46f))*expf(-4.68f*(fall-.561f));
        }
    }
    if(id==2&&movie.broken>=0&&passed>movie.broken){
        float age=passed-movie.broken;
        float t=smooth(0,.72f,age);
        pos.x+=t*.431f;
        pos.y-=t*.394f;
        pos.z=age<.561f?std::max(.048f,pos.z-5.14f*age*age):
                      .048f+.136f*fabsf(sinf((age-.561f)*15.31f))*expf(-(age-.561f)*4.98f);
    }
    return pos;
}
void Game::collectReel(int id){
    if(movie.collected[id]>=0)return;
    V at=reelPosition(id);
    movie.collected[id]=time;
    countBite();++swallowed;points+=3;
    if(isBus())carried+=3;
    pickup="鎏金电影盘";growth=1;impact=.391f;
    int n=movie.total();
    emit(Sound::Ding,.531f,.767f+.176f*n,earPan(at));
    emit(Sound::Clack,.371f,1.194f);
    spray(at,unit(mouth()-at),Glint,15,1.11f);
    if(n==cinema::cans){
        movie.film=time;
        charge=1;flywheel.tension=time;
        emit(Sound::Whistle,.467f,1.123f);
        if(!has(Body::Telly)){
            if(automatic&&!isBus()){
                selectBody(Body::Telly,true);
                notify(canLaunch()?"电视开机！左边走飞窗，脚下能砸穿":movie.broken<0?"电视开机了！跳起再按空格，砸穿木板":"皮影戏装进电视里了，去找玩具小巴",3.32f);
            }else{
                unlocked.set(int(Body::Telly));recipe=int(Body::Telly);recipeTime=time;
                notify(has(Body::Toy)?"小巴按 B 放映定格，电视也进图鉴了":"黑白电视已入藏   ·   G 可以变身",2.79f);
            }
        }else notify(has(Body::Toy)?"电影盘集齐了，小巴按 B 放映定格":"电影盘集齐了，玩具小巴能放电影了",2.78f);
    }else notify(n==1?"电影盘   1 / 3":"电影盘   2 / 3",1.41f);
}
bool Game::screenFits(float x,float height,float width)const{
    using namespace cinema;
    if(x-width>=canvasR||x+width<=canvasL)return true;
    float z=std::max(.0f,p.z-deck);
    for(int j=0;j<patches;j++)if(!movie.lost(j)){
        V mid=at(j);
        if(fabsf(mid.x-x)>=dx*.5f+width)continue;
        if(mid.z-deck+dz*.5f<z||mid.z-deck-dz*.5f>height+z)continue;
        return false;
    }
    return true;
}
void Game::touchGallery(){
    using namespace cinema;
    float r=radius();
    if(trackWalls(r))return;
    p.x=clamp(p.x,left+.066f+r,right-.066f-r);
    p.y=clamp(p.y,back+.072f+r,front-.065f-r);
    float h=tubeTop(*this);
    if(fabsf(p.y-doorY)<r+.031f&&!screenFits(p.x,h,r*.88f)){
        float sign=p.y>doorY?1.f:-1.f;
        float goal=movie.holeX;
        if(movie.breach>=0&&fabsf(goal-p.x)<r+.124f&&sign*velocity.y<0&&fabsf(velocity.x)<.49f){
            p.x=mix(p.x,goal,.075f);
            if(screenFits(p.x,h,r*.88f))return;
        }
        p.y=doorY+sign*(r+.031f);
        velocity.y=sign*std::max(.0f,sign*velocity.y);
    }
    V d=xy(p-lantern);
    V hull=v(.238f,.241f);
    V diff=d-simd_clamp(d,-hull,hull);
    float distance=len(diff);
    if(distance<r){
        V dir=distance<.001f?-heading(yaw):diff/distance;
        p+=dir*(r-distance);
        velocity-=dir*std::min(.0f,dotp(dir,velocity));
    }
    descendDeck();
}
void Game::descendDeck(){
    if(movie.broken<0||!movie.upstairs||movie.aboard||!cinema::fragile(p))return;
    // A jump can still clear the lip. Commit when the feet reach the opening
    // and use the same support as walking, even on the frame the planks break.
    if(!grounded&&(p.z>cinema::deck||jumpSpeed>0))return;
    if(floor(p)>=cinema::deck)return;
    movie.upstairs=false;movie.dropped=movie.change=time;lastDeckHop=-10.f;
    // The choice between the flying window and the floor is now behind us.
    // Keep the separate reminder for film cans that fell downstairs.
    if(movie.all()&&time-movie.film<3.32f)hintTime=0;
    movie.down=true;
    grounded=false;hover=slam=dash=0;jumpSpeed=std::min(jumpSpeed,-.731f);
    velocity*=.42f;ear.lastAction=time;
    emit(Sound::Hop,.463f,.77f);
}
void Game::breakDeck(V where,bool pound){
    if(movie.broken>=0||movie.hits>=3)return;
    movie.hammer=where;movie.hammer.z=cinema::deck;movie.cracked=time;
    movie.hits=std::min(3,movie.hits+(pound?3:1));
    impact=.378f+.096f*movie.hits;
    emit(movie.hits==1?Sound::Wood:Sound::Split,.733f,1.07f-.103f*movie.hits);
    spray(movie.hammer,Z,Chip,8+movie.hits*3,.89f);
    if(chain)chainTTL=std::max(1.12f,chainTTL);
    if(movie.hits==1&&hintTime<.41f)notify("踩到空心木板了，再来两口",1.54f);
}
bool Game::filmBite(float reach,bool pound,bool pressed){
    using namespace cinema;
    if(!hasLoft()||movie.aboard)return false;
    auto hit=[&](V a){
        biting=0;bites++;if(firstBite<0)firstBite=time;
        if(len2(xy(a-p))>.002f){lockAngle=atan2f(a.x-p.x,a.y-p.y);safeTurn=.121f;}
        ear.lastAction=time;
    };
    if(movie.upstairs&&onTrack()&&tearBill(reach,pound))return true;
    if(movie.upstairs&&pound&&fragile(p)&&movie.broken<0){
        hit(p);breakDeck(p,true);return true;
    }
    for(int i=0;i<cans;++i){
        if(movie.collected[i]>=0)continue;
        V q=reelPosition(i);
        if(fabsf(p.z-q.z)>.256f||len(xy(q-p))>reach+.051f)continue;
        if(movie.upstairs&&(p.y<doorY)!=(q.y<doorY)&&!screenFits(p.x,.122f,.041f))continue;
        hit(q);collectReel(i);return true;
    }
    if(!movie.upstairs)return false;
    float opening=tubeTop(*this);
    bool facing=(p.y<doorY?1.f:-1.f)*cosf(yaw)>-.535f;
    if(fabsf(p.y-doorY)<reach+.029f&&p.x<canvasR+.069f&&
        (!screenFits(p.x,opening,radius()*.916f)||((pressed||pound)&&facing))){
        V q=v(clamp(p.x+.041f*sinf(yaw),canvasL,canvasR),doorY,clamp(p.z+.305f*size,deck+.09f,deck+canvasH));
        int nearest=-1;float cost=10;
        for(int i=0;i<patches;i++)if(!movie.lost(i)){
            float d=len2(at(i)-q);
            if(d<cost){cost=d;nearest=i;}
        }
        if(nearest>=0&&cost<reach*reach+.045f){
            auto rip=[&](int i){
                movie.torn[i/32]|=1u<<(i%32);movie.strip[i]=time;
            };
            rip(nearest);
            V pivot=mix(q,at(nearest),.376f);
            float radiusX=std::max(.241f,size*.817f)*(pound?1.94f:1.f);
            for(int i=0;i<patches;i++)if(!movie.lost(i)){
                V delta=at(i)-pivot;
                float rr=delta.x*delta.x+.628f*delta.z*delta.z;
                if(rr<radiusX*radiusX*(1.f+.196f*sinf(i*54.18f)))rip(i);
            }
            // A projection screen hangs by the top edge. Once a strip is cut
            // from both neighbours it peels away under its own weight.
            for(int j=cinema::rows-2;j>=0;j--)for(int i=0;i<columns;i++){
                int k=i+j*columns;
                if(!movie.lost(k)&&movie.lost(k+columns)&&
                   (i==0||movie.lost(k-1))&&(i==columns-1||movie.lost(k+1)))rip(k);
            }
            hit(q);movie.pierced=time;movie.cutX=q.x;movie.cutZ=q.z;
            emit(Sound::Tear,.614f,.806f+.037f*(nearest%8),earPan(q));
            spray(q,unit(p-q),Dust,18,1.027f);
            impact=.444f;
            if(movie.breach<0&&screenFits(p.x,opening,.919f*radius())){
                movie.breach=time;movie.holeX=p.x;
                countBite();++swallowed;pickup="老幕布";growth=.88f;
                emit(Sound::Ratchet,.429f,.853f);
            }
            return true;
        }
    }
    if(fragile(p)&&movie.broken<0&&movie.hits<3){
        // Crossing the last can with bite held shouldn't throw the player
        // through the floor. Special attacks and stomps were handled above.
        if(!pound){
            if(!reelRun&&(!deckGrip||canopyRun))return false;
            if(walkingBite&&(!movie.all()||paper.pin==plan::HighWindow))return false;
            if(!pressed&&!canLaunch()&&movie.film>=0&&time-movie.film<.786f)return false;
        }
        hit(p);breakDeck(p,false);return true;
    }
    if(pressed){
        hit(p);emit(Sound::Click,.357f,1.079f);
        if(hintDelay<=0&&!movie.all())praise(reelHint(),1.84f);
        hintDelay=1.98f;
    }
    return false;
}
void Game::tickCinema(float dt){
    using namespace cinema;
    if(!hasLoft()||big())return;
    if(movie.aboard){
        float progress=plateHeight(time-movie.depart);
        movie.level=movie.down?1.f-progress:progress;
        p.x=approach(p.x,liftX,7.26f,dt);p.y=approach(p.y,liftY,7.26f,dt);
        p.z=movie.level*deck;
        if(progress>=1.f){
            movie.arrived=time;movie.upstairs=!movie.down;movie.aboard=false;
            emit(Sound::Ding,.48f,movie.down?.916f:1.33f);impact=.231f;
            if(!movie.down)notify(movie.all()?"幕布后面的木板可以砸穿":"走马灯阁   ·   找到三只鎏金电影盘",2.27f);
        }
    }else if(!movie.upstairs&&movie.level>0){
        movie.level=1-plateHeight(time-movie.change);
    }
    if(movie.upstairs&&movie.hits>=3&&movie.broken<0&&time-movie.cracked>.276f){
        movie.broken=time;
        if(grounded&&fragile(p))p.z=deck-movie.strain(p,.276f);
        emit(Sound::Collapse,.86f,.886f,earPan(heart));
        spray(movie.hammer,Z,Chip,34,1.59f);
        spray(movie.hammer,Z,Dust,27,1.381f);
        if(reelRun&&(movie.collected[0]<0||movie.collected[1]<0))
            notify("没拿的电影盘也滚下来了！",2.13f);
        descendDeck();
    }
    if(dropping()){
        if(fall<0&&p.z<.387f&&len(xy(p-stoolCenter()))<.643f){
            collapse(weakest());
            emit(Sound::Spring,.61f,.725f);
        }
        if(grounded){
            movie.landing=time;
            scatterParts(p,1.24f,1.682f);
            spray(p,Z,Dust,24,1.237f);impact=.794f;charge=1;
            if(fall>=0&&!has(Body::Toy))notify("凳子散架了，快接住小巴！",1.9f);
        }
    }
    if(liftReady()&&time-movie.help>5.86f&&hintTime<=0){
        movie.help=time;
        notify(movie.upstairs?"在升降台上按空格下楼":"按空格上楼，看一场皮影戏",1.99f);
    }
    if(movie.broken<0)return;
    float t=time-movie.broken;
    advanceBoards(t,true);
    if(t>=1.34f&&movie.fallen<0)landBoards();
}
Badge Game::filmGoal()const{
    using namespace cinema;
    if(movie.aboard)return {lift+Z*(deck+.176f),"走马灯阁",true};
    if(movie.upstairs&&canLaunch()&&(canopyRun||onTrack()||(p.x< -1.008f&&p.y>doorY)))return windowLead();
    if(!onGallery()){
        if(movie.broken>=0){
            int chosen=-1;float best=1.e5f;
            for(int i=reelRun?0:2;i<cans;i++){
                if(movie.collected[i]>=0)continue;
                float d=len2(reelPosition(i)-p);
                if(d<best){chosen=i;best=d;}
            }
            if(chosen>=0)return {reelPosition(chosen)+Z*.076f,"掉下的电影盘",true};
        }
        return {lift+Z*.099f,"升降台",true};
    }
    if(p.y<doorY){
        for(int i=0;i<2;i++)if(movie.collected[i]<0)return {reelPosition(i)+Z*.087f,"鎏金电影盘",true};
        if(movie.breach<0)return {v(clamp(p.x,canvasL+.25f,canvasR-.25f),doorY,deck+.189f),"咬穿皮影幕",true};
        return {v(movie.holeX,doorY+.29f,deck+.132f),"钻过去",true};
    }
    if(movie.collected[2]<0&&movie.broken<0)return {reelPosition(2)+Z*.098f,"鎏金电影盘",true};
    if(reelRun&&movie.broken<0)for(int i=0;i<2;i++)if(movie.collected[i]<0)return {reelPosition(i)+Z*.098f,"幕布那边还有一盘",true};
    return {heart+Z*.045f,movie.broken<0?"砸穿地板":"跳下去",true};
}
const char* Game::reelTitle()const{
    if(movie.aboard)return movie.down?"回修理铺":"升上走马灯阁";
    if(canLaunch()&&onTrack())return chute.rip<0?"撞开画报窗":"沿送片轨冲出去";
    if(atFork())return p.x< -1.008f?"沿铜轨飞出画报窗":"飞出画报窗，或砸穿地板";
    if(p.y<cinema::doorY){
        if(movie.collected[0]<0||movie.collected[1]<0)return "找幕布旁的电影盘";
        return movie.breach<0?"咬开皮影幕":"从破洞钻过去";
    }
    if(movie.collected[2]<0&&movie.broken<0)return "吃掉地上的金盘";
    if(reelRun&&movie.broken<0&&(movie.collected[0]<0||movie.collected[1]<0))return "幕布那边还有电影盘";
    return movie.broken<0?"砸穿空心木板":"跳回修理铺";
}
const char* Game::reelHint()const{
    if(movie.aboard)return "可以拖动镜头，看看楼下的修理铺";
    if(canLaunch()&&onTrack())return "按住 J 咬开画报，或按住 ⇧ 加速撞过去";
    if(atFork())return "左边沿铜轨走，或松开 J 再咬穿脚下木板";
    if(p.y<cinema::doorY)return "幕布可以咬穿，也可以从右边绕过去";
    return "对着地板连咬，或按空格起跳后再按空格下砸";
}
void Game::reelReturn(){
    // Challenge only. Rewind just the attempted departure. Time and every
    // pickup count, and the planks stay broken when the bus goes back.
    p=movie.broken<0?cinema::lift:v(-.746f,-1.044f,.002f);
    p.z=0;velocity=O;grounded=true;dash=jumpSpeed=hover=requestedJump=0;
    viewYaw=yaw=movie.broken<0?.456f:pi;orbit=portraitAngle=portraitMix=quickTurn=0;
    viewPitch=0;cameraDistance=zoom=1;tilt=bank=0;
    streetTime=-1;door=1;safeTurn=0;neighborOrigin=v(-998,-998);
    refreshNeighbors();emit(Sound::Ratchet,.862f,.71f);
    notify(movie.broken<0?"倒带到升降台，先砸穿木板":!movie.all()?"倒带到楼下，找剩下的电影盘":"倒带到木凳，先吃小巴再出门",2.46f);
}
void Game::screenCamera(V& aim,V& target)const{
    using namespace cinema;
    if(!hasLoft()||big())return;
    if(movie.aboard){
        V diff=target-aim;
        float f=smooth(.0f,.81f,movie.level);
        diff.xy*=1-.244f*sinf(f*pi);
        target=aim+diff;
    }else if(movie.upstairs){
        if(!relaxed&&manualLook<=0&&portraitMix<.02f){
            // Tilt toward the impact point, avoiding a cut or an input lock.
            float load=movie.hits==3&&movie.broken<0?smooth(.0f,.177f,time-movie.cracked):.0f;
            float weight=smooth(.012f,.106f,p.z-deck);
            float show=fragile(p)?std::max(.32f*weight,load):.0f;
            target.z+=.154f*show;
            aim.z-=.058f*show;
        }
        target.z=clamp(target.z,deck+.102f,2.771f);
        target.x=clamp(target.x,-2.45f,2.45f);
        target.y=std::max(target.y,-5.011f);
    }else if(dropping()){
        if(!relaxed&&manualLook<=0){
            float age=time-movie.dropped;
            float lift=movie.broken>=0&&time-movie.broken<.661f?1.f:0.f;
            float t=smooth(.0f,.151f,age)*(1-smooth(.271f,.476f,age));
            float windup=(1-smooth(.0f,.159f,age))*lift;
            target.z+=.154f*windup+.281f*t;
            aim.z-=.058f*windup+.077f*t;
        }
    }else if(target.z>deck-.225f&&p.z<.98f&&onStage(target,-.07f)){
        target.z=deck-.225f;
    }
}
}
