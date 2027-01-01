#include "Craft.hpp"

namespace alley {
namespace {
const Mat teak=wood(0x76391e,.539f),honey=wood(0xc27337,.46f),warm=paint(0xffe2a3,.43f),
    brassTrim=brass(0xdeab5b),dark=tire(0x231e18),gasket=tire(0x201611),
    chrome=steel(0xbcb3a1,.381f),reed=Mat(0xb1804a,Weave,.039f,.834f),
    wine=lacquer(0xa53f26,.43f),aqua=lacquer(0x257366,.34f),
    live(0x86f6ab,Lamp),dial(0xffb648,Lamp),inside=tire(0x482322);
constexpr float gap=.294f;
constexpr V hinge{0,-.314f,.239f};
}

void Models::buildSet(Body b){
    bool tv=b==Body::Telly;
    auto& r=rig[int(b)];V dim=propSize(b);
    r.length=dim.y;r.height=dim.z/dim.y;r.pivot=hinge;
    Mat frame=tv?teak:honey;
    Mat enamel=tv?wine:aqua;
    r.base=model([&]{
        shell(v(0,-.011,.113),v(.941,.803,.129),.082,.025,frame,8);
        shell(v(0,-.003,.155),v(.967,.839,.055),.092,.014,enamel,8);
        shell(v(0,-.003,.181),v(.954,.829,.012),.089,.005,brassTrim,8);
        shell(v(0,-.059,.192),v(.841,.658,.018),.093,.006,inside);
        ball(v(0,.143,.197),v(.259,.145,.019),lacquer(0x9d4339),21,6);
        for(int d:{-1,1}){
            V axle=v(d*.452,-.314,.229);
            rod(axle,axle+X*(.052f*d),.071f,chrome,19,-1,true);
            rod(axle+X*(.052f*d),axle+X*(.068f*d),.047f,brassTrim,16,-1,true);
            for(int i:{-1,1})block(v(d*.303f,.278f*i,.048f),v(.136,.113,.066),dark,.018f);
        }
        for(int j=-5;j<=5;j++)
            rod(v(j*.077,.403,.113),v(j*.077,.413,.113),.008,j%3?brassTrim:chrome,8,-1,true);
    });
    // Keep both ranks apart when the dial is at rest. They interleave as
    // the heavy cabinet swings closed around its real rear pivot.
    r.extra=model([&]{
        jaw(v(0,.364,.187),.813f,.079f,7,false,.065f);
    });
    r.chin=model([&]{
        jaw(v(0,.366,.297),.769f,.091f,6,true,.066f);
    });
    r.lid=model([&]{
        float top=tv?.792f:.807f;
        shell(v(0,-.018,(top+gap)*.5f),v(.944,.777,top-gap),.076,.029,frame,9);
        shell(v(0,-.015,gap+.015),v(.962,.799,.047),.083,.012,enamel,7);
        shell(v(0,-.015,top),v(.971,.803,.045),.087,.009,honey.tint(.773f),8);
        shell(v(0,-.015,top-.018),v(.962,.799,.017),.084,.006,brassTrim,8);
        for(float d:{-1.f,1.f}){
            V a=v(.459*d,-.316,.233);
            rod(a,a+Z*.14,.036,brassTrim,10);
            // Side vents, screwed-in service panels and a lightning transfer.
            for(int i=-4;i<=4;i++){
                block(v(.476*d,-.216+i*.029,.544),v(.009,.011,.258),dark,.004);
                block(v(.481*d,-.213+i*.029,.541),v(.004,.004,.248),honey);
            }
            block(v(.477*d,.132,.546),v(.012,.301,.267),enamel,.003);
            streak(v(.485*d,.132,.546),Y*(.213f*d),Z*.307f,Mat(0xffda75,BoltPaint));
            for(int k:{-1,1})for(int j:{-1,1})
                rod(v(.486*d,.132+.126*k,.545+.106*j),v(.496*d,.132+.126*k,.545+.106*j),.008,brassTrim,7,-1,true);
        }
        if(tv){
            // Curved cathode glass. The rear service window doubles as a
            // small viewfinder, readable while driving the set from behind.
            for(int d:{-1,1}){
                float side=float(d);
                V q=v(d>0?-.085f:0.f,d>0?.384f:-.414f,.549f);
                float width=d>0?.316f:.248f,height=d>0?.177f:.121f;
                at(trans(q)*rx(-side*pi*.5f),[&]{
                    shell(O,v(2*width+.103,2*height+.063,.048),.054,.011,brassTrim,7);
                    shell(Z*.011,v(2*width+.074,2*height+.044,.052),.064,.013,dark,8);
                    shell(Z*.017,v(2*width+.014,2*height+.008,.052),.043,.011,aqua,7);
                });
                auto glass=[&](float x,float z){
                    float curve=(1.f-x*x)*(1.f-z*z);
                    float round=.087f*x*x*z*z;
                    return q+v(width*x*(1-round),side*(.048f+.026f*curve),height*z*(1-round));
                };
                Mat tube(0xb6d7ca,Kinescope,1.f,.179f,.296f);
                for(int i=0;i<16;i++)for(int j=0;j<10;j++){
                    float x=i*.125f-1,z=j*.2f-1;
                    V a=glass(x,z),c=glass(x+.125f,z),e=glass(x+.125f,z+.2f),f=glass(x,z+.2f);
                    quad(a,c,e,f,tube,unit(crossp(c-a,f-a))*(-side));
                }
            }
            block(v(.335,.383,.552),v(.147,.043,.428),enamel,.012);
            for(float h:{.669f,.531f}){
                V q=v(.337,.423,h);
                rod(q-.046f*Y,q,.063,brassTrim,23,-1,true);
                ring(q+.008f*Y,Y,.055,.009,gasket,23,6);
            }
            for(int j=0;j<5;j++)block(v(.336,.413,.376+j*.019),v(.112,.018,.009),brassTrim,.003);
            for(int s:{-1,1})for(int i=0;i<5;i++){
                V q=v((.336+.019*i)*s,-.408,.539);
                block(q,v(.012,.018,.314),gasket,.004);
                if(i%2==0)block(q-.01f*Y,v(.004,.004,.143),dial);
            }
            rod(v(0,-.092,.798),v(0,-.092,.847),.086,dark,24,-1,true);
            ring(v(0,-.092,.844),Z,.066,.009,brassTrim,22,6);
            // Seat each pilot light over the middle vent. The brass ferrule
            // crosses the teak face and moves with the cabinet as it opens.
            for(int d:{-1,1}){
                V a=v(.374*d,-.409,.731);
                ring(a,Y,.025f,.006f,brassTrim,8,4);
                ball(a-Y*.004f,v(.022,.024,.022),d<0?live:dial,9,5);
            }
        }else{
            for(float d:{-1.f,1.f}){
                float y=d>0?.386f:-.423f;
                V q=v(0,y,.544);
                block(q,v(.872,.033,.411),warm,.014);
                V speaker=q-X*.169f;
                rod(speaker,speaker+Y*(.027f*d),.186,reed,30,-1,true);
                ring(speaker+Y*(.036f*d),Y,.189,.012,brassTrim,30,5);
                for(int i=-4;i<=4;i++){
                    float dx=sqrtf(.0291f-i*i*.001f);
                    V a=speaker+v(0,.043f*d,i*.032);
                    rod(a-X*dx,a+X*dx,.0076f,teak,7,-1,true);
                }
                V dialBox=q+v(.209,.019f*d,.053);
                block(dialBox,v(.341,.036,.139),aqua,.007);
                block(dialBox+Y*(.02f*d),v(.306,.009,.103),dark,.003);
                for(int i=-10;i<=10;i++){
                    float h=i%5?.024f:.052f;
                    block(dialBox+v(i*.0137,.026f*d,.011f),v(.003,.005,h),i%5?warm:dial);
                }
                V pin=q+v(.106,.029*d,-.104);
                rod(pin,pin+Y*(d*.028f),.067,teak,19,-1,true);
                ring(pin+Y*(.031f*d),Y,.059f,.008f,brassTrim,20,5);
                for(int i=0;i<2;i++){
                    V a=q+v(.241+.099*i,.043*d,-.104);
                    rod(a-Y*(d*.084f),a+Y*(d*.015f),.044f,gasket,17,-1,true);
                    ring(a+Y*(d*.017f),Y,.037f,.006f,brassTrim,18,6);
                    rod(a+Y*(d*.021f),a+Y*(d*.021f)+Z*.033,.0045,warm,7);
                }
            }
            for(float d:{-1.f,1.f}){
                V q=v(d*.31,-.112,.821);
                block(q,v(.143,.102,.046),brassTrim,.013);
                rod(q,q+v(-d*.031,0,.148),.018,chrome,12);
            }
            rod(v(-.294,-.112,.969),v(.294,-.112,.969),.041,teak,13,-1,true);
            for(int i=-10;i<=10;i++)ring(v(i*.023,-.112,.969),X,.04,.0019,honey,10,4);
        }
    });
    if(tv){
        tvRabbitEar=model([&]{
            rod(O,X*.206f+Z*.099,.009,chrome,9,.006f);
            rod(X*.204f+Z*.098,X*.363f+Z*.174,.006,brassTrim,8,.0046f);
            ball(v(.363,0,.174),.019,dial,9,6);
        });
        tvDial=model([&]{
            rod(-Y*.016,Y*.022,.051,dark,25,-1,true);
            for(int i=0;i<12;i++){
                V a=vec(ry(i*pi/6),Z)*.042f;
                rod(a+Y*.019f,a+Y*.025f,.0033f,brassTrim,6,-1,true);
            }
            rod(Y*.025,Y*.025+Z*.037,.0054,warm,8);
        });
    }else{
        tuningPointer=model([&]{
            block(O,v(.008,.008,.092),wine,.002);
            ball(Z*.042,.0099,dial,8,5);
        });
        catEye=model([&]{
            ball(O,v(.051,.025,.048),live,16,8);
        });
        radioFlex=model([&]{
            rod(O,Y*.142,.018,gasket,9,.036);
            ring(Y*.138,Y,.036,.005,brassTrim,12,4);
        });
    }
    // Distant objects retain their lightweight original body and UVs.
    r.farID=model([&]{at(scale(dim),[&]{Craft{*this,b,false}.body();});});
    int k=int(exhibit(b));objectID[k]=distantID[k]=r.farID;
}
void Models::drawSet(Draws& l,Body b,M root,float bite,float steer,float spin,float t,bool alive)const{
    auto& r=rig[int(b)];
    bool tv=b==Body::Telly;
    V d=propSize(b),joint=hinge*d;
    float arc=alive?.029f+.019f*sinf(t*3.04f)+(tv?.623f:.582f)*bite:0;
    M top=alive?trans(joint)*rx(arc)*trans(-joint):trans(-Z*(d.z*.094f));
    M base=root*scale(d),head=root*top*scale(d);
    l.add(r.base,base);
    l.add(r.lid,head);
    if(alive){
        l.add(r.chin,head);l.add(r.extra,base);
        for(float side:{-1.f,1.f}){
            for(int j:{-1,1}){
                float radius=.079f*d.y;
                V center=v(d.x*.414f*side,d.y*.242f*j,radius);
                l.add(wheel,root*trans(center)*rz(j>0?steer:0)*rx(-spin)*ry(side*pi*.5f)*scale(radius/wheelR));
            }
            V foot=v(.413f*side,-.107,.171)*d;
            V shoulder=pt(top,v(.413f*side,-.038,.318)*d);
            connect(l,root,foot,shoulder,d.y*.016f);
        }
    }
    if(tv){
        float bounce=alive?.064f*sinf(13.3f*t)+.331f*bite:.004f;
        for(int sign:{-1,1}){
            M aerial=head*trans(v(sign*.019f,-.092f,.836f))*ry(sign*(bounce-.019f))*
                scale(v(float(sign),1.f,sign==1?.98f:.794f));
            l.add(tvRabbitEar,aerial);
        }
        for(int i=0;i<2;i++){
            float flick=alive?floorf(3.5f*t+i*2)*.131f+.74f*bite:1.f;
            l.add(tvDial,head*trans(v(.337,.433,i?.531:.669))*ry(i?flick:-2*flick));
        }
    }else{
        float tuning=alive?.111f*sinf(t*.97f)+.022f*sinf(spin*.721f):.041f;
        float width=alive?.531f+.362f*bite+.086f*sinf(t*7.19f):.587f;
        for(int side:{-1,1}){
            float y=side==1?.386f:-.423f;
            l.add(tuningPointer,head*trans(v(.209+tuning,y+side*.061f,.597)));
            l.add(catEye,head*trans(v(.106,y+side*.059,.44))*scale(v(width,1,1)));
        }
        if(alive)for(int side:{-1,1})
            l.add(radioFlex,base*trans(v(.177*side,-.344,.205))*rz(.291f*side));
    }
}
}
