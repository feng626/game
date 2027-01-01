#pragma once
#include "Math.hpp"
#include <functional>

namespace alley {
enum Surface : uint8_t {
    Boards, Timber, Jade, Paving, Plaster, WornSteel, Bark, Roof, Grit, Brick, Peeling, Tarmac,
    Solid, Enamel, BrightMetal, Rubber, Glass, Leaf, Lamp, Skin, Straw, Chalk, Glaze, BoltPaint, Twinkle, HandPaint, Water, Wake, Glow, Landscape, Canopy, Weave, Stencil, ScreenPrint, Kinescope, KoiPoster, CanopyLinen, Denim, SplitBrick, SplitFibre, SplitGlaze, RoomPrint
};
static_assert(Denim==37&&SplitBrick==38&&RoomPrint==41); // Street.metal, opaque workwear
enum Label { ShopLogo, RoadName, Barber, Soda, Tea, Keys, BusRoute, FruitLogo, StopName, Garage, Bridge, Stop, Mail, SodaCart, Wharf, ClockFace, FairQuay, FairWheel, RailPark, HighCar, CloudPier, Runway, Hotel, Festival, BayTea, Isle, SweetShop, HandCraft, FruitShop, Goldfish, Takeoff, RoundTrip, ClockworkCourt, BackToShop, YardEntrance, CourtName, SweetOrange, NightFerry, FlowerLane, FilmClub,
    KitchenSign, MarketSign, ToySign, SchoolSign, MillSign, SpanSign, SparrowSign, FarmSign, PumpSign, CoralSign, TicketSign, ReturnSign, LabelCount };
inline constexpr const char* lettering[]={"江桥修理铺","江桥街","理 发","冰汽水","茶","配钥匙","江桥 07","甜 橘","江桥街站","修 车","江桥","慢","邮 政","老 冰 棍","江桥码头","远 航 号",
    "江心游乐港","环江摩天轮","蒸汽小火车","云中缆车","云栖码头","水上机场","江桥旅社","花灯夜市","老茶馆","百灯湾","糖水铺","老物件","果子行","金鱼店","起 飞","环岛线",
    "发条天井","回修理铺","发 条","天 井","橘子丰收","夜渡江桥","花圃","老街照相馆",
    "铜壶厨房","橘子超市","风车玩具","榕树小学","水轮机厂","江桥工地","云雀车站","河湾农场","地下泵房","沉船花园","十站环线","回老街"};
inline constexpr int sheetRows=13;
static_assert(std::size(lettering)==LabelCount&&LabelCount<=4*sheetRows);
struct Mat {
    int col;
    Surface kind;
    float tile,rough,metal;
    bool swap=false;
    V2 offset{0,0};
    float abrasion=0;
    Mat(int c=0xffffff, Surface s=Solid, float t=1, float r=.62f,float m=0):col(c),kind(s),tile(t),rough(r),metal(m){}
    Mat tint(float a)const{Mat m=*this;m.col=shade(col,a);return m;}
    Mat rotUV(bool y=true)const{Mat m=*this;m.swap=y;return m;}
    Mat pan(float u,float v)const{Mat m=*this;m.offset=uv(u,v);return m;}
    Mat edge(float amount)const{Mat m=*this;m.abrasion=amount;return m;}
    uint32_t packed()const{return (uint32_t(clamp(abrasion)*255)<<24)|uint32_t(kind)|(uint32_t(clamp(rough)*255)<<8)|(uint32_t(clamp(metal)*255)<<16);}
};
inline Mat lacquer(int c,float r=.32f){return Mat(c,Enamel,.24f,r,.28f);}
inline Mat steel(int c=0xc0b5a5,float r=.32f){return Mat(c,BrightMetal,.41f,r,.87f);}
inline Mat wood(int c=0xd39559,float t=.46f){return Mat(c,Timber,t,.56f);}
inline Mat paint(int c=0x35695c,float t=1.32f){return Mat(c,Jade,t,.52f).rotUV();}
inline Mat stone(int c=0xb19c87,float t=1.7f){return Mat(c,Paving,t,.89f);}
inline Mat tire(int c=0x252224){return Mat(c,Rubber,.2f,.72f);}
inline Mat brass(int c=0xde9d4d){return steel(c,.33f);}
inline Mat window(int c=0x18343a){return Mat(c,Glass,1,.17f,.54f);}
constexpr Mat* noMat=nullptr;
struct Vertex {
    struct Compact {float x,y,z;} p,n;
    V2 uv;
    uint32_t color,params;
};
static_assert(sizeof(Vertex)==40);
struct Mesh {
    uint32_t start=0,count=0;
    Bounds bounds;
    bool cutout=false,film=false;
};
using Id=int;
struct Draw {
    int mesh;
    M transform;
    V4 tint;
    V4 mark{};
};
struct Draws:std::vector<Draw>{
    void add(int m,M t=matrix_identity_float4x4,V4 tint=V4{1,1,1,1}){if(m>=0)push_back({m,t,tint});}
};
struct Builder {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<Mesh> meshes;
    M xf=matrix_identity_float4x4;
    float occ=1;
    Random r{120038};
    Mesh pending;
    uint32_t beginIndex=0;
    void begin(){pending={};pending.start=(uint32_t)indices.size();beginIndex=(uint32_t)vertices.size();xf=matrix_identity_float4x4;occ=1;}
    int finish(){
        pending.count=(uint32_t)indices.size()-pending.start;
        if(beginIndex<vertices.size()&&(vertices[beginIndex].params&255)==Canopy)pending.cutout=true;
        meshes.push_back(pending);
        return (int)meshes.size()-1;
    }
    // Adjacent, same-material pieces can share a draw until the first bite.
    // Only the index range is aliased. Never duplicate the original vertices.
    int joined(int first,int last){
        Mesh all=meshes[first];
        all.count=meshes[last].start+meshes[last].count-all.start;
        for(int i=first+1;i<=last;i++){
            all.film=all.film||meshes[i].film;
            all.bounds.add(meshes[i].bounds.l);
            all.bounds.add(meshes[i].bounds.h);
        }
        meshes.push_back(all);
        return int(meshes.size())-1;
    }
    template<class F> int model(F fn){begin();fn();return finish();}
    template<class F> void at(M m,F fn){M save=xf;xf=xf*m;fn();xf=save;}
    template<class F> void at(V p,F fn){at(trans(p),fn);}
    uint32_t vertex(V p,V n,V2 tex,Mat m,float ao=1){
        p=pt(xf,p);n=unit(vec(xf,n));
        if(m.kind==Kinescope||m.kind==ScreenPrint)pending.film=true;
        pending.bounds.add(p);uint32_t off=(uint32_t)vertices.size();
        V2 map=(m.swap?tex.yx:tex)/m.tile+m.offset;
        vertices.push_back({{p.x,p.y,p.z},{n.x,n.y,n.z},map,(uint32_t)m.col|(uint32_t(clamp(ao*occ)*255+.5f)<<24),m.packed()});
        return off;
    }
    void triI(uint32_t a,uint32_t b,uint32_t c){indices.insert(indices.end(),{a,b,c});}
    void quadI(uint32_t a,uint32_t b,uint32_t c,uint32_t d){indices.insert(indices.end(),{a,b,c,a,c,d});}
    V2 flat(V p,V n)const{
        V a=simd_abs(n);
        if(a.z>=std::max(a.x,a.y))return uv(p.x,-p.y);
        if(a.x>a.y)return uv(p.y,-p.z);
        return uv(p.x,-p.z);
    }
    void tri(V a,V b,V c,Mat m,V n=O){
        if(len2(n)<.01f)n=unit(crossp(b-a,c-a));
        uint32_t i=vertex(a,n,flat(a,n),m);vertex(b,n,flat(b,n),m);vertex(c,n,flat(c,n),m);
        triI(i,i+1,i+2);
    }
    void quad(V a,V b,V c,V d,Mat m,V n=O){
        if(len2(n)<.01f)n=unit(crossp(b-a,d-a));
        uint32_t i=vertex(a,n,flat(a,n),m);vertex(b,n,flat(b,n),m);vertex(c,n,flat(c,n),m);vertex(d,n,flat(d,n),m);
        quadI(i,i+1,i+2,i+3);
    }
    void grid(V o,V u,V w,int nu,int nw,Mat m,V normal=O){
        V n=len2(normal)>.1f?normal:unit(crossp(u,w));
        for(int k=0;k<=nw;k++)for(int j=0;j<=nu;j++){
            V p=o+u*(float(j)/nu)+w*(float(k)/nw);
            uint32_t i=vertex(p,n,flat(p,n),m);
            if(j&&k)quadI(i-nu-2,i-nu-1,i,i-1);
        }
    }
    // Text is painted on a physical board. Left and up are expressed in local object space.
    void letteringPanel(V center,V across,V up,Label text,int tint){
        constexpr float dy=1.f/sheetRows;
        float x=(int(text)%4)*.25f,y=(int(text)/4)*dy;
        V n=unit(crossp(across,up)),d=across*.5f,u=up*.5f;
        Mat m(tint,HandPaint,1,.55f);
        uint32_t i=vertex(center-d-u,n,uv(x+.0005,y+dy-.001f),m);
        vertex(center+d-u,n,uv(x+.2495,y+dy-.001f),m);
        vertex(center+d+u,n,uv(x+.2495,y+.001),m);
        vertex(center-d+u,n,uv(x+.0005,y+.001),m);
        quadI(i,i+1,i+2,i+3);
    }
    // Flat panels and a separate rounded edge strip. All dimensions are overall sizes.
    void block(V p,V size,Mat m,float bevel=0){
        V h=size*.5f;
        float b=std::min(bevel,simd_reduce_min(h)*.93f);
        V l=h-b;
        V axis[3]={X,Y,Z};
        for(int j=0;j<3;j++){
            int k=(j+1)%3,t=(j+2)%3;
            V d=axis[j],u=axis[k]*l[k],f=axis[t]*l[t];
            for(float s:{-1.f,1.f}){
                V c=p+d*(s*h[j]);
                quad(c-u-f,c+u-f,c+u+f,c-u+f,m,d*s);
            }
            if(b<=0)continue;
            for(float a:{-1.f,1.f})for(float e:{-1.f,1.f}){
                V n1=axis[k]*a,n2=axis[t]*e,dir=d*l[j],c=p+n1*l[k]+n2*l[t];
                V nn=unit(n1+n2);
                auto ev=[&](V q,V norm){return vertex(q,unit(norm+nn*.33f),flat(q,norm),m);};
                uint32_t i=ev(c-dir+n1*b,n1);
                ev(c+dir+n1*b,n1); ev(c+dir+n2*b,n2);ev(c-dir+n2*b,n2);
                quadI(i,i+1,i+2,i+3);
            }
        }
        if(b<=0)return;
        for(float x:{-1.f,1.f})for(float y:{-1.f,1.f})for(float z:{-1.f,1.f}){
            V sign=v(x,y,z),q=p+l*sign;
            tri(q+X*x*b,q+Y*y*b,q+Z*z*b,m,unit(sign));
        }
    }
    void beam(V a,V b,float x,float y,Mat m,float bevel=0,V normal=Z){
        at(along(a,b,normal),[&]{block(O,v(x,y,len(b-a)),m,bevel);});
    }
    // Rounded rectangle extrusion. The hinge, bus panels, rubber trim and castings share this profile.
    void shell(V,V,float,float,int,int=5)=delete;
    void shell(V p,V size,float radius,float bevel,Mat m,int slices=5){
        V h=size*.5f;
        radius=std::min(radius,std::min(h.x,h.y)-.00001f);
        float r=std::max(.00001f,radius),b=std::min({bevel,r*.98f,h.z*.96f});
        struct Ring{float z,in,ang;};
        std::vector<Ring> rings;
        if(b>0){
            for(int i=-3;i<=0;i++){float a=i*pi/6;rings.push_back({-h.z+b+b*sinf(a),b*(1-cosf(a)),a});}
            for(int i=0;i<=3;i++){float a=i*pi/6;rings.push_back({h.z-b+b*sinf(a),b*(1-cosf(a)),a});}
        }else rings={{-h.z,0,0},{h.z,0,0}};
        uint32_t start=(uint32_t)vertices.size(),n=4*(slices+1);
        for(uint32_t k=0;k<rings.size();++k){
            Ring g=rings[k];
            for(uint32_t j=0;j<n;j++){
                int corner=j/(slices+1);
                float a=(corner+float(j%(slices+1))/slices)*pi*.5f;
                V d=v(cosf(a),sinf(a)),c=v((corner==0||corner==3?1:-1)*(h.x-r),(corner<2?1:-1)*(h.y-r));
                V q=p+c+d*(r-g.in)+Z*g.z;
                V norm=d*cosf(g.ang)+Z*sinf(g.ang);
                float e=std::abs(sinf(2*g.ang));
                float cornerWear=std::abs(sinf(2*a));
                // Encode only local edge curvature; wear must not swim as the vehicle turns.
                vertex(q,norm,flat(q,norm),m.edge(.089f+.84f*e+.38f*cornerWear));
                if(k>0){uint32_t i=start+k*n,t=(j+1)%n;quadI(i-n+j,i-n+t,i+t,i+j);}
            }
        }
        M local=simd_inverse(xf);
        for(int top:{0,1}){
            uint32_t k=top?uint32_t(rings.size()-1):0;
            V center=p+Z*rings[k].z,normal=Z*(top?1.f:-1.f);
            uint32_t c=vertex(center,normal,flat(center,normal),m.edge(.0f));
            for(uint32_t j=0;j<n;j++){
                auto q=vertices[start+k*n+j].p;V a=pt(local,v(q.x,q.y,q.z));vertex(a,normal,flat(a,normal),m);
                triI(c,c+1+j,c+1+(j+1)%n);
            }
        }
    }
    // Surface of revolution about local Z, radii along the profile from bottom to top.
    void spin(V p,std::initializer_list<V2> profile,Mat m,int n=24,bool smoothSides=true){
        std::vector<V2> ring(profile);
        for(int i=1;i<(int)ring.size();i++){
            V2 l=ring[i-1],h=ring[i],s=h-l;
            if(simd_length(s)<1e-7f)continue;
            for(int j=0;j<=n;j++){
                float a=tau*j/n;
                V d=v(cosf(a),sinf(a));
                V norm=unit(d*s.y-Z*s.x);
                if(!smoothSides&&j>0){
                    V prev=v(cosf(a-tau/n),sinf(a-tau/n));
                    V q=unit((d+prev)*.5f*s.y-Z*s.x);
                    quad(p+prev*l.x+Z*l.y,p+d*l.x+Z*l.y,p+d*h.x+Z*h.y,p+prev*h.x+Z*h.y,m,q);continue;
                }
                if(!smoothSides)continue;
                uint32_t k=vertex(p+d*l.x+Z*l.y,norm,uv(a*l.x,-l.y),m);
                vertex(p+d*h.x+Z*h.y,norm,uv(a*h.x,-h.y),m);
                if(j)quadI(k-2,k,k+1,k-1);
            }
        }
    }
    void cyl(V p,float r,float h,Mat m,int n=20,float b=0){
        float z=h*.5f;
        b=std::min({b,z*.99f,r*.98f});
        spin(p,{{0,-z},{r-b,-z},{r,b-z},{r,z-b},{r-b,z},{0,z}},m,n);
    }
    void rod(V a,V b,float r,Mat m,int sides=8,float end=-1,bool cap=false){
        if(len2(b-a)<1e-12f)return;
        float l=len(b-a)*.5f; if(end<0)end=r;
        at(along(a,b),[&]{
            if(cap)spin(O,{{0,-l},{r,-l},{end,l},{0,l}},m,sides);
            else spin(O,{{r,-l},{end,l}},m,sides);
        });
    }
    void line(std::initializer_list<V> path,float r,Mat m,int n=8){
        auto it=path.begin();V p=*it++;
        while(it!=path.end()){rod(p,*it,r,m,n);p=*it++;}
    }
    void ball(V p,V s,Mat m,int n=16,int bands=9){
        for(int j=0;j<=bands;j++){
            float a=pi*(float(j)/bands-.5f);
            for(int i=0;i<=n;i++){
                float k=tau*i/n;V normal=v(cosf(a)*cosf(k),cosf(a)*sinf(k),sinf(a));
                uint32_t ix=vertex(p+s*normal,unit(normal/s),uv(k*s.x,-a*s.z),m);
                if(i&&j)quadI(ix-n-2,ix-n-1,ix,ix-1);
            }
        }
    }
    void ball(V p,float r,Mat m,int n=16,int bands=9){ball(p,v(r,r,r),m,n,bands);}
    void ring(V center,V normal,float rad,float tube,Mat m,int sides=32,int n=8,float arc=tau){
        M axes=along(center-normal,center+normal);
        for(int j=0;j<=sides;j++){
            float a=j*arc/sides;V d=vec(axes,v(cosf(a),sinf(a)));
            for(int i=0;i<=n;i++){
                float t=i*tau/n;V q=d*cosf(t)+normal*sinf(t);
                uint32_t ix=vertex(center+d*rad+q*tube,q,uv(rad*a,t*tube),m);
                if(i&&j)quadI(ix-n-2,ix-n-1,ix,ix-1);
            }
        }
    }
};
}
