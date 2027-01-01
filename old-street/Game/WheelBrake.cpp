#include "Play.hpp"

namespace alley {
// The ride is authored once at angle zero. Each suspended car stays level,
// so rotating the entire broken wheel (cars and axle stand included) would
// leave the passengers upside down. Capture the actual rig at first impact.
// Its original local origins identify the fourteen cabins across the stable
// radius sort in prepareBreakage. Do not mutate the shared scene or slots.
void Game::brakeWheel(int j,float stamp){
    ride.site=j;
    ride.tap=stamp;
    ride.stopped=scene->patterns[j];
    if(!ride.stopped.full)return;
    Draws atRest,atImpact;
    auto rigAt=[&](Draws& out,float when){
        scene->drawRig(out,Body::Ferris,matrix_identity_float4x4,0,0,0,when,false);
    };
    rigAt(atRest,0);
    rigAt(atImpact,stamp);
    if(atRest.size()!=atImpact.size())return;
    const int wheel=scene->rig[int(Body::Ferris)].extra;
    for(auto& piece:ride.stopped.fragments){
        int mesh=piece.draw.mesh;
        if(mesh!=wheel&&mesh!=scene->cabin)continue;
        for(size_t i=0;i<atRest.size();i++){
            if(atRest[i].mesh!=mesh||atImpact[i].mesh!=mesh||
               len2(pt(atRest[i].transform)-pt(piece.draw.transform))>.00001f)continue;
            piece.draw=atImpact[i];
            M frame=piece.draw.transform;
            const auto& bounds=scene->meshes[mesh].bounds;
            piece.pivot=pt(frame,bounds.center());
            piece.bounds={};
            for(int k=0;k<8;k++){
                V corner=v(k&1?bounds.h.x:bounds.l.x,k&2?bounds.h.y:bounds.l.y,k&4?bounds.h.z:bounds.l.z);
                piece.bounds.add(pt(frame,corner));
            }
            break;
        }
    }
}
}
