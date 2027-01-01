#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {
inline void studioFloor(Builder& b) {
    constexpr float west=-5.82f,east=-2.7425f,back=-5.44f,front=-.27f,eave=-2.58f;
    constexpr float left=-5.26f,right=-4.02f,far=-4.22f,near=-2.98f; // open tree well
    Random wear{17031};
    auto fill=[&](float x,float y,float u,float w,Mat m){
        b.quad(v(x,y),v(u,y),v(u,w),v(x,w),m,Z);
    };

    // The two long runs lead to the street. Short boards bridge the ends of the well.
    Mat joint(0x503e32,Solid,1,.93f);
    auto boards=[&](float x,float y,float u,float w,int count,bool lengthwise){
        float a=lengthwise?x:y,c=lengthwise?u:w,s=lengthwise?y:x,t=lengthwise?w:u;
        auto strip=[&](float l,float r,float start,float end,Mat m){
            if(lengthwise)fill(l,start,r,end,m);
            else fill(start,l,end,r,m);
        };
        for(int i=0;i<count;i++){
            float end=i+1==count?c:mix(lengthwise?x:y,c,float(i+1)/count);
            auto plank=[&](float lo,float hi){
                float du=wear.rnd(),dv=wear.rnd();
                Mat m=Mat(0x90694c,Timber,1.04f,.69f).rotUV(lengthwise)
                    .pan(du,dv).tint(wear.rnd(.93f,1.06f));
                strip(a,a+.006f,lo,hi,m.tint(1.09f));
                strip(a+.006f,end-.005f,lo,hi,m);
            };
            if(lengthwise && i%3!=1){
                float cut=i%3==0?far:near;
                plank(s,cut-.0025f);
                strip(a,end-.005f,cut-.0025f,cut+.0025f,joint);
                plank(cut+.0025f,t);
            }else plank(s,t);
            strip(end-.005f,end,s,t,joint);
            a=end;
        }
    };
    boards(west,back,left,eave,3,true);
    boards(right,back,east,eave,6,true);
    boards(left,back,right,far,6,false);
    boards(left,near,right,eave,2,false);

    // Only one band of four-petal cement tiles under the eave. All pigments share
    // the floor plane, including the grout. No decals or second layer under them.
    Mat mortar(0x626d61,Solid,1,.91f), field(0x9fa895,Plaster,1.76f,.81f);
    auto flower=[&](float x,float y,float u,float w,Mat tile){
        V mid=v((x+u)*.5f,(y+w)*.5f),half=v((u-x)*.5f,(w-y)*.5f);
        V core[24],petal[24],rim[24];
        constexpr float radius[]={.29f,.60f,.78f,.82f,.78f,.60f};
        // Start at the lower right. Snap the outer square to the actual grout edges.
        for(int j=0;j<24;j++){
            V d=across((3-j)*pi/12);
            core[j]=mid+d*half*.17f;
            petal[j]=mid+d*half*radius[j%6];
            V r=mid+d*half/std::max(fabsf(d.x),fabsf(d.y));
            if(j<=6)r.x=u;
            if(j>=6 && j<=12)r.y=w;
            if(j>=12 && j<=18)r.x=x;
            if(j>=18 || !j)r.y=y;
            rim[j]=r;
        }
        for(int j=0;j<24;j++){
            int k=(j+1)%24;
            b.tri(mid,core[j],core[k],Mat(0xaf8252,Plaster,1.76f,.81f),Z);
            b.quad(core[j],petal[j],petal[k],core[k],field.tint(1.12f),Z);
            b.quad(petal[j],rim[j],rim[k],petal[k],tile,Z);
        }
    };
    float y=eave;
    for(int row=0;row<6;row++){
        float w=row==5?front:mix(eave,front,float(row+1)/6);
        fill(west,y,east,y+.005f,mortar);
        float x=west;
        for(int i=0;i<8;i++){
            float u=i==7?east:mix(west,east,float(i+1)/8);
            fill(x,y+.005f,x+.005f,w,mortar);
            float fade=wear.rnd(.969f,1.029f);
            if(row)fill(x+.005f,y+.005f,u,w,field.tint(fade));
            else flower(x+.005f,y+.005f,u,w,Mat(0x4c766f,Plaster,1.76f,.81f).tint(fade));
            x=u;
        }
        y=w;
    }

    // Close only the exposed edges and the underside. Leave the shaft clear at all depths.
    V drop=Z*.062f;
    Mat bed(0x554b3f,Solid,1,.92f);
    auto base=[&](float x,float y,float u,float w){
        b.quad(v(x,y)-drop,v(x,w)-drop,v(u,w)-drop,v(u,y)-drop,bed,-Z);
    };
    base(west,back,left,front); base(right,back,east,front);
    base(left,back,right,far); base(left,near,right,front);
    auto skirt=[&](V p,V q){b.quad(p-drop,q-drop,q,p,bed);};
    V outer[]={v(west,back),v(east,back),v(east,front),v(west,front)};
    V inner[]={v(left,far),v(left,near),v(right,near),v(right,far)};
    for(int i=0;i<4;i++){
        skirt(outer[i],outer[(i+1)%4]);
        skirt(inner[i],inner[(i+1)%4]);
    }
}
}
