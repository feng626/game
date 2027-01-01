#pragma once
#include "Mesh.hpp"

namespace alley::skyline {
// Build one continuous shell per bank, including a flat condensation base.
// The signed distances are evaluated at scene build time. No volume texture
// or ray loop is needed while the ferry is moving.
inline void cumulus(Builder& b,Random& stream,int bank){
    struct Puff { V centre,inv;float scale; };
    std::array<Puff,18> shape;
    auto add=[&](int index,V centre,V radius){
        shape[index]={centre,1.f/radius,simd_reduce_min(radius)};
    };
    for(int i=0;i<9;++i){
        int j=i-4;
        float s=1.172f-.155f*abs(j);
        V p=v(.211f*j,stream.rnd(-.062f,.06f),stream.rnd(.01f,.14f)*s);
        V r=v(stream.rnd(.274f,.414f),stream.rnd(.37f,.729f),stream.rnd(.18f,.436f))*s;
        r.y=std::min(.516f,r.y*.807f);
        r.z*=.82f+.45f*std::max(0.f,cosf(j*1.41f+bank*2.85f));
        r.z=std::min(r.z,.547f);
        add(i,p,r);
        float side=(i+bank)%2?1.f:-1.f;
        add(i+9,p+v(.06f,side*r.y*.78f,.082f),v(.191f,.159f,.168f)*(.67f+.42f*s));
    }
    auto field=[&](V p){
        float d=2.f;
        for(auto& puff:shape){
            float s=(len((p-puff.centre)*puff.inv)-1.f)*puff.scale;
            float fillet=std::max(.0f,.066f-fabsf(s-d));
            d=std::min(d,s)-3.787879f*fillet*fillet;
        }
        float floor=-.147f+.018f*sinf(12.4f*p.x+bank)+.011f*sinf(19.f*p.y+3.f*p.x);
        // Soft intersection at the base of the rising columns.
        float h=std::max(0.f,.092f-fabsf(floor-p.z-d));
        return std::max(d,floor-p.z)+2.71739f*h*h;
    };
    // Surface nets: each lattice cell receives the mean of its edge
    // crossings. Four adjacent cells share every sign-changing edge.
    constexpr int nx=30,ny=20,nz=15,axis[3]={1,nx,nx*ny};
    constexpr int total=nx*ny*nz;
    constexpr V step={.082f,.084f,.084f},origin={-1.189f,-.798f,-.336f};
    auto point=[](int i){return origin+step*v(i%nx,i/nx%ny,i/(nx*ny));};
    std::vector<float> density(total);
    std::vector<uint32_t> index(total,UINT32_MAX);
    for(int i=0;i<total;++i)density[i]=field(point(i));
    // A diagonal saddle would emit four triangles sharing one edge.
    // Seal the shallower air pocket on that grid face before tracing.
    // Only air can turn to cloud, so this terminates even for chains of
    // adjacent saddles. The outer ring stays entirely in positive space.
    bool changed;
    do{
        changed=false;
        for(int z=0;z<nz-1;z++)for(int y=0;y<ny-1;y++)for(int x=0;x<nx-1;x++){
            int i=x+nx*(y+ny*z);
            for(int j=0;j<3;++j){
                int a=i+axis[j],c=i+axis[(j+1)%3],d=a+c-i;
                bool inside=density[i]<0;
                if(inside!=(density[d]<0)||inside==(density[a]<0)||inside==(density[c]<0))continue;
                int u=inside?a:i,w=inside?c:d;
                density[density[u]<density[w]?u:w]=-.009f;
                changed=true;
            }
        }
    }while(changed);
    const Mat mist(0xf5ecdf,Landscape,1.f,203.f/255.f);
    for(int z=0;z<nz-1;z++)for(int y=0;y<ny-1;y++)for(int x=0;x<nx-1;x++){
        int i=x+nx*(y+ny*z),count=0;
        V mean=O;
        for(int ax=0;ax<3;ax++)for(int j=0;j<4;++j){
            int a=i+(j&1)*axis[(ax+1)%3]+(j>>1)*axis[(ax+2)%3],c=a+axis[ax];
            if((density[a]<0)==(density[c]<0))continue;
            mean+=mix(point(a),point(c),density[a]/(density[a]-density[c]));
            count++;
        }
        if(!count)continue;
        V p=mean/float(count);
        auto slope=[&](V d){return field(p+d*.029f)-field(p-d*.029f);};
        V normal=unit(v(slope(X),slope(Y),slope(Z)));
        // A broad backlight follows the thin lips, staying dim in the
        // valleys and under the deepest part of the bank.
        float thin=smooth(-.164f,-.01f,field(p-normal*.145f));
        auto id=b.vertex(p,normal,p.xy,mist.edge(1.f),.27f+.73f*thin);
        index[i]=id;
        for(int ax=0;ax<3;++ax){
            if((density[i]<0)==(density[i+axis[ax]]<0))continue;
            int a=axis[(ax+1)%3],c=axis[(ax+2)%3];
            if(i<a+c||index[i-a]==UINT32_MAX||index[i-c]==UINT32_MAX||index[i-a-c]==UINT32_MAX)continue;
            if(density[i]>0)std::swap(a,c);
            b.quadI(id,index[i-a],index[i-a-c],index[i-c]);
        }
    }
}
}
