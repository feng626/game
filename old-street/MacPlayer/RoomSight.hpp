#pragma once
#include "../Game/World.hpp"

namespace alley {
// From inside the intact repair shop a line to an exterior point must
// first leave through one of these openings. Project the entire padded
// box through all of them. Never restrict a light, a reflected image or
// a cut surface. The inset is the broadest possible break, even at rest.
struct RoomSight {
    bool active=false;
    V eye=O;
    bool usable(const Shot& shot)const{
        if(shot.backdrop!=Backdrop::Town||shot.shop<.99f||shot.length>1.f||
           shot.subjectCount<=0||shot.biteLight.z<1.f)return false;
        auto inside=[](V p,float edge){
            return fabsf(p.x)<2.6275f-edge&&p.y>backWall+edge&&p.y< -edge;
        };
        return inside(shot.cam.eye,.085f)&&inside(shot.focus,.055f)&&
               shot.cam.eye.z>.067f&&shot.cam.eye.z<3.061f;
    }
    void set(const Shot& shot,const Scene& s){
        active=false;
        if(!usable(shot)||s.shopID<0)return;
        const auto& walls=s.groups[s.sites[s.shopID].group];
        // The first two original meshes include floor, returns, roof
        // and fixed window panels. Damaged or cut-away geometry and
        // photo framing fall back to the ordinary frustum test.
        if(walls.size()<2)return;
        int intact=0;
        for(const auto& d:shot.scenery){
            int k=d.mesh==walls[0].mesh?0:d.mesh==walls[1].mesh?1:-1;
            if(k<0||d.tint.w>=1.5f)continue;
            auto& m=d.transform;
            if(simd_any(pt(m)!=O)||simd_any(vec(m,X)!=X)||simd_any(vec(m,Y)!=Y)||simd_any(vec(m,Z)!=Z))continue;
            intact|=1<<k;
        }
        if(intact!=3)return;
        active=true;eye=shot.cam.eye;
    }
    // max(v*h - edge*depth) over the box, without division at grazing
    // angles. All four faces of the view pyramid pass through the eye.
    static bool aperture(float wall,float near,float far,float u0,float u1,float z0,float z1,
                         float left,float right,float bottom,float top){
        if(far<wall)return false;
        near=std::max(near,wall);
        return wall*u1>=left*(left>0?near:far)&&wall*u0<=right*(right>0?far:near)&&
               wall*z1>=bottom*(bottom>0?near:far)&&wall*z0<=top*(top>0?far:near);
    }
    bool visible(V center,V extent)const{
        if(!active)return true;
        // Covers the vertex shader's leaf sway, trim bevels, corner
        // joins, and the separation of the front and back panel skins.
        V h=extent+v(.053f,.053f,.061f);
        V a=center-h,b=center+h;
        if(b.x>=-2.684f&&a.x<=2.684f&&b.y>=backWall-.062f&&a.y<=.059f&&
           b.z>=-.02f&&a.z<=3.244f)return true;
        V low=a-eye,high=b-eye;
        float ground=-.043f-eye.z;
        if(b.y>=-.053f){
            float wall=-eye.y;
            // Keep the entire changing door and service hatch. All upper
            // glass lights, including the cinema poster, are open here.
            if(aperture(wall,low.y,high.y,low.x,high.x,low.z,high.z,
                       -doorHalf-.054f-eye.x,wicket::high+.066f-eye.x,ground,3.253f-eye.z))return true;
            if(aperture(wall,low.y,high.y,low.x,high.x,low.z,high.z,
                       -2.697f-eye.x,2.697f-eye.x,1.016f-eye.z,3.253f-eye.z))return true;
        }
        if(a.y<=backWall&&aperture(eye.y-backWall,-high.y,-low.y,low.x,high.x,low.z,high.z,
                      -hatchHalf-.057f-eye.x,hatchHalf+.057f-eye.x,ground,.921f-eye.z))return true;
        if(a.x<=darkroom::inner&&aperture(eye.x-darkroom::inner,-high.x,-low.x,low.y,high.y,low.z,high.z,
                      darkroom::back-.057f-eye.y,darkroom::front+.057f-eye.y,ground,1.538f-eye.z))return true;
        if(b.x>=fizz::inside&&aperture(fizz::inside-eye.x,low.x,high.x,low.y,high.y,low.z,high.z,
                      fizz::back-.057f-eye.y,fizz::front+.057f-eye.y,ground,fizz::lintel+.062f-eye.z))return true;
        return false;
    }
};
}

