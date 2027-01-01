#pragma once
#include "../Game/Mesh.hpp"
#include <cfloat>

namespace alley::render {
// Small CPU visibility buffer. Each cell stores the farthest corner of a
// solid occluder covering the *whole* cell. An unfilled pixel, a cut edge,
// an uncertain depth or a camera crossing always favours keeping a draw.
struct Occlusion {
    struct Face {V p[4]; float area2;};
    struct Range {uint32_t start=0,count=0;};
    std::vector<Range> ranges;
    std::vector<Face> faces;

    // The mesh stream already stores both triangles of each quad in order.
    // Keep only a handful of broad original panels per rigid mesh.
    void build(const Builder& s){
        ranges.resize(s.meshes.size());
        faces.clear();
        for(size_t i=0;i<s.meshes.size();++i){
            auto& mesh=s.meshes[i];
            if(mesh.cutout||mesh.film||mesh.count<6)continue;
            uint32_t first=uint32_t(faces.size());
            auto point=[&](unsigned j){auto p=s.vertices[j].p;return v(p.x,p.y,p.z);};
            for(uint32_t j=mesh.start;j+5<mesh.start+mesh.count;j+=3){
                auto q=s.indices.data()+j;
                if(q[0]!=q[3]||q[2]!=q[4])continue;
                V a=point(q[0]),b=point(q[1]),c=point(q[2]),d=point(q[5]);
                float area2=len2(crossp(c-a,d-b));
                if(area2>.0004f)faces.push_back({{a,b,c,d},area2});
                j+=3;
            }
            uint32_t count=uint32_t(faces.size())-first;
            if(count>24){
                std::partial_sort(faces.begin()+first,faces.begin()+first+24,faces.end(),
                                   [](const auto& a,const auto& b){return a.area2>b.area2;});
                faces.resize(first+24);count=24;
            }
            ranges[i]={first,count};
        }
    }
    static constexpr int cols=56,rows=36;
    float limit[rows][cols];
    int filled=0;
    M camera;
    V ex,ey,ez;
    V2 pad;
    float guard=0;
    void clear(M view,V2 pixel){
        camera=view;
        auto tr=simd_transpose(view);
        ex=simd_abs(tr.columns[0].xyz);
        ey=simd_abs(tr.columns[1].xyz);
        ez=simd_abs(tr.columns[3].xyz);
        pad=uv(1.f/cols,1.f/rows)+pixel*3.3f;
        // Convert a depth-buffer separation to eye distance. Avoid
        // comparing nearly coincident remote geometry in a long frustum.
        float bias=simd_dot(tr.columns[2].xyz,tr.columns[3].xyz)*view.columns[3].w-view.columns[3].z;
        guard=4.e-6f/std::max(.000001f,bias);
        filled=0;
        for(auto& row:limit)std::fill_n(row,cols,FLT_MAX);
    }
    static V2 cell(V2 p){return (p+1.f)*uv(cols*.5f,rows*.5f);}
    void add(int id,const M& m,V center,V extent){
        const auto r=ranges[id];
        if(!r.count)return;
        auto p=camera*w4(center,1);
        float near=p.w-dotp(ez,extent);
        if(near>0&&(dotp(ex,extent)<near*.018f||dotp(ey,extent)<near*.025f))return;
        auto clip=camera*m;
        for(unsigned i=r.start;i<r.start+r.count;++i){
            const Face& face=faces[i];
            V2 q[4];float far=0;
            bool clipped=false;
            for(int j=0;j<4;++j){
                auto v=clip*w4(face.p[j],1);
                if(v.z<=.0001f||v.w<=v.z){clipped=true;break;}
                q[j]=v.xy/v.w;
                far=std::max(far,v.w);
            }
            if(clipped)continue;
            V2 lo=simd_max(uv(-1,-1),simd_min(simd_min(q[0],q[1]),simd_min(q[2],q[3])));
            V2 hi=simd_min(uv(1,1),simd_max(simd_max(q[0],q[1]),simd_max(q[2],q[3])));
            if(simd_any(hi-lo<2.f*pad))continue;
            // A common strictly interior half space for each side. Both
            // triangles must have the same winding and a convex perimeter.
            V4 a,b,c;
            V2 e0=q[1]-q[0],e1=q[2]-q[1];
            float sign=e0.x*e1.y>e0.y*e1.x?1.f:-1.f;
            bool convex=true;
            for(int j=0;j<4;++j){
                V2 d=q[(j+1)%4]-q[j];
                V2 n=uv(-d.y,d.x)*sign;
                if(simd_dot(n,q[(j+2)%4]-q[j])<.00001f){convex=false;break;}
                a[j]=n.x;b[j]=n.y;
                c[j]=-simd_dot(n,q[j])-simd_dot(simd_abs(n),pad)-.000003f;
            }
            if(!convex)continue;
            if(far*guard>.5f)continue;
            far=far*1.002f/(1.f-guard*far)+.013f;
            int x0=int(cell(lo).x),x1=int(cell(hi).x);
            int y0=int(cell(lo).y),y1=int(cell(hi).y);
            for(int y=y0;y<y1;++y){
                V4 row=c+b*((2.f*y+1.f)/rows-1.f);
                for(int x=x0;x<x1;++x){
                    auto& depth=limit[y][x];
                    if(far>=depth||simd_any(row+a*((2.f*x+1.f)/cols-1.f)<0.f))continue;
                    if(depth==FLT_MAX)++filled;
                    depth=far;
                }
            }
        }
    }
    bool hidden(V center,V extent)const{
        if(!filled)return false;
        auto p=camera*w4(center,1);
        V h=extent+.015f;
        float delta=dotp(ez,h);
        if(p.w<=delta+.057f)return false;
        V2 span=uv(dotp(ex,h),dotp(ey,h));
        V2 front=uv(p.w-delta,p.w-delta),back=uv(p.w+delta,p.w+delta);
        V2 lo=cell(simd_max(uv(-1,-1),simd_min((p.xy-span)/front,(p.xy-span)/back)));
        V2 hi=cell(simd_min(uv(1,1),simd_max((p.xy+span)/front,(p.xy+span)/back)));
        if(simd_any(hi<=lo))return false;
        float near=p.w-delta;
        for(int y=int(lo.y);y<=std::min(rows-1,int(hi.y));++y)
            for(int x=int(lo.x);x<=std::min(cols-1,int(hi.x));++x)
                if(limit[y][x]>=near)return false;
        return true;
    }
};
}
