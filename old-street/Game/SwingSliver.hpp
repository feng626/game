#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {
// A single loose scale of lime with a dark, irregular bedding layer.
// The widest rim is about 46 mm across. Coordinates below are millimetres.
inline void plasterChip(Builder& b){
    struct Edge { V coat,top,base,heel; };
    const Edge rim[]={
        {v(-19.2,.3,3.2),v(-22.8,-.7,1.4),v(-19.4,-.4,-.6),v(-15.2,.1,-2.9)},
        {v(-6.8,-7.5,4.2),v(-8.3,-10.4,1.1),v(-6.2,-7.6,-2.1),v(-5.8,-5.9,-4.4)},
        {v(5.5,-5.5,4.5),v(6.3,-7.7,2.3),v(5.3,-6.6,-1.9),v(5.8,-4.8,-3.8)},
        {v(19.8,2.4,2.4),v(22.8,3.2,1.2),v(18.4,3.8,-.9),v(15.3,3.2,-3.4)},
        {v(4.8,8.8,3.3),v(5.9,10.4,.2),v(4.9,9.3,-2.6),v(4.4,7.9,-4.8)},
        {v(-3.3,4.8,4.6),v(-3.4,5.6,1.7),v(-4.7,5.1,-1.6),v(-4.6,3.8,-4.3)}
    };
    Mat chalk(0xf1dcba,Plaster,.39f,.87f),lime(0xd9bb92,Plaster,.35f,.89f);
    Mat wash(0x538373,Plaster,1.95f,.84f),clay(0x70452f,Plaster,.28f,.91f);
    auto face=[&](V p,V q,V r,Mat m){b.tri(p*.001f,q*.001f,r*.001f,m);};
    auto strip=[&](V a,V c,V d,V e,Mat m){
        face(a,c,d,m);face(a,d,e,m);
    };
    for(int i=0;i<6;i++){
        const auto& a=rim[i];const auto& c=rim[(i+1)%6];
        face(v(.2f,.1f,5.4f),a.coat,c.coat,i==0||i==5?wash:chalk);
        strip(a.coat,a.top,c.top,c.coat,chalk);
        strip(a.top,a.base,c.base,c.top,i==2?wood(0x925934,.21f):clay);
        strip(a.base,a.heel,c.heel,c.base,lime);
        face(v(-1.2f,.8f,-5.4f),c.heel,a.heel,lime);
    }
}
} // namespace alley::darkroom
