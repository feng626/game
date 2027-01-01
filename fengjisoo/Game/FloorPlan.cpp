#include "Play.hpp"
#include <queue>

namespace alley {
namespace {
namespace fp=plan;
// The icons live on the thresholds. The end of the trail must be on the
// far side, past the street handoff at y=.25 or the change of yard page.
constexpr float streetLead=.331f,yardLead=.413f;
bool throughHatch(V q){return q.y==sillY-yardLead||q.y==sillY+yardLead;}
bool throughDoor(V q){return q.y==streetLead||throughHatch(q);}
bool insetClear(const Game& g,float x,float half){
    // Match the ground-level footprint used by touchInset in Delivery.cpp.
    return g.fitsInset(x,0,half,g.insetHeight());
}
// Test the whole strip swept from the near face to the centre of the hole.
bool clearStrip(const Game& g,float x,V to){
    float r=g.radius();
    if(throughHatch(to)){
        float lo=std::min(x,to.x),hi=std::max(x,to.x);
        if(lo-r< -hatchHalf||hi+r>hatchHalf)return false;
        for(int i=0;i<bars;i++)if(!g.yard.open(i)&&barCenter(i)>lo-r-.083f&&barCenter(i)<hi+r+.083f)return false;
        return true;
    }
    if(to.x>fizz::outside)
        return !g.soda.solid(fizz::Exit,g.time)&&x>fizz::left+r&&x<fizz::right-r;
    if(to.x>=wicket::low)return insetClear(g,(x+to.x)*.5f,.87f*r+.5f*fabsf(x-to.x));
    return g.railReady?fabsf(x)<.32f:g.beyondSill(x,.39f*r);
}
Body goalToy(int id){
    switch(id){
        case fp::Mouse:return Body::WindMouse;
        case fp::Cat:return Body::HatCat;
        case fp::Train:return Body::LionTrain;
        case fp::Tiger:return Body::TinTiger;
        case fp::Drummer:return Body::Drummer;
        default:return Body::Case;
    }
}
}
bool Game::planVisible()const{
    return !big()&&!brokenShop()&&(fabsf(p.x)<3.17f||nearStudio()||nearSoda())&&p.y<.35f&&p.y>yardEnd-.41f;
}
int Game::floorNumber()const{
    if(onGallery()||dropping())return 1;
    return inYard()?2:0;
}
int Game::indoorLead(Body form)const{
    if(!planVisible()||has(form))return -1;
    int id=-1;
    switch(form){
        case Body::Telly:id=fp::FilmSet;break;
        case Body::CameraBox:id=fp::Studio;break;
        case Body::Radio:id=fp::Shell;break;
        case Body::Toy:id=fp::Stool;break;
        default:
            for(int i=0;i<fp::Shell;i++)if(goalToy(i)==form&&form!=Body::Case){id=i;break;}
    }
    return canPinRoom(id)?id:-1;
}
int Game::nextReelSpot()const{
    int choice=-1;
    float best=1e6f;
    for(int j=0;j<cinema::cans;++j){
        if(movie.collected[j]>=0)continue;
        V target=reelPosition(j);
        bool high=target.z>cinema::deck*.6f;
        float cost=len(xy(p-target));
        if(high!=onGallery())cost+=8.f;
        if(high){
            float side=(onGallery()?p.y:cinema::liftY)-cinema::doorY;
            if(side*(target.y-cinema::doorY)<0)cost+=4.f;
            if(!onGallery())cost+=j;
        }
        if(cost<best){choice=fp::CanOne+j;best=cost;}
    }
    return choice;
}
bool Game::roomDone(int id)const{
    Body b=goalToy(id);
    if(b!=Body::Case)return has(b);
    switch(id){
        case fp::Studio:return studio.taken>=0;
        case fp::Soda:return soda.departed>=0;
        case fp::Shell:return radioBox.detached>=0;
        case fp::FilmSet:return movie.all();
        case fp::HighWindow:return chute.cast>=0;
        case fp::Drawer:return kit.opened[0]>=0&&kit.opened[1]>=0&&kit.opened[2]>=0;
        case fp::Stool:return has(Body::Toy);
        case fp::Front:return streetTime>=0&&inset.departed<0;
        case fp::Parcel:return inset.departed>=0;
        case fp::Hatch:return inYard();
        case fp::Lift:return onGallery()&&!movie.aboard;
        case fp::CanOne:case fp::CanTwo:case fp::CanThree:return movie.collected[id-fp::CanOne]>=0;
        case fp::Screen:return movie.breach>=0;
        case fp::Floor:return movie.broken>=0;
        case fp::Domino:return yard.activated>=0;
        case fp::Back:return !inYard();
        default:return false;
    }
}
Badge Game::roomPlace(int id)const{
    if(!fp::valid(id))return {};
    Body b=goalToy(id);
    if(b!=Body::Case){
        int j=scene->rideID[int(b)];
        if(j<0||j>=int(town.size()))return {};
        return {town[j].pos+Z*.132f,fp::keys[id].place,true};
    }
    V q=O;
    switch(id){
        case fp::Shell:{
            auto knob=shellTarget();
            if(knob.valid)return knob;
            q=v(radio::x,radio::y,.179f);break;
        }
        case fp::Studio:q=darkroom::stand+Z*.28f;break;
        case fp::Soda:q=v(4.229f,-3.083f,.269f);break;
        case fp::FilmSet:q=cinema::lantern;break;
        case fp::HighWindow:q=marquee::hinge+Z*.031f;break;
        case fp::Drawer:{
            int k=0;
            for(int j=0;j<bin::total;j++)if(kit.opened[j]<0){k=j;break;}
            q=pt(bin::cabinet(),bin::handle(k));
            break;
        }
        case fp::Stool:q=fall<0?stoolCenter()+Z*.36f:toy()+Z*.091f;break;
        case fp::Front:q=v(railReady?0.f:joinery.gap,.058f,.211f);break;
        case fp::Parcel:q=v(inset.markX,.0f,.214f);break;
        case fp::Hatch:case fp::Back:q=v(0,sillY,.211f);break;
        case fp::Lift:q=cinema::lift+Z*.126f;break;
        case fp::CanOne:case fp::CanTwo:case fp::CanThree:q=reelPosition(id-fp::CanOne)+Z*.067f;break;
        case fp::Screen:q=v(-.716f,cinema::doorY,cinema::deck+.386f);break;
        case fp::Floor:q=cinema::heart+Y*.369f+Z*.046f;break;
        case fp::Domino:q=tileBase(0)+Z*.146f;break;
        default:return {};
    }
    return {q,fp::keys[id].place,true};
}
bool Game::canPinRoom(int id)const{
    if(!plan::valid(id)||roomDone(id))return false;
    if((id==fp::Studio||id==fp::Soda)&&(toyHunt||reelRun||canopyRun||big()||size>.81f||brokenShop()))return false;
    if(id==fp::Drawer&&(gone(scene->chestID)||fragmented(scene->chestID)))return false;
    if(id==fp::Shell&&(!receiver()||toyHunt||big()))return false;
    if(id==fp::HighWindow&&(streetTime>=0||reelRun||toyHunt||!hasLoft()))return false;
    if(id==fp::FilmSet)return canPinRoom(nextReelSpot());
    if(toyHunt&&(id==fp::Stool||id==fp::Front||id==fp::Parcel))return false;
    auto badge=roomPlace(id);
    if(!badge.valid)return false;
    if(fp::floorOf(id)==1){
        bool droppedCan=id>=fp::CanOne&&id<=fp::CanThree&&badge.point.z<cinema::deck-.36f;
        if(!droppedCan&&!onGallery()&&(!hasLoft()||toyHunt||size>.81f))return false;
    }
    return true;
}
Badge Game::nextRoom(int id)const{
    if(id==fp::FilmSet||(id==fp::HighWindow&&!movie.all()))return nextRoom(nextReelSpot());
    auto mark=roomPlace(id);
    if(!mark.valid||roomDone(id))return {};
    if(starting()){
        if(radioBox.unlatched<0)return {v(radio::x,radio::y,.118f),"先咬破喇叭布",true};
        return {v(radioBox.tornX,radio::y+.22f,.117f),"钻出收音机",true};
    }
    if(movie.aboard)return {cinema::lift+Z*(p.z+.071f),"升降台",true};
    bool fallen=id>=fp::CanOne&&id<=fp::CanThree&&mark.point.z<cinema::deck-.36f;
    int layer=fallen?0:fp::floorOf(id);
    if(onGallery()&&layer!=1){
        if(movie.broken>=0)return {cinema::heart+Z*.04f,"从缺口跳下去",true};
        return {cinema::lift+Z*(cinema::deck+.09f),"坐升降台下楼",true};
    }
    if(id!=fp::Studio&&nearStudio())return studioLead(true);
    if(id!=fp::Soda&&nearSoda())return {v(2.332f,fizz::mouthY,.191f),"从侧门回修理铺",true};
    if((inYard()&&layer!=2)||(!inYard()&&layer==2)||id==fp::Hatch||id==fp::Back){
        float x=0.f;int best=0;bool aligned=false;
        for(int j=0;j<bars;){
            if(!yard.open(j)){j++;continue;}
            int start=j;while(j<bars&&yard.open(j))j++;
            float middle=(barCenter(j-1)+barCenter(start))*.5f;
            aligned=j-start>=2&&2.f*(fabsf(p.x-middle)+radius())+.017f<=.149f*(j-start);
            if(aligned||j-start>best){best=j-start;x=middle;}
            if(aligned)break;
        }
        float room=.149f*best-2*radius();
        // Leave the usual steering margin, except when already lined up
        // between the surviving bars (half plank .066 + contact pad .017).
        if(!yard.passable()||(room<.026f&&!aligned)){
            float targetX=x;
            if(best>0&&best<bars){
                float left=x-.149f*(best+1)*.5f,right=x+.149f*(best+1)*.5f;
                targetX=fabsf(right)>hatchHalf||(fabsf(left)<hatchHalf&&p.x<x)?left:right;
            }
            return {v(targetX,sillY,.177f),best>1?"把木栅再咬宽些":"咬开柜底木栅",true};
        }
        return {v(x,sillY+(inYard()?yardLead:-yardLead),.137f),inYard()?"回修理铺":"穿过木栅",true};
    }
    if(id==fp::Studio)return studioLead();
    if(id==fp::Soda){
        if(soda.lifted<0){
            if(trays[0].live())return {v(chime::x(0),chime::y(0),.305f),"等三颗珠子敲响铃铛",true};
            int side=p.y>chime::y(0);
            V peg=pt(chime::base(0),chime::anchor(side));
            return {peg,"咬断红漆支脚",true};
        }
        if(!gone(scene->sodaCrate))return {v(1.416f,-2.41f,.231f),"咬开木箱",true};
        if(!nearSoda())return {v(3.216f,fizz::mouthY,.221f),"穿过侧门",true};
        if(soda.unlocked>=0)return {v(fizz::doorX,streetLead,.211f),"穿过卷门上街",true};
        int closest=-1;float near=1.e6f;
        for(int n=0;n<fizz::bottles;++n)if(soda.pins[n].open<0){
            float d=len2(xy(fizz::spot(n)-p));
            if(d<near){closest=n;near=d;}
        }
        if(closest>=0)return {fizz::spot(closest)+Z*.352f,"撞倒汽水瓶",true};
    }
    if(layer==1&&!onGallery()){
        if(hasLoft()&&!toyHunt&&size<=.81f)return {cinema::lift+Z*.123f,"按空格上楼",true};
        return {};
    }
    if(onGallery()&&layer==1&&id!=fp::Screen&&(p.y<cinema::doorY)!=(mark.point.y<cinema::doorY)){
        float sign=p.y<cinema::doorY?1.f:-1.f;
        if(p.x<cinema::canvasR+radius()){
            if(movie.breach<0)return {v(-.576f,cinema::doorY,cinema::deck+.211f),"咬开幕布",true};
            return {v(movie.holeX,cinema::doorY+sign*.24f,cinema::deck+.11f),"穿过破洞",true};
        }
    }
    if(id==fp::HighWindow)return windowLead();
    if(id==fp::Train&&!parade())return yard.activated<0?roomPlace(fp::Domino):Badge{courtGong()+Z*.26f,"等金锣响",true};
    auto seekMeal=[&]()->Badge{
        int best=-1;
        float cost=1.e6f;
        // Prefer reachable parts on the current side of the cabinet, then a
        // small wind-up toy over a larger toy that hasn't been unlocked.
        for(int j=0;j<int(food.size());j++){
            auto& f=food[j];
            if(f.p.y>=0||(f.p.y<sillY)!=(p.y<sillY)||!canEat(f))continue;
            float d=len(xy(f.p-p));
            float score=d*(1-.238f*dotp(heading(viewYaw),unit(xy(f.p-p))));
            if(score<cost){best=j;cost=score;}
        }
        if(best>=0)return {food[best].p+Z*.058f,"先吃这里的零件",true};
        for(int j=seaLayout;j<clockLayout;j++)if(available(j)&&!gone(j)&&(town[j].pos.y<sillY)==(p.y<sillY)){
            float d=len2(xy(town[j].pos-p));
            if(d<cost){cost=d;best=j;}
        }
        if(best>=0)return beacon(best);
        return {};
    };
    if(!onGallery()&&!isBus()){
        bool small=(id==fp::Stool||id==fp::Front)&&fall<0&&points<meal;
        small|=id==fp::Parcel&&points<meal;
        small|=id==fp::Shell&&points<4;
        Body target=goalToy(id);
        if(target!=Body::Case){
            int toyID=scene->rideID[int(target)];
            small|=toyID>=0&&!available(toyID);
        }
        if(small){auto snack=seekMeal();if(snack.valid)return snack;}
    }
    if(id==fp::Shell&&!shellTarget().valid){
        if(radioBox.lift<0&&radioBox.unlatched<0)return {v(radio::x,radio::y,.124f),"咬破收音机布网",true};
        return {v(radio::x,radio::y+.316f,.117f),"回头找黄铜旋钮",true};
    }
    if(id==fp::Stool&&fall<0&&points>=meal)return {foot(weakest())+Z*.096f,"咬断凳腿",true};
    if(id==fp::Front){
        if(!isBus())return fall<0?Badge{foot(weakest())+Z*.103f,"咬断凳腿",true}:Badge{toy()+Z*.113f,"接住小巴",true};
        if(fractured<4&&!railReady){
            if(!freeExit()&&p.y<boardY+.081f)return {v(0,boardY,.128f),"推动凳板",true};
            return {v(clamp(p.x,-.696f,.696f),0,.094f),"咬开门槛",true};
        }
        return {v(mark.point.x,streetLead,.211f),"驶出正门",true};
    }
    if(id==fp::Parcel&&!unlockedSide()&&miniatures()==0)return roomPlace(fp::Mouse);
    if(id==fp::Parcel&&p.y<0&&outgrewInset())return {mark.point,"换个矮形态或走正门",true};
    if(id==fp::Parcel&&inset.opened>=0){
        // "Opened" is permanent. A toy can grow or change body before returning.
        float x=inset.markX,half=.87f*radius();
        if(p.y<0&&insetClear(*this,p.x,half))x=p.x;
        else if(p.y<0&&!insetClear(*this,x,half)){
            // The remaining legal centre interval may be narrower than a map cell.
            auto lane=insetLane();
            if(!lane.clear)return {v(lane.x,0,mark.point.z),"再咬宽绿门缺口",true};
            x=lane.x;
        }
        return {v(x,streetLead,.173f),"从绿门缺口出去",true};
    }
    return mark;
}
void Game::pinRoom(int id){
    if(!fp::valid(id)||paper.pin==id){pin(-1);return;}
    if(!canPinRoom(id))return;
    manualGoal=-1;vine.follow=false;paper={};paper.pin=id;
    followPaper();
    notify(fp::keys[id].clue,2.24f);
}
void Game::followPaper(){
    if(!plan::valid(paper.pin))return;
    if(!planVisible()||!canPinRoom(paper.pin)){paper={};return;}
    // step() follows the paper just before advancing the jaw. A successful
    // bite leaves biting at zero for this one tick, including drawer pulls.
    bool changed=biting==0.f||radioBox.escaped==time||inset.last==time||(railReady&&beamTimer==.37f);
    if(paper.next>time&&!changed){
        // Drop a trailing alignment point as soon as we enter the gap.
        if(paper.route.size()<3||!throughDoor(paper.route.back()))return;
        V end=paper.route.back();
        float plane=throughHatch(end)?sillY:0.f;
        if(fabsf(p.y-plane)>radius()+.083f||!clearStrip(*this,p.x,end))return;
    }
    paper.next=time+.193f;
    auto badge=nextRoom(paper.pin);paper.waypoint=badge;paper.route.clear();
    if(!badge.valid||starting()||movie.aboard||dropping())return;
    if(onGallery()&&movie.broken>=0&&cinema::fragile(p,.01f))return;
    paper.route=roomPath(badge.point);
    if(paper.route.size()>2&&(throughDoor(badge.point)||len2(xy(p-badge.point))>.36f)){
        V next=paper.route[1];
        next.z=(onGallery()?cinema::deck:.0f)+.107f;
        paper.waypoint={next,"绕到这边",true};
    }
}
std::vector<V> Game::roomPath(V goal)const{
    // The indoor grid ends before the street and can round a narrow opening
    // onto a surviving bar. Plan to the near side and test the last leg below.
    const V exit=goal;
    const bool passage=!onGallery()&&throughDoor(exit);
    float plane=throughHatch(exit)?sillY:0.f,sign=exit.y>plane?1.f:-1.f;
    if(passage){
        if((p.y-plane)*sign>=0||(fabsf(p.y-plane)<=radius()+.083f&&clearStrip(*this,p.x,exit)))return {p,exit};
        goal.y=plane-sign*(radius()+.083f);
    }
    // A small, temporary graph. The same blocker extents that stop the
    // player are rasterised at the current body's ankle and shoulder height.
    // Preserve every original node, including the centre line. Extend the
    // grid through the two shared walls to the studio and soda counter.
    constexpr int extra=33,w=49+extra*2,h=97,n=w*h;
    constexpr float step=.106f,x0=-2.544f,y0=-10.13f;
    std::array<bool,n> solid{};
    int start=0;
    auto index=[=](V q){
        int i=std::clamp(extra+int(lroundf((q.x-x0)/step)),0,w-1);
        int j=std::clamp(int(lroundf((q.y-y0)/step)),0,h-1);
        return i+j*w;
    };
    auto pos=[=](int i){return v(x0+(i%w-extra)*step,y0+(i/w)*step);};
    float r=clamp(radius()*.784f,.048f,.251f);
    auto block=[&](V lo,V hi,const Blocker* turned=nullptr){
        if(lo.x>hi.x||lo.y>hi.y)return;
        int low=index(lo-r),high=index(hi+r);
        for(int y=low/w;y<=high/w;y++)for(int x=low%w;x<=high%w;x++){
            int k=x+y*w;V a=pos(k);
            V q=turned?turned->nearest(a):simd_clamp(a,lo,hi);
            if(len2(xy(a-q))<=r*r+.00013f)solid[k]=true;
        }
    };
    if(onGallery()){
        for(int k=0;k<n;k++){
            V a=pos(k);
            bool track=canLaunch()&&a.y>cinema::front-r-.047f&&a.y<marquee::throat+.012f&&fabsf(a.x-marquee::x)<marquee::half-r;
            if((!track&&!cinema::onStage(a,r))|| (movie.broken>=0&&cinema::fragile(a,r*.38f)))solid[k]=true;
            else if(fabsf(a.y-cinema::doorY)<r+.059f&&!screenFits(a.x,size*.467f,r))solid[k]=true;
        }
        block(cinema::lantern-v(.231,.246),cinema::lantern+v(.231,.246));
    }else{
        for(int k=0;k<n;k++){
            V a=pos(k);
            // A damaged opening may be narrower than the old shop margin.
            // Its blockers, not the undamaged floor rectangle, decide entry.
            bool wing=(goal.x<=darkroom::inner||nearStudio()||!studio.intact())&&
                a.x<darkroom::inner+r+.032f&&a.x>=-5.82f+r&&a.y> -5.44f+r&&a.y<=.028f;
            bool east=soda.lifted>=0&&a.x>fizz::inside-r-.052f&&a.x<=fizz::farWall-r&&
                      a.y>=fizz::rear+r&&a.y<=.028f;
            if(!wing&&!east&&(fabsf(a.x)>shopHalf-r||a.y<yardEnd+r||a.y>.028f))solid[k]=true;
        }
        for(auto& wall:scene->walls){
            if(!liveWall(wall)||wall.lo.z>size*.392f||wall.hi.z<.006f)continue;
            if(wall.s)block(wall.centre()-wall.worldHalf(),wall.centre()+wall.worldHalf(),&wall);
            else block(wall.lo,wall.hi);
        }
        if(fall<0)for(int i=0;i<4;i++)block(foot(i)-.033f,foot(i)+.033f);
        if(receiver()){
            using namespace radio;
            for(int j:{-1,1}){
                if(radioBox.pulled[j>0]>=0)continue;
                float a=x+j*.483f;
                block(v(a-.071f,back),v(a+.071f,y+.027f));
            }
            for(int i=0;i<w;i++){
                V a=pos(i);
                if(fabsf(a.x-x)>half||grilleOpen(a.x,0,r,.39f*size))continue;
                block(v(a.x,y-.006f),v(a.x,y+.006f));
            }
        }
        for(int k=0;k<bars;k++)if(!yard.open(k))block(v(barCenter(k)-.066f,sillY-.016f),v(barCenter(k)+.066f,sillY+.016f));
        for(auto& f:food)if(f.eaten<0&&(f.kind==Basin||f.kind==CableDrum)&&f.p.y<0)
            block(f.p-foodR[f.kind]*.934f,f.p+foodR[f.kind]*.934f);
    }
    start=index(p);solid[start]=false;
    const int end=index(goal);
    std::array<int,n> previous;previous.fill(-1);
    std::array<float,n> cost;cost.fill(1.e7f);
    struct Item {int i;float score;bool operator<(const Item& x)const{return score>x.score;}};
    std::priority_queue<Item> open;
    auto distance=[&](int k){return len(xy(pos(k)-goal));};
    previous[start]=start;cost[start]=0;
    open.push({start,distance(start)});
    int best=start;float nearest=distance(start);
    while(!open.empty()){
        int k=open.top().i;
        float score=open.top().score;
        open.pop();
        float d=distance(k);
        if(score>cost[k]+d+.00001f)continue;
        if(d<nearest){nearest=d;best=k;}
        if(k==end||d<.083f){best=k;break;}
        if(k%w==0||k%w==w-1||k/w==0||k/w==h-1)continue;
        for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++){
            if(!x&&!y)continue;
            if(k%w+x<0||k%w+x>=w||k/w+y<0||k/w+y>=h)continue;
            int next=k+x+y*w;
            if(solid[next]||(x&&y&&(solid[k+x]||solid[k+y*w])))continue;
            float steps=cost[k]+step*(x&&y?1.4143f:1.f);
            if(cost[next]<=steps)continue;
            cost[next]=steps;previous[next]=k;
            open.push({next,steps+distance(next)});
        }
    }
    std::vector<V> raw;
    for(int k=best;k!=start;k=previous[k])raw.push_back(pos(k));
    raw.push_back(xy(p));
    std::reverse(raw.begin(),raw.end());
    std::vector<V> path{p};
    auto direct=[&](V a,V b){
        int samples=std::max(1,int(len(xy(b-a))/(step*.35f)));
        for(int i=1;i<=samples;i++)if(solid[index(mix(a,b,i/float(samples)))])return false;
        return true;
    };
    for(int i=0;i+1<int(raw.size());){
        int next=int(raw.size())-1;
        while(next>i+1&&!direct(raw[i],raw[next]))next--;
        path.push_back(raw[next]);
        i=next;
    }
    // Only the final portion enters an object that the player has to bite.
    float remaining=len2(xy(path.back()-goal));
    if(remaining<.178f){
        if(path.size()>1)path.back()=goal;
        else path.push_back(goal);
        if(passage){
            V a=path[path.size()-2];
            float pad=throughHatch(exit)?radius()+.017f:exit.x>=wicket::low?radius()+.039f:.062f+radius()*.84f;
            float t=clamp(((plane-a.y)*sign-pad)/((exit.y-a.y)*sign));
            V entry=mix(a,exit,t);
            if(clearStrip(*this,entry.x,exit)&&direct(a,entry))path.back()=exit;
            else path.push_back(exit);
        }
    }
    return path;
}
}
