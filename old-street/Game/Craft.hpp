#pragma once
#include "Models.hpp"
namespace alley {
struct Craft {
    Models& m;
    Body b;
    bool detail;
    Mat red=lacquer(0xc23928,.41),yellow=lacquer(0xf0ad29),ink=tire(0x28312f),rubber=tire(0x282926),
        ivory=Mat(0xffe7bc,Glaze,.337,.55),white=Mat(0xfff4dc,Glaze,.62,.39),
        jade=paint(0x368778,.35),blue=paint(0x306275,.37),aqua=lacquer(0x38abac),
        gold=brass(0xdcb572),chrome=steel(0xc9bdac,.42),glass=window(0x244952),
        cherry=Mat(0xf7572b,Lamp),sun=Mat(0xffcd65,Lamp),
        oak=wood(0xa76639,.39),green=Mat(0x679445,Jade,.6);
    Mat tint(int x){return Mat(x,Glaze,.3f,.51f);}
    Mat cloth(int x){return Mat(x,Straw,.18,.79);}
    void box(V p,V dim,Mat mat,float edge=0){m.block(p,dim,mat,detail?edge:.0);}
    void soft(V p,V dim,Mat mat,float radius=.05f,float edge=.01f){m.shell(p,dim,radius,edge,mat,detail?5:2);}
    void ball(V p,V radius,Mat mat,int n=18){m.ball(p,radius,mat,detail?n:std::max(6,n/2),detail?std::max(6,n/2):4);}
    void marble(V p,float r,Mat mat){ball(p,v(r,r,r),mat,detail?10:6);}
    void tube(V a,V b,float r,Mat mat,float end=-1,int n=12){m.rod(a,b,r,mat,detail?n:std::max(5,n/2),end,true);}
    void disc(V p,V normal,float r,float width,Mat surface,int n=24){
        tube(p-normal*width*.5,p+normal*width*.5,r,surface,-1,n);
    }
    void loop(V p,V axis,float r,float band,Mat mat,int n=26){
        m.ring(p,axis,r,band,mat,detail?n:std::max(10,n/2),detail?7:4);
    }
    void plank(V a,V b,float w,float h,Mat mat,V normal=Z){
        m.beam(a,b,w,h,mat,0,normal);
    }
    template<class F>void at(V p,M basis,F fn){m.at(trans(p)*basis,fn);}
    template<class F>void at(V p,F fn){m.at(p,fn);}
    void headlamps(float x,float y,float z,float r=0.06f,bool lit=true){
        for(int side:{-1,1}){
            V p=v(side*x,y,z);
            disc(p,Y,r,.039,chrome);
            ball(p+Y*.023,v(r*.85,r*.519,r*.86),lit?sun:cherry);
        }
    }
    void eyes(float x,float y,float z,float r=.052f,float angle=0){
        for(float side:{-1.f,1.f})at(v(side*x,y,z),rz(-angle*side),[&]{
            ball(O,v(r,r*.85,r*1.07),ivory,14);
            ball(Y*(r*.66),v(r*.622,r*.391,r*.736),ink,12);
            if(detail)marble(v(-.16f,.987f,.35f)*r,.182f*r,white);
        });
    }
    void stripe(V p,float w,float h,Mat material){
        for(int k=0;k<5;k++)box(p+Z*((k-2)*h*.182f),v(w,.017,.034f*h),material);
    }
    void blade(V p,V d,float size,float bend,Mat surface){m.blade(p,d,size,bend,surface);}
    void dial(V p,V n,float radius,Mat base,int count=12);
    void hull(Mat outside,float length=1.f,float beam=.74f);
    void canopy(V base,int sides,float rad,float high,Mat a,Mat b);
    void flower(V center,float size,Mat petals);
    void stripes(V a,V c,float r,Mat c0,Mat c1,int count);
    void flag(V base,float scale,Mat color);
    void windowRun(float x,float start,float yStep,int n,float z,float w,float h,Mat frame);
    void body();
    void clockwork(int piece);
    void movement();
    void oldShop();
    void clipperHalf(int side);
    void nightMarket();
    void workVehicles();
    void rides();
    void dialWheel();
    void pony();
    void ocean();
    void fin(V base,V elbow,V tip,V mid,Mat surface,float bulge=.046f);
    void flukes(V p,float reach,Mat surface);
    void flying();
    void tower(V base,float width,int levels,int hue);
    void reef(V base,float size,int seed);
    void pennants(V start,V end,float sag,int n);
};
inline bool motor(Body b){return b>=Body::Rickshaw&&b<=Body::Loco;}
inline bool doubleWheel(Body b){return b==Body::Paddle||b==Body::Glider;}
}
