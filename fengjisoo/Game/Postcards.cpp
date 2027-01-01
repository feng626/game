#include "Showcase.hpp"
#include "Grove.hpp"
#include "Trials.hpp"

namespace alley {
Shot portraitFrame(Game& model,Body b,float aspect){
    const Scene& scene=*model.scene;
    model.size=1;model.time=1.78f;model.wheelSpin=0;model.steer=0;
    Shot sh;sh.shop=0;sh.focus=v(0,11);sh.length=1;sh.time=3.84;sh.exposure=1.06;
    auto& cam=sh.cam;cam.nearZ=.016f;cam.aspect=aspect;
    cam.tangent=.204;
    model.body=b;
    model.drawActor(sh,b,trans(sh.focus),b==Body::Coach?.84:b==Body::Workshop?.09:.35f);
    cam.angle((b==Body::Dragon||b==Body::Arch||b==Body::Liner||b==Body::Coach)?-2.112f:b==Body::Candy?-2.83f:b==Body::Ferris?-1.971f:b==Body::Goldfish?-2.129f:-2.389f,
              b==Body::Clock||b==Body::Pavilion?-.307f:b==Body::Case?-.537f:-.324f);
    Bounds box;
    std::vector<V> projected;
    for(auto& d:sh.moving){
        auto& part=scene.meshes[d.mesh];
        for(uint32_t j=0;j<part.count;j+=3){
            auto q=scene.vertices[scene.indices[part.start+j]].p;
            V a=pt(d.transform,v(q.x,q.y,q.z))-sh.focus;
            V t=v(dotp(a,cam.right),dotp(a,cam.up),dotp(a,cam.forward));
            box.add(t);projected.push_back(t);
        }
    }
    if(projected.empty())return sh;
    V target=box.center();float distance=0;
    auto fit=[&]{
        float size=0;
        for(V t:projected){
            V span=t-target;
            size=std::max(size,std::max(fabsf(span.x)/cam.aspect,fabsf(span.y))/(cam.tangent*.836f)-span.z);
        }
        return size;
    };
    for(int k=0;k<3;k++){
        distance=fit();
        Bounds bounds;
        for(V t:projected){
            V d=t-target;bounds.add(xy(d)*distance/(d.z+distance));
        }
        target+=bounds.center();
    }
    cam.eye=sh.focus+cam.right*target.x+cam.up*target.y+cam.forward*(target.z-distance);
    sh.contact(sh.focus,.449);
    sh.backdrop=Backdrop::Print;
    sh.scenery.add(scene.portraitGround,trans(sh.focus));
    return sh;
}
static Shot plate(V eye,V aim,float width,float tangent,float time){
    Shot art;
    art.length=width;art.cam.eye=eye;art.cam.tangent=tangent;
    art.cam.nearZ=.028f;art.cam.farZ=477;
    V n=aim-eye;
    art.cam.angle(atan2f(n.x,n.y),atan2f(n.z,len(xy(n))));
    art.focus=aim;art.time=time;art.shop=0;art.exposure=1.07f;
    return art;
}
Shot homePostcard(const Scene& m){
    V q=v(0,611,waterZ);
    Shot page=plate(q+v(72.2f,79.4f,10.3f),q+v(4.6f,4.4f,21.f),52.f,.294f,14.21f);
    page.cam.nearZ=.431f;
    page.scenery.add(m.wake,pose(q+Z*.16f,.071f)*scale(v(56,61,1)));
    m.drawRig(page.moving,Body::ClipperShip,pose(q,.071f),.792f,-.26f,0,page.time,true);
    m.drawRig(page.moving,Body::Ferris,pose(q+v(13.9,-62,0),-.784f)*scale(.72f),0,0,0,page.time,false);
    m.drawRig(page.moving,Body::Swan,pose(q+v(-19,25,0),2.81f)*scale(.359f),0,0,0,page.time,false);
    Random wind{3521};
    for(int i=0;i<36;i++){
        float t=wind.rnd(.0f,.84f);
        V splash=q+v((.171f+.263f*t)*(i%2?-1:1),.366f-.48f*t,wind.rnd(.014f,.097f)*sinf(pi*t))*52.f;
        page.moving.add(m.foam,trans(splash)*scale(wind.rnd(.431f,2.33f)*(1-t)));
    }
    page.lightingKey=uint64_t(7)<<53;
    return page;
}
Shot sodaPostcard(const Scene& m){
    Game hero(m);
    hero.time=3.66f;hero.p=v(3.625f,-2.22f);
    hero.yaw=2.073f;hero.size=.395f;hero.biting=.083f;
    hero.soda.lifted=hero.soda.entered=.1f;
    Shot page=plate(v(2.798f,-2.62f,.508f),v(4.179f,-2.673f,.226f),.444f,.633f,hero.time);
    page.lightingKey=uint64_t(11)<<53;
    hero.camera=page.cam;
    page.focus=hero.p;page.shop=1;page.biteLight.z=2;
    hero.soda.ball.p.y=-2.882f;
    hero.drawSoda(page);hero.drawPlayer(page);
    page.contact(hero.p,.182f);
    return page;
}
Shot roofPostcard(const Scene& m){
    Game hero(m);
    trialStart(hero,RoofDash,{});
    hero.biting=.087f;hero.yaw=2.602f;
    // This posed start card has no first movement step to settle the
    // four axles onto the hill. Resolve the same grade as Motion.
    hero.tilt=atanf(tanf(descent(hero.p.y))*cosf(hero.yaw));
    hero.camera.eye=hero.p+v(-2.441f,-11.61f,5.04f);
    hero.camera.angle(.199f,-.187f);
    hero.camera.tangent=.412f;
    Shot page;hero.compose(page);
    page.subjectCount=0;
    page.lightingKey=uint64_t(12)<<53;
    return page;
}
Shot cinemaPostcard(const Scene& m){
    Game hero(m);
    hero.movie.upstairs=true;hero.movie.level=1;
    hero.p=v(-.512f,-3.761f,cinema::deck);
    hero.yaw=2.647f;hero.body=Body::Toy;hero.size=.548f;hero.busTime=0;
    hero.time=3.71f;hero.biting=.079f;
    for(float& t:hero.movie.collected)t=1;
    Shot page=plate(v(-.297f,-4.927f,2.277f),v(-.531f,-3.336f,1.994f),.498f,.39f,hero.time);
    hero.camera=page.cam;
    page.focus=hero.p;page.shop=1;page.projection={0,1,0,1};page.reelCount=3;
    page.lightingKey=uint64_t(7)<<53;
    hero.drawCinema(page);
    hero.drawPlayer(page);
    return page;
}
Shot orchardPostcard(const Scene& m){
    using namespace grove;
    V stage=hub+v(0,6.19,.07);
    Shot page=plate(stage+v(3.15,8.98,4.243),stage+v(-.81,-.421,1.683),4.44f,.326f,4.361f);
    page.scenery=m.hedgerows;
    auto hero=[&](Body b,V pos,float yaw,float scale0=1,bool alive=false){
        m.drawRig(page.moving,b,pose(pos,yaw)*scale(scale0),.331f,0,2.194f,page.time,alive);
    };
    for(auto& s:m.sites)if(garden(s.kind)&&s.group<0&&len2(s.base-hub)<729&&s.base.y<2&&fabsf(s.base.x-hub.x)>4.7f){
        if(s.moving()||(s.kind==K::TeaRow&&s.base.y>0))continue;
        hero(goods(s.kind).form,s.base,s.yaw,s.scale);
    }
    page.moving.add(m.spillway,trans(hub));
    hero(Body::BucketWheel,hub-X*2.28f,.36f,1.34f);
    hero(Body::Pinwheel,stage+v(3.27,-2.98),-.32f,1.35f);
    hero(Body::Peafowl,stage,.042f,1,true);
    for(int sign:{-1,1}){
        hero(Body::OrangeTree,stage+v(sign*5.51,-.67f),.411f*sign,1.13f);
        hero(Body::Honeybee,stage+v(2.37f*sign,1.31f,1.86f-.46f*sign),-.81f*sign,.968f,true);
        for(int j=0;j<5;j++)page.moving.add(m.blossoms,trans(stage+v(sign*(2.91f+.62f*j),1.53f-sinf(j*1.1f),0))*rz(j));
        hero(Body::Mandarin,stage+v(2.28f*sign,2.02f),-.31f*sign,.846);
    }
    page.contact(stage,1.93f);
    page.lightingKey=uint64_t(4)<<53;
    return page;
}
Shot ferryPostcard(const Scene& m){
    V river=v(16,136,waterZ);
    Shot page=plate(river+v(11.83f,16.1f,5.13f),river+Z*3.26f,9.1f,.266f,22.713f);
    page.dusk=1;page.exposure=1.21f;
    for(int i=0;i<3;i++){
        V q=river+page.cam.right*(i==0?1.77f:i==1?-6.7f:7.44f)+Z*(i==0?2.62f:1.65f)-Y*(i==0?0:6.12f);
        float unit=i==0?5.917f:3.882f;
        M frame=pose(q,i==0?-.47f:1.29f)*rx(i==0?.17f:.036f)*ry(i==0?-.09f:.092f)*scale(unit);
        page.moving.add(m.nightFish,frame);
        page.moving.add(m.fishTail,frame*trans(v(0,-.55,.071))*rz(.39f));
        page.moving.add(m.halo,trans(xy(q)+Z*(waterZ+.18f))*scale(unit*.79f));
        page.lights[i]=w4(q+v(2,1,2),unit*3.f);
        V center=river+page.cam.right*((i-1)*21.f)+page.cam.forward*(28.f+i*13.f)+Z*(8.49f+i*9.0f);
        page.moving.add(m.glowTrail[i],trans(center)*scale(11.f+.94f*i));
    }
    for(int i=0;i<20;i++){
        float a=i*2.39996323f;
        V q=river+page.cam.right*(15.72f*cosf(a))+page.cam.forward*(15+4*sinf(a))+Z*(6.6f+4.72f*sinf(3.1f*a));
        page.moving.add(m.nightLamp,trans(q)*ry(.08f*sinf(a))*scale(2.41f+.741f*cosf(6*a)));
    }
    auto& arch=m.sites[m.archID];
    if(arch.group>=0)for(auto& d:m.groups[arch.group])page.scenery.push_back(d);
    else if(arch.nearID>=0)page.scenery.add(arch.nearID,pose(arch.base,arch.yaw)*scale(arch.scale));
    page.lightingKey=uint64_t(5)<<53;
    return page;
}
}

namespace alley {
Shot canopyPostcard(const Scene& m){
    // Pose the TV at the window. Only the preview is staged; the same
    // meshes, poster printing and canvas rig are used in the run.
    Game actor(m);
    actor.time=4.26f;actor.movie.film=1.14f;actor.movie.level=1.f;
    for(float& t:actor.movie.collected)t=1.14f;
    actor.chute.rip=4.031f;actor.chute.cast=4.151f;
    actor.chute.origin=marquee::x+.04f;
    actor.p=v(-1.391f,.557f,1.623f);
    actor.body=actor.prior=Body::Telly;actor.size=.571f;actor.yaw=.287f;
    actor.busTime=3.f;actor.morphed=1.f;actor.biting=.088f;actor.bank=.182f;
    Shot page=plate(v(-.346f,2.599f,2.219f),v(-1.516f,.316f,1.831f),.526f,.357f,actor.time);
    actor.camera=page.cam;page.shop=1;page.focus=actor.p;page.reelCount=3;
    page.lightingKey=uint64_t(11)<<53;
    actor.drawMarquee(page);
    actor.drawCinema(page);
    actor.drawPlayer(page);
    return page;
}
}

namespace alley {
Shot treetopPostcard(const Scene& scene){
    Game bird(scene);
    bird.time=18.78f;bird.body=bird.prior=Body::Peafowl;
    bird.streetTime=bird.busTime=bird.firstGate=bird.finishedTime=0;
    bird.unlocked.set(int(bird.body));bird.treetopRun=true;
    bird.size=3.812f;bird.yaw=citrus::direction()+.111f;
    bird.line.aboard=15;bird.line.progress=.389f;bird.line.offset=1.192f;
    bird.line.bitten[0]=bird.line.bitten[1]=14;
    bird.p=bird.line.platform(bird.time);
    bird.bank=bird.line.roll();bird.biting=.064f;
    V q=bird.p+citrus::forward()*.593f+Z*1.997f;
    Shot page=plate(q+citrus::right()*8.8f+citrus::forward()*8.66f+Z*1.21f,q,4.72f,.324f,bird.time);
    bird.camera=page.cam;bird.drawLine(page);bird.drawPlayer(page);
    page.lightingKey=uint64_t(8)<<53;
    return page;
}
}
