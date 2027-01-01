#include "World.hpp"

namespace alley {
namespace {
namespace fz=fizz;
constexpr float width=fz::farWall-fz::outside,depth=fz::window-fz::rear;
constexpr float ceiling=3.10f,border=.178f;

// In each wall's frame X runs to the viewer's right, the room is at -Y.
// The 128 mm brass return rail belongs to the working machine in SodaArt.
void inlay(Builder& b,float span,bool oldBoards=false){
    auto strip=[&](float a,float e,float lo,float hi,Mat m){
        b.quad(v(0,-e,hi),v(span,-e,hi),v(span,-a,lo),v(0,-a,lo),m,Z);
    };
    // Lap the buried ends of the workshop floor without changing that mesh.
    float h=oldBoards?.00135f:0.f;
    Mat rim=wood(0x6e422d,.54f),teak=wood(0x996337,.62f);
    strip(0,.018f,0,h,rim);
    strip(.018f,.045f,h,h,teak);
    strip(.045f,.057f,h,h,Mat(0xddbc7a,Glaze,.31f,.53f));
    strip(.057f,.151f,h,h,rim.tint(1.12f));
    strip(.151f,.169f,h,h,teak);
    strip(.169f,border,h,0,Mat(0x285654));
}

void sodaFloor(Builder& b){
    b.block(v(width*.5f,depth*.5f,-.019f),v(width,depth,.034f),Mat(0x605849,Solid,1,.87f));
    b.at(basis(Y,-X,Z,O),[&]{inlay(b,depth,true);});
    b.at(basis(-Y,X,Z,v(width,depth)),[&]{inlay(b,depth);});
    b.at(basis(-X,-Y,Z,v(width-border,0)),[&]{inlay(b,width-2*border);});
    b.at(v(border,depth),[&]{inlay(b,width-2*border);});

    // Octagonal cement pavers. Set the edge down into the joint, never
    // above the marble's contact plane. Small green diamonds key the corners.
    constexpr int nx=6,ny=11;
    constexpr float dx=(width-2*border)/nx,dy=(depth-2*border)/ny;
    constexpr float nib=.042f,gap=.0022f;
    Random wear{872715};
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
        float l=border+i*dx+gap,r=border+(i+1)*dx-gap;
        float a=border+j*dy+gap,d=border+(j+1)*dy-gap;
        V c=v((l+r)*.5f,(a+d)*.5f);
        V corners[]={v(l+nib,a),v(r-nib,a),v(r,a+nib),v(r,d-nib),
                     v(r-nib,d),v(l+nib,d),v(l,d-nib),v(l,a+nib)};
        bool patch=i==1&&j==4;
        Mat tile=Mat(patch?0x9d9e87:0xbfa982,Plaster,1.34f,.73f).tint(wear.rnd(.962f,1.038f));
        auto hub=b.vertex(c,Z,uv(c.x,-c.y),tile);
        for(V p:corners){
            V dir=unit(p-c),q=p-dir*.0045f;
            b.vertex(p-Z*.0012f,unit(Z+dir*.32f),uv(p.x,-p.y),tile,.74f);
            b.vertex(q,Z,uv(q.x,-q.y),tile);
        }
        for(int k=0;k<8;k++){
            auto u=hub+1+2*k,w=hub+1+2*((k+1)%8);
            b.quadI(u,w,w+1,u+1);
            b.triI(hub,u+1,w+1);
        }
    }
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
        V c=v(border+i*dx,border+j*dy);
        Mat stone(0x496f6d,Plaster,.64f,.67f);
        for(int x:{-1,1})for(int y:{-1,1}){
            if((i==0&&x<0)||(j==0&&y<0)||(i==nx&&x>0)||(j==ny&&y>0))continue;
            V u=c+X*(x*.04f),w=c+Y*(y*.04f);
            if(x!=y)std::swap(u,w);
            b.tri(c,u,w,stone,Z);
        }
    }
}

// An old corner of a glazed tile is wired back on. Split the original
// face, so neither the repair nor the exposed clay needs a floating decal.
void repairedTile(Builder& b,const V (&face)[4],Mat tile){
    const V cut[]={v(.156f,0),v(.119f,0,-.034f),v(.094f,0,-.044f),
                   v(.081f,0,-.068f),v(.032f,0,-.091f),v(0,0,-.125f)};
    V l=O,r=O;
    Mat older(0x438288,Glaze,.37f,.552f),clay(0xb58a5a);
    for(int i=0;i<6;i++){
        V p=face[3]+cut[i],h=(i==0?X:i==5?-Z:(X-Z)*.72f)*.0022f;
        if(!i)b.tri(face[1],face[2],p+h,tile,-Y);
        else{
            b.tri(face[1],r,p+h,tile,-Y);
            b.tri(face[3],p-h,l,older,-Y);
            b.quad(r,l,p-h,p+h,clay,-Y);
        }
        l=p-h;r=p+h;
    }
    b.tri(face[1],r,face[0],tile,-Y);
    for(int i:{1,4}){
        V p=face[3]+cut[i],u=v(.012f,0,-.013f),w=v(.0022f,0,.002f);
        V a=p-u+Y*.0007f,d=p+u+Y*.0007f;
        V t=p-u*.84f-Y*.0027f,q=p+u*.84f-Y*.0027f;
        Mat staple(0x86603b,WornSteel,.14f,.55f,.43f);
        b.quad(a-w,t-w,t+w,a+w,staple);
        b.quad(t-w,q-w,q+w,t+w,staple);
        b.quad(q-w,d-w,d+w,q+w,staple);
    }
}

// Rectangular glazed tiles with a shallow rolled lip. The darker blue grout
// is one backing board. No hidden back faces on the individual tiles.
void waist(Builder& b,float l,float r){
    Mat sill=wood(0x533e2c,.69f),trim=wood(0x80502e,.57f);
    auto rail=[&](float z,float h,float reach,Mat m,float bevel=0.f){
        b.block(v((l+r)*.5f,-(reach+.006f)*.5f,z),v(r-l,reach-.006f,h),m,bevel);
    };
    rail(.072f,.144f,.037f,sill,.003f);
    rail(.434f,.586f,.013f,Mat(0x274947));
    rail(.733f,.036f,.024f,Mat(0xe2c997,Glaze,.32f,.46f));
    rail(.768f,.046f,.042f,trim,.004f);
    rail(.79f,.009f,.048f,Mat(0x3d6b61,Glaze,.31f,.53f));
    int n=std::max(1,int((r-l)/.332f+.5f));
    for(int k=0;k<2;k++)for(int i=0;i<n;i++){
        float x=mix(l,r,(i+.5f)/n);
        V c=v(x,-.019f,.286f+k*.287f);
        V u=X*((r-l)*.5f/n-.0021f),up=Z*.1415f;
        V p[]={c-u-up,c+u-up,c+u+up,c-u+up};
        Mat jade=Mat(k?0x247887:0x236875,Glaze,.37f,.468f).tint(.963f+.015f*((i*7+k*3)%6));
        auto base=uint32_t(b.vertices.size());
        V face[4];
        for(int j=0;j<4;j++){
            V q=p[j],edge=unit(q-c);
            face[j]=q-edge*.006f;
            b.vertex(q+Y*.0038f,unit(edge*.73f-Y),uv(q.x,-q.z),jade,.78f);
            b.vertex(face[j],-Y,uv(q.x,-q.z),jade);
        }
        for(int e=0;e<4;e++){
            auto a=base+e*2,d=base+((e+1)%4)*2;
            b.quadI(a,d,d+1,a+1);
        }
        if(l==0.f&&r==depth&&i==8&&k==1)repairedTile(b,face,jade);
        else b.quadI(base+1,base+3,base+5,base+7);
    }
}

void lining(Builder& b,float span,float l=0,float r=0){
    Mat lime(0xe3c996,Plaster,2.28f,.88f);
    if(r>l){
        // Only the inner coat over the workshop and street masonry.
        auto skim=[&](float lo,float hi,float z){
            b.quad(v(lo,-.008f,z),v(hi,-.008f,z),v(hi,-.008f,ceiling),v(lo,-.008f,ceiling),lime,-Y);
        };
        skim(0,l,0);skim(r,span,0);skim(l,r,fz::lintel);
        waist(b,0,l);waist(b,r,span);
    }else{
        b.block(v(span*.5f,-.004f,ceiling*.5f),v(span,.008f,ceiling),lime);
        waist(b,0,span);
    }
    b.block(v(span*.5f,-.03f,3.023f),v(span,.049f,.148f),wood(0x634633,.72f),.004f);
    b.block(v(span*.5f,-.033f,2.947f),v(span,.055f,.024f),paint(0x2d685e,.71f).rotUV(false));
}

// The raised handles slide behind the fixed fascias. Seat the three actual
// indicator cups on the front lip, without duplicating them in this model.
void doorLiner(Builder& b,float l,float r,bool street){
    Mat paintwork=paint(0x1c6671,.67f),oak=wood(0x8b5331,.52f);
    Mat edge(0xbc9355,WornSteel,.32f,.61f,.33f);
    float centre=(l+r)*.5f;
    for(float d:{-1.f,1.f}){
        float x=(d<0?l:r)+.047f*d;
        b.block(v(x,-.029f,.657f),v(.094f,.058f,1.314f),oak.rotUV(),.004f);
        b.block(v(x,-.06f,.68f),v(.056f,.014f,1.27f),paintwork,.003f);
        b.block(v(x-d*.022f,-.067f,.72f),v(.008f,.004f,1.167f),edge);
        b.block(v(x,-.04f,.09f),v(.094f,.08f,.18f),wood(0x61412a,.31f),.006f);
    }
    float reach=street?.044f:.063f;
    b.block(v(centre,-reach*.5f,fz::lintel+.114f),v(r-l+.216f,reach,.228f),paintwork.rotUV(false),.003f);
    b.block(v(centre,-.039f,1.533f),v(r-l+.259f,.074f,.037f),oak,.004f);
    b.block(v(centre,-.048f,1.315f),v(r-l+.201f,.057f,.024f),edge);
    if(street){
        // The pressure line returns behind the cornice, beyond the three
        // working lamps. Saddle feet reach the lime even on the curved part.
        V a=v(r+.089f,-.023f,1.414f),p=v(r+.201f,-.023f,1.459f);
        Mat pipe(0x96714a,WornSteel,.22f,.51f,.36f);
        b.line({a,a+X*.067f,p,v(p.x,p.y,2.971f)},.008f,pipe,8);
        for(float z:{1.563f,2.297f,2.81f})
            b.block(v(p.x,-.02f,z),v(.029f,.029f,.015f),edge);
    }else{
        b.block(v(centre,-.059f,1.431f),v(r-l-.155f,.016f,.109f),oak,.004f);
        for(float s:{-1.f,1.f}){
            V head=v(centre+s*((r-l)*.5f-.131f),-.066f,1.431f);
            b.rod(head,head-Y*.005f,.012f,edge,8,.01f,true);
        }
    }
}

void rafters(Builder& b){
    Mat oak=wood(0x825437,.81f),end=wood(0x503926,.72f);
    // Tongue boards, then short-span cross beams with a housed end at each wall.
    for(int k=0;k<10;k++){
        float x=width*k/10.f,r=width*(k+1)/10.f;
        Mat m=wood(k%3?0xa58057:0x96704b,1.02f).rotUV().pan(.117f*k,.32f*k);
        b.quad(v(x,0,ceiling),v(x,depth,ceiling),v(r,depth,ceiling),v(r,0,ceiling),m,-Z);
        if(k)b.block(v(x,depth*.5f,ceiling-.002f),v(.009f,depth,.005f),end.rotUV());
    }
    for(int k=0;k<4;k++){
        float y=(k+.5f)*depth/4;
        b.block(v(width*.5f,y,3.034f),v(width-.014f,.109f,.132f),oak,.004f);
        for(float x:{.07f,width-.07f})
            b.block(v(x,y,2.956f),v(.135f,.148f,.058f),end,.004f);
    }
}

// A broad brush stroke, fruit and a cut wheel painted over the old lime.
// Carry the wall UV through the pigments, including the tips of
// the brush. The art stays high enough to leave the working bottles uncrowded.
void lemonPaint(Builder& b){
    constexpr float centre=fz::window-fz::mouthY,high=1.402f;
    auto ink=[&](int colour){
        return Mat(colour,Plaster,2.28f,.84f).pan(centre/2.28f,-high/2.28f);
    };
    b.at(v(centre,0,high),[&]{
        Mat sea=ink(0x24666b),milk=ink(0xffe7a2),husk=ink(0xdd891c);
        const V stroke[]={v(-1.013f,-.26f,-.212f),v(-.938f,-.419f,.084f),
            v(-.658f,-.384f,.213f),v(-.062f,-.29f,.337f),v(.519f,-.16f,.388f),
            v(.915f,-.034f,.402f),v(.991f,.178f,.39f),v(1.123f,.372f,.422f)};
        V a=O,d=O;
        for(V t:stroke){
            V l=v(t.x,-.0094f,t.y),r=v(t.x,-.0094f,t.z);
            if(a.y<0)b.quad(a,l,r,d,sea,-Y);
            a=l;d=r;
        }
        auto strokeTip=[&](float x,float z,float length,float rise,Mat m){
            V p=v(x,-.0104f,z);
            b.tri(p,p+v(length,0,rise),p+Z*.017f,m,-Y);
        };
        strokeTip(-1.101f,-.169f,.214f,.084f,sea);
        strokeTip(-.919f,-.352f,.263f,.042f,ink(0x92ac86));
        strokeTip(.712f,.322f,.38f,.055f,ink(0x9eaf8b));
        strokeTip(.836f,.061f,.23f,.084f,ink(0xe3c996));

        // Two colours on opposite sides of a bowed leaf vein.
        auto leaf=[&](V p,V q,float w,float bend){
            V n=unit(crossp(-Y,q-p)),prev=p,edge=O;
            for(int i=1;i<=8;i++){
                float t=i*.125f,g=4*t*(1-t);
                V mid=mix(p,q,t)+n*(bend*g),r=n*(w*g);
                if(i==1){
                    b.tri(prev,mid,mid+r,ink(0x7c9d40),-Y);
                    b.tri(prev,mid-r,mid,ink(0x396639),-Y);
                }else if(i==8){
                    b.tri(prev,mid,prev+edge,ink(0x7c9d40),-Y);
                    b.tri(prev-edge,mid,prev,ink(0x396639),-Y);
                }else{
                    b.quad(prev,mid,mid+r,prev+edge,ink(0x7c9d40),-Y);
                    b.quad(prev-edge,mid-r,mid,prev,ink(0x396639),-Y);
                }
                prev=mid;edge=r;
            }
        };
        leaf(v(-.419f,-.011f,.16f),v(-1.038f,-.011f,.371f),.103f,.026f);
        leaf(v(-.471f,-.012f,.201f),v(-.172f,-.012f,.626f),.119f,.038f);

        // The peel is not an ellipse. Pinch both ends, leave the blossom end
        // longer and fade from amber at the heel to yellow along the shoulder.
        V c=v(-.119f,-.013f,.027f),axis=unit(v(1,0,-.382f)),up=crossp(-Y,axis);
        auto peel=[&](float angle){
            float u=cosf(angle),k=u*u,s=k*k;
            return axis*(u*(.448f+s*s*(.071f+.013f*u)))+
                   up*(.307f*sinf(angle)*(1.f-.091f*u));
        };
        auto dab=[&](V p,Mat m){return b.vertex(p,-Y,uv(p.x,-p.z),m);};
        auto hub=dab(c+Z*.081f,ink(0xffdd42));
        for(int j=0;j<40;j++){
            V r=peel(tau*j/40);
            dab(c+r*.945f,ink(blend(0xda801b,0xffdf4a,smooth(-.241f,.191f,r.z))));
            dab(c+r,ink(r.z<0?0xb35923:0xe6a833));
        }
        for(int j=0;j<40;j++){
            auto p=hub+1+2*j,q=hub+1+2*((j+1)%40);
            b.triI(hub,p,q);b.quadI(p,p+1,q+1,q);
        }
        for(int j=0;j<9;j++){
            auto brush=[&](int k,float reach){
                float t=k/9.f;
                return c-Y*.0009f+peel(1.53f+t*1.076f)*(.741f+reach*(.016f+.13f*sinf(t*pi)));
            };
            b.quad(brush(j,0),brush(j,1),brush(j+1,1),brush(j+1,0),milk,-Y);
        }

        // Seven irregular segments, cream pith and a narrow golden rind.
        V half=v(.378f,-.0152f,-.126f);
        auto slice=[&](float t){return v(.292f*cosf(t),0,.26f*sinf(t)+.044f*cosf(t));};
        for(int i=0;i<7;i++){
            Mat pulp=ink(i%3?0xf3ae26:0xe59819);
            V seed=half-Y*.001f+slice((i+.67f)*tau/7)*.134f;
            auto flesh=[&](int k){
                float t=.2f*k;
                float a=(i+t)*tau/7+mix(.043f,-.043f,t);
                return half-Y*.001f+slice(a)*(k==0||k==5?.696f:.778f);
            };
            for(int j=0;j<5;j++){
                float a=(i+.2f*j)*tau/7;
                V p=slice(a),q=slice(a+tau/35);
                b.tri(half,half+p*.858f,half+q*.858f,milk,-Y);
                b.quad(half+p*.858f,half+p,half+q,half+q*.858f,husk,-Y);
                b.tri(seed,flesh(j),flesh(j+1),pulp,-Y);
            }
        }
        for(int i=0;i<2;i++){
            V p=i?v(.828f,-.012f,.269f):v(.619f,-.012f,.137f);
            float r=i?.082f:.048f;
            auto arc=[&](float a,float size){return p+v(cosf(a),0,sinf(a))*size;};
            for(int k=0;k<13;k++){
                float a=.16f+k*.38f;
                b.quad(arc(a,r-.011f),arc(a,r),arc(a+.38f,r),arc(a+.38f,r-.011f),milk,-Y);
            }
        }
    });
}

// Empty returnables: narrow, unlabeled and open at the neck. Use the old
// glass finish, not the liquid and moving meniscus of the three targets.
void returnBottle(Builder& b,float radius,float h,int tint,bool inverted){
    struct Row{float radius,z,light;};
    constexpr Row neck[]={{.73f,0,.68f},{.978f,.02f,.77f},{1,.07f,.85f},
        {1,.461f,1},{.92f,.562f,1},{.71f,.638f,.98f},{.46f,.717f,.87f},
        {.372f,.816f,.92f},{.37f,.917f,.88f},{.489f,.929f,.81f},
        {.486f,.976f,.88f},{.445f,1,1},{.299f,1,.84f},{.282f,.912f,.61f}};
    constexpr int n=12,rows=int(std::size(neck));
    auto base=b.vertex(Z*(.04f*h),-Z,uv(0,0),Mat(tint,Glass),.72f);
    for(int i=0;i<rows;i++){
        Row q=neck[i],lo=neck[std::max(0,i-1)],hi=neck[std::min(rows-1,i+1)];
        for(int j=0;j<n;j++){
            float angle=tau*j/n;
            V d=v(cosf(angle),sinf(angle));
            V normal=unit(d*((hi.z-lo.z)*h)-Z*((hi.radius-lo.radius)*radius));
            // Pale limewash shows through the broad belly. Leave the thick
            // heel and the folded rim saturated and darker along their edges.
            float front=inverted?d.y:-d.y;
            float clear=smooth(.53f,.98f,front)*(i>=2&&i<=5?.39f:.097f);
            int colour=blend(tint,0xd8cd96,clear);
            if(j==(inverted?4:8)&&i>1&&i<11)colour=blend(colour,0xd4e4c5,.38f);
            b.vertex(d*(radius*q.radius)+Z*(h*q.z),normal,uv(angle*radius,-h*q.z),
                     Mat(colour,Glass),q.light);
        }
    }
    auto mouth=b.vertex(Z*(h*.893f),Z,uv(0,0),tire(0x19312d));
    for(int j=0;j<n;j++){
        auto l=base+1+j,r=base+1+(j+1)%n;
        b.triI(base,r,l);
        for(int i=1;i<rows;i++){
            b.quadI(l,r,r+n,l+n);l+=n;r+=n;
        }
        b.triI(mouth,l,r);
    }
}

// Hemmed towel doubled over the lower retaining rod. Its irregular bottom
// clears the wainscot and the deepest fold clears the edge of the shelf.
void dryingCloth(Builder& b,V rail){
    Mat cotton(0xd8c69b,Denim,.008f,.86f),selvage(0x477774,Denim,.008f,.88f);
    using Fold=std::array<V,7>;
    auto fold=[&](int i){
        float t=i/9.f;
        V p=rail+X*((t-.5f)*.253f);
        float ripple=.0034f*sinf(t*14.f+.64f);
        V low=p+v(.019f,-.013f+ripple,-.251f+.037f*t+.006f*cosf(11*t));
        return Fold{p+v(-.01f,.009f,-.063f),p+v(0,.006f,.006f),
                    p+v(0,-.004f,.008f),p+v(0,-.009f,-.005f),
                    low+Z*.039f,low+Z*.028f,low};
    };
    auto last=fold(0);
    for(int i=1;i<=9;i++){
        auto next=fold(i);
        for(int j=0;j<6;j++)
            b.quad(last[j+1],next[j+1],next[j],last[j],j==4?selvage:cotton);
        last=next;
    }
}

void washRack(Builder& b){
    Mat frame=wood(0x75452c,.63f),edge=wood(0xb17942,.53f);
    Mat clip(0x386662,WornSteel,.37f,.56f,.32f),copper=steel(0xa57a49,.59f);
    constexpr float lower=1.029f,upper=1.432f,top=1.855f;
    b.at(X*(width*.5f),[&]{
        // Broad openings between the uprights leave the daylit plaster exposed.
        for(float x:{-1.111f,.16f,1.111f}){
            b.block(v(x,-.073f,1.426f),v(.047f,.135f,.974f),frame.rotUV(),.003f);
            for(float z:{lower,upper}){
                b.block(v(x,-.138f,z-.017f),v(.049f,.009f,.048f),clip,.003f);
                b.rod(v(x,-.141f,z-.017f),v(x,-.145f,z-.017f),.008f,copper,7,-1,true);
            }
        }
        for(float z:{lower,upper,top}){
            b.block(v(0,-.067f,z-.018f),v(2.334f,.124f,.036f),frame,.003f);
            b.block(v(0,-.128f,z-.015f),v(2.324f,.006f,.012f),edge);
            if(z!=top)b.rod(v(-1.11f,-.13f,z+.115f),v(1.11f,-.13f,z+.115f),.0056f,copper,9);
        }
        for(float x:{-1.11f,1.11f}){
            b.beam(v(x,-.018f,.849f),v(x,-.11f,.996f),.031f,.037f,frame,0,X);
            b.block(v(x,-.018f,.871f),v(.052f,.03f,.086f),clip,.003f);
        }
        b.block(v(-.803f,-.07f,lower+.007f),v(.467f,.105f,.016f),clip,.002f);

        constexpr int jade=0x367765,blue=0x347281,smoke=0x668575,amber=0x966038;
        auto bottle=[&](float x,float z,float r,float h,int colour,bool upside=false){
            V p=v(x,-.071f,z);
            if(upside){
                b.rod(p,p+Z*.071f,.0067f,copper,7);
                b.rod(p+Z*.024f,p+Z*.033f,.0164f,tire(0x3f352a),8,-1,true);
                p.z+=.033f+h;
            }
            b.at(trans(p)*rx(upside?pi:0.f),[&]{returnBottle(b,r,h,colour,upside);});
        };
        for(int i=0;i<3;i++)bottle(-.956f+i*.153f,lower,.039f,.268f,i==1?blue:jade,true);
        bottle(-.292f,lower,.044f,.327f,amber);
        bottle(-.163f,lower,.04f,.284f,smoke);
        bottle(-.037f,lower,.041f,.293f,jade);
        bottle(.362f,lower,.039f,.298f,blue);
        bottle(.482f,lower,.04f,.265f,smoke);
        bottle(-.931f,upper,.042f,.318f,smoke);
        bottle(-.79f,upper,.041f,.302f,blue);
        bottle(-.431f,upper,.044f,.334f,jade);
        bottle(.456f,upper,.036f,.243f,amber);
        bottle(.589f,upper,.043f,.329f,jade);
        bottle(.72f,upper,.044f,.329f,jade);
        bottle(.943f,upper,.041f,.288f,blue);
        dryingCloth(b,v(.819f,-.13f,lower+.115f));
    });
}

void sodaShell(Builder& b){
    b.at(v(fz::outside,fz::rear),[&]{
        sodaFloor(b);
        rafters(b);
        for(float x:{.037f,width-.037f})for(float y:{.037f,depth-.037f}){
            b.block(v(x,y,1.492f),v(.065f,.065f,2.984f),wood(0x684732,.86f).rotUV(),.004f);
            b.block(v(x,y,.077f),v(.072f,.072f,.154f),wood(0x533926,.52f),.003f);
        }
    });
    b.at(basis(Y,-X,Z,v(fz::outside,fz::rear)),[&]{
        constexpr float l=fz::back-fz::rear,r=fz::front-fz::rear;
        lining(b,depth,l,r);
        doorLiner(b,l,r,false);
    });
    b.at(v(fz::outside,fz::window),[&]{
        constexpr float l=fz::left-fz::outside,r=fz::right-fz::outside;
        lining(b,width,l,r);
        doorLiner(b,l,r,true);
    });
    b.at(basis(-X,-Y,Z,v(fz::farWall,fz::rear)),[&]{
        lining(b,width);
        washRack(b);
    });
    b.at(basis(-Y,X,Z,v(fz::farWall,fz::window)),[&]{
        lining(b,depth);
        lemonPaint(b);
    });
}
} // namespace

void Scene::sodaInterior(){
    sodaArt.room=model([&]{sodaShell(*this);});
}
} // namespace alley
