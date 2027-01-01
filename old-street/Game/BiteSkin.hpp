#pragma once
#include "Play.hpp"
namespace alley::biteskin {
inline V onTriangle(V p,V a,V b,V c){
    V ab=b-a,ac=c-a,ap=p-a;
    float d1=dotp(ab,ap),d2=dotp(ac,ap);
    if(d1<=0&&d2<=0)return a;
    V bp=p-b;
    float d3=dotp(ab,bp),d4=dotp(ac,bp);
    if(d3>=0&&d4<=d3)return b;
    float vc=d1*d4-d3*d2;
    if(vc<=0&&d1>=0&&d3<=0&&d1>d3)return a+ab*(d1/(d1-d3));
    V cp=p-c;
    float d5=dotp(ab,cp),d6=dotp(ac,cp);
    if(d6>=0&&d5<=d6)return c;
    float vb=d5*d2-d1*d6;
    if(vb<=0&&d2>=0&&d6<=0&&d2>d6)return a+ac*(d2/(d2-d6));
    float va=d3*d6-d5*d4;
    if(va<=0&&(d4-d3)>=0&&(d5-d6)>=0&&(d4-d3)+(d5-d6)>0)
        return b+(c-b)*((d4-d3)/((d4-d3)+(d5-d6)));
    float det=va+vb+vc;
    return det>1.e-22f?a+(ab*vb+ac*vc)/det:a;
}

// The ink projected by Street uses a half-width of .792 radii. Contact
// follows this chord: near a corner, the outside teeth trail the incisors.
// Limit the adjustment to the toothprint. Keep the old distance gate and
// always project the result onto an actual surviving surface afterwards.
inline V aim(const Game& g,V start){
    V lip=g.mouth(),side=across(g.yaw),forward=heading(g.yaw);
    float r=clamp(g.size*.176f,.029f,8.f);
    float t=clamp(dotp(start-lip,side)/(.792f*r),-1.f,1.f);
    V tooth=lip+side*(.792f*r*t)-forward*(.243f*r*t*t);
    V near=unit(xy(start-g.p));
    if(len2(near)<.5f)near=forward;
    V offset=tooth-start;
    // Pull back towards the source of the bite, not through a thin sheet.
    // Keep a high/low attack high/low even if the lip is inside the panel.
    offset-=near*std::max(.0f,dotp(offset,near));
    offset*=std::min(.74f,.67f*r/std::max(.00001f,len(offset)));
    return start+offset-near*((.25f+.243f*t*t)*r);
}

// Recover the fragment, face normal and fibre direction in lot coordinates.
// A loose trim linked via next still belongs to its structural damage slot.
struct Contact {
    uint32_t bit=0;
    int part=-1;
    V point=O,normal=O,grain=O;
    Surface material=Solid;
};
inline V at(const Scene& scene,const Draw& draw,uint32_t i){
    auto p=scene.vertices[scene.indices[i]].p;
    return pt(draw.transform,v(p.x,p.y,p.z));
}
inline V alongGrain(V ab,V ac,const Vertex& a,const Vertex& b,const Vertex& c){
    V2 u=b.uv-a.uv,w=c.uv-a.uv;
    // Street samples Timber along U. Floor boards have joints at fixed U.
    // Read the transformed UVs, including Mat::rotUV and mirrored faces.
    V tangent=(a.params&255)==Boards?ac*u.x-ab*w.x:ab*w.y-ac*u.y;
    if(len2(tangent)<=1.e-15f)tangent=len2(ab)>len2(ac)?ab:ac;
    return unit(tangent);
}
inline uint32_t touched(const Scene& scene,const CutPattern& cut,uint32_t removed,V hit,Contact* face=nullptr){
    constexpr float slack=.00022f;
    uint32_t possible=0;
    auto close=[&](const CutPiece& f){
        return len2(hit-simd_clamp(hit,f.bounds.l,f.bounds.h))<=slack*slack;
    };
    for(const auto& f:cut.fragments)
        if(!(f.bit&removed)&&close(f))possible|=f.bit;
    if(!possible)return 0;
    if(!face&&removed&&!(possible&(possible-1)))return possible;
    // The full fruit stand and moving rigs can have details absent from the
    // split model. Never route those hits to an arbitrary empty box corner.
    for(int i=0;i<int(cut.fragments.size());i++){
        const auto& f=cut.fragments[i];
        if(!(possible&f.bit)||!close(f))continue;
        const auto& mesh=scene.meshes[f.draw.mesh];
        for(uint32_t k=mesh.start;k+2<mesh.start+mesh.count;k+=3){
            V a=at(scene,f.draw,k),b=at(scene,f.draw,k+1),c=at(scene,f.draw,k+2);
            V lo=simd_min(a,simd_min(b,c)),hi=simd_max(a,simd_max(b,c));
            if(len2(hit-simd_clamp(hit,lo,hi))>slack*slack)continue;
            V point=onTriangle(hit,a,b,c);
            if(len2(point-hit)>slack*slack)continue;
            if(face){
                V normal=unit(crossp(b-a,c-a));
                if(len2(normal)<.5f)continue;
                const auto& va=scene.vertices[scene.indices[k]];
                V grain=alongGrain(b-a,c-a,va,scene.vertices[scene.indices[k+1]],scene.vertices[scene.indices[k+2]]);
                *face={f.bit,i,point,normal,grain,Surface(va.params&255)};
            }
            return f.bit;
        }
    }
    return 0;
}

// Re-score only the *other* cells of one direct cut. For small stock, the
// narrow phase is affordable here once per bite, never in the movement loop.
// The fixed-size fallback still uses the exact same slots and popcount.
struct SplitOrder {
    std::array<float,32> cost{};
    bool active=false;
    void measure(const Scene& scene,const CutPattern& cut,uint32_t removed,
                 const Contact& hit,float extent,bool timber){
        if(hit.part<0||extent<.001f)return;
        const auto& origin=cut.fragments[hit.part].bounds;
        const bool grain=timber&&(hit.material==Timber||hit.material==Boards||
                         hit.material==Jade||hit.material==Peeling||hit.material==Bark);
        // Either measure every eligible surface or use the same box metric
        // for all. Running out halfway would favour the later slot numbers.
        uint32_t work=0;
        for(const auto& f:cut.fragments)if(!(f.bit&removed)){
            work+=scene.meshes[f.draw.mesh].count;
            if(work>12288)break;
        }
        cost.fill(1.e20f);active=true;
        for(int i=0;i<cut.groups;++i){
            if(removed&cut.fragments[i].bit)continue;
            for(int k=i;k>=0;k=cut.fragments[k].next){
                const auto& f=cut.fragments[k];
                const auto& b=f.bounds;
                V delta=simd_clamp(hit.point,b.l,b.h)-hit.point;
                float d2=len2(delta);
                if(work<=12288){
                    d2=1.e25f;
                    const auto& mesh=scene.meshes[f.draw.mesh];
                    for(uint32_t j=mesh.start;j+2<mesh.start+mesh.count;j+=3){
                        V a=at(scene,f.draw,j),u=at(scene,f.draw,j+1),w=at(scene,f.draw,j+2);
                        V lo=simd_min(a,simd_min(u,w)),hi=simd_max(a,simd_max(u,w));
                        if(len2(hit.point-simd_clamp(hit.point,lo,hi))>=d2)continue;
                        V q=onTriangle(hit.point,a,u,w)-hit.point;
                        float gap=len2(q);
                        if(gap<d2){delta=q;d2=gap;}
                    }
                    if(d2>=1.e24f)continue;
                }
                // A fracture running along fibres costs less than crossing
                // them. A disconnected bracket or the opposite wall costs more.
                V gap=simd_max(O,simd_max(origin.l-b.h,b.l-origin.h));
                V weighted=grain?delta-hit.grain*(.41f*dotp(hit.grain,delta)):delta;
                float thickness=fabsf(dotp(delta,hit.normal));
                float value=len(weighted)+.41f*thickness+.72f*len(gap)
                    +.083f*len(f.pivot-hit.point)-.029f*std::min(f.radius,extent*.32f);
                cost[i]=std::min(cost[i],value);
            }
        }
    }
};
}
