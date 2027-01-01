#include "Highlights.hpp"
#include <cstdio>
using namespace alley;

// A rail can cover the whole screen for 1-2 frames without ever blocking the
// player. Sample the optical axis at 60 Hz, including the parts between cuts.
// This tests opaque static and instanced geometry. Shaders, particle opacity
// and dynamic cut meshes still need visual review.
static bool nearLens(const Scene& scene,const Draw& draw,const Camera& cam,float reach){
    const auto& mesh=scene.meshes[draw.mesh];
    // Respect the renderer's existing camera cutaway and shadow-only flags.
    if(draw.tint.w>=1.5f||!mesh.count||mesh.cutout)return false;
    auto inverse=simd_inverse(draw.transform);
    V origin=pt(inverse,cam.eye),ray=vec(inverse,cam.forward);
    V begin=origin+ray*cam.nearZ,end=origin+ray*reach;
    if(simd_any(simd_min(begin,end)>mesh.bounds.h)||simd_any(simd_max(begin,end)<mesh.bounds.l))return false;
    auto vertex=[&](unsigned i){
        auto p=scene.vertices[scene.indices[i]].p;
        return v(p.x,p.y,p.z);
    };
    // Keep the ray unnormalized after transforming to local model space.
    // The intersection distance is therefore still measured in world metres.
    for(unsigned i=mesh.start;i<mesh.start+mesh.count;i+=3){
        V first=vertex(i),ab=vertex(i+1)-first,ac=vertex(i+2)-first;
        V normal=crossp(ray,ac);
        float det=dotp(ab,normal);
        if(fabsf(det)<1.e-8f)continue;
        float u=dotp(origin-first,normal)/det;
        if(u<0||u>1)continue;
        V axis=crossp(origin-first,ab);
        float side=dotp(ray,axis)/det;
        if(side<0||u+side>1)continue;
        float depth=dotp(ac,axis)/det;
        if(depth>cam.nearZ&&depth<reach)return true;
    }
    return false;
}
int main(){
    Scene scene;scene.build();
    Game game(scene);game.focus(16.f/9);
    Shot shot;film::Sequence controls;
    int views=0,occluded=0,protectedViews=0,radioCrossings=0;
    for(int tick=0;tick<120*300;tick++){
        if(tick%2==0){
            game.compose(shot);
            views++;
            float reach=.15f*game.size;
            int mesh=-1;
            bool protectedHit=false;
            auto scan=[&](const Draws& draws){
                for(auto& item:draws){
                    if(nearLens(scene,item,shot.cam,reach))mesh=item.mesh;
                    // Positive control. Make sure the test actually crosses an
                    // obstruction, even after the production cutaway fixes.
                    if(item.tint.w>=1.5f&&item.tint.w<=2.5f&&!protectedHit){
                        auto solid=item;solid.tint.w=1;
                        protectedHit=nearLens(scene,solid,shot.cam,reach);
                    }
                }
            };
            scan(scene.fixed);scan(shot.scenery);scan(shot.moving);
            // The avatar sits below the optical axis. When leaving the loft,
            // the spindle can hide it well beyond the near-lens check. Follow
            // the renderer's anchor and the fully open part of the cutaway.
            if(game.receiver()&&game.projectorBus()&&game.atShop()){
                Camera ray=shot.cam;
                V to=shot.focus+Z*shot.length*.341f-ray.eye;
                ray.forward=unit(to);
                for(auto item:shot.moving){
                    if(item.mesh!=scene.spindle&&item.mesh!=scene.receiverKnob&&item.mesh!=scene.tuner)continue;
                    bool protectedPart=item.tint.w>=1.5f&&item.tint.w<=2.5f;
                    item.tint.w=1;
                    if(nearLens(scene,item,ray,len(to)*.84f)){
                        ++radioCrossings;
                        if(!protectedPart)mesh=item.mesh;
                        break;
                    }
                }
            }
            if(mesh>=0&&occluded++<10)fprintf(stderr,"Lens blocked at %.3fs by mesh %d (%s)\n",tick/120.,mesh,power(game.body).name);
            protectedViews+=protectedHit;
        }
        if(controls.tour.arrived>=0&&game.time-controls.tour.arrived>=6.f)break;
        game.step(controls.play(game,tick));game.cues.clear();
    }
    // X as soon as the toy clears the door. Check the actual line to the
    // car rather than only the optical axis during the swing.
    Game back(scene);
    back.focus(16.f/9);
    int turning=-1,boards=0,crossings=0,blocked=0;
    for(int tick=0;tick<120*11;tick++){
        if(back.p.y>.19f&&turning<0){turning=tick;back.quickTurn=pi;}
        back.step(turning<0?Input{.y=1,.bite=true}:Input{});back.cues.clear();
        if(turning<0||tick%2)continue;
        if(tick-turning>120)break;
        back.compose(shot);
        Camera ray=shot.cam;
        V to=shot.focus+Z*shot.length*.341f-ray.eye;
        ray.forward=unit(to);
        for(auto panel:shot.moving){
            auto begin=std::begin(scene.signPlank),end=std::end(scene.signPlank);
            if(std::find(begin,end,panel.mesh)==end)continue;
            boards++;
            bool cut=panel.tint.w>=1.5f&&panel.tint.w<=2.5f;
            panel.tint.w=1;
            if(nearLens(scene,panel,ray,len(to)*.84f)){
                ++crossings;
                if(!cut)++blocked;
            }
        }
    }
    printf("Door turn. %d panel instances, %d crossings, %d unprotected.\n",boards,crossings,blocked);
    bool ok=game.completed()&&views>0&&!occluded&&protectedViews>0&&radioCrossings>0&&boards>0&&!blocked;
    printf("Sightline %s. %d viewpoints, %d near cutaways, %d radio crossings, %d blocked.\n",ok?"PASS":"FAILED",views,protectedViews,radioCrossings,occluded);
    return ok?0:1;
}
