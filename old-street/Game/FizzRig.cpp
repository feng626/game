#include "Play.hpp"

namespace alley {
namespace {
// A bottle-cap thrower clipped to the right sill. The fittings are in
// fractions of a body length, not in the modelling units of any one car.
// Leave the roof free for the lion, winding key, carp and film projector.
struct Fitting {
    float side,railZ,axis,height,diameter,back,front;
};
constexpr Fitting rigSeats[]={
    {.208f,.068f,.285f,.163f,.956f,-.152f,.129f}, // folded tin
    {.201f,.106f,.288f,.192f,1.f,-.108f,.118f},   // toy, between axles
    {.164f,.111f,.235f,.182f,.851f,-.132f,.111f}  // 07, under the belt line
};
constexpr float lip=.529f;
int rigSlot(Body form){
    return form==Body::Case?0:form==Body::Toy?1:form==Body::Coach?2:-1;
}
V outlet(const Game& g,const Fitting& f){
    // The bore is stabilised. Lean with the road, independently of the
    // visual jaw thrust, bob, pressure, camera and reduced-motion controls.
    M frame=pose(g.p,g.yaw)*ry(g.bank)*rx(g.tilt+g.shore.tilt);
    V tip=pt(frame,v(f.axis,lip,f.height)*g.size);
    tip.z=std::max(tip.z,ground(tip.y)+fizz::shotRadius(g.size)+.003f);
    return tip;
}

const Mat enamel=Mat(0x146d65,Enamel,.28f,.39f,.22f).edge(.13f);
const Mat jade=Mat(0x24423e,Enamel,.21f,.49f,.18f);
const Mat orange=Mat(0xc9471e,BoltPaint,.31f,.40f,.19f);
const Mat gilt=brass(0xe8ac58),oldGold=steel(0x945528,.47f);
const Mat nickel=steel(0xd4d0b7,.33f),seal=tire(0x302124);
const Mat paper=Mat(0xffedc0,Glaze,.26f,.54f,.04f);
const Mat sodaGlass=Mat(0x70d7bf,Glass,1.f,.21f,.04f);

void mount(Builder& b,const Fitting& f){
    float z=f.height-.036f*f.diameter;
    for(float y:{f.back,f.front}){
        V foot=v(f.side+.004f,y,f.railZ);
        V saddle=v(f.axis,y<0.f?-.159f*f.diameter:-.012f,z);
        b.block(foot,v(.020f,.071f,.048f),jade,.004f);
        b.beam(foot,saddle,.026f,.029f,oldGold,.002f,Y);
        for(int d:{-1,1}){
            V bolt=foot+Y*(d*.024f);
            b.rod(bolt+X*.008f,bolt+X*.015f,.0062f,gilt,6,-1,true);
        }
    }
    b.block(v(f.axis,-.084f*f.diameter,z),
            v(.053f,.204f,.016f)*f.diameter,enamel,.004f);
}

// A rolled bottle cap. The little facets belong to a single continuous
// sheet. Both ends share their rings with the adjacent turned fittings.
void crown(Builder& b,float z,float h,float r,float hole){
    auto corner=[&](int j,bool front){
        float radius=front?r*.91f:r*(j%2?.895f:1.f);
        return across(-tau*(j%24)/24.f)*radius+Z*(z+(front?h:0.f));
    };
    for(int j=0;j<24;++j){
        V p=corner(j,false),q=corner(j+1,false);
        V a=corner(j,true),c=corner(j+1,true);
        V l=across(-tau*j/24.f)*hole,u=across(-tau*((j+1)%24)/24.f)*hole;
        b.quad(p,q,c,a,j%2?gilt:oldGold);
        b.quad(a,c,u+Z*(z+h),l+Z*(z+h),gilt,Z);
        b.quad(q,p,l+Z*z,u+Z*z,oldGold,-Z);
    }
}

M pressureDial(){
    // Face the driver, tipped up to be readable from over the shoulder.
    return trans(v(0,-.238f,.049f))*rx(1.185f);
}
constexpr float dialArc=2.136f;
void manometer(Builder& b){
    b.rod(v(0,-.182f,.014f),v(0,-.230f,.039f),.019f,oldGold,10);
    b.at(pressureDial(),[&]{
        b.spin(O,{{0,-.019f},{.036f,-.019f},{.044f,-.012f},{.044f,.002f}},jade,16);
        crown(b,-.010f,.016f,.056f,.042f);
        b.spin(O,{{.042f,.006f},{.039f,.003f}},seal,24);
        for(int i=0;i<24;++i){
            V c=Z*.003f;
            b.tri(c,c+across(-tau*i/24.f)*.039f,
                  c+across(-tau*((i+1)%24)/24.f)*.039f,paper,Z);
        }
        // A turquoise ready sector and seven broad divisions survive the
        // chase scale. No digits or text compete with the winding dial.
        for(int j=0;j<4;++j){
            float a=dialArc-.586f+.152f*j;
            V p=heading(a),q=heading(a+.152f),z=Z*.0041f;
            b.quad(p*.026f+z,q*.026f+z,q*.037f+z,p*.037f+z,enamel,Z);
        }
        for(int j=0;j<=6;++j){
            float a=dialArc*(j/3.f-1.f);
            V p=heading(a),r=across(a)*(j%3?.0018f:.0026f),z=Z*.0051f;
            V u=p*(j%3?.0255f:.021f)+z,t=p*.035f+z;
            b.quad(u-r,u+r,t+r,t-r,seal,Z);
        }
    });
}

// Sweep one tube through the bend. The straight ends enter the two
// compression nuts vertically, with no row of balls along the curve.
void siphon(Builder& b){
    constexpr int segments=10,sides=7;
    uint32_t first=uint32_t(b.vertices.size());
    for(int i=0;i<=segments+2;++i){
        float a=pi*std::max(0,std::min(i-1,segments))/segments;
        V center=v(0,-.040f-.065f*cosf(a),.139f+.039f*sinf(a));
        if(i==0)center.z=.123f;
        if(i==segments+2)center.z=.031f;
        V tangent=unit(v(0,.065f*sinf(a),.039f*cosf(a)));
        V up=crossp(tangent,X);
        for(int j=0;j<sides;++j){
            float angle=tau*j/sides;
            V n=X*cosf(angle)+up*sinf(angle);
            b.vertex(center+n*.0091f,n,uv(.014f*i,.008f*j),gilt);
        }
        if(!i)continue;
        auto p=uint32_t(first+(i-1)*sides);
        for(int j=0;j<sides;++j){
            int k=(j+1)%sides;
            b.quadI(p+j,p+k,p+k+sides,p+j+sides);
        }
    }
    b.rod(v(0,.025f,.033f),v(0,.025f,.058f),.0151f,oldGold,6,-1,true);
}

constexpr float pumpY=-.105f;
void reservoir(Builder& b){
    b.at(rx(-.5f*pi),[&]{
        b.spin(O,{{0,-.207f},{.029f,-.207f},{.038f,-.194f},{.038f,-.176f}},oldGold,12);
        b.spin(O,{{.038f,-.176f},{.040f,-.168f},{.040f,-.039f},{.036f,-.015f}},enamel,12);
        for(float y:{-.165f,-.055f})
            b.spin(Z*y,{{.039f,-.007f},{.044f,-.004f},{.044f,.004f},{.039f,.007f}},gilt,12);
    });
    // A knuckle carries the telescopic guide. The short elbow seats on
    // its fixed half, so that the pipe does not flex with the moving barrel.
    b.ball(O,.047f,jade,12,6);
    b.rod(-X*.049f,X*.049f,.016f,gilt,8,-1,true);
    b.at(Y*pumpY,[&]{
        b.spin(O,{{.028f,.023f},{.038f,.039f},{.038f,.047f},{.019f,.047f}},nickel,12);
        // Open sight glass between two tie-rods. Keep the piston readable
        // through the open sectors also on the low-power opaque pass.
        for(int d:{-1,1}){
            V x=X*(d*.032f);
            b.rod(x+Z*.044f,x+Z*.121f,.0041f,gilt,6);
            for(int j=-2;j<2;++j){
                V p=across(-.302f*j)*(.029f*d),q=across(-.302f*(j+1))*(.029f*d);
                b.quad(p+Z*.047f,q+Z*.047f,q+Z*.118f,p+Z*.118f,sodaGlass,unit(p+q));
            }
        }
        // Keep the opening smaller than the apothem of the seven-sided
        // tube so the lip still meets it between the corners.
        b.spin(O,{{.0f,.117f},{.038f,.117f},{.038f,.126f},{.02f,.131f},{.0078f,.131f}},orange,12);
    });
    siphon(b);
    manometer(b);
}

void barrelGuide(Builder& b){
    b.at(rx(-.5f*pi),[&]{
        b.spin(O,{{.035f,.008f},{.035f,.043f},{.038f,.047f},{.038f,.074f}},oldGold,12);
        b.spin(O,{{.038f,.074f},{.034f,.08f},{.034f,.249f},{.037f,.255f}},enamel,12);
        b.spin(O,{{.037f,.255f},{.037f,.279f},{.034f,.285f},{.030f,.285f}},gilt,12);
        b.spin(O,{{.030f,.285f},{.030f,.294f},{.026f,.294f},{.026f,.264f}},seal,12);
    });
    // A single broad enamel inlay, visible along the top of the guide.
    b.block(v(0,.166f,.0335f),v(.014f,.126f,.003f),paper);
}

void throwingCup(Builder& b){
    // Local origin is the outer lip. The marble sits *against* this
    // concave crown. It need not pass through the narrow piston rod.
    b.at(rx(-.5f*pi),[&]{
        b.spin(O,{{.025f,-.337f},{.025f,-.074f},{.036f,-.064f}},nickel,12);
        b.spin(O,{{.036f,-.064f},{.039f,-.039f},{.048f,-.022f},{.048f,-.018f}},orange,12);
        crown(b,-.018f,.018f,.053f,.040f);
        b.spin(O,{{.040f,0},{.034f,-.007f},{.027f,-.011f}},jade,24);
        // Share the 24-sided inner rim with the upper enamel bevel. With
        // twelve sides the lip leaves little crescents of sky in the cup.
        b.spin(O,{{.027f,-.011f},{.024f,-.018f},{0,-.023f}},seal,24);
    });
}

void bubbleFilm(Builder& b){
    // The centre is open. Scene colour really shows through the bubble,
    // with no reliance on object opacity (vertex alpha stores occlusion).
    b.spin(O,{{.81f,-.411f},{1,0},{.87f,.47f},{.75f,.612f}},sodaGlass,12);
    auto arc=[&](float start,float step,Mat mat){
        for(int i=0;i<3;++i){
            V p=heading(start+i*step),q=heading(start+(i+1)*step);
            b.quad(.697f*p+Z*.733f,.697f*q+Z*.733f,.911f*q+Z*.50f,.911f*p+Z*.50f,mat);
        }
    };
    arc(-1.12f,.255f,Mat(0xe9fff1,Lamp));
    arc(2.14f,.177f,Mat(0xffdc83,Glaze,.21f,.31f));
}
}

void Scene::fizzRig(){
    auto& kit=fizzRigArt;
    for(int i=0;i<3;++i)kit.bracket[i]=model([&]{mount(*this,rigSeats[i]);});
    kit.receiver=model([&]{reservoir(*this);});
    kit.guide=model([&]{barrelGuide(*this);});
    kit.sleeve=model([&]{throwingCup(*this);});
    kit.piston=model([&]{
        spin(O,{{.012f,-.070f},{.012f,-.008f},{.025f,-.008f}},nickel,10);
        spin(O,{{.025f,-.008f},{.025f,.003f},{.021f,.008f},{0,.008f}},orange,10);
        spin(O,{{.025f,-.006f},{.026f,-.005f},{.026f,-.002f},{.025f,-.001f}},gilt,10);
    });
    kit.needle=model([&]{
        V a=v(-.004f,-.01f,.008f),b=v(.004f,-.01f,.008f),c=v(0,.034f,.008f);
        V d=v(0,.004f,.011f);
        tri(a,b,d,oldGold);
        tri(b,c,d,orange);tri(c,a,d,orange.tint(.74f));
        cyl(Z*.011f,.0055f,.005f,jade,8);
    });
    kit.bubble=model([&]{bubbleFilm(*this);});
}

V Game::fizzMuzzle()const{
    int slot=rigSlot(body);
    if(slot<0||!fizzMounted())return mouth()+heading(yaw)*(.081f*size);
    float radius=soda.fired==time?soda.shot.radius:fizz::shotRadius(size);
    return outlet(*this,rigSeats[slot])+heading(yaw)*(.88f*radius);
}

void Game::drawFizzRig(Shot& out)const{
    if(!fizzMounted()||out.backdrop!=Backdrop::Town)return;
    // An interrupted manual page can still show the previous shell.
    // Keep its bracket until the same instant that drawPlayer exchanges it.
    bool retained=hasMotion&&prior!=body&&morphed>=0.f&&shellChange<0.f&&time-morphed<=.16f;
    int slot=rigSlot(retained?prior:body);
    if(slot<0)return;
    const auto& s=*scene;
    const auto& fit=rigSeats[slot];
    const auto& kit=s.fizzRigArt;
    auto& list=out.moving;

    // Only look at this actor, before the rest of the world is emitted.
    // Reading the lower body also picks up the case's planted edge, the
    // toy springs and the 07 suspension. Never attach to the opening lid.
    const Rig& bus=s.rig[int(Body::Coach)];
    int carrier=slot==0?s.bottom:slot==1?s.lowerCoach:bus.base;
    float length=slot==0?playerLength:slot==1?busLength:bus.length;
    if(carrier<0||kit.receiver<0)return;
    // The incoming body is submitted last. A workshop in the outgoing
    // slot can itself carry a miniature 07 on its rear railway. Never
    // mount the cannon on that souvenir, even if the swap is interrupted.
    auto first=size_t(std::max(0,out.subjectStart)),i=list.size();
    while(i>first&&list[i-1].mesh!=carrier)--i;
    if(i<=first)return;
    M chassis=list[i-1].transform*scale(length);
    float span=len(vec(chassis,Y));
    if(span<.19f*size)return;

    float installed=std::max(morphed,slot==1?busTime:-10.f);
    bool ownShot=soda.fired>=soda.unlocked&&soda.fired<=time&&
                 (retained?soda.fired<morphed:soda.fired>=installed);
    float since=ownShot?time-soda.fired:10.f;
    float pressure=clamp(fizzPressure());
    float deploy=retained||prior==body?1.f:smooth(.16f,.412f,time-installed);
    float engage=ownShot?1.f:smooth(.0f,.282f,time-soda.unlocked)*deploy;
    engage*=smooth(.19f,.54f,span/size);
    if(engage<=.018f)return;

    // Clamp the feet to the panel first. The brass accumulator and the
    // piston deploy outwards from the sill, clear of the moving jaw.
    V seat=v(fit.side,0,fit.railZ);
    M rack=chassis*trans(seat)*scale(engage)*trans(-seat);
    M boiler=rack*trans(v(fit.axis,0,fit.height))*scale(fit.diameter);
    list.add(kit.bracket[slot],rack);
    list.add(kit.receiver,boiler);
    float reading=pressure;
    if(!relaxed&&since<.144f){
        // The hand falls against its stop and rebounds once. No lingering
        // false "ready" after the cup fires or on another body.
        float flick=smooth(.064f,.091f,since)*(1.f-smooth(.091f,.144f,since));
        reading=std::max(pressure,1.f-smooth(.0f,.064f,since))+.039f*flick;
    }
    float needleAngle=dialArc*(1.f-2.f*reading);
    list.add(kit.needle,boiler*pressureDial()*rz(needleAngle));

    // The needle reads the reservoir. The mass of the plunger carries it
    // through the pressure drop, then the polished shaft disappears into
    // its own cylinder. An empty cylinder does not produce a firing pulse.
    float vent=1.f-smooth(.008f,.174f,since);
    float fill=std::max(pressure,vent);
    float hammer=relaxed?0.f:smooth(.0f,.048f,since)*(1.f-smooth(.048f,.117f,since));
    float spring=relaxed?0.f:smooth(.119f,.181f,since)*(1.f-smooth(.181f,.281f,since));
    float rise=.056f+.050f*fill-.007f*hammer+.005f*spring;
    list.add(kit.piston,boiler*trans(v(0,pumpY,rise)));

    // A ball joint lets the visible muzzle track the simulation even as
    // the player bobs. The two hard tubes slide into one another. Neither
    // their wall thickness nor the shape of the crown changes on recoil.
    V start=pt(boiler),delta=outlet(*this,fit)-start;
    V axis=unit(mix(unit(vec(rack,Y)),unit(delta),engage));
    V right=unit(crossp(axis,vec(rack,Z))),up=crossp(right,axis);
    float axial=span*engage,radial=axial*fit.diameter;
    M bearing=basis(right*radial,axis*axial,up*radial,start);
    float full=clamp(len(delta)/axial,.382f,.611f);
    if(hammer>0.f||spring>0.f)bearing=bearing*rx(.021f*hammer-.009f*spring);
    float extension=mix(.379f,full,smooth(.175f,1.f,fill)*engage);
    extension=std::max(.373f,extension-.064f*hammer+.014f*spring);
    M cup=bearing*trans(Y*extension);
    list.add(kit.guide,bearing);
    list.add(kit.sleeve,cup);

    // The new pearl condenses inside the recess during the final quarter
    // of the fill. Leave the marble's full diameter to drawSoda on release:
    // a permanently projected ball would cover the street beside the teeth.
    float loaded=smooth(.72f,.963f,pressure);
    if(loaded>.012f){
        // A late return to the toy can put it on the scale of a ferry.
        // The pearl still sits on the seat and never exceeds the shot.
        float radius=std::min(.032f*radial,fizz::shotRadius(size))*loaded;
        V bead=pt(cup)+axis*(.85f*radius-.022f*axial);
        list.add(s.sodaArt.round,trans(bead)*scale(radius));
    }

    // No per-particle simulation or random stream. Face the real open
    // centre of the film to the camera and keep all bubbles on this side.
    auto foam=[&](V at,float radius){
        if(radius<.001f*size)return;
        M sheet=basis(camera.right,camera.up,-camera.forward,at);
        list.add(kit.bubble,sheet*scale(radius));
    };
    if(pressure>.05f){
        float height=relaxed?.104f:.066f+.062f*pressure;
        float grow=smooth(.05f,.13f,pressure);
        foam(pt(boiler,v(0,-.041f,height)),radial*(.008f+.011f*pressure)*grow);
    }
    if(!relaxed&&since<.364f&&soda.shot.pop!=soda.fired){
        for(int j=0;j<2;++j){
            float u=(since-.043f*j)/.319f;
            if(u<=0.f||u>=1.f)continue;
            V offset=v(j?.028f:-.014f,.034f+.141f*u,.036f+.148f*u-.031f*u*u);
            foam(pt(bearing,Y*full+offset),radial*(j?.016f:.024f)*sinf(pi*u));
        }
    }
}
}
