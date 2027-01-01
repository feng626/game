#include "Craft.hpp"
namespace alley {
static Mat syrup(int color){return Mat(color,Glaze,.64,.257);}
void Craft::nightMarket(){
    const Mat dough=Mat(0xffe2a3,Skin,.4,.72),peach=syrup(0xf88f8f),
        lime=Mat(0x97bc41,Leaf,.52),orange=syrup(0xff8b24),berry=syrup(0xcf2418),
        chocolate=Mat(0x60281a,Glaze,.251,.39),milk=tint(0xfff5d9);
    const Mat band(0xd5954b,Timber,.23),bamboo(0xf5c271,Timber,.17);
    int sides=detail?34:16;
    auto bun=[&](V p,float scaleFactor){
        at(p,scale(scaleFactor),[&]{
            m.spin(O,{{0,0},{.288,.016},{.393,.067},{.461,.217},{.487,.338},{.429,.498},{.309,.647},{.088,.773},{0,.751}},dough,sides);
            int n=detail?14:9;
            for(int j=0;j<n;j++)at(O,rz(tau*j/n),[&]{
                ball(v(0,.327,.493),v(.094,.122,.16),dough,12);
                at(v(.047,.182,.659),rz(-.23f)*rx(-.657f),[&]{ball(O,v(.067,.226,.078),milk,12);});
            });
            disc(Z*.791,Z,.055,.039,band);
        });
    };
    auto creel=[&](float height){
        tube(Z*(height+.016),Z*(height+.253),.421,bamboo,.427,sides);
        for(int j=0;j<4;j++)loop(Z*(height+.049+j*.059),Z,.429,.023,j%3==0?band:bamboo);
        if(detail)for(int i=0;i<6;i++){
            V h=heading(tau*i/6+.394);
            for(int j=0;j<2;j++)
                tube(h*.427+Z*(height+.049+j*.17),h*.454+Z*(height+.049+j*.17),.017,oak);
        }
        disc(Z*(height+.243),Z,.40,.04,oak,sides);
    };
    switch(b){
        case Body::Pear:{
            Mat skin(0xecbd42,Skin,.44,.436);
            m.spin(O,{{0,.008},{.21,.021},{.354,.079},{.427,.17},{.47,.29},{.447,.402},{.373,.529},{.297,.608},{.241,.747},{.162,.808},{.088,.821},{0,.795}},skin,sides);
            tube(Z*.774,v(-.057,.01,.986),.028,oak,.021);
            blade(Z*.864,v(.319,-.068,.101),.104,.367,green);
            blade(Z*.855,v(-.273,.132,-.109),.09,1.0,lime);
            eyes(.141,.433,.337,.047,.29);
            for(int k:{-1,1})ball(v(k*.236,.398,.252),v(.068,.022,.031),peach);
            break;
        }
        case Body::Pine:{
            ball(Z*.357,v(.371,.371,.351),band,22);
            int n=detail?12:8;
            for(int j=0;j<7;j++)for(int k=0;k<n;k++){
                float lat=(j-3)*.36f;
                V h=heading((k+(j%2)*.5)*tau/n);
                V d=Z*sinf(lat)+h*cosf(lat);
                at(Z*.356+d*.347,rz(-(k+(j%2)*.5)*tau/n)*rx(lat),[&]{
                    ball(O,v(detail?.102:.14,.059,.067),j%2?orange:yellow,10);
                    if(detail)tube(Y*.043,v(0,.092,.021),.037,bamboo,.004,5);
                });
            }
            for(int j=0;j<16;j++){
                V d=heading(j*2.38);
                float a=j*.061f;
                blade(Z*.622,d*(.38-.32*a)+Z*(.103+.33*a),.086,j%2?.22:-.21,j%2?lime:jade);
            }
            eyes(.146,.395,.34,.057,.28);break;
        }
        case Body::Hotpot:{
            Mat copper=brass(0xb9582a);
            m.spin(O,{{0,.025},{.286,.025},{.304,.069},{.198,.179},{.291,.241},{.37,.278},{.44,.421},{.459,.538},{.404,.552},{.367,.398},{.331,.337},{0,.316}},copper,sides);
            loop(Z*.533,Z,.438,.028,gold);loop(Z*.073,Z,.278,.022,gold);
            disc(Z*.491,Z,.418,.047,syrup(0xc4320d),sides);
            m.spin(O,{{.204,.351},{.173,.574},{.131,.699},{.109,.913},{.121,.951},{.089,.951},{.078,.726}},copper,sides);
            disc(Z*.901,Z,.101,.024,ink);
            loop(Z*.959,Z,.119,.019,gold);
            for(int d:{-1,1})at(v(d*.419,0,.462),scale(v(.91,1,.625)),[&]{
                loop(O,X+Z*.51*d,.127,.029,oak);
                disc(Z*.073,X,.042,.151,gold);
            });
            for(int j=0;j<(detail?17:9);j++)at(Z*.511,rz(j*2.421),[&]{
                V p=Y*(j%2?.237:.358);
                if(j%4==0)box(p,v(.087,.09,.069),ivory,.011);
                else if(j%4==1)ball(p,v(.029,.072,.018),berry,9);
                else if(j%4==2)blade(p,v(.061,.029,.109),.041,.29,lime);
                else marble(p,.036,peach);
            });
            if(detail)for(int j=0;j<14;j++)disc(heading(j*tau/14)*.254+Z*.107,heading(j*tau/14),.028,.031,j%2?cherry:ink);
            eyes(.144,.403,.43,.051,.44);break;
        }
        case Body::Bun:{
            disc(Z*.057,Z,.404,.091,jade);
            loop(Z*.092,Z,.422,.034,ivory);
            bun(Z*.086,1);
            eyes(.158,.46,.42,.061,.26);
            for(int d:{-1,1})ball(v(d*.252,.401,.327),v(.069,.028,.039),peach);
            blade(Z*.865,v(.24,0,.108),.085,.54,lime);
            blade(Z*.864,v(-.157,0,.184),.073,-.36,green);
            break;
        }
        case Body::Corn:{
            V p=Z*.47;
            tube(p-Y*.454,p+Y*.431,.294,yellow,.207);
            tube(p-Y*.484,p-Y*.301,.121,bamboo);
            int n=detail?10:7;
            for(int j=0;j<12;j++){
                float a=.237+.084*sinf(.537+j*.229f);
                for(int k=0;k<n;k++)at(p+Y*(j*.071-.36),ry(k*tau/n),[&]{
                    ball(Z*a,v(.117,.041,.082),(j+k*4)%7==0?orange:(j+k)%2?yellow:syrup(0xffce48),10);
                });
            }
            ball(p+Y*.421,v(.211,.047,.241),yellow);
            for(int j=0;j<7;j++){
                V root=v(0,-.393,.484);
                V d=rot(Z,Y,.647*j+1.178);
                blade(root,d*.531+Y*(.481+.273f*cosf(j*3.53)),.187,.425,j%2?green:lime);
            }
            eyes(.117,.445,.51,.082,.147);break;
        }
        case Body::Haw:{
            tube(v(0,-.481,.376),v(0,.486,.488),.037,bamboo);
            tube(v(0,-.493,.382),v(0,-.317,.391),.084,red);
            for(int j=0;j<5;j++){
                V c=v(0,j*.156-.263,.419+j*.022);
                at(c,rz(.015*j),[&]{
                    ball(O,v(.334,.073,.249),Mat(j%2?0xc3191b:0xf0301b,Glaze,.229,.438),22);
                    if(detail)for(int k=0;k<8;k++)ball(v(.23*sinf(k*6.32+j*.73),.051*cosf(k*2.42),.199+.059*sinf(k*.87)),v(.033,.007,.012),milk,7);
                });
            }
            at(v(0,.424,.557),scale(v(1,.27,.74)),[&]{eyes(.124,0,0,.064,.18);});break;
        }
        case Body::Goldfish:{
            disc(Z*.055,Z,.309,.077,jade);
            loop(Z*.078,Z,.311,.028,gold);
            auto water=tint(0x55bac8);
            m.spin(O,{{.24,.077},{.314,.139},{.432,.338},{.464,.509},{.44,.656},{.403,.748},{.342,.818},{0,.818}},water,sides);
            loop(Z*.834,Z,.327,.042,ivory);
            for(int k=0;k<3;k++)at(Z*(k*.035+.429),rz(k*tau/3+.57),[&]{
                V p=Y*.463;
                ball(p,v(.172,.052,.122),orange,15);
                ball(p+v(.048,0,-.063),v(.088,.049,.063),milk,13);
                for(int d:{-1,1})m.tri(p-X*.113,p+v(-.247,-.053,.128*d),p+v(-.231,-.051,.018*d),red,Y);
                marble(p+v(.092,.026,.031),.043,milk);marble(p+v(.103,.061,.032),.021,ink);
                for(int j=0;j<3;j++)marble(p+v(.18-j*.029,-.034,.081+j*.071),.023-.003*j,milk);
            });
            for(int k=0;k<8;k++)blade(heading(k)*.076+Z*.809,heading(k)*.184+Z*(k%2?.102:.184),.061,.36,k%2?lime:green);
            break;
        }
        case Body::Bamboo:{
            creel(0);creel(.265);creel(.53);
            for(int j=0;j<5;j++)bun(Z*.782+heading(j*tau/5)*.241,.282);
            bun(Z*.791,.238);
            eyes(.134,.411,.404,.054,.43);break;
        }
        case Body::Sundae:{
            m.spin(O,{{0,.018},{.102,.018},{.319,.522},{0,.522}},band,24);
            for(int j=0;j<12;j++)for(int d:{-1,1}){
                V last=heading(tau*j/12)*.107+Z*.029;
                int total=detail?9:4;
                for(int k=1;k<=total;k++){
                    float q=float(k)/total;
                    V next=heading(tau*j/12+d*q*1.68f)*(.107+.213*q)+Z*(.029+.491*q);
                    tube(last,next,.010,bamboo,-1,5);last=next;
                }
            }
            loop(Z*.516,Z,.318,.029,bamboo);
            for(int i=0;i<10;i++)ball(Z*.558+heading(tau*i/10)*.314,v(.11,.11,.073),milk,11);
            ball(Z*.658,v(.392,.392,.205),peach,24);
            for(int j=0;j<(detail?35:12);j++){
                float a=.101+j*.0368f;V d=heading(j*2.44);
                V p=Z*(.661+.205*cosf(a))+d*.391*sinf(a);
                tube(p,p+heading(j*1.517)*.056,.011,j%3==0?yellow:j%3==1?aqua:chocolate,-1,6);
            }
            marble(Z*.908,.089,berry);
            tube(Z*.978,v(-.051,0,1.031),.012,oak);
            blade(Z*.984,v(.141,.006,.021),.049,.2,green);
            eyes(.117,.37,.659,.044,.29);break;
        }
        case Body::Candy:{
            stripes(Z*.03,Z*.709,.058,white,aqua,10);
            for(int d:{-1,1}){
                V p=v(.142*d,.026,.29);
                ball(p,v(.117,.053,.064),red,14);
                m.tri(v(0,.019,.288),v(.21*d,.031,.103),v(.084*d,.071,.119),red,Y);
            }
            marble(v(0,.063,.279),.068,yellow);
            if(!detail)at(v(0,.089,.673),[&]{disc(O,Y,.337,.116,peach);loop(O,Y,.277,.057,ivory);});
            break;
        }
        case Body::Cake:{
            for(int j=0;j<3;j++){
                float z=.041+.236*j,r=.43-j*.092;
                disc(Z*(z+.102),Z,r,.233,j%2?peach:dough,sides);
                loop(Z*(z+.068),Z,r,.016,j%2?milk:berry);
                disc(Z*(z+.203),Z,r+.016,.063,milk,sides);
                int n=18-3*j;
                for(int i=0;i<n;i++){
                    V d=heading(i*tau/n);
                    ball(d*r+Z*(z+.174),v(.046,.046,.067-(i%3)*.014),milk,10);
                    if(j!=2&&i%2==0)marble(d*(r-.035)+Z*(z+.248),.041,berry);
                }
            }
            for(int k=0;k<8;k++)ball(Z*.774+heading(k*tau/8)*.195,v(.071,.071,.067),peach,10);
            marble(Z*.844,.116,berry);tube(Z*.917,v(.092,0,1.051),.014,oak);
            blade(Z*.975,v(-.163,0,.067),.063,.314,green);
            eyes(.139,.408,.15,.054,.26);break;
        }
        case Body::Soda:{
            m.spin(O,{{0,.017},{.288,.017},{.342,.054},{.346,.186},{.313,.267},{.325,.527},{.364,.627},{.349,.677},{.212,.741},{.127,.826},{.119,.951},{0,.958}},orange,sides);
            disc(Z*.384,Z,.336,.291,red,sides);
            for(int c:{-1,1})loop(Z*(.386+.14*c),Z,.329,.021,ivory);
            for(int j=0;j<3;j++)at(Z*.383,rz(j*tau/3+.17f)*scale(v(1,1,.53)),[&]{
                disc(Y*.336,Y,.179,.03,milk,22);disc(Y*.356,Y,.156,.02,yellow,22);
                for(int k=0;k<8;k++)tube(Y*.37,Y*.37+rot(X,Y,k*tau/8)*.155,.009,milk,-1,6);
                blade(v(.084,.367,.105),v(.148,-.058,.105),.054,.96,green);
            });
            disc(Z*.937,Z,.152,.062,jade,32);
            for(int k=0;k<18;k++)tube(heading(k*tau/18)*.15+Z*.907,heading(k*tau/18)*.152+Z*.951,.012,aqua,-1,6);
            eyes(.106,.339,.632,.056,.29);break;
        }
        default:break;
    }
}
}
