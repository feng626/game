#include "Play.hpp"
namespace alley {
namespace {
float angleOfLid(const Game& g){
    float a=g.radioBox.lift;
    if(a<0)return 0;
    float age=g.time-a;
    return -1.567f*smooth(0,.548f,age)+.133f*sinf(std::max(.0f,age-.488f)*18.8f)*expf(-std::max(.0f,age-.488f)*5.1f);
}
bool raised(const Game& g){return g.radioBox.lift>=0&&g.time-g.radioBox.lift>.221f;}
bool overlaps(float a,float b,float c,float d){return a<d&&b>c;}
}
bool Game::grilleOpen(float x,float z,float width,float height)const{
    if(!receiver()||raised(*this)||z>radio::top)return true;
    float a=x-radio::x;
    if(fabsf(a)>radio::half+width)return true;
    if(radioBox.unlatched<0&&radioBox.hit<0)return false;
    for(int i=0;i<radio::patches;i++){
        if(radioBox.lost(i))continue;
        const auto& b=scene->grille[i].bounds;
        if(overlaps(b.l.x,b.h.x,a-width,a+width)&&overlaps(b.l.z,b.h.z,z,z+height))return false;
    }
    return true;
}
bool Game::throughSpeaker(V q)const{
    if(!receiver()||raised(*this)||big()||fabsf(p.y-radio::y)>1.44f)return false;
    if((p.y<radio::y)==(q.y<radio::y))return false;
    float t=(radio::y-p.y)/(q.y-p.y);
    float x=mix(p.x,q.x,t),z=mix(p.z+.069f,q.z+.032f,t);
    return !grilleOpen(x,z,.012f,.041f);
}
void Game::clampToRadio(){
    using namespace radio;
    if(big()||p.z>.621f||p.y>y+size*.72f||p.y<back-size*.72f)return;
    const float r=radius();
    auto deflect=[&](V center){
        V diff=xy(p-center);float d=len(diff);
        if(d>=r)return;
        V n=d<.0001f?-heading(yaw):diff/d;
        p+=n*(r-d+.0002f);velocity-=n*std::min(.0f,dotp(velocity,n));
    };
    for(int k:{-1,1}){
        if(radioBox.pulled[k>0]>=0)continue;
        float low=k<0?x-.554f:x+.411f,high=k<0?x-.411f:x+.554f;
        deflect(v(clamp(p.x,low,high),clamp(p.y,back,y+.027f)));
    }
    if(raised(*this)||fabsf(p.y-y)>=r+.004f||fabsf(p.x-x)>half+r)return;
    if(grilleOpen(p.x,p.z,.82f*r,.352f*size))return;
    int side=p.y<=y?-1:1;
    p.y=y+side*(r+.005f);
    velocity.y=side*std::max(.0f,velocity.y*side);
}
Badge Game::shellTarget()const{
    if(!receiver()||!atShop()||!raised(*this)||big()||onGallery()||dropping()||toyHunt||inYard()||
       radioBox.escaped<0||time-radioBox.escaped<.724f||points<4)return {};
    int side=p.x>=radio::x?1:-1;
    if(radioBox.pulled[side>0]>=0)side=-side;
    if(radioBox.pulled[side>0]>=0)return {v(radio::x,radio::y-.041f,.273f),"吞掉收音机",true};
    float y=clamp(p.y,radio::back+.089f,radio::y-.039f);
    return {v(radio::x+.442f*side,y,.19f),"拆下黄铜旋钮",true};
}
bool Game::biteCabinet(bool pound,float reach){
    auto target=shellTarget();
    if(!target.valid||p.z>.54f)return false;
    V delta=xy(target.point-p);
    bool sides=radioBox.pulled[0]<0||radioBox.pulled[1]<0;
    if(!sides){
        target.point.x=clamp(p.x,radio::x-.422f,radio::x+.422f);
        target.point.y=clamp(p.y,radio::back+.045f,radio::y);
        delta=xy(target.point-p);
    }
    if(len(delta)>reach+.068f||(!pound&&len2(delta)>.014f&&dotp(heading(yaw),unit(delta))<.029f))return false;
    int side=target.point.x>radio::x;
    biting=0;bites++;impact=.427f;
    if(len2(delta)>.003f){lockAngle=atan2f(delta.x,delta.y);safeTurn=.153f;}
    if(sides){
        radioBox.pulled[side]=time;
        points+=2;swallowed++;countBite();growth=.78f;
        pickup="猫眼旋钮";
        emit(Sound::Ratchet,.641f,side?.924f:1.128f,earPan(target.point));
        prepareCrunch({Sound::Metal,.671f,1.084f,earPan(target.point)});
        spray(target.point,Z,Chip,9,.783f);
        if(radioBox.pulled[1-side]<0)notify("另一边也有旋钮，咬掉它就能吃机壳",2.33f);
        else notify("按住 J，吞下这台收音机",1.84f);
        return true;
    }
    radioBox.detached=time;radioBox.active=false;
    pickup="猫眼收音机";countBite();swallowed++;points+=3;
    if(isBus())carried+=3;
    impact=.694f;growth=1;charge=1;
    spray(target.point,Z,Glint,17,1.271f);
    emit(Sound::Spring,.453f,.834f);prepareCrunch({Sound::SnapDry,.796f,.77f,earPan(target.point)});
    if(automatic&&!isBus()){
        selectBody(Body::Radio,true);
        notify("收音机开机了   ·   按 B 吸来地上的零件",3.24f);
    }else if(!has(Body::Radio)){
        unlocked.set(int(Body::Radio));recipe=int(Body::Radio);recipeTime=time;
        notify("猫眼收音机已入藏   ·   按 G 试试",2.64f);
    }
    return true;
}
M Game::pullPart(V center,float when)const{
    if(when<0)return matrix_identity_float4x4;
    float age=time-when,u=smooth(.016f,.392f,age);
    float angle=center.x<radio::x?1.f:-1.f;
    V q=mix(center,mouth(),u)+Z*(size*.464f*sinf(u*pi));
    return trans(q)*rz(angle*1.136f*u)*rx(u*.621f)*scale(1.f-.999f*u)*trans(-center);
}
bool Game::chewSpeaker(bool pound,float reach){
    if(!receiver()||big())return false;
    if(raised(*this))return biteCabinet(pound,reach);
    float dy=radio::y-p.y;
    if(fabsf(dy)>reach+.01f||fabsf(p.x-radio::x)>.56f+reach*.39f||p.z>.493f)return false;
    if(grilleOpen(p.x,p.z,radius()*.9f,size*.369f)&&!pound)return false;
    V forward=heading(yaw);
    float rel=dotp(forward,dy>0?Y:-Y);
    // Don't bite back through the case when heading for its open rear. A
    // glancing bite shifts along the cloth in the direction of the jaw.
    if(!pound&&(rel<.125f||fabsf(p.x-radio::x)>radio::half))return false;
    // The jaw can rake sideways at nose distance. At full extension the
    // opening must stay near the travel line or it strands the player at a rim.
    float rake=1.f-smooth(.65f,.9f,fabsf(dy)/reach);
    float sweep=forward.x*mix(.049f,std::min(fabsf(dy),.39f*size),rake);
    V at=v(clamp(p.x+sweep,radio::x-.44f,radio::x+.44f),radio::y,clamp(p.z+.272f*size,.078f,.451f));
    // A small jaw tears a few fibres. A second bite nicks the rim of the same hole
    // unless the player changes position. Taller jumps raise the point of contact.
    int nearest=-1;float distance=1.2f;
    V local=at-radio::start();
    auto& box=radioBox;
    for(int i=0;i<radio::patches;i++)if(!box.lost(i)){
        float d=len2(scene->grille[i].center-local);
        if(d<distance){distance=d;nearest=i;}
    }
    if(nearest<0||distance>(reach+.03f)*(reach+.03f))return false;
    bool first=box.hit<0;
    float width=std::max(.121f,size*.584f)*(pound||yard.force>0?1.81f:1.f);
    float high=width*.942f;
    local=mix(local,scene->grille[nearest].center,first?.163f:.688f);
    int pieces=0;
    auto rip=[&](int id){if(!box.lost(id)){box.rip(id,time);++pieces;}};
    for(int i=0;i<radio::patches;i++){
        V d=scene->grille[i].center-local;
        float irregular=.9f+.2f*sinf(i*39.27f);
        if((d.x*d.x/(width*width)+d.z*d.z/(high*high))<irregular)rip(i);
    }
    rip(nearest);
    // Flood from the three sewn edges. Scraps hanging from nothing come away too.
    std::array<bool,radio::patches> kept{};
    std::array<int,radio::patches> order{};
    int count=0;
    auto connect=[&](int id){
        if(!box.lost(id)&&!kept[id]){order[count++]=id;kept[id]=true;}
    };
    for(int i=0;i<radio::patches;i++)if(scene->grille[i].edge)connect(i);
    for(int j=0;j<count;j++)for(int other:scene->grille[order[j]].adjacent)connect(other);
    for(int i=0;i<radio::patches;i++)if(!kept[i])rip(i);
    box.hit=time;box.tornX=at.x;box.tornZ=at.z;lastBite=at;
    biting=0;bites++;impact=.43f;
    if(firstBite<0)firstBite=time;
    lockAngle=atan2f(at.x-p.x,dy);safeTurn=.097f;
    if(first){
        countBite();swallowed++;points+=2;pickup="收音机布网";growth=.91f;
        emit(Sound::Ratchet,.464f,.825f);
        prepareCrunch({Sound::Tear,.506f,.873f,earPan(at)});
    }
    emit(Sound::Tear,first?.371f:.613f,1.192f-.031f*std::min(pieces,10),earPan(at));
    emit(Sound::SnapDry,.44f,1.23f,earPan(at));
    spray(at,unit(p-at),Chip,9,.691f);spray(at,Z,Dust,12,.582f);
    if(box.unlatched<0&&grilleOpen(p.x,0,radius()*.89f,size*.369f)){
        box.unlatched=time;
        emit(Sound::Clack,.59f,1.258f);
        emit(Sound::Squeak,.481f,1.16f,.56f);
        spray(at,Z,Glint,6,.581f);
    }
    return true;
}
void Game::tickRadio(float dt){
    auto& box=radioBox;
    if(!receiver())return;
    if(box.escaped<0&&(p.y>radio::y+.084f||p.y<radio::back-.104f||fabsf(p.x-radio::x)>.756f)){
        box.escaped=time;
        if(p.y>radio::y){
            box.lift=time;charge=1;
            emit(Sound::Spring,.493f,.77f);emit(Sound::Ding,.326f,1.415f);
        }
    }
    // A child who went out the back can still nibble the grille from the shop side.
    if(box.lift<0&&((box.unlatched>=0&&time-box.unlatched>1.63f)||isBus()))box.lift=time;
    if(box.lift>=0&&time-box.lift>=.512f&&time-box.lift-dt<.512f)
        emit(Sound::Clack,.38f,.79f,-.19f);
}
void Game::drawRadio(Shot& out)const{
    out.opening={};
    bool justBit=radioBox.detached>=0&&time-radioBox.detached<.392f;
    if((!receiver()&&!justBit)||len2(p-radio::start())>96.f)return;
    auto& box=radioBox;const Scene& s=*scene;auto& live=out.moving;
    M main=pullPart(radio::start()+v(0,-.328f,.402f),box.detached);
    M root=main*trans(radio::start());
    float age=time-box.hit;
    float bounce=expf(-age*9.1f)*sinf(age*38.1f);
    float phase=angleOfLid(*this);
    float spin=time*.461f+phase*1.84f;
    V hinge=Z*(radio::top-.008f);
    // The spring opens away from the person coming out. Swinging it back
    // through the eye would put the fabric over most of the room again.
    // A tambour hinge opens outwards, then travels back in the slots
    // below the tuning rods. Its torn edge stays in one rigid piece.
    float travel=box.lift<0?0.f:smooth(.253f,.502f,time-box.lift);
    float open=std::min(-phase*1.283f,pi*.5f);
    float tip=open-.124f*bounce+.021f*sinf(24.f*time)*travel*(1.f-travel);
    M flap=root*trans(hinge+v(0,-.722f,.028f)*travel)*rx(tip)*trans(-hinge);
    bool fade=(camera.eye.y<radio::y)!=(p.y<radio::y);
    // When the toy clears the opening before its camera, expand the aperture
    // across the upper trim as one piece, dial and tuning needle together.
    // The 2.3 ... 2.49 interval is reserved for the radio in Street.metal.
    float exit=smooth(.048f,.52f,p.y-radio::y);
    bool passing=fade&&p.y>radio::y&&!justBit;
    V4 shell={1,1,1,passing?2.30f+.19f*exit:2.25f};
    // A torn grille already has a real opening. Keep the broken fibres
    // around the player until they are close enough to touch the lens.
    V4 tint=fade?shell:V4{1,1,1,1};
    if(box.hit>=0&&!justBit){
        if(phase<-1.491f||portraitMix>.01f||fabsf(camera.forward.y)<.61f)tint=shell;
        else if(passing)tint.w=1.75f;
    }
    // The moving fittings sit outside the shell. A camera looking past the
    // radio can clear the case and still pass within centimetres of a gear.
    // Use the narrow cutaway so interactable knobs at the player's depth stay solid.
    const V4 fitting={1,1,1,2.f};
    for(int k:{-1,1}){
        float when=box.pulled[k>0];if(when>=0&&time-when>.392f)continue;
        M side=pullPart(radio::start()+v(k*.447f,-.231f,.281f),when)*trans(radio::start());
        // Both banks are outside a .37 m clear lane on each side. A lens
        // looking down that lane should see whole valves, including the
        // nearer one when the player walks over to a pencil. Open the
        // cutaway on just the obstructing side as the camera swings past.
        V4 bank=shell;
        if(!passing&&when<0&&!justBit){
            float edge=std::max(k*(camera.eye.x-radio::x),k*(p.x-radio::x));
            float clearance=(.374f-edge)/std::max(.1f,size);
            bank.w=2.265625f+.015625f*(1.f-smooth(.15f,.62f,clearance));
        }
        live.add(s.receiverSide[k>0],side,bank);
        live.add(s.spindle,side*trans(v(k*.427f,-.203f,.482f))*ry(spin*k),passing?shell:fitting);
        if(when<0&&box.lift>=0&&points>=4&&time-box.lift>.77f&&!toyHunt){
            V a=v(k*.449f,.045f,.224f);
            live.add(s.receiverKnob,side*trans(a)*ry(time*.585f),fitting);
            if(len2(xy(p-pt(side,a)))<1.24f)
                live.add(s.fx[Glint],side*trans(a+v(.041f,.052f,.049f))*scale(.968f+.468f*sinf(time*5.13f)));
        }
    }
    live.add(s.dial,root,shell);
    live.add(s.tuner,root*trans(v(.247f*sinf(.67f*time)+bounce*.047f,0,.562f)),passing?shell:fitting);
    if(box.hit<0)live.add(s.grilleWhole,flap,tint);
    else for(int i=0;i<radio::patches;i++){
        const auto& patch=s.grille[i];
        if(!box.lost(i)){live.add(patch.mesh,flap,tint);continue;}
        float since=time-box.strikes[i];
        if(box.strikes[i]<=0||since>=3.26f)continue;
        // Of the pieces that fall away from the mouth, keep only the
        // laced lower hem. The raised stitches extend past the flat weave.
        bool dropped=i%5==0;
        bool hem=dropped&&patch.center.z<.14f&&s.meshes[patch.mesh].bounds.l.y<-.006f;
        if(!hem&&since>=.62f)continue;
        float fold=hem?smooth(.060f,.213f,since):0.f;
        float u=since/.62f;
        V origin=radio::start()+patch.center;
        // The longest seam that still held at this particular bite is its hinge.
        // A later bite must not redirect scraps that have already come loose.
        V seam=O,arm=O,d=O;
        for(size_t n=0;fold<1&&n<patch.adjacent.size();n++){
            int j=patch.adjacent[n];
            if(box.lost(j)&&box.strikes[j]<=box.strikes[i]){
                if(box.strikes[j]==box.strikes[i])d+=patch.center-s.grille[j].center;
                continue;
            }
            auto [a,b]=patch.seams[n];
            if(len2(b-a)>len2(seam)){seam=b-a;arm=patch.center-(a+b)*.5f;}
        }
        float release=smooth(.025f,.096f,since);
        M peel=matrix_identity_float4x4;
        if(len2(seam)>.000001f){
            V axis=unit(seam);
            float curl=(crossp(axis,arm).y>0?-1.f:1.f)*smooth(0,.097f,since)*(relaxed?.44f:.98f);
            curl*=1-fold;
            peel=basis(rot(X,axis,curl),rot(Y,axis,curl),rot(Z,axis,curl));
            origin+=vec(peel,arm)-arm;
            d=-arm;
        }
        if(hem){
            // Turn the stitched face upward. Release it from the same seam
            // as its neighbours, then let it settle beside the opening.
            const auto& b=s.meshes[patch.mesh].bounds;
            const V center=patch.bounds.center();
            float side=center.x<0?-1.f:1.f;
            float f=clamp(since-.026f,0,.34f);
            float slide=clamp(3.f*f),coast=slide*(2-slide);
            float remain=1-smooth(2.58f,3.26f,since);
            M turn=rz(side*.32f*coast)*rx(-.5f*pi*fold)*peel;
            V point=origin+vec(peel,center-patch.center);
            point+=v(side*.046f,-.073f-.35f*center.z)*coast;
            point.z+=f*(.64f-4.905f*f);
            // The off-centre seed and the bent return both affect clearance.
            V up=vec(simd_transpose(turn),Z);
            float under=.5f*dotp(simd_abs(up),b.size())-dotp(up,b.center()-center);
            point.z=std::max(point.z,.00076f*release+under*remain);
            if(remain>.018f){
                live.add(patch.mesh,trans(point)*turn*scale(remain)*trans(-center));
                if(f>.176f)out.contact(xy(point),.048f*remain*smooth(.176f,.231f,f));
            }
            continue;
        }
        float angular=(i%2?-1.f:1.f)*(2.83f+.946f*(i%5));
        V fall=origin+(unit(d)*(.263f*since)+Y*(.184f*sinf(i*4.17f)*u)+Z*(.65f*since-3.7f*since*since))*release;
        fall.z=std::max(.017f,fall.z);
        if(!dropped)fall=mix(fall,mouth(),smooth(.068f,.352f,since));
        float small=1-smooth(.017f,dropped?.619f:.361f,since);
        if(small>.009f)
            live.add(patch.mesh,trans(fall)*peel*rx(angular*u*release)*ry(angular*1.37f*u*release)*scale(small)*trans(-patch.center));
    }
    if(box.hit>=0&&len2(p-radio::start())<1.263f&&!justBit&&phase> -1.554f){
        // A torn edge leaves the warp attached to the unbroken neighbour.
        // Fibres stretch into the mouth before they snap and curl back.
        int budget=46;
        auto thread=[&](V a,V b,int color){
            float d=len(b-a);
            if(d>.0011f)live.add(s.cotton[color],along(a,b)*scale(v(1,1,d)),tint);
        };
        for(int i=0;i<radio::patches&&budget>0;i++)if(!box.lost(i)){
            const auto& cloth=s.grille[i];
            for(size_t n=0;n<cloth.adjacent.size()&&budget>0;n++){
                int lost=cloth.adjacent[n];
                if(!box.lost(lost))continue;
                const auto [a,b]=cloth.seams[n];
                V across=unit(xy(s.grille[lost].center-cloth.center));
                V normal=unit(s.grille[lost].center-cloth.center);
                int k=i*7+lost*17;
                float since=time-box.strikes[lost];
                float snap=.093f+.011f*(k%8);
                float tension=box.strikes[lost]>0?smooth(.0f,snap,since)*(1-smooth(snap,snap+.042f,since)):0.f;
                float rebound=since<snap?0.f:sinf(57.f*(since-snap))*expf(-14.8f*(since-snap));
                for(int j=1;j<=2&&budget>0;j++,--budget){
                    V base=pt(flap,mix(a,b,.32f*j)-Y*.003f);
                    V bit=normal*(.0061f+.0021f*((k+3*j)%5))+across*(.0028f*(j-1.5f));
                    bit.y-=.002f+.0028f*(j%2);
                    V free=base+vec(flap,bit)-Z*(.0051f+.0027f*(k%3));
                    free.y+=.009f*rebound;
                    V tip=mix(free,mouth(),tension*.891f);
                    V bend=mix(base,tip,.501f)+Z*(.0037f-.009f*tension)+Y*.0028f*rebound;
                    thread(base,bend,(k+j)&1);thread(bend,tip,(k+j)&1);
                }
            }
        }
    }
    // The lens can still see the grille after the player leaves the case.
    if(justBit||p.y>=radio::y+.3f)return;
    float grilleFade=1.f-smooth(.121f,.30f,p.y-radio::y);
    float light=box.hit<0?.174f:.143f+.857f*smooth(0,.169f,age);
    float pulse=1+.14f*sinf(4.36f*time);
    out.opening={box.tornX,radio::y,box.tornZ,light*pulse*grilleFade*(1-smooth(.18f,.86f,-phase))};
    if(box.hit<0){
        V pos=v(box.tornX,radio::y-.011f,box.tornZ);
        live.add(s.fx[Glint],trans(pos)*ry(time*.716f)*scale(.819f*pulse*grilleFade));
    }
    Random dust{664761u};
    for(int i=0;i<32;i++){
        V q=v(box.tornX,radio::y-.014f,box.tornZ)+dust.box(.104,.231,.067);
        q.y-=.232f;q+=v(.018*sinf(time*2.13f+i),.018*cosf(time*.72f+i),.03f*sinf(i+time*.864f));
        float grain=(.21f+.34f*light)*dust.rnd(.49,1.11)*grilleFade;
        if(q.z>.01f&&grain>.012f)live.add(s.fx[Dust],trans(q)*scale(grain));
    }
}
}
