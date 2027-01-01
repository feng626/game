#include "World.hpp"
namespace alley {
namespace{
const Mat ruby=lacquer(0xa12a1c,.39),pale=lacquer(0xe6cb94,.38),
        sill=steel(0xd5c2a1,.41),seal=tire(0x302523),honey=brass(0xd69943),
        redlight=Mat(0xe83212,Lamp),yellow=Mat(0xffc24f,Lamp);
const Mat bottle(0x123f3c,Glaze,1,.49f,.09f),cream(0xffedb4,Glaze,1,.52f,.06f);
// One continuous face with cropped corners and a brass lip. No overlapping decals.
void routeBoard(Builder& b,V p,V halfWidth,V halfHeight,float trim,float depth){
    V r=unit(halfWidth),u=unit(halfHeight),n=crossp(r,u);
    auto rim=[&](float inset,float chamfer){
        V x=halfWidth-r*inset,y=halfHeight-u*inset,a=x-r*chamfer,h=y-u*chamfer;
        return std::array<V,8>{p-a-y,p+a-y,p+x-h,p+x+h,p+a+y,p-a+y,p-x+h,p-x-h};
    };
    auto edge=rim(0,trim*2),face=rim(trim,trim*1.4f);
    for(int i=0;i<8;i++){
        int j=(i+1)%8;
        b.quad(edge[i]-n*depth,edge[j]-n*depth,edge[j],edge[i],sill);
        b.quad(edge[i],edge[j],face[j],face[i],honey);
    }
    b.quad(face[0],face[1],face[2],face[7],bottle);
    b.quad(face[7],face[2],face[3],face[6],bottle);
    b.quad(face[6],face[3],face[4],face[5],bottle);
}
// A cut stencil, with a wide counter in the zero and a heavy diagonal in the seven.
// Use local axes so neither side is mirrored. Keep the paint in the same mesh as its backing.
void route07(Builder& b,V center,V right,V up,Mat ink=cream){
    auto p=[&](float x,float y){return center+right*x+up*y;};
    V rim[]={p(-.72,-.33),p(-.56,-.5),p(-.23,-.5),p(-.07,-.33),
             p(-.07,.33),p(-.23,.5),p(-.56,.5),p(-.72,.33)};
    V hole[]={p(-.53,-.25),p(-.47,-.32),p(-.32,-.32),p(-.26,-.25),
              p(-.26,.25),p(-.32,.32),p(-.47,.32),p(-.53,.25)};
    for(int i=0;i<8;i++){
        int j=(i+1)%8;
        b.quad(rim[i],rim[j],hole[j],hole[i],ink);
    }
    b.quad(p(.06,.32),p(.72,.32),p(.72,.5),p(.06,.5),ink);
    b.quad(p(.13,-.5),p(.35,-.5),p(.72,.32),p(.51,.32),ink);
}
// The last bay on the downhill curb lines up with the Jiangqiao flag.
// Form the toe around the wheel arch and keep the step inside bumper width.
void stopDoor(Builder& b,float half,float y){
    b.at(basis(-Y,Z,-X,v(-half,y)),[&]{
        auto sheet=[&](std::initializer_list<V> outline,float from,float to,Mat m){
            auto p=outline.begin();
            int count=int(outline.size());
            for(int i=0;i<count;i++){
                V a=p[i],c=p[(i+1)%count];
                b.quad(a+Z*from,c+Z*from,c+Z*to,a+Z*to,m);
                if(i>0&&i+1<count)b.tri(p[0]+Z*to,a+Z*to,c+Z*to,m,Z);
            }
        };
        sheet({v(-.168,.565),v(.352,.565),v(.352,2.417),v(-.352,2.417),v(-.352,.939)},-.038f,.019f,seal);
        sheet({v(-.149,.598),v(-.015,.598),v(-.015,2.379),v(-.318,2.379),v(-.318,.948)},.018f,.027f,pale);
        sheet({v(.015,.598),v(.318,.598),v(.318,2.379),v(.015,2.379)},.018f,.027f,pale);
        for(float side:{-1.f,1.f}){
            V pane=v(.166f*side,1.701f,.029f);
            b.shell(pane,v(.243,1.234,.009),.041,0,seal,3);
            b.shell(pane+Z*.006f,v(.205,1.176,.008),.032,0,window(side<0?0x21434a:0x29505a),3);
            b.block(v(.166f*side,1.291,.041),v(.228,.036,.009),honey);
            b.block(v(.166f*side,.986,.032),v(.249,.088,.014),ruby);
            for(float h:{1.05f,2.202f})
                b.block(v(.322f*side,h,.032),v(.045,.106,.023),sill);
        }
        b.block(v(.099,.524,.007),v(.495,.084,.084),seal);
        b.block(v(.099,.548,.043),v(.481,.028,.018),honey);
        b.block(v(.099,.411,-.073),v(.495,.073,.245),sill);
        b.block(v(.099,.417,.048),v(.432,.024,.011),seal);
    });
}
}
void Models::jaw(V p,float w,float h,int count,bool top,float curve){
    float sep=w/count;
    for(int i=0;i<count;i++){
        float k=(i-(count-1)*.5f),x=sep*k;
        float height=h*(i==0||i==count-1?1.14f:1.f-.065f*cosf(k*2.44f));
        float r=sep*.403f;
        at(trans(p+v(x,-curve*k*k/(count*count*.25f),0))*ry(.079*sinf(i*3.1)+.031f*k)*rx(top?pi:0),[&]{
            Mat bone=Mat(i%3==1?0xffebbb:0xf8dfa0,Glaze,1.63,.39,.12);
            spin(O,{{r*.9f,-height*.106f},{r,.04f*height},{r*.91f,.36f*height},
                {r*.69f,.726f*height},{r*.35f,.94f*height},{0,height}},bone,10);
            ring(Z*.025f*height,Z,r*.975f,r*.106f,brass(0xa77441),12,4);
        });
    }
}
void Models::buildCoach(){
    // Separate bolted bonnet: the real bus opens along the belt line ahead of axle two.
    // The rear body remains on its suspension throughout the bite.
    for(bool tram:{false,true}){
        Body key=tram?Body::Tram:Body::Coach;
        Rig& b=rig[int(key)];
        Mat body=(tram?lacquer(0xe0a234,.46):ruby).edge(.219f);
        Mat top=tram?paint(0x396450,.89f):pale.edge(.071f);
        int cnt=tram?8:6;
        float w=tram?2.34f:2.175f;
        float half=w*.5f;
        float floorZ=tram?.91f:.83f;
        float l=tram?9.35f:6.61f;
        float edge=l*.5f;
        float joint=edge-1.481f,lip=floorZ+.11f;
        b.length=l;b.height=(tram?3.56f:2.87f)/l;b.pivot=v(0,joint,lip);
        auto head=[&](bool front){
            float y=front?edge:-edge;
            int sign=front?1:-1;
            for(int d:{-1,1}){
                at(trans(v(d*w*.221f,y,1.942))*rx(-sign*1.571f-(front?.103f:.023f)),[&]{
                    shell(O,v(w*.401,.825,.086),.081,.029,seal,5);
                    shell(Z*.024,v(w*.392,.783,.068),.078,.018,honey);
                    shell(Z*.039,v(w*.364,.741,.059),.067,.012,window(0x244044));
                    for(int j:{-1,1})block(v(j*w*.176,0,.066),v(.011,.64,.021),sill);
                    if(front){
                        rod(v(-d*.245,.391,.071),v(d*.12,-.063,.071),.0115,seal,6);
                        rod(v(d*.273,-.201,.077),v(-d*.05,.117,.077),.018,seal,6);
                    }else block(v(.0,.141,.069),v(w*.362,.025,.015),sill);
                });
            }
            if(front){
                for(int k:{-1,1}){
                    at(trans(v(k*w*.37,y+.012,1.212))*rx(-pi/2),[&]{
                        cyl(O,.164,.064,sill,28,.016);
                        cyl(Z*.037,.133,.046,seal,27,.01);
                        ball(Z*.074,v(.11,.11,.044),Mat(0xffdda0,Lamp),20,10);
                        ring(Z*.088,Z,.111,.014,sill,22,6);
                        cyl(v(0,-.211,.067),.047,.024,yellow,13);
                    });
                    V a=v(k*(half-.019f),edge-.132,2.356);
                    line({a,a+v(.219*k,.112,.036),a+v(.255*k,.219,-.129)},.019,sill);
                    block(a+v(.254*k,.219,-.216),v(.151,.084,.264),seal,.037);
                    block(a+v(.254*k,.169,-.216),v(.136,.016,.236),window(),.006);
                }
                at(trans(v(0,y+.038,1.235))*rx(-pi/2),[&]{
                    shell(O,v(1.034,.314,.05),.109,.017,sill);
                    shell(Z*.022,v(.97,.269,.042),.096,.011,seal);
                    for(int k=-2;k<=2;k++)block(v(0,k*.0438,.05),v(.91f-.026f*abs(k),.016,.024),sill,.005);
                });
                if(tram){
                    block(v(0,y-.014,2.451),v(1.18,.137,.243),body,.037);
                    letteringPanel(v(0,y+.056,2.45),-X*1.09f,Z*.214f,Bridge,0x215147);
                }
            }
            if(!tram){
                // The front board rides the opening windscreen, the rear stays on the body.
                V n=Y*sign,right=-X*sign,up=unit(Z-n*(front?.32f:.08f));
                V p=v(0,y,2.447)+n*(front?.062f:.056f);
                routeBoard(*this,p,right*.647f,up*.169f,.021f,front?.123f:.074f);
                V ink=p+n*.008f;
                route07(*this,ink-right*.34f,right*.255f,up*.255f);
                letteringPanel(ink+right*.237f,right*.627f,up*.285f,Bridge,bottle.col);
            }
        };
        auto walls=[&](float y0,float y1,int panes,bool front){
            float md=(y0+y1)*.5f,span=y1-y0,pitch=(span-.218f)/panes;
            shell(v(0,md,(lip+1.572f)*.5f),v(w,span,1.58-lip),.156,.055,body,8);
            shell(v(0,md,1.552f),v(w+.028,span+.014,.079),.174,.031,sill);
            shell(v(0,md,2.034),v(w-.029,span,.974),.173,.086,top,8);
            shell(v(0,md,2.47),v(w+.05,span+.013,.083),.184,.034,sill);
            shell(v(0,md,2.572),v(w+.015,span,.219),.198,.108,pale,8);
            shell(v(0,md,2.663),v(w-.16,span-.09,.081),.182,.039,pale.tint(.97));
            for(int d:{-1,1}){
                bool curbDoor=!tram&&!front&&d<0;
                if(curbDoor)stopDoor(*this,half,y0+.518f);
                for(int i=curbDoor?1:0;i<panes;i++){
                    float y=y0+.109+pitch*(i+.5f);
                    at(trans(v(d*(half-.009),y,2.018))*ry(pi*.5f*d),[&]{
                        shell(O,v(.867,pitch-.059,.036),.061,.010,seal);
                        shell(Z*.014,v(.81,pitch-.098,.039),.043,.009,sill);
                        // The upper slider sits behind the rail. Give it a separate
                        // reflection and leave the rubber and the post uninterrupted.
                        shell(Z*.034,v(.78,pitch-.141,.031),.036,.009,tram?window():window(0x21464b),tram?5:4);
                        if(!tram){
                            V a=v(-d*.14f,0,.052f),b=v(-d*.356f,0,.059f);
                            V end=Y*(d*(pitch*.5f-.092f));
                            V n=unit(Z+X*(.0324f*d));
                            quad(a-end,a+end,b+end,b-end,window(0x3d6264),n);
                        }
                        block(v(-d*.121,0,.052),v(.031,pitch-.128,.018),sill,.004);
                        block(v(-d*.247,0,.054),v(.229,.018,.017),sill);
                    });
                }
                const float trim=curbDoor?.747f:0.f;
                for(int i=0;i<2;i++)block(v(d*(half+.004),md+trim*.5f,1.451f-i*.064f),v(.029,span-.27-trim,.026),i?sill:honey,.009);
                for(float f=.268f;f<span-.14f;f+=.237f)
                    if((!curbDoor||f>.87f)&&(tram||front||fabsf(y0+f)>.62f))
                        rod(v(d*half,y0+f,lip+.058),v(d*(half+.013),y0+f,lip+.058),.014,honey,7,-1,true);
                if(!front){
                    if(!curbDoor)for(int i=0;i<6;i++)block(v(d*(half+.015),y0+.54f,1.12+i*.043f),v(.036,.63,.017),seal,.003);
                    if(tram){
                        for(float h:{lip+.079f,1.235f,1.46f})for(int k:{-1,1})
                            rod(v(d*half,md+k*.805,h),v(d*(half+.021),md+k*.805,h),.021,honey,8,-1,true);
                        streak(v(d*(half+.004),md,1.197),Y*1.152f*d,Z*.72f,Mat(0xffdc83,BoltPaint));
                    }else{
                        // The stop presents this broadside first. Keep the wings clear of the hinge.
                        // Keep face and pin caps within the old 21 mm rivet relief.
                        V n=X*d,across=Y*d,p=n*half+Z*1.015f;
                        auto wings=[&](float rise,float reach,float thick,Mat m){
                            V o=p+n*.005f+Z*rise,tip=o+Z*.163f;
                            V a=across*.52f,b=across*reach;
                            quad(tip-b,o-a,o-a+Z*thick,tip-b+Z*(thick*.45f),m);
                            quad(o+a,tip+b,tip+b+Z*(thick*.45f),o+a+Z*thick,m);
                        };
                        wings(.046f,1.60f,.113f,cream);
                        wings(-.056f,1.27f,.058f,honey);
                        routeBoard(*this,p+n*.012f,across*.57f,Z*.357f,.033f,.017f);
                        route07(*this,p+n*.021f,across*.538f,Z*.538f);
                        for(int k:{-1,1}){
                            V pin=p+across*(k*.468f)+n*.012f,cap=pin+n*.009f;
                            V a=across*.032f,b=Z*.032f;
                            tri(pin-a,pin-b,cap,honey);tri(pin-b,pin+a,cap,honey);
                            tri(pin+a,pin+b,cap,honey);tri(pin+b,pin-a,cap,honey);
                        }
                    }
                }
            }
            head(front);
        };
        b.base=model([&]{
            shell(v(0,0,.433),v(w*.85,l-.14,.39),.189,.068,seal);
            shell(v(0,0,(.452+lip)*.5),v(w,l,lip-.451),.159,.061,body,7);
            for(int s:{-1,1}){
                shell(v(0,s*(edge-.02),.479),v(w+.135,.222,.171),.095,.052,sill);
                for(int i:{-1,1})block(v(.69*i,s*(edge+.077),.485),v(.116,.119,.333),sill,.039);
                for(int k:{-1,1}){
                    float y=k*l*.321f;
                    at(trans(v(s*half,y,.424))*ry(s*pi*.5f),[&]{
                        cyl(O,.479,.056,seal,28);
                        ring(Z*.029,Z,.449,.0235,sill,36,6);
                    });
                }
            }
            walls(-edge,joint,cnt,false);
            for(int j:{-1,1}){
                at(trans(v(j*(half-.246),-edge-.023,.915))*rx(pi/2),[&]{
                    shell(O,v(.203,.565,.088),.093,.027,sill);
                    shell(Z*.036,v(.171,.523,.053),.074,.011,seal);
                    for(int k=-1;k<=1;k++){
                        if(tram)ball(v(0,.147*k,.069),v(.071,.075,.036),k==1?yellow:redlight,16,9);
                        else {
                            // Reuse the toy's recessed jewel, leaving the stop lamps
                            // in drawTraffic free to light up when the third fare lands.
                            V c=Y*(.147f*k);
                            spin(c,{{.071,.057},{.071,.067},{.061,.075},{.055,.073}},sill,16);
                            Mat lens(k==1?0xb05b12:0x8d1816,Glaze,.34,.24,.13);
                            spin(c,{{.055,.073},{.049,.091},{.036,.098}},lens,16);
                            spin(c,{{.036,.098},{0,.105}},k==1?yellow:redlight,16);
                        }
                    }
                });
                if(tram||j>0)for(float dy:{-.08f,.079f})rod(v(-.51,-edge-.071,.851+dy),v(.51,-edge-.071,.851+dy),.018,sill,7);
            }
            at(trans(v(0,-edge-.03,1.148))*rx(pi/2),[&]{
                shell(O,v(1.212,.57,.043),.051,.013,sill);
                shell(Z*.018,v(1.176,.54,.043),.046,.018,body);
                for(int a:{-1,1})for(int k:{-1,1})bolts(v(.516*k,.206*a,.052),.017,sill);
                // This assembly is already pitched upright. Its local Y is up.
                streak(v(0,0,.049),X*.942f,(tram?Z:Y)*.99f,Mat(0xffdf8e,BoltPaint));
                if(!tram){
                    // A folding step below the plate occupies the former rear
                    // overhang of the horizontal flash. Keep the break grid fixed.
                    constexpr float rear=.049f+.99f*.205f;
                    block(v(0,-.669f,rear-.109f),v(.604,.084,.218),tire(0x3b302b),.017);
                }
            });
            block(v(0,-edge-.025,.676),v(.559,.103,.19),seal,.018);
            letteringPanel(v(0,-edge-.078,.676),X*.529f,Z*.157f,tram?Bridge:BusRoute,0x205652);
            for(int k=0;k<2;k++){
                shell(v(0,-edge+.991+k*2.46,2.762),v(1.173,.798,.134),.096,.041,sill);
                float center=-edge+.991+k*2.46;
                shell(v(0,center,tram?2.81f:2.781f),v(1.073,.737,.141),.083,.043,pale);
                if(!tram)for(int j=-1;j<=1;j++){
                    // A pressed lip with a dark return, no higher than the old cap.
                    V a=v(0,center+j*.202f-.074f,2.85f),u=X*.423f;
                    V b=v(0,a.y+.046f,2.81f+.141f*.5f),c=a+Y*.148f;
                    quad(a-u,a+u,b+u,b-u,Mat(0x513c2e,Glaze,1,.72,.06));
                    quad(b-u,b+u,c+u,c-u,pale);
                    tri(a-u,b-u,c-u,sill);
                    tri(c+u,b+u,a+u,sill);
                }
            }
            for(int d:{-1,1})for(int i=0;i<(tram?4:2);i++){
                float x=d*(half-.14f-i*.051f);
                rod(v(x,-edge+.31,2.691),v(x,joint-.18,2.691),.018,sill,8);
            }
            // Painted between the two ventilators for steep chase views.
            if(!tram){
                route07(*this,v(0,-.794,2.713),X*.645f,Y*.933f,bottle);
                // The enamel strokes on the toy flank the winding dial. Here they
                // clear both air scoops, and stop short of the opening windscreen.
                const Mat ink(0x9c2d20,BoltPaint,.63f,.44f,.13f);
                for(int d:{-1,1}){
                    auto point=[&](float x,float y){return v(d*x,y,2.7095f);};
                    V a=point(.498f,-3.00f),b=point(.724f,-3.108f);
                    V c=point(.844f,-2.68f),e=point(.624f,-2.68f),t=point(.845f,joint-.324f);
                    if(d>0){quad(a,b,c,e,ink,Z);tri(e,c,t,ink,Z);}
                    else {quad(e,c,b,a,ink,Z);tri(c,e,t,ink,Z);}
                }
            }
            // A recessed throat hides the suspension as the whole front half lifts.
            shell(v(0,edge-.812,lip+.012),v(w-.16,1.55,.045),.126,.016,Mat(0x421d19));
            jaw(v(0,edge-.12,lip+.017),w-.24,.258,9,false,.059f);
            for(int d:{-1,1})for(int k=0;k<5;k++){
                float y=edge-.343-k*.219;
                spin(v(d*(half-.09),y,lip),{{.088,.0},{.067,.15},{.017,.221},{0,.224}},pale,9);
            }
            if(tram){
                for(int d:{-1,1}){
                    line({v(.55*d,1.13,2.79),v(.55*d,-.21,3.255),v(.35*d,1.03,3.78)},.038,seal);
                    line({v(.55*d,-1.55,2.79),v(.55*d,-.21,3.255),v(.35*d,-1.39,3.78)},.039,seal);
                    rod(v(-.78,1.21*d-.18,3.78),v(.78,1.21*d-.18,3.78),.033,sill);
                }
                for(int i=-2;i<3;i++)block(v(0,-edge-.082,2.68+.05*i),v(.96,.052,.035),top);
            }
        });
        b.lid=model([&]{
            walls(joint+.014f,edge,2,true);
            shell(v(0,edge-.721,lip-.018),v(w-.121,1.47,.073),.109,.027,Mat(0x461919));
            jaw(v(0,edge-.118,lip+.005),w-.19,.247,10,true,.064f);
            for(int d:{-1,1}){
                at(trans(v(d*(half+.022),joint+.019,lip+.154))*ry(d*pi/2),[&]{
                    cyl(O,.189,.049,sill,24,.017);
                    cyl(Z*.039,.13,.063,body,23,.017);
                    bolts(Z*.077,.077,honey);
                });
            }
        });
        b.farID=model([&]{
            block(v(0,0,1.037),v(w,l,1.36),body);
            block(v(0,0,2.03),v(w,l,.875),window());
            block(v(0,0,2.5),v(w*1.04,l,.199),pale);
            if(tram){
                for(int i=-3;i<=3;i++)block(v(0,i*l*.154,1.91),v(w+.017,.076,1.22),top);
            }else for(int d:{-1,1}){
                // Only the outer faces of the window posts read at this distance.
                V n=X*d,right=Y*d;
                auto panel=[&](V p,float width,float height,Mat m){
                    V a=right*(width*.5f),u=Z*(height*.5f);
                    quad(p-a-u,p+a-u,p+a+u,p-a+u,m);
                };
                for(int i=-3;i<=3;i++)
                    panel(v(d*(half+.0085f),i*l*.154,1.91),.076f,1.22f,top);
                if(d<0){
                    V door=n*(half+.019f)+Y*(-edge+.518f);
                    panel(door+Z*1.656f,.704f,1.522f,seal);
                    for(float s:{-1.f,1.f}){
                        V leaf=door+n*.009f+right*(s*.166f);
                        panel(leaf+Z*1.651f,.303f,1.456f,pale);
                        panel(leaf+n*.009f+Z*1.701f,.243f,1.234f,window(0x21434a));
                    }
                }
                V p=n*(half+.022f)+Z*1.015f;
                panel(p,1.14f,.714f,bottle);
                route07(*this,p+n*.024f,right*.538f,Z*.538f);
            }
            wagonWheels(half*.98f,l*.321f,.416,sill,false);
        });
        K k=tram?K::Tram:K::Bus;
        objectID[int(k)]=b.base;distantID[int(k)]=b.farID;
    }
}
}

