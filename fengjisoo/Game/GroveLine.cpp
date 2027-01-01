#include "Play.hpp"
namespace alley {
namespace rail=citrus;
bool Game::lineOpen()const{
    return afterBarrier()&&has(Body::Peafowl)&&!has(Body::Coach)&&!orchardRun&&
           !gone(scene->busID)&&!sky()&&size<6.71f;
}
bool Game::atBasket()const{
    return lineOpen()&&!ropeRide()&&grounded&&time-line.released>4.88f&&
           len2(xy(p-rail::mill))<3.71f*3.71f;
}
bool Game::showBasket()const{
    return lineOpen()&&!ropeRide()&&line.aboard<0&&manualGoal<0&&
         (treetopRun||amongTrees())&&len2(xy(p-rail::mill))<21.f*21.f;
}
Badge Game::lineGoal()const{
    if(!ropeRide())return {rail::mill+Z*.891f,"运果筐",true};
    for(int i=0;i<rail::loads;i++){
        if(line.bitten[i]>=0||rail::fraction(i)<line.progress-.018f)continue;
        return {rail::crate(i,time)+Z*.719f,"蜜橘网兜",true};
    }
    return {v(-2.f,22.f,1.f),"跳向集市",true};
}
bool Game::moveBasket(const Input& in,float dt){
    bool tapped=in.jump&&!didJump;
    if(!ropeRide()){
        if(!tapped||!atBasket())return false;
        line.aboard=time;line.from=p;line.progress=0;
        line.swing=line.offset=line.speed=line.rate=0;
        line.zip=-10;manualGoal=-1;manualLook=0;charge=1;
        requestedJump=hover=slam=thrust=glide=dash=safeTurn=quickTurn=0;
        grounded=false;velocity=O;jumpSpeed=0;
        emit(Sound::Axle,.651f,.813f);
        notify("A D 左右摆筐，按住 J 咬下果串",2.72f);
    }
    float age=time-line.aboard;
    didJump=in.jump;
    bool raised=age>=rail::windup;
    if(age>=rail::runup&&age-dt<rail::runup)emit(Sound::Ratchet,.62f,.86f);
    if(raised&&age-dt<rail::windup)emit(Sound::Ding,.571f,1.173f);
    float u=line.progress;
    float wish=in.sprint?8.54f:in.y>0?6.97f:in.y<0?2.49f:4.872f;
    bool wind=time-line.zip<1.442f;
    if(wind)wish+=2.79f;
    line.rate=approach(line.rate,raised?wish:0.f,5.69f,dt);
    line.progress=clamp(u+line.rate*dt/rail::length());
    if(u<.568f&&line.progress>=.568f){
        notify("看地面的落点圈，按空格跳去追 07 路",2.92f);
        emit(Sound::Whistle,.432f,1.16f);
    }
    // A short damped swing. The centre of mass rises towards either side.
    float pull=in.x*1.962f;
    line.speed+=dt*((pull-line.offset)*58.61f-line.speed*10.67f);
    line.offset=clamp(line.offset+line.speed*dt,-2.178f,2.178f);
    line.swing=approach(line.swing,line.speed,9.4f,dt);
    V before=p;
    float board=smooth(.0f,rail::runup,age);
    p=mix(line.from,line.platform(time),board)+Z*(.448f*sinf(pi*board));
    float move=len(p-before);
    velocity=dt>.000001f?xy(p-before)/dt:O;
    travel+=move;wheelSpin+=move*.08f;
    jumpSpeed=0;grounded=false;safeTurn=0;
    bank=approach(bank,line.roll(),13.37f,dt);
    tilt=approach(tilt,.051f*sinf(time*1.62f)*line.lift(time),8.51f,dt);
    steer=approach(steer,clamp(-.067f*line.swing,-.44f,.44f),5.92f,dt);
    float face=rail::direction()+.511f*smooth(.58f,1.f,line.progress);
    yaw=follow(yaw,face+.073f*line.swing,8.1f,dt);
    if(manualLook<=0){
        viewYaw=follow(viewYaw,face,3.96f,dt);
        viewPitch=approach(viewPitch,0,3.87f,dt);
    }
    if((age>rail::runup+.118f&&tapped)||line.progress>.999f)leaveBasket();
    return true;
}
void Game::biteNet(bool pressed){
    int chosen=-1;
    float best=1e5f;
    bool wide=time-line.zip<1.452f;
    if(line.lift(time)>.72f){
        for(int k=0;k<rail::loads;k++)if(line.bitten[k]<0){
            V d=rail::crate(k,time)-p;
            float f=dotp(d,rail::forward()),side=fabsf(dotp(d,rail::right()));
            if(f<-.57f||f>2.08f+.093f*size||side>(wide?4.46f:1.13f+.072f*size))continue;
            float cost=fabsf(f-1.621f)+side*.27f;
            if(cost<best){best=cost;chosen=k;}
        }
    }
    if(chosen<0){
        if(pressed)emit(Sound::Click,.263f,.781f);
        return;
    }
    line.bitten[chosen]=time;
    V q=rail::crate(chosen,time);
    countBite();swallowed++;bites++;biting=0;growth=1;impact=.451f;
    if(firstBite<0)firstBite=time;
    pickup="蜜橘网兜";bonus+=.061f;
    emit(Sound::Tear,.472f,1.17f,earPan(q));
    emit(Sound::Fruit,.618f,.87f+.089f*line.count(),earPan(q));
    spray(q,unit(mouth()-q),Crumb,15,1.71f);
    spray(q,Z,LeafBit,7,1.63f);
    if(line.count()>=rail::loads){
        flywheel.tension=time;charge=1;
        notify("七串全中！跳下去，落地再来一口",2.283f);
        emit(Sound::Gong,.581f,1.31f);
    }else if(line.count()==3&&lengthGoal()>=3.95f){
        notify("现在够大了，能咬 07 路了",1.715f);
    }
}


namespace {
float pushHeight(const Game& g){
    return 2.76f+g.line.lift(g.time)*.76f+(g.line.count()==citrus::loads?.72f:0.f);
}
}
V Game::dropSpeed()const{
    float t=smooth(.362f,1.f,line.progress);
    V d=unit(mix(rail::forward(),unit(v(-1.27f,22.3f,0)-rail::north),t));
    float speed=7.131f+line.rate*.581f+(line.count()==rail::loads?1.141f:0.f);
    return d*speed+rail::right()*clamp(.23f*line.swing,-1.79f,1.79f);
}
V Game::dropSpot()const{
    V path=ropeRide()?dropSpeed():xy(velocity);
    float start=ropeRide()?pushHeight(*this):jumpSpeed;
    V q=p;
    float gravity=10.75f*(1.f+.143f*std::max(size-1.f,0.f));
    // Refine the ballistic contact against the sloping market road. The
    // marker predicts an unsteered jump and follows any in-air correction.
    for(int i=0;i<3;i++){
        float y=ground(q.y);
        float t=(start+sqrtf(std::max(.0f,start*start+2.f*gravity*(p.z-y))))/gravity;
        q=p+path*clamp(t,0.f,2.56f);
    }
    q.z=ground(q.y)+.051f;
    return q;
}
void Game::leaveBasket(){
    velocity=dropSpeed();jumpSpeed=pushHeight(*this);
    line.released=time;
    grounded=false;requestedJump=slam=hover=0;impact=.432f;
    if(!grounded&&chain>0)chainTTL=std::max(chainTTL,2.48f);
    emit(Sound::Wing,.68,1.247f);
    spray(p,Z*.28f-heading(yaw),LeafBit,18,2.87f);
    if(line.count()==rail::loads)flywheel.tension=time;
}
void Game::airSteer(V direction,float strength,float dt){
    if(strength<.01f)return;
    V fwd=unit(velocity);
    float speed=std::max(6.188f,len(velocity));
    float force=dotp(fwd,direction);
    V steer=direction-fwd*force;
    float gain=clamp(speed+force*dt*4.5f,5.119f,14.351f);
    velocity=unit(fwd+steer*(1.753f*dt*strength))*gain;
}
void Game::catchRoad(){
    line.landed=time;
    V bus=town[scene->busID].pos;
    bool near=!gone(scene->busID)&&closeness(scene->busID,p)<size*1.12f;
    bool ripe=near&&available(scene->busID);
    int n=line.count();
    if(near){
        emit(Sound::Horn,.66f,.969f,earPan(bus));
        route07.held=std::max(route07.held,time+(n>=3?2.71f:1.437f));
    }
    if(ripe&&n>=3){
        strike(scene->busID,n==rail::loads?5:2,false);
        biting=.057f;
        if(!gone(scene->busID))notify("截住了！按住 J 咬下 07 路",2.24f);
    }else if(!has(Body::Coach)){
        notify(lengthGoal()<3.95f?"沿街再吃一点，长到 3.95 米":"顺着车票追 07 路",2.36f);
    }
    if(n>=3){
        charge=1;
        emit(Sound::Clack,.516f,.786f);
    }
    spray(p,unit(Z-.283f*heading(yaw)),LeafBit,21,2.13f);
    spray(p,Z,Dust,18,2.26f);
}
void Game::lineFocus(float& dist,float& elevation,V& aim)const{
    if(manualLook>0||portraitMix>.17f)return;
    float rise=smooth(.0f,.92f,time-line.aboard);
    float weight=rise*(ropeRide()||ropeAir()?1.f:1.f-smooth(.0f,.676f,time-line.landed));
    float jump=ropeRide()?smooth(.513f,.921f,line.progress):1.f;
    float angle=.336f+.323f*jump;
    float desired=clamp(1.49f*size+4.12f,8.887f,13.24f);
    dist=mix(dist,desired*zoom,weight);
    elevation=mix(elevation,angle+viewPitch,weight);
    V lookout=p+heading(yaw)*size*(.61f+.32f*jump)+Z*size*.284f;
    if(ropeAir())lookout.z=mix(lookout.z,dropSpot().z+size*.162f,.232f);
    aim=mix(aim,lookout,weight);
}
}

