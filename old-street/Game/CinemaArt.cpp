#include "Play.hpp"

namespace alley {
void Scene::cinemaArt(){
    namespace c=cinema;
    auto& art=gallery;
    Mat beam=wood(0x835035,.73f),end=wood(0xe9ae70,.31f),rubber=tire(0x30282a);
    Mat gold=brass(0xf4bb61),dark=steel(0x58433b,.48f),iron=steel(0xb7afa0,.466f);
    Mat jade=paint(0x297268,.61f),wine=paint(0x9e3024,.65f),night=lacquer(0x274447,.31f);
    Mat bulb(0xffd888,Lamp),cloth(0x9d2c21,Straw,.39f,.82f),light(0xffcb66,Glow);
    auto tile=[&](int i){return Mat(i%5==0?0x956140:0xae8257,Boards,1.151f,.668f);};
    // The same heads are visible from above and on scraps lying face down.
    // Countersink the rim and cut the slot into the cap, with no floating decal.
    auto floorNail=[&](V p,float radius){
        const V rim[]={v(1,.105f),v(.637f,.78f),Y,v(-.637f,.78f),v(-1,.105f),
                       v(-1,-.105f),v(-.637f,-.78f),-Y,v(.637f,-.78f),v(1,-.105f)};
        at(trans(p)*rz(5.4f*p.x+.78f*p.y),[&]{
            V head[10],edge[10];
            for(int i=0;i<10;i++){
                head[i]=rim[i]*(radius*.84f)+Z*.00028f;
                edge[i]=rim[i]*radius-Z*.00026f;
            }
            for(int i=0;i<10;i++){
                int k=(i+1)%10;
                quad(edge[i],edge[k],head[k],head[i],steel(0x846347,.65f));
            }
            for(int i:{0,5})for(int k=1;k<=3;k++)tri(head[i],head[i+k],head[i+k+1],dark,Z);
            quad(head[9],head[0],head[4],head[5],Mat(0x30251e),Z);
        });
    };
    // Planing and floor polish stop at the top. Keep long grain parallel to
    // each joist; the end face and the bevel belong to the very same block.
    auto timber=[&](V p,V size,Mat face,float bevel,bool runsY){
        auto first=vertices.size();
        block(p,size,face,bevel);
        const bool board=face.kind==Boards;
        const Mat plank=board?wood(shade(face.col,.89f),.69f):face,cap=wood(0xb27d4e,.32f);
        for(auto j=first;j<vertices.size();j++){
            auto& t=vertices[j];
            if(board&&t.n.z>.999f)continue;
            bool cut=fabsf(runsY?t.n.y:t.n.x)>.999f;
            float s=runsY?-t.p.y:t.p.x,u=runsY?t.p.x:-t.p.y;
            const Mat& raw=cut?cap:plank;
            t.params=raw.packed();
            t.color=(t.color&0xff000000u)|uint32_t(raw.col);
            t.uv=(cut?uv(u,-t.p.z):uv(s,u+t.p.z-c::deck))/raw.tile;
        }
    };
    art.base=model([&]{
        // Continuous floor boards around an open elevator well and a separate
        // load-bearing patch. No second floor polygon hides a real hole.
        auto stretch=[&](float x0,float x1,float y0,float y1,int n){
            float w=(x1-x0)/n;
            for(int i=0;i<n;i++){
                float x=x0+(i+.5f)*w;
                timber(v(x,(y0+y1)*.5f,c::deck-.037f),v(w-.0006f,y1-y0,.074f),tile(i),.0017f,true);
                for(int k:{-1,1})floorNail(v(x,k<0?y0+.019f:y1-.019f,c::deck),.0041f);
            }
        };
        stretch(c::left,c::liftX-c::well,c::back,c::front,3);
        stretch(c::liftX-c::well,c::liftX+c::well,c::back,c::liftY-c::well,5);
        stretch(c::liftX-c::well,c::liftX+c::well,c::liftY+c::well,c::front,5);
        stretch(c::liftX+c::well,c::plankL,c::back,c::front,2);
        stretch(c::plankL,c::plankR,c::back,c::plankBack,c::boards);
        stretch(c::plankR,c::right,c::back,c::front,10);
        for(int side:{-1,1}){
            float x=side<0?c::left:c::right;
            timber(v(x,-3.116,c::deck-.13f),v(.113,3.51,.142),beam,.007f,true);
            block(v(x,-3.116,c::deck+.070f),v(.085,3.49,.141),wine,.004);
            for(int j=0;j<4;j++){
                float y=-4.661f+j*1.02f;
                rod(v(x,y,c::deck+.041f),v(x,y,3.084),.018f,dark,10);
                for(float z:{-.124f,.22f,.76f})ring(v(x,y,c::deck+z),Z,.024,.007,gold,10,5);
                V seat=v(x,y,c::deck-.131f);
                block(seat,v(.149,.131,.194),jade,.005);
                for(int k:{-1,1})bolts(seat+v(-side*.043,k*.043,-.095f),.006f,gold);
            }
            float xx=side*.794f;
            timber(v(xx,-3.116,c::deck-.104f),v(.074,3.51,.086),beam,.005f,true);
            block(v(side*1.54,c::front,c::deck-.054f),v(1.526,.046,.111),jade,.003);
            for(int i=0;i<6;i++){
                V p=v(side*(.88+i*.266),c::front,c::deck);
                if(side<0&&fabsf(p.x-marquee::x)<marquee::half+.04f)continue;
                rod(p,p+Z*.27,.017,beam,8);
                ball(p+Z*.273,.025,gold,9,6);
            }
            if(side>0)block(v(side*1.54,c::front,c::deck+.25f),v(1.486,.053,.041),jade,.004);
            else for(float x:{-2.148f,-.918f})block(v(x,c::front,c::deck+.25f),v(.224,.053,.041),jade,.004);
        }
        // Keep the original clear height. The shallow front deck bears on
        // a 1 mm rebate instead of hovering 5 mm above the transverse member.
        timber(v(-.01f,c::back,c::deck-.112f),v(4.68,.087,.092),beam,.005f,false);
        timber(v(-.01f,c::plankBack,c::deck-.109f),v(4.68,.087,.098),beam,.005f,false);
        // Pulleys and the brass call plate can be seen from the lower room.
        for(int s:{-1,1}){
            V post=c::lift+X*(s*.407f)-Y*.286f;
            rod(post,post+Z*2.93f,.021f,dark,10);
            for(int j=0;j<5;j++)ring(post+Z*(.09f+j*.567f),Z,.023f,.006f,gold,12,5);
            block(post+Z*.112f,v(.084,.082,.218),jade,.012);
            block(post+Z*2.847f,v(.069,.217,.164),beam,.006);
            rod(post+v(0,.090f,2.721f),post+v(0,.090f,.080f),.004f,iron,6);
        }
        block(c::lift+v(0,-.286,2.889),v(.927,.142,.134),wine,.011);
        block(c::lift+v(0,-.334,.483),v(.602,.046,.217),night,.013);
        letteringPanel(c::lift+v(0,-.308,.499),-X*.581f,Z*.137f,FilmClub,0xffda88);
        for(int i=0;i<8;i++)ball(c::lift+v((i-3.5f)*.069,-.307,.403),.011f,i%2?bulb:gold,9,5);
        for(int j=0;j<3;j++){
            float x=c::liftX-.009f,y=c::liftY+.072f+j*.083f;
            V a=v(x,y,.0019f);
            for(int k:{-1,1})rod(a,a+v(k*.057,.037f,0),.0041f,bulb,5);
        }
        // Projector booth, rows of stored film tins and velvet drapes.
        V frame=v((c::canvasL+c::canvasR)*.5f,c::doorY,c::deck+c::canvasH);
        rod(frame-X*1.796f,frame+X*1.796f,.028f,beam,11,-1,true);
        for(int i=0;i<23;i++){
            V peg=frame+X*((i-11)*.151f);
            ring(peg,X,.031f,.004f,gold,10,5);
            ball(peg-Z*.041f,.011f,bulb,7,5);
        }
        for(int j:{-1,1}){
            float x=j<0?c::canvasL-.019f:c::canvasR+.043f;
            block(v(x,c::doorY,c::deck+.606f),v(.066,.065,1.25),beam,.003);
            for(int fold=0;fold<5;fold++){
                V a=v(x+.023f*j*fold,c::doorY-.044f-.018f*cosf(fold*2.f),c::deck+.021f);
                V b=a+Z*1.279f;
                rod(a,b,.028f,fold%2?cloth:cloth.tint(1.21),9,.031,true);
                ring(a+Z*.23f,Z,.031f,.004f,gold,11,5);
            }
        }
        block(v(.214,c::back+.033f,c::deck+.058f),v(4.15,.091,.14),jade,.004);
        // Hand rewinder between the two western uprights. Work in the
        // plane of the rail: right, up, then out towards the operator.
        at(basis(Y,Z,X,v(c::left,-3.964f,c::deck+.269f)),[&]{
            Mat enamel(0x30544e,Enamel,.52f,.59f,.13f),rim(0xb08d5c,WornSteel,.26f,.61f,.33f);
            Mat film(0x382825,Solid,.31f,.47f);
            block(v(-.187f,-.094f,-.022f),v(1.02f,.043f,.023f),beam,.004f);
            block(v(0,-.009f,-.006f),v(.467f,.251f,.019f),enamel,.006f);
            constexpr float pitch=.112f,full=.076f,bare=.042f;
            for(int side:{-1,1}){
                V hub=X*(pitch*side);
                float radius=side<0?full:bare;
                Mat tin=side<0?rim:iron;
                spin(hub,{{.092f,.002f},{.092f,.007f},{.016f,.007f}},dark,20);
                spin(hub,{{radius,.007f},{radius,.024f},{.014f,.024f}},film,20);
                spin(hub,{{.075f,.026f},{.094f,.026f},{.094f,.032f},
                          {.075f,.032f},{.075f,.026f}},tin,20);
                for(int j=0;j<4;j++){
                    V spoke=heading(.48f*side+j*pi*.5f);
                    V center=hub+Z*.029f;
                    this->beam(center+spoke*.013f,center+spoke*.081f,.019f,.005f,tin);
                }
                spin(hub,{{.020f,0},{.020f,.037f},{.016f,.041f},{.006f,.041f}},rim,12);
            }
            // The take-up pack is smaller. Twist the loose leader in the
            // gap between flanges, with the ends tangent to both packs.
            float dx=(full-bare)/(2*pitch);
            V n=v(dx,sqrtf(1-dx*dx)),a=-X*pitch+n*full+Z*.016f,b=X*pitch+n*bare+Z*.016f;
            V start=a-Z*.010f,stop=a+Z*.010f;
            for(int i=1;i<=8;i++){
                float t=i/8.f;
                V p=mix(a,b,t),w=(Z*cosf(pi*t)+n*sinf(pi*t))*.010f;
                quad(start,p-w,p+w,stop,i==4?end:film);
                start=p-w;stop=p+w;
            }
            V axle=v(pitch,0,.044f),grip=axle+v(.039f,-.041f);
            this->beam(axle,grip,.014f,.009f,rim);
            rod(grip-Z*.003f,grip+Z*.015f,.0105f,wood(0xad5130,.18f),9,.012f,true);
        });
        for(int k=0;k<8;k++){
            float x=-.827f+k*.25f+(k>4?1.014f:0);
            int height=2+k%3;
            for(int j=0;j<height;j++){
                V p=v(x,c::back+.218,c::deck+.022f+j*.043f);
                cyl(p,.118,.041,j%2?night:iron,20,.003);
                // Roll the lip on the same facets as the tin. A short buried
                // spacer carries the next tin; only the top lid needs a label.
                spin(p,{{.117f,.0106f},{.1194f,.013f},{.117f,.0154f}},gold,20);
                if(j+1==height)cyl(p+Z*.021f,.071,.003,j%2?end:wine,16);
                else rod(p+Z*.019f,p+Z*.023f,.071f,night,8);
            }
        }
        // Painted arrow and loading plate on the weakened boards' long beam.
        for(int i=0;i<9;i++)ball(v(-.675+i*.169,c::plankBack-.031,c::deck+.008f),.008f,bulb,7,4);
        for(int j=0;j<4;j++){
            V at=v(1.846f,-2.694f+j*.331f,c::deck+.026f);
            block(at,v(.621f,.219f,.049f),j%2?wine:night,.012);
            block(at+Z*.019f,v(.561f,.222f,.016f),end,.003);
            for(int k:{-1,1})block(at+X*(k*.16f),v(.012f,.227f,.059f),gold,.002);
        }
    });
    art.cord=model([&]{rod(O,Z,.0061f,iron,7);});
    art.pulley=model([&]{
        rod(-X*.037f,X*.037f,.071f,gold,22,-1,true);
        ring(O,X,.073f,.009f,dark,26,6);
        for(int i=0;i<6;i++){
            V point=v(0,.046f*cosf(i*pi/3),.046f*sinf(i*pi/3));
            rod(point-X*.039,point+X*.039,.011f,dark,8,-1,true);
        }
        rod(-X*.048,X*.048,.014f,iron,10,-1,true);
    });
    art.hoist=model([&]{
        block(-Z*.032f,v(.739f,.738f,.065f),jade,.011f);
        block(-Z*.006f,v(.715,.715,.015),brass(0xbb7334),.006f);
        for(int i=-4;i<=4;i++)block(v(.079f*i,0,.002f),v(.067,.657,.012f),wood(0xbd7e46,.54f),.0021f);
        ring(Z*.009f,Z,.26f,.0065f,gold,42,6);
        ring(Z*.009f,Z,.236f,.0027f,wine,42,5);
        cyl(Z*.008f,.201f,.005f,night,42,.001f);
        for(int j=0;j<18;j++){
            V d=heading(j*tau/18.f);
            rod(d*.248f+Z*.011f,d*.261f+Z*.011f,.0028f,gold,6);
        }
        for(int k:{-1,1})for(int j:{-1,1})bolts(v(k*.326,j*.316,.006f),.012f,gold);
        streak(Z*.013f,Y*.291f,X*.212f,bulb);
        // Crimp the ends of both lifting lines into the moving platform.
        for(int side:{-1,1}){
            V eye=v(.351f*side,-.217f,0);
            block(eye-X*(.017f*side)+Z*.005f,v(.068f,.041f,.010f),dark,.0016f);
            spin(eye,{{.0145f,.009f},{.012f,.014f},{.005f,.014f}},iron,10);
        }
    });
    art.bulb=model([&]{ball(O,.023f,light,13,8);ring(O,Y,.027f,.006f,gold,16,6);});
    art.arrow=model([&]{
        for(int d:{-1,1})rod(O,v(d*.062,0,-.071),.011,bulb,6);
        rod(O,-Z*.129,.014,light,6);
    });
    // Projector components are also the roof attachment on the miniature bus.
    art.projectorKit=model([&]{
        block(v(0,0,.041f),v(.217,.319,.063),night,.014);
        shell(v(0,0,.14),v(.207,.328,.177),.031,.012,lacquer(0x9e3026),5);
        for(int i=0;i<8;i++)block(v(-.104,-.133+i*.022,.142),v(.007,.008,.108),rubber,.001);
        for(int k:{-1,1}){
            rod(v(-.097,0,.133),v(-.136,k*.152,.232),.016,gold,9,-1,true);
            ring(v(-.111,k*.08,.127),X,.029,.005,dark,13,5);
        }
        for(int i=0;i<4;i++){
            V a=v(0,.147+i*.026,.151);
            rod(a,a+Y*.032f,.055f+i*.005f,i%2?dark:gold,19,-1,true);
        }
        rod(v(0,.254,.151),v(0,.264,.151),.053f,bulb,19,-1,true);
        ring(v(0,.257,.151),Y,.067,.008f,gold,19,5);
        for(int j:{-1,1})ball(v(.102,j*.103,.149),.013,gold,8,5);
    });
    auto makeDisc=[&](Mat rim,Mat edge){
        for(int j:{-1,1}){
            ring(X*(j*.024f),X,.123,.009,rim,24,6);
            ring(X*(j*.024f),X,.106,.004,edge,23,5);
            for(int i=0;i<6;i++){
                V q=vec(rx(i*pi/3.f),Y);
                rod(X*(j*.024f),q*.117f+X*(j*.024f),.017f,rim,8,.011f);
            }
        }
        rod(-X*.019f,X*.019f,.109f,rubber,26,-1,true);
        rod(-X*.036f,X*.036f,.041f,rim,21,-1,true);
        rod(-X*.041f,X*.041f,.017f,edge,13,-1,true);
    };
    art.disc=model([&]{makeDisc(iron,night);});
    art.reel=model([&]{
        at(ry(pi*.5f)*scale(.471f),[&]{makeDisc(gold,night);});
        ring(O,Z,.062f,.0024f,bulb,32,6);
    });
    art.projector=model([&]{
        V p=xy(c::lantern)+Z*c::deck;
        for(int i=0;i<3;i++)rod(p+heading(tau*i/3)*.214f,p+Z*.406,.022,beam,9);
        cyl(p+Z*.391f,.186,.033,night,24,.006);
        ring(p+Z*.397f,Z,.183,.006f,gold,20,5);
        rod(p+Z*.286f,p+Z*.431f,.031f,iron,9);
    });
    // Each cell is a separately hinged patch of the same projected image.
    V corners[c::columns+1][c::rows+1];
    Random clothSeed{871231u};
    for(int x=0;x<=c::columns;x++)for(int z=0;z<=c::rows;z++){
        corners[x][z]=v(c::canvasL+x*c::dx+(x&&x<c::columns?clothSeed.rnd(-.058,.062):0),
            c::doorY+.018f*sinf(x*1.484f)+clothSeed.rnd(-.004f,.006f),
            c::deck+z*c::dz+(z&&z<c::rows?clothSeed.rnd(-.052f,.052f):0));
    }
    // Keep the same sag and the same projected coordinates on both faces.
    V centers[c::patches];
    for(int i=0;i<c::patches;i++){
        int x=i%c::columns,z=i/c::columns;
        centers[i]=(corners[x][z]+corners[x+1][z]+corners[x][z+1]+corners[x+1][z+1])*.25f+
                   Y*clothSeed.rnd(-.012,.01);
    }
    Mat paper(0xefd8a5,ScreenPrint,.5f,.786f);
    Mat linen(0xe7bc7e,Chalk,.3f,.94f),yarn(0xffe4a7,Chalk,.3f,.91f);
    for(int i=0;i<c::patches;i++)art.cloth[i]=model([&]{
        int x=i%c::columns,z=i/c::columns;
        V center=centers[i],depth=Y*.0037f;
        auto filmPoint=[&](V p){return vertex(p,-Y,flat(p,-Y),paper);};
        uint32_t hub=filmPoint(center);
        // The two cells read the exact same tear in reverse order. Factory
        // edges stay straight along the rail, curtains and bottom weights.
        auto edge=[&](int u,int w,bool up,bool reverse,int neighbour){
            V a=corners[u][w],b=corners[u+!up][w+up];
            if(neighbour<0){
                if(reverse)std::swap(a,b);
                triI(hub,filmPoint(a),filmPoint(b));
                return;
            }
            Random pick{(1u+u+17u*w+131u*up)*2654435761u};
            V pull=(up?X:Z)*(pick.integer(2)?1.f:-1.f);
            V s=mix(a,b,pick.rnd(.22f,.3f))+pull*.006f;
            V q=mix(a,b,pick.rnd(.46f,.54f))-pull*.009f;
            V t=mix(a,b,pick.rnd(.71f,.79f))+pull*.004f;
            if(reverse){std::swap(a,b);std::swap(s,t);}
            // Fold only the tip of the tear. The adjacent patch conceals
            // both threads inside its matching fold until it comes off.
            uint32_t left=filmPoint(s),middle=filmPoint(mix(q,center,.092f)),right=filmPoint(t);
            uint32_t nearSide=filmPoint(q-depth),farSide=filmPoint(q+depth);
            triI(hub,filmPoint(a),left);triI(hub,left,middle);
            triI(hub,middle,right);triI(hub,right,filmPoint(b));
            triI(left,nearSide,middle);triI(middle,nearSide,right);
            triI(left,middle,farSide);triI(middle,right,farSide);
            tri(s,q+depth,q-depth,linen);tri(q-depth,q+depth,t,linen);
            auto thread=[&](V root,float reach){
                V tip=mix(mix(root,q,.86f),centers[neighbour],reach);
                tri(mix(root,q,.43f),mix(root,q,.63f),tip,yarn,-Y);
            };
            thread(s,.064f);thread(t,.041f);
        };
        edge(x,z,false,false,z?i-c::columns:-1);
        edge(x+1,z,true,false,x+1<c::columns?i+1:-1);
        edge(x,z+1,false,true,z+1<c::rows?i+c::columns:-1);
        edge(x,z,true,true,x?i-1:-1);
        if(!z){
            V a=corners[x][z],b=corners[x+1][z];
            rod(a+Z*.011f,b+Z*.011f,.011f,beam,8,-1,true);
            rod(a,b,.0033f,wine,6);
        }
    });
    art.screen=joined(art.cloth[0],art.cloth[c::patches-1]);
    constexpr int steps=8;
    float splinters[c::boards][c::sections+1][steps+1];
    Random tears{18475u};
    for(int i=0;i<c::boards;i++)for(int j=0;j<=c::sections;j++)for(int k=0;k<=steps;k++)
        splinters[i][j][k]=c::plankBack+c::length*j+
            (j==0||j==c::sections?0:tears.rnd(-.053,.058));
    for(int j=0;j<c::parts;j++)art.wood[j]=model([&]{
        int i=j%c::boards,band=j/c::boards;
        constexpr float thickness=.061f,ridge=.027f;
        auto point=[&](int level,int step,float down=0.f){
            float x=c::plankL+c::width*i+.00048f+(c::width-.00096f)*step/steps;
            const auto& edge=splinters[i][level];
            float y=edge[step];
            // Both halves of a split use the same crooked ridge. Leave the
            // top outline, lower outline and long edges exactly where they were.
            if(step>0&&step<steps&&down>0&&down<thickness){
                float bow=y-.5f*(edge[step-1]+edge[step+1]);
                float t=down<=ridge?down/ridge:(thickness-down)/(thickness-ridge);
                y+=t*clamp(.27f*bow,-.011f,.011f);
            }
            return v(x,y,c::deck-down);
        };
        auto top=tile(i);
        Mat underside=wood(i%5?0xa3724a:0x86553a,.69f).rotUV().pan(.17f*i,0);
        V drop=Z*thickness;
        // Old pressure marks should turn with the wood on its way down.
        // Split the actual underside at the shoulder instead of painting
        // a second coplanar face. Side seats use the existing 8 subdivisions.
        auto backFace=[&](V a,V d,V far,V b,bool seat){
            uint32_t first=uint32_t(vertices.size());
            for(V q:{a,d,far,b}){
                float side=smooth(.747f,.777f,fabsf(q.x));
                Mat grain=underside;
                grain.col=blend(grain.col,0x604129,seat?.61f:.52f*side);
                vertex(q-drop,-Z,flat(q,-Z),grain);
            }
            quadI(first,first+1,first+2,first+3);
        };
        for(int k=0;k<steps;k++){
            V a=point(band,k),b=point(band,k+1),far=point(band+1,k+1),d=point(band+1,k);
            quad(a,b,far,d,top,Z);
            if(band==0){
                V l=a+Y*.0435f,r=b+Y*.0435f;
                backFace(a,l,r,b,true);
                backFace(l,d,far,r,false);
            }else backFace(a,d,far,b,false);
        }
        for(int k:{0,steps}){
            V a=point(band,k),b=point(band+1,k);
            if(k)std::swap(a,b);
            quad(a,b,b-drop,a-drop,beam,k?X:-X);
        }
        for(int h:{band,band+1}){
            float dir=h==band?-1.f:1.f;
            if(h==0||h==c::sections){
                V a=point(h,0),b=point(h,steps);
                if(h==band)std::swap(a,b);
                quad(a,b,b-drop,a-drop,wood(0x9b6c46,.34f),Y*dir);
                continue;
            }
            auto facet=[&](V a,V b,V tip){
                if(h==band)std::swap(b,tip);
                V normal=unit(crossp(b-a,tip-a));
                uint32_t first=uint32_t(vertices.size());
                for(V p:{a,b,tip}){
                    // Keep one UV plane across all facets, including steep teeth.
                    Mat grain=end;
                    float depth=cinema::deck-p.z;
                    grain.col=depth<.001f?0xa76637:depth>.06f?0xad7748:0xe9ba80;
                    vertex(p,normal,uv(p.x,-p.z),grain);
                }
                triI(first,first+1,first+2);
            };
            for(int k=0;k<steps;k++){
                V a=point(h,k),b=point(h,k+1),m=point(h,k,ridge),n=point(h,k+1,ridge);
                facet(a,b,n);facet(a,n,m);
                facet(m,n,b-drop);facet(m,b-drop,a-drop);
            }
            // Split flakes with a wide root, a torn shoulder and one thin tip.
            // Sink the heel into its own board at the new fracture depth.
            for(int k=1;k<steps;k+=2){
                V a=point(h,k,.01f+tears.rnd(.0f,.039f));
                V tip=a+v(tears.rnd(-.005f,.005f),dir*tears.rnd(.007f,.042f),tears.rnd(-.009f,.006f));
                float width=tears.rnd(.0018f,.0034f);
                V w=-X*(dir*width),t=Z*(width*.52f),root=a-Y*(dir*.003f);
                V shoulder=mix(root,tip,.73f)+w*.81f;
                V p=root-w-t,q=root+w-t,r=root+w+t,s=root-w+t;
                quad(p,q,shoulder,tip,end.tint(.72f));tri(q,r,shoulder,end);
                quad(r,s,tip,shoulder,end);tri(s,p,tip,end.tint(.79f));
                quad(s,r,q,p,beam);
            }
        }
        if(band==0||band==c::sections-1)
            floorNail(c::board(j)+Y*(band?.119f:.025f-c::length*.5f),.0054f);
    });
    art.stage=joined(art.wood[0],art.wood[c::parts-1]);

}
}
