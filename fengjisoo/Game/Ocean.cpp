#include "Craft.hpp"
namespace alley {
void Craft::fin(V base,V back,V tip,V mid,Mat surface,float bulge){
    V edge[]={base,back,tip,mid};
    V n=unit(crossp(tip-base,mid-back));
    for(int d:{-1,1}){
        V crown=(base+mid+back+tip)*.25+n*d*bulge;
        for(int j=0;j<4;j++){
            V s=edge[j],t=edge[(j+1)%4];
            V normal=unit(crossp(s-crown,t-crown));
            if(dotp(normal,n)*d<0)normal=-normal;
            m.tri(s,t,crown,surface,normal);
        }
    }
}
void Craft::flukes(V p,float k,Mat surface){
    for(int s:{-1,1})fin(p,p+v(.15*s,.034,.011)*k,p+v(.365*s,-.111,.128)*k,p+v(.115*s,-.079,.044)*k,surface,.036*k);
}
void Craft::ocean(){
    Mat lily=tint(0xfff6d5),orange=lacquer(0xef7524),navy=lacquer(0x234362),poppy=lacquer(0xe65038),
        violet=tint(0x8159a9),coral=tint(0xd25564),azure=tint(0x4486af),
        luminous=Mat(0x70dfff,Lamp),pink=Mat(0xff9bc4,Lamp);
    auto bridge=[&](V p,float rad,int n){
        for(int j=0;j<n;j++){
            V d=heading(j*tau/n)*rad;
            tube(p+d,p+d+Z*.118,.007,ivory);
        }
        loop(p+Z*.117,Z,rad,.009,gold);
    };
    switch(b){
        case Body::Swan:case Body::Duck:{
            bool goose=b==Body::Swan;
            Mat coat=goose?lily:yellow;
            V breast=v(0,0,.285);
            ball(breast,v(.43,.403,.259),coat,24);
            ball(breast-Z*.147,v(.361,.31,.121),goose?ivory:orange);
            for(int s:{-1,1}){
                at(breast+v(s*.322,-.07,.049),rx(-.317f)*ry(.283*s),[&]{
                    ball(O,v(.144,.272,.149),goose?ivory:yellow);
                    for(int j=0;j<4;j++)ball(v(s*.076,-.061,.08-.061*j),v(.054,.235-j*.019,.048),goose?white:tint(0xffc839),12);
                });
            }
            V head=v(0,goose?.244:.191,goose?.822:.687);
            if(goose){
                V last=v(0,.19,.366);
                for(int j=0;j<11;j++){
                    float t=j*.1f;
                    V p=v(0,.214-.089*sinf(t*tau-pi*.56),.387+.411*t);
                    tube(last,p,.086,lily,.087,12);marble(p,.086,lily);last=p;
                }
                at(v(0,-.1,.482),scale(v(1.41,.771,.82)),[&]{
                    soft(O,v(.309,.32,.137),red,.051,.023);soft(v(0,-.119,.12),v(.319,.077,.226),red,.063,.018);
                });
            }
            V r=goose?v(.193,.116,.119):v(.32,.235,.236);
            ball(head,r,coat,24);
            ball(head+Y*r.y-Z*.039,v(r.x*.89,r.y*.799,r.z*.293),orange);
            for(int s:{-1,1}){
                V e=head+r*v(.683*s,.715,.16);
                marble(e,goose?.031:.048,ink);
                marble(e+Y*(goose?.019:.034)+Z*.013,.009,lily);
                if(goose)tube(e+Z*.019,head+r*v(.207*s,.936,-.193),.019,ink);
            }
            ball(v(0,-.339,.392),v(.152,.153,.078),coat);
            if(!goose){
                disc(head+Z*.211,Z,.139,.027,navy);
                tube(head+Z*.227,head+Z*.286,.121,ivory,.147);
                disc(head+Z*.284,Z,.153,.018,navy);
                marble(head+Z*.3,.034,poppy);
            }
            break;
        }
        case Body::Paddle:{
            hull(navy,.996,.685);
            for(int i=0;i<2;i++){
                float z=.323+.214*i,y=-.03+.053*i;
                soft(v(0,y,z+.061),v(.573-i*.09,.624-.113*i,.221),ivory,.072,.019);
                windowRun(.287-i*.046,y-.253+.055*i,.072,8-i*2,z+.069,.043,.113,red);
                for(int d:{-1,1})box(v(0,y+(.309-.056*i)*d,z+.079),v(.425,.022,.119),glass,.007);
                soft(v(0,y,z+.179),v(.697-i*.08,.691-.113*i,.044),red,.073,.011);
                soft(v(0,y,z+.198),v(.678-i*.08,.68-.119*i,.019),ivory,.084,.007);
            }
            for(int s:{-1,1}){
                tube(v(.158*s,-.131,.665),v(.158*s,-.131,.977),.054,ink);
                disc(v(.158*s,-.131,.868),Z,.061,.112,red);
                loop(v(.158*s,-.131,.982),Z,.059,.012,gold);
                if(!detail)disc(v(.422*s,-.08,.319),X,.184,.175,red);
                for(int j=0;j<16;j++){
                    float y=j*.045-.344;
                    V t=v(.33*s,y,.269);
                    tube(t,t+Z*.103,.009,ivory);
                }
                tube(v(.33*s,-.344,.372),v(.33*s,.339,.372),.012,gold);
            }
            soft(v(0,.13,.793),v(.306,.176,.141),glass,.024,.009);
            soft(v(0,.13,.878),v(.339,.197,.043),blue,.027,.011);
            flag(v(0,.13,.887),.194,red);flag(v(0,-.443,.312),.388,poppy);
            break;
        }
        case Body::Beachball:{
            Mat colors[]={red,ivory,aqua,white,yellow,ivory,blue,white};
            V center=Z*.49;
            int n=detail?48:24,lines=detail?21:11;
            auto stripe=[&](int a,int b){
                float ang=tau*a/n,lat=pi*(float(b)/lines-.5f);
                return rot(heading(ang)*cosf(lat)+Z*sinf(lat),unit(v(1,-.68)),.937f);
            };
            for(int i=0;i<n;i++)for(int j=0;j<lines;j++){
                V x=stripe(i,j),y=stripe(i+1,j),z=stripe(i+1,j+1),w=stripe(i,j+1);
                m.quad(center+x*.491,center+y*.491,center+z*.491,center+w*.491,colors[i*8/n],unit(x+y+z+w));
                if(detail&&i%(n/8)==0)tube(center+x*.491,center+w*.491,.0045,white,-1,4);
            }
            V top=stripe(0,0);
            for(int i:{-1,1})disc(center+top*.482*i,top,.126,.035,red);
            break;
        }
        case Body::Orca:case Body::Whale:{
            bool orca=b==Body::Orca;
            Mat skin=orca?lacquer(0x202832,.472):azure;
            V torso=v(0,.099,.349);
            ball(torso,v(.38,.361,.263),skin,26);
            ball(torso+v(0,.048,-.113),v(.348,.331,.178),lily,22);
            V tail=v(0,-.369,.536);
            tube(torso-Y*.087,tail,.231,skin,.064,20);
            flukes(tail,1,skin);
            for(int d:{-1,1}){
                fin(v(.194*d,.133,.362),v(.416*d,.094,.37),v(.51*d,-.083,.229),v(.387*d,.002,.237),skin);
                V eye=v(.263*d,.347,.402);
                if(orca)ball(v(.337*d,.233,.426),v(.052,.079,.052),lily);
                else for(int j=0;j<8;j++){
                    float a=j*.42;
                    V f=v(.36f*cosf(a*.53)*d,.089+.311*sinf(a*.53),.439+.046*cosf(3.1*a));
                    marble(f,.022,ivory);
                }
                marble(eye,.037,ink);marble(eye+Y*.026f+Z*.019,.012,white);
            }
            if(orca){
                fin(v(0,-.177,.441),v(0,-.122,.678),v(0,-.111,.932),v(0,.061,.501),ink,.039);
                for(int d:{-1,1})ball(v(.16*d,-.16,.493),v(.04,.076,.03),ivory,11);
            }else{
                loop(v(0,.14,.611),Z,.063,.016,navy);
                for(int j=0;j<7;j++){
                    V d=heading(j*tau/7);
                    V prev=v(0,.14,.608);
                    for(int i=1;i<8;i++){
                        float t=i*.125f;
                        V p=v(0,.14,.604)+Z*((j%2?.338:.252)*sinf(2.33*t))+d*t*t*.196;
                        tube(prev,p,.018,j%2?luminous:ivory,.011,6);
                        prev=p;
                    }
                    marble(prev+d*.046-Z*.041,.027,luminous);
                }
            }
            break;
        }
        case Body::Jelly:{
            Mat glow=tint(0x795aa9),cap=tint(0xbb99ee);
            m.spin(Z*.532,{{0,0},{.381,0},{.467,.064},{.446,.181},{.401,.269},{.302,.362},{.196,.411},{0,.446}},cap,detail?36:17);
            for(int j=0;j<15;j++){
                V d=heading(j*tau/15),t=rot(d,Z,pi*.5);
                ball(d*.411+Z*.554,v(.091,.091,.066),j%2?glow:cap,12);
                if(j%2==0){
                    V prev=d*.293+Z*.557;
                    int n=detail?13:6;
                    for(int i=1;i<=n;i++){
                        float a=float(i)/n;
                        V h=Z*(.56-(.364+.12*cosf(j*6.1))*a)+d*(.287+.074*sinf(a*8.32+j*.61))+t*.051*sinf(j+a*6.22);
                        tube(prev,h,.037-.02*a,j%4?coral:violet,.036-.02*a,6);
                        if(detail&&i%2)marble(prev,.026,j%4?pink:luminous);
                        prev=h;
                    }
                    marble(prev,.039,j%4?pink:luminous);
                }
                V p=d*.341+Z*.848;
                marble(p,.031,j%2?pink:ivory);
            }
            loop(Z*.608,Z,.469,.013,luminous);
            eyes(.126,.427,.726,.057,.246);
            for(int d:{-1,1})ball(v(.226*d,.384,.662),v(.056,.032,.024),pink);
            break;
        }
        case Body::Crab:{
            ball(Z*.39,v(.282,.336,.316),poppy,22);
            ball(v(0,.069,.27),v(.243,.274,.201),orange);
            for(int d:{-1,1}){
                for(int k=0;k<4;k++){
                    V base=v(.177*d,.041-k*.056,.422),joint=v((.367-.022*k)*d,.102-k*.128,.369),foot=joint+v(.061*d,-.032,.0)-Z*.332;
                    tube(base,joint,.056,red,.049);marble(joint,.054,poppy);
                    tube(joint,foot,.047,poppy,.016);
                }
                V arm=v(.33*d,.239,.631);
                tube(v(.16*d,.051,.399),v(.394*d,.119,.486),.059,red,.057);
                tube(v(.394*d,.119,.486),arm,.047,poppy,.059);
                ball(arm,v(.122,.127,.137),poppy);
                V a=arm+v(.064*d,.024,.013),c=arm+v(.102*d,.068,.197),tip=arm+v(.022*d,.142,.32);
                tube(a,c,.092,poppy,.056);tube(c,tip,.057,poppy,.009);
                tube(arm-X*.052*d,arm+v(-.105*d,.068,.101),.054,poppy,.064);
                tube(arm+v(-.105*d,.068,.101),arm+v(-.066*d,.148,.214),.064,poppy,.008);
                tube(v(.096*d,.169,.514),v(.092*d,.194,.789),.031,poppy);
                ball(v(.092*d,.214,.803),v(.057,.084,.133),ivory);
                ball(v(.092*d,.273,.821),v(.029,.061,.074),ink);
            }
            break;
        }
        case Body::Turtle:{
            ball(Z*.282,v(.344,.337,.262),jade,24);
            ball(Z*.357,v(.329,.318,.253),green);
            at(Z*.239,scale(v(1,.948,1.13)),[&]{loop(O,Z,.327,.043,yellow);});
            for(int i=0;i<10;i++)at(Z*.348,rz(i*tau/10),[&]{
                ball(Y*.267,v(.098,.068,.129),i%2?jade:paint(0x587934),10);
            });
            ball(v(0,.334,.263),v(.146,.156,.18),jade);
            ball(v(0,.365,.187),v(.118,.126,.096),ivory);
            eyes(.081,.446,.319,.038,.493);
            for(int d:{-1,1})for(int f:{-1,1})at(v(.303*d,.134*f,.191),rz(d*f*.628),[&]{ball(O,v(.208,.066,.078),jade,14);});
            ball(v(0,.007,.518),v(.223,.188,.121),Mat(0xffcc87,Grit,.36));
            for(int j=0;j<3;j++){
                V base=heading(j*tau/3)*.116f+Z*.588;
                V crown=base+Z*(j==1?.391:.246)+heading(j*tau/3)*.038;
                tube(base,crown,.032,oak,.019,7);
                for(int i=0;i<8;i++)blade(crown,heading(i*pi/4)*.168+Z*(.035-.021*i),.049,j*.21,i%2?green:jade);
                for(int i=0;i<3;i++)marble(crown+heading(i*tau/3)*.037-Z*.029,.027,oak);
            }
            break;
        }
        case Body::Squid:{
            ball(Z*.636,v(.336,.324,.323),coral,22);
            for(int j=0;j<8;j++){
                V d=heading(j*tau/8),t=rot(d,Z,pi*.5);
                V prev=d*.117+Z*.493;
                for(int i=1;i<12;i++){
                    float u=i/11.f,s=.085-.053*u;
                    V q=d*(.133+.319*sinf(2.12*u))+t*(.144*sinf(u*5+.2*j)*u)+Z*(.49-.363*sinf(1.986*u)+.031*sinf(j)*u);
                    tube(prev,q,s+.006,coral,s,8);
                    if(detail||i%3==0)marble(q,s,coral);
                    if(i>5&&i%2==0)marble(q+d*.043-.018*Z,s*.587,lily);
                    prev=q;
                }
            }
            eyes(.123,.291,.632,.076,.461);
            disc(v(0,.324,.503),Y,.071,.061,coral);disc(v(0,.361,.503),Y,.041,.023,ink);
            loop(v(0,.367,.503),Y,.058,.017,lily);
            at(v(-.156,0,.921),ry(-.36),[&]{
                disc(O,Z,.169,.024,blue);tube(Z*.011,Z*.084,.098,white,.143);
                marble(Z*.106,.033,red);
            });
            break;
        }
        case Body::Submarine:{
            ball(Z*.326,v(.396,.461,.285),yellow,26);
            soft(v(0,-.061,.66),v(.365,.257,.279),yellow,.093,.028);
            soft(v(0,-.059,.788),v(.424,.279,.094),red,.088,.019);
            windowRun(.177,-.131,.076,3,.688,.051,.088,chrome);
            tube(v(0,-.022,.79),v(0,-.022,.949),.04,navy);
            tube(v(0,-.045,.949),v(0,.047,.949),.052,navy);
            disc(v(0,.041,.949),Y,.057,.038,red);
            disc(v(0,.062,.949),Y,.046,.021,luminous);
            for(int d:{-1,1}){
                for(int i=-2;i<3;i++){
                    float t=.271f*i;
                    at(v(d*.377*cosf(t),.461*sinf(t),.379),rz(t*d)*scale(v(1,.361,1)),[&]{
                        disc(O,X,.088,.076,navy);loop(X*d*.041,X,.066,.013,gold);
                        disc(X*d*.037,X,.062,.018,glass);
                    });
                }
                fin(v(0,-.283,.355),v(.251*d,-.322,.369),v(.508*d,-.466,.32),v(0,-.401,.279),red);
            }
            bridge(v(0,-.07,.834),.091,6);
            fin(v(0,-.242,.313),v(0,-.41,.682),v(0,-.479,.674),v(0,-.435,.274),red,.058);
            disc(v(0,.446,.343),Y,.129,.042,ink);disc(v(0,.474,.343),Y,.098,.023,luminous);
            break;
        }
        default:break;
    }
}
}
