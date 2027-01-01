#include "World.hpp"
#include "VentureFrame.hpp"

namespace alley::venture {
namespace {
using P=Part;
using S=Substance;
const Mat brass(0xd19a4a,BrightMetal,.44f,.28f,.75f);
const Mat tin(0xbdc7bd,BrightMetal,.51f,.27f,.71f);
const Mat coal(0x2b3838,Rubber,.17f,.81f,.0f);
const Mat dark(0x324749,WornSteel,.49f,.52f,.56f);
const Mat cream(0xffecc4,Enamel,.41f,.43f,.1f);
const Mat bone(0xffebbc,Chalk,.48f,.77f);
const Mat tomato(0xbc3f2c,Enamel,.47f,.39f,.19f);
const Mat pine(0x418a73,BoltPaint,.63f,.49f,.13f);
const Mat mint(0x94cdad,Enamel,.72f,.34f,.1f);
const Mat leaf(0x507437,Leaf,.38f,.55f);
const Mat gold(0xfcba40,Enamel,.44f,.32f,.1f);
const Mat oak(0xa5673a,Timber,.39f,.66f);
const Mat frame(0x643c24,Timber,.51f,.7f);
const Mat rung(0xc18a51,Timber,.39f,.61f);
const Mat fibre(0xd6aa78,Weave,.38f,.69f);
const Mat glass(0x62c5d1,Glass,.47f,.18f,.31f);
const Mat window(0x2e6873,Glass,.36f,.23f,.23f);
const Mat candy(0xef7036,Glaze,.21f,.33f);
const Mat lamp(0xffdb73,Lamp,.56f,.3f);
Mat paint(P kind){
    const Type& t=type(kind);
    switch(t.surface){
        case S::Wood:return Mat(t.colour,Timber,.42f,.58f);
        case S::Steel:return Mat(t.colour,WornSteel,.46f,.36f,.4f);
        case S::Glass:return Mat(t.colour,Glass,.38f,.19f,.32f);
        case S::Porcelain:return Mat(t.colour,Glaze,.36f,.26f);
        case S::Rope:case S::Cloth:return Mat(t.colour,Weave,.46f,.65f);
        case S::Fruit:return Mat(t.colour,Skin,.18f,.47f);
        case S::Crumb:return Mat(t.colour,Straw,.23f,.73f);
        case S::Rock:return Mat(t.colour,Grit,.76f,.84f);
        case S::Paper:return Mat(t.colour,Chalk,.31f,.67f);
        case S::Rubber:return Mat(t.colour,Rubber,.33f,.63f);
        case S::Water:return glass;
    }
}
struct Bench {
    Builder& m;
#include "VentureLabels.inc"
    // In a local unit box. Z is the long axis of the lathed piece.
    void lathe(V p,V size,std::initializer_list<V2> profile,Mat mat,int n=14){
        m.at(trans(p)*scale(size),[&]{m.spin(O,profile,mat,n);});
    }
    void screws(V p,float dx,float dz,float r,Mat mat=brass){
        for(int i:{-1,1})for(int j:{-1,1}){
            V k=p+v(i*dx,0,j*dz);
            m.rod(k,k-Y*(.49f*r),r,mat,6,r*.81f,true);
        }
    }
    void fruit(P p,Mat t){
        if(p==P::Pear||p==P::Beet){
            if(p==P::Pear)m.spin(O,{{0,-.48f},{.285f,-.46f},{.469f,-.301f},{.48f,-.076f},{.24f,.217f},{.18f,.332f},{0,.356f}},t,14);
            else m.spin(O,{{.018f,-.49f},{.264f,-.32f},{.49f,-.091f},{.47f,.133f},{.3f,.228f},{0,.27f}},t,13);
        }else if(p==P::Peach){
            for(int j:{-1,1})m.ball(v(.145f*j,.0f,-.03f),v(.358f,.469f,.44f),j>0?t:t.tint(1.08f),13,8);
        }else{
            m.ball(v(0,0,-.022f),v(.49f,.49f,.471f),t,16,9);
            if(p==P::Melon){
                for(int i=0;i<7;i++)m.at(rz(i*tau/7),[&]{
                    V a=O;
                    for(int j=0;j<10;j++){
                        float x=.28f+.275f*j;
                        V b=v(.49f*sinf(x),.029f*sinf(9*x+i),-.022f+.469f*cosf(x));
                        if(j)m.rod(a,b,.019f,Mat(0x91ae46,Skin),5);
                        a=b;
                    }
                });
            }
        }
        float h=p==P::Beet?.224f:p==P::Pear?.329f:.39f;
        m.rod(v(0,0,h),v(.076f,-.012f,.497f),.034f,frame,7,.021f,true);
        int n=p==P::Beet?5:2;
        for(int i=0;i<n;i++)m.at(trans(v(.022f,0,h))*rz(.53f+i*2.35f)*ry(p==P::Beet?-.75f:-.17f),[&]{
            Mat green=i&1?leaf:leaf.tint(1.16f);
            m.tri(O,v(.162f,-.114f,.012f),v(.339f,0,.03f),green);
            m.tri(O,v(.339f,0,.03f),v(.144f,.111f,-.038f),green);
        });
    }
    void edible(P part,Mat body){
        switch(part){
        case P::Cookie:{
            m.cyl(O,.474f,.914f,body,18,.076f);
            for(int j=0;j<12;j++)m.at(rz(j*tau/12),[&]{
                m.cyl(X*.397f,.103f,.84f,body.tint(.89f),7);
                m.cyl(X*.31f+Z*.453f,.033f,.024f,frame,6);
            });
            for(int j=0;j<6;j++)m.at(rz(j*tau/6),[&]{
                m.ball(v(.103f,0,.463f),v(.092f,.032f,.034f),cream,6,3);
            });
            break;
        }
        case P::Cake:
            m.shell(Z*-.049f,v(.98f,.96f,.899f),.123f,.04f,body,3);
            m.shell(-Z*.134f,v(.989f,.969f,.121f),.117f,.028f,bone,3);
            m.shell(Z*.399f,v(.991f,.982f,.097f),.14f,.029f,cream,3);
            for(int i=0;i<8;i++)
                m.ball(v(.312f*cosf(i*tau/8),.346f*sinf(i*tau/8),.447f),v(.071f,.054f,.034f),body.tint(.76f),6,3);
            m.ball(Z*.441f,v(.114f,.117f,.099f),tomato,10,5);
            break;
        case P::Peach:case P::Orange:case P::Pear:case P::Melon:case P::Beet:fruit(part,body);break;
        case P::Jam:case P::Bottle:case P::Milk:case P::Can:{
            bool jar=part==P::Jam,can=part==P::Can;
            float neck=can?.48f:jar?.416f:.23f;
            if(can)m.cyl(O,.478f,.964f,body,14,.017f);
            else m.spin(O,{{0,-.5f},{.378f,-.5f},{.466f,-.471f},{.486f,-.422f},{.48f,jar?.29f:.104f},
                 {neck,jar?.353f:.27f},{neck,.356f},{neck*1.07f,.39f},{neck*.98f,.437f},{0,.44f}},body,15);
            m.cyl(v(0,0,.453f),neck+.017f,.091f,can?tin:part==P::Bottle?tomato:brass,14,.012f);
            if(can)m.ring(-Z*.465f,Z,.467f,.033f,tin,14,4);
            m.cyl(-Z*.152f,.489f,can?.55f:.37f,can||jar?cream:part==P::Milk?pine:gold,15);
            decal(part);
            if(!can)m.ring(v(0,0,-.343f),Z,.478f,.016f,brass,16,4);
            break;
        }
        case P::Mug:case P::Pan:case P::Pot:case P::Kettle:{
            if(part==P::Pan){
                m.at(trans(v(0,.212f,-.07f))*scale(v(1,.58f,.8f)),[&]{
                    m.spin(O,{{0,-.48f},{.37f,-.48f},{.497f,.22f},{.46f,.25f},{.33f,-.28f},{0,-.28f}},body,16);
                });
                m.beam(v(0,-.048f,.05f),v(0,-.441f,.25f),.098f,.12f,dark,.028f);
                m.block(v(0,-.337f,.29f),v(.142f,.322f,.29f),frame,.046f);
                m.ring(v(0,-.462f,.37f),Z,.043f,.011f,brass,8,4);
                break;
            }
            if(part==P::Kettle){
                m.ball(v(-.058f,.0f,-.191f),v(.38f,.474f,.301f),body,16,8);
                m.cyl(v(-.058f,0,.07f),.248f,.076f,brass,14,.022f);
                m.ball(v(-.058f,0,.156f),.067f,oak,8,5);
                m.rod(v(.223f,0,-.193f),v(.464f,0,.122f),.109f,body,10,.055f);
                m.ring(v(.464f,0,.122f),unit(v(.241f,0,.315f)),.054f,.009f,brass,10,5);
                m.line({v(-.346f,0,-.072f),v(-.322f,0,.296f),v(-.201f,0,.431f),v(.114f,0,.431f),v(.207f,0,.252f),v(.218f,0,-.043f)},.034f,frame);
                m.rod(v(-.207f,0,.432f),v(.124f,0,.432f),.051f,oak,10,.051f,true);
                break;
            }
            bool pot=part==P::Pot;
            float x=pot?0.f:-.096f,top=pot?.146f:.454f;
            m.at(trans(X*x)*scale(v(.787f,1,1)),[&]{
                m.spin(O,{{0,-.49f},{.414f,-.49f},{.471f,-.41f},{.489f,top},{.449f,top},{.412f,-.34f},{0,-.34f}},body,16);
                m.ring(Z*top,Z,.464f,.029f,dark,16,5);
                m.ring(-Z*.31f,Z,.47f,.013f,brass,16,4);
                if(pot){
                    m.spin(O,{{.476f,.16f},{.431f,.274f},{.238f,.31f},{0,.31f}},tomato,14);
                    m.cyl(Z*.398f,.108f,.183f,coal,10,.026f);
                }else m.cyl(-Z*.162f,.417f,.009f,Mat(0x814123,Glaze,.28f,.12f),15);
            });
            if(pot)for(int k:{-1,1})m.block(v(k*.417f,0,.04f),v(.166f,.23f,.122f),dark,.034f);
            else m.ring(v(.314f,0,-.022f),Y,.166f,.043f,body,14,6);
            break;
        }
        case P::Corn:
            m.ball(O,v(.38f,.41f,.48f),body,12,7);
            for(int k=-3;k<=3;k++)m.ring(Z*(k*.096f),Z,.387f-.015f*k*k,.02f,cream.tint(.81f),12,4);
            for(int i=0;i<5;i++)m.at(rz(i*1.19f),[&]{
                m.tri(-Z*.48f,v(.482f,.19f,-.176f),v(.42f,-.08f,.13f),leaf);
                m.tri(-Z*.48f,v(.42f,-.08f,.13f),v(.41f,-.216f,-.14f),leaf.tint(1.32f));
            });
            break;
        default:{
            bool box=part==P::Box;
            m.block(O,v(1,1,1),body,.034f);
            m.block(v(0,-.494f,.03f),v(.811f,.024f,.69f),cream,.008f);
            m.rod(v(-.01f,-.497f,.057f),v(-.01f,-.514f,.057f),.227f,box?tomato:pine,12,.203f,true);
            m.block(v(.0f,-.519f,-.22f),v(.651f,.012f,.138f),box?tomato:pine);
            m.letteringPanel(v(0,-.527f,-.221f),X*.556f,Z*.116f,
                             box?SweetShop:part==P::Juice?SweetOrange:FarmSign,0xffe4a9);
            if(box){
                for(float s:{-1.f,1.f}){
                    V a=v(.081f*s,-.526f,.06f);
                    m.tri(a,v(.192f*s,-.526f,.141f),v(.192f*s,-.526f,-.019f),cream);
                }
                m.ball(v(0,-.526f,.06f),v(.083f,.028f,.129f),gold,9,6);
            }else if(part==P::Juice){
                m.ball(v(-.041f,-.53f,.017f),v(.134f,.018f,.094f),gold,10,6);
                m.ball(v(.024f,-.53f,.133f),v(.097f,.018f,.023f),leaf.tint(1.55f),7,4);
                m.ball(v(-.093f,-.549f,.053f),v(.031f,.011f,.014f),cream,6,3);
            }else{
                m.rod(v(-.026f,-.53f,-.104f),v(.027f,-.53f,.178f),.011f,cream,5);
                for(int i=0;i<4;i++)for(int k:{1,-1})
                    m.at(trans(v(k*.059f+.013f*i,-.529f,-.024f+.053f*i))*ry(k*1.06f),[&]{
                        m.ball(O,v(.023f,.013f,.061f),gold,7,4);
                    });
            }
            m.block(v(0,-.011f,.501f),v(.951f,.089f,.017f),body.tint(.72f));
            if(part==P::Juice)m.rod(v(.246f,.126f,.49f),v(.246f,.126f,.534f),.122f,bone,9,.109f,true);
        }}
    }
    void wheel(V p,V axis,float r,float w,bool bright){
        m.rod(p-axis*w,p+axis*w,r,coal,12,r,true);
        m.rod(p+axis*w,p+axis*(w+.017f),r*.65f,bright?tomato:tin,11,r*.67f,true);
        m.rod(p+axis*(w+.017f),p+axis*(w+.042f),r*.29f,brass,8,r*.275f,true);
    }
    void wagon(P k,Mat body){
        bool tractor=k==P::Tractor;
        bool car=k==P::Car;
        bool tender=k==P::Wagon;
        bool train=k==P::Engine;
        float deck=tractor?-.129f:car?-.014f:-.11f;
        m.block(v(0,0,deck),v(.862f,.94f,car?.401f:.172f),body,.052f);
        for(int j:{1,-1}){
            m.block(v(.33f*j,0,deck-.116f),v(.068f,.876f,.078f),dark);
            for(float y:{-.298f,.286f}){
                float r=car?.227f:(tractor&&y<0)?.287f:train?.176f:.191f;
                float z=-.498f+r;
                m.at(trans(v(.391f*j,y,z))*scale(v(1,car?.48f:.621f,1)),[&]{wheel(O,X*float(j),r,.079f,!car);});
            }
        }
        if(tender){
            for(int j:{1,-1}){
                m.block(v(0,j*.423f,.201f),v(.881f,.082f,.568f),oak,.02f);
                for(int n=0;n<3;n++)m.block(v(j*.417f,0,.002f+n*.205f),v(.072f,.87f,.164f),n==1?pine:body,.013f);
                for(int c:{1,-1})m.block(v(j*.451f,c*.353f,.211f),v(.035f,.077f,.586f),brass);
            }
            m.block(v(0,0,.447f),v(.799f,.783f,.068f),frame);
        }else if(train){
            m.rod(v(0,-.177f,.122f),v(0,.378f,.122f),.263f,body,14,.257f,true);
            m.rod(v(0,.351f,.122f),v(0,.411f,.122f),.209f,dark,14,.21f,true);
            m.ring(v(0,.41f,.122f),Y,.17f,.026f,brass,12,4);
            m.cyl(v(0,.19f,.356f),.096f,.154f,dark,10);
            m.cyl(v(0,.19f,.441f),.136f,.087f,brass,10,.016f);
            m.block(v(0,-.313f,.184f),v(.692f,.304f,.514f),pine,.018f);
            for(int j:{-1,1}){
                m.block(v(.351f*j,-.32f,.271f),v(.014f,.186f,.212f),window);
                m.block(v(.15f*j,-.468f,.274f),v(.225f,.014f,.197f),window);
                m.rod(v(.39f*j,-.415f,-.063f),v(.39f*j,.417f,-.063f),.032f,brass);
            }
            m.block(v(0,-.317f,.456f),v(.844f,.363f,.066f),tomato,.024f);
            m.block(v(0,.448f,-.141f),v(.907f,.083f,.117f),tomato,.019f);
        }else if(car){
            m.block(v(0,-.397f,.188f),v(.616f,.119f,.011f),coal);
            m.shell(v(0,-.042f,.167f),v(.779f,.583f,.319f),.175f,.05f,window,3);
            m.shell(v(0,-.062f,.381f),v(.701f,.549f,.119f),.174f,.045f,cream,3);
            m.block(v(0,0,.442f),v(.117f,.536f,.016f),tomato);
            for(float j:{-1.f,1.f}){
                m.block(v(0,.469f*j,-.089f),v(.946f,.057f,.093f),tin,.021f);
                for(float x:{-.277f,.277f})m.rod(v(x,.448f*j,.014f),v(x,.487f*j,.014f),.082f,j>0?lamp:tomato,9,.069f,true);
                m.block(v(.389f*j,0,.243f),v(.023f,.038f,.281f),cream);
            }
        }else{
            m.block(v(0,.177f,.06f),v(.626f,.465f,.391f),body,.054f);
            for(int k=0;k<6;++k)m.block(v(-.19f+k*.076f,.411f,.059f),v(.044f,.014f,.199f),dark);
            for(float x:{-.24f,.24f}){
                for(float y:{-.429f,-.088f})m.rod(v(x,y,-.113f),v(x,y,.424f),.025f,dark);
                m.ball(v(x,.422f,.179f),.052f,lamp,7,4);
                m.block(v(x*1.46f,-.279f,.12f),v(.231f,.424f,.071f),body,.031f);
            }
            m.block(v(0,-.242f,.451f),v(.763f,.511f,.086f),cream,.027f);
            m.block(v(0,-.334f,.117f),v(.463f,.124f,.321f),coal,.046f);
            m.rod(v(-.138f,.251f,.171f),v(-.138f,.251f,.473f),.041f,dark,9);
        }
    }
    void mascot(P k,Mat t){
        switch(k){
            case P::Coin:
                m.cyl(O,.489f,.844f,t,16,.061f);
                for(int j:{1,-1}){
                    m.ring(Z*(.421f*j),Z,.389f,.033f,brass.tint(1.37f),16,5);
                    m.block(Z*(.42f*j),v(.273f,.273f,.041f),frame);
                    for(int s:{-1,1})m.block(v(s*.264f,0,.448f*j),v(.067f,.236f,.079f),brass);
                }
                break;
            case P::Star:case P::Starfish:{
                bool star=k==P::Star;
                for(int j=0;j<10;++j){
                    auto corner=[&](int n){
                        float a=n*tau/10;
                        return v(sinf(a),0,cosf(a))*(n%2?.267f:.489f);
                    };
                    V q=corner(j),r=corner(j+1);
                    m.tri(q-.152f*Y,-Y*.497f,r-.152f*Y,j%2?t:star?lamp:t.tint(1.13f));
                    m.tri(q+.152f*Y,r+.152f*Y,Y*.497f,t);
                    m.quad(q-.152f*Y,r-.152f*Y,r+.152f*Y,q+.152f*Y,star?brass:t.tint(.83f));
                    if(!(j%2))m.ball(q*.72f-Y*.256f,.031f,cream,6,3);
                }
                if(star)m.ring(-Y*.074f,Y,.396f,.025f,brass,18,5);
                break;
            }
            case P::Capsule:
                m.spin(O,{{0,-.491f},{.274f,-.424f},{.46f,-.224f},{.484f,.018f},{.0f,.018f}},t,15);
                m.spin(O,{{.481f,.018f},{.447f,.213f},{.272f,.398f},{0,.489f}},glass,15);
                m.ring(O,Z,.47f,.028f,cream,16,5);
                m.cyl(-Z*.39f,.273f,.09f,brass,12);
                break;
            case P::Bell:
                m.spin(O,{{.445f,-.41f},{.476f,-.314f},{.371f,-.184f},{.32f,.182f},{.22f,.303f},{0,.347f}},t,16);
                m.ring(Z*-.36f,Z,.435f,.051f,brass,16,6);
                m.cyl(Z*.402f,.107f,.17f,dark,10,.023f);
                m.cyl(Z*-.461f,.481f,.071f,frame,16,.021f);
                m.ring(Z*.126f,Z,.327f,.021f,cream,14,5);
                break;
            case P::Wheel:
                m.at(scale(v(1.9f,.781f,.781f)),[&]{
                    m.ring(O,X,.482f,.149f,t,16,7);
                    m.rod(-X*.19f,X*.19f,.376f,dark,12,.376f,true);
                    for(int j:{-1,1})m.ring(X*(j*.18f),X,.284f,.044f,tin,12,4);
                });break;
            case P::Car:case P::Engine:case P::Wagon:case P::Tractor:wagon(k,t);break;
            case P::Teddy:
                m.ball(v(0,0,.213f),v(.351f,.427f,.238f),t,12,7);
                m.ball(v(0,0,-.176f),v(.286f,.381f,.277f),t,12,7);
                m.ball(v(0,-.296f,-.185f),v(.19f,.123f,.173f),fibre,10,6);
                m.ball(v(0,-.365f,.153f),v(.148f,.113f,.089f),fibre,8,5);
                m.ball(v(0,-.469f,.171f),v(.055f,.028f,.039f),frame,8,4);
                for(int i:{-1,1}){
                    m.ball(v(.282f*i,0,.396f),v(.132f,.141f,.109f),t,9,5);
                    m.ball(v(.291f*i,-.112f,.403f),v(.071f,.052f,.059f),fibre,8,4);
                    m.ball(v(.136f*i,-.393f,.238f),.036f,coal,8,4);
                    m.ball(v(.219f*i,-.15f,-.379f),v(.164f,.282f,.123f),t,10,5);
                    m.ball(v(.343f*i,-.043f,-.087f),v(.143f,.198f,.164f),t,9,5);
                    m.ball(v(.082f*i,-.299f,-.023f),v(.099f,.134f,.064f),tomato,8,4);
                }
                break;
            case P::Brick:case P::Die:{
                bool die=k==P::Die;
                m.block(O,v(1,1,1),t,.063f);
                if(die)for(int n=1;n<=6;n++){
                    M a=n==1?rx(pi*.5f):n==2?rx(-pi*.5f):n==3?ry(pi*.5f):n==4?ry(-pi*.5f):n==5?rx(pi):matrix_identity_float4x4;
                    m.at(a,[&]{
                        auto pip=[&](float x,float y){m.cyl(v(x,y,.497f),n==1?.149f:.067f,.013f,n==1||n==4?tomato:dark,8);};
                        if(n%2)pip(0,0);
                        if(n>1)for(int j:{-1,1})pip(.219f*j,.219f*j);
                        if(n>3)for(int j:{-1,1})pip(.219f*j,-.219f*j);
                        if(n==6){pip(.219f,0);pip(-.219f,0);}
                    });
                }else{
                    for(float s:{-1.f,1.f}){
                        m.block(v(.376f*s,0,.0f),v(.024f,1.003f,1.002f),cream);
                        m.rod(v(0,.497f*s,0),v(0,.511f*s,0),.169f,gold,9,.151f,true);
                    }
                }
                break;
            }
            case P::Flag:
                m.rod(v(-.424f,0,-.49f),v(-.424f,0,.478f),.038f,oak,7);
                m.tri(v(-.381f,0,.423f),v(-.381f,0,-.16f),v(.482f,.31f,.133f),t);
                m.tri(v(-.37f,-.012f,.339f),v(-.37f,-.012f,.199f),v(.341f,.233f,.167f),gold);
                break;
            case P::Paper:
                for(float s:{1.f,-1.f}){
                    V a=v(0,.493f,.004f),b=v(s*.071f,-.493f,.366f);
                    m.tri(a,b,v(s*.494f,-.439f,.236f),s>0?t:t.tint(.94f));
                    m.tri(a,v(0,-.459f,-.432f),b,t.tint(.79f));
                    m.beam(a,b,.011f,.022f,tomato);
                }
                break;
            case P::RubberBall:
                m.ball(O,.489f,t,16,10);
                for(int j=0;j<3;j++)m.ring(O,j==0?X:j==1?Y:Z,.484f,.019f,coal,20,5);
                for(int i:{-1,1})m.ring(v(.32f*i,0,0),X,.37f,.013f,coal,17,4);
                break;
            case P::Hoop:
                m.ring(Z*.32f,Z,.45f,.048f,t,18,6);
                m.ring(Z*-.43f,Z,.3f,.027f,bone,14,4);
                for(int i=0;i<10;i++){
                    V top=heading(i*tau/10)*.45f+Z*.31f;
                    for(int k:{-1,1})m.rod(top,heading((i+.77f*k)*tau/10)*.3f-Z*.43f,.009f,bone,4);
                }
                m.block(v(0,.428f,.347f),v(.266f,.144f,.272f),tin,.024f);
                break;
            case P::Ruler:
                m.block(O,v(.997f,1,1),rung,.041f);
                for(int n=0;n<30;n++)m.block(v(-.474f+.032f*n,.27f,.502f),v(.006f,n%5?.24f:.417f,.009f),frame);
                break;
            case P::Book:case P::Stack:{
                int n=k==P::Book?1:4;
                for(int j=0;j<n;j++)m.at(trans(Z*((j+.5f)/n-.5f))*rz(.062f*sinf(4.31f*j))*scale(v(1,1,1.f/n)),[&]{
                    Mat a=j%3==0?t:j%3==1?tomato:brass;
                    m.block(O,v(.962f,.958f,.801f),bone);
                    for(int sign:{-1,1})m.block(Z*(sign*.431f),v(1,1,.13f),a);
                    m.block(X*-.471f,v(.054f,1,1),a);
                    if(j==n-1){
                        m.block(v(0,.19f,.51f),v(.644f,.321f,.033f),cream);
                        for(int i=0;i<3;i++)m.block(v(0,.11f+.078f*i,.529f),v(.391f,.024f,.006f),dark);
                    }
                });
                break;
            }
            case P::Case:
                m.shell(v(0,.03f,-.024f),v(.947f,.784f,.911f),.193f,.071f,t,3);
                m.shell(v(0,-.36f,-.147f),v(.613f,.267f,.407f),.082f,.04f,pine,3);
                for(float x:{-.19f,.19f}){
                    m.block(v(x,-.424f,.177f),v(.072f,.108f,.393f),frame,.03f);
                    m.block(v(x,-.481f,.078f),v(.116f,.043f,.108f),brass,.01f);
                }
                m.ring(v(0,0,.384f),Y,.105f,.027f,frame,9,5);break;
            case P::Chalk:
                m.block(-Z*.147f,v(1,1,.684f),t,.034f);
                for(int i=0;i<6;i++)
                    m.cyl(v(-.364f+i*.147f,-.14f,.291f),.066f,.32f+.123f*cosf(i*3.7f),i%2?cream:mint,7);
                break;
            default:break;
        }
    }
#include "VentureUpholstery.inc"
    bool hasLid(P p){
        return p==P::Car||p==P::Sofa||p==P::Drawer||p==P::Fridge||p==P::Treasure||p==P::Locker||p==P::Shell||p==P::Crate;
    }
    void lid(P p,Mat t){
        if(p==P::Sofa){sofa(t,true);return;}
        if(p==P::Car){
            m.block(v(0,-.399f,.212f),v(.689f,.141f,.056f),t,.021f);
            m.block(v(0,-.397f,.243f),v(.121f,.14f,.013f),cream);
            m.block(v(0,-.469f,.191f),v(.154f,.024f,.027f),tin,.007f);
            return;
        }
        if(p==P::Shell){
            seashell(true);return;
        }
        if(p==P::Crate||p==P::Treasure){
            if(p==P::Crate){
                for(int i=-1;i<=1;i++)m.block(v(.322f*i,0,.449f),v(.311f,.991f,.092f),i?rung:t,.019f);
                for(int i:{-1,1})m.block(v(0,.37f*i,.493f),v(.998f,.083f,.034f),t);
            }else{
                for(int j=-3;j<=3;j++){
                    m.at(trans(v(0,j*.129f,.427f-.013f*j*j))*rx(-j*.23f),[&]{
                        m.block(O,v(.992f,.146f,.108f),t,.013f);
                        for(int k:{-1,1})m.block(v(k*.33f,0,.057f),v(.084f,.148f,.033f),brass);
                    });
                }
                m.block(v(0,-.451f,.177f),v(.161f,.117f,.243f),brass,.029f);
            }
            return;
        }
        bool fridge=p==P::Fridge;
        if(fridge){
            m.shell(v(0,-.421f,.293f),v(.989f,.159f,.333f),.067f,.029f,t,3);
            m.shell(v(0,-.421f,-.18f),v(.989f,.158f,.583f),.067f,.029f,t,3);
            m.block(v(0,-.499f,.289f),v(.29f,.013f,.054f),tomato,.004f);
            for(float y:{.181f,.0f}){
                m.block(v(.234f,-.51f,y),v(.289f,.053f,.029f),tin,.01f);
            }
            m.block(v(-.219f,-.504f,-.163f),v(.166f,.016f,.153f),cream);
            m.ball(v(-.224f,-.519f,-.113f),v(.037f,.023f,.021f),tomato,8,4);
        }else if(p==P::Locker){
            for(int n=0;n<4;n++){
                m.block(v(0,-.471f,-.346f+n*.229f),v(.914f,.067f,.209f),n%2?t.tint(1.14f):t,.017f);
                m.block(v(0,-.51f,-.354f+n*.229f),v(.237f,.041f,.044f),brass,.009f);
                m.block(v(0,-.532f,-.354f+n*.229f),v(.166f,.012f,.021f),bone);
            }
        }else{
            m.block(v(0,-.455f,.01f),v(.938f,.083f,.808f),t,.033f);
            m.ring(v(0,-.523f,0),Y,.081f,.017f,brass,11,5);
            m.block(v(0,-.492f,.124f),v(.189f,.077f,.131f),brass,.016f);
            screws(v(0,-.49f,0),.386f,.267f,.023f);
        }
    }
    void furniture(P part,Mat t){
        switch(part){
        case P::Desk:case P::Top:{
            bool desk=part==P::Desk;
            if(desk){
                for(float s:{-1.f,1.f}){
                    for(float k:{-1.f,1.f})m.block(v(.39f*s,.35f*k,-.052f),v(.094f,.119f,.897f),oak,.012f);
                    m.block(v(.39f*s,0,-.249f),v(.092f,.823f,.073f),frame,.011f);
                }
                m.block(v(0,.057f,.272f),v(.793f,.759f,.198f),rung,.012f);
                m.block(v(0,-.327f,.31f),v(.758f,.038f,.158f),t,.012f);
                m.block(v(0,-.364f,.32f),v(.239f,.055f,.047f),brass,.01f);
            }
            float z=desk?.431f:0.f;
            for(int k=-1;k<=1;k++){
                Mat plank=t.tint(.99f+.052f*k).pan(k*.84f,.24f*k).edge(.61f);
                m.block(v(0,.331f*k,z),v(1,.328f,desk?.133f:.961f),plank,desk?.015f:.026f);
            }
            for(int i:{-1,1})for(int j:{-1,1})
                m.cyl(v(i*.41f,j*.37f,desk?.498f:.483f),desk?.012f:.009f,.014f,dark,6);
            break;
        }
        case P::Leg:case P::Pillar:case P::Strut:{
            m.block(O,v(.85f,.852f,.988f),t.rotUV(),.036f);
            bool pin=part==P::Strut;
            for(int k:{-1,1}){
                m.block(Z*(.434f*k),v(.997f,.997f,.096f),pin?dark:frame,.015f);
                m.block(Z*(.344f*k),v(.912f,.912f,.017f),pin?gold:rung);
                m.rod(v(0,-.471f,k*.44f),v(0,-.52f,k*.44f),.044f,brass,7,.038f,true);
            }
            if(!pin)m.block(v(0,-.42f,.114f),v(.136f,.016f,.377f),oak.tint(.78f));
            break;
        }
        case P::Shelf:{
            for(float x:{-.476f,.476f}){
                for(float y:{-.403f,.403f})m.block(v(x,y,0),v(.046f,.136f,.999f),t.rotUV(),.01f);
                for(int k:{-1,1})
                    m.beam(v(x,-.432f,k*.437f),v(x,.432f,k*.037f),.023f,.031f,brass);
            }
            for(int j=0;j<4;j++){
                float h=joinery::shelves[j];
                m.block(Z*h,v(.998f,.978f,.037f),rung,.007f);
                m.block(v(0,-.486f,h-.009f),v(.998f,.034f,.064f),t);
                for(float x:{-.306f,.0f,.314f}){
                    m.block(v(x,-.505f,h-.004f),v(.103f,.011f,.041f),bone);
                    tagOnShelf(v(x,-.505f,h-.004f),int(16.f+(3-j)*9.f+x*24.f));
                }
            }
            m.beam(v(-.443f,.426f,-.414f),v(.447f,.426f,.424f),.018f,.026f,dark);
            break;
        }
        case P::Gate:{
            for(int j=-3;j<=3;j++)m.block(v(.141f*j,0,0),v(.136f,.677f,.976f),t.tint(1+.043f*(j%2)),.016f);
            for(float z:{-.369f,.369f}){
                m.block(v(0,-.308f,z),v(.997f,.294f,.123f),dark,.021f);
                m.block(v(0,-.468f,z),v(.979f,.031f,.064f),gold);
            }
            m.beam(v(-.461f,-.379f,-.307f),v(.46f,-.379f,.304f),.063f,.074f,tin);
            screws(v(0,-.468f,0),.433f,.361f,.034f);break;
        }
        case P::Locker:case P::Drawer:case P::Fridge:{
            bool fridge=part==P::Fridge;
            Mat rim=fridge?mint:t.tint(.8f);
            for(float sign:{-1.f,1.f}){
                m.block(v(.46f*sign,.053f,0),v(.08f,.879f,.956f),t,.015f);
                m.block(v(0,.061f,.465f*sign),v(.978f,.846f,.068f),t,.02f);
            }
            m.block(v(0,.449f,0),v(.957f,.1f,.941f),rim.tint(.66f),.017f);
            if(part!=P::Drawer){
                for(int j=1;j<4;j++)m.block(v(0,.024f,-.461f+.231f*j),v(.891f,.79f,.026f),fridge?cream:oak,.007f);
            }
            for(float x:{-.373f,.373f})for(float y:{-.316f,.331f})m.block(v(x,y,-.48f),v(.129f,.123f,.042f),dark);
            break;
        }
        case P::Crate:case P::Treasure:{
            Mat edge=part==P::Treasure?brass:t;
            bool large=part==P::Treasure;
            float h=large?.724f:.889f;
            int pieces=large?4:3;
            for(float s:{-1.f,1.f}){
                for(int k=0;k<pieces;k++){
                    float z=-.49f+h*(.5f+k)/pieces;
                    m.block(v(.454f*s,0,z),v(.087f,.862f,h/pieces-.014f),k%2?t:t.tint(1.07f),.008f);
                    m.block(v(0,.443f*s,z),v(.918f,.086f,h/pieces-.014f),k%2?t:t.tint(.87f),.01f);
                }
                for(float r:{-1.f,1.f})
                    m.block(v(large?.33f*r:.42f*r,s*.48f,h*.5f-.49f),v(.087f,.048f,h),edge,.01f);
            }
            m.block(-Z*.457f,v(.898f,.899f,.08f),frame);
            screws(v(0,-.492f,-.106f),large?.332f:.417f,.249f,.024f);
            if(!large)m.beam(v(-.422f,-.488f,-.394f),v(.422f,-.488f,.338f),.107f,.048f,rung);
            else m.block(v(0,-.47f,.037f),v(.154f,.094f,.164f),dark,.021f);
            break;
        }
        case P::Plank:case P::Tie:
            m.block(O,v(1,1,.994f),t,.037f);
            for(float x:{-.381f,.381f}){
                m.block(v(x,0,.47f),v(.114f,.94f,.087f),part==P::Tie?dark:t.tint(.82f));
                for(float y:{-.23f,.23f})m.cyl(v(x,y,.507f),.021f,.026f,brass,6);
            }
            break;
        default:break;
        }
    }
    void seashell(bool top){
        float s=top?1.f:-1.f;
        for(int i=-4;i<=4;i++){
            float angle=i*.174f;
            V origin=v(0,.365f,s*.032f);
            V end=origin+v(.78f*sinf(angle),-.79f*cosf(angle),s*.073f);
            Mat t=i%2?Mat(0xc29378,Glaze):Mat(0xe2bc9e,Glaze);
            m.rod(origin,end,.027f,t,8,.094f,true);
            m.rod((origin+end)*.5f,end,.044f,bone,6,.074f);
        }
        m.ball(Z*(.131f*s),v(.431f,.42f,.239f),Mat(0xd8aa87,Glaze,.24f,.32f),13,6);
        m.ball(Z*(.027f*s),v(.423f,.431f,.134f),cream,12,5);
    }
    void mechanical(P part,Mat t){
        switch(part){
            case P::Tap:{
                m.cyl(v(0,.21f,-.439f),.257f,.099f,brass,10,.018f);
                m.rod(v(0,.21f,-.414f),v(0,.21f,.277f),.143f,t,12);
                m.line({v(0,.214f,.11f),v(0,-.233f,.11f),v(0,-.361f,.028f),v(0,-.361f,-.084f)},.118f,t,10);
                m.cyl(v(0,-.361f,-.087f),.142f,.061f,tin,11);
                m.cyl(v(0,.21f,.291f),.131f,.31f,tin,10);
                m.block(v(0,.21f,.431f),v(.881f,.199f,.107f),tomato,.043f);
                break;
            }
            case P::Tube:{
                m.rod(-Y*.499f,Y*.499f,.398f,t,14);
                for(int s:{-1,1}){
                    m.rod(Y*(s*.427f),Y*(s*.49f),.497f,dark,14);
                    m.ring(Y*(s*.479f),Y,.431f,.061f,brass,13,5);
                    m.rod(Y*(s*.432f),Y*(s*.436f),.353f,coal,12,.356f,true);
                }
                for(float x:{-.29f,.29f})m.block(v(x,0,-.378f),v(.226f,.119f,.228f),dark,.015f);
                break;
            }
            case P::Wire:{
                m.rod(-Z*.5f,Z*.5f,.424f,t,9);
                for(int j=-1;j<=1;j++){
                    float u=j*.23f;
                    m.cyl(v(0,0,u),.455f,.061f,j==0?tomato:brass,9);
                }
                for(float x:{-.207f,.207f})m.rod(v(x,-.369f,-.5f),v(x,-.369f,.5f),.076f,rung,6);
                break;
            }
            case P::Coil:{
                m.cyl(O,.289f,.987f,oak,11,.023f);
                for(int j=0;j<8;j++)m.ring(v(0,0,-.338f+.096f*j),Z,.384f,.061f,j%2?t:brass,12,5);
                for(int i:{-1,1})m.cyl(Z*(i*.447f),.483f,.084f,frame,13,.021f);
                break;
            }
            case P::Gear:case P::Valve:{
                bool gear=part==P::Gear;
                m.ring(O,Y,gear?.344f:.427f,.064f,t,18,6);
                for(int j=0;j<(gear?12:6);j++)m.at(ry(j*tau/(gear?12:6)),[&]{
                    if(gear)m.block(v(0,0,.414f),v(.125f,.719f,.151f),t,.011f);
                    if(!gear||j%2)m.block(v(0,0,.214f),v(.079f,.218f,.421f),t,.023f);
                });
                m.rod(-Y*.441f,Y*.49f,.143f,brass,11,.131f,true);
                m.rod(-Y*.491f,Y*-.381f,.081f,coal,7,.079f,true);
                break;
            }
            case P::Belt:{
                m.block(O,v(.941f,.949f,.812f),t,.05f);
                for(float s:{-.496f,.496f}){
                    m.block(v(s,0,-.081f),v(.017f,.991f,.457f),dark);
                    for(int j=0;j<8;j++)m.block(v(s,-.441f+.126f*j,-.06f),v(.02f,.034f,.41f),gold);
                }
                for(float s:{-.447f,.447f})m.rod(v(-.497f,s,0),v(.497f,s,0),.051f,rung,9,.051f,true);
                m.block(v(0,0,.443f),v(.978f,.973f,.088f),coal,.013f);
                break;
            }
            case P::Beam:case P::Rail:
                for(float sign:{-1.f,1.f})m.block(Z*(sign*.409f),v(1,1,.182f),t,.021f);
                m.block(O,part==P::Rail?v(.223f,1,.887f):v(1,.221f,.881f),t.tint(.83f));
                break;
            case P::Drum:case P::Barrel:{
                bool barrel=part==P::Barrel;
                float rim=barrel?.42f:.479f;
                m.spin(O,{{0,-.49f},{rim,-.49f},{.487f,-.176f},{.487f,.183f},{rim,.49f},{0,.49f}},t,14,!barrel);
                for(float f:{-.453f,-.179f,.186f,.446f})m.ring(Z*f,Z,fabsf(f)>.3f?rim:.485f,.024f,barrel?dark:brass,14,5);
                if(!barrel){
                    m.cyl(O,.493f,.22f,cream,14);
                    m.rod(v(0,-.49f,0),v(0,-.505f,0),.092f,tomato,4,.091f,true);
                    m.cyl(v(.271f,.12f,.477f),.078f,.051f,dark,8);
                }
                break;
            }
            case P::Hook:
                m.block(v(0,0,.266f),v(.788f,.974f,.402f),t,.077f);
                for(float x:{-.182f,.158f})m.beam(v(x-.079f,-.471f,.089f),v(x+.082f,-.471f,.444f),.084f,.077f,coal);
                m.rod(v(0,0,.15f),v(0,0,-.187f),.091f,dark,10);
                m.line({v(0,0,-.092f),v(-.247f,0,-.239f),v(-.221f,0,-.384f),v(.014f,0,-.436f),v(.263f,0,-.35f),v(.289f,0,-.204f)},.076f,tin,7);
                break;
            case P::Stone:case P::Bridge:
                if(part==P::Stone){
                    m.block(O,v(.992f,.976f,.979f),t,.072f);
                    for(float x:{-.33f,.33f}){
                        m.block(v(x,0,0),v(.12f,.988f,.99f),dark,.032f);
                        m.block(v(x,-.496f,-.19f),v(.113f,.015f,.213f),gold);
                    }
                }else for(int j=-2;j<=2;j++){
                    m.block(v(.199f*j,0,0),v(.196f,.998f,.967f),t.tint(1+.052f*j),.019f);
                    m.block(v(.199f*j,-.468f,.383f),v(.191f,.073f,.211f),j%2?dark:gold);
                }
                break;
            case P::Signal:case P::Lamp:{
                bool traffic=part==P::Signal;
                m.cyl(Z*-.431f,.476f,.122f,t,11,.021f);
                m.cyl(-Z*.041f,.097f,.831f,t,10);
                m.cyl(-Z*.307f,.189f,.18f,brass,11,.02f);
                if(traffic){
                    m.block(Z*.284f,v(.797f,.779f,.4f),dark,.057f);
                    for(int j=0;j<3;j++){
                        float z=.159f+.122f*j;
                        m.rod(v(0,-.329f,z),v(0,-.464f,z),.124f,j==0?pine:j==1?gold:Mat(0xf25439,Lamp),9,.111f,true);
                    }
                }else{
                    m.cyl(Z*.284f,.337f,.076f,dark,10);
                    m.ball(Z*.374f,v(.356f,.353f,.084f),lamp,10,6);
                    m.cyl(Z*.453f,.466f,.063f,t,12,.012f);
                }
                break;
            }
            case P::Balloon:
                m.spin(O,{{.034f,-.422f},{.297f,-.267f},{.469f,-.076f},{.489f,.146f},{.378f,.36f},{.219f,.462f},{0,.481f}},t,16);
                m.ball(v(-.203f,-.376f,.238f),v(.064f,.055f,.085f),cream,8,4);
                m.cyl(-Z*.451f,.082f,.093f,tomato,7);break;
            case P::Traffic:
                m.block(-Z*.43f,v(.988f,.988f,.132f),coal,.044f);
                m.rod(-Z*.387f,Z*.491f,.433f,t,13,.089f,true);
                for(int i=0;i<2;i++)
                    m.rod(Z*(-.16f+i*.347f),Z*(-.039f+i*.347f),.363f-.137f*i,cream,12,.318f-.137f*i);
                break;
            case P::Bushel:
                m.rod(-Z*.479f,Z*.433f,.362f,fibre,14,.49f,true);
                for(int j=0;j<6;j++)m.ring(Z*(-.372f+j*.161f),Z,.37f+.021f*j,.022f,j==5?oak:rung,14,4);
                m.cyl(Z*.447f,.422f,.031f,frame,14);break;
            case P::Hay:
                m.block(O,v(.997f,.966f,.917f),Mat(0xd3a044,Straw,.67f),.096f);
                for(float s:{-1.f,1.f}){
                    m.block(v(s*.281f,0,0),v(.047f,.99f,.953f),frame,.013f);
                    for(int i=-4;i<=4;i++)m.rod(v(i*.084f,s*.475f,-.287f),v(.033f+i*.084f,s*.494f,.317f),.013f,fibre,4);
                }
                break;
            case P::Tank:
                m.cyl(O,.47f,.97f,t,16,.033f);
                for(int j=0;j<4;j++)m.ring(Z*(-.45f+j*.3f),Z,.465f,.033f,dark,16,5);
                for(int k=0;k<10;k++)m.at(rz(tau*k/10),[&]{
                   m.block(v(0,-.476f,0),v(.026f,.026f,.901f),t.tint(.74f));
                   for(float z:{-.307f,.02f,.361f})m.rod(v(0,-.471f,z),v(0,-.5f,z),.019f,tin,5,.015f,true);
                });
                break;
            case P::Lid:
                m.cyl(O,.477f,.944f,t,17,.042f);
                for(float r:{.214f,.362f,.46f})m.ring(Z*.465f,Z,r,.022f,dark,15,4);
                for(int j=0;j<10;j++)m.at(rz(j*tau/10),[&]{m.block(v(0,.259f,.46f),v(.029f,.361f,.102f),brass);});
                m.cyl(Z*.47f,.117f,.042f,coal,10);break;
            default:break;
        }
    }
    void marine(P part,Mat t){
        switch(part){
            case P::Float:
                m.at(scale(v(1,1,4.42f)),[&]{
                    m.ring(O,Z,.391f,.106f,t,18,7);
                    for(int j=0;j<4;j++)m.at(rz(.693f+j*pi*.5f),[&]{
                        m.ring(O,Z,.391f,.109f,bone,4,7,.327f);
                    });
                });break;
            case P::SeaFan:
                m.cyl(-Z*.44f,.147f,.109f,frame,9);
                for(int j=-3;j<=3;j++){
                    V a=v(j*.116f,.021f*j,.013f-.011f*j*j);
                    V b=v(j*.14f,.32f*sinf(j*4.13f),.466f-.031f*j*j);
                    Mat c=Mat(j%3==0?0xff7461:0xe7523a,Skin,.41f,.56f).tint(1+.043f*j);
                    m.rod(-Z*.42f,a,.051f,c,6,.032f);
                    m.rod(a,b,.033f,c,5,.023f,true);
                    for(int i=1;i<=3;i++){
                        V origin=mix(a,b,.219f*i);
                        V out=origin+v((i%2?.077f:-.105f),.057f*j,.117f);
                        m.rod(origin,out,.017f,c,5,.01f,true);
                        m.ball(out,.023f,Mat(0xffc08e,Glaze,.24f,.47f),6,4);
                        V side=mix(origin,out,.489f);
                        V bud=side+v(((j+i)%2?.042f:-.025f),-.046f,.054f);
                        m.rod(side,bud,.012f,c,5,.009f);
                        m.ball(bud,.018f,Mat(0xffdb9b,Skin,.23f,.39f),5,3);
                    }
                }
                break;
            case P::Shell:seashell(false);break;
            case P::Pearl:case P::FloatGlass:
                m.ball(O,.484f,t,14,9);
                if(part==P::FloatGlass){
                    for(int i=0;i<3;i++)m.ring(O,i==2?Z:i==1?X:Y,.478f,.021f,fibre,15,4);
                    m.cyl(Z*.464f,.093f,.106f,frame,8);
                    for(int j:{-1,1}){
                        m.ring(Z*(.21f*j),Z,.437f,.018f,brass,15,4);
                        m.ring(Z*(.29f*j),Z,.388f,.013f,cream,16,4);
                    }
                    for(int j=0;j<6;j++){
                        V bead=v(.471f*cosf(j*pi/3),.471f*sinf(j*pi/3),0);
                        m.ball(bead,.037f,brass,6,4);
                    }
                    m.ball(v(-.183f,-.343f,.275f),.044f,cream,7,4);
                }else m.ball(v(-.263f,-.297f,.264f),.052f,cream,8,5);
                break;
            case P::Ancient:
                m.cyl(O,.383f,.841f,t,10);
                for(float z:{-.448f,.437f})m.block(Z*z,v(.983f,.987f,.108f),t.tint(.841f),.034f);
                for(int i=0;i<7;i++)m.at(rz(tau*i/7),[&]{m.rod(v(0,.365f,-.39f),v(0,.365f,.39f),.051f,t,5);});
                m.ring(Z*.342f,Z,.38f,.046f,Mat(0x4a8474,Grit),14,5);break;
            case P::Mast:
                m.rod(-Z*.498f,Z*.486f,.459f,t,10,.314f,true);
                for(float z:{-.42f,.198f,.433f}){
                    m.cyl(Z*z,.461f,.039f,brass,10);
                    for(int j:{-1,1})m.cyl(Z*(z+j*.021f),.465f,.006f,fibre,9);
                }
                break;
            case P::Anchor:
                m.ring(v(0,0,.371f),Y,.092f,.033f,t,12,5);
                m.block(v(0,0,-.058f),v(.083f,.672f,.71f),dark,.019f);
                m.block(v(0,0,.159f),v(.769f,.598f,.069f),t,.021f);
                m.cyl(Z*.051f,.092f,.104f,fibre,7);
                for(float s:{-1.f,1.f}){
                    m.rod(-Z*.404f,v(s*.238f,0,-.371f),.046f,dark,7);
                    m.rod(v(s*.238f,0,-.371f),v(s*.411f,0,-.164f),.048f,dark,7);
                    m.tri(v(s*.314f,0,-.171f),v(.462f*s,0,-.063f),v(s*.469f,0,-.217f),t);
                }
                break;
            default:break;
        }
    }
    void build(P key){
        auto t=paint(key);
        if(key==P::Sofa)sofa(t,false);
        else if(key==P::SwiftPin)enamelSwift();
        else if(key<=P::Cereal||key==P::Beet||key==P::Corn)edible(key,t);
        else if(key<=P::Stack||key==P::Starfish||key==P::Tractor){
            if(key==P::Starfish)m.at(rx(-.5f*pi),[&]{mascot(key,t);});
            else mascot(key,t);
        }else if(key<=P::Fridge||key==P::Plank||key==P::Tie||key==P::Strut||key==P::Crate||key==P::Treasure)
            furniture(key,t);
        else if(key>=P::Float&&key!=P::Barrel)marine(key,t);
        else mechanical(key,t);
    }
};
}
void Art::goods(Scene& scene){
    Bench table{scene};
    panel.fill(-1);cheap.fill(-1);bruised.fill(-1);
    for(int i=0;i<kinds;i++){
        auto part=Part(i);const auto& spec=type(part);
        item[i]=scene.model([&]{scene.at(scale(spec.size),[&]{table.build(part);});});
        if(table.hasLid(part))
            panel[i]=scene.model([&]{scene.at(scale(spec.size),[&]{table.lid(part,paint(part));});});
        if(spec.size.x<.65f&&spec.size.y<.73f&&spec.size.z<.64f&&part!=P::Star&&part!=P::Paper)
            cheap[i]=scene.model([&]{
                if(spec.round)scene.ball(O,spec.size*.478f,paint(part),7,4);
                else if(part==P::Can||part==P::Milk||part==P::Jam||part==P::Bottle||part==P::Cookie||part==P::Coin)
                    scene.cyl(O,spec.size.x*.471f,spec.size.z*.952f,paint(part),8);
                else scene.block(O,spec.size,paint(part));
            });
        else cheap[i]=item[i];
    }
}
}
