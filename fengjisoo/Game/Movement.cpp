#include "Craft.hpp"
namespace alley {
void Craft::movement(){
    switch(b){
        case Body::Alarm:
            tube(O,Z*.154,.018,gold);
            tube(v(-.057,0,.14),v(.057,0,.14),.04,gold);break;
        case Body::Sewing:
            loop(O,X,.233,.027,gold);
            for(int i=0;i<8;i++)tube(O,v(0,.231*cosf(i*pi*.25),.231*sinf(i*pi*.25)),.012,chrome);
            disc(O,X,.055,.096,ink);break;
        case Body::Clipper:clipperHalf(-1);break;
        case Body::Candy:{
            Mat palette[]={red,ivory,aqua,ivory,yellow,ivory,Mat(0xf5798d,Glaze,.43,.3),ivory};
            at(O,scale(v(1.235,1,1.235)),[&]{
                disc(O,Y,.337,.146,ivory,50);
                loop(O,Y,.331,.045,ivory,46);
                for(int j=0;j<8;j++)for(int d:{-1,1}){
                    auto knot=[&](float t,int k){
                        float a=tau*k/8+t*6.358f;
                        return v(cosf(a)*.345*t,d*(.111-.038*t*t),sinf(a)*.345*t);
                    };
                    for(int i=0;i<36;i++){
                        float a=i/36.f,z=(i+1)/36.f;
                        m.quad(knot(a,j),knot(a,j+1),knot(z,j+1),knot(z,j),palette[j],Y*d);
                    }
                }
            });break;
        }
        case Body::Sweeper:{
            at(O,scale(1.f),[&]{
                disc(O,Z,.212,.072,jade);
                for(int i=0;i<28;i++){
                    V a=heading(i*tau/28);
                    tube(a*.165,a*.231-Z*.069,.024,i%2?ink:tire(0x62523b),.028,5);
                }
                disc(Z*.056,Z,.127,.053,chrome);
                marble(Z*.096,.047,yellow);
            });break;
        }
        case Body::MixerCar:{
            at(O,rx(-pi*.5f),[&]{
                m.spin(O,{{.086,-.279},{.183,-.273},{.414,-.097},{.421,.077},{.326,.189},{.173,.244},{0,.261}},ivory,31);
                for(int j=0;j<2;j++){
                    loop(Z*(-.095+j*.181),Z,.417,.014,steel());
                    for(int k=0;k<3;k++)for(int i=0;i<29;i++){
                        auto point=[&](int e,float lat){
                            float u=e/29.f;
                            float a=(k+lat)*tau/3+u*2.59f;
                            float z=-.254+.488*u;
                            float r=z<-.097?.18f+1.317f*(z+.273):z<.077?.414f+(z+.097)*.045f:z<.189?.423f-(z-.077)*.852f:.331f-(z-.189)*2.69f;
                            return Z*z+heading(a)*(r+.019);
                        };
                        float w=.038f+j*.292;
                        m.quad(point(i,w),point(i+1,w),point(i+1,w+.23),point(i,w+.23),j?red:jade);
                    }
                }
            });break;
        }
        case Body::Ferris:dialWheel();break;
        case Body::Carousel:{
            disc(Z*.146,Z,.448,.042,oak,42);
            loop(Z*.165,Z,.441,.019,yellow,48);
            for(int j=0;j<8;j++){
                V p=heading(tau*j/8)*.335;
                stripes(p+Z*.138,p+Z*.726,.011,gold,ivory,11);
            }
            canopy(Z*.748,24,.497,.206,red,ivory);
            disc(Z*.683,Z,.472,.094,jade,42);
            loop(Z*.728,Z,.479,.023,gold,56);
            loop(Z*.64,Z,.473,.017,gold,52);
            for(int j=0;j<36;j++){
                V p=heading(tau*j/36);
                marble(p*.473+Z*.687,.022,j%2?sun:cherry);
                marble(p*.461+Z*.166,.018,sun);
            }
            marble(Z*.956,.051,gold);
            flag(Z*.958,.144,red);break;
        }
        case Body::Paddle:{
            at(O,scale(1.f),[&]{
                for(int d:{-1,1}){
                    loop(X*.086*d,X,.271,.028,red);
                    loop(X*.086*d,X,.154,.018,gold);
                    disc(X*.081*d,X,.062,.057,chrome);
                }
                for(int j=0;j<12;j++)at(O,rx(tau*j/12),[&]{
                    tube(O,Z*.286,.014,red);
                    box(Z*.288,v(.196,.043,.126),oak,.011);
                });
            });break;
        }
        case Body::Seaplane:{
            disc(O,Y,.031,.038,gold);
            for(int j=0;j<3;j++)at(O,ry(tau*j/3),[&]{
                ball(Z*.062,v(.014,.009,.067),ink,11);
                ball(Z*.119,v(.011,.011,.018),ivory,10);
            });break;
        }
        case Body::Chopper:{
            for(int j=0;j<4;j++)at(O,rz(j*pi/2),[&]{
                box(v(.031,.266,0),v(.052,.454,.032),ink,.012);
                box(v(.032,.462,.012),v(.054,.034,.031),yellow);
                tube(O,v(.031,.157,0),.016,chrome);
            });break;
        }
        case Body::Satellite:{
            tube(-X*.361,X*.361,.018,chrome);
            for(int d:{-1,1}){
                box(v(.327*d,0,0),v(.34,.493,.056),gold,.012);
                for(int k=0;k<5;k++)for(int j=0;j<5;j++){
                    V p=v((.202+.063*j)*d,(k-2)*.093,.031);
                    box(p,v(.056,.087,.029),tint(j%2?0x224882:0x303873));
                    box(p+Z*.016,v(.047,.01,.005),aqua);
                    box(p-Z*.067,v(.056,.087,.028),tint(0x224775));
                }
            }
            break;
        }
        case Body::Observatory:{
            ball(O,v(.297,.297,.303),aqua,28);
            loop(O,Z,.303,.029,gold);
            for(int k:{-1,1})loop(X*.059*k,X,.294,.019,ink,34);
            V d=unit(v(0,.882,.517));
            tube(d*.19,d*.539,.097,ivory,.109);
            disc(d*.402,d,.129,.027,gold);disc(d*.551,d,.127,.079,red);
            disc(d*.597,d,.109,.028,ink);disc(d*.608,d,.081,.023,glass);
            break;
        }
        case Body::Kite:{
            fin(v(-.087,.057,.037),v(.369,.249,.202),v(.327,-.114,.104),v(-.043,-.177,.006),aqua);
            fin(v(-.017,.087,.066),v(.366,.248,.238),v(.281,-.009,.212),v(.037,-.078,.087),red);
            tube(v(-.082,.054,.063),v(.371,.252,.24),.008,ivory);
            tube(v(.367,.246,.213),v(.315,-.114,.099),.009,ink);
            at(v(.183,.082,.184),rx(-1.38f),[&]{flower(O,.061,ivory);});
            for(int i=0;i<6;i++){
                V p=v(.054+i*.043,-.056+.017*i,.083+.009*i);
                m.tri(p,p+v(.057,-.182,.021),p+v(.044,.009,.016),i%2?ivory:yellow);
            }
            break;
        }
        case Body::Pelican:{
            fin(v(-.06,.14,.026),v(.236,.093,.099),v(.4,-.119,.002),v(.074,-.169,-.06),ivory,.043);
            for(int j=0;j<9;j++){
                V p=v(.126+j*.026,.055-j*.014,.042-j*.008);
                V d=v(.063+.045*sin(j*.39),-.214+.014*j,-.085+.008*j);
                blade(p,d,.041,-.051,j>4?blue:white);
            }
            break;
        }
        case Body::SkyWhale:{
            fin(v(.063,.136,0),v(.31,.016,-.037),v(.417,-.156,-.174),v(.149,-.124,-.052),blue,.057);
            V end=v(.413,-.155,-.171);
            tube(v(.184,.074,-.014),v(.31,.016,-.032),.012,gold);
            tube(v(.31,.016,-.032),end,.013,gold,.006);
            for(int j=0;j<6;j++){
                V p=v(.189+j*.026,-.037-.012*j,-.01-.014*j);
                marble(p,.012,j%2?ivory:sun);
            }
            break;
        }
        default:break;
    }
}
}
