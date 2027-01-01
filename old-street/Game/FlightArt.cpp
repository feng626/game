#include "Craft.hpp"
namespace alley {
void Craft::flying(){
    Mat cobalt=lacquer(0x21546b),orange=lacquer(0xf17928),
        glint=Mat(0xa2f6ff,Lamp),varnish=paint(0x824127);
    auto gondola=[&](V p,float k){
        at(p,scale(k),[&]{
            soft(Z*.022,v(.368,.28,.17),oak,.039,.027);
            soft(Z*.118,v(.407,.318,.047),gold,.046,.017);
            for(int s:{-1,1})for(int t:{-1,1}){
                tube(v(.153*s,.128*t,.111),v(.106*s,.092*t,.313),.011,ink);
                ball(v(.167*s,.107*t,.053),v(.047,.047,.078),ivory,10);
            }
            disc(Z*.293,Z,.113,.054,ink);marble(Z*.337,.071,sun);
        });
    };
    switch(b){
        case Body::Seaplane:{
            // High wing, braced twin floats and a working pair of tractor propellers.
            ball(v(0,.119,.433),v(.102,.351,.223),yellow,26);
            tube(v(0,.013,.433),v(0,-.458,.568),.087,yellow,.023,17);
            at(v(0,.167,.472),scale(v(1,1,2.93)),[&]{
                tube(v(0,-.041,0),v(0,-.574,.027),.086,yellow,.027,17);
                for(float y:{-.426f,-.461f})disc(v(0,y,.022),Y,.043,.018,red);
            });
            // Aircraft coordinates are normalized independently along span, length
            // and height. The far mesh bakes the scale, the near mesh draws with it.
            const V dim=propSize(b);
            using Section=std::array<V,8>;
            auto put=[&](V p,V normal,Mat mat){
                V n=unit(normal);
                m.vertex(p,detail?n:unit(n/(dim*dim)),m.flat(p,n),mat);
            };
            auto cap=[&](const auto& q,Mat mat,bool last){
                V n=crossp(q[1]-q[0],q.back()-q[0])*(last?-1.f:1.f);
                uint32_t start=uint32_t(m.vertices.size());
                for(V p:q)put(p,n,mat);
                for(int i=1;i+1<int(q.size());i++){
                    uint32_t a=start+i;
                    if(last)m.triI(start,a+1,a);else m.triI(start,a,a+1);
                }
            };
            enum class Part {Wing,Float,Cowl};
            auto join=[&](const auto& a,const auto& c,Mat skin,Part part){
                int n=int(a.size());
                uint32_t start=uint32_t(m.vertices.size());
                for(int j=0;j<n;j++){
                    int k=(j+1)%n,l=(j+n-1)%n;
                    V d=c[j]-a[j];
                    Mat tone=skin;
                    if(part==Part::Float){
                        if(j==4)tone=cobalt;
                        if(j==0||j==1||j==7)tone=lacquer(0xffdeb3,.44);
                    }else if(part==Part::Wing&&(j==0||j==7))tone=skin.tint(.79f);
                    put(a[j],crossp(d,a[k]-a[l]),tone);
                    put(c[j],crossp(d,c[k]-c[l]),tone);
                }
                for(int j=0;j<n;j++){
                    uint32_t i=start+j*2,t=start+((j+1)%n)*2;
                    m.quadI(i,i+1,t+1,t);
                }
            };
            // A cambered leading edge, a thin dark trailing edge and swept bands
            // in the actual skin. The tail echoes the wing in the chase camera.
            const V2 foil[]={uv(-1,0),uv(-.61,.66),uv(.16,1),uv(.78,.73),
                             uv(1,.08),uv(.82,-.51),uv(.14,-.73),uv(-.72,-.43)};
            // Half-span, chord centre, half-chord and height.
            const V4 wing[]={{0,.022,.099,.608},{.163,.023,.095,.601},{.289,.017,.086,.596},
                {.346,.012,.078,.608},{.377,.01,.073,.615},{.406,.008,.068,.620},
                {.448,.006,.062,.623},{.487,.006,.049,.625}};
            const V4 tail[]={{0,-.383,.044,.592},{.109,-.39,.034,.598},{.178,-.407,.021,.625}};
            auto airfoil=[&](const V4* stations,int end,bool aft){
                Section prev{};
                int from=-end;
                for(int i=-end;i<=end;i++){
                    int row=std::abs(i);
                    if(!detail&&!aft&&row==1)continue;
                    V4 q=stations[row];
                    Section cut;
                    for(int j=0;j<8;j++){
                        V2 u=foil[j];
                        float slant=!aft&&row>=3&&row<end?.013f*u.x:0.f;
                        cut[j]=v((i<0?-1:1)*(q.x-slant),q.y+q.z*u.x,q.w+.455f*q.z*u.y);
                    }
                    int k=std::max(row,std::abs(from));
                    Mat skin=aft?(k==2?red:ivory):(k<4?yellow:k%2?ivory:red);
                    if(i==-end)cap(cut,skin,false);
                    else join(prev,cut,skin,Part::Wing);
                    if(i==end)cap(cut,skin,true);
                    prev=cut;from=i;
                }
            };
            airfoil(wing,int(std::size(wing))-1,false);
            airfoil(tail,int(std::size(tail))-1,true);
            fin(v(0,-.246,.559),v(0,-.359,.907),v(0,-.458,.919),v(0,-.463,.541),red,.012);
            tube(v(0,-.451,.903),v(0,-.367,.907),.014,ivory);
            ball(v(0,.251,.565),v(.102,.129,.176),glass,20);
            soft(v(0,.233,.699),v(.137,.134,.028),yellow,.058,.009);
            tube(v(0,.378,.536),v(0,.294,.709),.01,yellow);
            for(int s:{-1,1}){
                marble(v(.483*s,.014,.611),.021,s<0?cherry:glint);
                // A rolled lip and recessed outlet replace the two flat red discs
                // facing the driver. Keep the original front rings and propeller axis.
                const Mat vent=steel(0x2c373a,.63);
                const V2 cowl[]={uv(-.142,.017),uv(-.165,.019),uv(-.165,.027),
                                 uv(-.151,.033),uv(-.117,.046),uv(.106,.043)};
                std::array<V,12> prior{};
                int start=detail?0:4;
                for(int i=start;i<int(std::size(cowl));i++){
                    std::array<V,12> rim;
                    for(int j=0;j<12;j++){
                        float a=tau*j/12;
                        rim[j]=v(.241f*s-sinf(a)*cowl[i].y,.062f+cowl[i].x,
                                 .531f+cosf(a)*cowl[i].y*(dim.x/dim.z));
                    }
                    if(i==start)cap(rim,vent,false);
                    else join(prior,rim,i==1?vent:i==2?chrome:red,Part::Cowl);
                    if(i==int(std::size(cowl))-1)cap(rim,red,true);
                    prior=rim;
                }
                at(v(.241*s,.062,.531),scale(v(1,1,3.52)),[&]{
                    disc(Y*.104,Y,.044,.026,chrome);
                    disc(Y*.127,Y,.031,.023,ink);
                });
                // The swept propeller disk at y=.194 sits between the bow and
                // the forward stay. Narrow the chine here and move the stay aft.
                // Stations are longitudinal position, half-beam, keel and deck.
                const V4 hull[]={{-.379,.007,.088,.121},{-.323,.019,.039,.125},
                    {-.197,.027,-.006,.132},{-.116,.03,-.029,.138},{0,.03,-.029,.138},
                    {.129,.026,-.029,.128},{.225,.026,-.023,.128},{.286,.027,-.007,.146},
                    {.34,.024,.020,.165},{.389,.016,.077,.179},{.41,.005,.128,.184}};
                const V2 chine[]={uv(0,1),uv(-.68,.943),uv(-1,.743),uv(-.94,.327),
                                  uv(0,0),uv(.94,.327),uv(1,.743),uv(.68,.943)};
                Section previous{};
                for(int i=0;i<int(std::size(hull));i++){
                    if(!detail&&(i==1||i==3||i==7||i==9))continue;
                    V4 q=hull[i];
                    Section cut;
                    for(int j=0;j<8;j++)cut[j]=v(s*.139f+q.y*chine[j].x,q.x,mix(q.z,q.w,chine[j].y));
                    if(!i)cap(cut,red,false);
                    else join(previous,cut,red,Part::Float);
                    if(i==int(std::size(hull))-1)cap(cut,red,true);
                    previous=cut;
                }
                for(float y:{-.114f,.125f}){
                    V foot=v(s*.139f,y,y<0?.133f:.124f);
                    if(detail){
                        box(foot+Z*.006,v(.039,.044,.023),chrome,.005);
                        if(s>0)plank(foot,foot-X*.278,.021,.031,cobalt);
                    }
                    tube(foot,v(s*.043,y,.336),.013,ink);
                    tube(foot,v(s*.241,.063,.526),.009,chrome);
                }
                // Distant aircraft omit the moving rig. Keep three solid vanes
                // inside its exact disk; never double the real propellers.
                if(!detail)at(v(.241*s,.194,.531),scale(v(1,1,dim.x/dim.z)),[&]{
                    for(int j=0;j<3;j++){
                        V d=rot(Z,Y,tau*j/3),u=crossp(Y,d);
                        fin(d*.013-u*.005,d*.097-u*.014,d*.136+u*.003,d*.085+u*.012,ink,.006);
                    }
                });
                tube(v(.069*s,.017,.379),v(.331*s,-.021,.606),.011,chrome);
            }
            windowRun(.09,-.046,.061,4,.483,.038,.079,ivory);
            disc(v(0,.456,.466),Y,.053,.039,red);headlamps(.051,.43,.477,.036,false);
            break;
        }
        case Body::Chopper:{
            ball(v(0,.167,.416),v(.197,.31,.298),ivory,25);
            ball(v(0,.289,.487),v(.189,.194,.223),glass,24);
            soft(v(0,.066,.681),v(.278,.258,.178),orange,.087,.034);
            tube(v(0,.004,.426),v(0,-.457,.571),.122,orange,.033,14);
            fin(v(0,-.327,.548),v(0,-.453,.849),v(0,-.519,.847),v(0,-.466,.506),red,.024);
            disc(v(.032,-.452,.669),X,.056,.051,gold);
            for(int j=0;j<3;j++){
                V a=rot(Z,X,j*tau/3);
                tube(v(.066,-.452,.668),v(.066,-.452,.668)+a*.143,.014,ink);
            }
            for(int s:{-1,1}){
                tube(v(.146*s,.427,.477),v(.102*s,.239,.694),.011,orange);
                for(float y:{-.045f,.248f})tube(v(.131*s,y,.291),v(.207*s,y-.034,.073),.019,ink);
                tube(v(.207*s,-.222,.074),v(.207*s,.316,.074),.018,ink);
                tube(v(.207*s,.316,.074),v(.207*s,.379,.137),.018,ink);
                box(v(.189*s,.126,.399),v(.027,.222,.048),red,.014);
            }
            tube(v(0,.491,.431),v(0,.341,.708),.009,ivory);
            windowRun(.184,.054,.108,2,.526,.076,.161,orange);
            tube(Z*.671,Z*.945,.027,ink);
            disc(Z*.926,Z,.07,.047,chrome);
            headlamps(.077,.431,.357,.032);
            if(!detail){disc(Z*.937,Z,.35,.012,ink,12);}
            break;
        }
        case Body::Blimp:case Body::Balloon:{
            bool airship=b==Body::Blimp;
            Mat stripes[]={red,ivory,aqua,yellow,red,ivory,cobalt,ivory};
            int n=detail?64:32,rows=detail?19:11;
            auto pos=[&](int j,int k){
                float a=j*tau/n,lat=pi*(float(k)/rows-.5);
                float r=.451*cosf(lat)*(1-.037*cosf(a*16));
                if(airship)return v(sinf(a)*r,.471*sinf(lat),.566+.791*r*cosf(a));
                return v(r*sinf(a),r*cosf(a),.623+.365*sinf(lat));
            };
            for(int i=0;i<n;i++)for(int k=0;k<rows;k++){
                V a=pos(i,k),c=pos(i+1,k),e=pos(i+1,k+1),d=pos(i,k+1);
                Mat surface=airship?(k<=1||k>=rows-2?red:(i*16/n)%8==2?aqua:(i*16/n)%8==3?red:ivory):stripes[i*16/n%8];
                V normal=unit(a+c+d+e-4*Z*(airship?.566:.623));
                m.quad(a,c,e,d,surface,normal);
                if(i%(n/16)==0&&detail)tube(a,d,.005,airship?gold:ivory,-1,5);
            }
            if(airship){
                soft(v(0,.037,.223),v(.391,.352,.182),red,.059,.024);
                windowRun(.192,-.071,.053,5,.231,.037,.076,ivory);
                for(int d:{-1,1}){
                    fin(v(0,-.217,.559),v(.446*d,-.376,.59),v(.448*d,-.483,.572),v(0,-.413,.556),red,.031);
                    fin(v(0,-.244,.567),v(0,-.38,.554+d*.414),v(0,-.465,.554+d*.421),v(0,-.372,.525),cobalt,.043);
                    disc(v(.233*d,-.127,.273),X,.052,.089,blue);
                }
            }else{
                gondola(Z*.048,.84);
                for(int i=0;i<16;i++){
                    V a=heading(i*tau/16);
                    tube(a*.117+Z*.255,a*.338+Z*.38,.004,ivory);
                }
                loop(Z*.353,Z,.314,.017,yellow);
                disc(Z*.993,Z,.096,.031,red);flag(Z*.993,.091,ivory);
            }
            break;
        }
        case Body::Kite:{
            V beak=v(0,.422,.477);
            fin(v(0,-.258,.358),v(-.101,.132,.447),beak,v(.101,.132,.447),ink,.104);
            ball(v(0,.266,.478),v(.088,.112,.222),cobalt,18);
            ball(v(0,.15,.405),v(.061,.208,.158),ivory,17);
            eyes(.04,.369,.526,.027,.496);
            tube(v(0,.323,.482),beak,.043,orange,.009,7);
            for(int d:{-1,1}){
                V p=v(.108*d,-.487,.352);
                fin(v(0,-.063,.369),v(.073*d,-.103,.398),p,v(.026*d,-.314,.372),cobalt);
                tube(p,v(0,.102,.515),.007,ivory);
                tube(v(0,.086,.466),v(.092*d,-.181,.177),.004,ivory);
                if(!detail)fin(v(0,.17,.482),v(.459*d,.196,.749),v(.377*d,-.139,.534),v(0,-.244,.393),red);
            }
            break;
        }
        case Body::Pelican:{
            ball(v(0,-.038,.443),v(.138,.294,.224),ivory,24);
            ball(v(0,.036,.479),v(.107,.191,.188),white,18);
            tube(v(0,.106,.457),v(0,.197,.796),.081,ivory,.066,16);
            ball(v(0,.196,.795),v(.116,.116,.154),white,22);
            ball(v(0,.381,.693),v(.117,.216,.074),yellow);
            for(int s:{-1,1}){
                marble(v(.086*s,.271,.824),.032,ink);
                marble(v(.086*s,.302,.827),.012,ivory);
                fin(v(0,-.23,.491),v(.116*s,-.333,.507),v(.09*s,-.499,.551),v(0,-.411,.416),blue,.039);
                tube(v(s*.047,-.14,.279),v(s*.088,-.336,.277),.029,orange);
                ball(v(s*.091,-.341,.274),v(.046,.078,.021),orange,10);
                if(!detail)fin(v(0,.17,.44),v(.493*s,-.043,.59),v(.39*s,-.189,.527),v(0,-.199,.419),ivory);
            }
            break;
        }
        case Body::Umbrella:{
            ball(Z*.232,v(.32,.36,.15),oak);
            disc(Z*.277,Z,.348,.034,ivory);
            loop(Z*.311,Z,.314,.033,red);
            tube(Z*.241,Z*.975,.027,varnish);
            int n=detail?32:16;
            for(int k=0;k<n;k++){
                float a=k*tau/n,t=(k+1)*tau/n;
                V edge=heading(a)*.496+Z*.623,next=heading(t)*.496+Z*.623;
                V inner=heading(a)*.25+Z*.827,inner2=heading(t)*.25+Z*.827;
                Mat c=k%4==0?cloth(0xffba4d):k%4==1?cloth(0xe86c2e):cloth(0xd34929);
                m.quad(edge,next,inner2,inner,c,unit(heading(a)*.52+Z));
                m.tri(inner,inner2,Z*.941,c,unit(heading(a)*.432+Z));
                tube(edge,inner,.007,oak);tube(inner,Z*.941,.006,oak);
                tube(edge,next,.011,ivory);
                if(k%2==0&&detail){
                    tube(edge,edge-Z*.081,.003,gold);
                    m.lantern(edge-Z*.113,.123,true);
                }
                if(k%4==0)tube(heading(a)*.23+Z*.311,inner,.011,oak);
            }
            marble(Z*.963,.041,gold);
            break;
        }
        case Body::SkyTrain:{
            for(int j=0;j<3;j++){
                float y=(j-1)*.318f;
                soft(v(0,y,.414),v(.849,.299,.456),ivory,.059,.051);
                soft(v(0,y,.254),v(.858,.306,.222),jade,.065,.036);
                soft(v(0,y,.672),v(.914,.311,.123),cobalt,.06,.026);
                box(v(0,y,.16),v(.86,.329,.116),ink,.029);
                for(int d:{-1,1}){
                    box(v(.433*d,y,.371),v(.028,.282,.056),gold,.013);
                    for(int k:{-1,1})at(v(.39*d,y+.092*k,.143),scale(v(1,.286,1)),[&]{
                        disc(O,X,.11,.127,ink);
                        disc(X*.065*d,X,.071,.023,gold);
                    });
                }
                windowRun(.421,y-.098,.063,4,.497,.042,.124,blue);
                for(int d:{-1,1})box(v(.169*d,y+.144,.483),v(.292,.031,.189),glass,.007);
                tube(v(0,y-.053,.728),v(0,y+.035,.84),.012,ink);
                tube(v(0,y+.035,.84),v(0,y-.054,.919),.011,gold);
                tube(v(-.211,y-.054,.919),v(.212,y-.054,.919),.02,ink);
            }
            for(int d:{-1,1}){
                fin(v(.34*d,.037,.319),v(.86*d,-.07,.341),v(.931*d,-.196,.499),v(.359*d,-.166,.356),red,.042);
                tube(v(.441*d,.383,.219),v(.441*d,-.474,.232),.019,glint);
            }
            headlamps(.27,.466,.314,.079);
            break;
        }
        case Body::Satellite:{
            at(Z*.467,rx(-.46f),[&]{
                disc(O,Z,.141,.462,gold);
                for(int i:{-1,1})disc(Z*.218*i,Z,.149,.072,chrome);
                disc(Z*.308,Z,.11,.143,blue);
                m.spin(Z*.391,{{0,0},{.119,.024},{.19,.113},{.197,.143},{.146,.074},{0,.023}},ivory,24);
                tube(Z*.387,Z*.599,.008,ink);marble(Z*.596,.034,cherry);
            });
            tube(v(0,-.39,.293),v(0,.422,.221),.017,chrome);
            for(int d:{-1,1})marble(v(0,.41*d,.253-.03*d),.031,glint);
            if(!detail)box(Z*.651,v(1,.43,.037),cobalt);break;
        }
        case Body::Observatory:{
            reef(Z*.346,.959,793);
            disc(Z*.437,Z,.307,.2,ivory,25);
            disc(Z*.489,Z,.311,.053,blue,25);
            for(int j=0;j<12;j++)at(O,rz(j*tau/12),[&]{
                box(v(0,.303,.429),v(.086,.023,.081),glass,.008);
                box(v(0,.319,.408),v(.073,.008,.016),sun);
            });
            if(!detail)ball(Z*.558,v(.29,.29,.305),jade);
            break;
        }
        case Body::Palace:{
            reef(Z*.29,1.05f,113);
            for(int d:{-1,1})for(int k:{-1,1}){
                V p=v(.261*d,.217*k,.286);
                tower(p,.165,2,0x366862);
                tube(p+Z*.283,p+Z*.388,.006,red);
                pennants(p+Z*.372,v(0,0,.714),.063,7);
            }
            soft(Z*.334,v(.47,.458,.141),ivory,.059,.013);
            tower(Z*.395,.286,3,0x307d79);
            for(int j=0;j<7;j++){
                box(v(0,.425-j*.036,.292+j*.016),v(.176,.047,.033),ivory,.004);
                box(v(0,.424-j*.036,.31+j*.016),v(.074,.046,.008),red);
            }
            for(int d:{-1,1}){
                V base=v(.081*d,.354,.321);
                tube(base,base+Z*.146,.014,red);
                m.lantern(base+Z*.154,.062,true);
            }
            break;
        }
        case Body::SkyWhale:{
            Mat back=lacquer(0x265675,.422),belly=tint(0xffdf9b);
            V center=v(0,.066,.412);
            ball(center,v(.329,.414,.226),back,29);
            ball(center+v(0,.044,-.091),v(.301,.368,.166),belly,26);
            tube(v(0,-.097,.368),v(0,-.417,.532),.168,back,.052,20);
            flukes(v(0,-.408,.535),.947,back);
            for(int d:{-1,1}){
                V h=v(.231*d,.352,.419);
                ball(h,v(.053,.042,.077),cobalt);
                ball(h+v(.019*d,.016,.006),v(.038,.031,.063),gold);
                marble(h+v(.028*d,.027,.016),.031,ink);
                marble(h+v(.024*d,.054,.028),.012,glint);
                for(int j=0;j<13;j++){
                    float t=.139+j*.133f;
                    V line=center+v(.323*d*cosf(t),.401*sinf(t),.037+.042*sinf(j*.673));
                    marble(line,.012+(j%4==1?.008:0),j%3?gold:glint);
                }
                V q=v(.155*d,.408,.381);
                for(int j=0;j<8;j++){
                    V w=q+v(d*.035,-.041,-.011*cosf(j*.8f));
                    tube(q,w,.0063,gold,.006,5);q=w;
                }
                if(!detail)fin(v(.204*d,.04,.494),v(.474*d,-.086,.401),v(.501*d,-.197,.291),v(.206*d,-.144,.381),back);
            }
            // Its cargo is a tiny living version of the quarter the player started in.
            at(v(0,.014,.608),scale(v(1,.887,1)),[&]{
                soft(O,v(.473,.422,.082),varnish,.125,.017);
                soft(Z*.032,v(.497,.442,.049),gold,.127,.011);
                soft(Z*.058,v(.486,.427,.027),green,.119,.007);
                tower(Z*.066,.164,3,0x268376);
                for(int d:{-1,1}){
                    V anchor=v(.151*d,-.098,.073);
                    tower(anchor,.093,1,0xa8451d);
                    pennants(anchor+Z*.117,Z*.342,.026,6);
                    tower(v(.128*d,.112,.067),.094,1,0x325970);
                    for(int j=0;j<4;j++){
                        V p=v((.183+.021*cosf(j))*d,-.087+.063*j,.079);
                        tube(p,p+Z*.069,.009,oak);
                        ball(p+Z*.071,v(.041,.037,.061),j%3?jade:orange,11);
                    }
                }
                flag(Z*.384,.115,red);
            });
            break;
        }
        default:break;
    }
}
}
