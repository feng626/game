#include "Craft.hpp"
namespace alley {
void Craft::dial(V p,V n,float r,Mat base,int count){
    disc(p,n,r,r*.151,ink,36);
    disc(p+n*(r*.087f),n,r*.93f,r*.106,base,32);
    loop(p+n*(r*.111f),n,r*.944f,r*.051f,gold,36);
    if(!detail)return;
    V across=unit(crossp(n,fabsf(n.z)>.9f?Y:Z));
    for(int i=0;i<count;i++){
        V a=rot(across,n,tau*i/count);
        tube(p+n*r*.151+a*(r*(i%3==0?.693:.749)),p+n*r*.151+a*r*.836,r*(i%3==0?.029:.018),ink);
    }
}
void Craft::canopy(V center,int n,float r,float high,Mat a,Mat b){
    for(int j=0;j<n;j++){
        V u=heading(j*tau/n),t=heading((j+1)*tau/n);
        V top=center+Z*high,w=center+u*r,q=center+t*r;
        auto mat=j%2?a:b;
        m.tri(top,q,w,mat,unit((u+t)*high+Z*(2*r)));
        V lo=(q+w)*.5f-Z*r*.19;
        m.tri(q,lo,w,mat,unit(u+t));
        if(detail){
            tube(q,top,.0065f,ivory);
            marble(lo,r*.028,sun);
        }
    }
}
void Craft::flower(V p,float k,Mat petals){
    for(int j=0;j<6;j++){
        V a=heading(j*pi/3.f);
        ball(p+v(a.x,0,a.y)*k*.68f,v(.43*k,.26*k,.45*k),petals,10);
    }
    marble(p+Y*k*.18,k*.391,yellow);
}
void Craft::stripes(V a,V c,float r,Mat c0,Mat c1,int count){
    for(int i=0;i<count;i++)tube(mix(a,c,float(i)/count),mix(a,c,float(i+1)/count),r,(i%2)?c0:c1);
}
void Craft::flag(V p,float k,Mat c){
    tube(p,p+Z*k,.017f*k,chrome);
    m.tri(p+Z*k,p+Z*k*.67f,p+(Z*.81f-Y*.57f)*k,c,X);
    marble(p+Z*k,k*.042f,sun);
}
void Craft::windowRun(float x,float start,float pitch,int n,float z,float w,float h,Mat frame){
    for(int d:{-1,1})for(int j=0;j<n;j++){
        V p=v(d*x,start+j*pitch,z);
        box(p,v(.018,w+.023,h+.034),frame,.006);
        box(p+X*.013f*d,v(.012,w,h),glass,.004);
        if(detail)box(p+X*.022f*d+Z*h*.21f,v(.006,w,.017),ivory);
    }
}
void Craft::hull(Mat surface,float length,float beam){
    auto level=[&](float y,float h,float width,int side){
        return v(side*width*.5f*beam*sqrtf(std::max(.001f,1-y*y)),y*.5f*length,h+.065*y*y*y*y);
    };
    int n=detail?22:10;
    for(int j=0;j<n;j++){
        float u=2.f*j/n-1.f,w=2.f*(j+1)/n-1.f;
        for(int s:{-1,1}){
            V a=level(u,.019,.643,s),b=level(w,.019,.643,s);
            V c=level(w,.271,1,s),d=level(u,.271,1,s);
            m.quad(a,b,c,d,surface,unit(X*s+Y*(u+w)*.21-Z*.32));
            tube(c,d,.012,ivory);
            if(j%2&&detail)disc(mix(a,d,.64f),X*s,.022,.023,gold,12);
        }
        m.quad(level(u,.271,1,-1),level(u,.271,1,1),level(w,.271,1,1),level(w,.271,1,-1),oak,Z);
    }
}
void Craft::body(){
    if(b<=Body::Glider)oldShop();
    else if(b<=Body::Soda)nightMarket();
    else if(b<=Body::Loco)workVehicles();
    else if(b<=Body::Carousel)rides();
    else if(b<=Body::Submarine)ocean();
    else flying();
}
}
