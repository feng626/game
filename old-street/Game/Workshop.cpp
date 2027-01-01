#include "World.hpp"
namespace alley {
void Scene::shop(){
    Mat oak=wood(0xb77540,.50), walnut=wood(0x8a542e,.68),frame=paint(0x357265,1.18),
        aged=Mat(0xe9cca5,Plaster,2.46,.87), lower=Mat(0x538373,Plaster,1.95,.84),raw=steel(0xb5a18b,.41);
    part([&]{
        // Sample continuous grain inside the boards in 00C/00N. Stay clear
        // of both photographed joints and the shader's eight seams per tile.
        // Strip centre, first and last row at 2048, and a small correction
        // for the strip's average brightness in the window light.
        constexpr V4 stock[]={{90,780,1780,1.06f},{403,1204,2010,1.01f},{576,46,984,1.015f},
            {700,528,1560,.98f},{874,254,1255,.967f},{1189,143,1484,1.02f},
            {1352,52,990,.955f},{1658,251,1253,1.034f},{1970,1206,2006,.962f}};
        constexpr float pitch=.1575f;
        Random patina{38271};
        int slice=0;
        auto board=[&](int i,float lo,float hi){
            float x=i*pitch,mid=(lo+hi)*.5f;
            float x0=std::max(-2.69f,(i-.5f)*pitch),x1=std::min(2.69f,(i+.5f)*pitch);
            float traffic=(1-smooth(.22f,1.23f,fabsf(x)))*smooth(-4.36f,-2.96f,mid);
            // Undisturbed timber next to the skirting loses its sheen. Leave
            // the route through the rear crawl space clear of the dust line.
            float dust=std::max(smooth(2.28f,2.56f,fabsf(x)),
                (1-smooth(-5.43f,-4.96f,mid))*smooth(hatchHalf,hatchHalf+.26f,fabsf(x)));
            bool service=i==-5&&lo<=-2.21f&&hi> -2.21f;
            int color=service?0x91654a:blend(0x986f50,0xa47857,traffic);
            float variation=patina.rnd(.981f,1.024f);
            slice=(slice+1+patina.integer(int(std::size(stock))-1))%std::size(stock);
            V4 cut=stock[slice];
            // On Boards the full edge byte identifies these longitudinal floor strips.
            Mat grain=Mat(blend(color,0x8f7968,.36f*dust),Boards,1,.65f-.097f*traffic+.08f*dust)
                      .tint(variation*cut.w).edge(1.f);
            float height=std::min(cut.z-cut.y,(hi-lo)*patina.rnd(607,714));
            float start=patina.rnd(cut.y,cut.z-height);
            float width=patina.rnd(43,48)/pitch;
            // Shade the planed lip on the original plane. Even a small lift of
            // the deck changes where the shop's slanted fracture planes clip it.
            float lip=service?.0029f:patina.rnd(.00155f,.00212f);
            uint32_t first=uint32_t(vertices.size());
            for(int corner=0;corner<4;corner++){
                float sx=corner==0||corner==3?-1.f:1.f,sy=corner<2?-1.f:1.f;
                V edge=v(sx<0?x0:x1,sy<0?lo:hi,-.00015f);
                V top=edge+v(-sx*lip,-sy*lip);
                auto mapping=[&](V p){
                    return uv(cut.x+(p.x-x)*width*2,start+height*((hi-p.y)/(hi-lo)))/2048.f;
                };
                vertex(edge,unit(v(.149f*sx,.149f*sy,1)),mapping(edge),grain,service?.38f:.53f);
                vertex(top,Z,mapping(top),grain);
            }
            for(int k=0;k<4;k++){
                uint32_t a=first+2*k,b=first+2*((k+1)%4);
                quadI(a,b,b+1,a+1);
            }
            quadI(first+1,first+3,first+5,first+7);
            return service;
        };
        // Dulled copper washers at both ends of one old cable access board.
        // These are flush fittings, all in the original breakable floor mesh.
        auto screw=[&](V p,float angle,bool service){
            Mat metal=steel(service?0xb27847:0x886e57,service?.51f:.63f);
            float radius=service?.0061f:.0046f;
            at(trans(p)*rz(angle),[&]{
                if(service)spin(O,{{.0105f,-.00015f},{.0086f,.00037f},{.0057f,.00032f}},steel(0x865337,.65f),10);
                spin(O,{{radius,-.000387f},{radius*.91f,.00059f},{0,.00059f}},metal,8);
                V d=X*radius*.70f,b=Y*.00054f,c=Z*.00069f;
                quad(c-d-b,c+d-b,c+d+b,c-d+b,tire(),Z);
            });
        };
        for(int i=-18;i<19;++i){
            float x=i*pitch,last=-5.56f;
            V2 pendingAngles={};
            bool secured=false;
            auto lay=[&](float end,V2 angles){
                bool service=board(i,last,end);
                auto pair=[&](float y,V2 slots){
                    screw(v(x-.056f,y),slots.x,service);
                    screw(v(x+.056f,y),slots.y,service);
                };
                if(fabsf(x)<1.7f){
                    if(last> -5.56f&&!secured)pair(last+.018f,pendingAngles);
                    if(service)pair(end-.018f,angles);
                }
                last=end;pendingAngles=angles;secured=service;
            };
            // Keep the old shop-wide random stream, including hidden end cuts.
            for(float y=backWall+r.rnd(0,.73);y<.01f;y+=r.rnd(.95,1.34)){
                if(std::abs(i)==18){
                    // Outer returns are outside the lining. Retain the shell bounds.
                    block(v(x,y,.00013),v(.147,.0013,.00021),wood(0x47281a));
                    continue;
                }
                V2 angles={};
                if(fabsf(x)<1.7f)angles={r.rnd(-pi,pi),r.rnd(-pi,pi)};
                if(y<-.088f)lay(y,angles);
            }
            if(std::abs(i)<18)lay(.01f,{});
        }
        // Crawl-through below the tool board. A real opening, with the courtyard on its far side.
        for(int s:{-1,1}){
            float x=(2.78f+hatchHalf)*.5f*s;
            furnish(v(x,backWall-.06,1.61),v(2.78f-hatchHalf,.12,3.22),aged);
            block(v(x,backWall+.004,.55),v(2.78f-hatchHalf,.012,1.1),lower);
        }
        furnish(v(0,backWall-.06,2.038),v(hatchHalf*2,.12,2.365),aged);
        for(float s:{-1.f,1.f}){
            if(s>0){
                // Static returns still belong to the shop, in place of the
                // single east wall. The moving barrier belongs to sodaWorks().
                constexpr float centre=(fizz::inside+fizz::outside)*.5f;
                constexpr float depth=fizz::outside-fizz::inside;
                auto panel=[&](float a,float b){
                    float y=(a+b)*.5f;
                    furnish(v(centre,y,1.63f),v(depth,b-a,3.26f),aged);
                    block(v(shopHalf-.01f,y,.59f),v(.025f,b-a,1.18f),lower);
                    block(v(shopHalf-.03f,y,.081f),v(.08f,b-a,.163f),walnut,.005f);
                };
                panel(-5.51f,fizz::back);
                panel(fizz::front,.05f);
                furnish(v(centre,fizz::mouthY,(3.26f+fizz::lintel)*.5f),
                        v(depth,fizz::front-fizz::back,3.26f-fizz::lintel),aged);
                walls.back().binding=fizz::SideLintel;
                // The threshold itself is part of the moving door installation.
                // The raised handle tucks under the case behind the tool board.
                block(v(2.591f,fizz::mouthY,fizz::lintel+.13f),v(.079f,.96f,.26f),walnut);
            }else{
                using namespace darkroom;
                auto returnWall=[&](float a,float b){
                    float y=.5f*(a+b),len=b-a;
                    furnish(v(-2.685f,y,1.63),v(.115f,len,3.26f),aged);
                    block(v(-2.62f,y,.59f),v(.025f,len,1.18f),lower);
                    block(v(-2.6f,y,.081f),v(.08f,len,.163f),walnut,.005f);
                };
                returnWall(-5.51f,back);
                returnWall(front,.05f);
                furnish(v(-2.685f,(back+front)*.5f,2.37f),v(.115f,front-back,1.78f),aged);
                obstacle(v(-2.685f,(back+front)*.5f,.74f),v(.115f,front-back,1.48f));
                walls.back().binding=Whole;
            }
            // A fabric-sheathed cable held to the left skirting by tarnished
            // saddles. Return the ends into the masonry at the edge of the patch.
            if(s<0){
                V lead=v(s*(shopHalf-.075f),0,.091f);
                rod(lead-Y*5.37f,lead-Y*5.08f,.0064f,tire(0x433932),7);
                rod(lead-Y*3.44f,lead-Y*.11f,.0064f,tire(0x433932),7);
                for(float end:{-5.08f,-3.44f})rod(lead+Y*end,lead+Y*end-X*.076f,.007f,tire(0x433932),7);
                for(float y:{-5.16f,-3.39f,-2.88f,-2.26f,-1.62f,-1.03f,-.39f})
                    block(lead+v(.0035f,y),v(.017f,.016f,.034f),steel(0x936e48,.62f),.0018f);
            }
            for(float y:{-5.37f,-3.24f,-.11f})block(v(s*2.538,y,1.61),v(.171,.20,3.21),oak.rotUV(),.007);
        }
        block(v(0,-2.7,3.244),v(5.44,5.74,.13),Mat(0x96704b,Boards,2.46,.86));
        for(int k=0;k<7;k++)block(v(0,-5.4+.9*k,3.07),v(5.48,.146,.218),walnut,.009);
    });
    part([&]{
        // Green folding doors. Open glass lights above solid weathered panels.
        const Mat vermilion(0xb43b25,Plaster,2.46f,.87f),gold(0xffdb87,BoltPaint,.61f,.54f,.08f);
        auto stripe=[&](V p,float w,float h,Mat ink){
            V u=-X*(w*.5f),z=Z*(h*.5f);
            quad(p-u-z,p+u-z,p+u+z,p-u+z,ink,Y);
        };
        for(int side:{-1,1}){
            float s=side,c=s*(doorHalf+shopHalf)*.5f,span=shopHalf-doorHalf;
            if(side<0){
                obstacle(v(c,0,marquee::sill*.5f),v(span,.113,marquee::sill));
                obstacle(v(-shopHalf+span/6,0,1.5),v(span/3,.113,3));
                obstacle(v(marquee::x,0,(marquee::lintel+3)*.5f),v(1.10,.113,3-marquee::lintel));
            }
            else{
                obstacle(v(shopHalf-span/6,0,1.5),v(span/3,.113,3));
                obstacle(v(wicket::center,0,1.975),v(span*2/3,.113,2.05));
            }
            for(int k=0;k<3;k++){
                float w=span/3.f, x=s*(doorHalf+w*(k+.5f));
                Mat col=frame.tint(k==1?.86:1.04).pan(.12*k,.27*k);
                bool panel=side>0&&k<2;
                if(side<0&&k<2){
                    // Both lights in this bay are joined by a single paper
                    // cinema poster. Its copper frame and moving parts live
                    // with the projection gallery, never inside the wall.
                    // The stiles, rails and floor already cover the infill edges.
                    block(v(x,.004,.535),v(w,.051,1.07),col);
                    for(int j:{-1,1})block(v(x+j*(w-.051f)*.5f,0,.773),v(.054,.088,1.546),col,.0038f);
                    for(float z:{.077f,.977f,1.071f,1.511f,2.772f})block(v(x,0,z),v(w,.091,.074),col.rotUV(false),.003);
                    block(v(x,0,1.271),v(.027,.056,.42),col,.0021);
                    // Keep procedural weathering independent of the opening.
                    for(int i=0;i<15*3+32*3;i++)r.get();
                    continue;
                }
                if(!panel)block(v(x,.004,.533),v(w,.051,1.07),col);
                else block(v(x,.004,1.01),v(w,.051,.116),col,.003);
                // Set a narrow stop beside the sill, clear of the delivery slats.
                if(panel&&k==0){
                    float stop=wicket::low-doorHalf-.003f;
                    block(v(doorHalf+stop*.5f,0,.477),v(stop,.072,.954),col.tint(.84f),.001);
                }
                for(int j:{-1,1})block(v(x+j*(w-.051)*.5,0,panel?1.886:1.41),v(.054,.088,panel?1.868:2.82),col.tint(.91),.0038);
                for(float z:{.077f,.977f,1.071f,1.623f,2.155f,2.77f}){
                    if(panel&&z<.95f)continue;
                    float h=z<1.1?.092f:.045f;
                    block(v(x,0,z),v(w,.088,h),col.rotUV(false),.003);
                }
                block(v(x,.002,1.924),v(.027,.052,1.7),col,.004);
                for(float z:{1.13f,1.68f,2.21f})for(int t=0;t<5;t++){
                    // Putty at the bottom edge of the glass, thin remnants of paint
                    block(v(x+r.rnd(-.19,.19),-.029,z-.029+r.rnd(.013,.044)),v(r.rnd(.01,.05),.002,.002),Mat(0xbaa16f));
                }
                for(int j=0;j<32;j++){
                    float px=x+r.rnd(-.205,.205),pz=r.rnd(.18,.921);
                    float h=r.rnd(.002,.055);
                    float dx=r.rnd(.003,.02);
                    if(!panel)tri(v(px,-.022,pz),v(px+dx,-.022,pz+.004),v(px+.002,-.022,pz+h),wood(0xab8149,.28),-Y);
                }
                for(float z:{.216f,.836f,2.34f}){
                    if(panel&&z<.95f)continue;
                    float edge=x-s*w*.5;
                    rod(v(edge,-.049,z-.053),v(edge,-.049,z+.053),.0093,raw,14,-1,true);
                    block(v(edge+s*.03,-.047,z),v(.054,.008,.063),brass(0x9e7b50),.0023);
                }
            }
            // A stepped return on the room side of each fixed sash. Stay on
            // the timber, clear of the hinges, film poster and delivery flap.
            block(v(c,-.054,1.085),v(span-.08,.024,.038),frame.tint(1.23).rotUV(false),.004);
            block(v(s*(doorHalf+.034f),-.049,1.917),v(.034,.022,1.642),frame.tint(.78),.004);
            for(int i=0;i<3;i++){
                V edge=v(c+s*(.413f-.391f*i),-.0664f,1.101f);
                tri(edge-X*(.12f-.02f*i),edge-Z*.009f,edge+X*.055f,oak,-Y);
            }
            block(v(s*(shopHalf+.15),.028,1.56),v(.378,.39,3.12),aged,.014);
            block(v(s*(shopHalf-.043),-.11,1.54),v(.136,.18,3.06),walnut.rotUV(),.005);
            // Bookend the shop name with two painted jambs. Keep the bolt
            // above the blue street plate and outside the lantern hangers.
            V post=v(s*(shopHalf+.166f),.226f,1.59f);
            stripe(post,.306f,2.74f,vermilion);
            for(int k:{-1,1})stripe(post+v(0,.003f,k*1.28f),.306f,.098f,gold);
            streak(post+v(0,.003f,.742f),-Z*.786f,-X*.55f,gold);
        }
        // A low enamel version of the mobile shop's red lightning panel.
        // Seat the folded rim on the fixed mullion below the cinema window.
        V plaque=v(marquee::x,.052f,.525f);
        at(trans(plaque)*rx(-pi/2),[&]{
            shell(O,v(.932f,.634f,.018f),.061f,0,gold,1);
        });
        V face=plaque+Y*.012f;
        Mat red(0xac3622,Peeling,1.86f);
        stripe(face,.884f,.484f,red);
        for(int k:{-1,1}){
            V a=face+Z*(.242f*k),b=face+Z*(.293f*k),u=-X*k;
            quad(a-u*.442f,a+u*.442f,b+u*.391f,b-u*.391f,red,Y);
        }
        streak(face+Y*.003f,-X*.764f,Z*.846f,gold);
        block(v(0,0,2.926),v(5.64,.18,.25),frame.rotUV(false),.013);
        block(v(0,.132,3.09),v(6.15,.356,.228),walnut,.009);
        block(v(0,.092,3.217),v(5.76,.17,.275),aged);
        // A doubled indigo bench apron hangs on the fixed panel under the cinema window.
        // Keep it inside the original collision slab, on the same shard as its peg.
        at(v(-doorHalf-(shopHalf-doorHalf)/6,0),[&]{
            Mat canvas(0x487493,Denim,.0153f,.91f),hem(0x95aaa6,Denim,.0137f,.87f);
            Mat leather(0xb47e4a,Straw,.43f,.85f),iron(0x75472f,WornSteel,.3f,.55f,.37f);
            Mat thread(0xe5c696,Chalk,1,.89f);
            struct Row{float z,half,shift,slant;};
            constexpr Row cut[]={{.244,.171,-.014,.018},{.259,.174,-.013,.017},
                {.353,.187,-.008,.012},{.473,.191,.002,.009},{.49,.192,.004,.009},
                {.532,.19,.008,.006},{.561,.153,.011,.012},{.667,.111,.005,.005},
                {.723,.104,.001,.008},{.751,.102,-.003,.006},{.766,.10,-.003,.006}};
            constexpr float u[]={-1,-.94f,-.67f,-.51f,-.24f,0,.21f,.49f,.67f,.94f,1};
            // Creases fan out below the neck tape and gather under the pocket.
            constexpr float skirt[]={-.42f,.13f,.96f,-.71f,.31f,.85f,-.57f,.16f,.81f,-.44f,-.24f};
            constexpr float bib[]={-.34f,.68f,.86f,.12f,-.85f,-.17f,.81f,-.52f,.79f,.51f,-.33f};
            V cloth[11][11];
            float pleat[11][11];
            for(int j=0;j<=10;j++)for(int i=0;i<=10;i++){
                auto a=cut[j];
                float t=u[i],gather=smooth(.32f,.744f,a.z);
                float f=pleat[j][i]=mix(skirt[i],bib[i],gather);
                float sag=(1.f-t*t)*(j<=2?.021f:.009f);
                V p=v(a.shift+a.half*t,-.0345f-.009f*f,a.z+a.slant*t-sag);
                if(j<=2)p.z-=.013f*(1.f-smooth(0.f,.56f,fabsf(t+.24f)));
                if(j==10)p.y=-.028f-.003f*f;
                // One corner of the old repair was pulled out of square.
                if(i==6&&(j==7||j==8))p+=v(-.008f,0,j==7?-.009f:-.004f);
                if(i==8&&j==8)p.z+=.007f;
                cloth[j][i]=p;
            }
            for(int j=0;j<=10;j++)for(int i=0;i<=10;i++){
                V p=cloth[j][i];
                V du=cloth[j][std::min(i+1,10)]-cloth[j][std::max(0,i-1)];
                V dv=cloth[std::min(j+1,10)][i]-cloth[std::max(0,j-1)][i];
                bool border=i==0||i==10||j==0||j==10;
                Mat dye=(border?hem:canvas).tint(.87f+pleat[j][i]*.235f+.012f*j);
                float shade=(j==2&&i>=3&&i<=7)?.63f:(j==1||j==9)?.86f:1.f;
                auto k=vertex(p,unit(crossp(du,dv)),uv(p.x,p.z),dye,shade);
                if(!i||!j)continue;
                bool pocket=(j==3||j==4)&&i>=4&&i<=7,patch=j==8&&(i==7||i==8);
                if(!pocket&&!patch)quadI(k-12,k-11,k,k-1);
            }
            // A flat lining against the panel needs only the perimeter.
            auto lining=[](V p){p.y=-.023f;return p;};
            Mat inside=canvas.tint(.42f);
            uint32_t hub=vertex(v(0,-.023f,.515f),Y,uv(0,.515f),inside);
            auto edge=[&](V a,V b,bool strap=false){
                V c=lining(a),d=lining(b);
                auto k=vertex(c,Y,uv(c.x,c.z),inside);
                vertex(d,Y,uv(d.x,d.z),inside);
                triI(k,hub,k+1);
                if(!strap)quad(a,c,d,b,canvas.tint(.71f));
            };
            for(int i=0;i<10;i++){
                edge(cloth[0][i],cloth[0][i+1]);
                edge(cloth[10][i+1],cloth[10][i],i==1||i==8);
                edge(cloth[i+1][0],cloth[i][0]);edge(cloth[i][10],cloth[i+1][10]);
            }
            auto sew=[&](V a,V b,float half){
                V w=unit(crossp(Y,b-a))*half;
                a-=Y*.0018f;b-=Y*.0018f;
                quad(a+w,b+w,b-w,a-w,thread,-Y);
            };
            // Basting follows the actual rolled hem. Every interval stays
            // on one cloth panel so the stitches never bridge a fold.
            auto baste=[&](V a,V b){
                int steps=std::max(1,int(roundf(len(a-b)/.019f)));
                for(int k=0;k<steps;k++)
                    sew(mix(a,b,(k+.12f)/steps),mix(a,b,(k+.72f)/steps),.00146f);
            };
            for(int i=0;i<10;i++){
                baste(cloth[1][i],cloth[1][i+1]);
                if(i>0&&i<9){
                    baste(cloth[i][1],cloth[i+1][1]);
                    baste(cloth[i][9],cloth[i+1][9]);
                }
            }
            // Only the top lip is loose. The corners and bottom share
            // their exact vertices with the skirt, including the turn-up.
            constexpr float load[]={0.f,.93f,1.f,.51f,0.f};
            V belly[5],roll[5],lip[5];
            for(int k=0;k<5;k++){
                float pull=load[k];
                int i=k+3;
                auto bow=[&](V p,float depth){
                    p.y=mix(p.y,depth,pull);
                    p.z-=.041f*pull;
                    return p;
                };
                lip[k]=bow(cloth[4][i],-.0505f);
                roll[k]=bow(cloth[3][i],-.052f);
                belly[k]=mix(cloth[2][i],roll[k],pull>0?.54f:0.f);
                belly[k].y=mix(belly[k].y,-.053f,pull);
            }
            for(int k=0;k<4;k++){
                int i=k+3;
                V a=cloth[2][i],b=cloth[2][i+1],c=belly[k+1],d=belly[k];
                Mat bag=canvas.tint(.76f+.19f*load[k+1]);
                if(!k)tri(a,b,c,bag);
                else if(k==3)tri(a,b,d,bag);
                else quad(a,b,c,d,bag);
                quad(d,c,roll[k+1],roll[k],bag.tint(.82f));
                quad(roll[k],roll[k+1],lip[k+1],lip[k],hem.tint(.94f));
                V l=lip[k],r=lip[k+1],m=cloth[4][i+1],n=cloth[4][i];
                if(!k)tri(l,r,m,inside);
                else if(k==3)tri(l,r,n,inside);
                else quad(l,r,m,n,inside);
                V left=mix(roll[k],l,.52f),right=mix(roll[k+1],r,.52f);
                sew(mix(left,right,.16f),mix(left,right,.64f),.0019f);
                baste(a,b);
                if(!k||k==3){
                    V hinge=k?c:d;
                    V seam=k?b:a;
                    V corner=k?r:l;
                    if(len2(hinge-seam)>1.e-6f)baste(seam,hinge);
                    baste(hinge,corner);
                    ball(corner-Y*.0034f,v(.0084f,.0045f,.0084f),brass(0xc18746),8,5);
                }
            }
            // A short carpenter's pencil sits behind the loaded side.
            at(trans(v(-.02f,-.046f,.419f))*ry(-.23f),[&]{
                block(Z*.043f,v(.018f,.0055f,.086f),paint(0xcb872e));
                V tip=Z*.111f,w=X*.009f,d=Y*.00275f,o=Z*.086f;
                V corners[]={o+w-d,o+w+d,o-w+d,o-w-d};
                for(int k=0;k<4;k++){
                    V a=corners[k],b=corners[(k+1)%4];
                    V l=mix(a,tip,.71f),r=mix(b,tip,.71f);
                    quad(a,b,r,l,k%2?wood(0xe4be82):walnut);
                    tri(l,r,tip,tire());
                }
            });
            for(int i:{6,7}){
                V a=cloth[7][i],c=cloth[7][i+1],d=cloth[8][i+1],e=cloth[8][i];
                quad(a,c,d,e,Mat(i==6?0xac4634:0xc25b3e,Straw,.4f,.87f));
                for(float t:{.26f,.78f}){
                    V top=mix(e,d,t);
                    sew(mix(top,mix(a,c,t),.145f),mix(top,mix(cloth[9][i],cloth[9][i+1],t),.39f),.0026f);
                }
                sew(mix(a,c,.12f)+Z*.008f,mix(a,c,.64f)+Z*.008f,.0022f);
            }
            V peg=v(0,-.037f,.888f);
            block(peg+Y*.013f,v(.044f,.008f,.066f),iron);
            rod(peg+Y*.011f,peg-Y*.01f,.011f,iron,8);
            at(trans(peg)*rx(.5f*pi)*rz(-.37f),[&]{
                spin(O,{{.011f,.009f},{.021f,.011f},{.0175f,.017f},{0,.017f}},brass(0xbc884c),9);
                V h=Z*.0175f,w=X*.011f,t=Y*.0022f;
                quad(h-w-t,h+w-t,h+w+t,h-w+t,iron,Z);
            });
            V back=Y*.003f,neck=peg+Z*.011f,crown=peg+Z*.032f;
            V innerL=neck-X*.009f,innerR=neck+X*.009f,left=crown-X*.029f,right=crown+X*.029f;
            quad(innerL,innerR,right,left,leather);
            quad(left+back,right+back,innerR+back,innerL+back,leather);
            quad(innerL,innerL+back,innerR+back,innerR,iron);
            quad(right,right+back,left+back,left,hem);
            for(int s:{-1,1}){
                int i=s<0?1:8;
                V a=cloth[10][i],c=cloth[10][i+1],ra=lining(a),rc=lining(c);
                auto tape=[&](V d,V e,Mat tint){
                    quad(a,c,d,e,tint);
                    quad(e+back,d+back,rc,ra,tint);
                    quad(c,rc,d+back,d,leather);quad(e,e+back,ra,a,leather);
                    a=e;c=d;ra=e+back;rc=d+back;
                };
                V crease=mix((a+c)*.5f,neck,.54f)+v(s*.009f,-.005f,-.005f);
                V half=v(.0125f,.0025f,s*.006f);
                tape(crease+half,crease-half,leather);
                sew(mix(a,c,.16f),mix(a,c,.84f),.0027f);
                tape(s<0?innerL:right,s<0?left:innerR,leather.tint(.74f));
            }
        });
    });
    shopID=link(K::Workshop,v(0,-2.69),v(5.39,5.60,4.83),0,0);
    // The last panels actually swing on their iron pins as the toy approaches.
    for(int side:{-1,1})shutter[side>0]=model([&]{
        float w=shutterWidth,x=-side*w*.5f,hand=-side*(w-.062);
        Mat col=paint(side==-1?0x437968:0x34685e,.89).pan(.122*side,.354);
        // Four tongue-and-groove boards sit between the stiles. Cut into
        // both faces, including the side seen when coming back from the street.
        // The four open edges stop inside the rails and the two solid uprights.
        constexpr float joint[]={.047f,.147f,.252f,.348f,.461f};
        constexpr float stain[]={.977f,1.042f,.945f,1.015f};
        Random flecks{unsigned(side+411)};
        for(int face:{-1,1}){
            auto point=[&](float u,float depth,float h){return v(-side*u,face*depth,h);};
            auto flute=[&](float a,float d,float b,float e,Mat m){
                V l=point(a,d,.179f),r=point(b,e,.179f),up=Z*.818f;
                if(side==face)quad(l,r,r+up,l+up,m);
                else quad(r,l,l+up,r+up,m);
            };
            for(int j=0;j<4;j++){
                float u=joint[j],l=u+.0034f,r=joint[j+1]-.0034f;
                Mat panel=col.tint(stain[side<0?j:3-j]).pan(.177f*j,.283f*side);
                if(j){
                    flute(u-.0034f,.0265f,u,.0234f,col.tint(.56f));
                    flute(u,.0234f,l,.0265f,j==1&&side<0?wood(0x9e6e42,.38f).rotUV():panel.tint(.82f));
                }
                flute(l,.0265f,r,.0265f,panel);
                // Paint lifts along a few grain lines where the battens meet the panel.
                for(int k=0;k<3;k++){
                    float z=k==0?.836f:.274f;
                    float length=flecks.rnd(.022f,.079f)*(k==0?-1.f:1.f);
                    V q=point(l+flecks.rnd(.006f,.021f),.027f,z);
                    V d=X*((k==0?face:-face)*flecks.rnd(.002f,.005f));
                    tri(q,q+d,q+Z*length-X*.0018f,wood(0xaf804e,.18f).rotUV(),face*Y);
                }
            }
        }
        for(int k:{-1,1}){
            block(v(x+k*(w-.056f)*.5f,0,1.449),v(.057,.085,2.614),col.tint(.94),.0037);
            for(float z:{.257f,.853f})block(v(x,k*.033,z),v(w-.072,.024,.033),col.tint(1.03).rotUV(false),.002);
        }
        for(float z:{.179f,.997f,1.078f,1.627f,2.159f,2.734f}){
            block(v(x,0,z),v(w,.086,z<1.1?.081:.046),col.rotUV(false),.003);
        }
        block(v(x,0,1.91),v(.029,.047,1.658),col,.003);
        for(float z:{.229f,.83f,2.318f}) {
            rod(v(0,0,z-.074),v(0,0,z+.074),.012,raw,12,-1,true);
            // Fold the strap around the stile into the pin. The two lower
            // tongues land on the rails; leave the glass above them clear.
            bool repair=side<0&&z<.3f;
            Mat iron(repair?0x695042:0x896645,WornSteel,.24f,.57f,.34f);
            Mat edge(0xb18b5a,WornSteel,.24f,.49f,.42f);
            auto p=[&](float u,float depth,float h){return v(-side*u,-depth,z+h);};
            auto panel=[&](V a,V b,V c,V d,Mat m){
                if(side<0)quad(a,b,c,d,m);else quad(d,c,b,a,m);
            };
            using Section=std::array<V,4>;
            auto fold=[&](float u,float y,float inner,float back,float low,float high){
                return Section{p(u,y,low),p(u,y,high),p(inner,back,high),p(inner,back,low)};
            };
            Section last=fold(-.0018f,.009f,.004f,.009f,-.021f,.021f);
            auto carry=[&](Section next){
                for(int i=0;i<4;i++){
                    int j=(i+1)%4;
                    panel(last[i],next[i],next[j],last[j],i==1?edge:i==3?iron.tint(.67f):iron);
                }
                last=next;
            };
            auto leaf=[&](float x,float h,float r){carry(fold(x,.049f,x,.0415f,h-r,h+r));};
            carry(fold(-.0045f,.039f,.002f,.039f,-.025f,.025f));
            carry(fold(.003f,.049f,.007f,.0415f,-.028f,.028f));
            leaf(.044f,0,.028f);
            auto screw=[&](float x,float h,float slot,Mat m){
                at(trans(p(x,.049f,h))*rx(pi/2)*rz(slot),[&]{
                    spin(O,{{.0068f,-.0006f},{.0054f,.002f}},m,8);
                    V c=Z*.002f;
                    for(int i=0;i<8;i++)
                        tri(c,c+across(-i*tau/8)*.0054f,c+across(-(i+1)*tau/8)*.0054f,m,Z);
                    block(c,v(.008f,.00182f,.0008f),Mat(0x412f24));
                });
            };
            Mat head=steel(0xc89961,.57f);
            screw(.026f,-.013f,-.42f*side,head);
            screw(.027f,.013f,.81f*side,head);
            if(z<1.f){
                float h=(z<.3f?.257f:.853f)-z;
                float end=repair?.181f:z<.3f?.147f:.117f;
                leaf(.076f,h,.013f);leaf(end-.009f,h,.012f);leaf(end,h,.004f);
                screw(end-.023f,h,repair?1.38f:.18f,repair?raw:head);
            }else leaf(.052f,0,.019f);
            panel(last[0],last[3],last[2],last[1],edge);
        }
        // Bridge the hinge barrels with a dark painted bead. Both ends
        // finish inside the pins and turn with the right shutter.
        if(side>0)rod(Z*.299f,Z*.760f,.009f,col.tint(.78f),8);
        block(v(hand,-.047,1.011),v(.048,.011,.224),brass(0x725534),.0034);
        line({v(hand,-.046,.964),v(hand,-.095,.987),v(hand,-.095,1.084),v(hand,-.046,1.114)},.0106,brass(0xb98751),10);
        for(float z:{.926f,1.094f})at(trans(v(hand,-.054,z))*rx(pi/2),[&]{bolts(O,.0051,brass());});
        // Scuff from a boot pushing the free end. The right leaf has a
        // scarfed-in strip of old wood set flush with the inner kick rail.
        for(int face:{-1,1}){
            V n=Y*face;
            V top=v(-side*(side>0?.385f:.329f),face*.04352f,.211f);
            V along=-X*face;
            Mat worn=wood(face<0?0xb08252:0x966d40,.27f);
            if(side>0&&face<0){
                V p=top-along*.055f-Z*.026f,a=along*.096f;
                quad(p,p+a,p+a+along*.013f+Z*.029f,p+along*.019f+Z*.029f,wood(0x8a5f39,.33f),n);
                V q=p+n*.00038f+along*.021f+Z*.022f;
                tri(q,q+along*.061f,q+Z*.003f,worn,n);
            }
            for(int j=0;j<6;j++){
                float width=flecks.rnd(.018f,.078f),h=flecks.rnd(.002f,.006f);
                V q=top+along*flecks.rnd(-.043f,.015f)-Z*(.034f+j*.0044f);
                tri(q,q+along*width-Z*.003f,q+Z*h,worn,n);
            }
        }
    });
    int a=mark(),w=(int)walls.size();
    // The bench stays solid for the player. Pieces blocking the view fade
    // in CityDraw so a narrow leg cannot kick the camera straight overhead.
    part([&]{
        float bx=-.037f,cy=-3.482f;
        for(int sx:{-1,1})for(int sy:{-1,1}){
            float x=bx+sx*.682f,y=cy+sy*.45f;
            V foot=v(x+sx*.086,y+sy*.042,0);
            V cap=v(x,y,.855);
            // Saw the splayed feet level. Slide only the bottom bevel along
            // the existing grain so all four corners meet the plank floor.
            size_t first=vertices.size();
            beam(foot,cap,.122,.135,oak.rotUV(),.0063,X);
            V axis=unit(cap-foot);
            for(size_t i=first;i<vertices.size();i++){
                auto& corner=vertices[i];
                if(corner.p.z>.02f)continue;
                V p=v(corner.p.x,corner.p.y,corner.p.z);
                float seat=dotp(p-foot,axis)-.001f;
                p+=axis*((seat-p.z)/axis.z);
                corner.p={p.x,p.y,p.z};
                pending.bounds.add(p);
            }
            obstacle((cap+foot)*.5f,v(.135,.15,.86),false);
            block(v(x,y,.724),v(.145,.15,.072),walnut,.005);
            // Seat both washers on the raked face, inboard of the side rails.
            M upright=along(foot,cap,X)*rz(-pi*.5f);
            auto height=[&](float z){return (z-.5f*cap.z)/axis.z;};
            for(float h:{.66f,.783f}){
                V seat=v(-.028f*sx,-.061f,height(h));
                at(upright*trans(seat)*rx(.5f*pi)*rz(sx*sy*(h<.7f?.61f:-.28f)),[&]{
                    spin(O,{{.015f,-.001f},{.014f,.0015f},{.011f,.0015f}},steel(0x645344,.62f),9);
                    spin(O,{{.011f,.0015f},{.009f,.0045f},{0,.0045f}},raw,9);
                    quad(v(-.007f,-.0012f,.0048f),v(.007f,-.0012f,.0048f),
                         v(.007f,.0012f,.0048f),v(-.007f,.0012f,.0048f),tire(),Z);
                });
            }
            if(sy>0){
                // The low stretcher runs through the post. A cross pin shows
                // from inside the passage, a wedged end on the return trip.
                at(upright*trans(v(-sx*.0675f,0,height(.27f)))*ry(-sx*.5f*pi),[&]{
                    spin(O,{{.018f,-.001f},{.016f,.001f}},walnut,9);
                    spin(O,{{.016f,.001f},{.013f,.004f},{0,.004f}},wood(0xd49959,.18f),9);
                });
                at(upright*trans(v(0,.061f,height(.27f)))*rx(-.5f*pi),[&]{
                    block(-Z*.021f,v(.074f,.052f,.044f),walnut.tint(.55f));
                    block(Z*.002f,v(.066f,.045f,.01f),wood(0xcb9157,.21f),.002f);
                    V a=v(.006f*sx,-.019f,.0073f);
                    tri(a-X*.004f,a+X*.004f,a+Y*.038f+X*.006f,walnut.tint(.67f),Z);
                });
            }
            // One bent shoe supports the knee of the repaired left upright. Work in
            // the leg's own frame so the iron follows both the rake and the corner.
            if(sx<0&&sy>0)at(upright*trans(Z*(.598f-.5f*len(cap-foot))),[&]{
                Mat iron(0x40605b,WornSteel,.291f,.58f,.31f),edge(0x988263,WornSteel,.41f,.55f,.45f);
                struct Bend{V p,n;float bottom,top;};
                V bevel=unit(X-Y);
                const Bend path[]={
                    {v(-.049,-.065),-Y,-.015,.014},{v(-.037,-.065),-Y,-.027,.026},
                    {v(.0612,-.065),-Y,-.027,.026},{v(.064,-.0638),unit(bevel-Y),-.027,.026},
                    {v(.0703,-.0575),unit(bevel+X),-.027,.026},{v(.0715,-.0547),X,-.027,.026},
                    {v(.0715,-.014),X,-.027,.026},{v(.0715,.001),X,-.027,.001},
                    {v(.0715,.042),X,-.027,.001},{v(.0715,.048),X,-.021,.001}};
                V last[4];
                for(int i=0;i<int(std::size(path));i++){
                    auto [p,n,lo,hi]=path[i];
                    V inset=p-n*.0048f;
                    V next[]={p+Z*lo,p+Z*hi,inset+Z*hi,inset+Z*lo};
                    if(!i)quad(next[0],next[1],next[2],next[3],edge);
                    else for(int j=0;j<4;j++){
                        int k=(j+1)%4;
                        Mat face=j==0?(i==3||i==5?edge:iron):j==1?edge:iron.tint(.67f);
                        quad(last[j],next[j],next[k],last[k],face);
                    }
                    std::copy_n(next,4,last);
                }
                quad(last[3],last[2],last[1],last[0],edge);
                // A folded tongue beds into the lower, sloping face of the wooden brace.
                beam(v(.068,.026,.0005),v(.103,.028,.0435),.0044f,.034f,iron,0,Y);

                // Slotted brass heads with two raised cheeks over a dark washer.
                auto screw=[&](M axis,float angle,Mat head){
                    at(axis*rz(angle),[&]{
                        Mat washer(0x483c32,WornSteel,.18f,.66f,.30f);
                        spin(O,{{.0146f,-.001f},{.0123f,.002f}},washer,12);
                        V base=Z*.002f;
                        for(int i=0;i<12;i++)
                            tri(base,base+across(-tau*i/12)*.0123f,base+across(-tau*(i+1)/12)*.0123f,washer,Z);
                        for(int s:{-1,1}){
                            V rim[7],top[7];
                            for(int j=0;j<=6;j++){
                                V d=across(-.121f-(pi-.242f)*j/6)*s;
                                rim[j]=base+d*.0115f;
                                top[j]=Z*.0048f+d*.0092f;
                                if(j)quad(rim[j-1],rim[j],top[j],top[j-1],head);
                                if(j>=2)tri(top[0],top[j-1],top[j],head,Z);
                            }
                            quad(rim[6],rim[0],top[0],top[6],washer);
                        }
                    });
                };
                screw(basis(X,Z,-Y,v(.003,-.065,.001)),-.48f,brass(0xc0985e));
                screw(basis(Y,Z,X,v(.0715,-.033,-.002)),.176f,brass(0xa58353));
            });
        }
        for(float s:{-1.f,1.f}){
            block(v(bx+.728*s,cy,.27),v(.079,1.01,.066),walnut,.004);
            block(v(bx+.728*s,cy,.769),v(.083,1.01,.122),oak,.006);
            block(v(bx,cy+.45*s,.795),v(1.485,.072,.118),oak,.004);
            // Front knee braces clear the radio and leave the centre open.
            V heel=v(bx+s*.704f,cy+.489f,.56f),end=v(bx+s*.49f,cy+.489f,.775f);
            beam(heel,end,.046f,.053f,walnut,.004f,Y);
            // The brace stands proud of the apron. Bend a strap over the
            // step so one screw seats in each piece of timber.
            Mat iron(s<0?0x42615a:0x58635a,WornSteel,.27f,.61f,.32f);
            auto seat=[&](float u,float d){return v(bx+s*(.49f+u),cy+d,.758f);};
            auto section=[&](V q){
                V a=seat(q.x,q.y),z=Z*q.z,back=Y*.0045f;
                return std::array<V,4>{a-z,a+z,a+z-back,a-z-back};
            };
            auto fold=[&](V p,V q,V r,V t,Mat m){
                if(s>0)quad(p,q,r,t,m);else quad(t,r,q,p,m);
            };
            auto last=section(v(.036f,.519f,.009f));
            fold(last[0],last[1],last[2],last[3],iron);
            for(V d:{v(.029f,.519f,.017f),v(-.034f,.519f,.017f),v(-.039f,.516f,.017f),
                     v(-.058f,.491f,.017f),v(-.063f,.489f,.017f),v(-.127f,.489f,.017f),
                     v(-.134f,.489f,.01f)}){
                auto next=section(d);
                for(int j=0;j<4;j++){
                    int k=(j+1)%4;
                    fold(last[j],next[j],next[k],last[k],j==1?raw:iron);
                }
                last=next;
            }
            fold(last[3],last[2],last[1],last[0],iron);
            for(int j=0;j<2;j++){
                V p=j?seat(-.105f,.489f):seat(.016f,.519f);
                at(trans(p)*rx(-pi*.5f)*rz(j?.81f*s:-.27f),[&]{
                    spin(O,{{.011f,-.0006f},{.0083f,.0033f},{0,.0033f}},j?raw:brass(0xa4855d),6);
                    V a=Z*.0037f,u=X*.0064f,t=Y*.0013f;
                    quad(a-u-t,a+u-t,a+u+t,a-u+t,tire(0x443629),Z);
                });
            }
        }
        // Long strips with a tight joint below each bevel. Keep the original
        // single worktop blocker, even when looking up through the broken deck.
        obstacle(v(bx,cy,.889),v(1.63,1.26,.084),false);
        constexpr float cut[]={-.63f,-.38f,-.136f,.127f,.371f,.63f};
        constexpr int grain[]={0xa46e43,0xb67847,0xae7142,0xa66a40,0xb67d4b};
        for(int i=0;i<5;i++){
            float l=cut[i]-(i?.0003f:0),r=cut[i+1]+(i!=4?.0003f:0);
            block(v(bx,cy+(l+r)*.5f,.889f),v(1.63f,r-l,.084f),wood(grain[i],.72f).pan(.317f*i,0),.0045f);
        }
        block(v(bx,cy-.61,.894),v(1.59,.047,.062),Mat(0x516d63,WornSteel),.002);
        // A five-way terminal strip fixed to the bench. One ceramic bush
        // has been replaced, with a copper bridge under the pair of caps.
        at(v(bx-.101f,cy+.14f,.931f),[&]{
            block(Z*.024f,v(.62f,.092f,.05f),paint(0x415e53,.51f),.004f);
            block(v(.198f,0,.071f),v(.144f,.018f,.006f),brass(0xad703d));
            for(int i=-2;i<=2;i++){
                V p=X*(i*.132f);
                Mat glaze(i==1?0xd1b785:0x819583,Glaze,.19f,.43f);
                spin(p,{{.041f,.048f},{.034f,.069f},{.022f,.069f}},glaze,8);
                spin(p,{{.022f,.069f},{.019f,.087f},{0,.087f}},steel(0x856345,.61f),8);
                V a=p+Z*.0876f,u=across(i*.93f)*.014f,t=crossp(Z,u)*.16f;
                quad(a-u-t,a+u-t,a+u+t,a-u+t,tire(0x35271e),Z);
            }
        });
    });
    benchID=link(K::Bench,v(-.037,-3.482),v(1.64,1.26,.93),a,w);
    sites[benchID].collision=false;
}
}
namespace alley {
void Scene::fittings(){
    int a=mark(),w=(int)walls.size();
    const Mat oak=wood(0xbd7f46,.84),red=lacquer(0xb42720),iron=steel(0x786657,.45),silver=steel(0xeacda3),
        tin=Mat(0x47716f,WornSteel,.61,.44,.29),dark=Mat(0x201b17),walnut=wood(0x865331),
        cable=tire(0x332a26),brassWire=brass(0xd47937);
    // Bank of small parts drawers, rotated slightly into the sight line
    auto cabinet=bin::cabinet();
    part([&]{
        at(cabinet,[&]{
            auto steelBody=Mat(0x443d33,WornSteel,.72);
            block(v(0,0,.558),v(1.39,.64,.69),steelBody,.012);
            block(v(0,.140,.112),v(1.39,.36,.219),steelBody,.009);
            block(v(0,-.189,.031),v(1.39,.305,.043),steelBody,.004);
            for(int x:{-3,-1,1,3})block(v(x*.218,-.176,.137),v(.012,.276,.169),tin,.002);
            for(int k:{-1,1}){
                block(v(.68*k,-.037,.457),v(.031,.647,.89),tin.tint(.77),.007);
                // The pressed panel stands 4 mm proud of the folded side.
                block(v(.695*k,-.048,.451),v(.009,.528,.728),tin,.003);
            }
            for(int i=0;i<5;i++)for(int j=0;j<3;j++){
                // Preserve the artist's patina sequence above the three sliding trays.
                if(i==0){for(int t=0;t<43;t++)r.get();continue;}
                float x=(j-1)*.436,z=i*.163+.134;
                float y=(i==2&&j==2?-.46:-.337f);
                block(v(x,y+.136,z),v(.416,.293,.121),walnut,.002);
                block(v(x,y-.012,z),v(.425,.033,.152),tin.pan(r.rnd(),r.rnd()).tint(r.rnd(.91,1.19)),.005);
                block(v(x,y-.03,z-.018),v(.144,.008,.052),iron,.004);
                block(v(x,y-.035,z-.018),v(.119,.004,.034),Mat(i==3?0xc4a470:0xe1c592));
                for(int k=0;k<9;k++)block(v(x-.041+k*.01,y-.0375,z-.018),v(.003,.0009,r.rnd(.004,.017)),dark);
                line({v(x-.058,y-.029,z+.037),v(x-.055,y-.069,z+.037),v(x+.055,y-.069,z+.037),v(x+.058,y-.029,z+.037)},.009,silver,9);
                for(float side:{-.193f,.193f})rod(v(x+side,y-.028,z+.041),v(x+side,y-.033,z+.041),.0052,iron,6,-1,true);
                for(int t=0;t<11;t++){
                    V p=v(x+r.rnd(-.198,.198),y-.029,z+r.rnd(-.07,.07));
                    tri(p-X*.004,p+X*.003,p+Z*r.rnd(.001,.017),iron,-Y);
                }
            }
            block(v(0,0,.933),v(1.46,.741,.077),oak,.008);
            // This cheek faces the opening in the radio. A ring spanner and
            // red-handled pliers share the cabinet mesh and leave all three
            // moving trays below them. The worktop overhang covers the hooks.
            Mat tool=steel(0xc8c5ac,.47f),grip=lacquer(0xa53823,.56f);
            block(v(.699,-.047,.737),v(.009,.526,.064),walnut,.003);
            block(v(.704,-.047,.76),v(.004,.518,.008),oak);
            auto peg=[&](float y){
                at(trans(v(.7f,y,.733f))*ry(.5f*pi),[&]{
                    spin(O,{{.009f,.001f},{.009f,.024f}},iron,8);
                    spin(O,{{.009f,.024f},{.014f,.024f},{.012f,.028f},{0,.028f}},brass(0xbf894c),8);
                });
            };
            // Follow the two edges of a forged blank in the YZ plane.
            // Keep the inner flats darker than the polished cheek.
            struct Cut{float y0,z0,y1,z1;};
            auto forge=[&](std::initializer_list<Cut> cuts){
                V h=X*.007f,a=O,b=O;
                bool first=true;
                for(auto [y0,z0,y1,z1]:cuts){
                    V c=v(0,y0,z0),d=v(0,y1,z1);
                    if(first)quad(c-h,d-h,d+h,c+h,iron);
                    else{
                        quad(a+h,b+h,d+h,c+h,tool);
                        quad(b-h,a-h,c-h,d-h,tool);
                        quad(a-h,a+h,c+h,c-h,tool.tint(.84f));
                        quad(b+h,b-h,d-h,d+h,iron);
                    }
                    a=c;b=d;first=false;
                }
                quad(a+h,b+h,b-h,a-h,iron);
            };
            peg(-.172f);
            V eye=v(.714f,-.172f,.713f),fork=eye+v(0,.022f,-.364f);
            at(trans(eye)*ry(.5f*pi)*rz(pi/12),[&]{
                spin(O,{{.03f,-.007f},{.045f,-.007f},{.049f,-.003f},
                        {.049f,.004f},{.044f,.009f},{.03f,.009f}},tool,12);
                spin(O,{{.03f,.009f},{.03f,-.007f}},iron,12,false);
            });
            beam(eye-Z*.036f,fork+Z*.046f,.034f,.014f,tool,.004f,X);
            beam(eye+v(.007f,-.001f,-.079f),fork+v(.007f,-.001f,.093f),.013f,.002f,iron,0,X);
            // Cant the open end towards the aisle. Leave a flat bearing face
            // on either side of the throat, even at the oblique doorway view.
            at(trans(fork)*rz(-.079f)*rx(-.216f),[&]{
                forge({{-.046f,-.047f,-.034f,-.049f},{-.063f,-.018f,-.034f,-.022f},
                       {-.061f,.014f,-.034f,.008f},{-.041f,.043f,-.018f,.023f},
                       {-.017f,.058f,-.008f,.023f},{.017f,.058f,.008f,.023f},
                       {.044f,.041f,.019f,.023f},{.061f,.014f,.034f,.008f},
                       {.062f,-.019f,.034f,-.022f},{.046f,-.049f,.034f,-.051f}});
            });
            // The jaws close above the peg. Each steel arm continues through
            // the pivot into the opposite dipped handle.
            peg(.066f);
            V pivot=v(.714f,.066f,.614f);
            for(float turn:{0.f,pi})at(trans(pivot)*rz(turn),[&]{
                forge({{-.056f,-.094f,-.034f,-.094f},{-.051f,-.071f,-.025f,-.071f},
                       {-.033f,-.031f,-.002f,-.031f},{.002f,.03f,.032f,.03f},
                       {.008f,.054f,.035f,.054f},{.014f,.078f,.032f,.078f},
                       {.009f,.119f,.027f,.119f},{.0065f,.1255f,.024f,.1255f},
                       {.005f,.141f,.02f,.141f}});
                // One sweep per grip, including the turned-in heel. Depth
                // below the rivet, offset from centre, then the two radii.
                constexpr V4 sleeve[]={{.07f,.038f,.009f,.015f},{.078f,.041f,.012f,.023f},
                    {.091f,.046f,.012f,.022f},{.109f,.05f,.011f,.017f},{.192f,.067f,.012f,.019f},
                    {.266f,.081f,.013f,.021f},{.3f,.081f,.012f,.021f},{.32f,.074f,.011f,.018f},
                    {.331f,.069f,.007f,.01f}};
                constexpr int last=int(std::size(sleeve))-1,n=7;
                uint32_t first=uint32_t(vertices.size());
                for(int i=0;i<=last;i++)for(int j=0;j<n;j++){
                    float t=tau*j/n,c=cosf(t),s=sinf(t);
                    auto point=[&](V4 q){return v(c*q.z,s*q.w-q.y,-q.x);};
                    V4 row=sleeve[i];
                    V down=point(sleeve[std::min(i+1,last)])-point(sleeve[std::max(i-1,0)]);
                    V normal=unit(crossp(down,v(-s*row.z,c*row.w)));
                    Mat worn=grip;
                    if(i==1)worn.col=0xbb4c2c;
                    if(i==4&&s<0.f)worn.col=0xc55b34;
                    if(i==0||i==last)worn.col=0x662b22;
                    auto k=vertex(point(row),normal,uv(.015f*t,row.x),worn);
                    if(i&&j)quadI(k-n-1,k-1,k,k-n);
                    if(i&&j==n-1)quadI(k-n,k,k+1-n,k+1-2*n);
                }
                for(int j=1;j<n-1;j++){
                    uint32_t end=first+last*n;
                    triI(first,first+j,first+j+1);
                    triI(end,end+j+1,end+j);
                }
            });
            at(trans(pivot)*ry(.5f*pi),[&]{
                spin(O,{{0,-.011f},{.034f,-.011f},{.036f,.007f},{.03f,.01f},{.014f,.01f}},tool,12);
                spin(O,{{.014f,.01f},{.012f,.014f},{0,.014f}},iron,12);
            });
            for(int k=0;k<2;k++){
                V p=v(-.29,.02,.995+.20*k);Mat c=k==1?tin.tint(.68):iron;
                block(p+Z*.063,v(.616,.395,.167),c,.012);
                block(p+Z*.158,v(.627,.401,.051),c.tint(1.22),.009);
                for(int s:{1,-1})block(p+v(s*.21,-.209,.125),v(.037,.019,.083),brass(),.003);
            }
            for(int j=0;j<4;j++){
                block(v(.549,.02,.991+.04*j),v(.20,.24,.036),j%2?red:walnut,.004);
            }
        });
    });
    obstacle(pt(cabinet,v(0,-.025,.49)),v(1.42,.70,.99),true,bin::yaw);
    still(thermos,cabinet*trans(v(.273,-.16,.972))*rz(.33)*scale(1.22f));
    // Coil of annealed wire, flat spanners and spring tray
    int cabinetID=link(K::Cabinet,pt(cabinet),v(1.45,.91,1.38),a,w);
    chestID=cabinetID;sites[cabinetID].collision=false;a=mark();w=(int)walls.size();
    // A turned hardwood centre and three continuous lengths of enamelled
    // wire. All four states alias the same vertices and draw in one call.
    pickups[CableDrum]=model([&]{
        for(float z:{.019f,.349f})
            spin(Z*z,{{.043,-.0185},{.191,-.0185},{.195,-.0145},{.195,.0145},
                      {.191,.0185},{.043,.0185}},walnut,28);
        spin(O,{{.043,.3675},{.038,.362},{.038,.006},{.043,.0005}},iron,28);
        spin(O,{{.15,.0375},{.148,.0405},{.148,.3275},{.15,.3305}},wood(0x774127,.36f),28);
        // Inlaid stripes are uncovered with their band of wire.
        for(float z:{.064f,.156f,.255f}){
            spin(O,{{.1484,z},{.1484,z+.009f}},paint(0x40746a),28);
            spin(O,{{.1484,z+.010f},{.1484,z+.013f}},Mat(0xe3b36e),28);
        }
        // The drum must occupy just one mesh slot before prepareBreakage.
        // Saved fracture planes depend on the IDs of all later street meshes.
        for(int k=winding::pulls-1;k>=0;k--){
            reelEnd[k+1]=uint32_t(indices.size())-pending.start;
            using namespace winding;
            constexpr int steps=28,sides=5;
            int first=left[k+1]*steps,last=left[k]*steps;
            for(int j=first;j<=last;j++){
                float u=float(j)/steps,a=-tau*u;
                V d=v(sinf(a),-cosf(a)),p=d*radius+Z*height(u);
                V up=Z+v(cosf(a),sinf(a))*(pitch/(tau*radius));
                float edge=clamp(std::min(u,turns-u)*.37f);
                Mat copper=brassWire.tint(.78f+.22f*edge);
                for(int i=0;i<=sides;i++){
                    float t=tau*i/sides;
                    V n=d*cosf(t)+up*sinf(t);
                    uint32_t ix=vertex(p+n*gauge,n,uv(a*radius,t*gauge),copper,.69f+.31f*edge);
                    if(j>first&&i)quadI(ix-sides-2,ix-sides-1,ix,ix-1);
                }
            }
            // Split the tape at a shared, slightly frayed seam. Never leave a
            // loose strip suspended in mid-air after a bite.
            auto tape=[](float angle,float z){return v(.164f*sinf(angle),-.164f*cosf(angle),z);};
            if(k<2)for(int i=0;i<5;i++){
                float a=.459f+i*.086f,b=a+.086f;
                auto tear=[&](float t,int j){return tape(t+.064f,.218f+.004f*(j%2));};
                Mat linen(0xd1b581,Straw,.184,.88);
                V l=tear(a,i),r=tear(b,i+1);
                if(k==0)quad(l,r,tape(b+.153f,.328f),tape(a+.153f,.328f),linen);
                else quad(tape(a,.159f+.005f*(i%2)),tape(b,.159f+.005f*((i+1)%2)),r,l,linen);
            }
            if(k==pulls-1)
                line({v(0,-.1555,.046),v(.083,-.158,.051),v(.144,-.155,.043),
                      v(.176,-.151,.009),v(.213,-.166,.006),v(.254,-.189,.005)},.005f,brassWire);
        }
    });
    part([&]{
        V tray=v(-1.921,-2.26,.033);
        at(trans(tray)*rz(.27),[&]{
            block(O,v(.802,.556,.052),tin,.009);
            for(float s:{-1.f,1.f}){
                block(v(.391*s,0,.067),v(.021,.56,.149),tin,.005);
                block(v(0,s*.272,.067),v(.80,.014,.155),tin,.005);
                rod(v(-.395,s*.272,.141),v(.395,s*.272,.141),.0085,iron);
            }
            for(int i=0;i<6;i++){
                V q=v(r.rnd(-.24,.24),r.rnd(-.14,.14),r.rnd(.12,.19));
                at(trans(q)*rz(r.rnd(-1,1))*ry(r.rnd(.77,1.26)),[&]{
                    for(int j=0;j<7;j++)ring(Z*(.033*j-.105),Z,.088,.014,i%2?iron:cable,16,6);
                });
            }
            for(int j=0;j<14;j++){
                V pos=v(.225,-.148-.037*j,std::max(.014,.153-.034*std::max(0,j-3)));
                ring(pos,j%2?Z:X,.027,.006,iron,14,5);
            }
        });
    });
    obstacle(v(-1.91,-2.26,.13),v(.88,.67,.35));
    int tools=link(K::Tools,v(-1.91,-2.26),v(.87,.65,.31),a,w);
    sites[tools].collision=false;a=mark();w=(int)walls.size();
    part([&]{
        // Tool board on the rear wall and a storage shelf where the camera can turn around
        block(v(0,-5.415,1.65),v(3.69,.074,1.47),tin,.012);
        for(int i=-6;i<=6;i++){
            float x=i*.253;
            for(float z:{1.45f,2.11f}){
                rod(v(x,-5.31,z),v(x+.022,-5.31,z-.314),.014,silver);
                ring(v(x,-5.31,z),Y,.041,.013,iron,14);
                ring(v(x+.022,-5.31,z-.318),Y,.053,.016,iron,12,6,pi*1.41);
            }
        }
        for(int s:{-1,1}){
            furnish(v(s*1.192,-5.222,.436),v(.925,.398,.833),walnut,.012);
            for(int q=0;q<3;q++){
                block(v((.89+q*.3)*s,-5.017,.43),v(.279,.017,.761),paint(0x557c68),.005);
                rod(v((.94+q*.3)*s,-5.041,.757),v((.94+q*.3)*s,-4.996,.757),.022,brass(),11,-1,true);
            }
            block(v(s*.705,-5.179,.421),v(.081,.466,.858),paint(0x347264),.007);
            rod(v(.69*s,-4.943,.817),v(.69*s,-4.943,.069),.009,brass(),10);
            for(int j=0;j<5;j++)ball(v(s*.696,-4.924,.722-.129*j),.018,Mat(j%2?0xffbc4d:0xef4838,Lamp),10);
        }
        furnish(v(0,-5.222,.884),v(3.36,.486,.081),oak,.009);
        block(v(0,-4.97,.861),v(1.496,.047,.104),paint(0x963b29),.007);
        for(int k=0;k<9;k++)ball(v(.155*(k-4),-4.941,.856),.021,Mat(0xffc765,Lamp),10);
        for(int j:{-1,1})ring(v(.096*j,-4.935,.865),Y,.074,.019,brass(),18,6);
        for(int j:{-1,1}){
            block(v(.449*j,-4.93,.86),v(.389,.021,.126),brass(0xd4aa66),.008);
            letteringPanel(v(.449*j,-4.916,.86),-X*.36f,Z*.106f,j>0?YardEntrance:CourtName,0x22544d);
        }
    });
    // Hanging bicycle wheel, radio wires and a vertical row of old spanners
    part([&]{
        V hub=v(-1.578,-.53,1.754);
        at(trans(v(-.674f,.038f,.126f)),[&]{
        ring(hub,Y,.451,.030,cable,56,9);
        ring(hub,Y,.416,.016,silver,54,7);
        rod(hub-Y*.067,hub+Y*.067,.034,iron,16,-1,true);
        for(int i=0;i<34;i++)rod(hub+Y*((i%2==0?.032:-.031)),hub+v(.409*cos(i*tau/34),0,.409*sin(i*tau/34)),.0026,iron,5);
        line({hub+Z*.452,hub+v(0,.09,.515),v(-1.57,-.5,2.946)},.012,iron);
        });
        for(int i=0;i<4;i++)ring(v(-2.28+i*.018,-.759-i*.015,1.921+i*.008),Y,.252+i*.012,.011,cable,32);
        line({v(-2.235,-.77,1.664),v(-2.236,-.773,1.333),v(-2.12,-.752,1.259)},.011,cable);
        // A low painted rail with three raised seats. Each handle drops into
        // a slot and the shoulder of the eye rests on the bare wood.
        const Mat backing=paint(0x496859,1.07).rotUV(false);
        block(v(-2.605,-1.72,1.937),v(.052,1.336,.136),backing,.006);
        for(float y:{-1.24f,-2.20f})
            rod(v(-2.582f,y,1.947f),v(-2.573f,y,1.947f),.015,iron,7,.012,true);
        for(int j=0;j<6;j++){
            float y=-1.12-.24*j,z=2.12-(j%2)*.116;
            V a=v(-2.47,y,z);
            if(j%2==0)block(v(-2.604,y,2.024),v(.052,.132,.056),backing);
            for(float side:{-1.f,1.f})
                block(a+v(-.053f,side*.042f,-.0845f),v(.154,.035,.026),oak.pan(.24f*j,.13f*side));
            if(j==0||j==3){
                // Worn through along the lower lip below the handles.
                V p=v(-2.578f,y,1.876f);
                quad(p-Y*.048f,p+Y*.041f,p+v(0,.055,.006),p+v(0,-.019,j?.013f:.021f),oak,X);
            }
            ring(a,X,.059,.018,iron,17);
            rod(a-Z*.059,a-Z*.388,.018,silver,8);
            ring(a-Z*.435,X,.061,.019,silver,12,6,1.51*pi);
        }
    });
    link(K::Workshop,O,O,a,w,shopID);a=mark();w=(int)walls.size();
    // Wooden cases and electric fan at the right of the door
    // Leave a straight run-up the width of a wind-up car between the stool
    // and the wicket. The smaller cases still support the fan's entire base.
    M stack=pose(v(2.129,-1.087),.176);
    for(int j=0;j<2;j++){
        // The lower case is older and more greyed than the one supporting the fan.
        V4 colour=j?V4{1,1,1,1}:V4{.72f,.91f,.97f,1};
        M place=stack*trans(Z*(.366*j))*scale(.955);
        fixed.add(crate,place,colour);
        fixed.add(fruitCrate,place,colour);
    }
    obstacle(pt(stack,Z*.361),v(.789,.593,.713));
    int boxes=link(K::Box,pt(stack),v(.732,.553,.712),a,w);
    replanted.push_back(boxes);
    sites[boxes].collision=false;a=mark();w=(int)walls.size();
    M fanPlace=stack*trans(v(-.057,-.028,.735))*rz(-.679)*scale(1.064);
    still(fanBody,fanPlace);fanHub=pt(fanPlace,v(0,-.108,.405));
    fanID=link(K::Fan,pt(fanPlace),v(.68,.53,.88),a,w);
    replanted.push_back(fanID);
    sites[fanID].collision=false;a=mark();w=(int)walls.size();
    locate(crate,v(1.918,-2.478),.344,1.85);
    obstacle(v(1.918,-2.478,.339),v(1.248,1.14,.666));
    int bale=link(K::Box,v(1.918,-2.478),v(1.22,1.09,.92),a,w);
    sodaCrate=bale;
    sites[bale].collision=false;a=mark();w=(int)walls.size();
    locate(bike,v(2.359,-3.985),pi/2,1.03);obstacle(v(2.36,-4,.485),v(.41,1.79,1));
    int velocipede=link(K::Bike,v(2.36,-4),v(.39,1.77,1),a,w);
    sites[velocipede].collision=false;a=mark();
    // Turn the broad leaves into the room. Their tips used to pierce
    // the tiles in the adjacent shop when seen from its street shutter.
    V cornerPot=v(2.052f,-.66f);
    locate(treePot,cornerPot,-3.338f,1.32f);
    replanted.push_back(link(K::Pot,cornerPot,v(.49,.47,.96),a));a=mark();
    pickups[Basin]=model([&]{
            spin(O,{{0,0},{.112,.001},{.151,.023},{.185,.114},{.187,.128},{.177,.128},{.161,.071},{.136,.032},{0,.019}},lacquer(0xe7cda0),36);
            ring(Z*.125,Z,.184,.0095,red,40,9);
            for(int i=0;i<5;i++)ring(Z*(.027+.013*i),Z,.118,.008,cable);
    });
    part([&]{
        at(trans(v(1.719,-2.73,.665))*rz(-.2),[&]{
            // Folded wiring sheets between two cloth boards. Keep the old outer
            // folds and tie spans so the parcel still breaks with the same box.
            Mat cloth(0x39605c,Straw,.11,.88),paper(0xd1b17d,Straw,.08,.92);
            for(int i:{0,3})block(v(0,0,.061*i),v(.699,.43,.068),cloth.tint(i?.98:.79),.027);
            block(v(.003,0,.053),v(.668,.395,.041),paper.tint(.84));
            block(v(-.004,0,.081),v(.679,.386,.017),Mat(0xa35230,Straw,.13,.89));
            block(v(-.002,0,.107),v(.674,.391,.037),paper,.003);
            block(v(.002,0,.137),v(.665,.384,.027),paper.tint(.91));
            // A canvas return holds the short end. The loose edges face the stool.
            block(v(0,.200,.091),v(.645,.024,.156),cloth.tint(.86));
            beam(v(-.339,.177,.091),v(-.314,.202,.091),.018,.155,cloth);
            block(v(-.337,.145,.091),v(.018,.078,.157),cloth,.004);
            for(float z:{.056f,.127f})
                rod(v(-.344,.141,z),v(-.349,.141,z),.010,brass(0xb3854b),8,.008,true);
            for(int j:{-1,1})block(v(.164*j,0,.092),v(.026,.442,.251),Mat(0x71412c,Straw,.07,.84),.009);
        });
    });
    link(K::Box,O,O,a,-1,bale);a=mark();
    part([&]{
        block(v(2.59f,-1.86f,2.205f),v(.077f,1.14f,.062f),walnut);
        block(v(2.51,-1.86,1.84),v(.092,1.27,.95),paint(),.01);
        for(int k=0;k<5;k++){
            float z=1.608+k*.112;
            block(v(2.44,-1.859,z),v(.071,1.213,.062),oak,.005);
        }
    });
    for(int i=-3;i<4;i++)locate(thermos,v(.34*i,-5.239,.927),-.5*i,.8f+.045f*i);
    link(K::Workshop,O,O,a,-1,shopID);
}
void Models::wireRanges(){
    // Views of the original buffer, not extra copies. Preserve its full
    // bounds: a frayed leading end can reach beyond either wooden flange.
    spoolAfter[0]=pickups[CableDrum];
    for(int k=1;k<=winding::pulls;k++){
        Mesh portion=meshes[spoolAfter[0]];
        portion.count=reelEnd[k];
        spoolAfter[k]=int(meshes.size());
        meshes.push_back(portion);
    }
    copperLink=model([&]{rod(-Z*.51f,Z*.51f,.0073f,brass(0xd47937),5);});
}
}
