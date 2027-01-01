#include "Play.hpp"
#include "SwallowSpring.hpp"
namespace alley {
namespace {
constexpr V casePin{0,-.115f,.032f},coachPin{0,-.169f,.0589f};
const Mat brasswork=brass(0xefba67),housing=steel(0x47372d,.45),springWire=steel(0xe4d6b2,.317),
    flesh(0x813131,Enamel,.086f,.49f,.07f),blackout=tire(0x401c20),
    porcelain(0xffefcb,Glaze,.117f,.346f,.04f);
}
void Models::buildRatchet(){
    // A dial on the lid is visible to the driver. The very last notch is
    // orange, the same colour as the spring streaks during overdrive.
    ammeter=model([&]{
        cyl(O,1.f,.13f,housing,32);
        ring(Z*.09f,Z,.891f,.105f,brasswork,32,7);
        cyl(Z*.116f,.842f,.061f,Mat(0xffda98,Enamel,.819,.58),32);
        ring(Z*.137f,Z,.793f,.021f,housing,32,4);
        for(int k=0;k<=10;k++){
            float a=-2.01f+k*.402f;
            V d=heading(a);
            Mat ink=k>=8?lacquer(0xc4361d,.511):paint(0x294742);
            beam(d*(k%5?.57f:.41f)+Z*.161f,d*.746f+Z*.161f,.072f,.026f,ink);
            if(k>7)for(int j=0;j<3;j++){
                V u=heading(a-(j+1)*.134f),w=heading(a-j*.134f);
                quad(u*.704+Z*.157,w*.704+Z*.157,w*.751+Z*.157,u*.751+Z*.157,ink,Z);
            }
        }
        for(int d:{-1,1})bolts(v(d*.909f,0,.18f),.053f,brass(0xc28541));
        streak(-Y*.467f+Z*.162f,Y*.467f,-X*.536f,lacquer(0xab3921));
        ball(Z*.292f,.139f,housing,11,7);
    });
    for(int hot=0;hot<=1;hot++){
        (hot?liveNeedle:needle)=model([&]{
            Mat pen=hot?Mat(0xff9218,Lamp):lacquer(0xbb2519);
            V top=v(0,.671,.239),heel=v(0,-.214,.239);
            V a=v(-.105,-.061,.239),b=v(.105,-.061,.239);
            quad(heel,b,top,a,pen,Z);
            cyl(Z*.36,.083,.046,brasswork,10);
        });
    }
    clutch=model([&]{
        cyl(O,1.f,.38f,brass(0xb9713e),16);
        ring(Z*.217,Z,.736f,.117f,springWire,16,5);
        cyl(Z*.231f,.53f,.243f,housing,8);
        block(Z*.363,v(.64,.131,.062),brasswork);
    });
    linkage=model([&]{
        rod(O,Z*.513f,1.09f,brasswork,11,-1,true);
        rod(Z*.474f,Z,.678f,springWire,10,-1,true);
        for(int i=0;i<6;i++){
            float a=.064f*i+.062f;
            rod(Z*a,Z*(a+.024f),1.145f,housing,11,-1,true);
        }
    });
    capSpring=model([&]{
        Mat axle=steel(0x937251,.426f);
        constexpr int coils=5,steps=coils*10;
        auto along=[&](int k){
            float a=k*tau*.1f;
            return v(cosf(a)*1.21f,sinf(a)*1.21f,7.6f*k/float(steps));
        };
        for(int i=0;i<steps;i++)rod(along(i),along(i+1),.142f,axle,5);
    });
    busTongue=model([&]{
        shell(v(0,.014,.0594),v(.139,.299,.0036),.017,.0015,blackout,8);
        ball(v(0,.068,.061),v(.042,.078,.0051),flesh,16,8);
        Mat glint=Mat(0xd65f53,Enamel,.062f,.41);
        for(int d:{-1,1})line({v(.019*d,.031,.0643),v(.028*d,.081,.065),v(.014*d,.123,.064)},.00088f,glint,5);
        rod(v(0,.051,.065),v(0,.13,.063),.00124f,blackout,6,.00023f);
        rod(v(-.068,-.167,.059),v(.068,-.167,.059),.0053f,springWire,14,-1,true);
        for(int d:{-1,1}){
            rod(v(.073*d,-.149,.063),v(.073*d,-.129,.063),.0033f,brasswork,9,-1,true);
            for(int j=0;j<3;j++){
                V p=v(d*(.012+.018*j),-.167,.059);
                rod(p-X*.005f,p+X*.005f,.0061f,j%2?housing:brasswork,9,-1,true);
            }
        }
    });
    for(int i=0;i<2;i++){
        bool top=i!=0;int n=top?7:6;
        (top?upperBite:lowerBite)=model([&]{
            if(top)shell(v(0,.003,.0592),v(.139,.331,.0046),.021,.0016,blackout,7);
            auto cap=[&](V q,float angle,float width,float height){
                at(trans(q)*rz(angle)*rx(top?pi:0),[&]{
                    // One continuous pressed cap. The dark foot sits in
                    // the tray and the porcelain turns over a broad flat.
                    // No hidden shells between the three materials.
                    const V2 rim[]={{-.72f,-1},{.72f,-1},{1,-.61f},{1,.61f},
                                    {.72f,1},{-.72f,1},{-1,.61f},{-1,-.61f}};
                    auto course=[&](float span,float depth,float z,float slope,Mat finish,float ao){
                        uint32_t first=uint32_t(vertices.size());
                        for(V2 p:rim){
                            V edge=v(p.x*span,p.y*depth,z);
                            V n=unit(v(p.x*(fabsf(p.x)<1?.39f:1.f),
                                       p.y*(fabsf(p.y)<1?.48f:1.f),slope));
                            vertex(edge,n,flat(edge,n),finish,ao);
                        }
                        return first;
                    };
                    auto band=[&](uint32_t a,uint32_t b){
                        for(uint32_t i=0;i<8;i++){
                            uint32_t j=(i+1)%8;
                            quadI(a+i,a+j,b+j,b+i);
                        }
                    };
                    auto root=course(width*.48f,.0063f,-.002f,0,flesh,.54f);
                    auto shoulder=course(width*.48f,.0063f,.0016f,.2f,flesh,.85f);
                    band(root,shoulder);
                    auto seat=course(width*.48f,.0063f,.0016f,.38f,housing,.84f);
                    auto rimTop=course(width*.437f,.0057f,.00245f,.77f,housing,1);
                    band(seat,rimTop);
                    auto foot=course(width*.437f,.0057f,.00245f,.02f,porcelain,.57f);
                    auto middle=course(width*.404f,.0053f,.72f*height,.18f,porcelain,.97f);
                    auto tip=course(width*.326f,.00358f,height,1.81f,porcelain,1);
                    band(foot,middle);
                    band(middle,tip);
                    for(uint32_t i=1;i<7;i++)triI(tip,tip+i,tip+i+1);
                });
            };
            for(int k=0;k<n;k++){
                float offset=k-.5f*(n-1);
                float x=offset*(top?.0166f:.019f);
                V q=v(x,(top?.1501f:.1667f)-x*x*2.82f,.0591f);
                float cheek=fabsf(offset)*2.f/(n-1);
                float h=(top?.012f:.0129f)-.00175f*cheek;
                cap(q,-x*1.709f,(top?.0161f:.0184f)*(1-.113f*cheek),h);
            }
            for(int d:{-1,1})for(int k=0;k<5;k++){
                V p=v((top?.049f:.064f)*d,.027f+k*.024,.059);
                // Clearance grows towards the nose with the cab's 46 mrad rest angle.
                cap(p,pi*.5f,.0202f,.0061f+.00107f*k);
            }
        });
    }
}
void Models::connect(Draws& out,M parent,V a,V b,float r)const{
    if(len2(b-a)<.00000001f)return;
    V axis=b-a;
    V side=unit(crossp(axis,X)),up=unit(crossp(side,axis));
    M shape=parent*basis(up*r,side*r,axis,a);
    out.add(linkage,shape);
    // Solid brass anchors on the outside of the strut. A separate model
    // avoids stretching either head when the gap opens.
    float sign=a.x<0?-1.f:1.f;
    for(V at:{a,b})out.add(clutch,parent*trans(at)*ry(sign*pi*.5f)*scale(r*1.658f));
    if(len(axis)*.25f>r*2.71f)out.add(capSpring,shape*scale(v(1,1,.0683)));
}
void Models::clockFace(Draws& out,M root,float value,bool hot)const{
    out.add(ammeter,root);
    out.add(hot?liveNeedle:needle,root*rz(2.01f-4.023f*clamp(value)));
}
M Models::toyCab(M root,float bite,bool awake){
    float a=awake?.046f+.456f*bite:0.f;
    return root*trans(coachPin)*rx(a)*trans(-coachPin);
}
namespace {
struct SwallowSpring {
    float load=0,release=0;
};

// A crunch settles about .112 jaw seconds after food is collected.
// Start the return after the .164 snap. No spring on an empty bite,
// a departing shell, or the toy falling off the stool.
SwallowSpring afterCrunch(const Game& g,Body which,float opening){
    const float stamp=g.intake.settle;
    if(g.relaxed||g.body!=which||stamp<0.f||
       stamp<std::max(g.shellChange,g.morphed)+.21f)return {};
    float age=(g.time-stamp)*g.jawTempo();
    if(age<=.055f||age>=.212f)return {};
    float weight=1.f-smooth(.029f,.187f,opening);
    if(g.intake.age>=0)weight*=1.f-smooth(0,.041f,g.intake.age);
    float load=smooth(.055f,.094f,age)*(1.f-smooth(.094f,.146f,age));
    float release=smooth(.094f,.148f,age)*(1.f-smooth(.148f,.212f,age));
    return {weight*load,weight*release};
}

// Upper and lower jaws share a sprung chassis. The axles stay put.
M coachBody(const Models& m,Draws& list,M chassis,float bite,bool awake){
    M cab=Models::toyCab(chassis,bite,awake);
    list.add(m.lowerCoach,chassis);
    list.add(m.bus,cab);
    list.add(m.grill,chassis*trans(v(0,.113,.043))*rx(-bite*.089f)*trans(v(0,-.113,-.043)));
    if(awake){
        list.add(m.busTongue,chassis);list.add(m.upperBite,cab);list.add(m.lowerBite,chassis);
        M local=Models::toyCab(matrix_identity_float4x4,bite);
        for(int sign:{-1,1})
            m.connect(list,chassis,v(sign*.074f,-.067f,.046f),pt(local,v(sign*.074f,-.074f,.074f)),.00371f);
    }
    return cab;
}
}
void Models::drawBus(Draws& list,M root,float turn,float spinAngle,float bite,bool awake)const{
    coachBody(*this,list,root,bite,awake);
    wheels(list,root,turn,spinAngle);
}
M drawSprungToy(const Game& game,Draws& list,M axle,float bite){
    const Models& m=*game.scene;
    auto spring=afterCrunch(game,Body::Toy,bite);
    float pitch=.0159f*(spring.release-.91f*spring.load);
    M chassis=axle;
    if(pitch!=0.f)chassis=axle*trans(Z*baseZ)*rx(pitch)*trans(-Z*baseZ);
    M roof=coachBody(m,list,chassis,bite,true);
    m.wheels(list,axle,game.steer,game.wheelSpin);
    return roof;
}
}
namespace alley {
float Game::windDial()const{
    float hot=hotBite();
    if(hot>.005f)return .851f+.149f*hot+.041f*sinf(time*42.f);
    if(chain<=0)return .0f;
    float notches=teethWound();
    float age=time-flywheel.lastMeal;
    float flick=.118f*sinf(39.4f*age)*expf(-age*12.4f);
    return (.1f*notches+flick)*smooth(.0f,.583f,chainTTL);
}
float Game::chompAmount()const{
    float b=smooth(.0f,.067f,biting)*(1-smooth(.109f,.167f,biting));
    if(body==Body::Coach||body==Body::Tram){
        b=smooth(.0f,.047f,biting)*(1-smooth(.128f,.196f,biting));
        if(prior==Body::Coach&&body==Body::Coach&&time-morphed<.49f)b=std::max(b,.46f);
    }
    if(body==Body::Toy||body==Body::Case||body==Body::ClipperShip||appliance(body)){
        b=smooth(.003f,.081f,biting)*(1-smooth(.101f,.164f,biting));
        float t=clamp((biting-.166f)/.074f);
        if(biting>.166f)b+=.053f*sinf(t*pi)*(1-t);
    }
    if(intake.until>time&&(biting<0||biting>.212f)){
        float tail=intake.until-time;
        float tuck=.467f+.277f*sinf((tail-.064f)*22.37f);
        b=std::max(b,tuck*smooth(.0f,.109f,tail)*(biting<0?1.f:smooth(.212f,.252f,biting)));
    }
    if(airJaw>=0)b=std::max(b,.824f*smooth(.0f,.102f,airJaw)*(1-smooth(.16f,.239f,airJaw)));
    if(body==Body::Telly){
        // The heavy lid trails the plunge. It catches the floor one beat
        // after the wheels, with a small spring recoil at the hinge.
        float opening=smooth(.194f,.372f,time-morphed)*(1.f-smooth(.424f,.724f,time-morphed));
        b=std::max(b,.728f*opening);
        if(dropping())b=std::max(b,.816f*smooth(.047f,.34f,time-movie.dropped));
        else if(movie.landing>=0&&time-movie.landing<.29f){
            float t=time-movie.landing;
            float recoil=t>.087f?.194f*sinf(smooth(.087f,.253f,t)*pi):.0f;
            b=std::max(b,.816f*(1.f-smooth(.0f,.071f,t))+recoil);
        }
    }
    return clamp(b);
}
namespace {
// The lid cocks the return spring. A fresh cut can keep the collar under
// load as the teeth close. The ammeter above it still measures the chain.
float caseStroke(const Game& g,float opening){
    float stroke=.61f*opening;
    if(g.body!=Body::Case)return stroke;
    // Use the same clock as the jaw, including overdrive. The jaw clock
    // advances at least as fast as time. An earlier cut cannot prime a new bite.
    float t=g.biting;
    auto fresh=[&](float stamp){return stamp>=0&&stamp<=g.time&&g.time-stamp<=t+.009f;};
    float hard=g.joinery.knock;
    for(const auto& mark:g.marks)
        if(mark.loose>=0)hard=std::max(hard,mark.bitten);
    float load=fresh(hard)?1.f:(fresh(g.radioBox.hit)?.56f:0.f);
    load*=smooth(.036f,.085f,t)*(1.f-smooth(.111f,.164f,t));
    float settled=(g.time-g.intake.settle)*g.jawTempo();
    load=std::max(load,.29f*smooth(0,.024f,settled)*(1.f-smooth(.024f,.107f,settled)));
    if(g.didBite){
        // The search for a target sets biting to .214 on a miss. Preload
        // only on a real return stroke, including the separate air cycle.
        float catchUp=g.airJaw>=0?smooth(.166f,.222f,g.airJaw)*(1.f-smooth(.232f,.285f,g.airJaw))
                                :smooth(.119f,.182f,t)*smooth(.049f,.104f,g.airDelay);
        load=std::max(load,.153f*catchUp);
    }
    return mix(stroke,1.f,load*(g.relaxed?.68f:1.f));
}

void caseReturn(const Models& m,Draws& l,M base,float stroke){
    // The dark guide spans the 24 mm gap between the hinge leaves.
    // Only the brass collar slides.
    M axis=base*trans(v(0,-.11872f,.021f))*ry(pi*.5f);
    constexpr float seat=.0137f;
    float collar=.0084f-.0109f*stroke;
    l.add(m.linkage,axis*trans(Z*seat)*rx(pi)*scale(v(.0019,.0019,2*seat)),
          {.48f,.55f,.62f,1.f});
    l.add(m.clutch,axis*trans(Z*collar)*scale(v(.00423,.00423,.0062)),
          {1.33f,1.57f,1.54f,1.f});
    // The coil runs from the left leaf to just inside the collar's heel.
    float length=seat+collar-.00096f;
    l.add(m.capSpring,axis*trans(-Z*seat)*scale(v(.00267,.00267,length/7.6f)),
          {1.49f,1.56f,1.63f,1.f});
}
}
void Game::drawPencil(Shot& frame,M a,float b,float flex)const{
    auto& m=*scene;
    auto& l=frame.moving;
    if(starting()&&firstBite<0&&idle>1.28f&&!relaxed){
        float u=fmodf(idle-1.28f,5.737f);
        float nip=smooth(.0f,.24f,u)*(1.f-smooth(.32f,.471f,u));
        float smaller=smooth(.578f,.743f,u)*(1.f-smooth(.846f,.951f,u));
        b=std::max(b,.462f*nip+.256f*smaller);
    }
    auto spring=afterCrunch(*this,Body::Case,b);
    float open=.076f+.013f*sinf(time*2.41f)+(.49f+.037f*hotBite())*b-.043f*flex;
    open+=.027f*spring.release;
    M local=trans(casePin)*rx(open)*trans(-casePin);
    M cover=a*local;
    l.add(m.bottom,a);
    M leaf=a*trans(v(0,.006f*b,.003f*b))*rx(.062f*b);
    if(spring.load>0.f){
        // Deflect at the two fixing screws. Limit lift while the catch
        // is still holding the lid down over the front of the tongue.
        constexpr V screws={0,-.024f,.03285f};
        leaf=leaf*trans(screws)*rx(.031f*spring.load*smooth(.033f,.057f,open))*trans(-screws);
    }
    l.add(m.tongue,leaf);
    l.add(m.lid,cover);
    m.clockFace(l,cover*trans(v(0,-.0849f,.0501f))*scale(.0131f),windDial(),hotBite()>.031f);
    caseReturn(m,l,a,mix(caseStroke(*this,b),1.f,.39f*spring.load));
    for(int d:{-1,1}){
        constexpr float r=.00167f;
        V from=v(.051f*d,-.052f,.024f),top=v(.051f*d,-.061f,.037f);
        V axis=pt(local,top)-from,side=unit(crossp(axis,X));
        M stay=a*basis(X*r,side*r,axis,from);
        M screw=ry(d*pi*.5f)*scale(r*1.658f);
        l.add(m.linkage,stay);
        l.add(m.clutch,a*trans(from)*screw);
        l.add(m.clutch,cover*trans(top)*screw);
        // The stay shortens to about 17 mm at closure. Keep the spring on
        // the thin rod between the barrel shoulder and the lid screw.
        l.add(m.capSpring,stay*trans(Z*.51f)*rz(pi*.5f)*scale(v(.8f,.8f,.47f/7.6f)));
    }
}
}
namespace alley {
void Game::prepareCrunch(Cue sound,bool jawClick){
    if(intake.age<0){
        intake.age=0;intake.count=1;intake.accent=sound;
        if(jawClick)emit((bites&1)?Sound::Click2:Sound::Click,.142f,1.134f+.057f*(bites%3),sound.pan*.43f);
        return;
    }
    // If one pull collected half a basket, give it a single body and one
    // transient instead of starting fifteen instances of the same sound.
    ++intake.count;
    auto& a=intake.accent;
    if(sound.gain>a.gain){a.sound=sound.sound;a.gain=sound.gain;}
    a.pan=mix(a.pan,sound.pan,1.f/intake.count);
    a.pitch=std::min(a.pitch,sound.pitch);
}
void Game::chewClock(float dt){
    if(intake.age<0)return;
    intake.age+=dt*jawTempo();
    if(intake.age<.112f)return;
    auto& a=intake.accent;
    float mass=clamp((intake.count-1)*.212f);
    // A short step up the ratchet at 4, 7 and 9 makes the next winding
    // audible even when the clock on the roof is facing away from us.
    int count=teethWound();
    float pitch=chainTTL<=0.f?1.f:count>=9?1.058f:count>=7?1.031f:count>=4?1.014f:1.f;
    emit(a.sound,a.gain*(1+.192f*mass),a.pitch*(1-.113f*mass)*pitch,a.pan);
    intake.settle=time;
    intake.age=-1;
    impact=std::max(impact,.387f+.143f*mass);
}
}
