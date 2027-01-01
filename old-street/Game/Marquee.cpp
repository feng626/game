#include "Play.hpp"
namespace alley {
namespace mw=marquee;
bool Game::canLaunch()const{
    return hasLoft()&&movie.all()&&chute.cast<0&&!toyHunt&&!reelRun&&!big()&&streetTime<0;
}
float Game::extension()const{
    if(!hasLoft()||!movie.all()||toyHunt||reelRun||big())return 0.f;
    if(streetTime>=0&&chute.cast<0)return 0.f;
    float deployed=smooth(.054f,.963f,time-movie.film);
    return chute.cast<0?deployed:deployed*(1-smooth(1.49f,2.896f,time-chute.cast));
}
bool Game::onTrack()const{
    return movie.upstairs&&canLaunch()&&p.y>cinema::front-.125f&&fabsf(p.x-mw::x)<mw::half;
}
Badge Game::windowLead()const{
    if(!canLaunch())return {};
    if(onTrack()||fabsf(p.x-mw::x)<.217f)
        return {v(mw::x,chute.rip<0?-.033f:.42f,cinema::deck+.147f),chute.rip<0?"冲破画报窗":"从这里飞出去",true};
    return {mw::hinge-Y*.361f+Z*.088f,"左边的送片轨",true};
}
bool Game::trackWalls(float contact){
    if(!movie.upstairs||!canLaunch()||extension()<.981f)return false;
    float front=cinema::front;
    float pad=std::min(.281f,contact+.036f);
    float width=mw::half-pad;
    if(p.y<=front-.076f-contact)return false;
    if(p.y<front-.007f&&fabsf(p.x-mw::x)>width+.062f)return false;
    // After crossing the hinge, hold the sides but allow reversing back
    // into the gallery. The far edge is blocked by a thin printed sheet.
    p.x=clamp(p.x,mw::x-width,mw::x+width);
    if(fabsf(p.x-mw::x)>width-.001f&&velocity.x*(p.x-mw::x)>0)velocity.x=0;
    if(velocity.y>0&&fabsf(velocity.x)<.139f)p.x=mix(p.x,mw::x,.018f);
    if(chute.first<0){
        chute.first=time;
        notify("沿铜轨加速，撞开那张画报",2.38f);
    }
    if(chute.rip<0&&p.y> -pad){
        p.y=-pad;velocity.y=std::min(.0f,velocity.y);
        if(time-chute.first>2.8f&&hintDelay<=0){
            notify("按住 J 咬开画报，也可以后退一点再冲",2.51f);
            hintDelay=3.25f;
        }
    }
    if(p.y>mw::throat&&chute.rip>=0)fireChute();
    return true;
}
bool Game::tearBill(float reach,bool force){
    if(!onTrack()||chute.rip>=0||p.y< -reach-.067f||(!force&&cosf(yaw)<-.16f))return false;
    chute.origin=clamp(p.x+.16f*size*sinf(yaw),mw::x-.4f,mw::x+.4f);
    chute.rip=time;
    countBite();pickup="皮影画报";swallowed++;points+=2;growth=.83f;
    if(isBus())carried+=2;
    ++bites;biting=0;if(firstBite<0)firstBite=time;
    safeTurn=.132f;lockAngle=0;impact=.633f;
    V point=v(chute.origin,.003f,cinema::deck+size*.317f);
    emit(Sound::Tear,.649f,force?.831f:1.03f,earPan(point));
    emit(Sound::Punch,.418f,1.315f);
    spray(point,unit(Y+Z*.59f),Chip,14,1.43f);
    spray(point,unit(Y+Z*.17f),Dust,19,1.17f);
    if(force){
        velocity.y=std::max(1.781f,velocity.y);dash=.221f;
    }
    return true;
}
void Game::fireChute(){
    chute.cast=time;
    movie.upstairs=movie.aboard=false;
    movie.down=true;movie.change=time;
    bool fast=chute.wind>.157f||velocity.y>1.307f;
    if(!isBus())busTime=time;
    grounded=false;charge=1;requestedJump=hover=slam=0;
    jumpSpeed=fast?1.13f:.67f;
    // Retain steering. A hard run crosses the canvas closer to its lip.
    velocity.y=fast?4.257f:3.037f;
    velocity.x=clamp(velocity.x+.23f,-.412f,1.27f);
    yaw=wrap(yaw);dash=fast?.422f:.333f;safeTurn=0;
    impact=.52f;ear.lastAction=time;
    hintTime=0;
    emit(Sound::Whistle,.473f,1.304f);
    if(paper.pin==plan::HighWindow)paper={};
    spray(p+Z*.079f,-Y+Z*.242f,Glint,12,1.239f);
}
void Game::sailCanvas(float priorZ,bool stomp){
    if(chute.cast<0||chute.fruit>=0||time-chute.cast>1.576f)return;
    float u=(p.x-mw::canvas.x)/mw::breadth,t=(p.y-mw::canvas.y)/mw::reach;
    float h=mw::height(u,t);
    if(chute.bounce<0){
        if(jumpSpeed>=0.f||fabsf(u)>1.058f||fabsf(t)>1.041f||p.z>h||priorZ<h-.041f)return;
        chute.bounce=time;chute.ripple=clamp(t,-.97f,.97f);
        chute.contactX=clamp(u,-.97f,.97f);
        chute.stamped=stomp||slam>0||requestedJump>0;
        landing=.69f;impact=.284f;dash=.18f;requestedJump=slam=0;
        emit(Sound::Drop,.347f,.836f,earPan(p));
    }
    float tau0=time-chute.bounce;
    if(tau0>mw::compress+.039f)return;
    if(tau0<mw::compress){
        // Compressed for fourteen simulation steps. This is the same
        // waveform seen in the fabric and the moving shadow.
        float phase=pi*tau0/mw::compress;
        float depth=mw::dip(chute.contactX,chute.ripple,chute.stamped);
        p.z=h-depth*sinf(phase);
        jumpSpeed=-depth*pi/mw::compress*cosf(phase);
        landing=clamp(.61f+.376f*sinf(phase));
        return;
    }
    p.z=h;
    bool high=chute.stamped;
    jumpSpeed=high?4.51f:3.864f;
    dash=high?.622f:.477f;velocity.y=high?4.17f:3.752f;
    velocity.x=clamp(.47f+.518f*velocity.x,-.426f,1.31f);
    landing=1;requestedJump=slam=0;grounded=false;
    impact=.686f;charge=1;
    emit(Sound::Spring,.647f,high?1.185f:.965f);
    emit(Sound::Marbles,.331f,.794f,earPan(p+Y*.417f));
    spray(p+Z*.046f,Z,Glint,17,1.67f);
    // Five oranges waiting in the canvas pocket are loose, physical fruit.
    // They can be caught in mid-air or followed downhill after they bounce.
    if(food.size()+5<=768){
        chute.fruit=int(food.size());
        for(int i=-2;i<=2;i++){
            V a=v(mw::canvas.x+.214f*i,mw::canvas.y+mw::reach-.053f,mw::height(.261f*i,.942f)+.037f);
            Food orange{a,i==0?BigOrange:Tangerine,.38f*i,1.03f-.063f*i};
            orange.thrown=orange.rolling=true;
            orange.velocity=v(.71f+i*.211f,3.04f-.173f*fabsf(float(i)),jumpSpeed+.314f-.106f*i);
            food.push_back(orange);
        }
    }
    notify(canopyRun?"接住飞起来的五个橘子！":"接住橘子！在半空也可以咬",2.32f);
}
}

namespace alley {
void Game::drawMarquee(Shot& s)const{
    if(!hasLoft()||len2(p-mw::opening)>2431.f)return;
    const auto& a=scene->marqueeArt;
    auto& l=s.moving;
    V4 porous={1.f,1.f,1.f,2.24f};
    M eye=matrix_identity_float4x4;
    l.add(a.casework,eye,porous);
    float slide=extension();
    if(chute.rip<0)l.add(a.print,eye,porous);
    else if(time-chute.rip<2.176f){
        Random wind{914238u};
        for(int i=0;i<mw::pieces;i++){
            V start=mw::place(i);
            V radial=xy(start-v(chute.origin,0));radial.z=start.z-cinema::deck-.206f;
            float distance=len(radial);
            float age=std::max(.0f,time-chute.rip-.137f*distance);
            float roll=wind.rnd(-7.31f,7.91f),flutter=wind.rnd(6.3f,10.42f);
            V drift=wind.box(.541f,.7f,.461f);
            if(age<=.001f){l.add(a.part[i],eye,porous);continue;}
            V out=unit(radial)*1.293f+drift;
            out.y+=2.346f;
            float u=1-expf(-1.397f*age),t=age*flutter;
            V q=start+u*out+v(.122f*sinf(t*.631f),.124f*cosf(t*.819f),.131f*sinf(t))*u;
            q.z-=std::max(.0f,age-.039f)*1.62f;
            q.z=std::max(ground(q.y)+.031f,q.z);
            float curl=1-smooth(1.13f,2.02f,age);
            if(curl<.018f)continue;
            M m=pose(q,.381f*roll*age)*ry(sinf(t)*.764f)*rx(roll*age)*scale(curl)*trans(-start);
            l.add(a.part[i],m,porous);
        }
    }
    if(big()||len2(p-mw::hinge)>132.f)return;
    l.add(a.pulley,trans(mw::hinge-X*.558f+Z*.128f)*rx(-13.61f*slide),porous);
    l.add(a.hook,trans(mw::hinge+Z*(.227f-.364f*smooth(.33f,.95f,slide))),porous);
    if(slide<=.012f)return;
    l.add(a.tray,trans(mw::hinge)*scale(v(1,slide,1)),porous);
    if(slide>.58f&&chute.cast<0){
        for(int i=0;i<4;i++){
            float phase=fmodf(time*.607f+i*.25f,1.f);
            float f=smooth(.0f,.184f,phase)*(1-smooth(.81f,1.f,phase));
            if(f>.01f)l.add(a.track,trans(mw::hinge+v(0,slide*(phase*1.574f-.063f),.009f))*scale(f));
        }
    }
    if(atFork()&&movie.hits<3&&paper.pin!=plan::Floor){
        // A row of moving chevrons bends from the split planks to the track.
        V begin=v(-.689f,-2.173f,cinema::deck+.023f);
        V bend=v(mw::x,-2.136f,cinema::deck+.023f);
        V end=mw::hinge+Z*.023f;
        for(int k=0;k<6;k++){
            float t=fmodf((relaxed?.019f:time*.479f)+k/6.f,1.f);
            V pivot=mix(mix(begin,bend,t),mix(bend,end,t),t);
            V normal=mix(bend-begin,end-bend,t);
            float width=smooth(.0f,.167f,t)*(1-smooth(.824f,1.f,t));
            if(width>.021f)l.add(a.track,pose(pivot,atan2f(normal.x,normal.y))*scale(width*.671f));
        }
    }
    float age=time-chute.bounce;
    float recoil=chute.bounce<0||age>1.271f?0:expf(-5.79f*age)*sinf(age*19.4f);
    float edge=(1-slide)*(-mw::reach);
    M deployed=trans(mw::canvas+Y*edge)*scale(v(1.f,slide,1.f));
    l.add(a.cover,deployed,porous);
    l.back().mark={chute.bounce<0?-2.f:age,chute.contactX,chute.ripple,
                  mw::dip(chute.contactX,chute.ripple,chute.stamped)};
    l.add(a.lip,deployed*trans(v(0,mw::reach,-.132f-.037f*recoil)),porous);
    if(chute.fruit<0&&slide>.69f){
        float f=smooth(.699f,.939f,slide);
        for(int k=-2;k<=2&&f>.01f;k++){
            float z=mw::height(.261f*k,.942f)-mw::canvas.z+.037f;
            M pos=deployed*trans(v(.214f*k,mw::reach-.053f,z));
            l.add(scene->pickups[k==0?BigOrange:Tangerine],pos*rz(-.38f*k)*scale(f*(1.03f-.063f*k)));
        }
    }
}
}


namespace alley {
int Game::goldCount()const{
    if(chute.fruit<0||chute.fruit>int(food.size())-5)return 0;
    int n=0;
    for(int i=0;i<5;i++)n+=food[chute.fruit+i].eaten>=0;
    return n;
}
Badge Game::goldMarker()const{
    if(chute.bounce<0)return {mw::canvas+Z*.107f,"条纹布篷",true};
    if(chute.fruit<0||chute.fruit>int(food.size())-5)return {};
    int pick=-1;float best=1.e6f;
    for(int i=0;i<5;i++){
        const Food& f=food[chute.fruit+i];
        if(f.eaten>=0)continue;
        V d=f.p-p;
        float cost=len(d)*(1.f-.16f*dotp(heading(viewYaw),unit(xy(d))));
        if(cost<best){best=cost;pick=chute.fruit+i;}
    }
    if(pick<0)return {};
    return {food[pick].p+Z*.109f,"布篷金橘",true};
}
}
