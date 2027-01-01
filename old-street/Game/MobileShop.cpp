#include "World.hpp"
#include "ShopLamp.hpp"
namespace alley {
namespace{
const Mat timber=wood(0x705032,1.14),lintel=wood(0x86562e,.72),jade=paint(0x346456,.9),
    plaster(0xd9bd92,Plaster,2.66,.86),raw=steel(0x987557,.53),brick(0xac8662,Brick,1.82),iron=steel(0x49413e,.67);
void pitchedRoof(Builder& mesh,V center,float width,float depth,float ridge,int hue,bool detail,bool moving){
    // Tiles run down the pitch. Rows overlap and end in a rounded exposed lip at the eaves.
    Mat tile=Mat(hue,Roof,1.79,.86);
    float slope=atan2f(ridge,depth*.5f);
    float run=sqrtf(ridge*ridge+depth*depth*.25f);
    Random gen{uint32_t(6385+int(width*100))};
    for(int side:{-1,1}){
        V a=center+v(0,depth*side*.25f,ridge*.5f);
        mesh.at(trans(a)*rx(-side*slope),[&]{
            mesh.block(v(0,0,-.093),v(width,run,.161),timber);
            mesh.block(v(0,0,.034),v(width+.03,run+.116,.076),tile);
            if(detail){
                int n=std::max(2,int(width/.162f));
                for(int i=0;i<=n;i++){
                    float x=-width*.5+i*width/n;
                    float rs=gen.rnd(.063,.083);
                    float tone=gen.rnd(.83f,1.29f);
                    auto course=[&](float start,float finish,float radius,bool band){
                        Mat glaze=tile.tint(band?.68f:tone);
                        if(moving){
                            // 07C has 11 rows. Register its mortar lines with
                            // the physical overlaps, including the short sleeves.
                            constexpr float pitch=.38f*11.f;
                            float offset=.005f+(-run*.5f+.327f-(start+finish)*.5f)/pitch;
                            float strip=.063f+float((i*5)%8)*.125f;
                            glaze=tile.tint((band?.85f:1.f)*(.995f+.64f*(tone-1.06f)));
                            glaze.tile=pitch;
                            glaze.offset=uv(strip-1.5f*pi*radius/pitch,offset);
                        }
                        size_t first=mesh.vertices.size();
                        mesh.rod(v(x,start,.082),v(x,finish,.082),radius,glaze,band?7:9,radius,!band);
                        if(!moving)return;
                        // Keep the lip and cap normals sharp. A gentler crown
                        // spreads the sunny stripe across the sides of each roll.
                        V up=vec(mesh.xf,Z),axis=vec(mesh.xf,Y);
                        for(size_t j=first;j<mesh.vertices.size();++j){
                            auto& n=mesh.vertices[j].n;
                            V N=v(n.x,n.y,n.z);
                            if(fabsf(dotp(axis,N))>.5f||dotp(N,up)<-.01f)continue;
                            V soft=unit(N+up*.36f);
                            n={soft.x,soft.y,soft.z};
                        }
                    };
                    course(-run*.5-.098,run*.5+.098,rs,false);
                    for(float t=-run*.5+.31;t<run*.48;t+=.38)
                        course(t,t+.034f,rs+.009f,true);
                    if(i%3==0)mesh.block(v(x,0,-.187),v(.092,run+.02,.113),lintel);
                }
                for(int s:{-1,1})mesh.block(v(width*.5f*s,0,-.084),v(.117,run+.176,.191),timber,.012);
            }
        });
        V m=center+X*side*(width*.5f-.42f);
        mesh.tri(m-Y*depth*.47f,m+Y*depth*.47f,m+Z*ridge,plaster,X*side);
    }
    mesh.rod(center+v(-width*.5-.07,0,ridge+.093),center+v(width*.5+.07,0,ridge+.093),.152,tile.tint(1.08),detail?14:6,-1,true);
    if(detail)for(int side:{-1,1}){
        V tip=center+v(side*(width*.5+.014),0,ridge+.093);
        mesh.rod(tip-X*side*.098f,tip+X*side*.121f,.173f,tile,13,-1,true);
        mesh.rod(tip+X*side*.117f,tip+X*side*.149f,.112f,raw,12,-1,true);
    }
}
}
void Models::roof(V center,float width,float depth,float ridge,int hue,bool detail){
    pitchedRoof(*this,center,width,depth,ridge,hue,detail,false);
}
void Scene::workshopRoof(){
    int n=mark();
    part([&]{
        roof(v(0,-2.62,3.48),6.56,6.59,1.022,0x645a50,true);
        for(int x:{-1,1}){
            for(int j=0;j<4;j++){
                // The rolled-up east shutter needs a pocket above its lintel.
                float base=(x==1&&j==1)?2.68f:.825f;
                block(v(x*2.755,-.84-j*1.23,(base+3.435f)*.5f),v(.16,.12,3.435f-base),timber);
            }
            V start=v(x*2.383,.302,2.097);
            rod(start,start+Z*.64,.052,raw,10);
            lantern(start,.759,true);
        }
        block(v(0,-2.62,3.327),v(5.71,5.89,.286),lintel);
        block(v(0,.253,2.986),v(3.668,.061,.665),jade,.018);
        for(float j:{-1.f,1.f})block(v(j*1.846,.289,2.988),v(.088,.071,.677),raw,.013);
        block(v(-1.744,-5.61,1.64),v(1.467,.09,1.44),jade);
        block(v(-1.744,-5.671,1.64),v(1.32,.05,1.29),window());
        for(int j=-2;j<=2;j++)block(v(-1.744+.24*j,-5.72,1.64),v(.051,.051,1.32),jade);
        for(int j=-1;j<=1;j++)block(v(-1.744,-5.717,1.64+.339*j),v(1.32,.065,.038),jade);
        Mat vermilion(0xa33a23,Peeling,1.52),gilt=brass(0xebbb6a),lamp(0xffc05d,Lamp);
        for(int side:{-1,1}){
            block(v(.721*side,-5.633,.46),v(.113,.113,.92),jade,.009);
            block(v(.716*side,-5.679,.087),v(.167,.066,.173),lintel,.007);
            block(v(.72*side,-5.698,.824),v(.139,.059,.042),gilt,.005);
            for(int j=0;j<4;j++)ball(v(.72*side,-5.694,.253+.158*j),.018,lamp,10,5);
            V hook=v(side*1.094,-5.804,1.301);
            rod(hook+Y*.215,hook,.017,raw,9);
            lantern(hook-Z*.22,.441,true);
        }
        block(v(0,-5.663,.914),v(1.88,.155,.149),jade,.018);
        block(v(0,-5.696,1.233),v(1.706,.106,.527),gilt,.018);
        block(v(0,-5.734,1.233),v(1.665,.081,.481),vermilion,.014);
        letteringPanel(v(0,-5.779,1.254),X*1.445,Z*.315,BackToShop,0x9f3520);
        for(int n=-5;n<=5;n++)ball(v(.149*n,-5.781,1.044),.015,lamp,8,5);
        for(int j=-6;j<=6;j++)at(trans(v(j*.16,-5.746,1.561))*rx(.21f),[&]{
            Mat cloth=j%2?vermilion:paint(0xf6d8a2,.67);
            block(O,v(.161,.458,.036),cloth,.004);
            rod(v(-.08,-.205,-.035),v(.08,-.205,-.035),.058,cloth,9,-1,true);
        });
        // Small painted arrows lead to the real opening between the two uprights.
        for(float x:{-.41f,0.f,.41f})for(int s:{-1,1})rod(v(x+.047*s,-5.754,.934),v(x,-5.754,.89),.013,gilt,8);
        block(v(1.776,-5.68,1.59),v(.771,.091,1.402),jade,.013);
        for(int j=-4;j<=4;j++)block(v(1.776,-5.738,1.59+j*.136),v(.691,.039,.112),j%2?jade:paint(0x3b7865),.006);
        for(int side:{-1,1})block(v(1.776+.218*side,-5.776,1.59),v(.077,.033,1.217),raw,.007);
    });
    link(K::Workshop,O,O,n,-1,shopID);
}
void Models::buildWorkshopRig(){
    Rig& b=rig[int(Body::Workshop)];
    b.length=6.55;b.height=.82f;
    // Cut the pressed teeth to the actual two mouth planes in Game::mouth.
    // At the lowest shutter position even the centre flats clear by 15 mm.
    auto teeth=[&](bool top){
        const int count=top?7:8;
        const float step=(top?3.71f:3.773f)/count;
        const Mat socket=steel(0x82502c,.51f),cap(0xffe5ac,Glaze,.63f,.41f,.07f);
        for(int i=0;i<count;i++){
            float offset=i-.5f*(count-1);
            float edge=(fabsf(offset)-(top?0.f:.5f))/3.f;
            float height=(top?.388f:.334f)-.031f*edge;
            V p=v(step*offset,top?.057f:2.942f,top?-.024f:1.229f);
            at(trans(p)*rx(top?pi:0),[&]{
                block(Z*.038f,v(step*.844f,.264f,.124f),socket,.024f);
                block(Z*((height+.048f)*.5f),v(step*(.758f-.077f*edge),.226f,height-.048f),cap,.048f);
            });
        }
    };
    b.base=model([&]{
        // The old house is carried by two transverse bogies supporting a chipped stone plinth.
        shell(v(0,0,.615),v(4.72,5.88,.68),.266,.084,iron);
        block(v(0,0,.864),v(5.747,6.199,.241),timber,.036);
        for(float side:{-1.f,1.f}){
            for(int j=0;j<4;j++){
                float y=(j-1.5f)*1.415f;
                at(trans(v(2.742*side,y,.658))*ry(side*pi*.5),[&]{
                    cyl(O,.704,.217,iron,32);
                    ring(Z*.119,Z,.661,.053,raw,34,8);
                });
            }
            for(int j=0;j<8;j++)block(v(side*2.847,-2.68+j*.769,1.042),v(.311,.759,.331),stone(0xa09179),.016);
            for(int j=0;j<7;j++)block(v((j-3)*.778,side*3.04,1.042),v(.767,.331,.331),stone(0xbaa080),.016);
        }
        block(v(0,0,1.172),v(5.35,6.117,.115),Mat(0xac7546,Boards,1.65));
        for(float side:{-1.f,1.f}){
            block(v(2.67*side,-.152,2.719),v(.176,5.685,3.251),plaster);
            block(v(2.678*side,-.144,1.493),v(.19,5.71,.501),brick);
            block(v(2.603*side,2.725,2.602),v(.273,.267,2.89),timber,.021);
            block(v(2.616*side,-2.838,2.68),v(.254,.23,3.231),timber,.02);
            block(v(2.716*side,-.169,4.086),v(.237,5.996,.22),lintel);
            at(trans(v(side*2.779,-1.33,2.847))*rz(pi*.5f*side),[&]{
                block(O,v(1.513,.121,1.639),lintel,.016);
                block(-Y*.073,v(1.37,.065,1.519),window(),.013);
                for(int j=-2;j<=2;j++)block(v(j*.327,-.13,0),v(.045,.054,1.54),jade,.006);
                for(int j=-2;j<=2;j++)block(v(0,-.13,j*.366),v(1.434,.044,.046),jade,.005);
                block(v(0,-.094,-.867),v(1.69,.314,.109),stone(0xb39c7d),.008);
            });
            block(v(side*2.791,1.016,2.887),v(.061,1.475,1.619),Mat(0x9c3824,Peeling,1.42),.012);
            streak(v(side*2.823,1.016,2.919),Y*1.154f*side,Z*1.974f,Mat(0xf4c06b,BoltPaint));
            for(float j:{-.8f,.82f})rod(v(side*2.826,1+j*.731,2.125),v(side*2.826,1+j*.731,3.648),.018,raw);
            for(int i=0;i<9;i++){
                V q=v(side*2.86,-2.51+i*.594,1.598);
                rod(q-Z*.34,q,.015,wood(0x5f5231),6);
                blade(q,unit(v(.41*side,sinf(1.9*i),.475))*.336f,.084,.53,Mat(0x63832e,Leaf));
                blade(q,unit(v(.36*side,cosf(i),-.76))*.31f,.085,.23,Mat(0x506f33,Leaf));
            }
        }
        block(v(0,-2.901,2.693),v(5.314,.199,3.071),plaster);
        block(v(0,-2.97,1.537),v(5.424,.116,.557),brick);
        block(v(0,-3.02,2.751),v(2.014,.122,1.516),Mat(0xa33925,Peeling,1.86),.004);
        streak(v(.014,-3.086,2.776),X*1.73f,Z*1.82f,Mat(0xf5c879,BoltPaint));
        for(int s:{-1,1}){
            V center=v(1.811*s,-3.019,2.728);
            block(center,v(1.338,.161,1.681),jade);
            block(center-Y*.104,v(1.203,.047,1.534),window());
            for(int i=-1;i<=1;i++)block(center+v(i*.309,-.132,0),v(.065,.059,1.569),jade);
            for(int i=-1;i<=1;i++)block(center+v(0,-.132,i*.389),v(1.21,.059,.047),jade);
            // A real bracket holds the cord clear of the rear sash.
            V hook=shopLamp::hook(s);
            block(hook+v(0,.295f,.144f),v(.121f,.721f,.121f),lintel,.017f);
            beam(hook+v(0,.613f,-.183f),hook+v(0,.191f,.129f),.073f,.067f,timber);
            rod(hook-Z*.026f,hook+Z*.147f,.044f,raw,8,-1,true);
            at(trans(v(2.387*s,-3.168,.997))*rx(pi/2),[&]{
                cyl(O,.142,.079,iron,18);ball(Z*.074,v(.11,.11,.045),Mat(0xe32811,Lamp));
            });
        }
        for(int j=0;j<6;j++){
            block(v(-1.144+j*.414,-2.368,1.629),v(.401,.73,.814),jade.tint(1+.048*j),.014);
            block(v(-1.144+j*.414,-1.987,1.848),v(.18,.044,.042),brass(),.007);
        }
        block(v(-.11,-2.231,2.062),v(3.773,1.068,.144),timber,.009);
        ring(v(-1.372,-2.63,2.87),Y,.584,.074,tire(),36,6);
        for(int k=0;k<16;k++)rod(v(-1.372,-2.63,2.87),v(-1.372+.54*cosf(k*.3927),-2.63,2.87+.54*sinf(k*.3927)),.006,steel(),5);
        block(v(0,2.768,3.96),v(5.81,.317,.718),lintel,.036);
        // Carry the shopfront's timber surround and metal end straps on both
        // faces. Put the lettering at the tile noses so the chase view can
        // still read it. The two brackets sit above the rolling shutter.
        const V eaves=v(0,-.04,4.291);
        constexpr float roofDepth=6.665f;
        for(float side:{-1.f,1.f}){
            V out=Y*side,panel=eaves+out*(roofDepth*.5f+.0625f)-Z*.347f;
            block(panel,v(3.824,.112,.608),wood(0xcc9561,.58f),.012);
            block(panel+out*.064f,v(3.725,.036,.552),paint(0x397065,.75f),.009);
            letteringPanel(panel+out*.087f,-X*(side*3.344f),Z*.519f,ShopLogo,0x235044);
            for(int k:{-1,1}){
                block(panel+v(1.803*k,-.281*side,.018),v(.139,.515,.154),lintel);
                block(panel+v(1.865*k,.059*side,0),v(.089,.071,.611),raw,.009);
            }
        }
        for(int s:{-1,1}){
            block(v(2.367*s,2.68,2.418),v(.493,.212,2.468),jade,.018);
            for(int j=0;j<4;j++)block(v(2.375*s,2.797,2.568+j*.267),v(.399,.034,.223),window(),.014);
            rod(v(2.013*s,2.688,1.352),v(2.013*s,2.688,3.529),.079,iron,11);
        }
        pitchedRoof(*this,eaves,6.327,roofDepth,1.092,0x5c5145,true,true);
        rod(v(-2.186,-1.5,4.435),v(-2.186,-1.5,5.945),.163,iron,16,.14);
        cyl(v(-2.186,-1.5,5.968),.191,.151,raw,18,.026);
        teeth(false);
    });
    // The roll door keeps its slat spacing. Each link follows the curved
    // ceiling guide so the chipped paint never stretches out with the bite.
    for(int k=0;k<2;k++)rollerLinks[k]=model([&]{
        block(O,v(4.136,.107,.134),Mat(k?0x817565:0x786e5c,WornSteel,1.699,.58).edge(.217f),.013);
        rod(v(-2.072,.062,-.048),v(2.072,.062,-.048),.014,raw,8);
        for(int sign:{-1,1}){
            block(v(1.927*sign,.059,.004),v(.103,.033,.113),raw,.011);
            rod(v(1.927*sign,.067,.018),v(1.927*sign,.094,.018),.023,brass(0xb99d6b),7,-1,true);
        }
    });
    b.lid=rollerLinks[0];
    buildKeepsakes();
    b.extra=model([&]{
        block(O,v(4.21,.178,.147),wood(0x6a3d23),.013);
        teeth(true);
    });
    b.pivot=v(0,2.744,3.109);
}
}
