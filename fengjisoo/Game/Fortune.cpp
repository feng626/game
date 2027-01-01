#include "Models.hpp"

namespace alley {
namespace {
// A local junk with a curled bow, battened sails and painted luck eyes.
// All points, including the bolt in the stern, are in ship metres.
constexpr V pin={0,-22.5f,4.67f};
constexpr float stations[3]={-15.4f,-.9f,13.82f};
constexpr float yards[3]={32.4f,45.1f,36.3f};
constexpr float setAngle[3]={-.58f,-.27f,.35f};
struct Shipyard {
    Models& m;
    bool ornate;
    Mat keel=wood(0x502b24,7.71),cedar=wood(0x874328,6.52),edge=brass(0xe4ac51),ivory{0xffebca,Glaze,4.4,.31,.05},
        sea=paint(0x167477,5.15),blue=paint(0x163749,4.08),ruby=lacquer(0xb73220,.43),green=lacquer(0x239895,.4),
        rope{0xc0955b,Straw,2.64},ink=tire(0x281820),gums{0x752430,Enamel,3.74,.46,.1},deck{0xbc8251,Boards,6.37,.65},
        dark=steel(0x433731,.5);
    float arc(float t)const{return powf(t,5.2f)*2.12f+1.28f*powf(1-t,7);}
    float width(float t)const{return 8.88f*(1.f-.585f*powf(t,7.95f)-.257f*powf(1-t,4.98f));}
    float seam(float t)const{return 3.86f+arc(t);}
    V section(float t,int level,float side){
        constexpr float span[]={.37f,.717f,.873f,.958f,.982f,1.f,.984f,1.019f,1.009f};
        constexpr float lift[]={0.f,.145f,.366f,.787f,1.f,1.f,1.51f,1.93f,2.057f};
        float w=width(t)*span[level];
        float h=lift[level];
        return v(side*w,52.f*t-26.f,(h<1?h*seam(t):seam(t)+(h-1)*(4.5f+1.3f*arc(t)))+.027f);
    }
    V hub(int j){return v(0,stations[j],section(.5f+stations[j]/52.f,8,0).z-.24f);}
    void hull(bool high){
        int steps=ornate?32:12,lo=high?5:0,hi=high?8:4;
        Mat sections[]={keel,ruby,blue,sea,ink,ruby,sea,blue};
        for(int i=0;i<steps;i++){
            float a=float(i)/steps,b=float(i+1)/steps;
            for(int d:{-1,1}){
                for(int k=lo;k<hi;k++){
                    V p=section(a,k,d),q=section(b,k,d),r=section(b,k+1,d),s=section(a,k+1,d);
                    m.quad(p,q,r,s,sections[k],unit(crossp(q-p,s-p))*d);
                }
                int k=high?5:4;
                V p=section(a,k,d),q=section(b,k,d);
                m.rod(p,q,high?.225f:.168f,edge,ornate?9:5);
                if(!ornate)continue;
                for(int band:{0,1}){
                    int level=high?6+band*2:2+band;
                    m.rod(section(a,level,d),section(b,level,d),level==6?.108f:.071f,level==2?ivory:edge,6);
                }
                if(high){
                    V x=section(a,8,d),y=section(b,8,d);
                    m.rod(x+Z*1.047f,y+Z*1.047f,.118f,cedar,7);
                    m.rod(x+Z*.53f,y+Z*.53f,.052f,rope,5);
                    m.rod(x,x+Z*1.136f,.118f,blue,7);
                    if(i%4==0)m.ball(x+Z*1.19f,.184f,edge,8,5);
                    if(i%2==1&&a<.761f){
                        V c=mix(section(a,6,d),section(a,7,d),.457f);
                        m.rod(c-X*.139f*d,c+X*.241f*d,.579f,ink,15,-1,true);
                        m.ring(c+X*.229f*d,X,.539f,.081f,edge,16,6);
                    }
                }else{
                    V x=section(a,3,d);
                    m.ball(x+X*d*.072f,.121f,edge,7,4);
                }
            }
            m.quad(section(a,lo,-1),section(a,lo,1),section(b,lo,1),section(b,lo,-1),high?ink:keel,-Z);
            m.quad(section(a,hi,-1),section(a,hi,1),section(b,hi,1),section(b,hi,-1),high?deck:gums,Z);
        }
        for(int t:{0,1})for(int k=lo;k<hi;k++)
            m.quad(section(t,k,-1),section(t,k,1),section(t,k+1,1),section(t,k+1,-1),sections[k],t?Y:-Y);
        if(!ornate)return;
        for(int d:{-1,1}){
            if(!high){
                V q=pin+X*(d*7.68f);
                m.rod(q-Z*2.4f,q,.921f,blue,12);
                m.rod(q-X*d*.8f,q+X*d*1.16f,1.61f,edge,24,-1,true);
                m.rod(q+X*d*1.14f,q+X*d*1.42f,1.278f,green,20,-1,true);
                m.rod(q+X*d*1.39f,q+X*d*1.7f,.739f,edge,8,-1,true);
                for(int i=0;i<8;i++)
                    m.ball(q+X*d*1.451f+v(0,sinf(i*pi/4),cosf(i*pi/4))*1.028f,.12f,ivory,7,5);
                continue;
            }
            V center=mix(section(.875f,6,d),section(.875f,7,d),.284f);
            m.at(trans(center)*rz(d*.452f),[&]{
                for(int layer=0;layer<4;layer++){
                    V x=X*d;
                    float radius[]={2.363f,2.07f,1.766f,.965f};
                    Mat color[]={blue,edge,ivory,ink};
                    V mid=x*(layer*.188f);
                    if(layer==3)mid+=Y*.516f+Z*.078f;
                    m.rod(mid-x*.308f,mid+x*.278f,radius[layer],color[layer],24,-1,true);
                }
                m.ball(v(.899f*d,.835f,.59f),.247f,ivory,9,6);
                m.line({v(0,-5,1.947),v(.49*d,-2.5,2.662),v(.59*d,.334,2.435),v(.377*d,2.47,1.46)},.312f,ruby,8);
                m.line({v(.021*d,-3.36,-.758),v(.343*d,-5.18,.01),v(.081*d,-6.63,-.402)},.111f,edge,6);
            });
        }
    }
    void cabin(){
        float z=section(.064f,8,0).z;
        m.block(v(0,-21.23f,z+.846f),v(12.15,7.34,3.47),blue,.211f);
        m.block(v(0,-21.23f,z+2.236f),v(12.77,7.75,.474),ruby,.128f);
        m.block(v(0,-21.23f,z+2.56f),v(13.47,8.13,.222),edge,.052f);
        m.block(v(0,-21.23f,z+2.784f),v(13.68,8.63,.35),sea,.061f);
        if(ornate){
            for(int k=-3;k<=3;k++)for(int d:{-1,1}){
                V pos=v(k*1.54,-21.23f+d*3.698f,z+1.071f);
                m.block(pos,v(1.42,.14,1.21),edge,.055f);
                m.block(pos+Y*d*.082f,v(1.164,.17,.977),window(0x345565),.066f);
                m.block(pos+Y*d*.184f,v(.105,.11,1.18),cedar);
            }
            for(int d:{-1,1}){
                V a=v(5.56*d,-24.21,z+2.885f);
                m.rod(a,a+Z*3.857f,.136f,cedar);
                m.rod(a+Z*3.64f,a+Z*3.64f+X*d*2.34f,.114f,cedar);
                m.lantern(a+Z*2.298f+X*d*2.08f,2.68f,true);
                m.rod(v(d*3.23,19.21,10.164),v(0,27.09,14.538),.091f,rope,6);
            }
        }
        m.rod(v(0,18.136,9.046),v(0,29.61,15.791),.384f,cedar,10,.142f,true);
        m.ball(v(0,29.61,15.791),.521f,edge,10,7);
        for(int j=0;j<3;j++){
            V a=hub(j),b=v(0,a.y,yards[j]);
            m.rod(a,b,.469f,cedar,ornate?12:7,.173f,true);
            m.rod(a,a+Z*1.732f,.86f,edge,9,.544f,true);
            for(int k=0;k<6&&ornate;k++)m.ring(a+Z*(k*.74f+1.32f),Z,.437f,.056f,rope,14,5);
            m.ball(b,.404f,edge,9,6);
            V tip=b-Y*4.23f+X*.54f;
            m.quad(b-Z*.34f,b-Z*1.79f,tip-Z*1.31f,tip-Z*.3f,ruby,X);
            m.tri(tip-Z*.3f,tip-Z*.75f,tip-Y*2.315f,edge,X);
            for(int d:{-1,1})m.rod(mix(a,b,.853f),a+v(6.45*d,-2.17,.411),.064f,rope,5);
        }
        if(!ornate)return;
        for(int i=0;i<4;i++){
            auto anchor=[&](int t){return t<0?v(0,-24,z+4.47f):t>2?v(0,29.61,15.791):v(0,stations[t],yards[t]-1.82f);};
            V a=anchor(i-1),b=anchor(i);
            for(int j=0;j<8;j++){
                auto point=[&](float t){return mix(a,b,t)-Z*(1.26f*sinf(pi*t));};
                V u=point(j/8.f),w=point((j+1)/8.f);
                m.rod(u,w,.059f,rope,5);
                m.tri(u,mix(u,w,.673f),mix(u,w,.441f)+v(.372,-.43,-1.53),(i+j)%3==0?ivory:(i+j)%3==1?ruby:green);
            }
        }
    }
    void sail(int j){
        // Light batten pockets on individually bowed panels. Each sail and
        // its yards rotate about the centre of the mast at their own pace.
        float h=yards[j]-hub(j).z-4.22f;
        float w=j==1?20.75f:j==0?14.7f:16.18f;
        int rows=j==1?9:7,columns=ornate?10:4;
        auto sheet=[&](float u,float t){
            float tail=1.f-.11f*t-.37f*powf(t,4.25f);
            float x=w*(u*tail-.288f+.177f*t);
            float billow=(1.614f-.58f*t)*sinf(u*pi)+.137f*sinf(t*rows*pi);
            return v(x,.46f+billow,1.765f+t*h+u*(1.36f+t*.916f)-.359f*sinf(pi*u));
        };
        for(int k=0;k<rows;k++){
            for(int i=0;i<columns;i++){
                float u=i/float(columns),r=(i+1)/float(columns);
                float t=k/float(rows),s=(k+1)/float(rows);
                V a=sheet(u,t),b=sheet(r,t),c=sheet(r,s),d=sheet(u,s);
                bool border=i==0||i==columns-1;
                int hue=j==1?(k%3==1?0xd94a29:0xcb3925):j==2?0xe47431:0xae2f24;
                Mat fabric(border?0x8d291e:hue,Straw,3.19,.768);
                if(k==0||k==rows-1)fabric=fabric.tint(.868f);
                m.quad(a,b,c,d,fabric);
                m.rod(a,b,k==0?.141f:.082f,cedar,5);
                if(k==rows-1)m.rod(d,c,.134f,cedar,5);
                if(ornate&&(i==1||i==columns-1))m.rod(a,d,.049f,edge,5);
                if(i==0)m.rod(a,d,.082f,rope,6);
                if(i==columns-1)m.rod(b,c,.082f,rope,6);
            }
            if(ornate){
                V q=sheet(.0f,float(k)/rows);
                m.rod(q,q-X*.354f,.109f,cedar,6);
                if(k%2==0)m.rod(q+v(.0,-.05,.0),Z*(.317f+k*.364f),.039f,rope,5);
            }
        }
        if(!ornate)return;
        // Sun and a pair of flying fish, printed on both faces.
        for(int sign:{-1,1}){
            auto at=[&](float x,float z){return sheet(.519f+x,.524f+z*w/h)+Y*sign*.34f;};
            Mat sun(0xfabc49,Straw,2.362f),fin(0xffe2ae,Straw,2.16f);
            V origin=at(0,0);
            for(int i=0;i<32;i++){
                auto p=[&](float r,int k){float a=tau*k/32;return at(cosf(a)*r,sinf(a)*r*.911f);};
                m.tri(origin,p(.161f,i),p(.161f,i+1),sun);
                m.quad(p(.188f,i),p(.207f,i),p(.207f,i+1),p(.188f,i+1),fin);
            }
            for(int d:{-1,1}){
                V a=at(-.22f*d,.202f*d),b=at(-.027f*d,.246f*d),c=at(.117f*d,.235f*d),x=at(.007f*d,.29f*d);
                m.tri(a,b,x,fin);m.tri(x,b,c,fin);
                m.tri(c,at(.261f*d,.192f*d),at(.206f*d,.296f*d),fin);
            }
        }
    }
    void teeth(bool top){
        float direction=top?-1.f:1.f;
        auto tooth=[&](V q,float w,float height,float angle,int id){
            float tip=.941f+.104f*sinf(1.92f*id);
            m.at(trans(q)*rz(angle)*rx(top?pi:0.f)*ry(.059f*sinf(1.73f*id)),[&]{
                m.shell(O,v(w*1.09,1.574,.52),.46,.212,gums,4);
                m.shell(Z*.22f,v(w,1.358,.298),.39,.103,edge,4);
                m.shell(Z*(height*.475f),v(w*.961f,1.272f,height*tip),.491,.328,ivory.tint(.983f+.031f*sinf(id*1.8f)),4);
            });
        };
        int count=top?7:6;
        for(int i=0;i<count;i++){
            float f=i-(count-1)/2.f;
            float x=f*(top?1.652f:1.781f),y=(top?23.94f:25.27f)-.129f*x*x;
            float height=(top?1.935f:1.625f)+.328f*powf(fabsf(f)/(count*.48f),2);
            tooth(v(x,y,seam(.5f+y/52.f)+.078f*direction),top?1.62f:1.77f,height,-.158f*x,3+i);
        }
        for(int d:{-1,1})for(int i=0;i<6;i++){
            float y=18.591f-i*3.122f+(top?0.f:1.157f);
            float t=.5f+y/52.f;
            tooth(v((width(t)-(top?1.759f:.771f))*d,y,seam(t)+.098f*direction),2.2f,.89f+.144f*(6-i),d*(1.57f-.328f*smooth(.64f,.96f,t)),6+i+d);
        }
        if(!top){
            m.ball(v(0,5.287,4.12),v(4.89,13.561,.577),lacquer(0xad3540,.381f),19,8);
            m.line({v(0,8,4.724),v(0,13,4.603),v(0,16,4.448)},.083f,gums,7);
        }
    }
};
}
void Models::buildFortune(){
    auto& hull=rig[int(Body::ClipperShip)];
    V dim=propSize(Body::ClipperShip);
    hull.length=dim.y;hull.height=dim.z/dim.y;
    hull.pivot=pin;
    Shipyard builder{*this,true};
    hull.base=model([&]{builder.hull(false);});
    hull.lid=model([&]{builder.hull(true);builder.cabin();});
    hull.chin=model([&]{builder.teeth(true);});
    hull.extra=model([&]{builder.teeth(false);});
    for(int i=0;i<3;i++)redSails[i]=model([&]{builder.sail(i);});
    hingeLink=model([&]{
        rod(O,Z*.652f,.276f,paint(0x22767b),10,-1,true);
        rod(Z*.61f,Z,.183f,brass(),10,-1,true);
        ball(O,v(.357,.357,.049),brass(),9,5);ball(Z,v(.326,.326,.044),brass(),9,5);
    });
    hull.farID=model([&]{
        Shipyard low{*this,false};
        low.hull(false);low.hull(true);low.cabin();
        for(int j=0;j<3;j++)at(trans(low.hub(j))*rz(setAngle[j]),[&]{low.sail(j);});
    });
    int key=int(exhibit(Body::ClipperShip));
    objectID[key]=distantID[key]=hull.farID;
}
void Models::drawFortune(Draws& list,M root,float bite,float turn,float time,bool alive)const{
    const auto& hull=rig[int(Body::ClipperShip)];
    float b=alive?clamp(bite):0.f;
    float open=alive?.066f+.384f*b+.0049f*sinf(2.13f*time):0.f;
    M lid=trans(pin)*rx(open)*trans(-pin);
    M upper=root*lid;
    list.add(hull.base,root);list.add(hull.lid,upper);
    if(alive){
        list.add(hull.chin,upper);list.add(hull.extra,root);
        for(int d:{-1,1}){
            V foot=v(8.09*d,-13.39,2.12),cap=pt(lid,v(8.32*d,-12.62,7.24));
            V axis=cap-foot,side=unit(crossp(axis,X));
            list.add(hingeLink,root*basis(unit(crossp(side,axis)),side,axis,foot));
        }
    }
    for(int i=0;i<3;i++){
        float t=.5f+stations[i]/52.f;
        float arch=2.12f*powf(t,5.2f)+1.28f*powf(1-t,7.f);
        float base=3.86f+arch+1.057f*(4.5f+1.3f*arch)-.213f;
        float wind=.073f*sinf(time*(1.07f+.143f*i)+i)+.211f*turn-.106f*b*(i+1)/3.f;
        list.add(redSails[i],upper*trans(v(0,stations[i],base))*rz(setAngle[i]+wind));
    }
}
}
