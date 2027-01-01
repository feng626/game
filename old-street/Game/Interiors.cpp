#include "Models.hpp"
#include "FinishArt.hpp"
#include "RoomGoods.hpp"
namespace alley {
namespace {
// Compact daybed between a pair of uprights. The turned-down quilt and
// pillow stay in the same takeable set as the frame, even after a recut.
void daybed(Builder& b,V c,Mat panel,int theme){
    const Mat pillow(0xf0dab1,Weave,.45f,.75f);
    const Mat quilt(theme%2?0xa54b38:0x407779,Weave,.81f,.815f);
    b.block(c+Z*.247f,v(1.661f,.775f,.143f),panel);
    b.block(c+Z*.4f,v(1.519f,.744f,.176f),Mat(0xe8c48d,Weave,.74f,.86f),.038f);
    for(int s:{-1,1}){
        float h=s<0?.903f:.584f;
        b.block(c+v(s*.794f,0,h*.5f),v(.096f,.802f,h),panel);
        b.block(c+v(s*.794f,0,h-.023f),v(.122f,.833f,.063f),wood(0x9a613d,.81f));
    }
    b.at(trans(c+v(-.538f,.02f,.551f))*ry(.156f),[&]{
        finishart::field(b,O,v(.388f,.608f,.167f),pillow,theme,true,.056f);
    });
    finishart::field(b,c+v(.206f,-.022f,.513f),v(1.086f,.775f,.075f),quilt,theme,true,.018f);
    finishart::field(b,c+v(.206f,-.404f,.365f),v(1.074f,.048f,.334f),quilt,theme+1);
    b.block(c+v(-.306f,-.019f,.55f),v(.123f,.782f,.036f),pillow);
}

// One loading rack takes the place of the cabinet nearest the display.
// The parcel straps overlap their shelf and pass over the top in one piece.
void stockroom(Builder& b,V c,Mat oak,Mat panel,int theme){
    for(float s:{-1.f,1.f})b.block(c+v(.576f*s,0,.71f),v(.086f,.508f,1.42f),panel);
    b.beam(c+v(-.57f,.194f,.084f),c+v(.57f,.194f,1.356f),.077f,.042f,panel,0,Y);
    for(float h:{.032f,.696f,1.36f})
        b.block(c+Z*h,v(1.276f,.542f,.064f),oak);
    auto parcel=[&](float x,float z,float w,float h,int dye,bool tiedTwice){
        V mid=c+v(x,-.03f,z+h*.5f-.001f);
        b.block(mid,v(w,.392f,h),Mat(dye,Straw,.58f,.83f));
        Mat strap(0x613b2c,Straw,.37f,.82f);
        for(int i=0;i<1+int(tiedTwice);i++){
            float band=tiedTwice?w*(i?-.302f:.302f):-.11f;
            b.block(mid+X*band,v(.047f,.407f,h+.012f),strap);
        }
        V p=mid+v(.079f,-.198f,.039f);
        b.quad(p-X*.071f,p+X*.071f,p+v(.071f,0,.103f),p+v(-.071f,0,.103f),Mat(0xe8d297,Chalk),-Y);
    };
    parcel(0,.064f,.984f,.492f,0xb57a45,true);
    parcel(-.257f,.728f,.491f,.371f,theme%2?0x4c827b:0xa14632,false);
    parcel(.257f,.728f,.448f,.508f,0xb98c56,false);
    parcel(-.163f,1.392f,.737f,.308f,theme%2?0x9b452e:0x49676f,true);
}
} // namespace
// A cutaway is made from the same solids that roll into the road. At rest
// the original facade occludes this entire range. Partition only uses it
// for the damaged view, including the back of a pitched roof.
void Models::roomLayer(int style,int floors,float w,float d,float h,Mat white,Mat hall){
    const int washes[]={0x81b5a8,0x95b4c1,0xd98861,0x9ba86d,0xcb9c5a,0xb96e58};
    const int stain[]={0x753f2a,0x356760,0x3c515d,0x814239,0x6c4c31,0x276970};
    const Mat beam=wood(0x67422a,.89f),oak=wood(0xb87742,1.2f);
    const Mat amber(0xffd791,Lamp),porcelain(0xffdfa7,Glaze,.51f,.31f);
    const Mat ink=paint(0x2a4144,.98f);
    constexpr float thick=.207f,pitch=2.934f;
    const float inside=w-2*thick,depth=d-2*thick;
    const float save=occ;
    auto shell=[&](float bottom,float top,float pad,Mat m){
        // Each return is a closed slab. Butt joints keep the cap builder
        // from bridging the room, even on a diagonal through two corners.
        float x=.5f*w+pad-.5f*thick,y=.5f*d+pad-.5f*thick;
        for(float side:{-1.f,1.f}){
            block(v(0,y*side,(top+bottom)*.5f),v(w+2*pad,thick,top-bottom),m);
            block(v(x*side,0,(top+bottom)*.5f),v(thick,depth+2*pad-.001f,top-bottom),m);
        }
    };
    // The masonry skirt sinks into sloping terrain. Keep it separate from
    // the wood floor so no cellar-sized plug falls out of the front door.
    shell(-1.574f,.7185f,.027f,finishart::wall(Mat(0xb38868,Brick,2.79f,.89f),21));
    // The back of a sash is visible from the *opposite* block when a
    // room tips. Match the outside bays in CityArt, including the market
    // door, the taller attic and the different number of top windows.
    auto elevation=[&](int side){
        float width=(side&1)?d:w,offset=.5f*((side&1)?w:d);
        for(int floor=0;floor<floors;floor++){
            bool attic=style>=9&&floor==floors-1;
            int bays=style>=9||style==0||style==2?4:3;
            if(attic)bays=style==9?2:style==10?3:4;
            float spacing=(width-.36f)/bays;
            float edge=attic?.017f:0.f;
            float wall=width*.5f+edge-((side&1)?thick+.0006f:0.f);
            float front=-offset-edge,back=front+thick;
            float step=pitch*floor,sill=step+.977f,cap=step+2.417f;
            float bottom=floor?step-.003f:.7182f;
            float upper=floor+1==floors?h:step+pitch;
            Mat face=attic?hall:white;
            auto strip=[&](float x0,float x1,float z0,float z1){
                if(x1-x0>.004f&&z1>z0)block(v((x0+x1)*.5f,(front+back)*.5f,(z0+z1)*.5f),
                                             v(x1-x0,thick,z1-z0),face);
            };
            int theme=(style*5+3*floor)%6;
            Mat panel=paint(stain[theme],.904f);
            Mat finish(blend(washes[theme],0xffeccf,.56f),Chalk,1.34f,.84f);
            float last=-wall;
            strip(-wall,wall,bottom,sill);
            strip(-wall,wall,cap,upper);
            // Continuous rail, painted dado and a lighter picture rail.
            float skirt=step+.49f;
            float across=width-2*thick-.018f;
            block(v(0,-offset+thick+.017f,skirt),v(across,.047f,.932f),panel);
            block(v(0,-offset+thick+.023f,sill-.041f),v(across,.098f,.078f),oak);
            block(v(0,back+.027f,cap+.069f),v(across,.082f,.104f),panel);
            block(v(0,back+.006f,cap+.246f),v(across,.018f,.254f),finish);
            for(int n=0;n<bays;n++){
                float x=(n+.5f-.5f*bays)*spacing;
                float j=.36f*spacing;
                bool door=side==0&&!floor&&n==bays/2;
                strip(last,x-j,sill-.003f,cap+.001f);
                last=x+j;
                // A deep reveal, a glass insert and wooden glazing bars.
                // They are solids with separate section materials. No
                // drawing on the outer face of an intact building.
                V p=v(x,back-.079f,step+1.697f);
                bool warm=(style+2*floor+3*n+side)%7==0;
                auto glazing=Mat(warm?0xe9b971:0x6b9ea7,Glaze,.81f,.43f,.073f);
                auto pane=vertices.size();
                finishart::field(*this,p,v(2*j+.006f,.073f,1.452f),glazing,style+2*floor+3*n+side);
                roomgoods::label(vertices,pane,roomgoods::windowPane+16*floor+4*side+n);
                for(float dir:{-1.f,1.f}){
                    block(p+v(j*dir,.059f,0),v(.084f,.17f,1.462f),panel);
                    block(p+v(0,.024f,.69f*dir),v(2*j,.087f,.091f),beam);
                }
                block(p+v(0,.061f,0),v(.057f,.084f,1.354f),beam);
                block(p+v(0,.054f,.237f),v(2*j,.056f,.057f),oak);
                if(door){
                    V doorFoot=v(x,back+.066f,step+.521f);
                    block(doorFoot,v(2*j+.07f,.091f,1.0f),panel);
                    block(doorFoot+Y*.047f,v(2*j-.158f,.025f,.786f),oak);
                    block(doorFoot+v(0,.081f,.169f),v(.067f,.088f,1.32f),beam);
                }else if((style+side+2*n+floor)%4==1){
                    // The rail catches the top of each pleat and projects
                    // from the lintel, not from a pane that can leave the room.
                    float dir=(side+n)%2?1.f:-1.f;
                    Mat cotton(washes[(theme+3)%6],Weave,.41f,.89f);
                    block(p+v(dir*(j-.119f),.171f,.694f),v(.357f,.212f,.065f),panel);
                    for(int i=0;i<3;i++){
                        float dx=dir*(j-.026f-i*.098f);
                        float y=i==1?.261f:.217f;
                        this->beam(p+v(dx,y,.68f),p+v(dx+dir*.102f,y-.031f,-.607f+.043f*i),
                                   .119f,.051f,cotton.tint(i==1?1.06f:.87f),0,Y);
                    }
                }
            }
            strip(last,wall,sill-.003f,cap+.001f);
        }
    };
    for(int s=0;s<4;s++)at(rz(.5f*pi*s),[&]{elevation(s);});
    if(style>=9)block(Z*(h-.065f),v(w-.39f,d-.39f,.13f),stone(0xb2a286,1.42f));
    auto poster=[&](V p,bool fish){
        block(p,v(1.024f,.085f,.78f),beam);
        Mat paper(fish?0xfed69c:0xffe3b1,fish?RoomPrint:Chalk,1,.75f);
        V l=p-v(.444f,.045f,.331f),r=l+X*.888f;
        auto index=vertex(l,-Y,uv(0,1),paper);
        vertex(r,-Y,uv(1,1),paper);
        vertex(r+Z*.662f,-Y,uv(1,0),paper);
        vertex(l+Z*.662f,-Y,uv(0,0),paper);quadI(index,index+1,index+2,index+3);
        if(!fish){
            // Two enamel ridges, a red sun and the river below.
            V at=p-Y*.052f;
            rod(at+v(.201f,0,.143f),at+v(.201f,-.008f,.143f),.105f,Mat(0xd55535),12,-1,true);
            for(int j=0;j<2;j++){
                V base=at-v(.423f,.013f*j,.194f+.083f*j);
                tri(base,base+X*.826f,base+v(j?.536f:.291f,0,j?.237f:.403f),
                    Mat(j?0x395e62:0x90a298),-Y);
            }
        }
    };
    // Two rooms share an offset doorway. Alternate the orientation so
    // removing the same corner exposes different sightlines up the stack.
    for(int floor=0;floor<floors;floor++){
        int theme=(style*5+3*floor)%6;
        float level=floor*pitch+.027f;
        occ=save*.94f;
        block(Z*(level-.0835f),v(inside+.035f,depth+.035f,.167f),
              Mat(floor?0xd59051:0xcda57c,floor?Boards:Paving,1.41f,.78f).rotUV(floor%2));
        bool swap=(floor+style)%2;
        float width=swap?depth:inside,span=swap?inside:depth;
        at(trans(Z*level)*rz(swap?pi*.5f:0.f),[&]{
            const Mat panel=paint(stain[theme],1.16f);
            const Mat lime(blend(washes[theme],0xffe9ba,.62f),Plaster,2.2f,.92f);
            float lintel=2.067f,ceiling=floor+1==floors?h-level-(style>=9?.13f:.202f):pitch-.167f;
            float door=(style%2?-.32f:.32f);
            float edge=.66f;
            occ=save*.89f;
            for(float s:{-1.f,1.f}){
                float length=width*.5f-s*door-edge;
                float x=door+s*(edge+length*.5f);
                block(v(x,0,ceiling*.5f),v(length,.151f,ceiling),lime);
                block(v(x,0,.453f),v(length,.175f,.906f),panel);
                block(v(x,0,.912f),v(length,.212f,.066f),oak);
                block(v(door+s*edge,0,lintel*.5f),v(.127f,.224f,lintel),beam);
                block(v(s*(.5f*width-.094f),0,ceiling*.5f),v(.194f,.248f,ceiling),beam);
                block(v(0,s*span*.307f,ceiling-.076f),v(width,.159f,.152f),beam);
            }
            block(v(door,0,(ceiling+lintel)*.5f),v(edge*2,.155f,ceiling-lintel),lime);
            block(v(door,0,lintel),v(1.558f,.248f,.138f),oak);
            // An enamel pendant also gives a useful scale cue in flight.
            occ=save;
            V hook=v(door,-span*.247f,ceiling);
            rod(hook,hook-Z*.355f,.018f,ink,5);
            spin(hook-Z*.36f,{{.298f,-.155f},{.112f,0},{.067f,.066f},{0,.066f}},panel,10);
            cyl(hook-Z*.524f,.173f,.057f,amber,9);
            for(int side=0;side<2;++side)at(rz(side*pi),[&]{
                // Leave a clear view between both jambs, even in the
                // smaller room at the short end of a two-storey house.
                float left=.25f*width+.351f-(side?-.46f:.46f)*door;
                float right=.25f*width+.351f+(side?-.46f:.46f)*door;
                int use=(style+floor+side*2)%4;
                Mat dye=paint(washes[(theme+side+3)%6],1.12f);
                occ=save*.96f;
                // The rug has a dyed border and one woven centre, both of
                // which stay attached to the board they were lying on.
                V carpet=v(0,-.301f*span,.013f);
                finishart::field(*this,carpet,v(2.368f,1.31f,.024f),Mat(0xf1c488,Weave,.92f,.815f),0,true);
                finishart::field(*this,carpet+Z*.013f,v(2.204f,1.164f,.014f),
                                 Mat(use%2?0xb75338:0x468486,Weave,.87f,.815f),1+use,true);
                poster(v(-left,-.1175f,1.751f),(theme+side)%2);
                const int pair=roomgoods::furniture+4*floor+2*side;
                auto first=vertices.size();
                if((use==0||use==3)&&floor&&(floor==1||floor%3==0)){
                    daybed(*this,v(-left,-.598f,0),panel,theme);
                }else if(use==0||use==3){
                    // Lacquered settee, raised arms, one loose cushion.
                    V c=v(-left,-.61f,.303f);
                    for(int s:{-1,1})block(c+v(.697f*s,0,-.236f),v(.107f,.693f,.136f),beam);
                    block(c,v(1.664f,.828f,.344f),panel);
                    block(c+Z*.245f,v(1.61f,.769f,.191f),dye,.046f);
                    block(c+v(0,.342f,.531f),v(1.674f,.165f,.628f),dye);
                    for(float s:{-1.f,1.f})block(c+v(s*.795f,0,.29f),v(.128f,.829f,.321f),panel);
                    at(trans(c+v(-.352f,.082f,.522f))*ry(.23f)*rx(-.23f),[&]{
                        finishart::field(*this,O,v(.365f,.189f,.37f),Mat(0xffc84e,Weave,.35f,.75f),theme,false,.041f);
                    });
                }else{
                    // A washing stand with a ceramic basin.
                    V c=v(-left,-.458f,0);
                    block(c+Z*.384f,v(1.201f,.609f,.768f),dye);
                    block(c+Z*.804f,v(1.303f,.694f,.085f),oak);
                    block(c+v(0,-.306f,.455f),v(1.083f,.048f,.434f),panel);
                    spin(c+Z*.846f,{{0,0},{.149f,0},{.286f,.171f},{.258f,.194f},{.102f,.047f},{0,.047f}},porcelain,10);
                }
                roomgoods::label(vertices,first,pair);
                auto second=vertices.size();
                // The two-storey market is approached from +Y. Upstairs
                // blocks show their -Y face. Account for the rotated partition.
                bool stock=!floor&&side==(style<6?1-int(swap):int(swap));
                V c=v(right,-.41f,.055f);
                if(stock){
                    stockroom(*this,v(right,-.41f,0),oak,panel,theme);
                }else if(use==3||use==2){
                    block(c+Z*.351f,v(1.301f,.542f,.814f),oak);
                    block(c+Z*1.181f,v(1.146f,.542f,.853f),panel);
                    block(c+v(-.109f,-.282f,1.181f),v(.811f,.048f,.615f),window(0x32595a),.017f);
                    for(int j=0;j<2;j++){
                        rod(c+v(.435f,-.26f,1.279f-j*.243f),c+v(.435f,-.34f,1.279f-j*.243f),.073f,porcelain,8,-1,true);
                        rod(c+Z*1.6f,c+v((j-.5f)*.887f,0,2.046f),.017f,ink,5);
                    }
                }else{
                    // Bookcase with alternating bundles and porcelain urn.
                    c.z=.04f;
                    block(c+v(0,.205f,.916f),v(1.211f,.086f,1.864f),beam);
                    for(float s:{-1.f,1.f})block(c+v(s*.565f,0,.916f),v(.102f,.484f,1.855f),oak);
                    for(int n=0;n<4;n++){
                        block(c+Z*(n*.61f),v(1.264f,.527f,.081f),oak);
                        if(n==3)break;
                        for(int i=0;i<3;++i){
                            float l=.329f+.068f*((style+i+2*n)%3);
                            finishart::field(*this,c+v(.285f*(i-1)-.041f,-.013f,.61f*n+.0395f+.5f*l),
                                  v(.27f,.329f,l),Mat(washes[(theme+i+n)%6],Chalk,.324f,.725f),theme+3*i+n);
                        }
                    }
                    spin(c+Z*1.8695f,{{0,0},{.153f,0},{.207f,.183f},{.093f,.341f},{.095f,.45f},{0,.45f}},porcelain,9);
                }
                roomgoods::label(vertices,second,pair+1);
            });
        });
    }
    occ=save;
}
}
