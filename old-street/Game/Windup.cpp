#include "Craft.hpp"
namespace alley {
namespace {
struct Watch {
    float nose,gap,width;
    int shell,accent;
    float axle;
};
constexpr Watch finish[]={
    {.341,.318,.253,0xe96625,0xffcc50,.194}, // mouse
    {.294,.361,.237,0xfff6db,0xe94a35,0},
    {.374,.33,.212,0x188578,0xf9aa1f,.252},
    {.336,.374,.259,0xc43928,0x203537,.241},
    {.297,.529,.264,0xffedca,0xcd402b,0},
    {.34,.222,.326,0x137499,0xec4e37,.278},
    {.332,.435,.317,0x9a4829,0x49a797,.212},
    {.326,.406,.308,0xe98422,0x12605a,0},
    {.371,.231,.342,0xb92424,0xf0c144,.276},
    {.327,.411,.311,0xca3424,0x429588,0},
    {.34,.243,.234,0x439a96,0xee5436,.195},
    {.348,.381,.33,0xb7281a,0xf2be38,.25}
};
static_assert(std::size(finish)==toyCount);
const Watch& spec(Body form){return finish[int(form)-int(Body::WindMouse)];}
}
void Models::buildWindup(Body b){
    if(clockWheel<0)clockWheel=model([&]{
        rod(-X*.29,X*.29,1,tire(0x382d29),22,-1,true);
        for(int k:{-1,1}){
            ring(X*k*.26,X,.84,.155,tire(0x402c23),22,6);
            rod(X*k*.17,X*k*.31,.756,lacquer(0xc1301f),21,-1,true);
            ring(X*k*.33,X,.63,.074,brass(),22,6);
            for(int j=0;j<6;j++)at(rx(j*tau/6),[&]{
                block(v(.342*k,0,.39),v(.068,.13,.54),paint(0xfdd080),.022);
            });
            rod(X*k*.29,X*k*.46,.231,brass(),14,.146,true);
        }
    });
    V dim=propSize(b);
    Rig& frame=rig[int(b)];
    frame.length=dim.y;frame.height=dim.z/dim.y;
    auto piece=[&](int index){return model([&]{Craft{*this,b,true}.clockwork(index);});};
    frame.base=piece(0);frame.lid=piece(1);frame.chin=piece(2);frame.extra=piece(3);
    frame.farID=model([&]{at(scale(dim),[&]{for(int j=0;j<3;j++)Craft{*this,b,false}.clockwork(j);});});
    objectID[int(exhibit(b))]=distantID[int(exhibit(b))]=frame.farID;
}
void Models::drawWindup(Draws& l,Body b,M root,float bite,float turn,float spin,float t,bool alive)const{
    auto& r=rig[int(b)];auto w=spec(b);V d=propSize(b);
    float act=alive?1.f:.63f;
    float gear=t*(alive?6.76f:4.05f);
    float spring=b==Body::Hopper?.094*sinf(gear*1.91f):.0;
    float jaw=act*(.014f*sinf(gear)+bite*.22f);
    M lower=root*scale(d);
    M head=root*trans(v(0,-.093*d.y,(w.gap+spring)*d.z))*rx(jaw)*trans(v(0,.093*d.y,-w.gap*d.z))*scale(d);
    V base=v(0,(w.nose-.212f)*d.y,w.gap*d.z);
    l.add(r.base,lower);
    l.add(r.lid,head);
    l.add(r.chin,root*trans(base)*rx(-bite*.41f-.023f)*trans(-base)*scale(d));
    if(w.axle>0)for(float side:{-1.f,1.f})for(float axle:{-1.f,1.f}){
        float h=std::min(.163f*d.z,.116f*d.y);
        float width=b==Body::ParaBird?.25f:.395f;
        M a=root*trans(v(width*side*d.x,axle*w.axle*d.y,h))*rz(axle>0?-turn:0);
        l.add(clockWheel,a*rx(-spin)*scale(h));
    }
    auto hinge=[](V p,M x){return trans(p)*x*trans(-p);};
    switch(b){
        case Body::WindMouse:{
            // The axle rocks the bow once per four turns. As the jaw loads up,
            // the stem seats in its bushing and the side play disappears.
            float cam=spin*.25f,load=smooth(.035f,.94f,bite);
            float stroke=sinf(cam),rock=.51f*stroke-.065f*sinf(2*cam)-.395f*load;
            float lean=-.138f*stroke*(1-load);
            V socket=v(0,-.239,.787);
            // Tip the entire rigid key in physical space about the fixed ferrule.
            M key=trans(socket)*scale(v(1,d.x/d.y,d.x/d.z))*ry(lean)*rz(rock)*
                  scale(v(1,1,d.z/d.x))*trans(-socket-Z*(.021f*load));
            l.add(r.extra,head*key);
            break;
        }
        case Body::TinBug:{
            // The axle cam parts the covers a little on each second turn.
            // Biting trips both catches and lifts their trailing edges.
            float cam=.5f-.5f*cosf(.5f*spin),load=smooth(.015f,.94f,bite);
            float open=.028f+.112f*cam+.124f*load;
            M flap=rx(-.038f*cam-.166f*load);
            for(int s:{-1,1}){
                V pin=v(.158f*s,.16f,.686f);
                M release=scale(1.f/d)*rz(s*open)*flap*scale(d);
                l.add(r.extra,head*hinge(pin,release)*scale(v(s,1,1)));
            }
            break;
        }
        case Body::Hopper:
            for(int s:{-1,1})l.add(r.extra,head*hinge(v(.136*s,.027,.683),rx(.112f+.118f*cosf(gear*1.91f))*ry(s*(.151f+.073f*sinf(gear))))*scale(v(s,1,1)));
            break;
        case Body::HatCat:l.add(r.extra,lower*hinge(v(.324,.058,.282),rx(-.45f+.482f*sinf(gear))));break;
        case Body::TapeSnail:{
            // Take up tape over the top. The reel has its own round section,
            // independent of the longer, narrower stamping underneath.
            float take=.427f*spin+.91f*smooth(.015f,.94f,bite);
            l.add(r.extra,root*trans(v(0,-.165f,.583f)*d)*rx(take)*scale(d.z));
            break;
        }
        case Body::Cuckoo:l.add(r.extra,head*trans(Y*(.074f*sin(gear))));break;
        case Body::SailCart:l.add(r.extra,head*hinge(v(0,.01,.771),ry(gear*1.9f)));break;
        case Body::Drummer:
            for(int s:{-1,1})l.add(r.extra,lower*hinge(v(s*.395,.042,.266),rx(.438f*s*sinf(gear*2.31f)))*scale(v(s,1,1)));
            break;
        case Body::ParaBird:l.add(r.extra,head*hinge(v(0,0,.906),rz(gear*2.57f)));break;
        case Body::Skates:l.add(r.extra,head*hinge(v(0,-.292,.705),rz(gear)));break;
        case Body::TinTiger:l.add(r.extra,lower*hinge(v(0,-.341,.266),ry(sinf(gear)*.49f)));break;
        case Body::LionTrain:l.add(r.extra,head*hinge(v(0,.167,.846),ry(sinf(gear*1.56f)*.62f)));break;
        default:break;
    }
}
void Craft::clockwork(int part){
    auto w=spec(b);
    Mat shell=lacquer(w.shell,.37),accent=lacquer(w.accent,.46),honey=lacquer(0xf39a25),
        midnight=tint(0x222937),rose=tint(0xef856d),mint=lacquer(0x42947d);
    bool wagon=b==Body::LionTrain||b==Body::Cuckoo,pet=b==Body::HatCat||b==Body::TinTiger;
    if(part==2){
        float y=w.nose,z=w.gap;
        ball(v(0,y-.01,z-.043),v(w.width,.133,.062),pet?ivory:shell);
        ball(v(0,y,z-.003),v(w.width*.91,.123,.024),tint(0x702520),14);
        ball(v(0,y+.037,z+.016),v(w.width*.56,.065,.013),rose,12);
        for(int s:{-1,1}){
            float x=w.width*.71*s;
            tube(v(x,y+.061,z),v(x*.94,y+.075,z+(pet?.06:.081)),pet?.029:.039,ivory,.009,8);
        }
        return;
    }
    if(part==0){
        // Enamel lower lip and dark bellows anchored behind the bite. Keep a continuous profile even at full gape.
        ball(v(0,w.nose-.103,w.gap-.023),v(w.width*.93,.124,.09),tint(0x702627),14);
        ball(v(0,w.nose-.157,w.gap-.043),v(w.width*1.043,.143,.099),shell,14);
        if(b==Body::TinBug||b==Body::WindMouse){
            ball(v(0,.019,.333),v(.36,.325,.108),b==Body::TinBug?midnight:honey);
            soft(v(0,.05,.261),v(.663,.517,.061),ivory,.1,.024);
        }
        if(w.axle>0){
            bool mouse=detail&&b==Body::WindMouse;
            soft(v(0,-.014,.206),v(b==Body::ParaBird?.446:.718,.736,.126),mouse?steel(0x503834,.47):gold,.101,.02);
            soft(v(0,-.013,.243),v(b==Body::ParaBird?.465:.763,.729,.108),mouse?lacquer(0x21645c,.41):accent,.081,.018);
            if(mouse){
                // ring(..., X) sweeps towards -Z, so flip the half arc over the tyre.
                V d=propSize(b);
                for(int side:{-1,1})at(v(.395*side,-w.axle,.163),rx(pi)*scale(v(3.3,d.z/d.y,1)),[&]{
                    m.ring(O,X,.183,.013,brass(0xc98c46),12,5,pi);
                });
                box(v(0,-.376,.207),v(.527,.017,.024),gold,.006);
            }
            if(detail)for(int k:{-1,1}){
                float radius=b==Body::ParaBird?.25f:.394f;
                tube(v(-radius,k*w.axle,.152),v(radius,k*w.axle,.152),.043,chrome);
            }
        }else for(int s:{-1,1}){
            ball(v(.213*s,.109,.086),v(.18,.23,.086),pet?ivory:accent);
            ball(v(.21*s,-.198,.101),v(.186,.191,.104),shell);
        }
        if(b==Body::Hopper){
            disc(Z*.164,Z,.317,.096,mint);
            // The rear is visible for most of the chase. Leave the spring exposed around a little cotton tail.
            V tail=v(0,-.296,.206);
            ball(tail,v(.115,.104,.112),white,18);
            if(detail)for(int i=0;i<9;i++){
                V tip=tail+v(.081*cos(i*tau/9),-.021,.083*sin(i*tau/9));
                marble(tip,.047,white);
            }
            for(int j=0;j<(detail?58:22);j++){
                auto pt=[&](float a){float u=a/(detail?58:22);return heading(u*23.56)*.19f+Z*(.178+u*.162);};
                tube(pt(j),pt(j+1),.032,gold,-1,6);
            }
        }else if(pet||b==Body::Drummer){
            ball(v(0,-.035,.264),v(.387,.409,.251),shell);
            ball(v(0,.24,.26),v(.232,.146,.164),ivory);
            loop(v(0,-.009,.407),Z,.316,.035,accent);
            marble(v(0,.353,.329),.081,gold);
            if(b==Body::HatCat){
                // A curved calico tail with three bands, kept clear of the waving paw.
                for(int k=0;k<13;k++){
                    auto tip=[](float k){return v(.139f+.139f*sinf(k*.387f),-.386f-.061f*sinf(k*.227f),.224f+.024f*k-.081f*cosf(k*.39f));};
                    tube(tip(k),tip(k+1),.058f,k<4?honey:k<6?ivory:k<10?midnight:honey,-1,8);
                }
                marble(v(.007,-.4,.512),.063,honey);
                ball(v(-.188,-.361,.222),v(.141,.054,.104),honey,15);
            }
        }else if(b==Body::TapeSnail){
            ball(v(0,.004,.23),v(.39,.474,.164),shell);
            ball(v(0,.322,.347),v(.275,.157,.182),accent);
            if(detail){
                // Cradle around the lower arc, with a feed roller at the mouth.
                for(int s:{-1,1}){
                    V a=v(s*.184f,-.307,.283),q=v(s*.184f,-.172,.383);
                    V c=v(s*.184f,.043,.326);
                    m.tri(a,c,q,mint,X*s);
                    tube(a,q,.024,gold,-1,8);
                    tube(q,c,.024,gold,-1,8);
                }
                V p=v(0,.128,.401),x=X*.232f;
                tube(p-x,p+x,.036,ink,-1,10);
                for(int s:{-1,1})tube(p+x*s,p+x*(1.12f*s),.044,gold,.032,10);
            }
        }else if(wagon){
            soft(v(0,-.059,.295),v(.791,.731,.162),shell,.058,.022);
            if(b==Body::LionTrain)for(int s:{-1,1})tube(v(.423*s,-.251,.201),v(.423*s,.248,.201),.032,gold);
        }
        return;
    }
    if(part==3){
        switch(b){
            case Body::WindMouse:{
                V k=v(0,-.239,.88);
                tube(k-Z*.158,k+Z*.079,.031,brass(0xeeb65f));
                disc(k-Z*.042,Z,.048,.025,red,14);
                for(int s:{-1,1})at(k+v(.119*s,0,.072),rx(pi*.5f),[&]{
                    // Dark bore, chamfered brass faces, and a flat edge like a stamped key.
                    m.spin(O,{{.118,-.012},{.118,.012}},brass(0xae6835),20);
                    m.spin(O,{{.118,.012},{.110,.024},{.077,.024},{.070,.014}},gold,20);
                    m.spin(O,{{.070,.014},{.070,-.014}},steel(0x744021,.49),20);
                    m.spin(O,{{.070,-.014},{.077,-.024},{.110,-.024},{.118,-.012}},gold,20);
                });
                break;
            }
            case Body::Hopper:{
                V p=v(.146,.022,.82);
                ball(p,v(.116,.099,.229),ivory);
                ball(p+Y*.069,v(.069,.041,.185),rose);
                loop(p-Z*.087,Z,.105,.012,gold);
                if(detail){
                    for(int i=0;i<9;i++){
                        float z=(i-4)*.034f;
                        float y=-.098f*sqrtf(1-z*z/(.229f*.229f));
                        V stitch=p+v(.008,y,z);
                        tube(stitch-v(.011,0,.007),stitch+v(.011,0,.007),.0036,rose,-1,5);
                    }
                    ball(p+v(.004,-.052,.177),v(.066,.033,.045),rose,12);
                }
                break;
            }
            case Body::TapeSnail:{
                // Local unit is the height of the toy. The core stays open
                // across the whole width. A folded red pull tab travels with it.
                Mat film(0xe5a03d,Glaze,.14,.37,.11),kraft(0x84502d,Chalk);
                auto rim=[](int i,float r){
                    float a=tau*(i%36)/36.f;
                    return v(0,-r*cosf(a),-r*sinf(a));
                };
                V end=X*.108f;
                for(int i=0;i<36;i++){
                    V a=rim(i,.381f),q=rim(i+1,.381f);
                    m.quad(a-end,q-end,q+end,a+end,i<4?red:film);
                }
                V a=rim(4,.381f),tip=rim(5,.391f);
                m.quad(a-end,tip-end,tip+end,a+end,red);
                at(O,ry(pi*.5f),[&]{m.spin(O,{{.168,.129},{.168,-.129}},kraft,36);});
                for(int s:{-1,1}){
                    at(O,ry(s*pi*.5f),[&]{
                        m.spin(O,{{.381,.108},{.374,.119},{.35,.120}},ivory,36);
                        m.spin(O,{{.221,.120},{.208,.129},{.168,.129}},ivory,36);
                    });
                    V p=X*(.120f*s);
                    for(int i=0;i<36;i++)
                        m.quad(p+rim(i,.35f),p+rim(i+1,.35f),p+rim(i+1,.221f),p+rim(i,.221f),i<4?red:film,X*s);
                }
                break;
            }
            case Body::TinBug:{
                V c=v(.213,-.089,.674),r=v(.177,.341,.276);
                ball(c,r,shell,20);
                at(c,scale(v(r.x,r.y,.161)),[&]{m.ring(O,Z,1,.047,ivory,20,5);});
                // Three spots sit against each curved cover. One faces aft.
                auto spot=[&](V radial,float radius){
                    V d=unit(radial),n=unit(d/r);
                    at(c+r*d,along(-n,n),[&]{ball(O,v(radius,radius,.026),ink,12);});
                };
                spot(v(0,-.779,.628),.085f);
                spot(v(.845,-.081,.527),.078f);
                spot(v(-.1,.395,.917),.074f);
                break;
            }
            case Body::HatCat:{
                ball(v(.34,.134,.41),v(.132,.122,.226),ivory);
                disc(v(.34,.134,.437),Z,.138,.039,red);
                ball(v(.34,.126,.579),v(.163,.115,.111),ivory);
                for(int j=-1;j<2;j++)marble(v(.34+.066*j,.223,.603),.028,rose);
                break;
            }
            case Body::SailCart:{
                V p=v(0,.01,.771);
                for(int j=0;j<6;j++)at(p,ry(tau*j/6),[&]{
                    Mat tint=j%3==0?red:j%3==1?ivory:jade;
                    m.tri(O,v(.227,-.058,.232),v(-.069,.014,.257),tint);
                    m.tri(O,v(.227,-.058,.232),v(.198,.042,.039),yellow);
                });
                marble(p+Y*.071,.061,gold);
                break;
            }
            case Body::Cuckoo:{
                V p=v(0,.42,.686);
                ball(p,v(.124,.127,.113),yellow);
                eyes(.061,.512,.729,.037);
                tube(p+Y*.077,p+Y*.206,.061,red,.004);
                for(int s:{-1,1})ball(p+X*.117*s,v(.044,.075,.061),red);
                break;
            }
            case Body::TinTiger:{
                for(int j=0;j<6;j++)tube(v(0,-.35-.017*j,.26+.058*j),v(0,-.367-.017*j,.318+.058*j),.048,j%2?accent:honey);
                marble(v(0,-.46,.61),.078,red);
                break;
            }
            case Body::Skates:{
                V p=v(0,-.292,.92);
                tube(p-Z*.16,p+Z*.067,.029,gold);
                for(int s:{-1,1})loop(p+X*.1*s,Y,.099,.029,gold);
                break;
            }
            case Body::Drummer:{
                V a=v(.389,.061,.249),q=v(.441,.378,.489);
                tube(a,q,.031,oak);marble(q,.069,accent);
                marble(a,.051,gold);break;
            }
            case Body::ParaBird:{
                disc(Z*.91,Z,.091,.081,red);
                for(int s:{-1,1})at(O,rz(s==1?0:pi),[&]{
                    ball(v(.25,0,.91),v(.262,.071,.021),ivory);
                    ball(v(.423,0,.916),v(.082,.049,.017),red);
                });
                break;
            }
            case Body::LionTrain:{
                V p=v(0,.167,.88);
                tube(p-Z*.034,p+Z*.11,.043,gold);marble(p+Z*.11,.086,red);
                for(int i=0;i<7;i++)marble(p+Z*.109+heading(tau*i/7)*.076f,.039,honey);
                break;
            }
            default:break;
        }
        return;
    }
    ball(v(0,w.nose-.032,w.gap+.059),v(w.width*.981,.129,.073),pet?ivory:shell,15);
    if(detail&&b!=Body::SailCart&&b!=Body::Skates){
        for(int d:{-1,1}){
            float x=w.width*.61*d;
            tube(v(x,w.nose+.04,w.gap+.043),v(x,w.nose+.06,w.gap+.002),.026,ivory,.014,8);
        }
    }
    // Form-specific moving upper body. The pivot is in metres so a tall head hinges like a rigid part.
    switch(b){
        case Body::WindMouse:{
            V back=v(0,-.096,.49);
            ball(back,v(.371,.356,.273),shell,detail?24:28);
            ball(v(0,.209,.516),v(.322,.242,.208),honey,detail?20:24);
            ball(v(0,.378,.454),v(.245,.1,.12),ivory);
            ball(v(0,.468,.496),v(.081,.058,.068),ink,15);
            eyes(.153,.345,.607,.077,.22);
            for(int d:{-1,1}){
                V ear=v(.274*d,.025,.699);
                ball(ear,v(.198,.076,.212),shell,18);
                ball(ear+Y*.044,v(.155,.06,.162),rose);
                loop(ear+Y*.033,Y,.193,.012,gold,detail?20:26);
                if(detail)at(ear,rx(pi*.5f)*scale(v(1,.212f/.198f,1)),[&]{
                    m.spin(O,{{.174,.032},{.169,.048},{.152,.057},{.142,.05}},brass(0xb36b38),18);
                });
                for(int k=0;k<3;k++)tube(v(.197*d,.426,.466),v(.4*d,.448,.464+.04*(k-1)),.005,ivory,-1,5);
                if(!detail)for(int k=0;k<3;k++)marble(v(.363*d,-.14+.09*k,.484),.023,gold);
            }
            if(detail){
                // Crimped lower half of the tin shell and an ivory rolled seam.
                at(back,scale(v(1,.356f/.371f,1)),[&]{
                    m.spin(O,{{.240,-.209},{.296,-.174},{.324,-.149},{.352,-.109}},lacquer(0xa5391c,.42),24);
                    m.spin(O,{{.352,-.109},{.366,-.084},{.368,-.073}},ivory,24);
                    m.spin(O,{{.368,-.073},{.370,-.064},{.354,-.058}},brass(0x94572f),24);
                });
                // Stationary bushing on the moving shell, independent of the key.
                disc(v(0,-.239,.743),Z,.105,.062,ink,16);
                disc(v(0,-.239,.769),Z,.084,.036,gold,16);
                disc(v(0,-.239,.787),Z,.052,.015,midnight,14);
                tube(v(0,-.431,.446),v(0,-.458,.432),.056,ink,.051,12);
                tube(v(0,-.456,.433),v(0,-.468,.427),.044,gold,.033,12);
                // One bent wire, seated in the sleeve. Its return ends beside
                // the orange back so the ivory rim can track the closing jaw.
                V dim=propSize(b),start=v(0,-.462,.430),tip=v(.254,-.530,.682);
                V radius=(tip-start)*dim*.5f,x=unit(radius);
                V axis=unit(crossp(x,v(.57,-.55,-.61)));
                at((start+tip)*.5f,scale(1.f/dim)*basis(x,axis,crossp(x,axis)),[&]{
                    m.ring(O,-Y,len(radius),.002f,gold,10,6,pi);
                });
                at(tip,scale(1.f/dim)*rx(pi*.5f),[&]{
                    m.spin(O,{{0,-.0045},{.0066,-.002},{.0066,.001},{.0045,.003}},ivory,8);
                    m.spin(O,{{.0045,.003},{0,.0045}},red,8);
                });
            }
            break;
        }
        case Body::Hopper:{
            ball(v(0,.055,.516),v(.396,.361,.207),ivory,22);
            eyes(.154,.371,.565,.061);
            for(int d:{-1,1}){
                ball(v(.235*d,.318,.467),v(.086,.046,.043),rose);
                ball(v(.074*d,.367,.464),v(.109,.071,.052),white);
                ball(v(.201*d,.031,.337),v(.162,.082,.059),red);
            }
            // Fabric bow attached to the back of the head, with a tiny brass winding button.
            for(int d:{-1,1})at(v(.094*d,-.229,.409),ry(-d*.32f),[&]{
                ball(O,v(.117,.052,.071),red,16);
                ball(v(.064*d,-.042,0),v(.033,.014,.042),tint(0xea6032),12);
                tube(v(.007*d,-.006,.006),v(.134*d,-.021,-.163),.039,red,.047,8);
                marble(v(.126*d,-.053,-.151),.018,gold);
            });
            marble(v(0,-.26,.422),.057,gold);
            disc(v(0,-.315,.422),Y,.021,.014,jade,12);
            marble(v(0,.436,.506),.046,red);
            soft(v(0,.411,.414),v(.081,.042,.069),white,.019);
            break;
        }
        case Body::TapeSnail:{
            ball(v(0,.296,.442),v(.277,.141,.122),shell);
            for(int s:{-1,1}){
                tube(v(.135*s,.281,.468),v(.173*s,.334,.671),.026,gold);
                marble(v(.173*s,.334,.671),.087,ivory);
            }
            eyes(.173,.378,.667,.061);
            break;
        }
        case Body::TinBug:{
            ball(v(0,-.092,.501),v(.409,.361,.236),midnight);
            ball(v(0,.225,.549),v(.303,.236,.227),midnight);
            if(detail){
                // A fixed seventh spot over the cross shaft. The moving shells
                // uncover the stepped brass spring behind it as the jaw opens.
                V pin=v(0,.16,.686);
                tube(pin-X*.178f,pin+X*.178f,.052,gold,-1,10);
                ball(v(0,.174,.807),v(.122,.118,.125),shell,16);
                ball(v(0,.174,.929),v(.081,.073,.027),ink,12);
                for(int j=0;j<4;j++){
                    V p=v(0,-.286f+.078f*j,.7f+.033f*j-.006f*j*j);
                    tube(p-X*.105f,p+X*.105f,.027,j==0?ivory:gold,-1,8);
                }
            }
            eyes(.146,.409,.656,.083);
            for(int s:{-1,1}){
                tube(v(.109*s,.237,.666),v(.201*s,.239,.915),.012,ink);
                marble(v(.201*s,.239,.915),.054,honey);
            }
            break;
        }
        case Body::HatCat:case Body::TinTiger:{
            bool tiger=b==Body::TinTiger;
            Mat fabric=tiger?cloth(0xdf6326):ivory;
            float y=tiger?.176:.111,z=tiger?.612:.663;
            ball(v(0,y,z),v(.425,.306,.254),fabric,24);
            for(int s:{-1,1}){
                V ear=v(.252*s,y-.052,z+.176);
                if(tiger){
                    ball(ear,v(.158,.11,.14),accent);
                    ball(ear+Y*.073,v(.123,.059,.11),yellow);
                    for(int k=0;k<3;k++){
                        tube(v((.354+.018*k)*s,y+.122,z+.082-.06*k),v(.259*s,y+.244,z+.076-.04*k),.026,ink,.012);
                        tube(v(-.092,y+.29-.004*k,z+.143+.041*k),v(.092,y+.29-.004*k,z+.143+.041*k),.018,ink);
                    }
                }else{
                    tube(ear-Z*.058,ear+Z*.161+X*.081*s,.139,fabric,.011,11);
                    tube(ear+Y*.081-Z*.029,ear+Y*.026+Z*.115+X*.069*s,.074,rose,.014,9);
                    if(s<0)ball(ear-X*.021,v(.142,.139,.108),honey);
                }
                ball(v(.092*s,y+.265,z-.07),v(.137,.077,.069),white);
                for(int j:{-1,1})tube(v(.185*s,y+.281,z-.062),v(.36*s,y+.298,z-.058+.041*j),.008,ink,-1,6);
            }
            eyes(.157,y+.261,z+.042,tiger?.089:.062);
            marble(v(0,y+.341,z-.027),.043,tiger?ink:rose);
            if(tiger)tube(v(0,y+.305,z+.119),v(0,y+.281,z+.237),.019,ink);
            else{
                ball(v(-.167,y-.221,z+.078),v(.142,.077,.093),honey);
                ball(v(.197,y-.209,z+.054),v(.146,.072,.116),midnight);
                ball(v(.095,y-.242,z+.13),v(.089,.053,.075),midnight);
                loop(v(0,-.029,.471),Z,.311,.025,red);
            }
            break;
        }
        case Body::SailCart:{
            ball(v(0,.054,.257),v(.453,.413,.104),shell);
            tube(v(0,-.043,.32),v(0,-.043,.791),.022,oak);
            for(int s:{-1,1}){
                m.tri(v(0,-.045,.386),v(.362*s,-.054,.418),v(0,-.058,.729),s==1?accent:ivory);
                tube(v(.362*s,-.041,.418),v(0,-.045,.386),.012,gold);
            }
            eyes(.141,.371,.326,.066);
            break;
        }
        case Body::Cuckoo:{
            soft(v(0,-.019,.524),v(.756,.644,.466),oak,.058,.023);
            for(int s:{-1,1})at(v(.226*s,-.032,.819),ry(.538f*s),[&]{
                box(O,v(.551,.793,.051),accent,.011);
                box(Y*.353,v(.559,.097,.09),red,.019);
                for(int i=-2;i<=2;i++)box(X*.11*i+Z*.033,v(.019,.768,.024),gold);
            });
            soft(v(0,.321,.663),v(.271,.061,.246),ink,.105,.008);
            for(int s:{-1,1})soft(v(.221*s,.346,.65),v(.109,.058,.24),mint);
            eyes(.138,.333,.523,.063);
            break;
        }
        case Body::Skates:{
            ball(v(0,.057,.393),v(.407,.421,.191),shell);
            soft(v(0,-.14,.563),v(.681,.41,.48),shell,.137,.038);
            soft(v(0,-.149,.793),v(.747,.477,.151),accent,.143,.04);
            soft(v(0,-.14,.869),v(.607,.351,.043),ink,.115,.011);
            tube(v(-.376,-.281,.57),v(.376,-.281,.57),.131,accent);
            for(int d:{-1,1}){disc(v(.352*d,-.191,.576),X,.145,.043,ivory);marble(v(.39*d,-.191,.576),.082,red);}
            for(int j=0;j<4;j++){
                float y=.249-.045*j,z=.552+j*.044f;
                for(int s:{-1,1}){
                    V a=v(.201*s,y,z),b=v(-.2*s,y-.047,z+.048);
                    marble(a,.042,gold);
                    tube(a,b,.019,ivory);
                }
            }
            eyes(.171,.413,.421,.076);
            break;
        }
        case Body::Drummer:{
            V center=v(0,.013,.554);
            disc(center,Y,.423,.611,red,34);
            for(int s:{-1,1}){
                disc(center+Y*.315*s,Y,.404,.071,ivory);
                loop(center+Y*.357*s,Y,.416,.031,gold,30);
                for(int i=0;i<16;i++){
                    float a=tau*i/16;
                    marble(center+v(cosf(a)*.397,.379*s,sinf(a)*.397),.026,accent);
                }
            }
            for(int i=0;i<12;i++){
                float a=i*tau/12,u=(i+1)*tau/12;
                tube(center+v(.426*cos(a),-.26,.426*sin(a)),center+v(.426*cos(u),.26,.426*sin(u)),.022,ivory);
            }
            eyes(.16,.384,.629,.078);
            break;
        }
        case Body::ParaBird:{
            ball(v(0,.127,.404),v(.287,.345,.193),shell);
            tube(v(0,.121,.39),v(0,-.51,.469),.121,gold,.034);
            ball(v(0,-.445,.452),v(.174,.041,.043),accent);
            ball(v(0,.081,.54),v(.193,.195,.153),glass);
            tube(Z*.564,Z*.906,.024,gold);
            disc(Z*.761,Z,.046,.097,accent);
            eyes(.126,.425,.474,.061);
            for(int s:{-1,1})ball(v(.266*s,.059,.391),v(.132,.258,.053),ivory);
            break;
        }
        case Body::LionTrain:{
            soft(v(0,-.182,.444),v(.749,.388,.41),red,.059,.022);
            for(int s:{-1,1}){
                soft(v(.373*s,-.18,.492),v(.045,.228,.163),glass,.022,.013);
                tube(v(.406*s,-.14,.24),v(.406*s,-.14,.674),.018,gold);
                loop(v(.182*s,.309,.651),Y,.157,.058,ivory);
                ball(v(.182*s,.323,.65),v(.147,.063,.131),red);
                for(int j=0;j<6;j++){
                    float a=j*pi/5;
                    marble(v(.18*s+.134*cos(a),.374,.647+.128*sin(a)),.043,honey);
                }
            }
            soft(v(0,-.19,.661),v(.846,.456,.092),mint,.093,.028);
            ball(v(0,.162,.564),v(.425,.203,.25),shell);
            tube(v(0,.142,.647),v(0,.128,.819),.143,mint,.071);
            disc(v(0,.13,.801),Z,.113,.087,gold);
            ball(v(0,.381,.529),v(.191,.096,.087),gold);
            eyes(.182,.392,.652,.104);
            for(int j:{-1,1})marble(v(.084*j,.464,.551),.042,ink);
            break;
        }
        default:break;
    }
}
}
