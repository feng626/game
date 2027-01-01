#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {
inline void studioRoof(Builder& b) {
    constexpr float west=-5.858f, east=-2.746f, south=-2.578f, north=-.273f;
    constexpr float seat=-2.835f;
    struct Span {float lo,hi;};
    // The east muntin sits in the fall of the workshop eave shadow.
    constexpr Span bays[]={{-5.772f,-5.132f},{-5.088f,-4.278f},{-4.220f,-3.486f},{-3.446f,-2.925f}};
    constexpr Span rows[]={{-2.491f,-1.793f},{-1.747f,-1.082f},{-1.038f,-.362f}};
    constexpr float left=bays[0].lo, right=bays[3].hi, back=rows[0].lo, front=rows[2].hi;
    const Mat teak=wood(0x754627,.89f), dark=wood(0x4f342a,.77f), green=paint(0x33665d,.82f);
    const Mat verdigris=steel(0x53857b,.62f), brasswork=steel(0xc49350,.5f);
    const Mat putty(0xc1c5a9,Glaze,.45f,.58f), cutGlass=window(0x80bbb3);

    // A continuous north-facing pitch. Vertical end cuts keep all six
    // surfaces inside the jig even at the court and the shopfront.
    auto top=[](float y){return 3.022f-.055f*(y-north);};
    auto timber=[&](float x0,float x1,float y0,float y1,float low0,float low1,
                    float high0,float high1,Mat m) {
        V a=v(x0,y0,low0),c=v(x1,y0,low0),d=v(x1,y1,low1),e=v(x0,y1,low1);
        V f=v(x0,y0,high0),g=v(x1,y0,high0),h=v(x1,y1,high1),i=v(x0,y1,high1);
        b.quad(f,g,h,i,m,v(0,(high0-high1)/(y1-y0),1));
        b.quad(a,e,d,c,m,v(0,(low1-low0)/(y1-y0),-1));
        b.quad(a,f,i,e,m,-X); b.quad(c,d,h,g,m,X);
        b.quad(a,c,g,f,m,-Y); b.quad(e,i,h,d,m,Y);
    };
    auto strip=[&](float x0,float x1,float y0,float y1,float lo,float hi,Mat m) {
        timber(x0,x1,y0,y1,top(y0)+lo,top(y1)+lo,top(y0)+hi,top(y1)+hi,m);
    };
    // Level bearing below the pitched cheeks. The east flashing stops
    // at the pair of existing workshop uprights, not at the inner wall.
    for(Span s:{Span{west,left},Span{right,seat}}) {
        timber(s.lo,s.hi,south,north,2.970f,2.970f,top(south),top(north),teak.rotUV());
        strip(s.lo+.005f,s.hi-.005f,south+.004f,north-.004f,0,.006f,verdigris);
    }
    for(Span s:{Span{south+.002f,-2.132f},Span{-2.008f,-.902f},Span{-.778f,north-.002f}})
        strip(seat,east,s.lo,s.hi,-.032f,-.008f,verdigris);
    timber(left,right,front,north,2.969f,2.969f,top(front),top(north),dark);
    strip(left,right,south,back,-.089f,0,dark);
    strip(left+.007f,right-.007f,south+.006f,back-.006f,0,.006f,verdigris);
    strip(left+.007f,right-.007f,front+.006f,north-.006f,0,.006f,verdigris);
    strip(left+.021f,right-.021f,south+.018f,south+.032f,-.096f,-.089f,putty);
    for(int side:{-1,1}) {
        float x=side<0?left:right;
        V a=v(x,-2.535f,2.994f),c=v(x-side*.242f,-2.535f,3.072f);
        b.beam(a,c,.045f,.046f,teak,.004f);
        b.block(v(x-side*.174f,-2.535f,3.049f),v(.034f,.051f,.049f),green,.003f);
        b.rod(v(x-side*.174f,-2.568f,3.047f),v(x-side*.174f,-2.502f,3.047f),
              .008f,brasswork,8,-1,true);
    }

    // Muntins span the open bays. Give the space over the camera an
    // extra hand's breadth and reinforce its long bearer from below.
    for(int j=1;j<4;j++) {
        float lo=bays[j-1].hi,hi=bays[j].lo,x=(lo+hi)*.5f;
        b.beam(v(x,back-.003f,top(back-.003f)-.023f),v(x,front+.003f,top(front+.003f)-.023f),
               hi-lo,.046f,j==2?teak:green,.002f);
        strip(lo+.006f,hi-.006f,back,front,-.001f,.005f,verdigris);
        if(j==2)strip(lo+.009f,hi-.009f,back,front,-.056f,-.045f,dark);
    }
    for(int j=1;j<3;j++) {
        float lo=rows[j-1].hi,hi=rows[j].lo,mid=(lo+hi)*.5f;
        for(Span s:bays) {
            strip(s.lo,s.hi,lo,hi,-.038f,.001f,green);
            strip(s.lo+.004f,s.hi-.004f,mid-.004f,mid+.004f,-.042f,-.038f,putty);
        }
    }

    // Glass is opaque in the town renderer. Model only its polished edge;
    // the sky and the shadow rays pass through the actual openings.
    auto glazing=[&](Span x,Span y,bool lifted) {
        auto level=[&](float t){return lifted?3.050f-.141f*(t+.350f):top(t);};
        auto rib=[&](float a,float c,float l,float r,float lo,float hi,Mat m) {
            timber(a,c,l,r,level(l)+lo,level(r)+lo,level(l)+hi,level(r)+hi,m);
        };
        if(lifted) {
            rib(x.lo-.017f,x.lo+.011f,y.lo-.012f,y.hi+.012f,-.022f,0,green);
            rib(x.hi-.011f,x.hi+.017f,y.lo-.012f,y.hi+.012f,-.022f,0,green);
            rib(x.lo+.011f,x.hi-.011f,y.lo-.012f,y.lo+.017f,-.022f,0,green);
            rib(x.lo+.011f,x.hi-.011f,y.hi-.017f,y.hi+.012f,-.022f,0,green);
            x.lo+=.011f;x.hi-=.011f;y.lo+=.017f;y.hi-=.017f;
        }
        constexpr float lip=.007f;
        rib(x.lo,x.lo+lip,y.lo,y.hi,-.018f,-.012f,cutGlass);
        rib(x.hi-lip,x.hi,y.lo,y.hi,-.018f,-.012f,cutGlass);
        rib(x.lo+lip,x.hi-lip,y.lo,y.lo+lip,-.018f,-.012f,cutGlass);
        rib(x.lo+lip,x.hi-lip,y.hi-lip,y.hi,-.018f,-.012f,cutGlass);
    };
    for(int j=0;j<4;j++)for(int k=0;k<3;k++)glazing(bays[j],rows[k],j==1&&k==2);

    // One propped light over the portrait bay. Hinges are on the low,
    // street-facing sill and both short stays land on the timber frame.
    for(int side:{-1,1}) {
        float x=side<0?bays[1].lo-.006f:bays[1].hi+.006f;
        float hinge=x-side*.096f;
        V pin=v(hinge,-.35f,3.039f);
        b.rod(pin-X*.058f,pin+X*.058f,.012f,brasswork,10,-1,true);
        b.block(pin+v(0,-.012f,.014f),v(.073f,.036f,.008f),brasswork,.0015f);
        V foot=v(x,-.82f,top(-.82f)+.006f),head=v(x,-1.013f,3.124f);
        b.rod(foot,head,.006f,brasswork,7);
        b.block(foot,v(.016f,.052f,.019f),brasswork,.003f);
        b.block(head,v(.016f,.039f,.016f),brasswork,.003f);
    }
}
} // namespace alley::darkroom
