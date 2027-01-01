#pragma once
#include "Mesh.hpp"
namespace alley::folding {
// One continuous lower pan. It retains the flat wheel shelf and the brass
// roll of the original two castings, without the two buried cap faces.
inline void pan(Builder& b,float width,Mat green,Mat brass){
    struct Course{float z,r,g;};
    constexpr Course rings[]={{.0565f,.020f,0},{.0624f,.006f,0},{.0765f,0,0},
                              {.125f,0,0},{.132f,.005f,1},{.1405f,0,1},
                              {.1555f,0,1},{.166f,.005f,1},{.1695f,.014f,1}};
    auto radial=[](int k){return heading(pi*.5f-(2*(k/3)+k%3)*(pi*.25f));};
    auto point=[&](Course q,int i){
        float x=width*.5f+.0135f+.0125f*q.g-.117f;
        V c=v(i<3||i>=9?x:-x,.022f+.014f*q.g+(i<6?1.f:-1.f)*(.309f+.007f*q.g),q.z);
        return c+radial(i)*(.117f-q.r);
    };
    auto cap=[&](Course q,V n,Mat m){
        for(int i=0;i<12;i++){
            V p=point(q,i);
            auto a=b.vertex(p,n,b.flat(p,n),m);
            if(i>1){if(n.z<0)b.triI(a-i,a,a-1);else b.triI(a-i,a-1,a);}
        }
    };
    cap(rings[0],-Z,green);
    for(int j=1;j<9;j++){
        V prev=point(rings[j-1],0);float u=0;
        for(int k=0;k<=12;k++){
            int i=k%12;
            V p=point(rings[j-1],i),q=point(rings[j],i),r=radial(i);
            V normal=unit(r*(q.z-p.z)-Z*dotp(r,q-p));
            Mat m=j<4?green.edge(j<3?.38f:.08f):brass;
            u+=len(p-prev);prev=p;
            auto a=b.vertex(p,normal,uv(u,-p.z),m);
            b.vertex(q,normal,uv(u,-q.z),m);
            if(k)b.quadI(a-2,a,a+1,a-1);
        }
    }
    cap(rings[8],Z,brass);
}
// Open-backed slide: the ground glass itself closes the central window.
inline void rebate(Builder& b,Mat hide,Mat felt){
    struct Band{float x,y,h,cut;};
    constexpr Band frame[]={{.36f,-.439f,.227f,.008f},{.3715f,-.453f,.2385f,.012f},
                            {.3715f,-.472f,.2385f,.012f},{.3595f,-.4835f,.2265f,.010f},
                            {.262f,-.4835f,.2015f,.006f},{.258f,-.491f,.1975f,.005f},
                            {.226f,-.491f,.163f,.004f}};
    auto p=[](Band q,int i){
        V a=v(q.x,q.y,q.h);
        if(i==0||i==3||i==4||i==7)a.z-=q.cut;else a.x-=q.cut;
        if(i>=2&&i<6)a.x=-a.x;
        if(i>=4)a.z=-a.z;
        return a+Z*.446f;
    };
    for(int j=1;j<7;j++)for(int i=0;i<8;i++){
        int k=(i+1)%8;
        b.quad(p(frame[j-1],i),p(frame[j-1],k),p(frame[j],k),p(frame[j],i),j<5?hide:felt);
    }
}
// In the camera's original body coordinates. The bellows and brass stays
// are also cuttable props, so the player's fittings ride on the upper jaw.
inline void casework(Builder& b,V dim){
    const Mat port(0x71342f,Rubber,.192f,.76f),welt(0x99533a,Rubber,.25f,.69f),
              edge(0x482324,Rubber,.17f,.81f),grip(0x99472d,Rubber,.235f,.62f),
              bronze=steel(0xc79d68,.55f),aged=steel(0x976437,.61f),slot=tire(0x44291e);
    auto fastener=[&](V base,float end,float radius){
        // Short journals are seated through a pad or a folding stay.
        // The indented line on each screw is wide enough for the side view.
        float ry=radius*dim.x/dim.y,rz=radius*dim.x/dim.z;
        auto start=uint32_t(b.vertices.size());
        for(int j=0;j<8;j++){
            float a=tau*(j+.5f)/8;
            V t=v(0,cosf(a),sinf(a)),q=t*v(0,ry,rz);
            b.vertex(base+q,t,uv(q.y,q.z),aged);
            b.vertex(v(end-.005f,base.y,base.z)+q,t+X,uv(q.y,q.z),aged);
            b.vertex(v(end,base.y,base.z)+q*.82f,X+t*.2f,uv(q.y,q.z),bronze);
            auto i=start+3*j,k=start+3*((j+1)%8);
            b.quadI(i,k,k+1,i+1);b.quadI(i+1,k+1,k+2,i+2);
            if(j>0&&j<7)b.triI(start+2,i+2,k+2);
        }
        V c=v(end+.0008f,base.y,base.z),a=v(0,ry*.55f,rz*.245f),d=v(0,-ry*.046f,rz*.115f);
        b.quad(c-a-d,c+a-d,c+a+d,c-a+d,slot,X);
    };
    for(float side:{-1.f,1.f})b.at(scale(v(side,1,1)),[&]{
        // Bevel, worn edge and dark pressed groove share their boundaries.
        auto seam=[](float x,float inset,int i){
            V p=v(x,.218f-inset,.306f-inset);
            p[1+((i+1)/2+1)%2]-=.031f-.44f*inset;
            if(i>=2&&i<6)p.y=-p.y;
            if(i>=4)p.z=-p.z;
            return p+v(0,-.149f,.411f);
        };
        auto first=uint32_t(b.vertices.size());
        for(int j=0;j<4;j++)for(int i=0;i<8;i++){
            constexpr float height[]={.461f,.475f,.475f,.471f};
            constexpr float inset[]={0,.012f,.023f,.031f};
            V p=seam(height[j],inset[j],i);
            V n=X+v(0,p.y+.149f,p.z-.411f)*(j==0?5.f:j==2?-1.6f:0.f);
            auto a=b.vertex(p,n,uv(p.y,-p.z),j==0?edge:j==1?welt:j==2?edge:port,j==0?.58f:1.f);
            auto k=i==7?a-7:a+1;
            if(j)b.quadI(a-8,k-8,k,a);
            if(j==3&&i>0&&i<7)b.triI(first+24,a,k);
        }
        // Short padded carrying strap with burnished rolled edges.
        for(int j=-3;j<=3;j++){
            float y=-.149f+j*.057f,x=.518f-.034f*smooth(0,2,std::abs(j));
            V c=v(x,y,.516f);
            for(int k=0;k<6;k++){
                float s=k<3?-1.f:1.f;
                int t=k<3?k:5-k;
                V p=c+v(t==2?0.f:t==1?-.005f:-.020f,0,s*(t==2?.037f:.052f));
                V n=v(t==0?-1.f:1.f,.25f*j,s*(t==2?.17f:.92f));
                auto a=b.vertex(p,n,uv(y,p.z),t==2?grip:t==1?welt:edge);
                auto h=k==5?a-5:a+1;
                if(j>-3)b.quadI(a-6,a,h,h-6);
                if(k>1&&(j==-3||j==3))b.triI(a-k,a-1,a);
            }
        }
        for(float sign:{-1.f,1.f})fastener(v(.462f,-.149f+sign*.143f,.516f),.494f,.022f);

        // Blind aperture stamp. Six offset embossing faces, no lettering.
        V seal=v(.471f,-.149f,.298f);
        auto petal=[&](int i,float r,float depth){
            float a=i*tau/6;
            return seal+v(depth,r*cosf(a),r*sinf(a)*dim.y/dim.z);
        };
        for(int j=0;j<6;j++){
            V a=petal(j,.071f,0),d=petal(j+1,.071f,0);
            V c=petal(j,.029f,.0016f),h=petal(j+1,.029f,.006f);
            b.quad(a,d,h,c,welt,unit(X+Y*((j%3-1)*.35f)));
        }

        // Keep the existing shaft, seat one pin in the timber shoulder
        // and the other through the front standard.
        V front=v(.268f,.344f,.175f),pivot=mix(v(.348f,.099f,.537f),front,.344f);
        b.block(v(.389f,.154f,pivot.z),v(.066f,.082f,.062f),aged);
        fastener(pivot-X*.013f,.436f,.029f);
        fastener(front-X*.018f,.287f,.025f);
    });
}
}
