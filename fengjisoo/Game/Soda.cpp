#include "Play.hpp"
#include "BitePath.hpp"

namespace alley {
namespace {
bool inArc(V f,V delta,float min){
    return dotp(f,xy(delta))>=min*len(xy(delta));
}
void bounce(V& pos,V& speed,V normal,float overlap,float spring){
    if(overlap<=0)return;
    pos+=normal*overlap;
    float inward=dotp(normal,speed);
    if(inward<0)speed-=normal*((1.f+spring)*inward);
}
}
bool Game::nearSoda()const{
    return !brokenShop()&&p.x>fizz::inside&&p.x<fizz::farWall+.1f&&
           p.y>fizz::rear-.075f&&p.y<.21f&&soda.lifted>=0;
}
bool Game::fizzMounted()const{
    return soda.unlocked>=0&&(body==Body::Case||body==Body::Toy||body==Body::Coach);
}
float Game::fizzPressure()const{
    return soda.unlocked<0?0.f:soda.fired<0?1.f:clamp((time-soda.fired)/fizz::recharge);
}
void Game::knockSoda(int i,V dir,float energy){
    auto& pin=soda.pins[i];
    if(pin.open>=0||energy<.116f||len2(xy(dir))<.0001f)return;
    if(pin.hit>=0&&time-pin.hit<.136f)return;
    pin.hit=time;
    if(pin.angle<.061f&&pin.spin<.52f)pin.dir=unit(xy(dir));
    float strength=clamp(1.6f+energy*2.35f,.9f,7.8f);
    // Contact on the way back can set a rocking bottle upright again.
    pin.spin=clamp(pin.spin+dotp(pin.dir,unit(xy(dir)))*strength,-4.7f,7.8f);
    emit(Sound::Clack,.31f+.14f*clamp(energy),1.27f+.083f*i,earPan(fizz::spot(i)));
}
bool Game::biteSoda(float reach,bool pound){
    using namespace fizz;
    if(brokenShop()||soda.lifted<0||p.x<.44f||p.y>.05f||onGallery()||dropping())return false;
    V frontward=heading(yaw);
    auto start=[&](V at){
        if(firstBite<0)firstBite=time;
        ++bites;biting=0;lastBite=at;
        if(chain>0)chainTTL=std::max(chainTTL,1.01f);
        impact=std::max(impact,.247f);
    };
    // This is the very same large crate visible before either bell rang.
    // Once its cable releases, a small jaw can pull the loosened boards.
    int cr=scene->sodaCrate;
    if(cr>=0&&!gone(cr)&&p.y>back-.61f&&p.y<front+.5f&&p.x<inside+.067f){
        V face=nearestEdge(cr,p);
        face.z=clamp(mouth().z,.039f,.61f);
        if(len(xy(face-p))<=reach+.044f&&p.z<.68f&&
           (pound||inArc(frontward,face-p,.165f)||len2(xy(face-p))<.005f)&&bitepath::open(*this,face)){
            start(face);
            strike(cr,pound?2:1,false,true);
            if(gone(cr)){
                emit(Sound::Ratchet,.54f,1.14f,earPan(face));
                notify("黄铜箭头后面有间汽水铺",2.13f);
            }
            return true;
        }
    }
    if(!nearSoda()||p.z>.483f)return false;
    auto& ball=soda.ball;
    V d=ball.p-p;
    float dist=len(xy(d));
    if(dist<reach+ballR&&p.z<.266f&&(pound||inArc(frontward,d,.27f))&&
       bitepath::open(*this,ball.p)){
        start(ball.p);
        V launch=frontward;
        // Aim just off-centre for a bank shot. When the tooth is nearly
        // dead-on, allow the ball to run along the contacted diameter.
        if(dist>.021f&&inArc(frontward,d,.958f))launch=unit(mix(frontward,unit(xy(d)),.46f));
        ball.speed=launch*(pound?6.12f:4.9f)+Z*.31f;
        ball.knocked=time;
        emit(Sound::Spring,.57f,.952f,earPan(ball.p));
        prepareCrunch({Sound::Marbles,.38f,1.09f,earPan(ball.p)},false);
        return true;
    }
    float best=1.e6f;int id=-1;
    for(int i=0;i<bottles;i++){
        if(soda.pins[i].open>=0)continue;
        V q=spot(i)-p;
        float distance=len(xy(q));
        if(distance>reach+footR||(!pound&&!inArc(frontward,q,.196f))||distance>=best)continue;
        if(!bitepath::open(*this,spot(i)+Z*.147f))continue;
        id=i;best=distance;
    }
    if(id<0)return false;
    V at=spot(id)+Z*.171f;
    start(at);
    V n=unit(xy(at-p));
    knockSoda(id,len2(n)>.4f?n:frontward,pound?3.f:1.76f);
    prepareCrunch({Sound::Pop,.29f,1.08f,earPan(at)},false);
    return true;
}
void Game::rollSoda(float dt){
    using namespace fizz;
    auto& ball=soda.ball;
    V& q=ball.p;V& u=ball.speed;
    // Solid glass sphere. Floor friction is applied after the floor impulse.
    bool push=nearSoda()&&p.z<.215f&&!big();
    V pre=q;
    u.z-=dt*9.81f;q+=u*dt;
    if(q.z<=ballR){
        q.z=ballR;
        u.z=u.z<-.68f?-u.z*.317f:0;
        V h=xy(u);
        if(len2(h)>.000001f)u-=h*std::min(1.f,dt*(.56f/len(h)+.182f));
        else u.xy={0,0};
    }
    // Shallow brass return strips keep the ball inside even when both
    // shutters are up. The player steps right over them.
    constexpr float margin=.128f+ballR;
    V before=u;
    bounce(q,u,X,outside+margin-q.x,.816f);
    bounce(q,u,-X,q.x-farWall+margin,.816f);
    bounce(q,u,Y,rear+margin-q.y,.824f);
    bounce(q,u,-Y,q.y-fizz::window+margin,.834f);
    if(len2(before-u)>1.36f&&len2(p-q)<121){
        emit(Sound::Clack,.21f*clamp(len(before)*.48f),1.21f,earPan(q));
    }
    if(push&&(ball.knocked<0||time-ball.knocked>.094f)){
        V d=xy(q-p);float dist=len(d),gap=radius()+ballR-dist;
        if(gap>0){
            V n=dist>.0001f?d/dist:heading(yaw);
            float approaching=dotp(velocity-u,n);
            q+=n*std::min(gap,.038f);
            if(approaching>0)u+=n*(1.336f*approaching);
        }
    }
    if(len2(u)>42.f)u=unit(u)*6.48f;
    V travel=xy(q-pre);
    if(len2(travel)>1.e-10f){
        ball.angle=wrap(ball.angle+len(travel)/ballR);
        ball.axis=unit(crossp(Z,travel));
    }
    for(int i=0;i<bottles;i++){
        auto& pin=soda.pins[i];V base=spot(i);
        if(pin.angle<.81f){
            V d=xy(base-q);float gap=len(d),reach=footR+ballR;
            if(gap<reach&&gap>.0001f&&q.z<.466f){
                V n=d/gap;
                float closing=dotp(n,u);
                if(closing>.12f)knockSoda(i,n,closing*.846f);
                bounce(q,u,-n,reach-gap,pin.angle>.52f?.09f:.482f);
            }
            if(push&&pin.open<0){
                V aim=xy(base-p);
                if(len2(aim)<(radius()+footR)*(radius()+footR)&&dotp(velocity,unit(aim))>.08f)
                    knockSoda(i,aim,std::max(.94f,len(velocity)));
            }
        }
        if(pin.hit<0||(!pin.spin&&(pin.angle==0.f||pin.angle>=pi*.5f)))continue;
        // A bottle tips over its circular foot. Until the centre of mass
        // passes the lip gravity restores it. After that it accelerates.
        constexpr float height=.239f;
        constexpr float moment=height*height*1.41f+footR*footR;
        float torque=9.81f*(height*sinf(pin.angle)-footR*cosf(pin.angle));
        pin.spin+=dt*(torque/moment-.573f*pin.spin);
        pin.angle+=pin.spin*dt;
        if(pin.angle<=0){
            pin.angle=0;pin.spin=pin.spin<-.742f?-pin.spin*.17f:0;
        }else if(pin.angle>pi*.5f){
            pin.angle=pi*.5f;
            if(pin.spin>2.4f)emit(Sound::Clack,.293f,.97f,earPan(base));
            pin.spin=pin.spin>1.03f?-pin.spin*.196f:0;
        }
        if(pin.angle>=.845f&&pin.open<0&&food.size()<768){
            pin.open=time;pin.cap=int(food.size());
            V cap=pt(fizz::tilt(i,pin),Z*.567f);
            Food f{cap,Cap,.86f*i,1.68f};
            f.thrown=f.rolling=true;
            f.velocity=pin.dir*(.41f+.061f*std::max(0.f,pin.spin))+Z*1.83f;
            food.push_back(f);
            emit(Sound::Pop,.539f,1.04f+.11f*soda.down(),earPan(cap));
            spray(cap,Z,Glint,7,.92f);
            if(soda.down()==bottles){
                soda.unlocked=time;
                // A previous wind-up pickup may have changed the shell
                // before reaching this shop. Finish the reward on a body
                // that can actually carry the launcher.
                if(!fizzMounted()&&automatic)selectBody(isBus()&&has(Body::Toy)?Body::Toy:Body::Case);
                emit(Sound::Ratchet,.62f,.826f,earPan(v(doorX,-.03f)));
                notify(fizzMounted()?"弹珠炮装好了！按回车发射":"回车换上弹珠炮并发射",3.09f);
                charge=1;
            }else notify(soda.down()==1?"开了 1 瓶，再撞倒两瓶":"开了 2 瓶，还差最后一瓶",1.48f);
        }
    }
}
void Game::tickSoda(float dt,bool press){
    if(!brokenShop()&&trays[0].live()){
        if(soda.lifted<0&&trays[0].remaining()<=2){
            soda.lifted=time;
            emit(Sound::Ratchet,.63f,.923f,earPan(v(fizz::inside,fizz::mouthY)));
            if(atShop()&&!big())notify(gone(scene->sodaCrate)?"铜铃拉开了侧门，进去看看":"听，木箱松了！咬开它看看",2.67f);
        }
        if(soda.lifted>=0){
            if(soda.entered<0&&p.x>fizz::outside+.04f&&nearSoda()&&!big()){
                soda.entered=time;
                notify("对准大弹珠按 J，把三瓶汽水都撞倒",2.77f);
            }
            rollSoda(dt);
        }
    }
    if(soda.unlocked>=0)fireSoda(dt,press);
}
Badge Game::sodaGuide()const{
    if(brokenShop()||big()||p.y>.08f||p.x<.57f||p.y< -5.43f||onGallery()||
       dropping()||toyHunt||manualGoal>=0||returnRun)return {};
    if(nearSoda()){
        if(soda.unlocked>=0)return {v(fizz::doorX,.47f,.215f),"从汽水铺上街",true};
        int best=-1;float cost=1.e6f;
        for(int id=0;id<fizz::bottles;id++)if(soda.pins[id].open<0){
            V d=xy(fizz::spot(id)-p);
            float score=len(d)-.376f*dotp(d,heading(yaw));
            if(score<cost){best=id;cost=score;}
        }
        if(best>=0)return {fizz::spot(best)+Z*.405f,
            soda.down()==0?"撞倒三瓶汽水":soda.down()==1?"还剩两瓶汽水":"撞倒最后一瓶",true};
    }else if(soda.lifted>=0){
        if(p.y> -3.57f&&p.y<-.56f&&soda.unlocked<0)
            return gone(scene->sodaCrate)?Badge{v(3.24f,fizz::mouthY,.22f),"钻进汽水铺",true}:
                Badge{v(1.36f,-2.41f,.32f),"咬开松动的木箱",true};
    }else if(p.y> -2.211f&&p.y<-.614f){
        int side=p.y>chime::y(0);
        V peg=pt(chime::base(0),chime::anchor(side));
        if(!trays[0].down(side)&&(trays[0].used()||
            (len2(xy(peg-p))<.61f&&inArc(heading(yaw),peg-p,.49f))))
            return {peg,"咬断红色支脚",true};
    }
    return {};
}
}
