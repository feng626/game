#pragma once
#include "World.hpp"

namespace alley::street {
// Reserve the levelling stones in the existing pavement draw. The actual
// planter poses are authored a few lines later, after the shop fronts have
// consumed their random samples. Never predict or replay that stream.
struct PotSeats {
    static constexpr int capacity=2*4*2+3; // two verges, four shops, plus the row next to the crates
    static constexpr int sides=8;
    uint32_t first=0;
    void lay(Builder& b){
        first=uint32_t(b.vertices.size());
        for(int n=0;n<capacity;n++){
            Mat stonework=stone(n%3==0?0x89725a:0x827769,.49f);
            uint32_t c=uint32_t(b.vertices.size());
            b.vertex(O,Z,uv(.5f,.5f),stonework,.47f);
            for(int i=0;i<sides;i++){
                float a=(i+.5f)*tau/sides;
                V u=v(cosf(a),sinf(a));
                V2 map=uv(.5f+.16f*u.x,.5f+.16f*u.y);
                b.vertex(u*.120f,Z,map,stonework,.74f);
                b.vertex(u*.129f-Z*.007f,unit(u+Z*.79f),map,stonework,1.f);
                b.vertex(u*.129f-Z*.078f,u,map+uv(.0f,.074f),stonework,.55f);
            }
            for(int i=0;i<sides;i++){
                auto j=c+1+i*3,k=c+1+((i+1)%sides)*3;
                b.triI(c,j,k);
                b.quadI(j,j+1,k+1,k);
                b.quadI(j+1,j+2,k+2,k+1);
            }
        }
    }
    void settle(Scene& scene,size_t start)const{
        int n=0;
        for(size_t j=start;j<scene.sites.size()&&n<capacity;j++){
            const Site& s=scene.sites[j];
            if(s.kind!=K::Pot||s.group<0)continue;
            const auto& group=scene.groups[s.group];
            if(group.empty()||group.front().mesh!=scene.treePot)continue;
            const M& pose=group.front().transform;
            // The whole foot stays level. Sink the bevel's skirt into both
            // ends of the slope, leaving the 20-sided pot free to tip.
            V centre=pt(pose)+Z*.0004f;
            float scale=len(vec(pose,X));
            constexpr int stride=1+3*sides;
            for(int k=0;k<stride;k++){
                auto& p=scene.vertices[first+n*stride+k].p;
                p={centre.x+scale*p.x,centre.y+scale*p.y,centre.z+p.z};
            }
            ++n;
        }
    }
};

// Land.cpp supplies the earth rectangles. Seat their cut stone edges on
// the same grade. Only stone, turned earth and weeds outlive the tree.
inline void bed(Builder& b,V trunk,int id){
    const bool inLane=id==0;
    const float earth=inLane?.0005f:.118f;
    float x0=trunk.x-.43f,x1=trunk.x+.45f;
    if(!inLane){
        if(trunk.x<0)x1=std::min(x1,-3.449f);
        else x0=std::max(x0,3.449f);
    }
    float y0=inLane?1.10f:trunk.y-.49f,y1=std::min(16.842f,trunk.y+.491f);
    auto at=[&](V p,float h){return road(p.x,p.y,earth+h);};
    V up=unit(v(0,.145f,1));
    const Mat edge=stone(id%2?0x947e62:0x9a896e,.73f);
    const Mat soil(0x785638,Grit,.61f,.96f);
    constexpr float lip=.054f;
    // Pair of quietly mismatched stones on each side, with dark raked joints.
    auto coping=[&](V begin,V end,int side){
        V axis=unit(end-begin),across=crossp(Z,axis);
        V split=mix(begin,end,.45f+.077f*sinf(1.73f*id+side));
        for(int n=0;n<2;n++){
            V a=n?split+axis*.003f:begin,d=n?end:split-axis*.003f;
            float h=(inLane?.010f:.014f)+.0015f*cosf(id+side*2+n);
            Mat cap=edge.tint(.90f+.09f*cosf(id+side*1.71f+n));
            V w=across*lip,in=across*.007f;
            V p=at(a,h-.005f),q=at(d,h-.005f);
            b.quad(at(a,-.022f),at(d,-.022f),q,p,cap.tint(.69f));
            b.quad(p,q,at(d+in,h),at(a+in,h),cap.tint(1.09f));
            b.quad(at(a+in,h),at(d+in,h),at(d+w,h),at(a+w,h),cap,up);
            b.quad(at(a+w,h),at(d+w,h),at(d+w,-.002f),at(a+w,-.002f),cap.tint(.53f));
            for(V u:{a,d})
                b.quad(at(u,-.014f),at(u+w,-.014f),at(u+w,h),at(u,h-.005f),soil);
        }
    };
    coping(v(x0,y0),v(x1,y0),0);
    coping(v(x1,y0+lip),v(x1,y1-lip),1);
    coping(v(x1,y1),v(x0,y1),2);
    coping(v(x0,y1-lip),v(x0,y0+lip),3);

    // A low irregular mound, pinched in on the kerb side. Stop the outer
    // edge underneath the soil, even where the road drops past the studio.
    auto border=[&](int n){
        float a=(n%14)*(tau/14)+.27f*id;
        V p=trunk+heading(a)*(.389f+.036f*sinf(3*a+id));
        return v(clamp(p.x,x0+.05f,x1-.05f),clamp(p.y,y0+.05f,y1-.05f));
    };
    V centre=at(trunk,.059f);
    for(int n=0;n<14;n++){
        V a=border(n),d=border(n+1);
        V l=at(mix(xy(trunk),a,.78f),.026f),r=at(mix(xy(trunk),d,.78f),.026f);
        b.tri(centre,r,l,soil.tint(.72f));
        b.quad(l,r,at(d,-.006f),at(a,-.006f),soil.tint(.94f+.065f*cosf(n+id)),up);
    }
    // Keep the middle clear for the roots and the empty pit after a bite.
    for(int n=0;n<3;n++){
        float x=n==1?x1-.089f:x0+.089f;
        float y=(n==2?y1-.091f:y0+.091f)+.016f*sinf(id+n);
        V toe=at(v(x,y),-.003f);
        for(int k=-1;k<=1;k++){
            float a=id*1.58f+k*1.87f+.71f*n;
            V mid=toe+heading(a)*.022f+Z*(.031f+.009f*sinf(n+a));
            V width=across(a)*.008f;
            V top=mid+heading(a)*.047f+Z*(.012f+.027f*cosf(a));
            Mat grass(k?0x667035:0x86914a,Leaf,1,.83f);
            b.tri(toe,mid-width,mid+width,grass.tint(.74f));
            b.tri(mid+width,mid-width,top,grass,up);
        }
    }
}

// The curbside door on the westbound coach lands at x = 3.305 - .518.
// Two worn returns frame it, clear of the zebra paint beginning at 19.536.
inline void boarding(Builder& b){
    V post=road(2.74f,19.34f),up=unit(v(0,.145f,1));
    auto pave=[](V p,float z){return road(p.x,p.y,z);};
    Mat iron(0x605948,WornSteel,.5f,.73f,.29f),wear(0xcaaa66,Paving,.99f,.87f);
    // A level seat under the cast foot, splayed skirt following the incline.
    // Only a flush socket is left when the post is swallowed.
    auto edge=[&](int i){
        V u=heading((i%12)*tau/12);
        return std::array<V,3>{post+u*.115f+Z*.021f,post+u*.133f+Z*.016f,
                               pave(post+u*.167f,-.003f)};
    };
    for(int i=0;i<12;i++){
        auto p=edge(i),q=edge(i+1);
        b.tri(post+Z*.021f,q[0],p[0],iron.tint(.49f),Z);
        b.quad(p[0],q[0],q[1],p[1],iron.tint(1.22f));
        b.quad(p[1],q[1],q[2],p[2],iron);
    }
    for(int d:{-1,1}){
        float x=2.787f+d*.38f;
        auto p=[&](float u,float t){return road(x-d*u,19.474f-t,.0015f);};
        b.quad(p(0,0),p(.199f,0),p(.183f,.049f),p(0,.049f),wear,up);
        b.quad(p(0,.049f),p(.057f,.049f),p(.057f,.169f),p(0,.19f),wear.tint(.86f),up);
        b.quad(p(0,.203f),p(.057f,.191f),p(.057f,.40f),p(0,.377f),wear.tint(.68f),up);
    }
}
}
