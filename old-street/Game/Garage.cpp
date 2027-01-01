#include "Craft.hpp"
namespace alley {
// Build directly in the detailed ice van mesh, in lorry coordinates. No extra
// component, so the counter follows the cargo box through a bite and a turn.
void iceVanCounter(Models& m,float w,float h,float cy,float box){
    const Mat berry=lacquer(0xae2b2b,.45),milk=lacquer(0xffe6b6,.51),
        trim=steel(0xd2b990,.47),sea=lacquer(0x245970,.43);
    for(int s:{-1,1}){
        m.at(basis(X*s,Y*s,Z,v(s*w*.5135f,cy,h*.79f)),[&]{
            // Split the old black window into a sliding hatch and a smaller display.
            m.block(O,v(.034,box*.801,h*.337),trim);
            m.block(v(.021,-.288*s,0),v(.022,1.083,.62),window(0x204152));
            m.block(v(.021,.572*s,0),v(.022,.529,.62),window(0x14292f));
            m.block(v(.12,0,-h*.173),v(.31,box*.82,.054),trim);
            for(int d:{-1,1}){
                m.beam(v(-.018,d*.719,-.523),v(.221,d*.719,-.367),.032,.028,sea);
                float y=(.568+d*.117)*s;
                m.block(v(.052,y,-.239),v(.032,.044,.185),wood(0xdaac6c));
                m.block(v(.052,y,-.075+d*.028),v(.061,.174,.282),d>0?berry:milk,.025);
            }
            // Separate closed canvas and hem. A cut across the pitch now caps two
            // small sections instead of spanning the inside corner of a folded sheet.
            auto awning=[&](bool hem){
                constexpr int stripes=9;
                int steps=hem?3:1;
                auto rib=[&](int j){
                    float y=(j/float(steps)-.5f*stripes)*box*.089f;
                    if(hem){
                        y*=.998f;
                        float z=.222f-(j%steps?.046f:0.f);
                        return std::array<V,4>{v(.315,y,.293),v(.344,y,.293),v(.344,y,z),v(.315,y,z)};
                    }
                    return std::array<V,4>{v(-.0145,y,.412),v(.3465,y,.313),
                                           v(.3465,y,.269),v(-.0145,y,.368)};
                };
                auto a=rib(0);
                for(int i=0;i<stripes*steps;i++){
                    auto c=rib(i+1);
                    Mat cloth=Mat(i/steps%2?0xba3832:0xffe9ba,Straw,.31,.76);
                    for(int j=0;j<4;j++){
                        int k=(j+1)%4;
                        m.quad(a[j],a[k],c[k],c[j],cloth);
                    }
                    a=c;
                }
                for(int d:{-1,1}){
                    auto q=rib(d<0?0:stripes*steps);
                    m.quad(q[0],q[1],q[2],q[3],milk,Y*d);
                }
            };
            awning(false);awning(true);
        });
    }
    // Lower the base into the existing roof skin. Use a single tilted soft-serve
    // profile instead of overlapping pale balls. Preserve the original top height.
    V foot=v(0,cy,h*1.057f+.043f);
    for(int s:{-1,1})m.block(foot+X*(s*.611),v(.041,box*.83,.031),milk);
    m.spin(foot,{{0,-.014},{.128,-.014},{.128,.046},{.081,.046},
                 {.221,.315},{.239,.315},{.239,.366},{0,.366}},lacquer(0xc37932,.51),12);
    constexpr int n=14;
    const V2 swirl[]={uv(.184,.337),uv(.274,.363),uv(.305,.422),uv(.287,.488),
                      uv(.213,.534),uv(.249,.572),uv(.233,.639),uv(.165,.681),
                      uv(.139,.737),uv(.069,.786)};
    constexpr int rings=std::size(swirl);
    auto point=[&](int i,int j){
        float a=tau*j/n;
        V2 p=swirl[i];
        return foot+v(.039f*sinf(.77f*i),-.027f*cosf(.74f*i),p.y)+
               v(cosf(a),sinf(a),.133f*cosf(a+.27f*i))*p.x;
    };
    uint32_t base=uint32_t(m.vertices.size());
    for(int i=0;i<rings;i++){
        Mat icing=i<4?lacquer(0xe16458,.51):milk;
        for(int j=0;j<n;j++){
            V p=point(i,j);
            V t=point(i,j+1)-point(i,j-1);
            V u=point(std::min(i+1,rings-1),j)-point(std::max(i-1,0),j);
            V normal=unit(crossp(t,u));
            m.vertex(p,normal,m.flat(p,normal),icing);
            uint32_t k=base+i*n+j,l=base+i*n+(j+1)%n;
            if(i)m.quadI(k-n,l-n,l,k);
        }
    }
    for(int j=1;j<n-1;j++){
        uint32_t top=base+(rings-1)*n;
        m.triI(base,base+j+1,base+j);m.triI(top,top+j,top+j+1);
    }
    float crown=h*1.435f+.182;
    m.ball(v(.023,cy-.025,crown-.098f),.098f,lacquer(0x9c1c20,.27),10,6);
}
void Craft::workVehicles(){
    Mat amber=Mat(0xff9f17,Lamp),sky=Mat(0x48b4eb,Lamp),
        lemon=paint(0xe69922),ember=lacquer(0xba291c),
        leaf=paint(0x538b43),canvas=cloth(0x214c66);
    V dim=propSize(b);
    float floor=b==Body::Loco?.269f:.218f;
    float stack=b==Body::Loco?.083f:0;
    bool open=b==Body::Rickshaw||b==Body::Roller||b==Body::Forklift||b==Body::Tractor;
    if(!open){
        soft(v(0,-.018,floor),v(.803,.902,.164),ink,.047,.026);
        for(int sign:{-1,1})box(v(0,sign*.462,.248+stack),v(.918,.049,.077),chrome,.015);
    }
    if(!detail){
        int axles=b==Body::Firetruck||b==Body::Loco||b==Body::MixerCar?3:2;
        for(int d:{-1,1})for(int j=0;j<axles;j++){
            bool front=j==axles-1;
            if(front&&(b==Body::Roller||(d<0&&b==Body::Rickshaw)))continue;
            float r=b==Body::Loco?.073f:b==Body::Tractor&&!front?.151f:.094f;
            V center=v(b==Body::Rickshaw&&front?0:.423*d,front?.306f:-.298f+j*.184f,r*dim.y/dim.z);
            at(center,scale(v(dim.y/dim.x,1,dim.y/dim.z)),[&]{disc(O,X,r,r*.689,ink,14);});
        }
    }
    auto blinker=[&](V p,Mat top){
        disc(p,Z,.047,.027,ink);
        ball(p+Z*.033,v(.041,.038,.052),top,12);
    };
    auto cabin=[&](float y,float base,float w,float length,float h,Mat surface){
        V low=v(0,y,base);
        soft(low+Z*h*.289,v(w,length,h*.577),surface,.047,.025);
        soft(low+Z*h*.702,v(w*.972,length*.941,h*.461),glass,.056,.013);
        soft(low+Z*h*.956,v(w*1.012,length+.002,h*.127),surface,.057,.024);
        for(int d:{-1,1}){
            for(int e:{-1,1})box(low+v(d*w*.443,e*length*.421,h*.683),v(.062,.031,h*.51),surface,.007);
            if(!detail)continue;
            box(low+v(d*w*.49,-length*.24,h*.371),v(.034,.043,.017),chrome,.004);
            box(low+v(d*w*.479,0,h*.69),v(.027,.018,h*.418),surface);
            tube(low+v(d*w*.434,length*.36,h*.65),low+v(d*w*.626,length*.41,h*.681),.012,chrome);
            box(low+v(d*w*.626,length*.41,h*.692),v(.053,.029,.097),ink,.012);
        }
        box(low+v(0,length*.467,h*.715),v(.029,.008,h*.431),ink);
        soft(low+Z*h*.489,v(w*1.029,length*1.031,.034),ivory,.043,.007);
    };
    auto markers=[&](float x,float y,float z){
        for(int d:{-1,1}){
            box(v(d*x,y,z),v(.151,.037,.082),ink,.012);
            box(v(d*x,y-.021,z),v(.124,.016,.052),cherry,.006);
            box(v(d*x,y-.024,z+.027),v(.118,.021,.021),amber,.002);
        }
        box(v(0,y-.026,z),v(.174,.013,.053),ivory,.003);
        for(int j=0;j<5;j++)box(v((j-2)*.027,y-.034,z),v(.009,.006,.026),blue);
    };
    auto seat=[&](V p,Mat upholstery){
        soft(p,v(.429,.187,.084),upholstery,.049,.021);
        at(p+v(0,-.091,.081),rx(.093f),[&]{soft(O,v(.437,.062,.211),upholstery,.037,.018);});
        tube(p-Z*.147,p,.061,ink);
        tube(p+Y*.145-Z*.141,p+Y*.123+Z*.157,.019,chrome);
        at(p+Y*.123+Z*.159,rx(-.613f)*scale(v(1,.66,1)),[&]{loop(O,Z,.121,.014,rubber);});
    };
    auto mask=[&](float front,float z){
        box(v(0,front,z),v(.411,.023,.144),ink,.011);
        stripe(v(0,front+.019,z),.393,.121,chrome);
        headlamps(.321,front+.016,z,.062);
    };
    switch(b){
        case Body::Rickshaw:{
            soft(v(0,-.2,.252),v(.843,.55,.193),aqua,.071,.021);
            soft(v(0,-.318,.411),v(.781,.241,.091),red,.054,.02);
            soft(v(0,-.414,.51),v(.821,.078,.222),red,.041,.026);
            for(int d:{-1,1}){
                soft(v(.418*d,-.279,.411),v(.075,.332,.129),aqua,.032,.019);
                tube(v(.386*d,-.418,.311),v(.386*d,-.447,.848),.017,gold);
                tube(v(.398*d,-.027,.304),v(.396*d,-.042,.828),.016,gold);
                tube(v(.384*d,-.431,.623),v(.381*d,-.031,.79),.011,chrome);
                tube(v(.388*d,-.443,.41),v(.381*d,-.039,.618),.014,chrome);
                tube(v(.081*d,.312,.116),v(.081*d,.214,.53),.024,aqua);
                tube(v(.417*d,-.14,.257),v(.145*d,.094,.232),.028,ink);
                tube(v(.124*d,.219,.537),v(.294*d,.172,.504),.022,red);
                box(v(.37*d,-.415,.612),v(.064,.063,.053),sun,.016);
            }
            for(int j=-5;j<=5;j++){
                float z=.947-.005f*j*j;
                soft(v(j*.084,-.23,z),v(.097,.521,.059),j%2?canvas:cloth(0x60a9b2),.024,.021);
                ball(v(.084*j,.029,z-.028),v(.054,.014,.059),j%2?canvas:ivory,10);
            }
            tube(v(0,-.184,.229),v(0,.301,.219),.048,aqua);
            tube(v(0,.219,.274),v(0,.22,.53),.034,chrome);
            tube(v(-.192,.214,.525),v(.192,.214,.525),.017,chrome);
            tube(v(0,.061,.228),v(0,.084,.409),.033,chrome);
            soft(v(0,.083,.412),v(.358,.117,.072),ink,.044,.022);
            disc(v(0,.286,.369),Y,.097,.092,chrome);
            ball(v(0,.349,.37),v(.082,.031,.077),sun);
            markers(.277,-.463,.258);break;
        }
        case Body::Rescue:{
            soft(v(0,-.081,.549),v(.864,.758,.627),white,.113,.057);
            cabin(.25,.227,.863,.316,.615,white);
            soft(v(0,.366,.354),v(.87,.211,.199),white,.056,.034);
            soft(v(0,-.044,.459),v(.891,.861,.063),aqua,.071,.016);
            windowRun(.427,-.311,.192,2,.64,.148,.188,ivory);
            for(int d:{-1,1}){
                box(v(d*.214,-.467,.611),v(.375,.035,.44),aqua,.017);
                box(v(d*.214,-.49,.714),v(.308,.018,.17),glass,.011);
                V mark=v(d*.45,-.196,.649);
                for(int i=0;i<3;i++)at(mark,rx(i*pi/3)*scale(v(1,.53,1)),[&]{box(O,v(.036,.047,.239),ivory);});
                blinker(v(d*.316,-.311,.889),cherry);
            }
            soft(v(0,.207,.886),v(.722,.088,.062),chrome,.027,.014);
            for(int d:{-1,1})soft(v(d*.229,.208,.933),v(.258,.082,.064),d<0?cherry:sky,.031,.019);
            mask(.469,.35);markers(.327,-.463,.311);break;
        }
        case Body::Sweeper:{
            cabin(.187,.195,.862,.37,.616,aqua);
            mask(.374,.328);
            soft(v(0,-.233,.587),v(.835,.429,.541),ivory,.08,.036);
            soft(v(0,-.24,.678),v(.851,.43,.079),jade,.058,.018);
            box(v(0,-.45,.54),v(.65,.017,.32),aqua,.007);
            for(int d:{-1,1}){
                tube(v(.448*d,-.293,.519),v(.432*d,.226,.219),.051,ink);
                tube(v(.442*d,.226,.212),v(.319*d,.367,.094),.049,ink);
                box(v(.411*d,-.213,.719),v(.042,.247,.193),ink,.013);
                for(int i=0;i<9;i++)box(v(.437*d,-.32+i*.027,.706),v(.017,.01,.159),chrome);
            }
            if(!detail)for(int d:{-1,1})disc(v(d*.314,.36,.088),Z,.144,.096,ink);
            blinker(v(.26,.177,.857),amber);
            markers(.273,-.46,.299);break;
        }
        case Body::Firetruck:{
            cabin(.297,.191,.871,.332,.669,ember);
            mask(.465,.352);
            soft(v(0,-.167,.477),v(.871,.561,.394),red,.041,.028);
            for(int d:{-1,1}){
                blinker(v(.293*d,.297,.893),d>0?cherry:sky);
                box(v(.447*d,-.181,.497),v(.032,.501,.251),chrome,.011);
                for(int i=0;i<9;i++)box(v(.465*d,-.178,.401+i*.024),v(.006,.481,.006),ink);
                for(int i=0;i<3;i++)box(v(.479*d,-.421+i*.239,.496),v(.032,.028,.278),red);
                box(v(.423*d,-.184,.648),v(.073,.542,.035),gold);
                for(int j=0;j<2;j++)tube(v(.316*d,-.39,.718+j*.047),v(.316*d,.092,.719+j*.047),.023,gold);
            }
            disc(v(0,-.302,.703),Z,.217,.106,ink);
            disc(v(0,-.302,.766),Z,.197,.073,red);
            at(v(0,-.29,.793),rx(.27f),[&]{
                for(int d:{-1,1}){
                    box(v(.147*d,.192,0),v(.034,.667,.054),chrome,.008);
                    box(v(.144*d,.192,.093),v(.032,.655,.027),ivory);
                    for(int j=0;j<13;j++)plank(v(.145*d,-.129+j*.049,(j%2)*.096),v(.145*d,-.08+j*.049,((j+1)%2)*.096),.017,.016,gold);
                }
                for(int j=0;j<13;j++)tube(v(-.15,-.111+j*.051,.014),v(.15,-.111+j*.051,.014),.012,chrome);
            });
            loop(v(0,-.46,.477),Y,.153,.039,ink);
            markers(.273,-.456,.331);break;
        }
        case Body::Roller:{
            soft(v(0,-.275,.348),v(.836,.389,.371),lemon,.052,.047);
            soft(v(0,-.086,.239),v(.69,.427,.177),ink,.047,.018);
            seat(v(0,-.129,.491),rubber);
            for(int d:{-1,1}){
                for(float y:{-.27f,.019f})tube(v(d*.303,y,.361),v(d*.303,y,.904),.024,ink);
                box(v(.452*d,.171,.25),v(.071,.412,.151),yellow,.021);
                disc(v(.484*d,.301,.241),X,.087,.054,ink);
                disc(v(.519*d,.301,.241),X,.048,.033,chrome);
            }
            at(v(0,.301,.239),scale(v(1,1,dim.y/dim.z)),[&]{
                disc(O,X,.142,.821,steel(0x827463,.55),34);
                for(int d:{-1,1})disc(X*.404*d,X,.108,.026,lemon,24);
            });
            soft(v(0,-.142,.905),v(.822,.406,.077),yellow,.054,.019);
            box(v(0,-.469,.367),v(.641,.046,.211),ink,.013);
            for(int i=-5;i<=5;i++)box(v(.053*i,-.493,.367),v(.017,.017,.191),chrome);
            blinker(v(.25,-.29,.954),amber);headlamps(.244,.064,.46,.05);
            break;
        }
        case Body::MixerCar:{
            cabin(.318,.191,.901,.283,.615,yellow);mask(.459,.32);
            for(int d:{-1,1}){
                plank(v(.243*d,-.421,.278),v(.281*d,-.38,.594),.082,.084,jade);
                plank(v(.243*d,.074,.278),v(.185*d,.066,.525),.079,.092,jade);
            }
            if(!detail)tube(v(0,-.389,.622),v(0,.131,.508),.326,ivory);
            tube(v(0,-.441,.641),v(0,-.441,.837),.089,jade,.221);
            box(v(0,-.438,.446),v(.31,.093,.141),jade,.021);
            plank(v(0,-.446,.451),v(.427,-.486,.337),.111,.069,chrome);
            markers(.277,-.464,.32);blinker(v(.201,.3,.838),amber);break;
        }
        case Body::Forklift:{
            soft(v(0,-.199,.269),v(.834,.549,.274),yellow,.067,.038);
            soft(v(0,-.337,.439),v(.81,.291,.238),lemon,.104,.037);
            soft(v(0,.121,.167),v(.701,.412,.119),ink,.041,.011);
            seat(v(0,-.074,.406),ink);
            for(int d:{-1,1}){
                for(float y:{-.219f,.092f})tube(v(d*.32,y,.341),v(d*.32,y,.805),.026,ink);
                box(v(.297*d,.263,.524),v(.063,.071,.906),ink,.011);
                box(v(.254*d,.304,.542),v(.024,.031,.861),chrome);
                box(v(.204*d,.352,.243),v(.074,.033,.327),chrome);
                box(v(.208*d,.443,.099),v(.106,.203,.038),chrome);
            }
            for(float h:{.184f,.371f,.881f})box(v(0,.268,h),v(.615,.079,.069),ink,.008);
            tube(v(0,.246,.261),v(0,.246,.888),.068,yellow,.043);
            soft(v(0,-.07,.809),v(.788,.417,.081),yellow,.062,.021);
            blinker(v(.287,-.221,.867),amber);markers(.261,-.461,.427);break;
        }
        case Body::Tractor:{
            soft(v(0,-.11,.232),v(.69,.641,.154),ink,.054,.019);
            soft(v(0,.198,.463),v(.627,.493,.367),leaf,.081,.037);
            soft(v(0,.187,.594),v(.661,.47,.034),yellow,.033,.011);
            soft(v(0,-.292,.361),v(.572,.308,.157),leaf,.051,.029);
            seat(v(0,-.211,.477),oak);
            for(int d:{-1,1}){
                soft(v(.398*d,-.268,.482),v(.271,.347,.063),leaf,.042,.019);
                tube(v(.284*d,-.321,.38),v(.284*d,-.321,.866),.021,ink);
                tube(v(.289*d,-.03,.482),v(.289*d,-.033,.866),.014,ink);
            }
            soft(v(0,-.18,.877),v(.786,.413,.092),leaf,.065,.021);
            box(v(0,.437,.454),v(.417,.041,.294),ink,.019);
            for(int j=-4;j<=4;j++)box(v(j*.04,.457,.437),v(.016,.018,.234),chrome);
            tube(v(-.208,.141,.612),v(-.208,.141,.893),.034,rubber,.053);
            disc(v(-.207,.141,.917),Z,.059,.044,ink);
            headlamps(.259,.418,.526,.069);markers(.203,-.462,.393);break;
        }
        case Body::Loco:{
            tube(v(0,-.181,.519),v(0,.37,.519),.242,jade,-1,27);
            for(int i=0;i<5;i++)loop(v(0,-.149+i*.119,.519),Y,.245,.017,gold);
            soft(v(0,-.297,.584),v(.868,.294,.511),ember,.039,.024);
            windowRun(.433,-.366,.131,2,.684,.102,.207,ivory);
            for(int d:{-1,1}){
                box(v(d*.193,-.443,.659),v(.308,.041,.229),glass,.019);
                tube(v(d*.253,-.111,.542),v(d*.256,.364,.542),.023,gold);
                tube(v(d*.349,-.112,.308),v(d*.349,.37,.308),.048,red);
                tube(v(d*.47,-.328,.181),v(d*.47,.299,.181),.023,red);
            }
            soft(v(0,-.307,.866),v(1.009,.372,.091),blue,.056,.024);
            disc(v(0,.372,.519),Y,.238,.057,ink);
            loop(v(0,.41,.519),Y,.196,.026,gold);
            disc(v(0,.41,.519),Y,.136,.043,red);
            disc(v(0,.44,.519),Y,.093,.027,sun);
            m.spin(v(0,.238,.683),{{.107,0},{.093,.127},{.177,.257},{.181,.305},{.143,.305},{.108,.168}},ink,21);
            loop(v(0,.238,.989),Z,.159,.022,gold);
            disc(v(0,.238,.888),Z,.117,.034,rubber);
            disc(v(0,.001,.778),Z,.114,.096,gold);
            ball(v(0,.001,.833),v(.114,.114,.064),gold,15);
            for(int i=-4;i<=4;i++)plank(v(.09*i,.384,.342),v(.113*i,.499,.129),.051,.041,ember);
            headlamps(.306,.42,.357,.059);markers(.281,-.457,.403);break;
        }
        default:break;
    }
}
}
