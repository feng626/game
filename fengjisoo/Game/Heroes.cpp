#include "Models.hpp"
namespace alley {
static const Mat red=lacquer(0xa62a1d,.448f), amber=lacquer(0xf0af33), ivory=lacquer(0xeed4a0,.44f),
    pale=Mat(0xffdc85,BoltPaint,.32f,.42f,.15f), rust=steel(0x78402b,.63f),
    chrome=steel(0xd8d0bb,.24f),dark=steel(0x47403c,.39f),rubber=tire(0x211d1c);
void Models::streak(V p,V dir,V side,Mat face){
    const auto P=[=](float x,float y){return p+dir*x+side*y;};
    V a=P(-.5f,-.13f), b=P(.044f,.205f),c=P(-.006f,.019f),
      d=P(.5f,.147f),e=P(-.10f,-.206f),f=P(-.035f,-.042f);
    V n=unit(crossp(dir,side));
    tri(a,b,f,face,n);tri(f,b,c,face,n);tri(f,c,e,face,n);tri(e,c,d,face,n);
}
void Models::bolts(V p,float s,Mat face){
    cyl(p,s,.29f*s,face,12,s*.1f);
    block(p+Z*s*.155f,v(1.4f*s,s*.16f,s*.031f),dark);
}
void Models::buildHeroes(){
    // Pressed, ivory-coloured blades. Offset the front rows fore and aft,
    // and the cheek rows across the case, so the edges can pass on the snap.
    auto caseTeeth=[&](bool upper){
        const auto bone=Mat(0xfff3d6,Glaze,.117f,.368f,.035f).edge(220.f/255.f);
        const V lift=upper?-Z:Z;
        const float base=upper?.03255f:.03105f;
        auto blade=[&](V p,V out,float height,float breadth){
            V acrossRow=crossp(out,lift);
            const V2 rim[]={{-.76f,-1},{.76f,-1},{1,0},{.76f,1},{-.76f,1},{-1,0}};
            uint32_t first=uint32_t(vertices.size());
            auto course=[&](float t,float span,float depth,float tilt,float ao){
                for(V2 a:rim){
                    V q=p+acrossRow*(a.x*span)+out*(a.y*depth)+lift*(t*height);
                    V n=unit(acrossRow*(a.x*(a.y==0?1.f:.36f))+out*a.y+lift*tilt);
                    vertex(q,n,flat(q,out),bone,ao);
                }
            };
            // Broad cutting flats catch the light. Leave shadow between the
            // rolled shoulders, even looking along a nearly shut lid.
            course(0,.0052f*breadth,.0023f,.04f,.47f);
            course(.69f,.00493f*breadth,.00198f,.22f,.98f);
            course(1,.00438f*breadth,.00097f,1.27f,1);
            for(uint32_t i=0;i<12;i++){
                uint32_t j=i%6==5?i-5:i+1;
                quadI(first+i,first+j,first+j+6,first+i+6);
            }
            for(uint32_t i=1;i<5;i++)triI(first+12,first+12+i,first+13+i);
        };
        const int count=upper?6:5;
        for(int j=0;j<count;j++){
            float x=(j-.5f*(count-1))*.014f;
            float y=(upper?.1074f:.114f)-fabsf(x)*.060f;
            float cheek=fabsf(x)/.035f;
            blade(v(x,y,base),Y,(upper?.01128f:.01086f)-.00126f*cheek,1.16f-.17f*cheek);
        }
        for(int side:{-1,1})for(int i=0;i<4;i++){
            float y=(upper?.046f:.052f)+i*.0146f;
            // Staggered cheek rows slip past one another at closure.
            blade(v(side*(upper?.0452f:.0393f),y,base),X*side,.00863f+i*.00057f,1.07f+.035f*i);
        }
    };
    auto outline=[](V p,V2 size,float radius,int steps,auto emit){
        for(int corner=0;corner<4;corner++){
            V center=p+v((corner==0||corner==3?1:-1)*(.5f*size.x-radius),
                         (corner<2?1:-1)*(.5f*size.y-radius));
            for(int k=0;k<=steps;k++){
                V out=across(-(corner+float(k)/steps)*pi*.5f);
                emit(center+out*radius,out);
            }
        }
    };
    // Trace one fold of a stamped rim. Each profile point is (inset, height).
    // Open centres leave room for recessed glass and avoid stacking closed shells.
    auto fold=[&](V p,V2 size,float radius,int steps,V2 a,V2 b,Mat mat){
        const uint32_t first=uint32_t(vertices.size());
        outline(p,size,radius,steps,[&](V edge,V out){
            V normal=unit(out*(b.y-a.y)+Z*(b.x-a.x));
            V q=edge-out*a.x+Z*a.y,r=edge-out*b.x+Z*b.y;
            uint32_t i=vertex(q,normal,flat(q,Z),mat);
            vertex(r,normal,flat(r,Z),mat);
            if(i!=first)quadI(i-2,i,i+1,i-1);
        });
        uint32_t last=uint32_t(vertices.size())-2;
        quadI(last,first,first+1,last+1);
    };
    // A second thin coat on the case. Keep the shell's curvature map, but
    // let brass show through at worn corners instead of along every bevel.
    auto caseSkin=[&](float z,V size,float radius,float bevel,int steps){
        const Mat oxide(0x9b281b,Enamel,.318f,.548f,.13f);
        const auto first=vertices.size();
        shell(v(0,0,z),size,radius,bevel,oxide,steps);
        for(auto i=first;i<vertices.size();++i){
            const float wear=float(vertices[i].params>>24)/255.f;
            vertices[i].params=oxide.edge(.36f*wear).packed();
        }
    };
    const Mat binding(0xb47a43,BrightMetal,.43f,.525f,.59f);
    // The tin and the motor coach came from the same little factory.
    // A ring stamped in two reliefs surrounds the winding arbor. The
    // short flanks are actual folded brass, with no painted-in shine.
    auto windingSeat=[&](V at,float r){
        spin(at,{{1.30f*r,0},{1.20f*r,.049f*r},{1.04f*r,.049f*r},
                 {.93f*r,.013f*r},{.65f*r,.013f*r}},steel(0x673923,.52f),32);
        spin(at,{{1.21f*r,.050f*r},{1.17f*r,.084f*r},{1.09f*r,.084f*r},
                 {1.04f*r,.050f*r}},brass(0xe3ac54),36);
    };
    auto pinion=[&](V p,float r,Mat band,Mat foil){
        for(float side:{-1.f,1.f}){
            auto f=[&](float x,float y){return p+v(side*x*r,y*r,0);};
            for(int i=0;i<3;i++){
                float x=1.f-.144f*i,y=.42f-.163f*i;
                V a=f(x-.106f,-.62f+.243f*i),b=f(x,-.714f+.243f*i);
                V c=f(x,y+.22f),d=f(x-.106f,y);
                V crest=Z*(.019f*r);
                V m=.5f*(a+b)+crest,n=.5f*(c+d)+crest;
                V normal=unit(Z-X*(side*.27f));
                quad(a,m,n,d,i==1?foil:band,normal);
                quad(m,b,c,n,i==1?foil:band,v(-normal.x,0,normal.z));
            }
        }
    };
    bottom=model([&]{
        caseSkin(.0155f,v(.100f,.236f,.030f),.022f,.005f,10);
        shell(v(0,0,.0297f),v(.1009f,.2368f,.0034f),.0226f,.0016f,binding,10);
        shell(v(0,.001,.0314),v(.095f,.229,.002),.021,.0008,rust,8);
        shell(v(0,.002,.0324),v(.089,.224,.002),.018,.0006,Mat(0x381d19),8);
        for(int side:{-1,1}){
            for(float y:{-.084f,.072f}){
                ball(v(side*.034f,y,.0025),v(.01,.016,.0024),rubber,12,6);
            }
            at(trans(v(.0498*side,-.002,.024))*ry(side*pi/2),[&]{
                // The hooked tongue sits in a dark socket below the lid's crossbar.
                shell(v(.0025*side,0,0),v(.018,.031,.003),.003,.0008,brass(0xa56737),4);
                block(v(.001*side,0,.0016),v(.012,.018,.002),dark,.0007);
                shell(v(.0005*side,0,.0031),v(.013,.014,.0025),.002,.0009,brass(0xe2a158),3);
                block(v(.003*side,0,.0045),v(.002,.009,.0007),steel(0x704529,.47));
                for(int d:{-1,1})bolts(v(.003*side,d*.0117,.00165),.00145,brass(0xf1be72));
            });
        }
        for(int side:{-1,1}){
            for(int row:{-1,1}){
                float y=row*.065;
                for(int i=-1;i<=1;i++){
                    float at=y+i*.0087;
                    rod(v(side*.05031,at-.004,.03096),v(side*.05031,at+.004,.03096),.0029,
                        i?brass(0xa87945):steel(0x67533f,.46),12,-1,true);
                }
                rod(v(side*.05031,y-.015,.03096),v(side*.05031,y+.015,.03096),.0017,brass(0xe4b359),11,-1,true);
            }
        }
        caseTeeth(false);
        // Rolled hinge leaves with a dark shoulder below the polished knuckles.
        rod(v(-.043,-.115,.0325),v(.043,-.115,.0325),.00225,chrome,14,-1,true);
        for(float x:{-.027f,.027f}){
            at(trans(v(x,-.118,.021))*rx(pi*.5f),[&]{
                shell(v(0,0,-.002),v(.030,.018,.006),.003,.0007,steel(0x653d28,.49),4);
                shell(v(0,0,.001),v(.028,.016,.0018),.0026,.0007,brass(0xc68843),3);
                for(float dx:{-.009f,.009f})bolts(v(dx,-.001,.002),.0016,brass(0xf1be72));
            });
            for(float side:{-1.f,1.f}){
                rod(v(x+side*.007,-.116,.0325),v(x+side*.015,-.116,.0325),.0041,brass(0xc0874b),16,-1,true);
                rod(v(x+side*.0059,-.116,.0325),v(x+side*.0071,-.116,.0325),.00372,dark,12);
            }
        }
    });
    lid=model([&]{
        caseSkin(.0406f,v(.1018,.239,.0169),.0224,.0065,11);
        shell(v(0,0,.0335f),v(.102,.239,.0028),.0224,.0012,binding,10);
        shell(v(0,0,.03225f),v(.096,.231,.001),.020,.0004,Mat(0x793222),9);
        // One broad burnished crown with painted shoulders. The two seams
        // share their positions, leaving no hairline overlay on the crown.
        const V2 lidSize=uv(.086,.222);
        const V2 lip=uv(.0011,.04985),crown=uv(.0029,.04985);
        fold(O,lidSize,.0145,7,uv(0,.04891),lip,Mat(0xad4025,BoltPaint,.32,.61,.24));
        fold(O,lidSize,.0145,7,lip,crown,Mat(0xc58c4c,BrightMetal,.43,.50,.58));
        fold(O,lidSize,.0145,7,crown,uv(.0042,.04891),Mat(0x812b1c,BoltPaint,.32,.61,.21));
        windingSeat(v(0,-.0849f,.04909f),.0131f);
        const Mat foil(0xe8ac5c,BrightMetal,.38f,.462f,.52f);
        pinion(v(0,.004f,.04916f),.0337f,foil,Mat(0xea7640,BoltPaint,.37f,.52f));
        // A thin oxide key line keeps the bolt legible against a reflected
        // window. Leave an uninterrupted pool of red around the centre.
        streak(v(.0012f,.0031f,.04916f),Y*.136f,-X*.100f,Mat(0x691d1b,BoltPaint,.32f,.62f));
        streak(v(0,.004,.04936),Y*.133f,-X*.095f,pale);
        for(int s:{-1,1}){
            V p=v(s*.0276f,.0835f,.04917f);
            tri(p-X*.006f,p+X*.006f,p+Y*.012f,foil,Z);
            tri(p+X*.006f,p-X*.006f,p-Y*.009f,pale,Z);
        }
        for(float x:{-.027f,.027f}){
            rod(v(x-.006,-.116,.0325),v(x+.006,-.116,.0325),.004,brass(0xe5ad5e),16,-1,true);
            block(v(x,-.118,.037),v(.011,.004,.012),brass(0xb57941),.0013);
        }
        for(int side:{-1,1}){
            rod(v(side*.052,-.014,.034),v(side*.052,.014,.034),.0024,brass(0xcd8c49),14,-1,true);
            shell(v(side*.0505,0,.038),v(.003,.019,.011),.001,.001,brass());
        }
        caseTeeth(true);
    });
    wheel=model([&]{
        // Local axle points in +Z, positive side faces out
        spin(O,{{0,-.008},{.016,-.008},{.022,-.0075},{.0245,-.0058},{wheelR,-.004},{wheelR,.004},{.0242,.0068},{.022,.0083},{.016,.0087},{.012,.008},{.012,.006}},rubber,32);
        ring(v(0,0,.008),Z,.019,.00075,tire(0x433931),36,6);
        for(int i=0;i<22;i++){
            at(rz(tau*i/22),[&]{block(v(0,wheelR,.000),v(.0027,.0008,.010),tire(0x292422));});
        }
        spin(O,{{.014,.005},{.014,.009},{.0134,.0102},{.012,.0102},{.011,.0085},{.007,.0086},{.006,.0114},{0,.012}},chrome,28);
        ring(v(0,0,.0096),Z,.0125,.0009,ivory,24,6);
        ball(v(0,0,.011),v(.006,.006,.0027),steel(0xb7ae9a));
        // Closed hex heads. Triangulate each flat from one of its six
        // corners instead of emitting two zero-radius cylinder rings.
        for(int j=0;j<6;j++){
            V center=.009f*heading(j*tau/6)+Z*.0094f;
            uint32_t first=uint32_t(vertices.size());
            for(int i=0;i<6;i++){
                V normal=across(-i*tau/6);
                V a=center+normal*.00125f-Z*.0011f,b=a+Z*.0022f;
                vertex(a,normal,flat(a,normal),dark);
                vertex(b,normal,flat(b,normal),dark);
                vertex(a,-Z,a.xy,dark);
                vertex(b,Z,b.xy,dark);
            }
            for(uint32_t i=0;i<6;i++){
                uint32_t a=first+4*i,b=first+4*((i+1)%6);
                quadI(a,b,b+1,a+1);
                if(i>0&&i<5){
                    triI(first+2,b+2,a+2);
                    triI(first+3,a+3,b+3);
                }
            }
        }
    });
    auto coach=[&]{
        const Mat seal=tire(0x302520),pane=window(0x17383f),shine=steel(0xf1d599,.29);
        auto sash=[&](V p,V2 size,float radius){
            const V2 lip=uv(.0012,.0021),rim=uv(.0024,.0026),seat=uv(.0038,.00085);
            fold(p,size,radius,4,uv(0,-.0006),lip,seal);
            fold(p,size,radius,4,lip,rim,shine);
            fold(p,size,radius,4,rim,seat,seal);
            // Slightly bowed toy glass tucked into the rubber rebate.
            V center=p+Z*.0019f;
            uint32_t i=vertex(center,Z,flat(center,Z),pane);
            outline(p,size,radius,4,[&](V edge,V out){
                V q=edge-out*seat.x+Z*seat.y;
                uint32_t j=vertex(q,unit(Z+xy(q-p)*4.5f),flat(q,Z),pane,.81f);
                if(j>i+1)triI(i,j-1,j);
            });
            triI(i,uint32_t(vertices.size())-1,i+1);
        };
        // Small enamel number card hung from the RH rear sash. The original
        // front destination blind and the plate on the chassis stay in place.
        auto rearNumber=[&]{
            V c=v(.0265,-.0056,0);
            block(c+Z*.0023f,v(.035,.0202,.0016),brass(0xe0ae64),.0005f);
            auto p=[&](float x,float y,float z=3.57f){return c+v(x,y,z)*.001f;};
            Mat enamel(0x163f3d,Glaze,.13f,.47f),ink(0xffedb4,Glaze,.13f,.54f);
            quad(p(-16,-9,3.29),p(16,-9,3.29),p(16,9,3.29),p(-16,9,3.29),enamel);
            V outer[]={p(-10,-7),p(-5,-7),p(-2,-4),p(-2,4),p(-5,7),p(-10,7),p(-13,4),p(-13,-4)};
            V inner[]={p(-9,-4),p(-6,-4),p(-5,-3),p(-5,3),p(-6,4),p(-9,4),p(-10,3),p(-10,-3)};
            for(int i=0;i<8;i++)quad(outer[i],outer[(i+1)%8],inner[(i+1)%8],inner[i],ink);
            quad(p(1,4),p(13,4),p(13,7),p(1,7),ink);
            quad(p(3,-7),p(7,-7),p(13,4),p(9,4),ink);
        };
        shell(v(0,0,.081),v(.146,.348,.043),.023,.005,red,8);
        shell(v(0,0,.0607f),v(.144,.347,.0041),.024,.0016,brass(0xd48f4a),7);
        shell(v(0,0,.101),v(.148,.349,.0047),.023,.002,chrome,7);
        shell(v(0,0,.132),v(.145,.344,.061),.022,.007,ivory,8);
        shell(v(0,0,.158),v(.149,.348,.006),.024,.0025,steel(0xad7545,.37),7);
        shell(v(0,0,.163),v(.146,.344,.014),.023,.0065,ivory,9);
        shell(v(0,-.005,.1696),v(.124,.310,.006),.019,.0029,ivory,8);
        windingSeat(v(0,-.105f,.17266f),.0196f);
        // Enamel maker's mark visible from the chase camera. Leave both
        // side flashes free and keep the forward projector mount usable.
        const Mat cinnabar(0xad3521,BoltPaint,.39f,.55f,.08f);
        streak(v(.0012f,.0031f,.17281f),Y*.126f,-X*.090f,Mat(0xc78936,BoltPaint,.32f,.50f));
        streak(v(0,.005f,.17312f),Y*.120f,-X*.083f,cinnabar);
        for(int i=0;i<3;++i){
            float y=.085f+.012f*i,w=.053f-.008f*i;
            shell(v(0,y,.1737f),v(w,.0068f,.0025f),.0032f,.00091f,steel(0xa16a39,.57f),3);
            V a=v(-w*.51f,y-.0036f,.1752f),b=v(-w*.46f,y+.0045f,.1727f);
            quad(a,v(-a.x,a.y,a.z),v(-b.x,b.y,b.z),b,ivory,unit(v(0,.31f,1)));
        }
        for(int d:{-1,1}){
            // Paired tapered inlays flank the winding dial. The toy on the stool
            // has no dial yet, so neither inlay depends on it to close the shape.
            shell(v(d*.051,-.008,.1726),v(.0056,.244,.0013),.0027,.00056,lacquer(0xd7ad71),3);
            auto wing=[&](float x,float y){return v(d*x,y,.17296);};
            V a=wing(.022,-.110),b=wing(.038,-.118),c=wing(.046,-.088),e=wing(.033,-.088);
            V tip=wing(.045,.069);
            const Mat ink=Mat(0x9c2d20,BoltPaint,.32f,.44f,.13f);
            if(d>0){quad(a,b,c,e,ink,Z);tri(e,c,tip,ink,Z);}
            else {quad(e,c,b,a,ink,Z);tri(c,e,tip,ink,Z);}
            // Side window rubber seals and sliding panes
            at(trans(v(.0726*d,0,.131))*ry(pi*.5*d),[&]{
                for(int i=0;i<6;i++){
                    float y=(i-2.5)*.0494;
                    sash(v(0,y,0),uv(.046,.045),.0072);
                    block(v(-d*.007,y,.0021),v(.0021,.040,.0021),shine);
                    if(i%2==0)block(v(-d*.013,y,.0019),v(.013,.0017,.002),shine);
                }
            });
            for(int j=0;j<2;j++)
                block(v(.0744*d,0,.093-j*.006),v(.001,.292,.0016),j==0?shine:chrome);
            for(int j=0;j<4;j++)block(v(.0731*d,-.138,.067+j*.005),v(.001,.022,.0017),rust);
            for(float y:{-.061f,-.053f,.049f})block(v(d*.0731,y,.082),v(.00085,.001,.039),rust);
            block(v(d*.0745,.039,.087),v(.0025,.014,.002),chrome,.0008);
            rod(v(d*.065,.15,.14),v(d*.085,.154,.141),.0011,chrome);
            block(v(d*.085,.154,.132),v(.009,.005,.018),chrome,.0021);
            // Front and rear glass
            at(trans(v(0,.1723*d,.132))*rx(-pi*.5*d),[&]{
                for(int s:{-1,1}){
                    sash(v(s*.0265,0,0),uv(.050,.044),.0086);
                    if(d<0)block(v(s*.0265,.0055,.0021),v(.045,.0025,.0021),shine);
                }
                if(d<0)rearNumber();
            });
            for(int s:{-1,1}){
                if(d<0)at(trans(v(.0528*s,-.174,.077))*rx(pi*.5),[&]{
                    // A deep socket meets the curved corner. Only the lens core glows.
                    spin(O,{{.0125,-.007},{.0125,.0003},{.0114,.0017}},dark,20);
                    spin(O,{{.0114,.0017},{.0104,.0031},{.0084,.0034},{.0075,.0026}},chrome,20);
                    spin(O,{{.0075,.0026},{.0063,.0049},{.0053,.0053}},Mat(0x931513,Glaze,.15,.18,.16),20);
                    spin(O,{{.0053,.0053},{.0037,.00685},{0,.0075}},Mat(0xe32a14,Lamp,.15,.21,.08),20);
                });
                else at(trans(v(.0518*s,.174,.078))*rx(-pi*.5),[&]{
                    // Two little projector lenses. A slightly inboard
                    // centre focuses the pair on the bite between them.
                    spin(O,{{.012,-.006},{.012,.0004},{.011,.0018},{.00985,.0018}},chrome,20);
                    spin(O,{{.00985,.0018},{.00925,.0029},{.0087,.0031}},seal,20);
                    V eye=v(-s*.00135f,-.0003f);
                    const Mat shade(0xffdc99,Glaze,.14f,.40f,.12f);
                    for(int j=0;j<=20;j++){
                        V d=across(-j*tau/20);
                        V a=d*.0087f+Z*.0031f,b=eye+d*.00565f+Z*.00438f;
                        uint32_t k=vertex(a,unit(Z+d*.63f),a.xy,shade,.79f);
                        vertex(b,unit(Z+d*.14f),b.xy,shade);
                        if(j)quadI(k-2,k,k+1,k-1);
                    }
                    spin(eye,{{.00565,.00438},{.00515,.00586},{.00425,.0067},{0,.00718}},
                         Mat(0x183735,Glaze,.12f,.24f,.13f),20);
                    spin(eye+v(-.00145f,-.00127f),{{.00185,.00625},{.00185,.00721},{0,.0075}},
                         Mat(0xffedc6,Lamp),12);
                });
            }
        }
        // Small louvres flank the flash without cutting through either tip.
        at(trans(v(0,-.1742,.082))*rx(pi*.5f),[&]{
            shell(v(0,0,-.00015),v(.079,.041,.0019),.0057,.0006,steel(0x57271e,.45),3);
            shell(v(0,0,.0004),v(.076,.038,.0018),.0042,.0007,lacquer(0x941f17,.4),3);
            for(int k:{-1,1}){
                bolts(v(k*.0325,-.014,.00145),.0015,brass(0xe9b161));
                for(int j=0;j<3;j++){
                    V q=v(k*.0325,.008-j*.0065,.00165),x=X*.0045f;
                    block(q,v(.009,.0032,.0008),steel(0x50221e,.49));
                    V top=q+v(0,.0025,-.00045),lip=q+v(0,.0004,.00172),back=q+v(0,.0004,-.00045);
                    quad(lip-x,lip+x,top+x,top-x,red);
                    tri(back-x,lip-x,top-x,rust);
                    tri(back+x,top+x,lip+x,rust);
                }
                block(v(k*.017,.0184,.00135),v(.011,.0032,.0019),shine);
            }
        });
        streak(v(0,-.1759,.082),X*.053f,Z*.062f,pale);
        // The raised cab presses these two rolled latch ends towards the
        // dark receivers on the chassis. Both halves use the existing rig.
        for(int s:{-1,1}){
            float x=.0325f*s;
            block(v(x,-.1777,.0639),v(.007,.0062,.0029),dark);
            block(v(x,-.1809,.0597),v(.007,.0018,.0084),brass(0xc8873b));
            V tip=v(x,-.1809,.0563);
            rod(tip-X*.0047f,tip+X*.0047f,.0018f,shine,8,-1,true);
        }
        for(int j=0;j<3;j++)block(v(0,.174,.063+j*.006),v(.069,.002,.0023),chrome,.0007);
        shell(v(0,.172,.157),v(.05,.006,.01),.002,.002,red);
        letteringPanel(v(0,.1752,.157),-X*.041,Z*.008,BusRoute,0x743024);
        for(int j:{-1,1})rod(v(.029*j,.174,.115),v(.012+.029*j,.174,.134),.001,dark);
    };
    bus=model(coach);
    lowerCoach=model([&]{
        shell(v(0,0,.033),v(.116,.314,.029),.018,.005,rubber);
        shell(v(0,0,.043),v(.146,.348,.032),.023,.006,red,8);
        shell(v(0,0,.057),v(.146,.348,.003),.022,.0014,chrome,7);
        for(int d:{-1,1}){
            for(int s:{-1,1}){
                float y=axleY*s;
                at(trans(v(d*.072,y,baseZ))*ry(d*pi/2),[&]{
                    cyl(O,.0295,.0048,rubber,28);
                    ring(O,Z,.029,.002,chrome,32,6);
                });
            }
            for(int i=0;i<4;i++)rod(v(.072*d,-.081+i*.055,.044),v(.074*d,-.081+i*.055,.044),.00135,chrome,8,-1,true);
            for(float y:{-.061f,-.053f,.049f})block(v(d*.0731,y,.043),v(.00085,.001,.031),rust);
        }
        // Rear plate and external fittings
        at(trans(v(0,-.174,.043))*rx(pi/2),[&]{
            shell(O,v(.040,.013,.0026),.002,.001,chrome,2);
            shell(v(0,0,.0015),v(.035,.0095,.0017),.0012,.0006,brass(0xbb7021),2);
            for(int j=-2;j<=2;j++)block(v(j*.005,0,.0027),v(.002,.005,.0006),ivory);
        });
        for(int side:{-1,1}){
            float x=.0325f*side;
            block(v(x,-.1741,.0465),v(.0125,.0014,.0185),rubber);
            block(v(x,-.177,.041),v(.011,.0078,.003),rust);
            // The amber pair belongs to the fixed jaw. Socket, bevel and
            // lens meet along the same profile down to the panel.
            at(trans(v(.0518*side,-.174,.051))*rx(pi*.5f),[&]{
                spin(O,{{.0046,-.0032},{.0046,.0048},{.0042,.0057}},dark,12);
                spin(O,{{.0042,.0057},{.0036,.0068},{.0028,.00725}},amber,12);
                spin(O,{{.0028,.00725},{0,.0083}},Mat(0xff6d31,Lamp),12);
            });

            for(int j=0;j<5;j++)block(v(.0741*side,-.053+j*.025,.041),v(.001,.012,.0012),dark);
        }
        shell(v(0,-.168,.030),v(.153,.025,.013),.011,.003,chrome);
        for(int j:{-1,1})block(v(j*.043,-.18,.031),v(.007,.006,.023),chrome,.002);
    });
    winder=model([&]{
        // A toy clockwork key growing out of the stamped roof after the third secret.
        cyl(Z*.0016,.017,.004,steel(0x903819),22,.001);
        cyl(Z*.004,.014,.003,brass(0xe2aa4d),22,.001);
        rod(Z*.004,Z*.041,.0047,brass(0xdfa150),16);
        for(int side:{-1,1}){
            V q=v(side*.013,0,.046);
            ring(q,Y,.0125,.00345,brass(0xf6c45c),25,10);
            rod(v(0,0,.029),q-Z*.012,.0032,brass(0xd58a39),12);
        }
        ball(Z*.04,.006,brass(),14,9);
    });
    grill=model([&]{
        shell(v(0,.167,.031),v(.152,.028,.014),.011,.0037,chrome);
        block(v(0,.175,.043),v(.084,.011,.012),rubber,.002);
        for(int i=0;i<9;i++)block(v((i-4)*.008,.181,.043),v(.004,.004,.011),chrome,.0015);

    });
}
void Models::wheels(Draws& list,M root,float turn,float spinAngle)const{
    for(int x:{-1,1})for(int y:{-1,1})
        list.add(wheel,root*trans(wheelOffset(x,y))*rz(y==1?turn:0)*rx(-spinAngle)*ry(x*pi/2));
}
}
