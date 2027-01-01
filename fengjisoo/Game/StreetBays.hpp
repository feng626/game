#pragma once
#include "FinishArt.hpp"

namespace alley::streetbays {
// With the market's existing lot rotations the public side is +Y (side 2).
// Larger blocks face the tram line with their original door and striped canvas.
inline constexpr Label trade[]={Tea,Soda,Keys,Barber,FruitLogo,Garage};
inline int counter(int style,int side,int floor){
    if(floor||side!=(style<6?2:0))return -1;
    if(style>=6)return style%2?0:(style<9?2:1); // keep the door clear, including three-bay villas
    return style==0?2:style==2||style==4?1:0;
}

// At distance each opening retains its own value instead of a single grey
// band. These unbroken LOD meshes never enter Partition. Omit masonry backs
// buried in the glass band and keep the original outer dimensions.
inline void distant(Builder& b,int style,int side,int floor,int n,float width,
                    float offset,float z,float pitch,Mat wall){
    const float extent=width*.4485f;
    auto rim=[&](V c,float w,float h,float depth,Mat m){
        V x=X*w,up=Z*h,d=Y*depth;
        b.quad(c-x+up,c+x+up,c+x+up+d,c-x+up+d,m,Z);
        b.quad(c-x-up+d,c+x-up+d,c+x-up,c-x-up,m,-Z);
        b.quad(c+x-up,c+x-up+d,c+x+up+d,c+x+up,m,X);
        b.quad(c-x-up+d,c-x-up,c-x+up,c-x+up+d,m,-X);
    };
    V c=v(0,-offset-.0565f,z),h=Z*.645f;
    rim(c,extent,.645f,.079f,Mat(0x454d4c));
    int shop=counter(style,side,floor);
    for(int j=0;j<n;j++){
        int seed=(style+2*floor+3*j+side)&7;
        constexpr int panes[]={0x455051,0x535758,0x384a50,0x405156,
                               0x6a6051,0x39454b,0x4e5550,0x495966};
        Mat m(j==shop?0x906f4d:panes[seed]);
        V l=c+X*(j?(j-.5f*n)*pitch:-extent);
        V r=c+X*(j+1<n?(j+1-.5f*n)*pitch:extent);
        // One front quad stands in for the close sash. Keep its exact
        // circuit number in the UV gutter so the reflected window and the
        // visible window switch on together at either distance.
        m=m.edge(211.5f/255.f);
        float u=float(seed*2);
        auto first=b.vertex(l-h,-Y,uv(u,0),m);
        b.vertex(r-h,-Y,uv(u+1,0),m);
        b.vertex(r+h,-Y,uv(u+1,1),m);
        b.vertex(l+h,-Y,uv(u,1),m);
        b.quadI(first,first+1,first+2,first+3);
        if(j){
            V p=l-Y*.0635f,x=X*(pitch*.146f),u=Z*.71f;
            b.quad(p-x-u,p+x-u,p+x+u,p-x+u,wall,-Y);
            rim(p,pitch*.146f,.71f,.123f,wall);
        }
    }
}

// A folded blade with one shaded return. The roots start inside the clay
// trough or the top of the fruit. Thin leaves do not produce a solid cap.
inline void blade(Builder& b,V a,V d,float width,int colour){
    V c=a+d*.49f+Z*(width*.34f),side=unit(crossp(d,Y))*width;
    V n=unit(crossp(d,side)),mid=c-Y*(width*.61f);
    Mat leaf(colour,Leaf,1,.83f);
    auto base=b.vertex(a,n,uv(.5f,0),leaf,.62f);
    b.vertex(c+side,unit(n+side*(.43f/width)),uv(1,.49f),leaf,.94f);
    b.vertex(c-side,unit(n-side*(.43f/width)),uv(0,.49f),leaf,.84f);
    b.vertex(mid,n,uv(.5f,.49f),leaf);
    b.vertex(a+d,n,uv(.5f,1),leaf.tint(1.11f));
    b.triI(base,base+3,base+1);b.triI(base+3,base+4,base+1);
    b.triI(base,base+2,base+3);b.triI(base+3,base+2,base+4);
}

// All goods are shallow, fixed displays in the existing window reveal.
// The local sill is at z=0, the shade rail at z=.966. The frame at y=.06
// and the outer lip at y=-.072 leave a narrow shelf in front of the glass.
inline void windowStock(Builder& b,int kind){
    Mat warm=wood(0xb5783f,.51f),brassKey=steel(0xdbaa58,.54f);
    Mat ivory(0xedd8a4,Glaze,.67f,.5f),iron(0x473934,WornSteel,.57f,.57f,.36f);
    if(kind==Tea){
        // Tea caddies, broad lids and a single enamel trade mark.
        for(int i=-1;i<=1;i++){
            float h=i?.423f:.68f;
            V at=X*(.339f*i);
            auto lacquer=paint(i?0x356962:0x983729,.47f);
            b.block(at+Z*(h*.5f),v(.303f,.107f,h),lacquer);
            b.block(at+Z*(h-.02f),v(.324f,.117f,.087f),brassKey);
            b.block(at+Z*.059f,v(.307f,.111f,.043f),warm);
            if(!i)b.letteringPanel(at+v(0,-.055f,.343f),X*.261f,Z*.312f,Tea,0x9d3624);
        }
    }else if(kind==Keys){
        // A large cut brass key on a peg with a visible hole through the bow.
        V p=v(-.178f,0,.696f);
        b.rod(p+v(0,.072f,.112f),p+v(0,-.059f,.112f),.03f,iron,7,-1,true);
        b.ring(p,-Y,.172f,.046f,brassKey,12,4);
        b.at(trans(p)*ry(-.607f),[&]{
            b.block(-Z*.416f,v(.094f,.062f,.51f),brassKey);
            b.block(v(.075f,0,-.627f),v(.196f,.062f,.088f),brassKey);
            b.block(v(.06f,0,-.508f),v(.131f,.058f,.066f),brassKey);
        });
    }else if(kind==FruitLogo){
        // A low slatted crate keeps the citrus well behind the pavement stalls.
        for(int i=0;i<5;i++){
            V p=v(i<3?.29f*(i-1):.29f*(i-3.5f),.006f,i<3?.196f:.396f);
            b.ball(p,v(.177f,.063f,.156f),Mat(i%2?0xe68126:0xf7aa29,Glaze,.58f,.64f),7,3);
            if(i>2)blade(b,p+v(0,0,.11f),v(i==3?-.212f:.231f,0,.127f),.072f,0x628739);
        }
        b.block(v(0,.01f,.088f),v(1.025f,.11f,.176f),warm);
        b.block(v(0,-.05f,.135f),v(1.062f,.028f,.055f),wood(0x744329,.49f));
    }else if(kind==Soda){
        // A paper wrap replaces the centre band of glass. No second skin.
        for(int i=-1;i<=1;i++){
            V p=X*(.292f*i);
            float s=i?.827f:1.125f;
            b.at(trans(p)*scale(v(1.715f,1,s)),[&]{
                Mat bottle(i?0x409083:0x80b99d,Glaze,1,.28f);
                b.spin(O,{{0,0},{.062f,0},{.062f,.151f}},bottle,7);
                b.spin(O,{{.062f,.151f},{.062f,.298f}},i?ivory:paint(0xb34430),7);
                b.spin(O,{{.062f,.298f},{.062f,.426f},{.028f,.524f},{.028f,.68f},{0,.68f}},bottle,7);
                b.block(Z*.669f,v(.066f,.074f,.048f),brassKey);
            });
        }
    }else if(kind==Barber){
        // A striped porcelain pole and a round hand mirror.
        b.rod(v(-.202f,.058f,.536f),v(-.202f,-.011f,.536f),.282f,ivory,12,-1,true);
        b.rod(v(-.202f,-.01f,.536f),v(-.202f,-.027f,.536f),.233f,window(0x708c8b),12,-1,true);
        b.block(v(-.202f,0,.148f),v(.088f,.059f,.296f),brassKey);
        b.block(v(.291f,0,.468f),v(.207f,.107f,.936f),ivory);
        for(int i=0;i<4;i++){
            V p=v(.188f,-.055f,.022f+.208f*i),d=v(.206f,0,.168f);
            b.quad(p,p+d,p+d+Z*.101f,p+Z*.101f,paint(i%2?0x366986:0xbb3f32),-Y);
        }
    }else{
        V p=Z*.439f;
        b.ring(p,Y,.373f,.068f,tire(0x393634),16,5);
        b.rod(p+Y*.083f,p-Y*.05f,.103f,brassKey,8,-1,true);
        for(int i=0;i<4;i++)b.at(trans(p)*ry(i*pi*.25f),[&]{
            b.block(O,v(.729f,.025f,.036f),ivory);
        });
    }
}

inline void showcase(Builder& b,int style,int side,float pitch,int print,Mat frame,Mat glass){
    int kind=trade[style%6];
    float w=.739f*pitch;
    finishart::sash(b,v(0,-.044f,0),v(w,.062f,1.394f),glass.tint(.78f),print);
    b.block(v(0,-.117f,-.692f),v(w+.036f,.186f,.08f),wood(0x946038,.81f));
    b.block(v(0,-.098f,.35f),v(w+.031f,.131f,.073f),frame);
    for(int s:{-1,1}){
        b.block(v(s*(w*.5f-.014f),-.101f,0),v(.052f,.103f,1.396f),frame);
        b.block(v(s*w*.175f,-.098f,.537f),v(.033f,.074f,.327f),frame);
    }
    b.at(v(0,-.141f,-.652f),[&]{windowStock(b,kind);});
    if(side==2){
        // The opposite face already has its sign above the striped canvas.
        b.block(v(0,-.046f,.985f),v(w+.136f,.188f,.366f),frame);
        float span=kind==Tea?.347f:kind==Keys||kind==Soda?1.078f:.776f;
        b.letteringPanel(v(0,-.143f,.985f),X*span,Z*.281f,trade[style%6],frame.col);
    }
}

// One closed piece draped over the line. A sleeve ends on either side
// of the skirt. The return crosses the rail and shares the creased hem.
inline void linen(Builder& b,V origin,float w,float drop,int colour,bool shirt,float tilt){
    Mat cotton(colour,Weave,.61f,.87f);
    constexpr float cuts[]={-1,-.694f,-.62f,-.234f,.159f,.62f,.702f,1};
    auto slice=[&](int i){
        float u=cuts[i],pull=shirt&&fabsf(u)>.65f?.419f:1.f;
        float fold=.054f*sinf(i*2.66f+.52f);
        V top=origin+v(u*w*.5f,-.022f,.022f);
        V low=origin+v(u*w*.49f+tilt*pull,.027f+fold,-drop*pull+.32f*fold+.031f*u);
        return std::array<V,4>{top,low,low+Y*.021f,top+Y*.044f};
    };
    auto prev=slice(0);
    b.quad(prev[3],prev[2],prev[1],prev[0],cotton);
    for(int k=1;k<8;k++){
        auto p=slice(k);
        for(int j=0;j<4;j++){
            int next=(j+1)%4;
            b.quad(prev[j],prev[next],p[next],p[j],j==1?cotton.tint(.68f):cotton);
        }
        prev=p;
    }
    b.quad(prev[0],prev[1],prev[2],prev[3],cotton);
    for(int s:{-1,1}){
        V peg=origin+X*(s*w*.293f);
        b.block(peg,v(.051f,.063f,.153f),wood(0xb77c40,.32f));
    }
}

inline void laundry(Builder& b,V line,float width,int profile){
    const Mat iron(0x73513a,WornSteel,.74f,.72f,.26f);
    V post=X*(width*.5f-.182f);
    // Both uprights land on the balcony's original side rails.
    for(int s:{-1,1})b.block(line+s*post-Z*.565f,v(.052f,.055f,1.21f),iron);
    b.rod(line-post,line+post,.014f,iron,6);
    float hand=profile%2?1.f:-1.f;
    constexpr int cloth[]={0x498695,0xb4553e,0x436680,0xce9245};
    linen(b,line-X*(hand*width*.268f),1.141f,.959f,cloth[profile%4],true,-.061f*hand);
    linen(b,line-X*(hand*width*.081f),.666f,.812f,0xe4c799,false,.085f*hand);
}

inline void windowBox(Builder& b,V p,float sign){
    // The bottom of the clay trough overlaps the existing balcony rail.
    Mat clay=Mat(0xa75231,Plaster,.62f,.8f);
    b.block(p+Z*.112f,v(1.24f,.249f,.239f),clay);
    b.block(p+Z*.218f,v(1.296f,.263f,.067f),clay.tint(1.27f));
    b.block(p+Z*.25f,v(1.199f,.196f,.022f),wood(0x554230,.73f));
    for(int i=-2;i<=2;i++){
        V root=p+v(i*.21f,-.021f,.254f);
        auto green=i%2?0x729342:0x578343;
        for(float s:{-1.f,1.f})
            blade(b,root,v(s*(.181f+.027f*i),.013f*i,.108f+.041f*(i+2)),.097f,green);
        if(i%2)continue;
        blade(b,root,v(sign*.059f,.022f,.41f+.063f*i),.078f,0x8da54a);
    }
}
} // namespace alley::streetbays
