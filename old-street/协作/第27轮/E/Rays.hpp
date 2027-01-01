#pragma once
#include "BodyProbe.hpp"
#include <numeric>

namespace check {
// No frame buffers or rasterizer. Cast independent line segments against
// the indexed model, inverting each instance transform only once per pose.
struct Ray {
    V a,d,inv;
    Ray(V origin,V direction):a(origin),d(direction){
        for(int i=0;i<3;i++)inv[i]=fabsf(d[i])<1e-17f?copysignf(1e17f,d[i]):1.f/d[i];
    }
    bool meets(const Bounds& b,float end)const{
        V x=(b.l-a)*inv,y=(b.h-a)*inv;
        V lo=simd_min(x,y),hi=simd_max(x,y);
        return std::max(std::max(lo.x,lo.y),std::max(0.f,lo.z))<=std::min(std::min(hi.x,hi.y),std::min(end,hi.z));
    }
};
struct Hit {
    float t=1.f;
    int draw=-1,id=-1,group=-1;
    unsigned index=0;
    bool ok()const{return draw>=0;}
};
struct Triangle {
    V a,u,w;
    unsigned j;
    float cast(const Ray& q,float maxT,float minT)const{
        V p=crossp(q.d,w);
        float det=dotp(u,p);
        if(fabsf(det)<1e-14f)return maxT;
        float f=1.f/det;
        V d=q.a-a;
        float b=dotp(d,p)*f;
        if(b<0||b>1)return maxT;
        V k=crossp(d,u);
        float c=dotp(q.d,k)*f;
        if(c<0||b+c>1)return maxT;
        float t=dotp(k,w)*f;
        return t>minT&&t<maxT?t:maxT;
    }
    V center3()const{return 3*a+u+w;}
};
struct Tree {
    struct Node {Bounds box;int left=0,right=0,start=0,count=0;};
    std::vector<Triangle> triangles;
    std::vector<Node> nodes;
    int build(int start,int end){
        Node n;Bounds centers;
        for(int i=start;i<end;i++){
            auto& f=triangles[i];
            n.box.add(f.a);n.box.add(f.a+f.u);n.box.add(f.a+f.w);centers.add(f.center3());
        }
        int ix=int(nodes.size());nodes.push_back({});
        if(end-start<=8){n.start=start;n.count=end-start;}
        else{
            V d=centers.size();
            int k=d.x>d.y?0:1;if(d.z>d[k])k=2;
            int half=(start+end)/2;
            std::nth_element(triangles.begin()+start,triangles.begin()+half,triangles.begin()+end,
                [k](const auto& a,const auto& b){return a.center3()[k]<b.center3()[k];});
            n.left=build(start,half);n.right=build(half,end);
        }
        nodes[ix]=n;return ix;
    }
    explicit Tree(const Scene& s,int id){
        auto m=s.meshes.at(id);
        auto p=[&](unsigned j){return point(s.vertices[s.indices[j]]);};
        for(unsigned j=m.start;j<m.start+m.count;j+=3){
            V a=p(j),u=p(j+1)-a,w=p(j+2)-a;
            if(len2(crossp(u,w))>1.e-23f)triangles.push_back({a,u,w,j});
        }
        build(0,int(triangles.size()));
    }
    void cast(int k,const Ray& r,float minT,Hit& hit)const{
        auto& n=nodes[k];if(!r.meets(n.box,hit.t))return;
        if(!n.count){
            cast(n.left,r,minT,hit);cast(n.right,r,minT,hit);return;
        }
        for(int j=n.start;j<n.start+n.count;j++){
            auto& tr=triangles[j];
            float t=tr.cast(r,hit.t,minT);
            if(t<hit.t){hit.t=t;hit.index=tr.j;}
        }
    }
};
struct Geometry:Vertices {
    std::map<int,Tree> trees;
    explicit Geometry(const Scene& s):Vertices(s){}
    const Tree& tree(int id){return trees.try_emplace(id,scene,id).first->second;}
    const Vertex& first(const Hit& h)const{assert(h.ok());return scene.vertices[scene.indices[h.index]];}
};
struct Instance {
    const Tree* tree;
    M local;
    Bounds world;
    int index,id,group;
    void cast(const Ray& r,float minT,Hit& hit)const{
        if(!r.meets(world,hit.t))return;
        float t=hit.t;
        tree->cast(0,Ray(pt(local,r.a),vec(local,r.d)),minT,hit);
        if(hit.t<t){hit.id=id;hit.group=group;hit.draw=index;}
    }
};
struct Sight {
    std::vector<Instance> nodes;
    Geometry& geo;
    explicit Sight(Geometry& b,const Groups& list):geo(b){
        for(int i=0;i<int(list.size());i++){
            int j=0;
            for(auto& d:list[i].list){
                auto box=b.scene.meshes.at(d.mesh).bounds;
                if(fabsf(simd_determinant(d.transform))<1e-18f){++j;continue;}
                Bounds world;
                for(float x:{box.l.x,box.h.x})for(float y:{box.l.y,box.h.y})for(float z:{box.l.z,box.h.z})
                    world.add(pt(d.transform,v(x,y,z)));
                nodes.push_back({&b.tree(d.mesh),simd_inverse(d.transform),world,j++,d.mesh,i});
            }
        }
    }
    Hit hit(V a,V p,float maxT=1.01f,float minT=0.f,int include=-1,int skip=-1)const{
        Ray r(a,p-a);Hit best;best.t=maxT;
        for(auto& n:nodes)if((include<0||n.group==include)&&n.group!=skip)n.cast(r,minT,best);
        return best;
    }
    // A hit inside an actual mesh edge is stronger evidence of contact than
    // overlapping projected bounds. A miss in this subsample is inconclusive.
    bool crosses(const Parts& first,int other)const{
        for(auto& d:first.list){
            const auto& mesh=geo.scene.meshes.at(d.mesh);
            auto p=[&](unsigned i){return pt(d.transform,point(geo.scene.vertices[geo.scene.indices[i]]));};
            for(unsigned j=mesh.start;j<mesh.start+mesh.count;j+=9){
                if(hit(p(j),p(j+1),.99998f,.00002f,other).ok())return true;
            }
        }
        return false;
    }
};
inline float seq(int index,int base){
    float f=1.f,s=0;
    for(;index;index/=base){f/=base;s+=f*(index%base);}
    return s;
}
inline V castAt(const Camera& c,float x,float y,float depth){
    float u=(2.f*x/W-1.f)*c.aspect*c.tangent,v=(1.f-2.f*y/H)*c.tangent;
    return c.eye+depth*(c.forward+c.right*u+c.up*v);
}
}
