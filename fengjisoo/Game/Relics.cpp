#include "Models.hpp"
namespace alley {
namespace{
const Mat wine=lacquer(0xa32c18,.39),cream=lacquer(0xf6dba4,.34),sun=brass(0xe5b557),forest=paint(0x285d4f,.716),
    sage=lacquer(0x427668,.45),ginger=wood(0xb88752,.74),ash=steel(0x5d5247,.59),iron=steel(0xc9b697,.37),
    black=tire(0x302723),fire=Mat(0xff7b34,Lamp),paper=Mat(0xe43c13,Straw,.32,.51),stripe=Mat(0xf8c873,BoltPaint);
}
void Models::buildRelics(){
    portraitGround=model([&]{
        block(v(0,0,-.032),v(60,60,.06),Mat(0xb7a983,Solid,.21,.76));
    });
    // The soda-stand special. Twin fins and a crown-cap turbine on its tail.
    auto& rocket=rig[int(Body::Rocket)];
    rocket.length=1.346;rocket.height=.56;
    rocket.pivot=v(0,.32,.351);
    rocket.base=model([&]{
        at(trans(Z*.36)*rx(-pi*.5f),[&]{
            spin(O,{{0,-.52},{.203,-.52},{.279,-.441},{.286,-.39},{.286,.379},{.26,.421},{.246,.449},{0,.449}},wine,28);
            for(int k:{-1,1}){
                ring(Z*k*.416,Z,.259,.027,iron,28,6);
                ring(Z*k*.348,Z,.285,.021,cream,30,6);
                ball(v(.28*k,0,.111),v(.049,.144,.144),iron,12,8);
                ball(v(.311*k,0,.111),v(.046,.104,.104),window(),12,7);
            }
            spin(O,{{.109,-.526},{.184,-.542},{.229,-.651},{.196,-.669},{.137,-.59},{0,-.59}},ash,28);
            ring(Z*-.661,Z,.21,.019,sun,28,6);
            cyl(Z*-.603,.152,.024,fire,21);
            for(int n=0;n<12;n++)at(rz(n*tau/12),[&]{block(v(0,.173,-.538),v(.027,.046,.111),sun,.006);});
        });
        for(int d:{-1,1}){
            V q=v(.214*d,-.436,.346);
            V a=q+v(.304*d,-.121,-.204),b=q+v(.01*d,.416,0);
            tri(q,a,b,cream,Z);tri(q-Z*.044,a-Z*.044,b-Z*.044,wine,-Z);
            beam(a,b,.043,.04,sun,.012);
            rod(v(.327*d,-.519,.168),v(.327*d,.048,.168),.096,cream,13,.073,true);
            rod(v(.326*d,-.528,.168),v(.326*d,-.613,.168),.078,ash,12,.09,true);
        }
        streak(v(0,-.051,.651),Y*.537f,-X*.446f,stripe);
        shell(v(0,.449,.252),v(.452,.41,.087),.121,.028,iron);
        jaw(v(0,.591,.291),.417,.103,5,false,.038);
    });
    rocket.lid=model([&]{
        ball(v(0,.442,.442),v(.273,.286,.157),cream,20,9);
        jaw(v(0,.594,.431),.396,.094,6,true,.073);
    });
    // Segmented melon: two independent hemispheres open along the equator.
    auto& melon=rig[int(Body::Melon)];
    melon.length=1.039;melon.height=1;melon.pivot=v(0,-.433,.509);
    auto rind=[&](int d){
        V center=Z*.51f,axis=Z*d;
        constexpr int sides=36,bands=8;
        const Mat pith(0xf2dda3,Skin),cut(0xe44831,Skin,.28,.38),edge(0xb4ce63,Skin);
        auto meridian=[](int i,float f){
            float a=tau*(i%sides)/sides;
            return heading(a+.038f*sinf(f*14+a));
        };
        for(int j=0;j<sides;j++){
            Mat skin(j%4==0?0x2e5926:j%4==1?0x70912b:0x59842b,Skin,.391,.47);
            V rim[2];
            uint32_t start=uint32_t(vertices.size());
            for(int k=0;k<=bands;k++){
                float f=float(k)/bands,a=mix(.082f,pi*.5f,f);
                for(int i:{j,j+1}){
                    V n=k==bands?axis:meridian(i,f)*cosf(a)+axis*sinf(a);
                    V q=center+n*.492f;
                    if(k==0)rim[i-j]=q;
                    if(d<0&&k>=bands-1)q.z=.002f; // flattened contact patch
                    vertex(q,n,uv(tau*i/sides*.492f,a*.492f),skin);
                }
                if(!k)continue;
                uint32_t ix=start+2*(k-1);
                if(k==bands)triI(ix,ix+(d>0?2:1),ix+(d>0?1:2));
                else if(d>0)quadI(ix,ix+2,ix+3,ix+1);
                else quadI(ix,ix+1,ix+3,ix+2);
            }
            // Stitch both coloured bevels and the inset flesh to the exact
            // stripe endpoints. A smaller independent disc left a daylight gap.
            V a=meridian(j,0),b=meridian(j+1,0);
            if(d<0){std::swap(a,b);std::swap(rim[0],rim[1]);}
            auto atRim=[&](V dir,float r,float h){return center+dir*r+axis*h;};
            auto band=[&](float r,float h,float to,float depth,Mat m){
                quad(atRim(a,r,h),atRim(b,r,h),atRim(b,to,depth),atRim(a,to,depth),m);
            };
            quad(rim[0],rim[1],atRim(b,.475f,.024f),atRim(a,.475f,.024f),edge);
            band(.475f,.024f,.426f,.024f,pith);
            band(.426f,.024f,.414f,.038f,cut);
            tri(atRim(a,.414f,.038f),atRim(b,.414f,.038f),center+axis*.038f,cut,-axis);
        }
        for(int j=0;j<14;j++){
            float a=j*tau/14;
            at(trans(center+axis*.038f)*rz(-a),[&]{
                ball(Y*(j%2?.253f:.279f),v(.015,.027,.009),black,7,4);
            });
        }
        jaw(center+v(0,.359,.038*d),.584,.052,d>0?8:7,d>0,.109);
        if(d>0){
            rod(Z*.978,v(.043,.017,1.12),.021,ginger,8,-1,true);
            blade(v(.025,.010,1.062),v(.264,.11,-.083),.113,-.13,Mat(0x4a7927,Leaf));
            for(int s:{-1,1}){
                V q=v(.14*s,.416,.726),n=unit(q-center);
                at(along(q-n,q+n),[&]{
                    ball(O,v(.067,.081,.025),cream,12,7);
                    ball(v(0,-.004,.014),v(.051,.065,.023),black,12,7);
                    ball(v(-.014,.018,.034),.011,cream,7,4);
                });
            }
            // The enamel fruit seal nods with the lid in the chase view.
            at(trans(center)*rx(1.02f)*trans(Z*.49f),[&]{
                spin(O,{{.109,-.031},{.122,-.013},{.121,.002},{.111,.010}},sun,16);
                spin(O,{{.111,.010},{0,.010}},wine,16);
                streak(Z*.012f,X*.169f,Y*.256f,stripe);
            });
        }else{
            V p=melon.pivot;
            rod(p-X*.223f,p+X*.223f,.043,forest,12);
            for(int s:{-1,1})rod(p+X*(s*.168f),p+X*(s*.233f),.049,sun,10,-1,true);
        }
    };
    melon.base=model([&]{rind(-1);});melon.lid=model([&]{rind(1);});
    auto& mono=rig[int(Body::Mono)];mono.length=1.236;mono.height=1.02f;mono.pivot=v(0,.03,.806);
    mono.base=model([&]{
        for(int d:{-1,1}){
            V c=v(.139*d,0,.474);
            rod(c,v(.069*d,-.054,1.007),.044,forest,10);
            rod(c-X*d*.056,c+X*d*.096,.107,sun,16,-1,true);
            block(c+X*d*.101,v(.056,.154,.038),black,.011);
        }
        rod(v(-.421,.152,1.049),v(.421,.152,1.049),.04,iron,12);
        for(int d:{-1,1})rod(v(.272*d,.144,1.049),v(.411*d,.152,1.049),.054,black,12,-1,true);
        shell(v(0,-.166,.978),v(.388,.531,.117),.159,.057,wine);
        ball(v(0,.159,1.133),.119,sun,14,7);
        shell(v(0,.35,.893),v(.424,.387,.066),.061,.028,forest);
        jaw(v(0,.494,.922),.411,.081,6,false,.033);
    });
    mono.lid=model([&]{shell(v(0,.339,1.069),v(.419,.389,.063),.084,.023,iron);jaw(v(0,.493,1.046),.397,.079,5,true);});
    mono.extra=model([&]{
        ring(O,Z,.419,.059,black,36,9);
        ring(O,Z,.366,.023,iron,36,6);
        for(int j=0;j<26;j++)rod(Z*(j%2?.064:-.064),heading(j*tau/26)*.36,.007,sun,6);
        cyl(O,.097,.182,iron,14);
        for(int j=0;j<4;j++)ball(heading(j*tau/4)*.314,.028,wine,9,5);
    });
    auto& balloon=rig[int(Body::Lantern)];balloon.length=1.1;balloon.height=1.38f;
    balloon.base=model([&]{
        lantern(Z*.98,1.962,true);
        shell(v(0,0,.174),v(.639,.698,.284),.124,.031,forest);
        for(int j=0;j<4;j++)at(rz(j*tau/4),[&]{
            for(int k=0;k<2;k++)block(v(0,-.341,.076+k*.172),v(.667,.034,.053),ginger,.007);
            rod(v(.251,.251,.214),v(.242,.242,.76),.013,sun);
            at(trans(v(0,-.536,.99))*rx(pi*.5f),[&]{
                cyl(O,.159,.041,wine,16,.007);
                streak(Z*.026,X*.214f,Y*.316f,stripe);
            });
        });
        jaw(v(0,.321,.29),.539,.082,6,false);
        ball(Z*.427,.104,fire);
    });
    balloon.pivot=v(0,-.01,.411);
    balloon.lid=model([&]{
        shell(v(0,.23,.461),v(.61,.381,.063),.056,.013,sun);
        jaw(v(0,.358,.434),.528,.087,5,true);
    });
    auto& tea=rig[int(Body::Teapot)];
    tea.length=1.386;tea.height=.79;tea.pivot=v(0,-.214,.783);
    tea.base=model([&]{
        spin(O,{{.197,.11},{.276,.11},{.297,.161},{.393,.221},{.471,.337},{.491,.486},{.423,.663},
            {.313,.798},{.247,.806},{.211,.785},{.199,.573},{0,.487}},Mat(0x3b8973,Glaze),32);
        for(int j=0;j<3;j++)ring(Z*(.137+.329*j),Z,j==0?.293f:j==1?.49f:.292f,.016,sun,32,7);
        ring(v(0,-.436,.511),X,.307,.057,forest,34,8);
        line({v(0,.349,.43),v(0,.594,.523),v(0,.677,.728)},.124,forest,14);
        rod(v(0,.676,.711),v(0,.794,.836),.124,sage,16,.096,true);
        for(int j=0;j<10;j++)at(rz(tau*j/10),[&]{flower(v(0,-.481,.409),X,Z,-Y,.058,0xe3ad74);});
        jaw(v(0,.212,.801),.422,.087,6,false,.082);
    });
    tea.lid=model([&]{
        spin(O,{{0,.831},{.312,.831},{.318,.861},{.206,.923},{.144,.95},{0,.956}},sage,27);
        ball(Z*.97,.081,sun);jaw(v(0,.211,.837),.401,.084,5,true,.081);
    });
    auto& lion=rig[int(Body::Lion)];
    lion.length=1.994;lion.height=1.f;lion.pivot=v(0,.433,1.125);
    lion.base=model([&]{
        ball(v(0,-.229,.692),v(.711,.748,.544),wine,20,12);
        for(int s:{-1,1})for(int t:{-1,1}){
            V a=v(.461*s,.421*t,.21);
            rod(a,a+Z*.552,.163,ginger,10,.201,true);
            ball(a,v(.224,.328,.217),sun,11,7);
        }
        ball(v(0,.697,.818),v(.616,.57,.141),wine,13,7);
        jaw(v(0,1.08,.89),1.011,.193,7,false,.183);
        for(int j=0;j<5;j++)ball(v(.273*sinf(j),-.961-.084*j,.673+.115*j),.177,j%2?cream:paper,10,6);
    });
    lion.lid=model([&]{
        ball(v(0,.39,1.379),v(.72,.682,.658),wine,24,13);
        for(int s:{-1,1}){
            V q=v(.399*s,.891,1.528);
            ball(q,.282,cream,16,9);
            ball(q+Y*.161,.173,black,15,8);
            ball(q+Y*.293+Z*.061,.064,cream,9,5);
            ring(q+Y*.064,Y,.289,.05,sun,19,6);
            ball(v(.717*s,.226,1.746),v(.189,.111,.268),forest,11,6);
        }
        for(int j=0;j<22;j++)ball(v(.76*cosf(tau*j/22),.374,1.428+.617*sinf(tau*j/22)),.169,j%3?cream:sun,10,6);
        ball(v(0,1.031,1.323),v(.297,.263,.192),forest);
        ball(v(0,.57,2.04),.172,sun);
        jaw(v(0,1.011,1.119),1.041,.165,8,true,.164);
    });
    auto& magnet=rig[int(Body::Magnet)];magnet.base=objectID[int(K::Crane)];magnet.length=18.45;magnet.height=1.061;
    // The cab's rear panel is at y=-4.565, between the two backstays.
    // Reuse a hub and a riveted bar without splitting the harbour crane.
    magnet.pivot=v(0,-4.599f,9.13f);
    magnet.extra=clutch;
    magnet.lid=rollerLinks[0];
    auto& beacon=rig[int(Body::Beacon)];beacon.base=objectID[int(K::Lighthouse)];beacon.length=13.67;beacon.height=1.3f;
    lampRotor=model([&]{
        for(int s:{-1,1}){
            rod(v(0,1.14*s,13.813),v(0,1.779*s,13.813),.67,ash,14,.804,true);
            ball(v(0,1.817*s,13.813),v(.682,.357,.684),fire,14,7);
        }
    });
}
}

