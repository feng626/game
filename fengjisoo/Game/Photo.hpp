#pragma once
#include "Play.hpp"
namespace alley {
// A separate pose holds the frozen view. None of the camera, exposure or zoom
// changes made while composing a picture are written back to the saved journey.
struct Photo {
    Game pose;
    bool grid=false,hidden=false,dirty=true,centered=false,touched=false,inTicket=false;
    V focus=O;
    std::vector<V> contour;
    float natural=0;
    float stops=0,optic=1;
    explicit Photo(const Game& source):pose(source){
        pose.cues.clear();pose.impact=0;
        pose.viewYaw=wrap(source.viewYaw+source.orbit);
        pose.manualLook=9;pose.orbit=0;
    }
    void adjust(float dx,float dy,float zoom=0){
        if(fabsf(dx)+fabsf(dy)+fabsf(zoom)<.00001f)return;
        pose.aim(dx,dy);touched=true;
        optic=clamp(optic*expf(zoom),.56f,2.72f);
        dirty=true;
    }
    void face(){
        bool front=fabsf(wrap(pose.viewYaw-pose.yaw))>pi-.38f;
        pose.viewYaw=wrap(pose.yaw+(front?0:pi));
        pose.viewPitch=front?0.f:-.118f;pose.zoom=.953f;
        centered=true;touched=true;optic=1;dirty=true;
    }
    Bounds box(const Draw& d)const{
        auto& b=pose.scene->meshes[d.mesh].bounds;
        V a=pt(d.transform,b.center()),h=b.size()*.5f;
        V span=simd_abs(vec(d.transform,X))*h.x+simd_abs(vec(d.transform,Y))*h.y+simd_abs(vec(d.transform,Z))*h.z;
        return {a-span,a+span};
    }
    void frame(float aspect){
        auto& c=pose.camera;
        if(touched||fabsf(c.aspect-aspect)>.0001f)pose.focus(aspect,3.f);
        natural=c.tangent;
        if(!centered)return;
        if(contour.empty()){
            Shot subject;
            pose.drawPlayer(subject);
            pose.drawFizzRig(subject);
            const auto& scene=*pose.scene;
            for(auto& d:subject.moving){
                auto& part=scene.meshes[d.mesh];
                for(uint32_t i=0;i<part.count;i+=3){
                    auto q=scene.vertices[scene.indices[part.start+i]].p;
                    contour.push_back(pt(d.transform,v(q.x,q.y,q.z)));
                }
            }
        }
        if(contour.empty())return;
        Bounds all;
        for(V t:contour)all.add(t);
        focus=all.center();
        // A low orbit is independent of the driving camera, whose job is to look over obstacles.
        // Pull back just enough for the actual silhouette of the frozen pose.
        float reach=std::max(pose.size*1.517f,len(all.size())*1.549f);
        float elevation=clamp(.351f+pose.viewPitch,-.24f,1.31f);
        V back=-heading(pose.viewYaw)*cosf(elevation)+Z*sinf(elevation);
        V safe=c.eye;
        c.eye=focus+back*reach;
        if(pose.atShop()&&!pose.big()){
            c.eye.x=clamp(c.eye.x,pose.studio.intact()?-2.392f:-5.7f,2.392f);
            c.eye.y=std::max(c.eye.y,yardEnd+.167f);
            if(!pose.gone(pose.scene->benchID)&&fabsf(c.eye.x+.037f)<.93f&&fabsf(c.eye.y+3.482f)<.791f)
                c.eye.z=std::min(c.eye.z,.571f);
            if(fabsf(c.eye.y-sillY)<.68f)c.eye.z=std::min(c.eye.z,.535f);
            // If the orbit cuts a door post let the normal collision solver take over.
            for(const auto& b:pose.scene->walls){
                if(b.owner!=pose.scene->shopID||!b.camera||!pose.liveWall(b))continue;
                for(int n=1;n<=22;n++){
                    V point=mix(focus,c.eye,n/22.f);
                    if(simd_all(point>=b.lo-.061f)&&simd_all(point<=b.hi+.061f)){
                        c.eye=safe;break;
                    }
                }
            }
            if((focus.y-sillY)*(c.eye.y-sillY)<0.f&&fabsf(focus.y-sillY)<1.16f)
                c.eye=safe;
        }
        c.eye.z=std::max(c.eye.z,ground(c.eye.y)+std::max(.056f,pose.size*.116f));
        V to=focus-c.eye;
        float yaw=atan2f(to.x,to.y),pitch=atan2f(to.z,len(xy(to)));
        for(int j=0;j<3;j++){
            c.angle(yaw,pitch);
            Bounds projected;
            for(V t:contour){
                V delta=t-c.eye;
                float norm=std::max(.008f,dotp(delta,c.forward));
                projected.add(v(dotp(delta,c.right),dotp(delta,c.up))/norm);
            }
            auto mid=projected.center(),span=projected.size();
            natural=clamp(std::max(span.x/aspect,span.y)/1.338f,.062f,.984f);
            yaw+=atanf(mid.x)/std::max(.26f,cosf(pitch));
            pitch+=atanf(mid.y-.036f*natural);
        }
        c.angle(yaw,pitch+.08f*natural);
        c.tangent=natural;
    }
    void compose(Shot& shot,float aspect){
        if(dirty||fabsf(pose.camera.aspect-aspect)>.0001f){
            frame(aspect);dirty=false;
        }
        pose.compose(shot);
        auto& c=shot.cam;c.tangent=natural/optic;
        if(!centered&&fabsf(optic-1.f)>.004f){
            float offset=.292f*natural*(1-1/optic);
            V look=c.forward;c.angle(atan2f(look.x,look.y),asinf(clamp(look.z,-1,1))-offset);
        }
        if(!inTicket)shot.subjectCount=0;
        shot.ripple={};shot.pulse={};shot.release={};
        shot.catchMark={};shot.catchEdge={};
        shot.exposure=exp2f(stops);
        shot.flash=0;
        if(!centered)return;
        // Keep the real foreground except where it crosses the sightline to the subject.
        shot.focus=focus-Z*pose.size*.341f;
        Shot subject;pose.drawPlayer(subject);pose.drawFizzRig(subject);
        const auto& scene=*pose.scene;
        size_t hero=0;
        while(hero<shot.moving.size()&&(shot.moving[hero].mesh==scene.shutter[0]||shot.moving[hero].mesh==scene.shutter[1]))++hero;
        auto fade=[&](Draw& d){
            if(d.mesh==scene.waterMesh||d.mesh==scene.secondShore||d.tint.w>2.5)return;
            auto b=box(d);
            if(b.h.z<pose.p.z+.027f*pose.size||b.size().z<.018f*pose.size)return;
            if(len(b.size())>pose.size*12&&pose.size<1.f)return;
            V padding=v(1,1,1)*pose.size*.19f;
            for(float t:{0.f,.14f,.27f,.39f,.51f,.64f,.75f,.87f}){
                V v=mix(c.eye,focus,t);
                if(simd_all(v>=b.l-padding)&&simd_all(v<=b.h+padding)){d.tint.w=2.25f;return;}
            }
        };
        for(auto& d:shot.scenery)fade(d);
        for(size_t i=0;i<shot.moving.size();i++)if(i<hero||i>=hero+subject.moving.size())fade(shot.moving[i]);
    }
};
}
