#include "Craft.hpp"
namespace alley {
void Craft::clipperHalf(int d){
    at(v(.229*d,-.287,.53),scale(v(1,.71,1.2)),[&]{loop(O,Z,.188,.067,red);});
    V a=v(.128*d,-.211,.5+.044*d),tip=v(-.132*d,.489,.501+.044*d);
    plank(a,tip,.066,.104,chrome);
    plank(a,v(.043*d,-.022,.489+.041*d),.114,.106,red);
    m.tri(tip,v(.076*d,.019,.559+.044*d),v(-.017*d,.04,.559+.044*d),steel(0xa2bdcb,.28),Z);
    for(int i=0;i<6;i++){
        V q=mix(tip,v(.0,.124,.501+.044*d),.11f+i*.139f);
        tube(q,q+X*d*.051,.036,ivory,.008,9);
    }
}
void Craft::oldShop(){
    switch(b){
        case Body::Alarm:{
            disc(Z*.469,Y,.393,.485,aqua,44);
            for(int k:{-1,1}){
                tube(v(.186*k,0,.721),v(.293*k,0,.921),.037,gold);
                at(v(k*.316,0,.839),ry(k*.642f),[&]{
                    m.spin(O,{{0,0},{.184,0},{.174,.051},{.119,.104},{.051,.123},{0,.127}},red,22);
                    loop(O,Z,.176,.019,gold);marble(Z*.144,.033,gold);
                });
                tube(v(.18*k,0,.207),v(.317*k,0,.041),.035,chrome,.047);
                disc(v(k*.311,0,.054),Z,.079,.064,rubber);
            }
            for(int s:{-1,1}){
                V center=v(0,.255*s,.46);
                dial(center,Y*s,.364,ivory);
                V q=center+Y*s*.061;
                tube(q,q+v(.123,0,.097),.017,ink);
                tube(q,q+v(-.138,0,.163),.012,ink);
                tube(q,q+v(.021f,0,-.261f),.0065,red);
                marble(q,.027,gold);
            }
            loop(Z*.84f,Y,.11,.016,chrome);break;
        }
        case Body::Radio:{
            soft(Z*.385,v(.92,.596,.696),oak,.091,.057);
            for(int s:{-1,1}){
                V c=Y*s*.307f;
                box(c+Z*.404,v(.855,.032,.545),ivory,.017);
                disc(c+v(-.151,.022*s,.412),Y*s,.204,.027,ink,32);
                loop(c+v(-.151,.037*s,.412),Y,.197,.016,gold);
                for(int j=-4;j<=4;j++)box(c+v(-.151,.042*s,.412+j*.036),v(.37f-.0099*j*j,.016,.012),gold);
                box(c+v(.241,.025*s,.51),v(.269,.031,.146),blue,.017);
                for(int j=-4;j<=4;j++)box(c+v(.241f+.025*j,.05f*s,.542),v(.005,.017,.026*(j%2?1:2)),sun);
                for(int t:{-1,1}){
                    V p=c+v(.241f+t*.088,.052*s,.294);
                    disc(p,Y*s,.064,.085,ink);
                    loop(p+Y*s*.041,Y,.061,.008,gold);
                    tube(p+Y*s*.045,p+Y*s*.045+Z*.049,.006,ivory);
                }
                tube(v(.237*s,0,.693),v(.237*s,0,.883),.024,chrome);
            }
            tube(v(-.266,0,.883),v(.266,0,.883),.038,rubber);
            tube(v(-.284,-.172,.66),v(.363,-.174,1),.008,chrome);
            marble(v(.363,-.174,1),.014,sun);break;
        }
        case Body::Phone:{
            soft(Z*.177,v(.9,.864,.304),jade,.167,.062);
            soft(v(0,-.156,.352),v(.844,.489,.329),jade,.091,.068);
            at(v(0,.074,.387),rx(-.484),[&]{
                disc(O,Z,.31,.088,rubber,32);loop(Z*.047,Z,.292,.013,chrome);
                disc(Z*.051,Z,.252,.032,gold,32);
                for(int i=0;i<10;i++){
                    V a=heading(i*.558f+.31f);
                    disc(Z*.072+a*.198,Z,.047,.013,ink,15);
                    marble(Z*.078+a*.268,.016,ivory);
                }
                disc(Z*.08,Z,.106,.024,ivory);loop(Z*.099,Z,.084,.009,red);
                for(int j=-1;j<2;j++)box(Z*.097+Y*.022*j,v(.111,.006,.008),ink);
            });
            for(int s:{-1,1}){
                box(v(.217*s,-.197,.493),v(.06,.322,.275),jade,.03);
                ball(v(.333*s,-.244,.628),v(.141,.181,.136),red);
                tube(v(.333*s,-.244,.626),v(.347*s,-.244,.478),.1,red,.161);
                disc(v(.347*s,-.244,.48),Z,.163,.038,ink);
            }
            soft(v(0,-.241,.706),v(.747,.172,.135),red,.069,.031);
            if(detail)for(int i=0;i<22;i++)loop(v(.41+.071*sinf(i*.181),-.263-.041f*sinf(i*.47),.573-i*.021),Z,.044,.008,rubber,9);
            break;
        }
        case Body::Robot:{
            soft(Z*.373,v(.676,.559,.37),aqua,.049,.026);
            for(int s:{-1,1}){
                box(v(.168*s,0,.146),v(.153,.231,.223),chrome,.016);
                soft(v(.178*s,.093,.083),v(.291,.51,.107),red,.056,.016);
                marble(v(s*.398,0,.446),.085,gold);
                stripes(v(.402*s,0,.457),v(.462*s,.169,.223),.065,chrome,ink,6);
                marble(v(.465*s,.176,.212),.084,red);
                box(v(.0,.286*s,.37),v(.469,.024,.196),ivory,.017);
                for(int j=-2;j<=2;j++)disc(v(j*.083,.311*s,.371),Y,.032,.036,j%2?red:blue);
            }
            disc(Z*.563,Z,.136,.133,ink);
            soft(Z*.713,v(.794,.614,.283),ivory,.105,.019);
            for(int s:{-1,1}){
                disc(v(.406*s,0,.711),X,.077,.106,red);
                for(int d:{-1,1}){
                    disc(v(.189*d,.309*s,.743),Y,.091,.038,ink);
                    ball(v(.189*d,.336*s,.743),v(.052,.025,.053),s>0?sun:jade);
                }
                box(v(0,.318*s,.623),v(.247,.029,.046),ink);
                for(int i=-2;i<=2;i++)box(v(.042*i,.341*s,.623),v(.013,.026,.043),chrome);
            }
            tube(Z*.815,Z*.94,.023,chrome);marble(Z*.953,.048,cherry);break;
        }
        case Body::Ruler:{
            soft(v(0,.051,.146),v(.593,.884,.219),yellow,.139,.029);
            disc(v(0,-.069,.506),X,.396,.752,yellow,36);
            for(int i:{-1,1}){
                V q=v(i*.39,-.071,.496);
                disc(q,X,.336,.049,rubber,32);
                disc(q+X*(i*.03),X,.238,.069,jade,32);
                loop(q+X*(i*.041),X,.295,.019,chrome,32);
                marble(q+X*(i*.061),.061,gold);
                V base=v(i*.116,.356,.133),top=base+v(.132*i,.037,.411);
                tube(base,top,.027,ink);marble(top,.079,ivory);marble(top+Y*.054,.04,rubber);
            }
            box(v(0,.322,.298),v(.273,.395,.043),ivory);
            for(int i=0;i<8;i++)box(v(-.08,.248+.037*i,.323),v(i%2?.08:.109,.009,.009),ink);
            box(v(0,.518,.321),v(.3,.031,.129),chrome,.01);break;
        }
        case Body::CameraBox:{
            soft(v(0,-.149,.411),v(.928,.521,.674),ink,.053,.022);
            for(int s:{-1,1}){
                box(v(.423*s,-.137,.416),v(.073,.57,.61),oak,.021);
                box(v(.3*s,-.139,.763),v(.223,.368,.063),chrome,.015);
                disc(v(.299*s,-.123,.822),Z,.081,.087,gold);
            }
            box(v(0,-.421,.445),v(.721,.062,.459),jade,.012);
            Mat ground(0x96b8ab,Glaze,.34f,.69f,.08f);
            if(detail){
                // Ground glass held inside two brass channels and dark slides.
                box(v(0,-.458,.446),v(.604,.027,.336),ground);
                for(int s:{-1,1}){
                    box(v(.312*s,-.458,.446),v(.026,.041,.376),gold);
                    box(v(0,-.457,.446+.178*s),v(.601,.037,.028),rubber);
                    box(v(.099*s,-.471,.446),v(.006,.004,.33),ground.tint(.68f));
                    box(v(0,-.472,.446+.055*s),v(.601,.004,.007),ground.tint(.68f));
                    box(v(.213*s,.215,.121),v(.044,.302,.058),brass(0xb47e46));
                    m.beam(v(.348*s,.099,.537),v(.268*s,.344,.175),.022,.031,gold);
                }
            }else box(v(0,-.458,.446),v(.612,.041,.33),ground);

            // A tapered, closed bellows. Each crease is shared by the two
            // adjacent folds so a bite can cut through the leather cleanly.
            int folds=detail?6:3;
            auto rib=[&](int j){
                float u=float(j)/(2*folds),inset=j%2?0.f:.029f;
                float x=.321f-.064f*u-inset,z=.275f-.053f*u-inset,b=.025f-.005f*u;
                V c=v(0,.102f+.233f*u,.417);
                return std::array<V,8>{c+v(x-b,0,-z),c+v(x,0,b-z),c+v(x,0,z-b),c+v(x-b,0,z),
                                       c+v(b-x,0,z),c+v(-x,0,z-b),c+v(-x,0,b-z),c+v(b-x,0,-z)};
            };
            Mat leather=tire(0x802831),shade=tire(0x46191e);
            auto p=rib(0);
            for(int k=1;k<7;k++)m.tri(p[0],p[k],p[k+1],shade);
            for(int j=1;j<=2*folds;j++){
                auto q=rib(j);
                for(int i=0;i<8;i++){
                    int k=(i+1)%8;
                    m.quad(p[i],q[i],q[k],p[k],j%2?shade:leather);
                }
                p=q;
            }
            for(int k=1;k<7;k++)m.tri(p[0],p[k+1],p[k],shade);

            // Keep the optics circular in metres. The convex centre, rim and
            // shutter button retain the reach of the original fracture cells.
            box(v(0,.349,.417),v(.536,.062,.565),wood(0x653622,.38),.012);
            V dim=propSize(b);
            at(v(0,.372,.417),scale(v(dim.z/dim.x,dim.z/dim.y,1))*rx(-pi*.5f),[&]{
                int n=detail?22:9;
                m.spin(O,{{0,0},{.248,0},{.248,.038},{.227,.058}},chrome,n);
                m.spin(O,{{.227,.058},{.214,.058},{.214,.128},{.227,.132}},rubber,n);
                m.spin(O,{{.227,.132},{.227,.142},{.216,.1513},{.176,.1513},{.165,.140}},gold,n);
                m.spin(O,{{.165,.140},{.156,.110},{.142,.107}},ink,n);
                m.spin(O,{{.142,.107},{.122,.130},{.086,.146}},window(0x245159),n);
                m.spin(O,{{.086,.146},{0,.1584}},window(0x122532),n);
            });
            marble(v(.132,.506,.4937),.024,red);
            box(v(0,-.113,.815),v(.199,.29,.201),rubber,.011);
            box(v(0,.039,.817),v(.156,.032,.139),sun);
            break;
        }
        case Body::Sewing:{
            soft(Z*.098,v(.993,.608,.176),oak,.045,.024);
            soft(Z*.194,v(.837,.492,.05),ink,.037,.01);
            disc(v(-.207,0,.231),Z,.15,.033,chrome);
            tube(v(.211,0,.219),v(.209,0,.668),.149,ink,.115,22);
            tube(v(.209,0,.666),v(-.234,0,.663),.117,ink,.109,22);
            ball(v(.21,0,.66),v(.126,.118,.132),ink);
            tube(v(-.24,0,.431),v(-.24,0,.74),.087,ink,.121,20);
            tube(v(-.25,0,.222),v(-.249,0,.449),.009,chrome);
            tube(v(.128,0,.743),v(.128,0,.967),.013,gold);
            stripes(v(.128,0,.77),v(.128,0,.926),.061,red,ivory,5);
            tube(v(.128,0,.916),v(-.238,0,.764),.004,ivory);
            for(int s:{-1,1}){
                flower(v(.212,s*.135,.417),.056,gold);
                for(float t:{.575f,.724f})tube(v(.192,s*.085,t),v(-.25,s*.077,t),.007,gold);
            }
            tube(v(.214,0,.664),v(.444,0,.664),.048,chrome);
            break;
        }
        case Body::Telly:{
            soft(Z*.397,v(.955,.726,.619),oak,.064,.037);
            soft(v(0,0,.736),v(.918,.77,.071),ink,.063,.02);
            soft(v(-.094,.381,.41),v(.611,.048,.477),ink,.023,.021);
            ball(v(-.094,.411,.41),v(.282,.068,.216),glass,28);
            for(int n=0;n<2;n++){
                V q=v(.328,.392,.551-n*.154);
                disc(q,Y,.068,.054,gold);
                disc(q+Y*.029,Y,.051,.039,ink);
                tube(q+Y*.055,q+Y*.055+Z*.048,.006,ivory);
            }
            for(int j=0;j<5;j++)box(v(.323,.384,.187+j*.031),v(.165,.029,.014),rubber);
            for(int j=0;j<13;j++)box(v((j-6)*.051,-.377,.464),v(.025,.037,.34),ink);
            disc(v(0,-.161,.792),Z,.095,.051,rubber);
            for(int j:{-1,1}){
                V end=v(j*.354,-.154,j==1?1.02:.95);
                tube(v(0,-.163,.792),end,.011,chrome);
                marble(end,.017,yellow);
            }
            break;
        }
        case Body::Torch:{
            disc(v(0,-.165,.474),Y,.279,.651,ink);
            stripes(v(0,-.409,.474),v(0,.102,.474),.288,red,ink,11);
            disc(v(0,-.462,.474),Y,.331,.08,chrome);
            tube(v(0,.1,.474),v(0,.301,.474),.269,red,.452,27);
            disc(v(0,.368,.474),Y,.467,.151,chrome,27);
            disc(v(0,.456,.474),Y,.431,.044,ivory);
            loop(v(0,.494,.474),Y,.412,.027,red);
            ball(v(0,.48,.474),v(.292,.054,.292),sun);
            box(v(0,-.061,.788),v(.256,.176,.117),chrome,.023);
            box(v(0,-.018,.853),v(.212,.069,.073),red,.018);
            break;
        }
        case Body::Clipper:{
            // The second half is actuated around the brass pin.
            clipperHalf(1);
            if(!detail)clipperHalf(-1);
            disc(v(0,.121,.597),Z,.091,.236,gold);
            box(v(0,.121,.721),v(.028,.124,.014),ink);break;
        }
        case Body::FlaskCar:{
            m.spin(O,{{.273,.05},{.331,.093},{.331,.685},{.26,.771},{.12,.808}},jade,24);
            for(float h:{.11f,.698f})loop(Z*h,Z,.338,.029,chrome);
            disc(Z*.835,Z,.198,.171,ivory);disc(Z*.944,Z,.1,.066,oak);
            for(int k:{-1,1}){
                flower(v(0,k*.336,.444),.109,red);
                tube(v(.278,k*.05,.323),v(.438,k*.05,.356),.039,red);
                tube(v(.278,k*.05,.651),v(.438,k*.05,.634),.039,red);
            }
            tube(v(.439,0,.343),v(.438,0,.635),.072,red);
            break;
        }
        case Body::Glider:{
            for(int d:{-1,1}){
                auto wing=cloth(d==1?0xffedcd:0xf4c991);
                V tip=v(0,.508,.576),a=v(.5*d,-.481,.819),c=v(.088*d,-.448,.447),keel=v(0,-.334,.161);
                m.tri(tip,a,c,wing);m.tri(tip,c,keel,ivory);
                tube(a,c,.009,red);tube(a,tip,.008,jade);
                for(int j=0;j<8;j++){
                    float t=j*.083f+.12f;
                    tube(mix(tip,a,t),mix(tip,c,t)+Z*.006,.0027,blue);
                }
                at(v(.207*d,-.216,.624),ry(-.718*d),[&]{disc(O,Z,.061,.024,red);});
            }
            break;
        }
        default:break;
    }
}
}
