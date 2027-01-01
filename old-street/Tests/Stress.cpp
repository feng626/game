#include "Expedition.hpp"
#include "../Game/Mixer.hpp"
#include "../Game/Snapshot.hpp"
#include <cassert>
#include <cstdio>
using namespace alley;
static void check(const Game& g){
    assert(std::isfinite(g.p.x+g.p.y+g.p.z+g.size+g.velocity.x+g.velocity.y));
    assert(g.p.z>=ground(g.p.y)-.005f);
    assert(g.p.y>townSouth-.01f&&g.p.y<(g.win>=0?seaLimit:townNorth)+.01f);
    assert(fabsf(g.p.x)<(g.inBay()?seaWidth:townEast)+.01f);
    assert(!g.sky()||(g.has(Body::Seaplane)&&!g.grounded));
    assert(g.rings>=0&&g.rings<=3);
    assert(g.size>=.229f&&g.size<=scaleLimit+.001f&&g.debris.size()<=230);
    assert(g.keys>=0&&g.keys<=3&&g.has(g.body));
    assert(g.isBus()||g.streetTime<0);
    if(g.streetTime>=0&&!g.freeExit())fprintf(stderr,"Invalid exit %.4f at (%.3f %.3f %.3f), size %.3f, boards %d, side %.3f %d, dash %.2f, door %.2f, gallery %d, time %.2f, form %s\n",g.streetTime,g.p.x,g.p.y,g.p.z,g.size,g.fractured,g.inset.opened,g.inset.gap[0],g.dash,g.door,g.onGallery(),g.time,power(g.body).name);
    assert(g.streetTime<0||g.freeExit());
    assert(g.townCount==int(g.destroyed.size()));
    assert(std::isfinite(g.camera.eye.z+g.camera.forward.x+g.camera.forward.y));
    assert(std::abs(len(g.camera.forward)-1)<.005f);
    assert(std::abs(dotp(g.camera.up,g.camera.forward))<.002f);
    assert(std::abs(dotp(g.camera.right,g.camera.forward))<.002f);
}
int main(int argc,char** argv){
    Scene s;s.build();
    Random rng{5833};
    Shot sh;
    int total=0,backups=0;
    unsigned largest=0;
    Game simulated(s);Expedition inputs;inputs.cinematic=true;
    int phase=0;
    for(float t:{0.f,4.f,8.f,11.f,13.f,18.f,24.f,32.f,47.f,52.f,61.f,69.f,73.f,78.f,84.f,95.f,104.f,115.f,124.f,129.f,137.f,145.f,151.f,154.f,157.f,164.f,168.f,173.f,175.f,179.f,192.f}){
        while(simulated.time<t){
            simulated.step(inputs.input(simulated));simulated.cues.clear();check(simulated);
        }
        Game g(simulated);phase++;
        int iterations=argc>1?atoi(argv[1]):165;
        for(int j=0;j<iterations;j++){
            Input p;
            p.x=rng.integer(3)-1;p.y=rng.integer(3)-1;
            p.turn=rng.integer(3)-1;p.look=rng.integer(3)-1;
            p.sprint=rng.integer(2);p.bite=rng.integer(4)!=0;p.honk=rng.integer(12)==0;
            if(rng.integer(4)==0)g.rotateBody(rng.integer(2)?1:-1);
            if(rng.integer(7)==0)g.automatic=!g.automatic;
            if(g.completed()&&j%16==0)g.changeScale();
            g.camera.aspect=rng.rnd(.77,2.5);g.zoom=rng.rnd(.66,1.56);
            for(int i=0;i<81;i++){
                p.jump=rng.integer(48)==0;p.align=rng.integer(431)==0;
                int count=g.swallowed;
                g.step(p);check(g);total++;
                if(i==52){
                    g.compose(sh);
                    auto n=sh.moving.size()+sh.scenery.size()+s.fixed.size();
                    largest=std::max(largest,unsigned(n));
                    assert(sh.shadows.size()<=32&&n<maxInstances);
                    for(auto *list:{&sh.moving,&sh.scenery})for(auto& d:*list){
                        assert(d.mesh>=0&&d.mesh<int(s.meshes.size()));
                        for(auto& a:d.transform.columns)assert(std::isfinite(a.x+a.y+a.z+a.w));
                    }
                }
                assert(count<=g.swallowed);
                g.cues.clear();
            }
            if(j%22==3){
                auto state=snapshot(g);bool ok=resume(g,state);
                if(!ok)fprintf(stderr,"Invalid save at %.3f, %.2f m. %d towns %d carried\n",g.time,g.size,g.townCount,g.carried);
                assert(ok);backups++;
                check(g);
            }
        }
    }
    Mixer audio;audio.load("Assets");
    for(auto &t:audio.tracks)assert(t.frames.size()>128&&t.frames.size()%2==0);
    float samples[1024];float highest=0;
    audio.volume=.82f;audio.drive=1.314f;audio.wheelGain=.58f;
    for(int i=0;i<7250;i++){
        if(i%12==0)audio.push({Sound(i%int(Sound::OneShots)),.8f,rng.rnd(.65f,1.51f),.3f});
        if(i%121==0)audio.harbor=rng.rnd();
        if(i%302==0)for(int j=0;j<80;j++)audio.push({Sound(rng.integer(int(Sound::OneShots))),.91f,1.13f,.2f});
        audio.sample(samples,512);
        for(float a:samples){assert(std::isfinite(a)&&std::abs(a)<1);highest=std::max(highest,std::abs(a));}
    }
    assert(highest>.02f);
    printf("Stress passed. %d random steps starting from %d stages, %d reloads, peak %u objects per shot, %zu tracks, %d stereo frames, peak %.3f.\n",
       total,phase,backups,largest,audio.tracks.size(),7250*512,highest);
}
