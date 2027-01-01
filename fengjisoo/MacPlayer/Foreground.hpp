#pragma once
#include "../Game/Math.hpp"

namespace alley {
// Only colour instances use this range of the flat cut tag. A fading
// module keeps its real collision, contact point and light-space depth.
namespace foreground {
inline constexpr float crown=2.03125f,masonry=2.09375f,span=.03125f;
inline float obstruction(V eye,V target,float length,V center,V extent,bool tree){
    float big=smooth(2.81f,4.17f,length);
    if(big<=0.f)return 0.f;
    V arm=target-eye,d=center-eye;
    float t=dotp(d,arm)/std::max(.001f,len2(arm));
    // Only sheets in the near half of the view should yield as one. A
    // distant shop across the street or behind the jaw never disappears.
    float nearEnd=tree?.344f:.684f,farEnd=tree?.492f:.817f;
    if(t>=farEnd)return 0.f;
    float radius=len(extent)/length;
    if(radius<.088f||t<-.84f||radius>2.3f)return 0.f;
    float gap=len(d-arm*t)/length;
    float reach=std::min(tree?.728f:.57f,radius*.845f)+.185f+.287f*std::max(0.f,t);
    float cross=1.f-smooth(reach,reach+.151f,gap);
    float depth=1.f-smooth(nearEnd,farEnd,t);
    float width=smooth(.088f,.205f,radius)*(1.f-smooth(1.54f,2.3f,radius));
    return big*cross*depth*width;
}
}
}

