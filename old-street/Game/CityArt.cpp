#include "Models.hpp"
#include "FinishArt.hpp"
#include "StreetBays.hpp"
#include "ShopFlakes.hpp"
namespace alley {
namespace {
const Mat beamWood=wood(0x725339,.78),stucco=Mat(0xddc5a1,Plaster,2.54),pipe=steel(0x877359,.66),
 moss=paint(0x366c61,1.18),plinth=stone(0xab9476),brick(0xb38868,Brick,2.79f),iron=steel(0x574833,.59);
}
void Models::foliage(V p,float h,int hue,int seed,bool detail){
    Random branch{uint32_t(423799+seed*712713)};
    float rad=h*(h>8?.045:.035);
    Mat bark=Mat(0x725236,Bark,1.13,.84);
    V trunkTop=p+v(branch.rnd(-.065,.065),branch.rnd(-.031,.031),.546)*h;
    V mid=mix(p,trunkTop,.43)+X*.192;
    const bool hasCrown=seed>=81&&seed<87; // Courtyard saplings have no cutout layer.
    const size_t heel=vertices.size();
    rod(p-Z*.47f,mid,rad*1.27,bark,detail?12:6,rad*.901f);
    rod(mid-Z*.075,trunkTop,rad,bark,detail?10:5,.076);
    if(detail)for(int k=0;k<6;k++){
        V foot=p+heading(k*1.0472)*rad*2.41f-Z*.177;
        rod(foot,p+Z*.716f,.097,bark,7,.139);
    }
    if(hasCrown)for(size_t n=heel;n<vertices.size();n++){
        auto& a=vertices[n];
        float sun=smooth(-.13f,.85f,a.p.z-p.z);
        float ridge=.94f+.06f*cosf(3.f*atan2f(a.n.x,a.n.y)+seed);
        a.color=(a.color&0xff000000u)|uint32_t(shade(blend(0x493b27,0x79583b,sun),ridge));
    }
    for(int j=0;j<10;j++){
        V d=heading(j*2.401f+seed);
        V origin=mix(mid,trunkTop,branch.rnd(.40,1.f));
        float zh=j<6?.109:.26;
        V tip=trunkTop+d*h*branch.rnd(.073f,j<6?.267f:.187f)+Z*h*branch.rnd(zh,zh+.091f);
        V q=mix(origin,tip,.53f)-Z*.32f;
        if(detail){rod(origin,q,rad*.54f,bark,7,rad*.35f);rod(q,tip,rad*.378f,bark,7,rad*.205f);}
        // Ten three-sided limbs cost the same as the six old pentagonal
        // limbs. The four upper clusters no longer lose their branches at LOD.
        else if(hasCrown||j<6)rod(origin,tip,rad*.47f,bark,hasCrown?3:5,.038);
        V span=v(h*.159,h*.159,h*.169)*branch.rnd(.858,1.19);
        int color=blend(shade(hue,j<6?.914:1.12),0xbcb23d,branch.rnd(.0,.2321));
        // The solid geometry is also split into five fracture bands. Keep
        // every position and give the exposed inner leaves a cool green base.
        int shadeLeaf=blend(color,0x426b39,j<6?.72f:.56f);
        if(detail||j<7||j%2==0){
            size_t first=vertices.size();
            Mat m=hasCrown?Mat(shadeLeaf,Leaf,1,.89f):Mat(shade(color,.36f),Leaf);
            ball(tip,span*(detail?.426f:.611f),m,detail?7:5,detail?4:3);
            // Leaf UV drives the vein and the root-to-tip light gradient.
            // Use that gradient across the clump without painting a giant midrib.
            if(hasCrown)for(size_t n=first;n<vertices.size();n++){
                auto& a=vertices[n];
                float reach=dotp(v(a.n.x,a.n.y,a.n.z),d);
                a.uv=uv(.19f+.12f*reach,.45f+.30f*a.n.z+.16f*reach);
            }
        }
        if(detail){
            int litLeaf=blend(color,0x729343,.59f);
            Random twig{unsigned(41713+seed*19+471*j)};
            for(int group=0;group<16;group++){
                V axis=unit(twig.box(1.06,.97,.89));
                V hub=tip+axis*span*twig.rnd(.69f,1.01f);
                int green=blend(shadeLeaf,litLeaf,.48f+.46f*axis.z);
                int c=shade(green,twig.rnd(.84f,1.034f));
                // Preserve the leaf positions and their random sequence. A
                // tapered shoot runs from inside the crown to the three tip
                // leaves, with a separate stalk for the four offset leaves.
                V bend=hub+axis*.16f,foot=tip+axis*span*.21f;
                V stem=bend-foot;
                V joint=foot+stem*clamp(dotp(hub-foot,stem)/len2(stem));
                M basis=along(foot,bend);
                uint32_t tipID=vertex(bend,unit(stem),uv(.1f,.16f),bark);
                for(int k=0;k<4;k++){
                    V radial=vec(basis,v(cosf(k*pi*.5f),sinf(k*pi*.5f)));
                    vertex(foot+radial*.025f,radial,uv(.04f*k,.0f),bark,.71f);
                }
                for(int k=0;k<4;k++)triI(tipID+1+k,tipID+1+(k+1)%4,tipID);
                for(int i=0;i<7;i++){
                    V vec=unit(twig.box()+axis*.48f);
                    float mag=h*twig.rnd(.021f,.060f);
                    V a=hub+twig.box(.132,.077,.113);
                    if(i%3==0)a=bend;
                    else{
                        V edge=unit(crossp(stem,a-joint))*.004f;
                        tri(joint-edge,joint+edge,a,bark);
                    }
                    blade(a,vec*mag,mag*twig.rnd(.22,.46),twig.rnd(-1.4,1.4),Mat(shade(c,twig.rnd(.86f,1.071f)),Leaf,1,.83f));
                }
            }
        }
    }
}
void Models::buildFoliage(){
    int colors[]={0x687d2c,0x506b26,0x507433,0x42642c,0x5f7829,0x707e34};
    for(int i=0;i<6;i++)for(int detail:{0,1})
        orchard[i][1-detail]=model([&]{foliage(O,i<3?5.71:9,colors[i],81+i,detail==1);});
    auto frond=[&](V center,V right,V up,int tint,float level,float twist){
        V normal=unit(crossp(right,up));
        if(normal.z<0)normal=-normal;
        V u=right*cosf(twist)+up*sinf(twist),w=up*cosf(twist)-right*sinf(twist);
        // Two crossed, bent sprays. The crown texture is premultiplied and filtered in the leaf pass.
        Mat m(tint,Canopy);uint32_t start=(uint32_t)vertices.size();
        for(int i=-1;i<=1;i++){
            V c=center+u*i-normal*(.193f*len(u)*abs(i));
            V n=unit(normal+unit(u)*i*.53f+Z*.375f);
            vertex(c-w,n,uv(.5f+i*.5f,1),m,level*.86f);
            vertex(c+w,n,uv(.5f+i*.5f,0),m,level);
            if(i>-1)quadI(start,start+2,start+3,start+1);
            if(i==0)start+=2;
        }
    };
    for(int i=0;i<6;i++){
        crowns[i]=model([&]{
            float h=i<3?5.71f:9.f;
            int seed=81+i;
            Random g{uint32_t(423799+seed*712713)},noise{54133u+uint32_t(i)*1101u};
            V top=v(g.rnd(-.065,.065),g.rnd(-.031,.031),.546)*h;
            int tones[]={0xc4d8a4,0xb5cca1,0x9ccaac,0x97c1a3,0xbaceab,0xc3d998};
            Bounds spread,tips;
            for(int j=0;j<10;j++){
                V d=heading(j*2.401f+seed);g.rnd();
                float zh=j<6?.109:.26;
                V tip=top+d*h*g.rnd(.073f,j<6?.267f:.187f)+Z*h*g.rnd(zh,zh+.091f);
                float r=.19f*h*g.rnd(.858,1.19);g.rnd();
                tips.add(tip);
                for(int k=0;k<4;k++){
                    float angle=k*pi*.271f+i+j*.77f;
                    V right=across(angle),up=rot(Z,right,k==3?.967f:noise.rnd(-.71,.69));
                    V p=tip+right*noise.rnd(-.21,.21)*r+Z*r*noise.rnd(-.21,.21);
                    // Start from the authored envelope and twist. Wrap three
                    // sprays around the tip and let the fourth cover the top.
                    bool cap=k==3;
                    float side=dotp(p-tip,right)/r,lift=(p.z-tip.z)/r;
                    float high=clamp((tip.z/h-.63f)*2.9f+(cap?.28f:.06f)+lift*.46f);
                    int tint=blend(0x88b9ac,tones[i],.46f+.54f*high);
                    size_t first=vertices.size();
                    frond(p,right*r*1.339f,up*r*1.187f,shade(tint,noise.rnd(.93f,1.076f)),
                          .79f+.21f*high,noise.rnd(-.46,.46));

                    float az=j*2.401f+seed+k*(tau/3.f)+side+(cap?.91f:0.f);
                    V acrossLeaf=across(az),out=heading(az);
                    float tilt=lift+(cap?1.247f:(k==0?-.24f:.21f)+.31f*up.z*side);
                    V face=out*cosf(tilt)+Z*sinf(tilt),rise=Z*cosf(tilt)-out*sinf(tilt);
                    V hub=tip+r*(d*.05f+face*.68f+Z*(lift*.44f-(cap?0.f:.089f)));
                    for(size_t n=first;n<vertices.size();n++){
                        auto& a=vertices[n];
                        V offset=v(a.p.x,a.p.y,a.p.z)-p;
                        float wing=a.uv.x*2.f-1.f,topEdge=1.f-a.uv.y;
                        float curl=.255f+.13f*topEdge+.28f*side*wing;
                        V next=hub+acrossLeaf*dotp(offset,right)*(.90f+.28f*side)
                                  +rise*dotp(offset,up)*(cap?.98f:.85f+.21f*lift)
                                  -r*abs(wing)*(face*curl+Z*(.105f+.26f*lift*wing));
                        V normal=unit(face*.66f+acrossLeaf*((.33f+.16f*topEdge)*wing)
                                      +Z*(.29f+.51f*topEdge)+d*.23f);
                        // Shade the sheltered side of a spray towards the
                        // centre of its own crown, leaving the top warm. No
                        // extra cards, transparency layers or random draws.
                        float reach=clamp(.51f+dotp(next-tip,d)*(.43f/r));
                        float skySide=clamp(.46f+.39f*(next.z-tip.z)/r);
                        float open=.57f*reach+.43f*skySide;
                        float ao=float(a.color>>24)*(.796f+.204f*open);
                        int leaf=blend(int(a.color&0xffffffu),0x76adc1,.28f*(1.f-open));
                        leaf=blend(leaf,0xd6cb88,.139f*open*topEdge);
                        a.color=uint32_t(leaf)|(uint32_t(ao+.5f)<<24);
                        if((i+j+k)&1)a.uv.x=1.f-a.uv.x;
                        a.p={next.x,next.y,next.z};a.n={normal.x,normal.y,normal.z};
                        spread.add(next);
                    }
                }
            }
            // Bounds set the fragment pivot, radius and sort order. Fit only
            // the outer fringe to the six original limits so the tips stay put.
            const auto& rest=pending.bounds;
            for(size_t n=beginIndex;n<vertices.size();n++){
                auto& a=vertices[n];
                V q=v(a.p.x,a.p.y,a.p.z),normal=v(a.n.x,a.n.y,a.n.z);
                for(int axis=0;axis<3;axis++){
                    float x=q[axis],anchor=clamp(x,tips.l[axis],tips.h[axis]);
                    if(x==anchor)continue;
                    float from=x<anchor?spread.l[axis]:spread.h[axis];
                    float to=x<anchor?rest.l[axis]:rest.h[axis];
                    float scale=(to-anchor)/(from-anchor);
                    q[axis]=to+(x-from)*scale;
                    normal[axis]/=scale;
                }
                normal=unit(normal);
                a.p={q.x,q.y,q.z};a.n={normal.x,normal.y,normal.z};
            }
        });
    }
    for(int j=0;j<5;j++)woodland[j]=model([&]{
        Random shape{unsigned(j)*93+491};
        for(int n=0;n<4;n++){
            float angle=n*.786f+j;
            V u=across(angle),up=rot(Z,u,n==3?1.14f:shape.rnd(-.51f,.26f));
            frond(v(0,0,3.13)+shape.box(.86,.97,.58),u*5.14f,up*4.42f,shade(0xbec588,shape.rnd(.76,1.04)),.908,shape.rnd(-.31,.33));
        }
    });
    for(int j=0;j<7;j++)flakes[j]=model([&]{
        switch(Break(j)){
            case Break::Timber:case Break::Clay:case Break::Steel:
                shavings::form(*this,Break(j));break;
            case Break::Foliage:blade(O,X*.18f,.056,.6,Mat(0x91a234,Leaf));break;
            case Break::Juicy:ball(O,v(.086,.044,.034),Mat(0xef9c24,Skin),6,4);break;
            case Break::Foam:ball(O,v(.065,.041,.046),Mat(0xf0deb3),6,3);break;
            case Break::Stone:{
                // Keep one weathered face. The split runs obliquely through
                // the aggregate and leaves a thin, lighter lip on one side.
                // Same envelope and twelve triangles as the old box.
                const Mat skin=stone(0xb6a685,.68f),core=stone(0xc4b69e,.49f),
                          fresh=stone(0xd7caae,.43f),bed=stone(0xa59781,.57f);
                const V a=v(-.0405f,-.010f,.033f),b=v(-.020f,-.047f,.033f),
                        c=v(.022f,-.027f,.033f),d=v(.003f,.031f,.033f),
                        e=v(.0405f,.003f,-.007f),f=v(.018f,.047f,-.029f),
                        g=v(-.036f,.021f,-.033f),h=v(.015f,-.022f,-.033f);
                quad(a,b,c,d,skin);
                tri(a,g,b,core);tri(b,h,c,core);tri(c,e,d,fresh);tri(a,d,g,core);
                tri(b,g,h,bed);tri(c,h,e,fresh);tri(d,e,f,core);tri(d,f,g,core);
                tri(e,h,f,core);tri(f,h,g,bed);
                break;
            }
        }
    });
    spark=model([&]{ball(O,v(.051,.051,.13),Mat(0xffd688,Glow),6,3);});
    foam=model([&]{ball(O,v(.059,.046,.04),Mat(0xf4f3df,Wake),6,3);});
    wave=model([&]{ring(O,Z,.982,.018,Mat(0xffcb56,Glow),64,4);});
    wake=model([&]{
        // Use the same 26 spans per side. Water peeks through three
        // tapered wavelets instead of an unbroken pair of parallel hems.
        const Mat whitewater(0xb3d7da,Wake);
        for(int side:{-1,1}){
            auto ribbon=[&](float start,float end,int steps,float inset,float width){
                auto edge=[&](int i,float k){
                    float u=float(i)/steps,t=mix(start,end,u);
                    float x=.131f+.442f*t+.082f*sinf(t*pi)+.009f*sinf(24*t+side);
                    float w=(i==0||i==steps)?0.f:width*sinf(pi*u)*(.964f+.23f*cosf(27*t-side));
                    return v(side*(x+inset+k*w),.33f-1.34f*t,.018f-.061f*t+.011f*sinf(29*t+side));
                };
                tri(edge(0,0),edge(1,1),edge(1,0),whitewater,Z);
                for(int i=1;i<steps-1;i++)
                    quad(edge(i,0),edge(i,1),edge(i+1,1),edge(i+1,0),whitewater,Z);
                tri(edge(steps-1,0),edge(steps-1,1),edge(steps,0),whitewater,Z);
            };
            ribbon(0,.439f,11,0,.033f);
            ribbon(.397f,.782f,9,-.039f,.022f);
            ribbon(.756f+.021f*side,1.f,6,-.029f,.015f);
        }
    });
    pennant=model([&]{
        // The hoist runs down -Z at x=0. Broad enamel-coloured panels
        // read from both riverbanks using the existing two-sided paper.
        Mat flax(0xffedbf,Chalk),red(0xc33721,Chalk),saffron(0xf3aa28,Chalk);
        V fold[6][3];
        constexpr float x[]={0,.066f,.214f,.335f,.606f,.713f};
        constexpr float billow[]={0,.003f,.048f,.024f,-.049f,-.017f};
        for(int i=0;i<6;i++){
            for(int j=0;j<3;j++){
                float t=x[i]+(j==1&&(i==2||i==3)?.135f:0);
                fold[i][j]=v(t,billow[i],-.084f*t-j*(.245f-.046f*t));
            }
            if(i)for(int j=0;j<2;j++)
                quad(fold[i-1][j],fold[i-1][j+1],fold[i][j+1],fold[i][j],
                     i==1||i==3?flax:i==5?saffron:red);
        }
        tri(fold[5][0],fold[5][1],v(1.f,.046f,-.069f),red);
        tri(fold[5][1],fold[5][2],v(.963f,.033f,-.515f),red);
    });
}
void Models::buildHouses(){
    int clays[]={0xe9d7ae,0xd0c2a7,0xf5e1c1,0xd1b690,0xdcc7ac,0xd3d3b6,0xe4b88d,0xe6d8b9,0xc3bbb0,0xe4cfb2,0xd7d0c5,0xd8b99b};
    int frames[]={0x723d29,0x3c645a,0x524238,0x456977,0x8a4529,0x326345};
    int tiles[]={0x58514d,0x735747,0x686159,0x635649,0x525655,0x674939};
    for(int style=0;style<12;style++){
        int floors=style<6?2:style<9?3:style==9?5:style==10?6:7;
        float w=style<6?6.66:style<9?7.13:8.03;
        float d=style<6?6.22:style<9?6.73:7.44;
        float h=floors*2.934f+.21f,hx=w*.5f;
        bool high=style>=9;
        Mat white=finishart::wall(Mat(clays[style],style%5==4?Brick:Plaster,style%2?2.95:3.48,.91),1+style);
        Mat frame=paint(frames[style%6],1.17);
        Mat pane=window(style%3==1?0x253a3b:0x34404a);
        Mat support=stone(0xb49d82);
        // The upper storey identifies each roof type from below the eaves.
        Mat hall=style==9?Mat(0xb77956,Brick,2.95,.91):style==10?stucco:Mat(0x78978d,Plaster,2.95,.91);
        hall=finishart::wall(hall,style==10?19:style+1);
        auto home=[&](bool detail){
            float shoulder=high?h-3.013f:h;
            block(v(0,0,(shoulder-1.57)*.5),v(w,d,shoulder+1.57),white);
            block(v(0,0,-.428),v(w+.054,d+.055,2.293),finishart::wall(brick,21));
            if(high)block(v(0,0,h-1.516),v(w+.034,d+.034,3.032),hall);
            if(detail)openHouse[style].detailStart=uint32_t(indices.size());
            if(!high)block(v(0,0,h-.09),v(w+.31,d+.31,.237),beamWood);
            auto side=[&](float width,float offset,int side){
                for(int floor=0;floor<floors;floor++){
                    bool top=high&&floor==floors-1;
                    int windows=high||style==0||style==2?4:3;
                    if(top)windows=style==9?2:style==10?3:4;
                    float pitch=(width-.36f)/windows;
                    float z=2.934f*floor+1.69f;
                    // The return of one shop corner. A fixed glazed screen on
                    // the market side, sliding shutters facing the crossing.
                    const bool corner=style==4&&floor==0&&(side==2||side==3);
                    const float hand=side==2?-1.f:1.f;
                    const float bay=pitch*.746f;
                    const Mat panel=paint(0x3c7967,.78f),fanlight(0xe0bb7e,Glaze,.65f,.54f);
                    if(!detail){
                        Mat glass(0x4f5351);
                        if(!corner){
                            streetbays::distant(*this,style,side,floor,windows,width,offset,z,pitch,top?hall:white);
                            continue;
                        }else{
                            // Split the front of the far window band itself. Keep
                            // its four returns embedded in the wall and omit the buried back.
                            float end=width*.4485f,edge=pitch*.646f;
                            float leaf=side==2?pitch*.762f:pitch+bay*.123f;
                            V mid=v(0,-offset-.0565f,z),out=-hand*X;
                            auto strip=[&](float a,float b,float low,float high,Mat mat){
                                V l=mid+out*a,r=mid+out*b;
                                quad(l+Z*low,r+Z*low,r+Z*high,l+Z*high,mat,-Y);
                            };
                            if(side==2){
                                strip(-end,-pitch*.5f,-.645f,.645f,glass);
                                strip(-pitch*.5f,edge,-.645f,.645f,Mat(0x906f4d));
                            }else strip(-end,edge,-.645f,.645f,glass);
                            strip(edge,end,-.645f,-.304f,panel);
                            float rail=side==2?.169f:.403f;
                            strip(edge,leaf,-.304f,rail,panel);
                            strip(leaf,end,-.304f,rail,glass);
                            strip(edge,end,rail,.645f,fanlight);
                            for(float s:{-1.f,1.f}){
                                V l=mid+Z*(s*.645f),r=mid+X*(s*end),d=Y*.079f;
                                quad(l-X*end,l+X*end,l+X*end+d,l-X*end+d,glass,Z*s);
                                quad(r-Z*.645f,r+Z*.645f,r+Z*.645f+d,r-Z*.645f+d,glass,X*s);
                            }
                        }
                        for(int j=1;j<windows;j++)block(v((j-.5f*windows)*pitch,-offset-.073,z),v(pitch*.292,.094,1.42),top?hall:white);
                        continue;
                    }
                    if(floor>0)block(v(0,-offset-.047,z-1.62),v(width+.091,.207,.141),support);
                    bool balcony=(side==0||side==2)&&floor>0&&((style+floor)%3!=0);
                    for(int j=0;j<windows;j++){
                        float x=(j+.5f-windows*.5f)*pitch;
                        bool door=!floor&&side==0&&j==windows/2;
                        float half=door?1.16:.697f;
                        V center=v(x,-offset-.041,door?1.14f:z);
                        at(center,[&]{
                            // Use the bevel where it reads, on the front or rear
                            // ground and upper sashes. The small returns meet square.
                            bool dressed=(side==0||side==2)&&floor<2;
                            block(O,v(pitch*.816,.125,2*half+.15f),frame,dressed?.012f:0.f);
                            if(door){
                                block(-Y*.071,v(pitch*.717,.097,half*1.84),moss);
                                finishart::sash(*this,v(0,-.13,.475),v(pitch*.611,.039,.761),pane,style+side+3*j);
                                block(v(0,-.157,0),v(.062,.023,half*1.9),beamWood);
                                rod(v(.113,-.158,-.346),v(.113,-.158,.019),.023,pipe,7);
                            }else{
                                bool display=j==streetbays::counter(style,side,floor);
                                if(display){
                                    streetbays::showcase(*this,style,side,pitch,style+side+3*j,frame,pane);
                                }else if(corner&&side==2&&j==windows-1){
                                    // Divide the original glass face into coloured panes.
                                    // Keep the same solid, mullions and impact surfaces.
                                    V c=-Y*.058f,r=v(pitch*.739,.084,2*half)*.5f;
                                    V face=c-Y*r.y,u=X*r.x,h=Z*r.z,d=Y*(2*r.y);
                                    auto light=[&](float lo,float hi,float a,float b,Mat m){
                                        V l=face+X*lo,t=face+X*hi;
                                        quad(l+Z*b,t+Z*b,t+Z*a,l+Z*a,m,-Y);
                                    };
                                    float mullion=pitch*.238f;
                                    light(-r.x,r.x,-half,-.304f,panel.tint(.81f));
                                    light(-r.x,-mullion,-.304f,.169f,panel);
                                    light(-mullion,r.x,-.304f,.169f,pane);
                                    light(-r.x,-mullion,.169f,half,fanlight.tint(.76f));
                                    light(-mullion,0,.169f,half,fanlight);
                                    light(0,mullion,.169f,half,fanlight);
                                    light(mullion,r.x,.169f,half,fanlight.tint(.76f));
                                    for(float sign:{-1.f,1.f}){
                                        V a=face+u*sign,b=face+h*sign;
                                        quad(a-h,a+d-h,a+d+h,a+h,pane,X*sign);
                                        quad(b-u,b+u,b+u+d,b-u+d,pane,Z*sign);
                                    }
                                    V back=c+Y*r.y;
                                    quad(back-u-h,back-u+h,back+u+h,back+u-h,pane,Y);
                                }else finishart::sash(*this,-Y*.058,v(pitch*.739,.084,2*half),pane,
                                                       style+2*floor+3*j+side);
                                if(corner&&side==3&&j==0){
                                    float w=bay;
                                    Mat oak=wood(0xc68b51,.72f);
                                    // An inset glazed opening under a three-light transom.
                                    block(v(0,-.102f,.548f),v(w,.046f,.306f),fanlight);
                                    for(float s:{-1.f,1.f})
                                        block(v(s*w/6,-.133f,.547f),v(.042f,.038f,.32f),frame);
                                    block(v(0,-.111f,.38f),v(w+.056f,.132f,.079f),beamWood);
                                    // A worn ledge doubles as the lower runner. Short
                                    // knee braces tuck behind the old masonry sill line.
                                    block(v(0,-.081f,-.522f),v(w,.056f,.357f),panel.tint(.84f));
                                    block(v(0,-.118f,-.531f),v(.049f,.03f,.358f),frame);
                                    block(v(0,-.128f,-.337f),v(w+.081f,.162f,.079f),oak,.009f);
                                    for(float s:{-1.f,1.f}){
                                        V p=X*(s*w*.389f);
                                        beam(p+v(0,-.096f,-.556f),p+v(0,-.180f,-.36f),.057f,.052f,beamWood);
                                    }
                                    // The leaves run on separate tracks with a brass pull
                                    // on the sliding leaf. The stack sits away from the corner.
                                    float x=.038f*w;
                                    block(v(w*.331f,-.119f,.021f),v(w*.33f,.030f,.655f),panel.tint(.72f));
                                    block(v(x,-.152f,.021f),v(w*.322f,.026f,.655f),panel);
                                    for(float rail:{-.204f,.244f})
                                        block(v(x,-.169f,rail),v(w*.324f,.024f,.052f),panel.tint(1.17f));
                                    block(v(x-w*.123f,-.174f,.012f),v(.037f,.034f,.184f),brass(0xd49d56));
                                }else if(!display){
                                    for(int n=-1;n<=1;n++)block(v(n*pitch*.238,-.111,0),v(.039,.037,half*2.04f),frame);
                                    block(v(0,-.114,.169),v(pitch*.749,.042,.046),frame);
                                }
                                block(v(0,-.095,-half-.081),v(pitch*.889,.237,.11),plinth);
                            }
                        });
                    }
                    if(balcony){
                        float base=z-1.417;
                        block(v(0,-offset-.477,base),v(width-.245,.964,.145),support,.012);
                        block(v(0,-offset-.92,base+.943),v(width-.236,.085,.079),style%2?frame:iron);
                        if(style%2)block(v(0,-offset-.91,base+.259),v(width-.34,.095,.47),white);
                        for(int j=-8;j<=8;j++)
                            block(v(j*(width-.364f)/16.f,-offset-.914f,base+.492f),v(style%2?.079:.034,.052,.923),style%2?frame:iron);
                        for(int s:{-1,1})block(v(s*(width*.5f-.182f),-offset-.493,base+.932),v(.079,.901,.079),frame);
                        int home=style+floor;
                        if((home%2==0&&side==0)||(side==2&&home%4==1&&style!=4)){
                            streetbays::laundry(*this,v(0,-offset-.743f,z+.698f),width,style+side+floor*3);
                        }else if(side==2||home%4==3){
                            float hand=home%2?-1.f:1.f;
                            streetbays::windowBox(*this,v(width*.214f*hand,-offset-.82f,base+.98f),hand);
                        }
                    }
                }
                if(detail){
                    for(int s:{-1,1}){
                        float x=s*(width*.5f-.112f);
                        rod(v(x,-offset-.112,-1.1),v(x,-offset-.111,h-.06),.053,pipe,8);
                    }
                    if(side==0){
                        Mat cloth=Mat((style%4==1?0x335c71:style%4==3?0x42735b:0xa74329),Straw,.618,.69);
                        for(int n=0;n<15;n++){
                            float width1=(width-.482f)/15;
                            float x=(n-7)*width1;
                            at(trans(v(x,-offset-.723,2.519))*rx(.284),[&]{
                                Mat surface=n%2==0?cloth:Mat(0xf1d5a0,Straw);
                                finishart::field(*this,O,v(width1+.001,1.473,.052),surface.edge(1),n,true);
                                finishart::field(*this,v(0,-.707,-.117),v(width1,.051,.247),surface.edge(1),n);
                            });
                        }
                        float y=-offset-.237;
                        block(v(0,y,2.948),v(3.041,.163,.537),frame,.011);
                        letteringPanel(v(0,y-.085,2.948),X*(style%6==0?.517f:1.747f),Z*.411,streetbays::trade[style%6],frames[style%6]);
                        if(style%2==0)for(int a:{-1,1})lantern(v(a*(width*.5-.269),-offset-.836,1.916),.907,false);
                    }
                }
            };
            for(int s:{-1,1}){
                int id=s>0?0:2;
                at(rz(s>0?0:pi),[&]{side(w,d*.5f,id);});
                at(rz(s*pi/2),[&]{side(d,hx,s>0?1:3);});
            }
            if(!high){
                roof(v(0,0,h),w+.823,d+1.061,1.087f+(style%3)*.142f,tiles[style%6],detail);
                if(style%3>0){
                    V chimney=v(-hx*.61,1.687,h+.82);
                    block(chimney,v(.629,.716,1.87),brick);
                    block(chimney+Z*.941,v(.747,.812,.124),plinth);
                }
            }else{
                block(Z*h,v(w+.562,d+.573,.289),plinth);
                // Shared silhouettes, seated in the slab and cut with the parent tower.
                Mat patina=Mat(0x406c65,Roof,1.79,.82);
                if(style==9){
                    // A pair of sawtooth roof lights. The steep face admits light.
                    for(int i=0;i<2;i++){
                        V a=v(-3.39+i*3.434,-2.651,h+.125),b=a+X*3.295f;
                        V c=b-X*.534f+Z*(i?1.278f:1.61f),span=Y*5.302f;
                        tri(a,b,c,stucco);tri(a+span,c+span,b+span,stucco);
                        quad(a,c,c+span,a+span,patina);
                        quad(c,b,b+span,c+span,pane);
                        quad(a,a+span,b+span,b,plinth);
                        block(c+span*.5f+Z*.014f,v(.25,5.489,.14),beamWood);
                        if(detail)for(int j=0;j<=4;j++){
                            V p=span*(.008f+.246f*j);
                            beam(a+p,c+p,.073,.065,iron);
                            beam(c+p,b+p,.085,.071,frame);
                        }
                    }
                }else if(style==10){
                    // Offset stair enclosure and one seamed water tank.
                    V stair=v(-1.462,.846,h),tank=v(1.959,-.927,h);
                    block(stair+Z*.816f,v(3.246,3.744,1.493),brick);
                    block(stair+Z*1.662f,v(3.648,4.116,.314),patina);
                    int n=detail?18:7;
                    spin(tank,{{0,.106},{1.117,.106},{1.117,1.303}},steel(0x79938a,.54),n);
                    spin(tank,{{1.117,1.303},{1.213,1.303},{.216,1.741},{0,1.741}},iron,n);
                    if(detail){
                        for(float z:{.329f,1.177f})ring(tank+Z*z,Z,1.122,.032,iron,18,5);
                        for(int s:{-1,1}){
                            block(stair+v(0,1.883*s,.927),v(2.517,.052,.643),pane);
                            for(int j=-1;j<=1;j++)block(stair+v(.62*j,1.909*s,.927),v(.076,.053,.67),frame);
                        }
                    }
                }else{
                    // Stepped stone parapets around the lift house of the tallest store.
                    block(Z*(h+.369f),v(6.65,5.752,.54),stucco);
                    block(Z*(h+.858f),v(4.966,4.046,.517),moss);
                    block(Z*(h+1.396f),v(3.173,2.881,.617),stucco);
                    block(Z*(h+1.735f),v(3.51,3.216,.168),iron);
                    for(int s:{-1,1}){
                        block(v(0,1.454*s,h+1.397),v(1.79,.079,.391),pane);
                        if(detail)for(int j=-1;j<=1;j++)
                            block(v(.422*j,1.49*s,h+1.397),v(.071,.06,.431),plinth);
                    }
                }
                if(detail)rod(v(-1.71,1.13,h),v(-1.71,1.13,h+4.65),.03,pipe);
            }
        };
        size_t facadeStart=vertices.size();
        districtHome[style][0]=model([&]{home(true);});
        districtHome[style][1]=model([&]{home(false);});
        // Keep the mesh numbering (used by seeded fracture planes) intact.
        // No draw or LOD pays for furniture until the first hole opens.
        begin();
        roomLayer(style,floors,w,d,h,white,hall);
        finishart::finishWalls(*this,facadeStart);
        pending.count=uint32_t(indices.size())-pending.start;
        openHouse[style].rooms=pending;
    }
}
}

