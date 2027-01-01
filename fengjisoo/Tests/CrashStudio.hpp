#pragma once
#include "../MacPlayer/Renderer.hpp"
#include "../Game/Play.hpp"
namespace alley {
// Inspect the same meshes and bite code used in play, under controlled light and camera.
static int inspectBites(NSString *dir,Scene& s,Renderer& renderer){
    s.fixed.clear();s.still(s.portraitGround,trans(Y*11));
    renderer.light=unit(v(-.412,.54,.893));renderer.initialized=false;
    int number=0;
    for(K type:{K::Box,K::Bench,K::Cabinet,K::Cart,K::Stand,K::Bus,K::Workshop,K::Home,K::Tower,K::Clock,K::Liner}){
        int j=0;for(;j<int(s.sites.size())&&s.sites[j].kind!=type;++j){}
        if(j==int(s.sites.size()))return 2;
        auto &lot=s.sites[j];
        float mult=1/(std::max({lot.half.x*2,lot.half.y*2,lot.half.z*2,.65f}));
        V p=v(0,11);
        V target=p+Z*lot.half.z*mult;
        for(int k=0;k<4;k++)@autoreleasepool{
            Game g(s);auto& o=g.town[j];g.time=11;o.yaw=0;
            int side=k==1?-1:1;
            g.p=o.pos+v(side*(lot.half.x+lot.need()*.23f),std::min(.37f,lot.half.y*.61f),0);
            g.size=lot.need();
            if(k>0){
                g.strike(j,std::max(1,int(o.hp*.44f)));
                if(k==3)for(int i=0;i<19;i++)g.tickChips(stepTime);
                else{g.chips.clear();g.time+=2;}
            }
            Shot sh;sh.shop=0;sh.focus=p;sh.length=1;sh.time=3.84;sh.exposure=1.03;
            sh.lightingKey=number+1;sh.cam.nearZ=.008f;sh.cam.aspect=float(renderer.width)/renderer.height;
            sh.cam.tangent=.272f;
            sh.cam.angle(-2.593f,-.36f);sh.cam.eye=target-sh.cam.forward*2.46;
            g.drawChips(sh);
            if(k==3)g.time+=19*stepTime;
            for(auto& f:s.patterns[j].fragments)if(!(f.bit&o.removed))
                sh.moving.add(f.draw.mesh,g.lotRoot(j)*f.draw.transform,f.draw.tint);
            for(auto& d:sh.moving)d.transform=trans(p)*scale(mult)*trans(-o.pos)*d.transform;
            sh.contact(sh.focus,.36f);
            renderer.render(sh,nil,true);
            NSString* file=[NSString stringWithFormat:@"cut-%02d.png",number++];
            renderer.save([dir stringByAppendingPathComponent:file]);
        }
    }
    return 0;
}
}
