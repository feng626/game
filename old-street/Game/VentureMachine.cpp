#include "Play.hpp"
namespace alley::venture {
namespace {
using P=Part;
using S=Substance;
void emptyCase(State& line,Game& g,int parent){
    if(parent<0)return;
    auto& shell=line.props[parent];
    const auto& bayData=line.stops[shell.zone];
    if(shell.has(Shoved))return;
    int total=0;
    for(int i=bayData.first;i<bayData.end;i++){
        auto& item=line.props[i];if(!item.has(Stowed)||item.parent!=parent)continue;
        // Keep the little wind-up car on its axles. The two coins
        // pop sideways, leaving the middle of the seat clear.
        bool spring=shell.part==P::Sofa,car=spring&&item.part==P::Car;
        bool badge=item.part==P::SwiftPin;
        float d=badge||car?0.f:spring?(total?.71f:-.71f):(total%3-1)*.53f;
        V dir=unit(vec(shell.axes,v(d,-1,.28f)));
        item.flags&=~Stowed;
        item.at=shell.at+dir*(shell.support(dir)+item.support(dir)+.03f)+Z*(.094f+.17f*(total/3));
        item.at.z=std::max(item.span.z,item.at.z);
        line.launch(g,i,item.at,dir*(1.04f+.31f*total)+Z*.44f);
        item.spin=line.random.box(4,5,4);
        if(car){
            item.axes=shell.axes*rz(pi);
            V roll=-shell.axes.columns[1].xyz;
            item.at=shell.at+roll*(shell.span.y+item.span.y+.017f);
            item.at.z=item.span.z+.016f;
            item.motion=roll*3.9f;
            item.spin=O;
        }else if(badge){
            item.axes=shell.axes;
            item.spin=vec(shell.axes,v(6.2f,-1.15f,.87f));
            item.motion=shell.motion*.54f+dir*1.38f+Z*1.37f;
        }
        ++total;
    }
    if(total>0){
        shell.flags|=Shoved;shell.action=g.time;
        g.emit(Sound::Drawer,.45f,1.18f,g.earPan(shell.at));
        line.sprinkle(g,parent,shell.at,-Y,5,.83f);
        line.note(shell.part==P::Sofa?"坐垫下的小车跑了，追上去咬车尾！":
                  shell.part==P::Car?"车尾弹开了，接住蓝燕车徽！":total>=5?"柜门弹开了，趁东西还在滚！":"夹层里还有东西",1.54f);
    }
}
void setTip(State& v,int index){
    if(index<0||index>=int(v.props.size())||!v.props[index].available())return;
    auto& area=v.stops[v.props[index].zone];
    if(!area.done())area.goal=index;
}
}
void State::collect(Game& g,int n){
    auto& step=stops[n];if(step.done())return;
    step.solved=g.time;step.goal=step.prize;
    auto& prize=props[step.prize];
    prize.flags&=~Stowed;prize.flags|=Fixed|NoPush;
    prize.at.z=.216f;prize.action=g.time;
    ++finished;score+=120+std::min(15,g.chain)*6;g.charge=1;
    if(area==n){
        g.emit(Sound::Gong,.38f,1.17f,g.earPan(prize.at));
        g.emit(Sound::Ding,.45f,1.41f);
        note("机关开启！到门口咬下星章",2.17f);
        g.bump=std::max(g.bump,.33f);
    }
    sprinkle(g,step.prize,prize.at,Z,21,1.37f);
}
void State::breakOff(Game& g,int index,V at){
    auto& a=props[index];auto& st=stops[a.zone];auto& h=st.hook;
    if(!a.available())return;
    if(a.has(Support)){
        int keep=0;V centre=O;
        for(int i=st.first;i<st.end;i++){
            const auto& other=props[i];
            if(other.has(Support)&&other.slot==a.slot&&other.available()&&i!=index){
                centre+=other.at;++keep;
            }
        }
        if(keep>0)centre/=float(keep);
        for(int i=st.first;i<st.end;i++){
            auto& shaft=props[i];
            if(!shaft.has(Weight)||shaft.slot!=a.slot||!shaft.available())continue;
            if(shaft.action>=0){
                if(!keep&&shaft.has(Joint))launch(g,i,shaft.at,-Z*.13f);
                continue;
            }
            V dir=unit(xy(shaft.at-centre));
            if(!keep||len2(dir)<.001f)dir=unit(xy(a.at-shaft.at)+Y*.03f);
            if(a.zone==Works&&a.slot==2&&keep){
                // The remaining pier is a temporary hinge. The far edge
                // falls first, then the solver takes over at ground contact.
                shaft.flags|=Joint;
                shaft.joint=dir;
                shaft.pivot=v(centre.x,centre.y,shaft.at.z-shaft.span.z);
                shaft.action=g.time;shaft.rate=.89f;
                shaft.spin=unit(crossp(Z,dir))*shaft.rate;
                collect(g,Works);
            }else if(a.zone==Kitchen){
                // A diagonal pair of intact feet acts as a hinge. Torque
                // depends on which corner was taken, not a scripted roll.
                V axis=unit(crossp(Z,dir));shaft.flags|=Joint;
                shaft.joint=dir;
                shaft.pivot=shaft.at-Z*shaft.span.z;
                shaft.action=g.time;shaft.rate=1.84f;
                shaft.spin=axis*shaft.rate;
                if(!st.done()){st.started=g.time;st.stage=1;setTip(*this,h[8]);}
                note("台面歪了！让糖罐去碰铜铃",1.96f);
            }else{
                launch(g,i,at,dir*.78f-Z*.49f);
                if(a.zone==Works&&a.slot==2)collect(g,Works);
            }
            g.emit(Sound::Split,.64f,.77f,g.earPan(at));crashes++;
        }
        // Dragging out a broken post can leave it in play as a loose
        // timber. It must never count as a support again.
        a.flags&=~Support;
    }
    for(int i=st.first;i<st.end;i++){
        auto& child=props[i];
        if(child.available()&&child.parent==index&&child.has(Rests))
            launch(g,i,child.at,a.velocity(child.at)+Z*.087f);
    }
}
void State::event(Game& g,int index,V at,float speed,bool bite){
    if(index<0||index>=int(props.size()))return;
    auto& b=props[index];auto& st=stops[b.zone];auto& h=st.hook;
    auto now=g.time;bool doneBiting=bite&&b.hp<=0;
    auto start=[&]{if(st.started<0)st.started=now;};
    auto wet=[&](V where){
        if(st.water>=0)return;
        st.water=now;st.source=where;
        g.emit(Sound::Sluice,.58f,1.08f,g.earPan(where));
        g.emit(Sound::Splash,.41f,.81f);
    };
    if(b.has(Secret)&&b.has(Switch)&&(doneBiting||speed>1.37f))emptyCase(*this,g,index);
    if(b.part==P::Lamp&&b.has(Joint)&&b.action<0&&speed>1.f)
        load(g,index,at,Y*b.weight*.78f,true);
    if(b.has(Hot)&&doneBiting){
        st.light=0;st.trip=now;sprinkle(g,index,at,unit(g.p-at)+Z,21,1.62f);
        g.emit(Sound::Punch,.52f,1.31f,g.earPan(at));
        note("灯灭了，沿着地上的夜光条走",2.17f);
    }
    if(b.part==P::Balloon&&bite&&!b.has(Shoved)){
        b.flags|=Shoved;
        launch(g,index,at,Z*1.7f+Y*.82f);
        g.emit(Sound::Squeak,.43f,1.48f,g.earPan(at));
    }
    if(b.part==P::Tap&&bite)wet(b.at);
    if(b.part==P::Car&&(doneBiting||(!bite&&speed>1.31f)||
       (bite&&(b.inverse(at).y<-.11f*b.span.y||b.hp==1))))emptyCase(*this,g,index);
    if(b.part==P::Sofa&&(bite||speed>1.48f))emptyCase(*this,g,index);
    if(!bite&&type(b.part).surface==S::Glass&&speed>2.3f&&b.available()){
        // A clear crack precedes loose shards. It never scores unless the
        // jaw actually took the bottle. The base remains available to bite.
        if(!b.has(Nibbled)){
            b.flags|=Nibbled;b.hp=1;b.hit=now;
            sprinkle(g,index,at,Z,7,.76f);g.emit(Sound::China,.34f,1.44f,g.earPan(at));
        }else if(now-b.hit>.18f&&b.norm>.68f){
            sprinkle(g,index,at,Z,14,1.12f);
            b.span.z*=.47f;b.radius=len(b.span);b.norm*=.63f;b.weight*=.62f;
            g.emit(Sound::Shear,.41f,1.24f,g.earPan(at));
        }
    }
    switch(b.zone){
        case Kitchen:{
            if(index==h[4]&&doneBiting){
                start();collect(g,Kitchen);emptyCase(*this,g,h[6]);
            }
            if(index==h[5]&&(doneBiting||(st.stage>0&&speed>.92f))){
                start();st.stage=std::max(2,st.stage);
                auto& bell=props[h[8]];
                if(bell.available())setTip(*this,h[8]);
                else {collect(g,Kitchen);emptyCase(*this,g,h[6]);}
            }
            if(index==h[8]&&(bite||speed>.38f)&&!st.done()&&st.trip<0){
                start();st.stage=3;st.trip=now;
                g.emit(Sound::LightBell,.65f,1.04f,g.earPan(at));
                for(int i=index+1;i<st.end;i++)if(props[i].part==P::Brick&&props[i].has(Joint)){
                    load(g,i,props[i].at,Y*3.f,true);break;
                }
            }
            if(b.part==P::Brick&&(speed>.26f||bite)&&b.initial.y>=venture::start(Kitchen)+6.45f){
                emptyCase(*this,g,h[6]);collect(g,Kitchen);
            }
            if(index==h[6]||index==h[7]){
                if(doneBiting||speed>1.88f)emptyCase(*this,g,index);
                if(index==h[6]&&doneBiting)collect(g,Kitchen);
            }
            break;
        }
        case Grocer:{
            if(b.part==P::Shelf){
                start();
                if(b.action<0&&(bite||speed>.74f))load(g,index,at,Y*b.weight*.96f,true);
                int slot=0;while(slot<3&&h[slot]!=index)++slot;
                if(slot<3){setTip(*this,h[slot+1]);}
                else if(doneBiting)collect(g,Grocer);
            }
            if(b.part==P::Crate&&(doneBiting||speed>1.43f))emptyCase(*this,g,index);
            break;
        }
        case Toys:{
            if((index==h[0]&&doneBiting)||(index==h[1]&&bite)||((index==h[2]||index==h[3])&&(bite||speed>1.f))){
                start();
                auto& balloon=props[h[1]];
                if(balloon.available()&&!balloon.has(Shoved)){
                    balloon.flags|=Shoved;
                    launch(g,h[1],balloon.at,Y*.74f+Z*1.37f);
                    g.emit(Sound::Squeak,.46f,1.52f,g.earPan(at));
                }
                setTip(*this,h[4]);st.stage=1;
            }
            if((b.part==P::Brick||(b.part==P::Die&&b.has(Breakaway)))&&b.has(Breakaway)&&
               (doneBiting||speed>.69f)&&!st.done()){
                int hit=0;
                for(int j=st.first;j<st.end;j++){
                    auto& part=props[j];
                    if(!part.has(Breakaway)||!part.available()||part.part==P::Wire)continue;
                    if(part.free()||len2(part.at-at)>1.12f)continue;
                    launch(g,j,part.at,unit(part.at-at+Z*.14f)*.93f+Y*1.63f);++hit;
                }
                if(hit){g.emit(Sound::Crate,.51f,1.34f);crashes++;}
                collect(g,Toys);
            }
            if(index==h[5]&&doneBiting)emptyCase(*this,g,index);
            break;
        }
        case School:{
            if(index==h[1]&&(speed>.25f||bite)){
                st.trip=now;g.emit(Sound::LightBell,.73f,1.21f);collect(g,School);
            }
            if(b.part==P::RubberBall&&(doneBiting||speed>1.f)){
                start();setTip(*this,h[1]);
            }
            if(b.part==P::Desk&&(doneBiting||speed>1.41f))emptyCase(*this,g,index);
            if(index==h[2]&&bite)collect(g,School);
            break;
        }
        case Foundry:{
            if(b.part==P::Belt||b.part==P::Drum||b.part==P::Gear){
                start();setTip(*this,h[4]);
            }
            if(index==h[4]&&(speed>.33f||bite)){
                load(g,index,at,Y*b.weight*.87f,true);collect(g,Foundry);
            }
            if(index==h[8]&&doneBiting)emptyCase(*this,g,index);
            break;
        }
        case Works:{
            if(!st.stage&&(index==h[2]||index==h[0]||index==h[3])&&doneBiting){
                start();st.stage=1;
                launch(g,h[1],props[h[1]].at,-Z*1.32f);
                if(index!=h[3])launch(g,h[3],props[h[3]].at,-Z*.22f);
                setTip(*this,props[h[1]].available()?h[4]:h[5]);
                g.emit(Sound::Split,.64f,.71f);
            }
            if(index==h[1]&&doneBiting&&!st.done()){
                // Swallowing the suspended stone leaves the deck intact.
                setTip(*this,h[5]);note("配重吃掉了，试试咬一边的桥墩",1.84f);
            }
            if(index==h[4]&&(doneBiting||(!bite&&speed>.81f&&b.collisions>0&&b.cool==now&&!st.done()))){
                auto& slab=props[h[4]];
                if(slab.has(Fixed)&&!doneBiting){
                    // Only collisions with the actual falling stone reach
                    // this branch. Transfer the impact off-centre so the
                    // two piers roll away from the loaded point.
                    float fall=clamp(speed*.47f,.84f,2.79f);
                    for(int k:{5,6}){
                        auto& pier=props[h[k]];
                        if(!pier.available()||!pier.has(Support))continue;
                        pier.flags&=~Support;
                        V away=unit(xy(pier.at-at));
                        launch(g,h[k],pier.at+Z*(.61f*pier.span.z),away*(fall*1.27f)+Z*.27f);
                    }
                    V lateral=xy(props[h[1]].motion)*.34f;
                    launch(g,h[4],at,lateral-Z*fall);
                    sprinkle(g,h[4],at,Z,18,1.42f);
                    g.emit(Sound::Collapse,.73f,.87f);crashes++;
                }
                collect(g,Works);
            }
            break;
        }
        case Trains:{
            if((b.part==P::Wagon||b.part==P::Wire||b.part==P::Engine)&&(bite||speed>.86f)){
                start();setTip(*this,h[5]);st.stage=1;
                // The coupler ahead of the struck car remains with the
                // locomotive. The cars behind it keep their own inertia.
                float side=second?-1.f:1.f;
                for(int i=0;i<=4;i++){
                    auto& car=props[h[i]];
                    if(!car.available()||!car.has(Fixed))continue;
                    float route=side*(car.at.x-at.x);
                    launch(g,h[i],car.at,X*side*(route>-.1f?2.18f:-1.06f)+Y*random.rnd(-.32f,.32f));
                }
                g.emit(Sound::Axle,.57f,1.12f,g.earPan(at));
            }
            if(index==h[5]&&(speed>.29f||bite))collect(g,Trains);
            if(b.part==P::Rail&&doneBiting)collect(g,Trains);
            break;
        }
        case Farm:{
            if((index==h[1]||index==h[0])&&bite){
                start();wet(props[h[0]].at+Y*.56f);setTip(*this,h[3]);
            }
            if(index==h[3]&&(speed>.27f||bite)){
                load(g,index,at,Y*b.weight*.83f,true);collect(g,Farm);
            }
            if(b.part==P::Hay&&doneBiting)emptyCase(*this,g,index);
            break;
        }
        case Drain:{
            if((index==h[0]||index==h[1])&&bite){
                start();wet(props[h[1]].at+Y*.56f);setTip(*this,h[2]);
            }
            if(index==h[2]&&(speed>.76f||bite)){
                if(b.has(Fixed))launch(g,index,at,Y*1.12f+Z*2.71f);
                collect(g,Drain);
            }
            break;
        }
        case Reef:{
            if(index==h[0]&&(bite||speed>.56f)){
                start();load(g,index,at,Y*5.f,true);setTip(*this,h[1]);
            }
            if(index==h[1]&&(speed>.39f||bite)){
                emptyCase(*this,g,index);collect(g,Reef);
            }
            if(b.part==P::Shell&&bite)emptyCase(*this,g,index);
            break;
        }
    }
}
void State::machines(Game& g,int n,float dt){
    auto& station=stops[n];const auto& h=station.hook;
    auto& seal=props[station.prize];
    float age=g.time-station.started;
    bool started=station.started>=0;
    if(station.done()&&seal.available()){
        seal.at.z=.164f+.063f*sinf((g.time-station.solved)*3.93f);
        seal.axes=pose(O,.37f*sinf(g.time*2.11f));
    }
    // A seal lifts its own door. The side windows stay open while the
    // mechanism is being solved; never close a gate behind the camera.
    if(station.stamped>=0||route.rule==Rule::Open||n<route.start)
        station.shutter=approach(station.shutter,1.f,5.94f,dt);
    if(n==Kitchen&&station.trip>=0&&!station.done()){
        int last=-1;
        for(int j=h[8]+1;j<station.end;j++)if(props[j].part==P::Brick)last=j;
        if(last>=0&&(props[last].angle>1.09f||!props[last].available())){
            emptyCase(*this,g,h[6]);collect(g,n);
        }
    }
    if(n==Grocer&&started&&!station.done()){
        int down=0;
        for(int k=0;k<4;k++){
            const auto& rack=props[h[k]];
            if(rack.angle>.77f||!rack.available())++down;
        }
        if(down>=3)collect(g,n);
    }
    if(n==Toys&&started){
        for(int j:{2,3}){
            auto& t=props[h[j]];
            if(!t.available()||!t.has(Fixed))continue;
            float before=t.at.y;
            float limit=j==2?start(n)+9.14f:start(n)+8.26f;
            t.at.y=std::min(limit,t.initial.y+age*2.41f);
            t.motion.y=(t.at.y-before)/dt;
            if(t.at.y>=limit){launch(g,h[j],t.at,O);continue;}
            // The first block actually touched is identified by the contact
            // manifold below. A clear track lets the engine run through.
        }
        auto& bubble=props[h[1]];
        if(bubble.available()&&bubble.action>=0&&g.time-bubble.action>1.81f){
            bubble.flags|=Gone;bubble.gone=g.time;
            sprinkle(g,h[1],bubble.at,-Y,10);
            g.emit(Sound::Pop,.38f,1.19f,g.earPan(bubble.at));
        }
    }
    if(n==Foundry){
        if(!started&&(g.p.y>start(n)+4.45f&&area==n)){
            station.started=g.time;setTip(*this,h[4]);
            g.emit(Sound::Ratchet,.27f,.78f);
        }
        if(station.light>.5f){
            for(int k:{6,7}){
                auto& gear=props[h[k]];
                if(gear.has(Rotates)&&gear.available())gear.axes=pose(O,1.57f)*ry(g.time*(k==6?1.67f:-2.35f));
            }
            auto& hook=props[h[9]];
            if(hook.available()&&hook.part==P::Hook&&hook.has(Rotates)){
                hook.at.z=hook.initial.z+.32f*sinf(g.time*1.63f);
                hook.at.x=hook.initial.x+.46f*cosf(g.time*1.63f);
            }
        }
    }
    // A load swung off the bridge can miss. Only a real impact from the
    // weight (or cutting through its piers directly) releases the deck.
    if(n==Trains&&started){
        for(int i=station.first;i<station.end;i++){
            auto& cable=props[i];if(cable.part!=P::Wire||!cable.has(Fixed)||!cable.available())continue;
            launch(g,i,cable.at,v(i%2?.66f:-.66f,-.58f,.97f));
        }
    }
    if(station.water<0)return;
    float t=g.time-station.water;
    station.amount=smooth(.03f,.41f,t)*(1.f-.64f*smooth(3.76f,6.49f,t));
    float radius=.62f+std::min(.53f,t*.18f);
    V source=station.source;
    for(int i=station.first;i<station.end;i++){
        auto& piece=props[i];
        if(!piece.available()||piece.has(NoPush)||(g.tow.active()&&g.tow.id==i))continue;
        V delta=piece.at-source;
        if(delta.y<-.02f||delta.y>6.f||fabsf(delta.x)>radius+piece.span.x||delta.z>1.21f)continue;
        float push=station.amount*(1.f-smooth(radius*.5f,radius+piece.span.x,fabsf(delta.x)));
        if(n==Drain&&i==h[2]&&t>.41f&&!station.done()){
            launch(g,i,piece.at,Y*1.54f+Z*3.44f);collect(g,n);
            g.emit(Sound::Metal,.51f,1.02f);
        }
        if(piece.free()&&push>.051f){
            piece.rest=0;
            piece.motion=simd_clamp(piece.motion+v(delta.x*.37f,8.31f,1.67f)*dt*push,-v(2,3,4),v(2,3.72f,4));
        }
    }
    if(n==area){
        V dist=g.p-source;
        if(fabsf(dist.x)<radius&&dist.y>=0&&dist.y<3.78f&&g.p.z<.244f){
            g.velocity.y+=dt*5.1f*station.amount;
            if(!g.grounded)g.jumpSpeed+=dt*4.82f*station.amount;
        }
    }
}
}
