#include "Play.hpp"

namespace alley {
namespace {
float cross2(V a,V b){return a.x*b.y-a.y*b.x;}
// The stacked wooden cases have their own yaw inside the lot. Their group
// bounds include empty corners and are only suitable for broad rejection.
bool placedBox(const Site& site){return site.kind==K::Box&&site.group>=0;}

// Clip an oriented box to the actual height of the character. A sloping
// roof over an empty shop mustn't turn back into a solid, full-height wall.
struct Footprint {
    V cloud[32],ring[66];
    int n=0,count=0;
    void vertex(V u){cloud[n++]=xy(u);}
    void add(V a){
        while(count>=2&&cross2(ring[count-1]-ring[count-2],a-ring[count-1])<=.000000061f)--count;
        ring[count++]=a;
    }
    void build(M frame,Bounds b,V center,float height){
        V points[8];
        for(int k=0;k<8;k++){
            V local=v(k&1?b.h.x:b.l.x,k&2?b.h.y:b.l.y,k&4?b.h.z:b.l.z);
            V q=pt(frame,local)-center;
            points[k]=q;
            if(q.z>=0&&q.z<=height)vertex(q);
        }
        for(int k=0;k<8;k++)for(int bit:{1,2,4}){
            if(k&bit)continue;
            V a=points[k],z=points[k+bit];
            for(float h:{0.f,height}){
                if((z.z>h)==(a.z>h))continue;
                vertex(mix(a,z,(h-a.z)/(z.z-a.z)));
            }
        }
        if(n<3)return;
        std::sort(cloud,cloud+n,[](V a,V b){return a.x<b.x||(a.x==b.x&&a.y<b.y);});
        for(int i=0;i<n;i++)add(cloud[i]);
        int lower=count;
        for(int i=n-2;i>=0;--i){
            V a=cloud[i];
            while(count>lower&&cross2(ring[count-1]-ring[count-2],a-ring[count-1])<=.000000061f)--count;
            ring[count++]=a;
        }
        count--;
    }
    float distance(V& normal)const{
        if(count<3)return 1e8f;
        float d2=1e20;
        bool inside=true;V best=O,out=O;
        for(int i=0;i<count;i++){
            V q=ring[i],e=ring[(i+1)%count]-q;
            float m=len2(e);if(m<1e-13f)continue;
            if(cross2(e,-q)<0)inside=false;
            V to=q+e*clamp(-dotp(q,e)/m);
            if(len2(to)<d2){
                d2=len2(to);best=to;out=v(e.y,-e.x);
            }
        }
        float d=sqrtf(d2);
        normal=d<.00001f?unit(out):(inside?best:-best)/d;
        return inside?-d:d;
    }
};
}
bool Game::fragmented(int id)const{
    if(id<0||!town[id].removed)return false;
    auto k=scene->sites[id].kind;
    return k!=K::Arch&&k!=K::Workshop&&scene->patterns[id].full!=town[id].removed;
}
V Game::nearestPiece(int j,V probe)const{
    M root=lotRoot(j);
    V q=pt(simd_inverse(root),probe);
    auto& cut=cutPattern(j);
    auto& state=town[j];
    bool oriented=state.removed&&placedBox(scene->sites[j]);
    float best=1e25f;V point=q;
    for(int k=0;k<cut.groups;k++){
        auto& part=cut.fragments[k];
        if(state.removed&part.bit)continue;
        V sample;
        if(oriented){
            const auto& b=scene->meshes[part.draw.mesh].bounds;
            const M& frame=part.draw.transform;
            sample=pt(frame,simd_clamp(pt(simd_inverse(frame),q),b.l,b.h));
        }else sample=simd_clamp(q,part.bounds.l,part.bounds.h);
        V delta=sample-q;
        delta.z*=.72f;
        float distance=len2(delta);
        if(distance<best){best=distance;point=sample;}
    }
    return pt(root,point);
}
bool Game::remnantContact(int j,float r,V& norm,float& distance)const{
    M root=lotRoot(j);
    auto& cut=cutPattern(j);auto& state=town[j];
    const auto& site=scene->sites[j];
    bool tree=site.group<0&&(site.kind==K::Tree||site.kind==K::Banyan);
    V trunk=tree?site.half/site.scale:O;
    float h=body==Body::Case?.327f:body==Body::Toy?.425f:.612f;
    const float top=size*h,footroom=.044f*size;
    V start=p+Z*footroom;
    distance=r+.0001f;
    bool any=false;
    for(int i=0;i<cut.groups;i++){
        const auto& piece=cut.fragments[i];
        if(piece.bit&state.removed)continue;
        Bounds bounds=piece.bounds;
        if(tree){
            // A canopy card has no solid core. Mixed bark/leaf slices can only
            // block the original trunk, clipped before the surviving wood leans.
            if(scene->meshes[piece.draw.mesh].cutout)continue;
            bounds.l=simd_max(bounds.l,-xy(trunk));
            bounds.h=simd_min(bounds.h,trunk+Z*trunk.z);
            if(simd_any(bounds.l>=bounds.h))continue;
        }
        V middle=pt(root,bounds.center())-start;
        float q=len(bounds.size())*.5f*site.scale;
        if(middle.z+q<0||middle.z-q>top||len2(xy(middle))>(r+q)*(r+q))continue;
        // A cap or a trim screw can be eaten, but cannot jam the player.
        if(q<r*.068f)continue;
        Footprint poly;
        if(placedBox(site))
            poly.build(root*piece.draw.transform,scene->meshes[piece.draw.mesh].bounds,start,top);
        else poly.build(root,bounds,start,top);
        V axis=O;
        float gap=poly.distance(axis);
        if(gap<distance&&len2(axis)>.5f){
            distance=gap;norm=axis;any=true;
        }
    }
    return any;
}
}
