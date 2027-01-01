#pragma once
#include "../Game/Math.hpp"

namespace alley {
// Metal clips z against [0,w]. Keep planes unnormalised for ranges at
// the far water horizon, where row(w)-row(z) can be very small.
struct ClipVolume {
    struct Plane {V n,extent;float w;};
    Plane planes[6];
    explicit ClipVolume(M matrix){
        M t=simd_transpose(matrix);
        auto add=[&](int i,V4 v){planes[i]={v.xyz,simd_abs(v.xyz),v.w};};
        for(int i=0;i<3;++i){
            add(2*i,(i==2?V4{}:t.columns[3])+t.columns[i]);
            add(2*i+1,t.columns[3]-t.columns[i]);
        }
    }
    bool sees(V p,V h)const{
        for(const auto& f:planes)if(dotp(f.n,p)+f.w+dotp(f.extent,h)<0.f)return false;
        return true;
    }
};

// Include both sinusoids and the largest positive displacement of every
// bow, secondary crest and landing ring in vertexPosition / boatWater.
inline float waterMargin(float length,V4 hull,V4 ring){
    return .081f+.019f*clamp(length,4.f,96.f)*simd_length(hull.zw)
           +.35f*clamp(ring.z*.121f,.57f,7.64f)*std::max(0.f,ring.w);
}

// Test the whole prism swept by a caster towards the receiver. Off-screen
// geometry may still cast across the camera. For each camera plane compute
// the time interval during which *any* part of this box can be inside. Only
// an empty intersection may be rejected. Non-empty can be a false positive.
struct LightBounds {
    struct Plane {V n,extent;float w,speed,inv;};
    Plane plane[6]{};
    float limit=0;
    LightBounds()=default;
    LightBounds(M camera,M light,float pixels,float padding){
        M view=simd_transpose(camera),sun=simd_transpose(light);
        V direction=unit(sun.columns[2].xyz);
        float step=2.f/(pixels*std::max(.00001f,len(sun.columns[0].xyz)));
        // Include all PCF taps, half a pixel of grid snapping, small
        // receiver offsets and shader-side movement of foliage.
        float skirt=step*3.8f+.029f+padding;
        limit=1.f/std::max(.000001f,len(sun.columns[2].xyz))+skirt;
        auto add=[&](int id,V4 eq){
            float scale=1.f/std::max(1.e-9f,len(eq.xyz));
            V n=eq.xyz*scale;
            float speed=dotp(direction,n);
            plane[id]={n,simd_abs(n),eq.w*scale+skirt,speed,
                       fabsf(speed)>1.e-6f?1.f/speed:0.f};
        };
        for(int k=0;k<3;k++){
            add(2*k,(k==2?V4{}:view.columns[3])+view.columns[k]);
            add(2*k+1,view.columns[3]-view.columns[k]);
        }
    }
    bool reaches(V p,V h)const{
        float first=0,last=limit;
        for(const auto& f:plane){
            float toPlane=dotp(f.n,p)+f.w+dotp(f.extent,h);
            if(f.inv==0){
                if(toPlane+fabsf(f.speed)*last<0)return false;
            }else if(f.speed<0){
                last=std::min(last,-toPlane*f.inv);
            }else if(toPlane<0){
                first=std::max(first,-toPlane*f.inv);
            }
            if(first>last)return false;
        }
        return true;
    }
};
}
