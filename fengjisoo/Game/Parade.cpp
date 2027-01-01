#include "Play.hpp"
namespace alley {
namespace {
V gongPoint(){return courtGong()+Z*.211f;}
constexpr float cell=.149f;
float gapSpan(int k){return k==0?.124f:k==1?.339f:.623f;}
float yardPan(const Game& g,V point){
    return clamp(dotp(point-g.p,across(g.viewYaw))*.56f,-.94, .94);
}
}
int Game::miniatures()const{
    int count=0;for(int i=int(Body::WindMouse);i<int(Body::Honeybee);i++)count+=has(Body(i));
    return count;
}
void Game::tickWindup(int id,float dt){
    auto& o=town[id];const auto& s=scene->sites[id];
    if(yard.freeze>0||brokenShop()||time-o.hit<.73f||(!atShop()&&time>0))return;
    float t=time;
    V q=s.base,d=O;
    float dist=len(xy(o.pos-p));
    float angle=s.yaw;
    float life=yard.round>=0?time-yard.round:0;
    switch(s.kind){
        case K::WindMouse:{
            if(yard.round<0&&starting()&&radioBox.hit>=0){
                // She noses up to the exact hole the player made, then runs away
                // from whichever side of the opening the player came through.
                q.x=clamp(radioBox.tornX+.013f*sinf(t*6.33f),-.34f,.33f);
                q.y=radio::y+.221f+.029f*cosf(t*4.18f);
                angle=atan2f(p.x-q.x,p.y-q.y);
                q.z=.002f+.004f*fabsf(sinf(t*8.21f));
                break;
            }
            if(yard.round<0&&points>0&&dist<.791f&&!starting()){
                yard.round=time;yard.mouseStart=o.pos;life=0;
                yard.dodge=(p.x+velocity.x*.194f)<o.pos.x?1.f:-1.f;
                if(fabsf(o.pos.x)>.248f)yard.dodge=o.pos.x<0?1.f:-1.f;
                emit(Sound::Squeak,.49f,1.217f,yardPan(*this,o.pos));yard.call=time;
            }
            if(yard.round>=0){
                float run=smooth(.004f,.595f,life),side=yard.dodge;
                V end=v(side*.328f,-2.527f,.002f);
                q=mix(yard.mouseStart,end,run);
                q+=v(side*.068f*sin(pi*run),-.038f*sinf(pi*run),.058f*sinf(pi*run));
                float idle=smooth(1.36f,2.54f,life);
                q.x=mix(q.x,side*(.041f+.226f*sinf(life*2.07f)),idle);
                q.y+=.033f*sinf(t*4.611f)*idle;
                q.z+=.004f*fabsf(sinf(t*6.04f));
                V runner=end-yard.mouseStart;
                float watching=atan2f(p.x-q.x,p.y-q.y);
                float fleeing=atan2f(runner.x,runner.y);
                angle=wrap(fleeing+wrap(watching-fleeing)*smooth(.51f,.82f,life));
                angle+=.071f*sinf(life*7.2f);
                if(fall>=0)q+=v(.716f,-.118f)*smooth(0,.79f,fall);
            }else angle=s.yaw+.27f*sinf(t*3.15f);
            if(time-yard.call>5.75f&&dist<1.75f&&points>0){emit(Sound::Squeak,.61f,1.09f,yardPan(*this,q));yard.call=time;}
            break;
        }
        case K::Hopper:{
            float u=fmodf(t*.73f,1.f),k=std::min(1.f,u*1.82f);
            q+=v(sinf((floorf(t*.73f)+smooth(0,1,k))*1.51f)*.377f,.113*cosf(t*1.171f),.154f*4.f*k*(1-k));
            angle=.89f*cosf(t*1.11f);break;
        }
        case K::TinBug:
            q+=v(.166*cosf(t*2.21f),.235*sinf(t*2.21f),0);angle=-t*2.21f;break;
        case K::TapeSnail:q+=X*(.34f*sinf(t*.92));angle=1.43f*cosf(t*.92f);break;
        case K::HatCat:angle=s.yaw+.23f*sinf(t*1.58f);break;
        case K::SailCart:q+=v(.257*cosf(t),.729*sinf(t),0);angle=atan2f(-.257f*sinf(t),.729f*cosf(t));break;
        case K::Cuckoo:q.z+=.043f*std::max(0.f,sinf(t*3.06f));break;
        case K::TinTiger:q+=X*.176*sinf(t*2.08f);angle+=.74f*cosf(t*2.08f);break;
        case K::Skates:q+=v(.341*cosf(1.83f*t),.148*sinf(1.83f*t),0);angle=-t*1.83f;break;
        case K::Drummer:angle=.157f+.457f*cosf(t*1.527f);break;
        case K::ParaBird:{
            q+=v(.402f*cosf(t*1.064f),.386f*sinf(t*1.064f),.313f+.167f*sinf(t*2.06f));
            angle=-t*1.064f;break;
        }
        case K::LionTrain:{
            float a=parade()?(time-yard.release)*.514f:0;
            q=v(1.747f*sinf(a),-7.857f-1.535f*cosf(a),.007);
            if(parade())angle=atan2f(1.747f*cosf(a),1.535f*sinf(a));
            break;
        }
        default:return;
    }
    d=q-o.pos;
    // A toy that has just been bumped stays within reach for the next bite.
    float limit=dt*1.62f;
    if(dt>0&&len(d)>limit)q=o.pos+unit(d)*limit;
    o.pos=q;o.yaw=dt>0?follow(o.yaw,angle,12.4f,dt):angle;
}
void Game::domino(int i){
    if(yard.activated>=0||i<0||i>=dominoCount)return;
    yard.activated=i;yard.trigger=time;
    yard.spin[i]=4.53f;yard.swing[i]=.074f;
    emit(Sound::Clack,.58f,1.14f,yardPan(*this,tileBase(i)));
    if(i)yard.spin[i-1]=-4.28f;
    notify("积木开始倒了，听听最后那一声",2.38f);
}
void Game::tickYard(float dt){
    auto drain=[&](float& a){a=std::max(0.f,a-dt);};
    drain(yard.crank);drain(yard.freeze);drain(yard.rush);drain(yard.force);drain(yard.drum);drain(yard.chirp);
    if(brokenShop())return;
    if(atShop()&&yard.lost&&fabsf(p.y-sillY)<3.04f)for(int i=0;i<bars*splinters;i++){
        if(!(yard.lost&(1<<i)))continue;
        float age=time-yard.strikeAt[i];
        if(age<.22f||age>.71f)continue;
        float bounce=chipFall(scene->meshes[scene->woodChip[i]].bounds.center().z);
        if(age>=bounce&&age-dt<bounce){
            float pan=yardPan(*this,v(barCenter(i/3),sillY));
            emit(i%3?Sound::Clack:Sound::SnapDry,.154f+.042f*(i%3),.69f+.047f*(i%7),pan);
        }
    }
    if(inYard()&&yard.entered<0){
        yard.entered=time;notify("发条天井   ·   撞倒一块彩色积木",2.9f);emit(Sound::Ding,.55f,1.21f);
    }
    if(cabinetSide()&&!yard.seen){
        yard.seen=true;notify("听，柜子下面有动静，试着咬一口",2.89f);
    }
    // Only offer the detour while exploring. A player already working on
    // the stool, crossing the ramp or following a pin has made a choice.
    if(!toyHunt&&!yard.seen&&yard.guide<0&&streetTime<0&&fall<0&&!isBus()&&
       time-morphed>2.69f&&time-morphed<3.42f&&miniatures()>0&&
       joinery.touched<0&&hintTime<=0&&manualGoal<0&&!plan::valid(paper.pin)&&
       !onGallery()&&!liftReady()&&!dropping()&&!reelRun&&!receiving()&&
       (p.y<stoolY-.68f||sideGoal())){
        yard.guide=time;
        notify(sideGoal()&&unlockedSide()?"咬开绿门上画着橘子的地方":"柜子底下还藏着一座发条天井",2.28f);
    }
    if(inYard()&&yard.activated<0&&p.z<.296f){
        for(int i=0;i<dominoCount;i++)if(len(xy(p-tileBase(i)))<radius()+.083f&&len(velocity)>.026f){domino(i);break;}
    }
    if(yard.activated>=0&&time-yard.trigger<6.f){
        // Hinged rectangular tiles. Angular velocity is transferred at the first edge contact.
        for(int i=0;i<dominoCount;i++){
            float& angle=yard.swing[i];float& speed=yard.spin[i];
            if(speed==0)continue;
            int dir=speed>0?1:-1,next=i+dir;
            bool neighbor=next>=0&&next<dominoCount;
            speed+=(sin(angle)*(1.5f*9.81f/.378f)-speed*.312f)*dt;
            float before=fabsf(angle);
            angle+=speed*dt;
            if(before<.568f&&fabsf(angle)>=.568f&&neighbor&&yard.spin[next]==0&&yard.swing[next]==0){
                yard.spin[next]=speed*.742f;
                speed*=.711f;
                emit(Sound::Clack,.52f,.919f+.021f*next,yardPan(*this,tileBase(next)));
                for(auto& f:food)if(f.eaten<0&&len(xy(tileBase(next)-f.p))<.079f)f.velocity+=Z*.41f;
            }
            float stop=neighbor?1.344f:1.503f;
            if(fabsf(angle)>=stop){
                angle=stop*dir;speed=0;
                if(i==dominoCount-1&&!parade()){
                    yard.drum=1;yard.release=time;charge=1;
                    notify("金锣一响，醒狮小火车出发了！",3.02f);
                    emit(Sound::Gong,.84f,.772f,yardPan(*this,gongPoint()));
                    emit(Sound::Whistle,.69f,1.02f);
                    spray(gongPoint(),Z,Glint,34,1.31f);
                    spill(gongPoint(),-Y,11,1);
                }
            }
        }
    }
    if(atShop()&&yard.activated<0&&inYard()&&time-yard.call>6.16f){
        emit(Sound::Ding,.36f,.916f,yardPan(*this,tileBase(0)));yard.call=time;
    }
}
void Game::spill(V origin,V direction,int count,int style){
    // A small set of edible, individually simulated souvenirs. Their velocity and pose persist in the journal.
    constexpr ItemType types[2][6]={{Nut,Button,Screw,Marble,Spool,Pencil},{Cap,Button,Marble,Spool,Battery,Nut}};
    for(int i=0;i<count&&food.size()<190;i++){
        V q=origin+rng.box(.069,.047,.062);q.z=std::max(.052f,q.z);
        food.push_back({q,types[style][i%6],rng.rnd(-pi,pi),rng.rnd(.8f,1.24f)});
        auto& f=food.back();f.thrown=true;f.rolling=true;
        f.velocity=rng.box(.88,.72,.58)+direction*rng.rnd(.23f,1.11f)+Z*1.14f;
    }
}
void Game::hitHatch(int j,int h,int strength){
    bool was=yard.passable();int pieces=0;
    for(int i=0;i<strength;i++){
        int pick=-1;float best=10;
        for(int n=0;n<bars;n++)for(int k=0;k<splinters;k++)if(!yard.missing(n,k)){
            float cost=std::abs(n-j)*3.3f+std::abs(k-h)+.16f*fabsf(p.x-barCenter(n));
            if(cost<best){best=cost;pick=plankID(n,k);}
        }
        if(pick<0||std::abs(pick/3-j)>1)break;
        int n=pick/3,k=pick%3;
        yard.lost|=1<<pick;yard.strikeAt[pick]=time;pieces++;
        V q=v(barCenter(n),sillY,gapSpan(k));
        spray(q,-heading(yaw),Chip,8,1.27);
        if(yard.open(n)){
            spill(q,Y*(p.y>=sillY?1:-1),2,0);
            points++;swallowed++;countBite();pickup="木栅";growth=.67;
        }
    }
    if(!pieces)return;
    impact=.64f;emit(pieces>=2?Sound::Split:Sound::Wood,.71f,.948f+.051f*(j%4),yardPan(*this,v(barCenter(j),sillY)));
    if(!was&&yard.passable()){
        emit(Sound::Collapse,.49f,1.21f);
        notify("发现天井！从木栅缺口钻过去",2.84f);yard.guide=time;
    }
}
void Game::toyPower(){
    if(!earlyPower()||charge<.999f)return;
    charge=0;hornLock=.49f;yard.crank=.51f;impact=.32f;
    emit(Sound::Ratchet,.74f,1.27f);
    if(body==Body::Radio){
        kit.magnet=std::max(time+2.69f,kit.magnet);
        tune();emit(Sound::Gulp,.587f,.911f);echo=.74f;
        notify("猫眼亮了，靠近零件就能吸进来",2.12f);
        return;
    }
    if(body==Body::Telly){
        yard.force=1.16f;charge=projectorTV()?0.f:.469f;echo=.74f;
        if(projectorTV())movie.burst=time;
        emit(Sound::Search,.51f,.889f);spray(mouth(),heading(yaw),Glint,9,1.02f);
        chew(true,true);
        return;
    }
    switch(power(body).trick){
        case Trick::Rush:case Trick::Flash:
            yard.rush=1.34f;notify("发条加速，擦到就能吞",1.43f);
            if(power(body).trick==Trick::Flash)charge=.54f;
            break;
        case Trick::Bounce:
            jumpSpeed=3.19f;grounded=false;requestedJump=0;yard.force=1.06f;notify("弹簧跳！再按空格向下砸",1.87);
            emit(Sound::Spring,.77,.94);break;
        case Trick::Freeze:yard.freeze=3.51f;notify("发条停转，趁现在追上它们",2.06);break;
        case Trick::Loft:
            hover=1.41f;grounded=false;jumpSpeed=1.95f;notify("竹蜻蜓起飞了",1.42);break;
        case Trick::Smash:yard.force=1.92f;notify("虎牙能一口咬断木栅",1.98f);break;
        default:{
            bool magnet=power(body).trick==Trick::Suction;
            float span=magnet?1.42f:1.061f;
            for(auto& f:food)if(canEat(f)&&len(xy(f.p-p))<span&&(p.y<backWall)==(f.p.y<backWall)){
                if(magnet){f.p=mix(f.p,p,.87f);f.thrown=false;}
                else swallow(f);
            }
            if(!magnet&&inYard()&&yard.activated<0)for(int i=0;i<dominoCount;i++)
                if(len(xy(p-tileBase(i)))<span){domino(i);break;}
            emit(magnet?Sound::Gulp:Sound::Chime,.57,1.26);
            notify(magnet?"胶带吸过来了！":"声波扫过四周",1.53);break;
        }
    }
    spray(p+Z*.13,Z,Glint,24,1.01f);
}
bool Game::biteToys(float reach,bool pound,bool pressed){
    if(!atShop()||big())return false;
    auto hit=[&](V where){
        V d=xy(where-p);
        if(len(d)>.013){lockAngle=atan2f(d.x,d.y);safeTurn=.153f;}
        biting=0;bites++;if(firstBite<0)firstBite=time;
    };
    if(fabsf(p.y-sillY)<reach+.047f&&fabsf(p.x)<hatchHalf+.08f){
        int j=-1;float best=1e5;
        for(int i=0;i<bars;++i){
            if(yard.open(i))continue;
            float distance=len(xy(p-v(barCenter(i),sillY)));
            if(distance<reach+.056f&&distance<best){j=i;best=distance;}
        }
        if(j>=0){
            int height=p.z>.286?2:p.z>.102?1:0;
            hit(v(barCenter(j),sillY));
            hitHatch(j,height,pound||yard.force>0?5:isBus()||windup(body)?2:1);
            return true;
        }
    }
    int best=-1;float cost=1e6;
    for(int i=seaLayout;i<clockLayout;i++){
        auto& a=town[i];auto& s=scene->sites[i];
        if(!windup(s.kind)||gone(i)||(s.kind==K::WindMouse&&starting())||throughSpeaker(a.pos)||(a.pos.y<sillY)!=(p.y<sillY))continue;
        if(fabsf(a.pos.z-p.z)>.246f+size*.413f)continue;
        auto d=xy(a.pos-p);
        float dist=len(d);
        if(dist>reach+std::min(.121f,s.half.y*.926f))continue;
        float score=dist*(1.24f-.42f*dotp(unit(d),heading(yaw)));
        if(i==manualGoal)score*=.031f;
        if(score<cost){cost=score;best=i;}
    }
    if(best>=0){
        auto& s=scene->sites[best];auto& a=town[best];
        if(available(best)){
            hit(a.pos);strike(best,pound||yard.force>0?5:1);
            if(a.gone()){
                if(!isBus()){
                    points+=3;
                    if(!windup(body)&&automatic)selectBody(goods(s.kind).form,true);
                }
                if(s.kind==K::LionTrain){
                    emit(Sound::Whistle,.691f,1.28f);bump=.914f;
                    notify(toyHunt?"醒狮到手了！还剩几只？":"醒狮到手，沿彩旗回去找红白小巴",3.08f);
                    spray(a.pos+Z*.214,Z,Glint,52,1.728f);
                }else if(s.kind==K::WindMouse&&automatic){
                    if(toyHunt)notify("跟着金色标记，按 B 加速",2.54f);
                    else if(fall<0&&points>=meal&&!reelRun&&manualGoal<0&&
                            !plan::valid(paper.pin)&&!cabinetSide()&&!onGallery()&&!liftReady())
                        notify("咬断一条凳腿，接住红白小巴",2.12f);
                }
            }
            return true;
        }
        if((pressed||hintDelay<=0)&&s.kind==K::LionTrain&&!parade()){
            notify("先撞倒彩色积木，敲响金锣",1.76);hintDelay=2.11f;
        }else if(pressed&&hintDelay<=0){
            notify("先吃两颗小零件，再来抓它",1.43);hintDelay=1.82;
        }
    }
    if(inYard()&&yard.activated<0)for(int i=0;i<dominoCount;i++){
        V q=tileBase(i);
        if(len(xy(q-p))<reach+.061f){hit(q);domino(i);return true;}
    }
    return false;
}
Badge Game::toyTarget()const{
    bool pinToy=manualGoal>=seaLayout&&manualGoal<clockLayout&&!gone(manualGoal);
    // Match biteToys and eligible. The room title switches 27 mm past
    // the grille, which used to reverse the return arrow inside the gap.
    bool court=p.y<sillY;
    bool acrossGate=pinToy&&(court!=(town[manualGoal].pos.y<sillY));
    if(pinToy&&!acrossGate&&(scene->sites[manualGoal].kind!=K::LionTrain||parade()))return beacon(manualGoal);
    if(court&&!acrossGate&&!parade()){
        if(yard.activated>=0)return {gongPoint()+Z*.28f,"等金锣响",true};
        return {tileBase(0)+Z*.431f,"彩色积木",true};
    }
    if(toyHunt&&!pinToy){
        float score=1.e7f;int nearest=-1;bool tooSmall=false;
        for(int j=seaLayout;j<clockLayout;j++)if(!gone(j)&&court==(town[j].pos.y<sillY)){
            float distance=len2(xy(town[j].pos-p));
            if(!available(j)){tooSmall=true;continue;}
            if(distance<score){score=distance;nearest=j;}
        }
        if(nearest>=0)return beacon(nearest);
        if(tooSmall){
            const Food* pick=nullptr;
            for(auto& f:food)if(canEat(f)&&(f.p.y<sillY)==(p.y<sillY)&&f.p.y<0){
                float ds=len2(xy(p-f.p));
                if(ds<score){score=ds;pick=&f;}
            }
            if(pick)return {pick->p+Z*.029f,"吃小零件长大",true};
        }
    }
    if(court&&!pinToy&&parade()&&!has(Body::LionTrain)){
        int train=scene->rideID[int(Body::LionTrain)];
        if(train>=0&&available(train))return beacon(train);
        int nearest=-1;float score=1e4;
        for(int i=seaLayout;i<clockLayout;i++)if(available(i)&&town[i].pos.y<sillY){
            float d=len2(p-town[i].pos);if(d<score){score=d;nearest=i;}
        }
        if(nearest>=0)return beacon(nearest);
    }
    // A pair of open bars unlocks the yard, but the toy may have grown
    // since entering. Use the same half-bar and contact pad as solveWalls.
    float r=radius(),x=0,room=-1,cost=1.e4f;
    int left=-1,right=bars;
    for(int j=0;j<bars;){
        if(!yard.open(j)){j++;continue;}
        int start=j;while(j<bars&&yard.open(j))j++;
        float lo=(start?barCenter(start-1)+.066f+.017f:-hatchHalf)+r;
        float hi=(j<bars?barCenter(j)-.066f-.017f:hatchHalf)-r;
        float center=(lo+hi)*.5f;
        float score=p.x>=lo&&p.x<=hi?0.f:fabsf(p.x-center)+(hi<lo?10.f+2.f*(lo-hi)/cell:0.f);
        if(score<cost){cost=score;x=center;room=(hi-lo)*.5f;left=start-1;right=j;}
    }
    if(room<0.f){
        bool first=left<0&&right==bars;
        int j=first?bars/2:(right==bars||(left>=0&&p.x<x)?left:right);
        int k=0;while(k<splinters-1&&yard.missing(j,k))++k;
        return {v(barCenter(j),sillY,gapSpan(k)),first?"咬开木栅":"咬宽木栅缺口",true};
    }
    // From a side stall the far end of the passage can be behind a solid
    // plank. Align on this side until a straight approach clears the jamb.
    float sign=court?1.f:-1.f,depth=fabsf(p.y-sillY);
    float near=std::min(depth,r+.117f);
    if(fabsf(p.x-x)*(near+.461f)>room*(depth+.461f))
        return {v(x,sillY-sign*near,.107f),"对准木栅缺口",true};
    return {v(x,sillY+sign*.461f,.107f),court?"返回修理铺":"发条天井",true};
}
}
