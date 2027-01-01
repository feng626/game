#include "Grove.hpp"
#include "OrangeCrown.hpp"
namespace alley {
namespace {
struct Mask {float z,y,w;int paint;};
constexpr Mask masks[]={
    {.373,.498,.217,0xe06d1d},{.382,.483,.246,0x68a83a},{.373,.475,.258,0xff9227},
    {.277,.209,.228,0xc65330},{.397,.354,.25,0x288773},{.245,.305,.273,0xd33323},
    {.286,.453,.219,0xce7024},{.639,.245,.194,0xe28c26},{.328,.225,.202,0xb86627},
    {.326,.485,.239,0xc62817},{.356,.362,.243,0x33928a},{.367,.425,.165,0xe3931e}
};
static_assert(int(std::size(masks))==bodyCount-int(Body::Honeybee));
Mask faceAt(Body b){return masks[int(b)-int(Body::Honeybee)];}

// The loose sluice keeps its original cut meshes. Only the rider gets a
// working water gate. These jaws are in metres so the hinge stays circular.
constexpr V gatePin={0,-.254f,.242f},millAxle={0,-.092f,1.278f};
void millJaw(Builder& b,bool upper){
    const Mat jade=paint(0x17675d,.42f),coal=tire(0x203e3a),gold=steel(0xd49a49,.49f),
              rim=lacquer(0xb53927,.5f),mouth=tire(0x42242b),ivory(0xffedca,Glaze,1,.53f);
    for(int j=-2;j<=2;j++){
        float h=.074f-.004f*j*j;
        // Rounded square porcelain caps. The open roots sit inside the lips.
        b.at(trans(v(.121f*j,.339f-.008f*j*j,upper?.319f:.169f))*rz(-.093f*j)*rx(upper?pi:0.f),[&]{
            constexpr V2 corners[]={{1,.66f},{.76f,1},{-.76f,1},{-1,.66f},
                                    {-1,-.66f},{-.76f,-1},{.76f,-1},{1,-.66f}};
            auto top=b.vertex(Z*h,Z,uv(0,0),ivory);
            for(int k=0;k<3;k++)for(int i=0;i<8;i++){
                V p=v(corners[i].x,corners[i].y);
                V q=p*v(.054f,.039f,0)*(k==2?.80f:1.f)+Z*(k==2?h:k==1?h-.012f:0.f);
                auto a=b.vertex(q,p+Z*(k==2?3.f:.07f),uv(p.x,q.z),ivory,k?1.f:.76f);
                auto next=i==7?a-7:a+1;
                if(k)b.quadI(a-8,next-8,next,a);
                if(k==2)b.triI(top,a,next);
            }
        });
    }
    // Continuous lacquered skin. Keep the dark inner jaw, lid and
    // sealing strips on the same shell, without stacked interior faces.
    struct Lip {float x,front,back,z;Mat surface;};
    auto casework=[&](std::initializer_list<Lip> wall,Mat top){
        auto radial=[](int i){
            float a=((i/3)*2+i%3)*pi*.25f;
            return v(cosf(a),sinf(a));
        };
        auto corner=[&](const Lip& q,int i){
            int k=i/3;
            constexpr float radius=.068f;
            float x=(k==0||k==3)?q.x-radius:radius-q.x;
            float y=k<2?q.front-radius:radius-q.back;
            return v(x,y,q.z)+radial(i)*radius;
        };
        auto cap=[&](const Lip& q,V n,Mat mat){
            for(int i=0;i<12;i++){
                V p=corner(q,i);
                auto a=b.vertex(p,n,b.flat(p,n),mat);
                if(i>1){if(n.z<0)b.triI(a-i,a,a-1);else b.triI(a-i,a-1,a);}
            }
        };
        cap(*wall.begin(),-Z,wall.begin()->surface);
        for(auto next=wall.begin()+1;next!=wall.end();++next){
            auto& q=*(next-1);
            V previous=corner(q,0);
            float u=0;
            for(int i=0;i<=12;i++){
                int j=i%12;
                V p=corner(q,j),d=corner(*next,j),out=radial(j);
                V n=unit(out*(d.z-p.z)-Z*dotp(out,d-p));
                u+=len(p-previous);previous=p;
                auto a=b.vertex(p,n,uv(u,-p.z),next->surface);
                b.vertex(d,n,uv(u,-d.z),next->surface);
                if(i)b.quadI(a-2,a,a+1,a-1);
            }
        }
        cap(*(wall.end()-1),Z,top);
    };
    if(!upper){
        casework({{.442f,.296f,.296f,.004f,jade},{.4675f,.3155f,.3155f,.025f,jade},
                  {.4675f,.3155f,.3155f,.141f,jade},{.449f,.309f,.296f,.160f,jade},
                  {.426f,.317f,.248f,.173f,mouth},{.406f,.3f,.227f,.1875f,mouth}},mouth);
        b.shell(v(0,.291f,.138f),v(.817f,.205f,.085f),.077f,.016f,rim,2);
        b.ball(v(0,.162f,.183f),v(.187f,.131f,.024f),lacquer(0xc25a44,.53f),12,5);
        b.block(v(0,-.206f,.222f),v(.636f,.084f,.101f),mouth);
        b.rod(gatePin-X*.482f,gatePin+X*.482f,.045f,coal,12);
        for(float s:{-1.f,1.f}){
            b.block(v(s*.36f,gatePin.y,.18f),v(.101f,.117f,.158f),jade,.015f);
            b.rod(gatePin+X*(s*.418f),gatePin+X*(s*.487f),.064f,gold,12,-1,true);
            b.rod(gatePin+X*(s*.485f),gatePin+X*(s*.501f),.033f,coal,6,-1,true);
        }
        return;
    }
    // A red cap and an inset enamel gate. Two cream water crests are
    // inlaid across the width of the recessed back panel.
    casework({{.404f,.329f,.207f,.283f,mouth},{.422f,.343f,.221f,.300f,mouth},
              {.462f,.316f,.284f,.339f,jade},{.462f,.316f,.284f,.484f,jade},
              {.445f,.30f,.265f,.500f,jade},{.496f,.326f,.326f,.524f,rim},
              {.496f,.326f,.326f,.567f,rim},{.472f,.303f,.303f,.5895f,rim}},rim);
    b.block(v(0,-.281f,.409f),v(.754f,.048f,.17f),paint(0x204748,.71f),.016f);
    for(int i=0;i<16;i++){
        auto wave=[](int k){return v((k-8)*.042f,-.306f,.406f+.033f*cosf(k*pi*.25f));};
        V a=wave(i),d=wave(i+1),h=Z*.025f;
        b.quad(a-h,d-h,d,a,Mat(0x83c6b4,Glaze,1,.65f),-Y);
        b.quad(a,d,d+h*.55f,a+h*.55f,ivory,-Y);
    }
    b.shell(v(0,.298f,.342f),v(.819f,.215f,.085f),.088f,.018f,rim,2);
    for(float s:{-1.f,1.f}){
        b.rod(gatePin+X*(.265f*s),v(.265f*s,-.236f,.362f),.046f,gold,8);
        b.rod(v(.347f*s,.062f,.556f),v(0,.062f,millAxle.z),.055f,wood(0xad602d,.24f),9,.031f);
        b.rod(v(.347f*s,.062f,.567f),v(.31f*s,.062f,.641f),.066f,gold,9,.059f,true);
        V eye=v(.189f*s,.273f,.655f);
        b.ball(eye,v(.104f,.083f,.12f),ivory,14,8);
        b.ball(eye+Y*.058f,v(.067f,.042f,.082f),tire(0x282323),12,7);
        b.ball(eye+v(.02f,.093f,.033f),.018f,ivory,7,4);
    }
    b.rod(v(0,.164f,.552f),v(0,.143f,millAxle.z),.068f,wood(0x73432b,.41f),10,.042f);
    b.rod(v(0,.18f,millAxle.z),millAxle-Y*.073f,.047f,gold,12,-1,true);
    b.rod(millAxle-Y*.044f,millAxle-Y*.082f,.089f,jade,12,.077f,true);
    b.rod(millAxle-Y*.078f,millAxle-Y*.103f,.054f,gold,8,.042f,true);
}
}
void Models::buildProduce(Body b){
    Mat yellow=Mat(0xffc02a,Glaze,.26,.32),jade=paint(0x1a8174,.43),copper=brass(0xcc763a),
        brassRim=brass(0xf7bc5e),white=Mat(0xfff0c7,Glaze),red=lacquer(0xca3020),coal=tire(0x302728),
        iron=steel(0x52605d,.47),wooden=wood(0xa46132,.35),bamboo=wood(0xd69449,.21),night=lacquer(0x1f4b58),
        berry=Mat(0xe33727,Glaze),orange=Mat(0xff8515,Skin,.21),green=Mat(0x56972b,Leaf),lemon=Mat(0xaac438,Leaf),
        cream=paint(0xffdf9e,.28),shiny=Mat(0xffda73,Glow),plum=Mat(0x4a2432,Rubber);
    // Local shape is authored in a one metre cage. A second set of meshes is used
    // by the jaw and the vehicle mechanisms. None of these come from an image plane.
    auto leaf=[&](V a,V end,float w,Mat tint){
        V mid=mix(a,end,.46f)+Z*w*.431f;
        V u=unit(crossp(end-a,Z))*w;
        quad(a,mid+u,end,mid-u,tint,unit(Z+w*X));
        tri(a,mid,end,tint.tint(.79f));tri(a,end,mid-u,tint.tint(.88f));
    };
    auto fruit=[&](bool detail){
        ball(v(0,0,.433),v(.474,.481,.431),orange,detail?27:9,detail?14:6);
        if(detail)for(int j=0;j<9;j++){
            float t=tau*j/9;
            at(rz(t),[&]{ball(v(0,.25,.43),v(.149,.239,.292),orange.tint(.966+.044*cosf(t)),11,6);});
        }
        rod(Z*.826,Z*.912,.034,wooden,7);
        leaf(Z*.902,v(.335,.087,.985),.112,green);
        leaf(Z*.896,v(-.147,-.234,.899),.096,lemon);
    };
    auto foundation=[&](bool high){
        int n=high?18:8,bands=high?9:5;
        switch(b){
        case Body::Honeybee:{
            ball(v(0,-.157,.421),v(.262,.349,.316),yellow,n,bands);
            for(int j=0;j<3;j++){
                V p=v(0,-.074-.15*j,.422);
                float r=j==2?.214:j==1?.302:.304;
                ball(p,v(.89*r,.062,r*1.045),coal,n,bands);
            }
            rod(v(0,-.508,.431),v(0,-.589,.457),.073,coal,9,.002,true);
            ball(v(0,.241,.496),v(.274,.257,.332),yellow,n,bands);
            for(int s:{-1,1}){
                V start=v(s*.081,.241,.753),q=v(s*.186,.281,.94);
                rod(start,q,.015f,coal,6);ball(q,.047f,coal,9,5);
                if(high){
                    ball(v(s*.187,.421,.509),v(.051,.019,.039),berry,9,5);
                    for(int i=0;i<3;i++){
                        V a=v(s*.098,.1-i*.151,.26),k=a+v(.093*s,.037,-.073),d=k-Z*.112;
                        line({a,k,d},.018,coal,6);ball(d,v(.045,.079,.043),coal,8,4);
                    }
                }
            }
            break;
        }
        case Body::TeaRow:{
            // Keep the same crown and cut volumes. Leaf's optional edge
            // weight controls the cover of overlapping tea tips, including
            // the clippings that move with a broken segment.
            block(Z*.469,v(.991,.976,.915),Mat(0x335e29,Leaf,.194f,.81f).edge(.93f),.094);
            if(!high)break;
            Random g{4537};
            for(int k=0;k<56;k++){
                float x=g.rnd(-.442,.442),y=g.rnd(-.432,.432),z=.894f;
                if(k%3!=0){if(k%2)x=.465*(k%4==1?1:-1);else y=.461*(k%4==2?1:-1);z=g.rnd(.133,.859);}
                V a=v(x,y,z);
                ball(a,v(.105,.125,.108)*g.rnd(.7f,1.31f),Mat(blend(0x215133,0x629634,clamp(z+g.rnd(-.44,.19))),Leaf,.156f,.78f).edge(.72f),6,4);
                if(k%3==0)leaf(a,a+heading(k*4.26)*.158+Z*.104,.05,Mat(0x87ae44,Leaf));
                if(k%7==0)ball(a+Z*.105,v(.039,.039,.043),k%14?white:yellow,6,4);
            }
            break;
        }
        case Body::Mandarin:fruit(high);break;
        case Body::Toadstool:{
            spin(O,{{.197,0},{.227,.123},{.151,.427},{.198,.578}},white,n);
            spin(O,{{.073,.471},{.398,.537},{.466,.597},{.452,.632}},Mat(0xefcc95,Chalk),n);
            spin(O,{{.46,.582},{.485,.611},{.438,.733},{.286,.931},{.135,.991},{0,1}},berry,n);
            if(high){
                for(int k=0;k<25;k++){
                    V dir=heading(k*tau/25);
                    rod(Z*.451f+dir*.17f,Z*.559+dir*.418f,.011,wood(0xc28c53),5);
                }
                for(int j=0;j<14;j++){
                    float t=j*2.39996,z=j/14.f*.303f+.642f;
                    float radius=.456f-(z-.642f)*.72f;
                    at(rz(-t)*trans(v(0,radius,z))*rx(.5f+(z-.642f)),[&]{
                        float r=.042+.022*sin(t*3.64);
                        ball(O,v(r,.019,r*1.13f),white,9,4);
                    });
                }
                ball(Z*.992,v(.087,.082,.013),white,10,4);
            }
            break;
        }
        case Body::Sprinkler:{
            spin(O,{{0,.083},{.328,.083},{.37,.157},{.37,.574},{.346,.64},{.253,.711},{.204,.709},{.197,.658}},jade,n);
            for(float z:{.144f,.569f})ring(Z*z,Z,.369,.023,brassRim,n,5);
            ball(Z*.684,v(.195,.195,.021),night,n,4);
            V a=v(0,-.296,.236),d=v(0,-.538,.705),dir=unit(d-a);
            rod(a,d,.112,jade,n,.043,true);rod(d,d+dir*.081,.074,copper,n,.159,true);
            rod(d+dir*.08,d+dir*.097,.162,brassRim,n,-1,true);
            if(high)for(int j=0;j<12;j++){
                V hole=d+dir*.105+(X*cosf(j*tau/12)+crossp(dir,X)*sinf(j*tau/12))*.084;
                ball(hole,.011,coal,5,3);
            }
            line({v(0,.225,.69),v(0,.26,.82),v(0,.16,.97),v(0,0,.999),v(0,-.153,.94),v(0,-.19,.707)},.037,copper,9);
            if(high)for(int k=0;k<14;k++){
                V q=heading(k*tau/14)*.37+Z*.375;
                ball(q,.027,brassRim,7,4);
            }
            break;
        }
        case Body::Pinwheel:{
            shell(Z*.144,v(.797,.691,.284),.064,.023,jade,3);
            block(Z*.308,v(.854,.752,.061),red,.015);
            rod(v(0,-.06,.27),v(0,-.06,.708),.071,wooden,10,.048);
            for(int s:{-1,1})rod(v(s*.282,-.085,.292),v(0,-.085,.641),.042,bamboo,7);
            rod(v(0,-.178,.69),v(0,.219,.69),.064,copper,9,-1,true);
            if(high)for(int i=-2;i<=2;i++){
                block(v(.143*i,-.359,.143),v(.089,.035,.176),night,.008);
                ball(v(.143*i,-.383,.231),.019,brassRim,7,5);
            }
            break;
        }
        case Body::Honeybox:{
            for(int s:{-1,1})block(v(.277*s,0,.119),v(.086,.786,.229),wooden,.008);
            for(int k=0;k<3;k++){
                V q=Z*(.291+k*.203);
                block(q,v(.852,.843,.196),k==0?jade:k==1?cream:yellow,.017);
                for(int s:{-1,1}){
                    block(q+Y*(.425*s),v(.46,.037,.043),night,.013);
                    block(q+Y*(.449*s)-Z*.039,v(.539,.107,.026),bamboo,.008);
                    if(high)for(int r:{-1,1})ball(q+v(.352*r,.419*s,.061),.014,iron,7,4);
                }
            }
            for(int s:{-1,1})beam(v(0,0,.994),v(s*.48,0,.799),.969,.053,red,.01);
            break;
        }
        case Body::Scarecrow:{
            rod(O,Z*.75,.043,wooden,9);
            block(Z*.077,v(.517,.392,.132),wooden,.021);
            spin(O,{{.256,.223},{.204,.426},{.252,.519},{.097,.613},{.038,.619}},jade,n);
            for(int s:{-1,1}){
                V a=v(.154*s,0,.536),q=v(.397*s,.043,.587);
                rod(a,q,.099,jade,8,.082,true);
                rod(q,q+X*(s*.107),.061,Mat(0xd7a245,Straw),7,.088,true);
                if(high)for(int t=-3;t<=3;t++){
                    V root=v(s*.064,0,.31);
                    rod(root,v((.178+.02*t)*s,.048*t,.16f+.03f*cosf(t)),.015,bamboo,5);
                }
            }
            ball(Z*.709,v(.237,.238,.156),Mat(0xf1bd7f,Straw),n,bands);
            ball(Z*.832,v(.409,.413,.024),Mat(0xe9aa4b,Straw),n,5);
            spin(O,{{.279,.821},{.213,.954},{.157,.988},{0,.991}},bamboo,n);
            cyl(Z*.876,.251,.038,red,n);
            ring(Z*.581,Z,.157,.046,red,n,5);
            if(high)for(int side:{-1,1})for(int s:{-1,1}){
                V q=v(s*.085,.208*side,.748);ball(q,v(.032,.019,.031),coal,10,5);
                for(int i:{-1,1})rod(q+v(.019,.017*side,.013*i),q+v(-.019,.017*side,-.013*i),.005,cream,5);
            }
            break;
        }
        case Body::OrangeTree:{
            grove::citrusCrown(*this,high);
            break;
        }
        case Body::Harvester:{
            block(Z*.259,v(.677,.883,.15),night,.023);
            block(v(0,.212,.431),v(.607,.545,.331),red,.051);
            block(v(0,.491,.427),v(.493,.021,.235),coal,.008);
            for(int i=-3;i<=3;i++)block(v(i*.063,.505,.427),v(.014,.015,.197),iron,.005);
            block(v(0,-.244,.421),v(.638,.461,.28),jade,.028);
            block(v(0,-.251,.694),v(.611,.379,.386),window(0x326975),.027);
            for(int s:{-1,1}){
                for(int k:{-1,1})block(v(s*.321,-.244+.186*k,.721),v(.042,.039,.374),cream,.005);
                block(v(s*.391,-.257,.595),v(.212,.477,.042),red,.008);
                V h=v(s*.214,.479,.545);
                rod(h,h+Y*.049,.062,brassRim,11,-1,true);
                ball(h+Y*.056,v(.048,.017,.046),shiny,11,4);
            }
            block(v(0,-.243,.924),v(.793,.492,.078),red,.021);
            V stack=v(-.224,.097,.543);
            rod(stack,stack+Z*.374,.043,iron,9,-1,true);
            rod(stack+Z*.361,stack+Z*.391,.058,coal,9,-1,true);
            break;
        }
        case Body::BucketWheel:{
            block(Z*.061,v(.714,.814,.111),stone(0xb88361,.36),.018);
            for(int s:{-1,1}){
                V a=Y*(s*.281);
                for(int k:{-1,1})beam(v(k*.264,0,.105)+a,a+Z*.557,.069,.064,wooden,.006);
                block(a+Z*.546,v(.22,.103,.094),jade,.012);
                rod(a+Z*.557,a+Z*.557+Y*(s*.09),.058,brassRim,12,-1,true);
            }
            rod(v(0,-.426,.54),v(0,.426,.54),.042,iron,12,-1,true);
            break;
        }
        case Body::Peafowl:{
            Mat lapis=Mat(0x1498a7,Glaze,.27,.29),indigo=Mat(0x13518c,Glaze,.24,.34);
            ball(Z*.273,v(.219,.356,.216),lapis,n,bands);
            line({v(0,.122,.226),v(0,.245,.367),v(0,.319,.543)},.088,indigo,13);
            ball(v(0,.319,.565),v(.124,.127,.136),lapis,n,bands);
            rod(v(0,.412,.526),v(0,.531,.517),.074,yellow,11,.009,true);
            for(int side:{-1,1}){
                V e=v(side*.067,.407,.593);
                ball(e,v(.048,.023,.047),white,10,5);
                ball(e+v(0,.017,0),.022,coal,10,5);
                ball(v(.17*side,.012,.281),v(.099,.267,.16),indigo,n,bands);
                if(high)for(int j=0;j<5;j++){
                    V d=v(.229*side,.128-j*.069,.276+.019*j);
                    rod(d,d+v(0,-.167,.037),.028,j%2?lapis:night,7,.003,true);
                }
                V foot=v(.094*side,0,.043);
                rod(foot,foot+Z*.119,.025,copper,9);
                ball(foot,v(.061,.136,.04),yellow,11,5);
            }
            for(int j=-1;j<=1;j++){
                V p=v(j*.076,.242,.788-.03*j*j);
                rod(v(0,.296,.659),p,.009,brassRim,6);ball(p,.026,j==0?yellow:indigo,9,5);
            }
            break;
        }
        default:break;
        }
    };
    auto extra=[&](bool high){
        switch(b){
        case Body::Honeybee:{
            V mid=v(.224,-.076,.765);
            at(trans(mid)*ry(-.48f)*rz(.467f),[&]{
                ball(O,v(.305,.129,.045),Mat(0xcaf2fa,Glaze,.2,.24),high?16:8,6);
                if(high)rod(-X*.208+Z*.041,X*.237+Z*.023,.009,white,6);
            });
            break;
        }
        case Body::Mandarin:{
            // The player's rolling skin is separate from the garden fruit.
            // Eight shallow grooves and a broad blush turn with the peel.
            constexpr int around=40,bands=16;
            for(int j=0;j<=bands;j++){
                float t=float(j)/bands,lat=pi*(t-.5f);
                float r=(j==0||j==bands)?0.f:cosf(lat),z=sinf(lat);
                for(int i=0;i<=around;i++){
                    float u=float(i%around)/around,a=u*tau;
                    V radial=v(cosf(a),sinf(a));
                    float valley=.5f+.5f*cosf(8.f*a);
                    float pinch=.008f+.024f*z*z;
                    V p=radial*(r*(1.f-pinch*valley))+Z*(z*(1.f-.012f*smooth(.92f,1,fabsf(z))));
                    V n=unit(radial*r+Z*z-crossp(Z,radial)*(4.f*r*pinch*sinf(8.f*a)));
                    float warmth=.49f+.23f*z+r*(.205f*cosf(a+.37f*z)-.071f*valley);
                    Mat peel(blend(0xcf420d,0xffa321,warmth),Skin,1,.557f);
                    auto k=vertex(p,n,uv(5.f*i/around,2.5f*t),peel,1.f-.08f*r*valley);
                    if(!i||!j)continue;
                    uint32_t below=k-around-1;
                    if(j==1)triI(below-1,k,k-1);
                    else if(j==bands)triI(below-1,below,k);
                    else quadI(below-1,below,k,k-1);
                }
            }
            break;
        }
        case Body::OrangeTree:case Body::TeaRow:{
            leaf(O,v(.134,.025,.084),.036,lemon);leaf(O,v(-.117,.033,.069),.038,green);
            break;
        }
        case Body::Pinwheel:{
            Mat colors[]={red,white,yellow,jade,red,white,yellow,jade};
            for(int j=0;j<8;j++)at(rz(j*tau/8),[&]{
                tri(O,v(0,.482,.023),v(.164,.351,.089),colors[j],Z);
                tri(O,v(-.113,.305,-.011),v(0,.482,.023),colors[j].tint(.79),Z);
                if(high)rod(O,v(0,.464,.018),.009,brassRim,5);
            });
            ball(Z*.051,.079,shiny,high?12:7,5);
            break;
        }
        case Body::Honeybox:{
            ball(O,v(.048,.062,.04),yellow,8,4);
            ring(O,Y,.043,.012,coal,9,4);
            for(int s:{-1,1})ball(v(.036*s,0,.037),v(.034,.022,.013),white,7,4);
            break;
        }
        case Body::Scarecrow:{
            tri(O,v(-.184,-.202,-.084),v(-.012,-.286,-.18),red);
            tri(O,v(-.012,-.286,-.18),v(.11,-.131,-.198),red);
            break;
        }
        case Body::Harvester:{
            rod(-X*.102,X*.102,.99,coal,high?25:11,-1,true);
            for(int s:{-1,1}){
                rod(X*(s*.109),X*(s*.144),.553,red,high?16:10,-1,true);
                rod(X*(s*.149),X*(s*.192),.223,brassRim,11,-1,true);
                if(high)for(int j=0;j<15;j++)at(rx(j*tau/15),[&]{
                    block(v(.052*s,0,.98),v(.12,.126,.086),tire(0x241f1a),.007);
                });
            }
            break;
        }
        case Body::BucketWheel:{
            for(int s:{-1,1}){
                ring(Y*(s*.162),Y,.402,.031,bamboo,high?36:18,6);
                ring(Y*(s*.161),Y,.254,.012,jade,high?26:14,5);
            }
            for(int j=0;j<16;j++)at(ry(j*tau/16),[&]{
                block(v(0,0,.43),v(.114,.418,.036),bamboo,.005);
                block(v(-.052,0,.386),v(.016,.372,.088),wooden,.005);
                for(int d:{-1,1}){
                    rod(Y*.16*d,Y*.16*d+Z*.393,.016,wooden,6);
                    if(high)ball(v(0,d*.187,.404),.019,brassRim,7,4);
                }
            });
            rod(Y*-.228,Y*.228,.098,jade,15,-1,true);
            break;
        }
        case Body::Peafowl:{
            Mat aqua=Mat(0x119993,Glaze),deep=Mat(0x124d85,Glaze),blue=Mat(0x1bc7cf,Glaze),pine=Mat(0x137356,Glaze);
            for(int k=-8;k<=8;k++){
                float t=k*.14f,reach=.581f-.11f*(k*k/64.f);
                at(ry(t),[&]{
                    rod(O,Z*reach,.012,k%2?pine:aqua,7,.044);
                    ball(Z*(reach-.014f),v(.061,.024,.127),k%2?aqua:green,high?13:7,high?7:4);
                    for(int s:{-1,1}){
                        ball(v(0,s*.019,reach+.018),v(.048,.011,.069),yellow,10,5);
                        ball(v(0,s*.027,reach+.012),v(.041,.009,.055),blue,10,5);
                        ball(v(0,s*.033,reach+.007),v(.027,.006,.038),deep,10,5);
                    }
                    if(high)rod(O,v(0,-.029,reach-.049),.004,brassRim,5);
                });
            }
            break;
        }
        default:ball(O,.027,shiny,7,4);break;
        }
    };
    auto& r=rig[int(b)];
    V dim=propSize(b);
    Mask f=faceAt(b);
    r.length=dim.y;r.height=dim.z/dim.y;
    r.base=model([&]{foundation(true);});
    if(b==Body::TeaRow){
        // Keep the hedge for the street and its 3x2x2 cuts. The rider gets
        // a tea picker's creel in the same three animated slots, in metres.
        Mat cane=wood(0xc1813c,.47f),rush=wood(0xecaf5d,.41f),shade=tire(0x42272c);
        const Mat china(0xffebc6,Glaze,1,.56f);
        // Stitch each outer profile once, with a single cap on either end.
        // A raised band should not bury a full wooden slab inside the toy.
        struct Course{float x,y,z;Mat side;};
        auto casing=[&](std::initializer_list<Course> rows,float cut,Mat top){
            auto corner=[&](const Course& q,int i){
                V p=v(q.x,q.y,q.z);
                p[((i+1)/2)%2?0:1]-=cut;
                if(i>=2&&i<6)p.x=-p.x;
                if(i>=4)p.y=-p.y;
                return p;
            };
            auto cap=[&](const Course& q,Mat mat,V normal){
                for(int i=0;i<8;i++){
                    V p=corner(q,i);
                    auto a=vertex(p,normal,flat(p,normal),mat);
                    if(i>1){if(normal.z<0)triI(a-i,a,a-1);else triI(a-i,a-1,a);}
                }
            };
            cap(*rows.begin(),rows.begin()->side,-Z);
            for(auto row=rows.begin()+1;row!=rows.end();++row){
                auto& prev=*(row-1);
                for(int i=0;i<8;i++){
                    int next=(i+1)%8;
                    quad(corner(prev,i),corner(prev,next),corner(*row,next),corner(*row,i),row->side);
                }
            }
            cap(*(rows.end()-1),top,Z);
        };
        auto biteEdge=[&](bool top){
            float z=top?.439f:.355f;
            block(v(0,.506f,top?.493f:.313f),v(.81f,.229f,.089f),
                  top?Mat(0x407b39,Glaze,1,.57f):lacquer(0xb33f25,.54f),.049f);
            for(int j=-2;j<=2;j++){
                // File the corners off each porcelain sugar cube.
                M tooth=trans(v(j*.139f,.624f-.008f*j*j,z))*rz(-j*.104f)*rx(top?pi:0.f);
                at(tooth,[&]{
                    float tip=.041f-.001f*j*j;
                    constexpr V2 rim[]={{1,.60f},{.73f,1},{-.73f,1},{-1,.60f},
                                        {-1,-.60f},{-.73f,-1},{.73f,-1},{1,-.60f}};
                    for(int i=0;i<8;i++){
                        V n=v(rim[i].x,rim[i].y),p=n*v(.062f,.044f,0);
                        auto a=vertex(p-Z*.042f,n-Z*.13f,uv(0,0),china,.7f);
                        vertex(p+Z*(tip-.012f),n+Z*.27f,uv(0,0),china);
                        vertex(p*.82f+Z*tip,n*.29f+Z,uv(0,0),china);
                        auto k=i==7?a-21:a+3;
                        quadI(a,k,k+1,a+1);quadI(a+1,k+1,k+2,a+2);
                        if(i>0&&i<7){triI(a-3*i+2,a+2,k+2);triI(a-3*i,k,a);}
                    }
                });
            }
        };
        r.extra=model([&]{
            // A single five-petal tea flower facing the chase camera.
            V bloom=v(0,-.169f,.127f);
            rod(O,bloom,.034f,Mat(0x42662d,Chalk),7,.021f);
            for(int s:{-1,1}){
                blade(bloom*.66f,v(s*.427f,-.052f,.131f),.126f,s*.75f,Mat(0x9bc044,Chalk));
                blade(bloom*.74f,v(s*.312f,-.080f,-.087f),.112f,s*.94f,Mat(0x579432,Chalk));
            }
            at(trans(bloom)*rx(-.51f),[&]{
                for(int j=0;j<5;j++)at(ry(j*tau/5.f),[&]{
                    ball(Z*.09f,v(.076f,.037f,.097f),Mat(0xffedc7,Chalk,1,.69f),8,4);
                });
                ball(-Y*.04f,v(.068f,.043f,.068f),Mat(0xf49b19,Glaze,1,.5f),9,4);
            });
        });
        r.lid=model([&]{
            Mat bush=Mat(0x306239,Leaf,.197f,.82f).edge(.82f);
            at(-Y*.018f,[&]{
                casing({{.598f,.388f,.419f,shade},{.649f,.433f,.453f,shade},
                        {.718f,.489f,.553f,bush},{.718f,.489f,.795f,bush},
                        {.601f,.373f,.913f,bush}},.092f,bush);
            });
            for(int s:{-1,1}){
                ball(v(s*.476f,-.318f,.799f),v(.278f,.233f,.163f),Mat(0x498134,Leaf,.18f,.78f).edge(.6f),8,4);
                ball(v(s*.628f,.148f,.679f),v(.17f,.287f,.205f),bush,8,4);
                ball(v(s*.294f,.187f,.889f),v(.322f,.244f,.114f),Mat(0x67983b,Leaf,.2f,.76f).edge(.7f),8,4);
                blade(v(s*.34f,-.401f,.697f),v(s*.224f,-.161f,-.106f),.132f,s*.73f,Mat(0x518435,Chalk));
                blade(v(s*.229f,.043f,.897f),v(s*.342f,.105f,.154f),.118f,s*.21f,Mat(0x9bb745,Chalk));
                V eye=v(s*.215f,.531f,.609f);
                ball(eye,v(.123f,.094f,.117f),white,11,6);
                ball(eye+Y*.068f,v(.075f,.047f,.084f),coal,10,5);
                ball(eye+v(.017f,.107f,.034f),.023f,white,6,3);
            }
            biteEdge(true);
        });
        r.chin=model([&]{
            Mat bank=wood(0x95592d,.34f);
            casing({{.588f,.388f,.0096f,bank},{.654f,.462f,.052f,bank},{.654f,.462f,.079f,bank},
                    {.649f,.4495f,.095f,cane},{.649f,.4495f,.145f,cane},{.665f,.474f,.157f,cane},
                    {.665f,.474f,.183f,cane},{.649f,.4495f,.196f,cane},{.649f,.4495f,.232f,cane},
                    {.695f,.498f,.26f,rush},{.695f,.498f,.30f,rush},{.66f,.466f,.327f,rush},
                    {.65f,.453f,.362f,shade}},.062f,shade);
            // A bamboo strip goes over the centre binding, the next one under.
            for(int k=0;k<4;k++)at(rz(k*pi*.5f),[&]{
                int half=k%2?2:3;
                float pitch=k%2?.148f:.162f,face=k%2?.650f:.451f;
                for(int j=-half;j<=half;j++){
                    Mat strip=j%2?wood(0xd79748,.43f):rush;
                    for(int i=0;i<3;i++){
                        float y=i==1?-face-(j%2?.012f:.036f):.01f-face;
                        V mid=v(j*pitch,y,.073f+i*.096f),d=X*(pitch*.395f);
                        V n=-Y+Z*((i-1)*(j%2?-.081f:.24f));
                        auto a=vertex(mid-d,n,uv(mid.z,j*pitch),strip,i==1?1.f:.74f);
                        vertex(mid+d,n,uv(mid.z,(j+.79f)*pitch),strip,i==1?1.f:.74f);
                        if(i)quadI(a-2,a-1,a+1,a);
                    }
                }
            });
            rod(v(-.611f,-.381f,.388f),v(.611f,-.381f,.388f),.092f,shade,10,-1,true);
            biteEdge(false);
            ball(v(0,.358f,.368f),v(.24f,.166f,.025f),Mat(0xd45243,Glaze,1,.51f),10,4);
        });
        r.farID=model([&]{at(scale(dim),[&]{foundation(false);});});
        objectID[int(exhibit(b))]=distantID[int(exhibit(b))]=r.farID;
        return;
    }
    r.extra=model([&]{extra(true);});
    auto rim=Mat(f.paint,Glaze,.17,.35);
    auto lip=[&](int sign){
        if(b==Body::Pinwheel){millJaw(*this,sign>0);return;}
        float width=f.w;
        V origin=v(0,f.y,f.z+sign*.057);
        ball(origin,v(width*1.15f,.132,.064),rim,18,7);
        ball(origin+v(0,.025,-sign*.027),v(width,.119,.042),plum,16,6);
        for(int j=-2;j<=2;j++){
            V t=v(j*width*.351,f.y+.124-.01*j*j,f.z+.041f*sign);
            rod(t,t-Z*(.062*sign),.032,white,7,.006,true);
        }
    };
    r.lid=model([&]{
        lip(1);
        if(b==Body::Peafowl||b==Body::Pinwheel)return;
        for(int s:{-1,1}){
            V q=v(f.w*.58*s,f.y+.028,f.z+.184);
            ball(q,v(.087,.074,.093),white,14,9);
            ball(q+Y*.049,v(.061,.041,.074),coal,13,8);
            ball(q+v(.015,.084,.029),.016,shiny,8,5);
            ball(q+v(.08*s,.026,-.066),v(.047,.032,.022),berry,9,5);
        }
        if(b==Body::Mandarin){
            // The stem is seated through the peel at every jaw angle.
            // Chalk shades both faces without the world-space wind of Leaf.
            V bud=v(-.015f,.271f,.992f);
            rod(v(0,.219f,.743f),bud,.035f,wood(0x76532b,.28f),8,.021f,true);
            blade(bud-Z*.005f,v(-.388f,-.085f,-.012f),.151f,.053f,Mat(0x397d38,Chalk,1,.54f));
            blade(bud-Z*.012f,v(.294f,-.039f,.092f),.13f,.13f,Mat(0x86a93a,Chalk,1,.51f));
        }
    });
    r.chin=model([&]{lip(-1);});
    r.farID=model([&]{
        at(scale(dim),[&]{
            foundation(false);
            switch(b){
            case Body::Pinwheel:at(trans(v(0,.255,.704))*scale(v(1,1,.581))*rx(-pi*.5f),[&]{extra(false);});break;
            case Body::BucketWheel:at(trans(Z*.54),[&]{extra(false);});break;
            case Body::Peafowl:at(trans(v(0,-.259,.271))*rx(.324f),[&]{extra(false);});break;
            case Body::Honeybee:for(int k:{-1,1})at(scale(v(k,1,1)),[&]{extra(false);});break;
            case Body::Harvester:for(int k:{-1,1})for(int s:{-1,1}){
                float w=s<0?.237f:.157f;
                at(trans(v(k*.416,s*.274,w))*scale(v(.84,w,w)),[&]{extra(false);});
            }break;
            default:break;
            }
        });
    });
    objectID[int(exhibit(b))]=distantID[int(exhibit(b))]=r.farID;
}
void Models::drawProduce(Draws& list,Body b,M root,float bite,float turn,float spin,float t,bool alive)const{
    auto& r=rig[int(b)];
    if(alive&&b==Body::TeaRow){
        // Keep the basket on the ground. Only the canopy hinges back.
        V pin=v(0,-.381f,.388f);
        M crown=root*trans(pin)*rx(.006f+.216f*bite)*trans(-pin);
        float sway=.31f*turn+.096f*sinf(.143f*spin)+.034f*sinf(3.71f*t);
        M flower=crown*trans(v(0,-.359f,.819f))*ry(sway)*rx(-.037f*bite);
        list.add(r.chin,root);
        list.add(r.lid,crown);
        list.add(r.extra,flower);
        return;
    }
    V d=propSize(b);
    M m=root*scale(d);
    auto pivot=[](V center,M rot){return trans(center)*rot*trans(-center);};
    float phase=t*3.71f+int(b)*.914f;
    if(alive&&b==Body::Pinwheel){
        // The mast and lid lift as one. Turn the coloured faces towards
        // the chase camera and keep the eight vanes behind the eyes.
        float lift=.012f+.298f*bite+.008f*sinf(phase);
        M carrier=root*pivot(gatePin,rx(lift));
        float angle=1.97f*t+.062f*spin+.035f*bite;
        M rotor=carrier*trans(millAxle)*rx(pi*.5f)*rz(-angle)*scale(v(1.029f,1.029f,.427f));
        list.add(r.chin,root);
        list.add(r.lid,carrier);
        list.add(r.extra,rotor,{.95f,.91f,.86f,1.f});
        return;
    }
    if(b==Body::Honeybee)m=m*trans(Z*(alive?.154f+.097f*sinf(phase*1.8f):.01f));
    if(b==Body::Toadstool)m=m*scale(v(1,1,1+.052*sinf(phase)));
    if(b==Body::Scarecrow)m=m*ry(sinf(phase*.45f)*(alive?.089f:.036f));
    if(b==Body::Peafowl)m=m*trans(Z*(.017f+.017f*cosf(phase*1.46f)));
    if(b==Body::Mandarin){
        // After propSize, the rolling Y and Z radii are both about .381 m.
        // The gearing also gives 149 full fruit turns per shaft rollover.
        if(alive)list.add(r.extra,m*trans(Z*.437f)*scale(v(.474f,.465f,.433f))*rx(-spin*.149f));
        else list.add(r.base,m*pivot(Z*.437f,rx(-spin*.338f)));
    }else list.add(r.base,m);
    switch(b){
        case Body::Honeybee:
            for(int k:{-1,1})list.add(r.extra,m*scale(v(k,1,1))*pivot(v(.094,-.08,.677),ry(.32f*sinf(phase*8.79f))));
            break;
        case Body::TeaRow:case Body::OrangeTree:
            if(alive)list.add(r.extra,m*trans(Z*.973)*ry(sinf(phase)*.213));
            break;
        case Body::Pinwheel:
            list.add(r.extra,m*trans(v(0,.255,.704))*scale(v(1,1,.581))*rx(-pi*.5f)*rz(t*(alive?4.77f:1.91f)));break;
        case Body::Honeybox:
            for(int n=0;n<3;n++){
                float a=phase*1.3+n*tau/3;
                list.add(r.extra,m*trans(heading(a)*.646+Z*(.684+.218f*sinf(2*a+n)))*rz(-a-pi*.5f));
            }break;
        case Body::Scarecrow:list.add(r.extra,m*trans(v(0,-.104,.581))*rz(.42f*sinf(phase*2)));break;
        case Body::Harvester:
            for(int k:{-1,1})for(int s:{-1,1}){
                float w=s<0?.237f:.157f;
                list.add(r.extra,m*trans(v(k*.416,s*.274,w))*rz(s<0?0:-turn)*scale(v(.84,w*.739,w))*rx(-spin*(s<0?.741f:1.118f)));
            }break;
        case Body::BucketWheel:
            list.add(r.extra,m*trans(Z*.54)*ry(alive?t*.844f+spin*.14f:spin));break;
        case Body::Peafowl:{
            float spread=.767f+.19f*sinf(.82f*phase)+.124f*bite;
            list.add(r.extra,m*trans(v(0,-.259,.271))*rx(.332f+.105f*sinf(phase*.42f))*scale(v(spread,1,.907f+.095f*spread)));
            break;
        }
        case Body::Sprinkler:
            for(int i=0;i<4;i++){
                float u=fmodf(t*1.96f+i*.25f,1.f);
                list.add(r.extra,m*trans(v(.18f*sinf(1.68f*i)*u,-.56f-.051f*u,.731f-.611*u*u))*scale(.67f+u*.42f));
            }break;
        default:break;
    }
    if(!alive)return;
    Mask f=faceAt(b);V origin=v(0,f.y-.158,f.z);
    list.add(r.lid,m*pivot(origin,rx(.042f+.34f*bite+.027f*sinf(phase))));
    list.add(r.chin,m*pivot(origin,rx(-.051f-.61f*bite)));
}
}
