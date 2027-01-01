#pragma once
#include "Play.hpp"

namespace alley::bitepath {
// A finite segment in the axes of an existing Blocker. Tangency against an
// exposed jamb is OK. Traversing even a thin, intact plaster cell is not.
inline bool crosses(V a,V b,V low,V high){
    if(simd_any(simd_min(a,b)>=high)||simd_any(simd_max(a,b)<=low))return false;
    float enter=0,leave=1;
    for(int k=0;k<3;++k){
        float d=b[k]-a[k];
        if(fabsf(d)<1.e-7f)continue;
        float u=(low[k]-a[k])/d,w=(high[k]-a[k])/d;
        enter=std::max(enter,std::min(u,w));
        leave=std::min(leave,std::max(u,w));
        if(enter>=leave)return false;
    }
    return true;
}
// Check the segment from inside the player, not from an animated lip which
// can already be sticking through a closed shutter. Only architecture in the
// shop wing shares this rule. The current target never blocks itself.
inline bool open(const Game& g,V to){
    if(g.big()||g.brokenShop())return true;
    if(std::min(g.p.y,to.y)>.62f||std::max(g.p.y,to.y)<backWall-.16f||
       std::min(g.p.x,to.x)>fizz::farWall+.19f||std::max(g.p.x,to.x)<-5.92f)return true;
    if(g.throughSpeaker(to))return false;
    V from=g.p;
    from.z=g.mouth().z;
    if((from.y<0)!=(to.y<0)){
        float t=from.y/(from.y-to.y);
        V at=mix(from,to,t);
        if(fabsf(at.x)<=doorHalf){
            if(at.z<ledge&&!g.beyondSill(at.x)&&!(g.railReady&&fabsf(at.x)<.325f))return false;
        }else if(at.x>doorHalf&&at.x<=shopHalf){
            if(!g.fitsInset(at.x,at.z,.013f,.027f))return false;
            // A diagonal bite can clear the centre plane but clip an intact
            // neighbour before exiting the 62 mm board. Keep the same margins.
            constexpr float face=.031f;
            float span=face/fabsf(to.y-from.y);
            V a=mix(from,to,clamp(t-span)),b=mix(from,to,clamp(t+span));
            V lo=simd_min(a,b),hi=simd_max(a,b);
            if(lo.x-.013f<wicket::low||hi.x+.013f>wicket::high||
               hi.z+.027f>wicket::height*wicket::rows)return false;
            for(int i=0;i<wicket::columns;i++){
                float x=wicket::low+i*wicket::width;
                if(hi.x<=x-.013f||lo.x>=x+wicket::width+.013f)continue;
                for(int j=0;j<wicket::rows;j++){
                    float z=j*wicket::height;
                    if(hi.z<=z-.038f||lo.z>=z+wicket::height+.018f)continue;
                    if(!g.inset.missing(wicket::slot(i,j))&&
                       crosses(a,b,v(x-.013f,-face,z-.038f),v(x+wicket::width+.013f,face,z+wicket::height+.018f)))return false;
                }
            }
        }else if(at.x< -doorHalf&&at.x>=-shopHalf){
            if(g.chute.rip<0||fabsf(at.x-marquee::x)>marquee::half||
               at.z<marquee::sill||at.z>marquee::lintel)return false;
        }
    }
    if((from.y<sillY)!=(to.y<sillY)){
        V gate=mix(from,to,(sillY-from.y)/(to.y-from.y));
        if(fabsf(gate.x)<hatchHalf)
            for(int i=0;i<bars;++i)
                if(!g.yard.open(i)&&fabsf(gate.x-barCenter(i))<.0745f)return false;
    }
    if(std::max(from.y,to.y)>.01f&&std::min(from.y,to.y)<.61f&&
       std::min(from.x,to.x)<1.04f&&std::max(from.x,to.x)>-1.04f){
        for(int side:{-1,1}){
            M panel=hingePose(side,g.door);
            V hinge=pt(panel),along=vec(panel,-X*side);
            auto local=[&](V q){
                V d=q-hinge;
                return v(dotp(d,along),d.x*along.y-d.y*along.x,d.z);
            };
            if(crosses(local(from),local(to),v(0,-.035f,0),v(shutterWidth,.035f,2.7f)))return false;
        }
    }
    // Use the same active cells and door swing threshold as contactShop.
    // Live props have independent owners and are deliberately not opaque.
    for(const auto& wall:g.scene->walls){
        if(wall.owner!=g.scene->shopID||wall.binding==darkroom::Plinth)continue;
        if(wall.s==0){
            if(!crosses(from,to,wall.lo,wall.hi))continue;
        }else if(!crosses(wall.local(from),wall.local(to),wall.lo,wall.hi))continue;
        if(g.liveWall(wall))return false;
    }
    return true;
}
inline bool clear(const Game& g,int j,V edge){
    if(g.big()||j==g.scene->shopID||g.brokenShop()||std::min(g.p.y,edge.y)>.62f)return true;
    if(!g.fragmented(j)){
        float z=g.town[j].pos.z;
        edge.z=clamp(g.mouth().z,z+.01f,z+std::max(.01f,2*g.scene->sites[j].half.z));
    }
    return open(g,edge);
}
inline bool clear(const Game& g,int j){
    return g.big()||g.brokenShop()||clear(g,j,g.nearestEdge(j,g.p));
}
}
