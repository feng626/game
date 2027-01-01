#include "Craft.hpp"
namespace alley {
void Craft::pennants(V start,V end,float sag,int n){
    auto point=[&](float t){return mix(start,end,t)-Z*sin(pi*t)*sag;};
    tube(start,point(.5),.0028,gold,-1,4);tube(point(.5),end,.0028,gold,-1,4);
    float lenFlag=len(start-end)*.86f/n;
    for(int j=0;j<n;j++){
        V p=point(float(j)/n),q=point((j+.88f)/n);
        tube(p,q,.0017,oak,-1,4);
        m.tri(p,q,(p+q)*.5f-Z*lenFlag-Y*lenFlag*.32f,j%4==0?red:j%4==1?ivory:j%4==2?yellow:aqua);
    }
}
void Craft::tower(V p,float w,int levels,int hue){
    at(p,scale(w),[&]{
        Mat tiles=Mat(hue,Roof,.37,.558),rafter=paint(0x882b1e,.22),
            post=lacquer(0xa73024),pane=Mat(0xffbe55,Lamp);
        float base=0;
        for(int tier=0;tier<levels;tier++){
            float s=1-.115*tier;
            bool top=tier==levels-1;
            at(Z*base,scale(s),[&]{
                box(Z*.041,v(.804,.74,.092),ivory,.019);
                box(Z*.207,v(.645,.582,.289),post,.021);
                box(Z*.373,v(.802,.724,.083),rafter,.021);
                if(detail)for(int i=0;i<4;i++)at(O,rz(i*pi/2),[&]{
                    for(int d:{-1,1}){
                        box(v(d*.141,.327,.234),v(.17,.047,.167),pane);
                        box(v(d*.142,.357,.236),v(.019,.022,.178),rafter);
                        tube(v(d*.347,.301,.081),v(d*.347,.301,.381),.039,red,-1,7);
                        box(v(.343*d,.307,.381),v(.126,.128,.071),gold,.017);
                    }
                    box(v(0,.334,.236),v(.041,.028,.231),oak);
                    box(v(0,.36,.231),v(.467,.02,.026),rafter);
                });
                for(int q=0;q<4;q++)at(O,rz(q*pi/2),[&]{
                    auto roof=[&](float u,float t){
                        float r=mix(.582f,top?.012f:.294f,t),bend=.143f*powf(fabsf(u),3)*(1-t);
                        return v(u*r,r,.439f+bend+t*(top?.374f:.182f)-.049f*sinf(t*pi));
                    };
                    int n=detail?10:4;
                    for(int j=0;j<n;j++){
                        float u=2.f*j/n-1,v=2.f*(j+1)/n-1;
                        V a=roof(u,0),end=roof(v,0);
                        m.quad(a,end,roof(v,.5),roof(u,.5),tiles);
                        m.quad(roof(u,.5),roof(v,.5),roof(v,1),roof(u,1),tiles);
                        tube(a,end,.027,gold,-1,5);
                        if(detail){
                            tube(a,roof(u,.5),.017,tiles.tint(1.07),-1,5);
                            tube(roof(u,.5),roof(u,1),.015,tiles.tint(1.07),-1,5);
                        }
                    }
                    tube(roof(1,0),roof(1,1),.031,gold,-1,7);
                    marble(roof(1,0)+Z*.038,.047,sun);
                    if(detail)m.lantern(roof(1,0)-Z*.126,.193,false);
                });
                if(top){
                    tube(Z*.727,Z*1.12,.049,gold,.017);
                    marble(Z*.887,.094,gold);
                    marble(Z*1.116,.038,sun);
                }
            });
            base+=s*.537f;
        }
    });
}
void Craft::reef(V p,float span,int seed){
    at(p,scale(span),[&]{
        Random rng{uint32_t(seed)};
        Mat slate=stone(0x485968,.294),rim=stone(0xba9f71,.39);
        m.spin(O,{{0,-.296},{.161,-.224},{.348,-.138},{.46,-.039},{.423,.009},{0,.009}},slate,12,false);
        disc(Z*.003,Z,.414,.021,green,20);
        loop(Z*.007,Z,.421,.026,rim);
        for(int j=0;j<13;j++){
            V h=heading(j*tau/13);
            float r=rng.rnd(.039,.118);
            tube(h*rng.rnd(.209,.371)-Z*rng.rnd(.104,.29),h*.366-Z*.02,r*.29,j%2?slate:stone(0x776d63,.51),r,6);
            if(detail||j%2){
                tube(h*.333,h*.334+Z*.096,.017,oak,-1,6);
                ball(h*.336+Z*.11,v(.084,.068,.109)*rng.rnd(.627,1.286),j%3==0?Mat(0xd35223,Leaf,.332):j%3==1?jade:green,10);
            }
        }
        if(detail)for(int j=0;j<5;j++){
            V h=heading(j*2.413f);
            for(int k=0;k<4;k++)marble(h*(.41+.026*k)-Z*(.125-.021*k),.033+.021*k,ivory);
        }
    });
}
}
