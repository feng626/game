#include "Play.hpp"
#include "BitePath.hpp"
#include <bit>

namespace alley {
namespace dial {
M State::frame(int i)const{
    const auto& a=part[i];
    if(open(i))return trans(a.p)*a.axes;
    if(i==hub)return root()*ry(ring);
    auto spindle=radial(angle(i))*.044f+Y*.019f;
    return root()*trans(spindle)*ry(angle(i))*rx(a.bend)*ry(-angle(i))*trans(origin(i)-spindle);
}
}
namespace {
V limited(V q,float top){
    return len2(q)>top*top?unit(q)*top:q;
}
void rotate(dial::Petal& a,float dt){
    float speed=len(a.w);
    if(speed<.001f)return;
    V axis=a.w/speed;float turn=speed*dt;
    V x=unit(rot(a.axes.columns[0].xyz,axis,turn));
    V y=rot(a.axes.columns[1].xyz,axis,turn);
    V z=unit(crossp(x,y));
    a.axes=basis(x,crossp(z,x),z);
}
V tipOn(const dial::Art& art,const dial::State& state,int i,V point){
    M frame=state.frame(i);
    V local=vec(simd_transpose(frame),point-pt(frame));
    if(i==dial::hub){
        V ray=local-Y*local.y;
        return pt(frame,limited(ray,.032f)+Y*clamp(local.y,-.042f,.018f));
    }
    // Test the actual rim, including each nick. Vertical probes at the
    // narrow end matter when just the tip projects from under another slab.
    const auto& shape=art.hull[i];
    V closest=O;float best=1.e4f;
    auto project=[&](V a,V b){
        V delta=b-a;
        V q=a+delta*clamp(dotp(delta,local-a)/std::max(.0000001f,len2(delta)));
        if(len2(local-q)<best){best=len2(local-q);closest=q;}
    };
    auto sample=[&](int j){
        V q=shape[j];
        if(state.struck(i)&&j%5==1)q-=dial::radial(dial::angle(i))*.032f;
        return q;
    };
    for(int n:{0,5}){
        project(sample(n),sample(n+1));project(sample(n+1),sample(n+2));
        project(sample(n+2),sample(n+4));project(sample(n+4),sample(n+3));
        project(sample(n+3),sample(n));project(sample(n+1),mix(sample(n+3),sample(n+4),.5f));
    }
    for(int k=0;k<5;k++)project(sample(k),sample(k+5));
    return pt(frame,closest);
}
void collide(Game& g,int i,V n,float dist,V arm){
    auto& a=g.dial.part[i];
    a.p+=dist*n;
    V velocity=a.v+crossp(a.w,arm);
    float h=dotp(velocity,n);
    if(h>=0)return;
    float inverse=i==dial::hub?1310.f:522.f;
    V tangent=velocity-h*n;
    float restitution=h<-.28f?(i==dial::hub?.42f:.26f):.01f;
    V impulse=(-h*(1.f+restitution)*n-limited(tangent*.63f,-.62f*h))/
              (1.f+len2(crossp(arm,n))*inverse);
    a.v+=impulse;a.w+=crossp(arm,impulse)*inverse;
    if(h<-.61f&&g.time-a.rattle>.103f){
        a.rattle=g.time;
        float strength=clamp(-h*.194f,.107f,.37f);
        g.emit(i==dial::hub?Sound::LightBell:Sound::Wood,strength,1.29f-.052f*i,g.earPan(a.p));
        if(h< -1.37f&&i!=dial::hub)g.spray(a.p+arm,n,Dust,3,.32f);
    }
}
}
int Game::dialTarget(V lip,V& tip,bool grip,bool pound)const{
    if(!receiver()||isBus()||big()||onGallery()||p.z>.46f||len2(p-dial::center())>4.f)return -1;
    V front=heading(yaw);
    int winner=-1;
    float best=1.e5f;
    int peeled=std::popcount(unsigned(dial.free&127));
    for(int i=0;i<dial::count;i++){
        if(dial.missing(i))continue;
        if(i==dial::hub&&peeled<2)continue;
        if(!dial.open(i)&&!pound&&p.x<.016f&&front.x<.62f)continue;
        if(!dial.open(i)&&!pound&&p.x<-.043f&&!grip)continue;
        V q=tipOn(scene->sun,dial,i,lip);
        V lateral=xy(q-p);
        if(!pound){
            float along=dotp(lateral,front);
            if(along<.013f||along>size*.824f+.035f)continue;
            if(fabsf(dotp(lateral,across(yaw)))>size*.256f+.034f)continue;
        }
        float score=len2(lip-q);
        float reach=grip?.133f:pound?.247f:.121f;
        if(score>reach*reach)continue;
        if(i==dial::hub)score*=peeled>2?.16f:.43f;
        else if(dial.struck(i)&&!dial.open(i))score*=.53f;
        if(score>=best||!bitepath::open(*this,q))continue;
        winner=i;best=score;tip=q;
    }
    return winner;
}
void Game::wakeDial(int i,V at,V impulse){
    if(i<0||i>=dial::count||dial.missing(i)||dial.open(i))return;
    auto& a=dial.part[i];
    M world=dial.frame(i);
    a.p=pt(world);world.columns[3]=w4(O,1);a.axes=world;a.born=time;a.loose=true;
    V tangent=vec(dial::root()*ry(dial::angle(i)),X);
    V omega=tangent*a.bendSpeed;
    a.v=limited(impulse+crossp(omega,a.p-dial.hinge(i)),2.36f);
    a.w=limited(omega+crossp(at-a.p,impulse)*(i==dial::hub?455.f:244.f),28.f);
    dial.free|=1<<i;
    dial.spin+=i%2?2.57f:-2.07f;
    emit(i==dial::hub?Sound::Ding:Sound::Split,.35f,1.33f-.056f*i,earPan(at));
    // Adjacent platelets lose lateral support once both shoulders go.
    // Stress travels around the ring in tickDial, never recursive destruction.
}
bool Game::biteDial(bool pound,int force){
    V lip=mouth(),at=O;
    int i=force<0?dialTarget(lip,at,false,pound):force;
    if(i<0||i>=dial::count||dial.missing(i)||isBus()||!receiver())return false;
    if(force>=0){
        at=tipOn(scene->sun,dial,i,lip);
        if(len2(at-lip)>.063f||!bitepath::open(*this,at))return false;
    }
    auto& a=dial.part[i];
    bool spindle=i==dial::hub;
    bool held=dial.open(i);
    V normal=unit(at-p+Z*.023f);
    V direction=heading(yaw);
    lastBite=at;biting=0;bites++;impact=spindle?.43f:held?.26f:.55f;
    if(firstBite<0)firstBite=time;
    if(len2(xy(at-p))>.001f){lockAngle=atan2f(at.x-p.x,at.y-p.y);safeTurn=.091f;}
    dial.spin+=clamp(dotp(across(yaw),at-p)*65.f,-4.8f,4.8f);
    feeling.contact(at,time,body,spindle?BiteFeel::Grain::Tin:BiteFeel::Grain::Fibre,held?.46f:.89f,
                    dotp(across(yaw),at-p)/size,!held&&!spindle,held||spindle);
    if(held||spindle){
        if(!held)wakeDial(i,at,O);
        a.swallow=time;dial.gone|=1<<i;
        if(spindle){
            dial.found=time;dial.rang=-10;
            pickup="黄铜小鸟哨";swallowed++;points+=2;growth=1;countBite();
            emit(Sound::LightBell,.49f,1.37f,earPan(at));
            prepareCrunch({Sound::Whistle,.38f,1.61f,earPan(at)});
            notify("鸟哨藏在转盘里！铅笔盒按 B 叫来附近的小物",3.3f);
            spray(at,Z,Glint,16,.76f);
        }else{
            prepareCrunch({Sound::SnapDry,.36f,1.19f,earPan(at)});
            flywheel.tension=time-.179f;
        }
    }else{
        bool nicked=dial.struck(i);
        if(!nicked){
            dial.cuts|=1<<i;a.nicked=time;a.bendSpeed+=5.7f;
            if(std::popcount(unsigned(dial.cuts))==1){
                notify("木瓣松了，按 K 咬住再向后拉",2.48f);
            }
        }
        if(nicked||pound){
            wakeDial(i,at,direction*.54f+normal*.39f+Z*.426f+across(yaw)*((i&1)?.29f:-.29f));
        }else emit(Sound::Wood,.55f,1.16f,earPan(at));
        int left=(i+dial::petals-1)%dial::petals,right=(i+1)%dial::petals;
        dial.part[left].bendSpeed+=1.29f;dial.part[right].bendSpeed+=.96f;
        breakSurface(at,Break::Timber,.171f);
        spray(at,-normal+Z*.21f,Chip,8,.78f);
        prepareCrunch({Sound::SnapDry,.49f,nicked?.89f:1.32f,earPan(at)});
        velocity-=direction*std::max(.0f,dotp(velocity,direction))*.52f;
    }
    return true;
}
void Game::tugDial(float dt){
    int i=tow.id;
    if(!receiver()||i<0||i>=dial::count||dial.missing(i)){dropJaw(false);return;}
    auto& a=dial.part[i];
    tow.grab=pt(dial.frame(i),tow.offset);
    V delta=mouth()-tow.grab;
    if(!dial.open(i)){
        V normal=-heading(.617f);
        float pull=dotp(normal,delta);
        float effort=std::max(.0f,pull)*.75f+len(delta)*.25f;
        if(i!=dial::hub){
            a.bendSpeed+=clamp(920.f*pull,-70.f,136.f)*dt;
            if(!dial.struck(i)&&time-tow.began>.061f&&effort>.044f){
                dial.cuts|=1<<i;a.nicked=time;
                emit(Sound::Wood,.49f,1.14f,earPan(tow.grab));
                breakSurface(tow.grab,Break::Timber,.142f);
            }
        }
        if(time-tow.began>.091f&&(effort>(i==dial::hub?.042f:.083f)||a.bend>.41f)){
            wakeDial(i,tow.grab,tow.velocity*.43f+unit(delta)*.46f);
            tow.load=i==dial::hub?.24f:.36f;
            impact=std::max(impact,.31f);
            velocity+=normal*.072f;
        }
        return;
    }
    V arm=tow.grab-a.p;
    V rel=tow.velocity-(a.v+crossp(a.w,arm));
    V impulse=limited(delta*861.f+rel*34.f+Z*9.8f,132.f)*dt;
    a.w=limited(a.w+crossp(arm,impulse)*243.f,29.f);
    a.v=limited(a.v+impulse,3.67f);a.rest=0;
}
void Game::tickDial(float dt){
    if(!receiver()||!dial.used())return;
    if(len2(p-dial::center())>19.f&&!(tow.active()&&tow.kind==Tow::Dial))return;
    auto& sun=scene->sun;
    dial.spin+=( -44.f*dial.ring-6.3f*dial.spin)*dt;
    dial.ring+=dial.spin*dt;
    bool held=tow.kind==Tow::Dial;
    for(int i=0;i<dial::count;i++){
        if(dial.missing(i))continue;
        auto& a=dial.part[i];
        if(!dial.open(i)){
            if(i==dial::hub){
                if(std::popcount(unsigned(dial.free&127))>=4)
                    wakeDial(i,dial::center()-Y*.02f,-heading(.617f)*.63f+Z*.34f);
                continue;
            }
            int left=(i+dial::petals-1)%dial::petals,right=(i+1)%dial::petals;
            bool weak=dial.struck(i);
            bool lonely=dial.open(left)&&dial.open(right);
            float gravity=(lonely?11.7f:weak?4.4f:0.f);
            float spring=lonely?18.f:weak?115.f:713.f;
            a.bendSpeed+=(gravity-spring*a.bend-(weak?6.f:9.6f)*a.bendSpeed)*dt;
            a.bendSpeed=clamp(a.bendSpeed,-9.f,11.f);
            a.bend=clamp(a.bend+a.bendSpeed*dt,-.082f,.73f);
            if((lonely&&a.bend>.31f)||dial.missing(dial::hub)){
                // The gap propagates with gravity. Keep the clamped petal
                // seated until the spring itself supplies enough torque.
                if(held&&tow.id==i&&a.bend<.36f)continue;
                wakeDial(i,pt(dial.frame(i)),vec(dial::root(),dial::radial(dial::angle(i))*.27f-Y*.21f));
            }
            continue;
        }
        bool gripped=held&&tow.id==i;
        if(a.rest>.29f&&!gripped){
            if(len2(xy(a.p-p))>radius()*radius()*2.9f||len2(velocity)<.16f||fabsf(a.p.z-p.z)>.13f)continue;
            a.rest=0;a.v+=velocity*.53f+Z*.217f;
        }
        V old=a.p;
        a.v.z-=9.81f*dt;
        a.v*=expf(-.29f*dt);
        a.w*=expf(-1.34f*dt);
        a.p+=a.v*dt;
        rotate(a,dt);
        float low=1e3;
        V bottom=O;
        for(V q:sun.hull[i]){
            V r=vec(a.axes,q);
            if(r.z<low){low=r.z;bottom=r;}
        }
        float floorHeight=floor(a.p);
        if(a.p.z+low<floorHeight){
            collide(*this,i,Z,floorHeight-a.p.z-low,bottom);
            float drag=gripped?2.f:9.6f;
            a.v.xy*=expf(-drag*dt);a.w*=expf(-dt*drag);
            if(!gripped&&len2(a.v)+.001f*len2(a.w)<.017f)a.rest+=dt;
            else a.rest=0;
            if(a.rest>.29f){a.w=a.v=O;}
        }
        constexpr float inset=.033f;
        // The opposite wall remains solid until the fabric tears. Once
        // through the opening an ejected part can knock the loose floor toys.
        if(a.p.z<.59f&&a.p.y>radio::back&&a.p.y<radio::y+.033f){
            for(int sign:{-1,1})if(radioBox.pulled[sign>0]<0){
                float distance=(a.p.x-radio::x)*sign;
                if(distance>.403f-inset&&distance<.54f)
                    collide(*this,i,-X*float(sign),distance-.403f+inset,X*(sign*inset));
            }
        }
        if(fabsf(a.p.y-radio::y)<inset&&!grilleOpen(a.p.x,a.p.z-inset,inset,2*inset)){
            float s=old.y<radio::y?-1.f:1.f;
            collide(*this,i,Y*s,inset-s*(a.p.y-radio::y),-Y*(inset*s));
        }
        for(int j=0;j<i;j++)if(dial.open(j)&&!dial.missing(j)){
            auto& b=dial.part[j];V d=a.p-b.p;
            float reach=i==dial::hub?.060f:.066f;
            if(len2(d)>reach*reach||len2(d)<1.e-10f)continue;
            V n=unit(d);
            float impulse=-.664f*dotp(a.v-b.v,n);
            float penetration=.48f*(reach-len(d));
            a.p+=n*penetration;b.p-=n*penetration;
            if(impulse>.025f){
                a.v+=n*impulse;b.v-=n*impulse;
                a.w+=crossp(n,b.v)*3.61f;b.w-=crossp(n,a.v)*3.61f;b.rest=0;
            }
        }
        if(!gripped&&len2(a.v)>.107f&&a.p.z<.116f){
            for(auto& f:food){
                if(f.eaten>=0||f.kind>Key||f.p.y>=0||throughSpeaker(f.p))continue;
                float span=.038f+std::min(.039f,foodR[f.kind]*f.size);
                V d=f.p+Z*(span-.038f)-a.p;
                if(len2(d)>span*span)continue;
                V axis=unit(d);
                float delta=dotp(a.v-f.velocity,axis);
                if(delta<=.084f)continue;
                f.velocity+=axis*(delta*.82f)+Z*.032f;f.thrown=f.rolling=true;
                a.v-=axis*(delta*.47f);
            }
        }
        a.v=limited(a.v,4.8f);a.w=limited(a.w,32.f);
        if(len2(a.p-dial::center())>3.61f&&!gripped&&i!=dial::hub)dial.gone|=1<<i;
        if(i==dial::hub&&!gripped&&len2(a.p-dial::center())>1.69f){
            a.p=dial::center()+v(-.056f,-.094f,.019f);a.v=a.w=O;a.rest=0;
        }
    }
}
void Game::blowWhistle(){
    if(dial.found<0||body!=Body::Case||isBus()||time-dial.rang<1.85f)return;
    dial.rang=time;hornLock=.49f;
    emit(Sound::Whistle,.43f,1.28f);
    V lip=mouth();
    dial.call=lip;
    int n=0;
    for(auto& f:food){
        if(f.kind>Key||f.eaten>=0||f.p.y>=0||!bitepath::open(*this,f.p))continue;
        V d=xy(lip-f.p);
        if(len2(d)>1.29f||len2(d)<.004f)continue;
        f.thrown=f.rolling=true;
        f.velocity=unit(d)*clamp(len(d)*2.67f,.52f,2.52f)+Z*(f.kind==Marble?.51f:.88f);
        if(++n==12)break;
    }
    if(n>0){flywheel.tension=time-.18f;emit(Sound::LightBell,.25f,1.32f);}
}
void Game::drawDial(Shot& out)const{
    if(!receiver()||isBus()||onGallery()||len2(p-dial::center())>20.25f)return;
    const auto& art=scene->sun;
    auto& l=out.moving;
    l.add(art.stand,dial::root());
    for(int i=0;i<dial::count;i++){
        const auto& a=dial.part[i];
        bool core=i==dial::hub;
        M item=dial.frame(i);
        float cutting=time-a.nicked;
        if(!core&&a.nicked>=0&&cutting>=0&&cutting<.237f){
            float t=cutting/.237f;
            V center=pt(dial::root(),dial::origin(i));
            V into=mix(center,mouth(),smooth(.0f,.93f,t))+Z*sinf(pi*t)*.039f;
            l.add(art.chip[i],trans(into)*pose(O,.617f)*ry(t*2.31f)*scale(1.f-smooth(.55f,.99f,t)*.996f));
        }
        if(dial.missing(i)){
            if(a.swallow<0||time-a.swallow>.186f)continue;
            float u=clamp((time-a.swallow)/.186f);
            V h=mix(pt(item),mouth(),smooth(.0f,.86f,u))+Z*.037f*sinf(pi*u);
            item.columns[3]=w4(h,1);
            item=item*ry(u*2.49f)*scale(1-.992f*smooth(.37f,.96f,u));
        }
        float gleam=core&&std::popcount(unsigned(dial.free&127))>1?.22f+.15f*sinf(time*9.33f):0.f;
        l.add(core?art.whistle:dial.struck(i)?art.lace[i]:art.solid[i],
              item,V4{1+gleam,1+.73f*gleam,1+.27f*gleam,1});
        if(dial.open(i)&&!dial.missing(i)&&pt(item).z<.19f){
            V q=pt(item);q.z=floor(q);
            out.contact(q,.061f);
        }
    }
    out.contact(xy(dial::center()),.147f);
    float wave=time-dial.rang;
    if(wave>=0&&wave<.58f){
        for(int i=0;i<16;i++){
            V q=dial.call+heading(i*tau/16.f)*(.09f+wave*1.76f)+Z*.027f*sinf(wave*7);
            if(!throughSpeaker(q))l.add(scene->fx[Glint],trans(q)*scale(.009f*(1.f-wave/.59f)));
        }
    }
}
}
