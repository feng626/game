#pragma once
#include "Mesh.hpp"
#include <cassert>

namespace alley::darkroom {
namespace wallpress {
inline constexpr float shop=-2.6275f,studio=-2.7425f,skirt=.163f,bevel=.158f,line=1.18f;
inline constexpr float south=-5.02f,north=-3.51f,height=1.48f;

// A column through the plaster, two beds of earth, a bamboo lath and the
// reverse skim. Each adjoining cell reconstructs the same knots in lot space.
using Knot=std::array<V,6>;
inline Knot layers(V p,uint32_t key){
    Random r{key*2945100919u};
    bool edge=p.y==south||p.y==north||p.z==0||p.z==height;
    V shift=edge||p.z==bevel||p.z==skirt?O:r.box(0,.0075f,.007f);
    float a=r.rnd(.011f,.023f),b=r.rnd(.042f,.055f),c=b+r.rnd(.010f,.017f);
    float d=r.rnd(.012f,.024f);
    // Intermittent woven laths. Where the bamboo runs out inside the
    // clay, collapse the band to a single edge and let its ends taper.
    const V core=p-X*b+shift;
    float weave=(p.z+.024f*p.y)*7.4f;
    bool cane=!edge&&fabsf(weave-roundf(weave))<.236f;
    return {p,p-X*a+shift*.66f,core,cane?p-X*c+shift*.8f:core,
            v(studio+d,p.y,p.z)-shift*.52f,v(studio,p.y,p.z)};
}
inline Knot corner(int u,int w){
    uint32_t key=1+u+9*w;
    Random r{key*2654435761u};
    float y=u==0?south:u==8?north:mix(south,north,u*.125f)+r.rnd(-.026f,.026f);
    float z=w==0?0:w==8?height:w==1?r.rnd(.188f,.214f):w*(height*.125f)+r.rnd(-.024f,.024f);
    return layers(v(shop,y,z),key);
}
inline V moulding(V p){
    p.x=p.z==skirt?-2.565f:-2.560f;
    return p;
}

// Triangulate the outline in YZ. The concave nicks can reach behind a fan
// centre. Preserve collinear rim points so the two skins share every edge.
struct Face {
    std::array<V,20> loop{};
    int count=0;
    static float turn(V a,V b,V c){
        V d=b-a,e=c-a;return d.y*e.z-e.y*d.z;
    }
    void skin(Builder& b,float low,float high,V normal,Mat m,bool woodwork=false)const{
        std::array<V,20> p;
        int n=0;
        for(int j=0;j<count;j++){
            V q=loop[j];
            if(q.z<low||q.z>high)continue;
            if(normal.x<0)q.x=studio;
            if(woodwork)q=moulding(q);
            p[n++]=q;
        }
        if(n<3)return;
        uint32_t start=uint32_t(b.vertices.size());
        int ids[20];
        for(int k=0;k<n;k++){
            ids[k]=k;
            b.vertex(p[k],normal,uv(p[k].y,-p[k].z),m);
        }
        while(n>2){
            int ear=-1;
            float best=0;
            for(int j=0;j<n;j++){
                int i=ids[(j+n-1)%n],k=ids[j],l=ids[(j+1)%n];
                V a=p[i],q=p[k],c=p[l];
                float area=turn(a,q,c);
                if(area<=1.e-9f)continue;
                float score=area/(len2(a-q)+len2(c-q)+len2(c-a));
                if(score<=best)continue;
                bool free=true;
                for(int h=0;h<n;h++){
                    int t=ids[h];
                    if(t==i||t==k||t==l)continue;
                    V d=p[t];
                    if(turn(a,q,d)>=-1.e-9f&&turn(q,c,d)>=-1.e-9f&&turn(c,a,d)>=-1.e-9f){
                        free=false;break;
                    }
                }
                if(free){best=score;ear=j;}
            }
            assert(ear>=0);
            if(ear<0)return;
            int i=ids[(ear+n-1)%n],k=ids[ear],l=ids[(ear+1)%n];
            if(normal.x<0)std::swap(i,l);
            b.triI(start+i,start+k,start+l);
            for(int j=ear+1;j<n;j++)ids[j-1]=ids[j];
            --n;
        }
    }
};

// Endpoints, random stream and diagonals use one canonical direction. Only
// the traversal and winding change when a neighbour requests the other side.
inline void seam(Builder& b,Face& face,int u,int w,bool up,bool reverse){
    uint32_t key=101u+u+9*w+81*up;
    Random r{key*2654435761u};
    bool outside=up?(u==0||u==8):(w==0||w==8);
    Knot begin=corner(u,w),end=corner(u+!up,w+up);
    V from=begin[0],to=end[0];
    Knot path[6];
    path[0]=begin;
    int n=1;
    auto add=[&](V p){
        path[n]=layers(p,1000u+8*key+n);++n;
    };
    float sign=r.integer(2)?1.f:-1.f;
    if(up&&w==0){
        if(!outside){
            float a=from.y+sign*r.rnd(.012f,.024f);
            add(v(shop,a,r.rnd(.045f,.068f)));
            float c=mix(from.y,to.y,.58f)-sign*r.rnd(.008f,.019f);
            add(v(shop,c,r.rnd(.105f,.125f)));
        }
        V a=path[n-1][0];
        for(float z:{bevel,skirt})add(v(shop,mix(a.y,to.y,(z-a.z)/(to.z-a.z)),z));
    }else if(up&&w==6){
        float y=mix(from.y,to.y,(line-from.z)/(to.z-from.z));
        add(v(shop,y+(outside?0:sign*r.rnd(.009f,.024f)),line));
        if(!outside)add(v(shop,mix(y,to.y,.52f)-sign*r.rnd(.009f,.024f),mix(line,to.z,.52f)));
    }else if(!outside){
        int roll=r.integer(12),teeth=roll<4?1:roll<11?2:3;
        for(int j=1;j<=teeth;j++){
            float t=(j+r.rnd(-.18f,.18f))/(teeth+1);
            V p=mix(from,to,t);
            float jag=sign*(j%2?1:-1)*r.rnd(.012f,.029f);
            if(up)p.y+=jag;
            else p.z=w==1?std::max(.175f,p.z+jag):p.z+jag;
            add(p);
        }
    }
    path[n++]=end;
    auto triangle=[&](V a,V q,V c,Mat m){
        if(reverse)std::swap(q,c);
        b.tri(a,q,c,m);
    };
    auto strip=[&](V a,V c,V d,V e,Mat m){
        // Flat returns can share their vertices. Preserve the facet normals
        // on bent plaster where the two halves catch light independently.
        V lhs=unit(crossp(c-a,d-a)),rhs=unit(crossp(d-a,e-a));
        if(dotp(lhs,rhs)>.9999f){
            if(reverse)std::swap(c,e);
            b.quad(a,c,d,e,m,reverse?-lhs:lhs);
        }else{
            triangle(a,c,d,m);triangle(a,d,e,m);
        }
    };
    for(int j=0;j<n-1;j++){
        int k=reverse?n-2-j:j;
        const Knot& a=path[k];const Knot& c=path[k+1];
        face.loop[face.count++]=reverse?c[0]:a[0];
        Random grit{(key*17+k)*2246822519u};
        float y=(a[0].y+c[0].y)*.5f;
        bool batten=fabsf(y+4.73f)<.041f||fabsf(y+3.99f)<.039f;
        Mat clay(0xa37957,Plaster,.33f,.91f);
        Mat sliver=wood(0xe0b36b,.21f),oak=wood(0x87502e,.26f);
        strip(a[0],a[1],c[1],c[0],Mat(0xf2dfba,Plaster,.39f,.87f).tint(grit.rnd(.91f,1.04f)));
        strip(a[1],a[2],c[2],c[1],(batten?oak:clay).tint(grit.rnd(.79f,1.1f)));
        Mat slat=(batten?oak:sliver).tint(grit.rnd(.86f,1.07f));
        if(a[2].x!=a[3].x)triangle(a[2],a[3],c[3],slat);
        if(c[2].x!=c[3].x)triangle(a[2],c[3],c[2],slat);
        strip(a[3],a[4],c[4],c[3],(batten?oak:clay).tint(grit.rnd(.67f,.94f)));
        strip(a[4],a[5],c[5],c[4],Mat(0xe2c9a5,Plaster,.35f,.89f).tint(grit.rnd(.84f,1.04f)));
        if(a[0].z<=skirt&&c[0].z<=skirt)
            strip(moulding(a[0]),a[0],c[0],moulding(c[0]),wood(0xbf8651,.26f));
    }
}
} // namespace wallpress

// Append one solid to the active mesh in absolute shop coordinates.
inline void plasterCell(Builder& b,int id){
    if(id<0||id>=64)return;
    namespace wp=wallpress;
    int u=id%8,w=id/8;
    wp::Face panel;
    wp::seam(b,panel,u,w,false,false);
    wp::seam(b,panel,u+1,w,true,false);
    wp::seam(b,panel,u,w+1,false,true);
    wp::seam(b,panel,u,w,true,true);
    panel.skin(b,0,wp::height,-X,Mat(0x9c4135,Plaster,2.46f,.87f));
    panel.skin(b,wp::skirt,wp::line,X,Mat(0x538373,Plaster,1.95f,.84f));
    panel.skin(b,wp::line,wp::height,X,Mat(0xe9cca5,Plaster,2.46f,.87f));
    if(w==0){
        Mat walnut=wood(0x8a542e,.68f);
        panel.skin(b,0,wp::bevel,X,walnut,true);
        panel.skin(b,wp::bevel,wp::skirt,unit(X+Z),walnut,true);
        float y0=wp::north,y1=wp::south;
        for(int i=0;i<panel.count;i++)if(panel.loop[i].z==wp::skirt){
            y0=std::min(y0,panel.loop[i].y);y1=std::max(y1,panel.loop[i].y);
        }
        b.quad(v(wp::shop,y0,wp::skirt),v(-2.565f,y0,wp::skirt),v(-2.565f,y1,wp::skirt),v(wp::shop,y1,wp::skirt),walnut);
    }
}
} // namespace alley::darkroom
