#pragma once
#include "Play.hpp"

namespace alley {
// Session-only. Each support is an actual vertex offset at release, in
// metres. A cut can carry trim from several meshes in the same damage bit.
struct ChipHull {
    V hit=O,outward=O,grain=O;
    Surface skin=Solid;
    struct Stop {
        Blocker box{};
        int shutter=0,cell=-1;
    };
    std::array<Stop,4> stops{};
    int obstacles=0;
    // A deliberate second bite is local to this loose piece. The pose,
    // contact and the clear endpoint are frozen together on that tap.
    bool offered=false,fixedGoal=false;
    float taken=-1;
    V caught=O,goal=O;
    static constexpr int directions=20;
    std::array<V,directions> support{};
    int count=0,panel=-1,struck=-1;
    float radius=0,inertia=0,pullAt=0;
    CarvingPtr relief;
};

namespace fracture {
inline M turn(V n,float angle){
    float c=cosf(angle),s=sinf(angle);
    V k=n*(1-c);
    return basis(X*c+crossp(n,X)*s+k*n.x,
                 Y*c+crossp(n,Y)*s+k*n.y,
                 Z*c+crossp(n,Z)*s+k*n.z);
}

// The floor used by the driver intentionally flattens the sidewalk at
// large sizes. Debris stays on the visible kerb even after a growth spurt.
inline float bed(V q){
    float z=ground(q.y),x=fabsf(q.x);
    if(q.y>.01f&&q.y<19.44f&&x>=3.22f&&x<6.62f){
        float rise=x<3.442f&&!(q.x<0&&q.y<.848f)?.132f:.105f;
        return z+rise*darkroom::apron(q.x,q.y)*fizz::apron(q.x,q.y);
    }
    if(q.y>24.85f&&q.y<60.46f){
        float edge=x-3.99f;
        if(fabsf(edge)<.089f)return z+.062f;
        if(edge<-.089f&&edge>-.295f&&q.y<57.52f&&
           fabsf(remainderf(q.y-25.34f,3.96f))<.245f)return z+.046f;
        if(edge>=.089f&&x<14.f)return z+.003f;
    }
    if(q.x< -12.f&&q.x> -55.f&&q.y<17.f&&q.y> -32.f)return z+.016f;
    return z+.001f;
}

struct Touch {
    V arm=O;
    float lift=-1.e8f;
};
inline Touch lowest(const ChipHull& part,V pivot,const M& rotation,float k=1.f){
    Touch result;
    for(int i=0;i<part.count;i++){
        V arm=vec(rotation,part.support[i])*k;
        float d=bed(pivot+arm)-(pivot.z+arm.z);
        if(d>result.lift)result={arm,d};
    }
    return result;
}
}
}
