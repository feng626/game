#include "Trials.hpp"
namespace alley {
void Models::paperSwift(){
    // A folded competition kite. Paint follows the crease, with a warm
    // paper underside that is visible when the marker banks overhead.
    Mat glaze(0x239990,Glaze,.62f,.57f),aqua(0x59d7c5,Glaze,.42f,.43f);
    Mat paper(0xffefc7,Chalk,.63f,.76f),red(0xe35736,Glaze,.47f,.49f);
    Mat edge(0xffcd54,Lamp),ink(0x1b4351,Glaze,.52f,.61f);
    auto fold=[&](V a,V b,V c,Mat face,Mat back){
        V n=unit(crossp(b-a,c-a));
        if(n.z<0)n=-n;
        tri(a,b,c,face,n);
        tri(c-n*.005f,b-n*.005f,a-n*.005f,back,-n);
    };
    swift=model([&]{
        V nose=v(0,.579f,.059f),keel=v(0,.093f,-.133f),ridge=v(0,.144f,.138f);
        V notch=v(0,-.236f,.053f);
        for(float s:{-1.f,1.f}){
            V cheek=v(.131f*s,.077f,.022f);
            V end=v(.193f*s,-.624f,.085f);
            tri(nose,cheek,ridge,s>0?aqua:glaze,unit(v(.51f*s,.3f,.72f)));
            tri(nose,cheek,keel,paper,unit(v(.7f*s,.2f,-.72f)));
            tri(notch,ridge,cheek,glaze,unit(v(.61f*s,-.33f,.7f)));
            tri(notch,keel,cheek,paper,unit(v(.63f*s,-.46f,-.74f)));
            V band=mix(cheek,end,.718f),tail=mix(notch,end,.67f);
            fold(cheek,notch,band,ink,glaze);fold(band,notch,tail,glaze,paper);
            fold(band,tail,end,red,red);
        }
        beam(nose,ridge,.029f,.019f,edge);
        beam(ridge,notch,.021f,.016f,edge);
    });
    for(int i=0;i<2;i++){
        float s=i?1.f:-1.f;
        swiftWing[i]=model([&]{
            V top=v(.035f*s,.341f,.069f),hinge=v(.052f*s,-.093f,.059f);
            V tip=v(.827f*s,-.211f,.107f),a=v(.398f*s,-.265f,-.022f);
            V inner=v(.183f*s,-.188f,.031f),belt=mix(top,tip,.72f),end=mix(a,tip,.456f);
            fold(top,hinge,inner,ink,paper);
            fold(top,inner,a,aqua,glaze);
            fold(top,a,belt,glaze,paper);
            fold(a,belt,end,paper,red);
            fold(end,belt,tip,red,paper);
            beam(top,tip,.021f,.017f,edge);
        });
    }
    streamer=model([&]{block(O,v(1,.42f,1),Mat(0x91ddc5,Lamp));});
}
namespace {
V wingPoint(const Pace::Mark& m){
    float height=.525f*m.size+.023f;
    return m.foot+Z*height;
}
}
void Trial::drawPace(const Game& g,Shot& out)const{
    if(!active()||!chase||finished||!started||!rival||rival->marks.empty()||ticks>rival->marks.back().tick+52)return;
    auto& art=*g.scene;
    auto head=rival->sample(ticks);
    V point=wingPoint(head);
    V past=point-wingPoint(rival->sample(ticks-12));
    V future=wingPoint(rival->sample(ticks+12))-point;
    V dir=len2(xy(past+future))>.0064f*head.size*head.size?unit(xy(past+future)):heading(head.yaw);
    float yaw=atan2f(dir.x,dir.y);
    float tilt=clamp(dotp(crossp(unit(xy(past)),unit(xy(future))),Z),-.42f,.42f);
    float scaleOf=clamp(head.size,.133f,49.f);
    float range=len(point-g.camera.eye);
    if(dotp(point-g.camera.eye,g.camera.forward)<.149f*scaleOf||range>g.camera.farZ)return;
    float clear=smooth(.145f,.745f,len(point-wingPoint({0,0,g.p,g.yaw,g.size}))/scaleOf);
    float end=1-smooth(0,52.f,float(ticks-rival->marks.back().tick));
    float span=std::min(.47f*scaleOf,.14f*range)*end*smooth(.164f,.827f,range/scaleOf);
    if(span<.005f)return;
    // At a tie the bird lifts above the player instead of hiding the jaw.
    point+=Z*((1-clear)*scaleOf*.438f);
    const float clock=ticks/120.f;
    if(!g.relaxed)point.z+=span*.138f*sinf(6.84f*clock);
    M root=pose(point,yaw)*ry(g.relaxed?0.f:tilt)*scale(span);
    out.moving.add(art.swift,root);
    float flap=g.relaxed?-.212f:-.247f-.321f*sinf(14.19f*clock);
    for(int i=0;i<2;i++)out.moving.add(art.swiftWing[i],root*ry((i?1:-1)*flap));
    V tail=pt(root,v(0,-.239f,.066f));
    for(int i=0;i<6&&ticks>(i+1)*9;i++){
        auto prior=rival->sample(ticks-(i+1)*9);
        V q=wingPoint(prior);
        float r=span*(.042f-.0047f*i);
        float length=len(q-tail);
        if(length>scaleOf*.79f)break;
        if(length>r&&clear>.25f){
            // Six short dashes show where it came from. No ribbon bridges
            // a teleporter, a retry, or the player's own occupied space.
            if(len2(q-g.p)>.313f*scaleOf*scaleOf)
                out.moving.add(art.streamer,along(tail,q)*scale(v(r,r,length*.743f)),
                    {1,.95f-.071f*i,.68f-.057f*i,1.75f});
        }
        tail=q;
    }
}
}
