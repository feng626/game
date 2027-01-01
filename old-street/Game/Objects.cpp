#include "Models.hpp"
namespace alley {
void Models::splitter(V base,float w,float h,float thick,int seed,Mat m){
    // Irregular break along the loaded edge of a plank
    Random g{(uint32_t)seed};float prev=0;
    for(int j=0;j<12;j++){
        float t=g.rnd(.003,.028)*(j==11?0:1);
        V a=base+Y*(h*(j/12.f-.5f)),b=a+Y*(h/12);
        V c=a+X*prev,d=b+X*t,hd=Z*(thick*.5f);
        quad(a+hd,b+hd,d+hd,c+hd,m,Z);
        quad(a-hd,b-hd,d-hd,c-hd,m,-Z);
        quad(c+hd,d+hd,d-hd,c-hd,m.tint(1.26));
        prev=t;
    }
}
void Models::buildPickups(){
    const Mat rubber=tire(), raw=wood(0xf7c17e,.22),metal=steel(0xaa9d8f,.4f),teal=paint(0x3e7568),iron=steel(0xa28465,.52);
    const Mat red=lacquer(0xbd3421), old=wood(0xbb7a43),cream=lacquer(0xf6e0bb);
    // Small parts have a clean, cold bevel against the copper and walnut.
    const Mat nickel=steel(0xbac2ca,.323f);
    pickups[Nut]=model([&]{
        // Turning a circular chamfer on hex stock leaves more of the flat
        // standing at its centre. Keep the original corners and bearing planes.
        constexpr int perFace=4,around=6*perFace;
        auto ray=[](int i){float a=tau*(i%around)/around;return v(cosf(a),sinf(a));};
        const Mat flats(0xa48f79,WornSteel,.049f,.59f,.43f),base=steel(0x655443,.61f),
            turned(0xbba98e,BrightMetal,.058f,.39f,.79f),land(0x988f84,BrightMetal,.049f,.49f,.68f);
        // Intersect each radial section with the flat, independent of which
        // of the two neighbouring faces is emitting its shared corner.
        auto edge=[&](int i,bool top){
            float offset=(i%perFace-perFace/2)*tau/around;
            float r=.018f*(cosf(pi/6)/cosf(offset));
            float z=top?.014f-(r-.0144f)*(.0021f/.0036f):.0001f+(r-.0148f)*(.0023f/.0032f);
            return ray(i)*r+Z*z;
        };
        for(int i=0;i<around;i++){
            V a=ray(i),b=ray(i+1),face=ray(i-i%perFace+perFace/2);
            V lo=edge(i,false),hi=edge(i,true),nextLo=edge(i+1,false),nextHi=edge(i+1,true);
            V top=a*.0144f+Z*.014f,nextTop=b*.0144f+Z*.014f;
            quad(a*.0148f+Z*.0001f,b*.0148f+Z*.0001f,nextLo,lo,base,unit((a+b)*.36f-Z));
            quad(lo,nextLo,nextHi,hi,flats,face);
            quad(hi,nextHi,nextTop,top,turned,unit((a+b)*.29f+Z));
            quad(top,nextTop,b*.0105f+Z*.014f,a*.0105f+Z*.014f,land,Z);
        }
        spin(O,{{.0087f,.0016f},{.0102f,.0001f},{.0148f,.0001f}},base,around);
        spin(O,{{.0105f,.014f},{.0097f,.0138f},{.0087f,.0124f}},turned,around);
        // Cut three turns into the bore itself. Recessed steel gets little
        // bounced light. The lips stay circular and the hole stays open.
        constexpr int turns=3,rows=turns*4;
        constexpr float low=.0016f,high=.0124f;
        const Mat bore(0x766252,Solid,1,.63f,.38f);
        for(int row=0;row<=rows;row++)for(int i=0;i<=around;i++){
            float t=float(row)/rows,u=float(i%around)/around,phase=tau*(u-turns*t);
            float depth=(row>0&&row<rows)?.00072f:0.f;
            float radius=.0087f+depth*cosf(phase);
            V d=ray(i),p=d*radius+Z*mix(low,high,t);
            V n=unit(-d+(Z*(turns*tau/(high-low))-crossp(Z,d)/radius)*(depth*sinf(phase)));
            auto k=vertex(p,n,uv(float(i)/around,t),bore,.21f+.35f*fabsf(2*t-1));
            if(i&&row)quadI(k-around-2,k-1,k,k-around-1);
        }
    });
    pickups[Button]=model([&]{
        spin(O,{{0,0},{.017,0},{.020,.0015},{.0198,.005},{.0165,.007},{.014,.0062},{.013,.0043},{0,.0043}},Mat(0xdf3621,Glaze,.24f,.33f,.12f),28);
        for(int i:{-1,1})for(int j:{-1,1})cyl(v(i*.0044,j*.0044,.0043),.0023,.0005,rubber,12);
    });
    pickups[Pencil]=model([&]{
        at(trans(v(0,0,.0078))*ry(pi/2),[&]{
            // The knife bites into the corners first, leaving a tongue of
            // yellow paint on each flat. Share its exact edge with the wood.
            constexpr float cuts[]={.043f,.039f,.042f,.04f,.037f,.043f};
            const Mat yellow(0xf9b028,Glaze,.24f,.39f,.11f),cedar(0xffe1a6,Solid,1,.78f),
                graphite(0x464447,Solid,1,.46f,.45f);
            auto corner=[](int i){return v(cosf(i*pi/3),sinf(i*pi/3));};
            for(int i=0;i<6;i++){
                int j=(i+1)%6;
                V a=corner(i),b=corner(j),flatSide=unit(a+b);
                V left=a*.0074f+Z*cuts[i],right=b*.0074f+Z*cuts[j];
                V tip=(a+b)*.0037f+Z*(.046f+.002f*(i%3));
                V lead=a*.0018f+Z*.064f,next=b*.0018f+Z*.064f;
                quad(a*.0074f-Z*.061f,b*.0074f-Z*.061f,right,left,yellow,flatSide);
                tri(left,right,tip,yellow,flatSide);
                tri(left,tip,lead,cedar.tint(i%2?.84f:1.f));
                tri(tip,right,next,cedar.tint(i%2?.96f:.83f));
                tri(tip,next,lead,cedar.tint(.89f));
                tri(lead,next,Z*.07f,graphite);
            }
            cyl(v(0,0,-.056),.0076,.015,nickel,20,.0007);
            for(int i=0;i<4;i++)ring(v(0,0,-.062+.004*i),Z,.00755,.00039,steel(),18,6);
            cyl(v(0,0,-.07),.0072,.014,Mat(0xcf5f55,Rubber),16,.0018);
            for(int j=0;j<5;j++)block(v(-.0065,0,-.038+j*.003),v(.0006,.004,.001),Mat(0x582c19));
        });
    });
    pickups[Eraser]=model([&]{
        block(v(-.008,0,.009),v(.040,.029,.018),Mat(0xd66355,Rubber),.0028);
        block(v(.018,0,.009),v(.02,.029,.018),Mat(0x707d9d,Rubber),.0028);
        block(v(0,0,.009),v(.026,.030,.019),Mat(0xffecc6),.001);
        block(v(0,0,.019),v(.018,.015,.0008),Mat(0x367267));
    });
    pickups[Cap]=model([&]{
        cyl(v(0,0,.005),.024,.010,red,24,.001);
        for(int j=0;j<24;j++)rod(.024f*heading(j*tau/24),.0238f*heading(j*tau/24)+.008f*Z,.0016,red,6);
        ring(Z*.0102f,Z,.018,.0013,cream);
        streak(v(0,0,.0103),X*.029f,Y*.030f,cream);
    });
    pickups[Screw]=model([&]{
        at(trans(v(0,0,.008))*ry(pi/2-.085),[&]{
            spin(O,{{0,-.032},{.0035,-.021},{.0035,.021},{.0083,.026},{.0083,.030},{0,.030}},nickel);
            for(int j=0;j<11;j++)ring(Z*(-.022+.0036*j),Z,.00355,.00067,iron,12,5);
            block(Z*.0301f,v(.012,.002,.0003),rubber);
        });
    });
    pickups[Spool]=model([&]{
        spin(O,{{.01,0},{.045,0},{.045,.007},{.025,.007},{.025,.065},{.045,.065},{.045,.072},{.01,.072},{.01,0}},raw,28);
        cyl(Z*.036f,.035,.055,brass(0xb95524));
        for(int j=0;j<18;j++)ring(Z*(.009+j*.00315),Z,.035,.00165,steel(0xdf7233,.34),28,6);
        line({v(0,.035,.030),v(.045,.028,.009),v(.057,.01,.002),v(.078,.015,.001)},.00136,brass(0xd46b2e));
    });
    pickups[Marble]=model([&]{
        ball(Z*.018f,.018,Mat(0x3ca19a,Glaze,.15,.14,.49),24,14);
        ring(Z*.018f,unit(X+Z),.01785,.00073,brass(0xffc562));
    });
    pickups[Battery]=model([&]{
        at(trans(v(0,0,.014))*ry(pi/2),[&]{
            cyl(O,.014,.075,tire(),24,.002);cyl(Z*.023f,.0141,.024,lacquer(0xd79633));
            cyl(Z*.0375f,.005,.004,metal);cyl(-Z*.0375f,.012,.001,metal);
            block(v(-.0141,0,.024),v(.0004,.012,.0026),rubber);block(v(-.0141,0,.024),v(.0004,.0026,.012),rubber);
        });
    });
    pickups[Key]=model([&]{
        ring(v(-.024,0,.004),Z,.022,.0043,brass(0xf1b84a),30);
        block(v(.021,0,.004),v(.053,.009,.007),brass(),.0015);
        for(int j=0;j<2;j++)block(v(.03+j*.013,-.009,.004),v(.008,.014,.007),brass(0xf4c766),.001);
    });
    for(int j=0;j<2;j++)pickups[Tangerine+j]=model([&]{
        float s=j?.074f:.048f;
        at(scale(s),[&]{
            // The fruit rolls around local X. Fill out the shoulders along X
            // only, preserving the YZ contact profile about the .92 pivot.
            constexpr V2 profile[]={{0,.036f},{.203f,-.018f},{.537f,.087f},
                {.791f,.286f},{.961f,.574f},{1,.92f},{.952f,1.269f},
                {.785f,1.574f},{.492f,1.784f},{.245f,1.845f},{0,1.738f}};
            constexpr int around=24,top=std::size(profile)-1;
            constexpr float fullness[]={0,0,.075f,.060f,.007f,0,.011f,.067f,.142f,0,0};
            auto broad=[&](int row){return 1.f+fullness[row]*(j?1.f:.28f);};
            const V extent=v(cosf(pi/26.f),cosf(pi/26.f)*cosf(pi/22.f),1);
            for(int row=0;row<=top;row++){
                int lo=std::max(0,row-1),hi=std::min(top,row+1);
                V2 q=profile[row],d=profile[hi]-profile[lo];
                V span=extent*v(broad(row),1,1);
                float dx=(profile[hi].x*broad(hi)-profile[lo].x*broad(lo))/broad(row);
                // Opposite segments have equal weight. Deeper valleys around
                // the stem fade into a much gentler roll across the equator.
                constexpr float lobe[]={.82f,1.09f,.72f,1.02f};
                float shoulder=1.f-q.x*q.x*.69f;
                for(int i=0;i<=around;i++){
                    int k=i%around;
                    float a=tau*k/around;
                    V radial=v(cosf(a),sinf(a));
                    float valley=row<=1?1.f-.69f*q.x:shoulder*lobe[(k/3)%4];
                    float groove=k%3==1?valley:0;
                    float turn=(1-k%3)*.224f*valley;
                    float slope=mix(d.x,dx,radial.x*radial.x);
                    V normal=unit((radial+v(-radial.y,radial.x)*turn)*d.y/span-Z*slope);
                    if(row==0||row==top)normal=row?Z:-Z;
                    float blush=clamp(.156f+.354f*q.y+.297f*q.x*cosf(a+.51f*q.y)-.196f*groove);
                    int dye=blend(j?0xd74a0b:0xc83e0d,j?0xffb728:0xff9220,blush);
                    if(row>=8)dye=blend(dye,0xb49d31,.25f*(row-8));
                    float ao=row==0?.33f:row==top?.49f:1.f-.174f*groove;
                    float radius=q.x*(1.f-(row<=1?.029f:.064f)*groove);
                    // An integer number of repeats closes the peel at the seam.
                    auto atFruit=vertex(span*radial*radius+Z*q.y,normal,
                        uv((j?4.f:3.f)*i/around,-.208f*row),Mat(dye,Skin,1,.538f),ao);
                    if(!i||!row)continue;
                    auto below=atFruit-around-1;
                    if(row==1)triI(below-1,atFruit,atFruit-1);
                    else if(row==top)triI(below-1,below,atFruit);
                    else quadI(below-1,below,atFruit,atFruit-1);
                }
            }
            rod(Z*1.724f,Z*2.12f,.067f,wood(0x744421),6,.039f);
            V stump=Z*2.12f;
            auto rim=[&](int i){float a=tau*i/6;return stump+v(cosf(a),sinf(a))*.039f;};
            for(int i=0;i<6;i++)tri(stump,rim(i),rim(i+1),wood(0xbc8751),Z);
            for(int i=0;i<5;i++){
                V a=heading(tau*i/5.f),b=crossp(Z,a);
                V bend=Z*1.875f+a*.173f;
                quad(Z*1.774f,bend-b*.089f,Z*1.816f+a*.356f,bend+b*.089f,Mat(0x526624),Z);
            }
            // Spread both tips along the axle without pushing the outer fold
            // any farther into the road when the stem rolls underneath.
            at(scale(v(1.09f,1,1)),[&]{
                blade(Z*1.956f,v(.889f,-.208f,-.289f),.31f,j?.82f:.64f,Mat(0x35712e,Leaf));
            });
            at(scale(v(1.28f,1,1)),[&]{
                blade(Z*1.914f,v(-.567f,.403f,.027f),.224f,-.71f,Mat(0x708d28,Leaf));
            });
        });
    });
    pickups[Tin]=model([&]{
        cyl(Z*.091f,.065,.182,red,28,.004);
        cyl(Z*.095f,.0651,.066,cream,28);
        for(int k:{-1,1})cyl(Z*(.091+k*.088),.067,.006,steel(),28,.0015);
        ring(Z*.183f,Z,.05,.002,brass());
    });
    board=model([&]{
        block(O,v(.559,.322,.042),old,.007);
        // Seat the splinters on the flat cheek, inside both 7 mm bevels.
        // The exposed end is held together by the two existing seat screws.
        splitter(X*.279f,.027f,.307f,.027f,8127,raw);
        Mat strap(0x546b60,WornSteel,.29f,.65f,.28f),seat(0x594438,WornSteel,.24f,.64f,.34f);
        constexpr V2 stock[]={{-.136f,.012f},{-.125f,.022f},{-.097f,.022f},{-.072f,.014f},
                              {.068f,.014f},{.098f,.022f},{.125f,.022f},{.136f,.012f}};
        V a=O,b=O,fold=Z*.0013f;
        for(size_t k=0;k<std::size(stock);k++){
            V2 cut=stock[k];
            V c=v(.208f-cut.y,cut.x,.02165f),d=c+X*(2.f*cut.y);
            if(!k)quad(c-fold,d-fold,d,c,seat);
            else{
                quad(a,b,d,c,strap);
                quad(a-fold,a,c,c-fold,seat);
                quad(b,b-fold,d-fold,d,seat);
            }
            a=c;b=d;
        }
        quad(a,b,b-fold,a-fold,seat);
        for(int i:{-1,1})for(int j:{-1,1}){
            at(trans(v(i*.208f,j*.109f,.021f))*rz(i*.47f+j*.74f),[&]{
                // A dark compressed seat and a shallow slot stay under the old crown.
                spin(O,{{.017f,-.0004f},{.015f,.0009f},{.008f,.0009f}},seat,9);
                spin(O,{{.008f,.0009f},{.007f,.00115f},{0,.00115f}},iron,9);
                V p=Z*.00132f,u=X*.0055f,w=Y*.0012f;
                quad(p-u-w,p+u-w,p+u+w,p-u+w,Mat(0x30251d),Z);
            });
        }
        for(int k=0;k<4;k++)block(v(0,-.1609,-.008+.003*k),v(.469,.0006,.0011),old.tint(.72));
    });
    for(int bitten=0;bitten<4;bitten++)leg[bitten]=model([&]{
        float h=topZ-.02f;
        float cut=.018f*bitten,w=.062f;
        if(!bitten)block(Z*h*.5f,v(w,w,h),old.rotUV(),.004);
        else{
            block(Z*(h+.091f)*.5f,v(w,w,h-.091f),old.rotUV(),.0025);
            block(Z*.012f,v(w,w,.024f),old,.002);
            block(v(0,cut*.5f,.0575f),v(w,w-cut,.068f),raw.rotUV(),.0012);
            for(int i=0;i<9;i++)for(float s:{-1.f,1.f}){
                float x=(i-4)*.0066;float z=.0575f+s*.0335f;
                V a=v(x,-.031,z),b=v(x+.0066,-.031,z),c=v(x+.003,-.031+cut*r.rnd(.21,.99),z-s*r.rnd(.002,.018));
                tri(a,b,c,raw);
                tri(a,c,v(x,.024,z),raw.tint(.86));
            }
        }
        block(v(0,-.031,.198),v(.047,.001,.033),teal,.00045);
        at(trans(v(0,-.032,.198))*rx(pi/2),[&]{bolts(O,.005,iron);});
    });
    plate=model([&]{
        block(v(0,-.031,.198),v(.047,.001,.033),teal,.00045);
        at(trans(v(0,-.032,.198))*rx(pi/2),[&]{bolts(O,.005,iron);});
    });
    sillNail=model([&]{bolts(O,.009,metal);});
    rail=model([&]{
        block(O,v(.418,.035,.043),paint(0x61867b,.32).rotUV(false),.003);
    });
    pickups[LegPiece]=leg[2];pickups[RailPiece]=rail;
    fx[Plank]=model([&]{
        block(O,v(.237,.063,.018),old,.0021);
        splitter(X*.118,.03,.063,.018,261,raw);
        bolts(v(-.094,.0,.0093),.006,iron);
    });
    for(int k=0;k<3;k++)trim[k]=model([&]{
        if(k==0)block(v(0,0,ledge*.5f),v(1.97,.117,ledge),wood(0x996440,.83f),.005);
        else for(int dir:{-1,1}){
            float half=.985f, gap=k==2?.42f:.12f;
            block(v(dir*(half+gap)*.5,0,ledge*.5),v(half-gap,.117,ledge),wood(0x996440,.83f),.004);
            at(pose(v(dir*gap,0,ledge*.5),dir*pi*.5)*ry(-dir*pi*.5),[&]{
                for(int n=0;n<7;n++)block(v((n-3)*.016,0,.008),v(.014,.10,r.rnd(.011,.05)),raw);
            });
        }
        if(k==1)block(v(0,0,.031),v(.35,.117,.064),raw,.002);
        for(int j:{-1,1})for(int i=0;i<3;i++)bolts(v(j*(.48+.19*i),0,ledge+.0004),.009,metal);
    });
    fx[Chip]=model([&]{
        V tip=v(.027,.002,.002),a=v(-.015,-.005),b=v(-.021,.004),c=v(-.016,0,.006);
        tri(a,b,tip,raw);tri(a,tip,c,raw);tri(b,c,tip,raw.tint(.84));tri(a,c,b,raw);
    });
    fx[Pin]=model([&]{block(O,v(.009,.006,.003),metal,.001);});
    fx[Crumb]=model([&]{ball(O,v(.008,.005,.006),Mat(0xffab29),6,4);});
    fx[Glint]=model([&]{ball(O,v(.003,.003,.005),Mat(0xffdf8b,Lamp),5,3);});
    fx[LeafBit]=model([&]{quad(v(-.04,0),v(0,-.018),v(.04,0),v(0,.018),Mat(0xda9f31,Leaf));});
    fx[Dust]=model([&]{ball(O,.0012,Mat(0xeed598,Twinkle),4,2);});
}
}
