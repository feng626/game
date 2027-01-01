#include "Play.hpp"
namespace alley {
namespace rail=citrus;
namespace {
constexpr int rimSteps=32;
V edge(float x,float z){
    float flare=1.f+.072f*std::max(.0f,z);
    return v(2.668f*cosf(x)*flare,2.506f*sinf(x)*flare,z);
}
}
void Scene::buildLine(){
    auto& art=orchardLine;
    Mat oak=wood(0x88492b,.72f),cane=wood(0xc3833f,.53f),yellow=wood(0xeebb68,.417f);
    Mat leaf=paint(0x2e7360,.74f),vermilion=paint(0xbc382b,.745f),rope=Mat(0xa16232,Straw,.192f);
    Mat tile(0x37615e,Roof,1.516f,.814f),hinge=steel(0x454342,.631f),brassRim=brass(0xf0b65c);
    Mat lit(0xffd576,Lamp),shine(0xffd56a,Glow),sail(0xffdf9f,Straw,.39f);
    // Timber gantries lift the cradle out of the old mill. The two posts
    // are outside its swing, leaving the approach open from both directions.
    art.trellis=model([&]{
        for(int sign:{-1,1}){
            V at=X*sign*3.884f;
            shell(at+Z*.263f,v(.89,.97,.681),.136f,.057f,stone(0x96806b));
            for(int d:{-1,1}){
                V q=at+Y*(d*.296f);
                rod(q,q+Z*15.24f,.153f,cane,10,.114f,true);
                for(int j=0;j<13;j++){
                    float z=.724f+j*1.157f;
                    rod(q+Z*z,q+Z*(z+.086f),.171f,j%3?oak:leaf,9,-1,true);
                }
            }
            for(int j=0;j<7;j++){
                V q=at+Z*(.516f+j*1.872f);
                beam(q-Y*.303f,q+Y*.303f+Z*1.873f,.108f,.121f,oak);
                beam(q+Y*.303f,q-Y*.303f+Z*1.873f,.108f,.121f,cane);
                block(q,v(.591f,.963f,.216f),vermilion,.026f);
            }
            beam(at+Z*11.71f,at-X*(sign*2.618f)+Z*14.16f,.257f,.247f,leaf,.018f);
            beam(at+Z*11.71f,at+X*sign+Z*14.41f,.193f,.178f,oak);
        }
        for(int d:{-1,1}){
            block(v(0,d*.39,14.311),v(9.774,.189,.337),vermilion,.034);
            block(v(0,d*.39,14.657),v(9.14,.153,.251),oak,.023);
            for(int j=-3;j<=3;j++){
                block(v(j*1.283,d*.39,14.261),v(.161,.218,.431),brassRim,.017);
                ball(v(j*1.283,d*.529,14.311),.081,lit,9,5);
            }
        }
        for(int s:{-1,1}){
            V disk=v(s*3.269f,-.862f,13.141f);
            rod(disk,disk+Z*1.22f,.034f,rope,6);
            ball(disk,v(.418,.418,.583),vermilion,14,9);
            for(int j=-1;j<=1;j++)ring(disk+Z*(j*.241f),Z,j?.382f:.418f,.0155f,brassRim,16,5);
            rod(disk-Z*.582f,disk-Z*.819f,.046f,lit,8);
            block(disk-Z*.561f,v(.19,.19,.14),brassRim,.031f);
        }
    });
    // Tiled eaves curve up at the ends. A hand-painted destination board
    // is readable from the incoming basket and from the return street.
    art.crown=model([&]{
        auto roof=[](float x,float s){
            return v(x,s*1.421f,15.69f-.634f*fabsf(s)+.497f*powf(fabsf(x)/5.111f,4.f));
        };
        for(int s:{-1,1}){
            for(int k=0;k<24;k++){
                float a=5.111f*(k/12.f-1.f),b=a+5.111f/12.f;
                V l=roof(a,0),r=roof(b,0),u=roof(a,s),w=roof(b,s);
                quad(l,r,w,u,tile,Z);quad(l,u,w,r,oak,-Z);
                beam(u,w,.184,.227,leaf,.021f);
                rod(l,u,.0837f,steel(0x365e54,.791f),9,-1,true);
                rod(l,r,.137f,leaf,10,-1,true);
                ball(u,.106f,k%3?leaf:brassRim,9,5);
            }
            V q=v(0,s*.631f,14.193f);
            block(q,v(3.57,.213,1.034f),leaf,.054f);
            block(q+Y*.117f*s,v(3.41,.058f,.911f),vermilion,.016f);
            letteringPanel(q+Y*.155f*s,X*(-s*3.177f),Z*.718f,BusRoute,0xffe4a3);
            for(int a:{-1,1})for(int b:{-1,1})ball(q+v(a*1.592,s*.161,b*.383),.052,brassRim,7,4);
        }
    });
    art.deck=model([&]{
        cyl(-Z*.061f,3.214f,.176f,oak,48,.032f);
        for(int i=-10;i<=10;i++){
            float y=i*.297f,half=sqrtf(3.19f*3.19f-y*y);
            block(v(0,y,.021f),v(2*half,.287f,.067f),i%2?cane:yellow,.011f);
            for(int s:{-1,1})cyl(v(s*(half-.145f),y,.054f),.037f,.012f,hinge,7);
        }
        ring(Z*.056f,Z,3.148f,.052f,leaf,56,6);
        for(int j=0;j<18;j++){
            V orb=heading(tau*j/18.f)*3.016f+Z*.064f;
            ball(orb,.071f,j%3?brassRim:shine,10,5);
        }
    });
    art.lines=model([&]{
        for(int i=0;i<32;i++){
            V a=rail::cable(i/32.f),b=rail::cable((i+1)/32.f);
            rod(a,b,.061f,hinge,8);
            rod(a+Z*.031f,b+Z*.031f,.034f,brassRim,5);
            for(int s:{-1,1})rod(a+rail::right()*3.114f*s,b+rail::right()*3.114f*s,.031f,rope,5);
        }
        for(int k=0;k<rail::loads;k++){
            V root=rail::cable(rail::fraction(k));
            V u=rail::right()*3.176f;
            rod(root-u,root+u,.077f,cane,9,-1,true);
            for(int s:{-1,1}){
                V end=root+u*s;
                rod(end,end-Z*.311f,.033f,vermilion,7);
                ball(end-Z*.323f,.117f,lit,9,5);
                V hook=root+rail::right()*rail::order[k];
                rod(hook+rail::right()*(.174f*s),hook+rail::right()*(.339f*s),.092f,leaf,8,-1,true);
            }
        }
    });
    art.clasp=model([&]{
        block(-Z*.403f,v(.49,1.156,.211),vermilion,.061);
        for(int s:{-1,1}){
            block(v(s*.242,0,-.085),v(.077f,1.041f,.662f),leaf,.031f);
            for(int k:{-1,1})rod(v(0,k*.319,.188),v(s*.316,k*.319,.188),.051f,brassRim,9,-1,true);
        }
        ring(-Z*.617f,X,.168f,.036f,hinge,14,5);
    });
    art.pulley=model([&]{
        for(int s:{-1,1})ring(X*(.072f*s),X,.219f,.031f,brassRim,18,6);
        ring(O,X,.183f,.063f,hinge,19,6);
        for(int k=0;k<6;k++){
            float t=k*pi/3.f;
            rod(O,v(0,.179*cosf(t),.179*sinf(t)),.021f,k%3?brassRim:vermilion,6);
        }
        rod(-X*.096f,X*.096f,.052f,brassRim,11,-1,true);
    });
    art.link=model([&]{rod(-Z*.5f,Z*.5f,.026f,rope,7);});
    art.rope=model([&]{rod(-Z*.5f,Z*.5f,.039f,yellow,9);});

    art.pannier=model([&]{
        // A split-cane floor with broad, alternating warp and weft. Low
        // sides leave room for the front of the bird to peck through.
        cyl(-Z*.107f,2.513f,.193f,oak,36,.036f);
        for(int i=-8;i<=8;i++){
            float x=i*.29f;
            float y=sqrtf(6.275f-x*x);
            block(v(x,0,-.014f),v(.281,2*y,.071),i%2?yellow:cane,.018f);
        }
        for(int k=0;k<rimSteps;k++){
            float x=k*tau/rimSteps,y=(k+1)*tau/rimSteps;
            for(int j=0;j<6;j++){
                float z=.104f*j-.151f;
                float r=(k+j)%2?.018f:-.018f;
                V from=edge(x,z)+heading(pi*.5f-x)*r;
                V to=edge(y,z)-heading(pi*.5f-y)*r;
                beam(from,to,.072f,.092f,j==0?leaf:j==5?vermilion:(j+k)%3?cane:yellow,.008f);
            }
            rod(edge(x,-.191f),edge(x,.436f),.046f,oak,7,-1,true);
            rod(edge(x,.414f),edge(y,.414f),.076f,yellow,9);
            if(k%4==2){
                ball(edge(x,.427f),.093f,hinge,8,5);
                ring(edge(x,.528f),unit(xy(edge(x,0))),.143f,.026f,brassRim,12,6);
            }
        }
        for(int s:{-1,1}){
            V label=Y*(2.57f*s)+Z*.12f;
            block(label,v(1.413,.125,.57),leaf,.043f);
            block(label+Y*(.069f*s),v(1.328,.051,.462),vermilion,.018f);
            letteringPanel(label+Y*(.101f*s),X*(-s*1.118f),Z*.293f,SweetOrange,0xffe5a9);
        }
    });
    art.load=model([&]{
        // Each hanging net is filled with distinct fruits, with a drawstring,
        // a paper tag and four leaves caught beneath the copper clip.
        for(int j=0;j<3;j++){
            int n=j==0?3:j==1?6:4;
            for(int k=0;k<n;k++){
                float t=tau*k/n+j*.571f;
                V c=heading(t)*(j==1?.35f:.204f)+Z*((j-1)*.307f);
                ball(c,v(.242f,.226f,.211f),Mat((j+k)%2?0xff8519:0xffad23,Skin,.131f,.47f),11,7);
                rod(c+Z*.18f,c+Z*.237f,.022f,leaf,5);
            }
        }
        for(int j=0;j<12;j++){
            auto knot=[&](int i){
                float z=i*.211f-.536f;
                float w[]={.068f,.419f,.593f,.593f,.487f,.319f,.051f};
                return heading(tau*(j+(j%2?-.5f:.5f)*i)/12.f)*w[i]+Z*z;
            };
            for(int i=0;i<6;i++)rod(knot(i),knot(i+1),.014f,j%3?yellow:sail,5);
        }
        cyl(Z*.716f,.137f,.116f,vermilion,11,.009f);
        ring(Z*.846f,Y,.09f,.024f,brassRim,12,6);
        for(int k=0;k<4;k++){
            V d=heading(k*pi*.5f+.313f);
            blade(Z*.61f,d*.479f-Z*.09f,.128f,.031f,Mat(0x4a8d34,Leaf));
        }
    });
    art.spark=model([&]{
        ring(O,Z,.725f,.021f,shine,24,6);
        for(int k=0;k<6;k++)ball(heading(k*pi/3.f)*.719f,.049f,lit,7,4);
    });
    art.swoop=model([&]{
        for(int i=0;i<8;i++){
            float a=tau*i/8.f;
            at(rz(a),[&]{
                for(int j=0;j<5;j++){
                    float u=j*.113f,v0=u+.114f;
                    quad(heading(u)*.888f,heading(u),heading(v0),heading(v0)*.888f,lit,Z);
                }
                tri(heading(.284f)*.612f,heading(.141f)*.857f,heading(.427f)*.857f,shine,Z);
            });
        }
        ring(O,Z,1.077f,.023f,vermilion,40,5);
    });
    art.leaf=model([&]{
        for(int k=0;k<4;k++){
            V d=heading(k*pi*.5f)*.18f;
            rod(O,d,.047f,shine,6);
        }
    });
}


void Game::drawLine(Shot& shot)const{
    if(!afterBarrier()||!has(Body::Peafowl)||orchardRun||len2(p-rail::mill)>16641.f)return;
    const auto& a=scene->orchardLine;
    auto& live=shot.moving;
    float start=town[scene->rideID[int(Body::Peafowl)]].eaten;
    float finish=town[scene->busID].eaten;
    float unfold=start<0||treetopRun?1.f:smooth(.121f,1.227f,time-start);
    if(finish>=0&&!ropeRide())unfold*=1.f-smooth(.426f,1.834f,time-finish);
    if(finish<0&&!ropeRide())unfold*=1.f-smooth(6.71f,8.97f,size);
    if(unfold<.006f)return;
    const float az=rail::direction();
    V4 light={1,1,1,2.214f};
    M open=scale(v(1,1,unfold));
    M base=pose(rail::mill,az)*open,top=pose(rail::north-Z*2.23f,az+pi)*open;
    for(M station:{base,top}){
        live.add(a.trellis,station,light);
        live.add(a.crown,station,light);
    }
    live.add(a.deck,base);
    live.add(a.lines,open,light);
    if(unfold<.083f)return;
    auto tie=[&](V l,V r,int id){
        if(len2(l-r)>.0001f)live.add(id,open*along(l,r)*scale(v(1,1,len(l-r))),light);
    };
    float rest=line.released<0?7.f:time-line.released;
    float returning=smooth(.321f,3.731f,rest);
    float here=ropeRide()?line.progress:line.progress*(1-returning);
    V overhead=rail::cable(here);
    float slope=atanf((-2.23f-5.096f*(1-2*here))/rail::length());
    M trolley=pose(overhead,az)*rx(slope);
    live.add(a.clasp,open*trolley,light);
    for(int d:{-1,1})live.add(a.pulley,open*trolley*trans(v(0,d*.319f,.188f))*rx(-here*147.1f));
    V now=rail::mill+Z*.078f;
    float roll=0;
    if(ropeRide()){
        now=line.platform(time);roll=line.roll();
    }else if(line.released>=0&&rest<4.829f){
        float dt=rest,hang=1-smooth(3.713f,4.779f,dt);
        float sway=(line.offset*cosf(dt*3.232f)+.279f*line.swing*sinf(dt*3.232f))*expf(-dt*1.126f);
        now=mix(now,overhead-Z*rail::harness+rail::right()*sway+Z*(.092f*sway*sway),hang);
        roll=-.161f*sway*hang;
    }
    M carriage=pose(now,az)*ry(roll);
    live.add(a.pannier,open*carriage,light);
    for(int j:{2,10,18,26}){
        V root=pt(carriage,edge(j*tau/rimSteps,.628f));
        tie(root,overhead-Z*.778f,a.rope);
    }
    for(int k=0;k<rail::loads;k++){
        V hook=rail::cable(rail::fraction(k))+rail::right()*rail::order[k];
        V center=rail::crate(k,time);
        float phase=2.387f*time+k*2.51f;
        float lean=.078f*sinf(phase);
        float t=time-line.bitten[k];
        bool caught=line.bitten[k]>=0;
        if(!caught){
            // The lip of the passing basket bats an uncollected net aside.
            float passed=(here-rail::fraction(k))*rail::length();
            float touch=ropeRide()?smooth(-2.212f,.391f,passed)*(1-smooth(1.69f,5.81f,passed)):0;
            float side=rail::order[k]>=line.offset?1.f:-1.f;
            center+=rail::right()*(touch*2.166f*side)+Z*.827f*touch;
            lean+=touch*.627f*side;
            tie(hook,center+Z*.87f,a.link);
        }else{
            float length=3.23f*(1-smooth(.023f,.593f,t));
            if(length>.04f)tie(hook,hook+(rail::right()*(.333f*sinf(t*14.f))-Z)*length,a.link);
            if(t>.296f)continue;
            float f=smooth(.0f,.296f,t);
            center=mix(center,mouth(),f)+Z*(.446f*sinf(pi*f));lean+=f*1.631f;
        }
        float amount=caught?1-smooth(.081f,.296f,t):1.f;
        if(amount>.011f)live.add(a.load,open*pose(center,az+.137f*cosf(phase))*ry(lean)*scale(amount));
        if(ropeRide()&&!caught&&rail::fraction(k)-here>-.013f&&rail::fraction(k)-here<.254f){
            float close=fabsf(dotp(center-p,rail::right()));
            if(close<1.38f||time-line.zip<1.44f)
                live.add(a.spark,trans(center)*rx(.133f)*rz(.73f*time));
        }
    }
    if((ropeRide()&&time-line.aboard>rail::windup+.218f)||ropeAir()){
        V q=dropSpot();
        float pitch=descent(q.y);
        float radius=std::min(2.86f,.48f*size+.36f);
        live.add(a.swoop,trans(q)*rx(pitch)*rz(relaxed?0.f:-time*.718f)*scale(radius));
        if(available(scene->busID)&&closeness(scene->busID,q)<1.12f*size){
            live.add(a.leaf,trans(q+Z*.076f)*rx(pitch)*scale(2.73f));
        }
    }
}
}

