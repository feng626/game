// Isolated generated CPU fixture. No Game, renderer, asset loader or Metal.
#include "World.hpp"
#include <cassert>
#include <cstring>
#include <numeric>
#include <cmath>
using namespace alley;
namespace alley {
struct Row: Scene {
    void oldFront(float s,float y,float span,int style);
    void newFront(float s,float y,float span,int style);
    void row(bool change){
        ac=800;treePot=801; // shared draws, geometry not needed
        auto homes=[&](float s,float y,float span,int style){
            if(change)newFront(s,y,span,style);
            else oldFront(s,y,span,style);
        };
        /*ROW*/
    }
};
/*ORIGINAL*/
/*CANDIDATE*/
}
inline V pos(const Vertex& a){return v(a.p.x,a.p.y,a.p.z);}
inline V norm(const Vertex& a){return v(a.n.x,a.n.y,a.n.z);}
constexpr unsigned markGlass=0x7f892b10u;
bool same(V a,V b){return simd_all(a==b);}
int testRow(unsigned seed){
    Row a{},b{};a.r.state=b.r.state=seed;
    a.row(false);b.row(true);
    assert(a.vertices.size()==b.vertices.size() && a.indices==b.indices);
    assert(a.meshes.size()==8 && b.meshes.size()==8);
    assert(a.r.state==b.r.state && a.fixed.empty() && b.fixed.empty());
    assert(a.groups.size()==24 && b.groups.size()==24 && a.sites.size()==24 && b.sites.size()==24);
    for(size_t i=0;i<a.sites.size();i++){
        auto& p=a.sites[i];auto& q=b.sites[i];
        assert(same(p.base,q.base)&&same(p.half,q.half)&&p.group==q.group&&p.kind==q.kind);
        assert(p.collision==q.collision&&p.yaw==q.yaw&&p.scale==q.scale&&p.route==q.route);
        auto& h=a.groups[i];auto& k=b.groups[i];assert(h.size()==k.size());
        for(size_t j=0;j<h.size();++j){
            assert(h[j].mesh==k[j].mesh && !memcmp(&h[j].transform,&k[j].transform,sizeof(M)));
            assert(simd_all(h[j].tint==k[j].tint)&&simd_all(h[j].mark==k[j].mark));
        }
    }
    int count=0,faces=0,glass=0;float err=0;
    auto match=[&](V p){
        float sx=p.x<0?1:-1;
        bool back=p.y>4.573f;
        float width=back?5.74f/3:2.26f;
        float y=back?7.443f:2.313f;
        float cx=back?(p.y>y?width:-width):-width*.5f;
        V2 coord=uv(((p.y-y)*sx-cx)/(.67f*width),ground(y)+1.951f-p.z);
        assert(!back||sx==1);
        return coord;
    };
    for(size_t i=0;i<b.vertices.size();++i){
        auto& p=a.vertices[i];auto& q=b.vertices[i];
        if((p.params&255u)==Glass)glass++;
        assert(p.params!=markGlass);
        if(!memcmp(&p,&q,sizeof(Vertex)))continue;
        assert(same(pos(p),pos(q))&&same(norm(p),norm(q))&&p.color==q.color);
        assert(q.params==markGlass&&(q.params&0xffffffu)==p.params);
        assert((q.color&0xffffff)==(q.p.x<0&&q.p.y<4.573f?0x28404au:0x323a37u));
        assert(q.n.x*(q.p.x<0?1.f:-1.f)>.9999f);
        V2 coordinate=match(pos(q));
        err=std::max(err,simd_length(coordinate-q.uv));
        assert(fabsf(fabsf(q.uv.x)-.5f)<.00001f && fabsf(fabsf(q.uv.y-.281f)-.695f)<.00001f);
        ++count;
    }
    for(int i=0;i<8;i++){
        auto& p=a.meshes[i];auto& q=b.meshes[i];
        assert(p.start==q.start&&p.count==q.count&&p.film==q.film&&p.cutout==q.cutout);
        assert(same(p.bounds.l,q.bounds.l)&&same(p.bounds.h,q.bounds.h));
        int inMesh=0;
        for(size_t j=q.start;j<q.start+q.count;j+=3){
            Vertex u=b.vertices[b.indices[j]],v=b.vertices[b.indices[j+1]],w=b.vertices[b.indices[j+2]];
            int n=(u.params==markGlass)+(v.params==markGlass)+(w.params==markGlass);
            assert(n==0||n==3);
            if(n==0)continue;
            ++inMesh;
            // Fracture::insert lerps UVs across the original triangle.
            for(float t:{.17f,.51f,.891f}){
                V point=mix(pos(u),pos(v),t);
                V2 uv1=u.uv*(1-t)+v.uv*t;
                V2 uv2=match(point);
                err=std::max(err,simd_length(uv1-uv2));
            }
        }
        assert(inMesh==((i==0||i==4)?2:i==1?4:0));
        faces+=inMesh;
    }
    assert(err<.000003f&&count==16&&faces==8);
    printf("row %u->%u: %zu vertices (%d glass), %zu triangles, 24 unchanged sites, %d vertices/%d triangles retinted, max UV err %.2g\n",
           seed,a.r.state,b.vertices.size(),glass,a.indices.size()/3,count,faces,err);
    return count;
}
// Compare the hero-rig tyres on parked postal/ice vans and the saloon's fixed tyres.
// No stepped game. Assemble only the actual wheel primitives and three wave rings.
struct Van {float w,l,h; K k; Body body; V p;float yaw;
    M base()const{return trans(p)*rx(descent(p.y))*rz(-yaw);}
    V light(int side)const{
        int d=k==K::Post?-1:1;
        return pt(base(),v(side*w*.5f*.758f,d*(l*.5f+.005f+.0415f),h*.37f*1.098f));
    }
};
const Van post={1.42f,2.82f,1.76f,K::Post,Body::Post,road(-2.39,30.74),-.138f};
const Van ice={1.67f,3.40f,2.02f,K::Ice,Body::Popsicle,road(2.04,35.94),pi-.28f};
const Van car={1.77f,3.735f,1.61f,K::Car,Body::Case,road(-1.94,42.93),.24f};
V2 pixel(const Camera& c,V q){return c.project(q).xy*uv(1152,648);}
struct Observation {int tick;V eye;float yaw;V player;float size;V2 lights[4];};
const Observation observations[]={/*OBS*/};
Camera calibrate(const Observation& o){
    const V anchor[]={post.light(-1),post.light(1),ice.light(1),ice.light(-1)};
    Camera c;c.eye=o.eye;
    float loss=1.e8f,pitch=-.32f,tan=.51f;
    for(int k=0;k<5;k++){
        float step=.008f*powf(.1f,k);
        float p=pitch,t=tan;
        for(int i=-18;i<=18;i++)for(int j=-18;j<=18;j++){
            c.angle(o.yaw,p+i*step);c.tangent=t+j*step;
            float accum=0;
            for(int n=0;n<4;n++)accum+=simd_length_squared(pixel(c,anchor[n])-o.lights[n]);
            if(accum<loss){loss=accum;pitch=p+i*step;tan=c.tangent;}
        }
    }
    c.angle(o.yaw,pitch);c.tangent=tan;
    printf("burst%d tan %.5f pitch %.5f lamp RMS %.3f px\n",o.tick,tan,pitch,sqrtf(loss/4));
    assert(loss<4.f*2.f*2.f);
    return c;
}
namespace alley {
    const Mat ink=tire(0x392a23);
    /*WAGON*/
}
struct Wheels:Models{
    Wheels(){
        /*HERO_MATS*/
        /*WHEEL*/
        /*WAVE*/
    }
    Draws placed(const Van& a)const{
        Draws list;auto form=a.body;
        const auto& b=a;float spin=0,turn=0;
        M root=b.base();
        /*AT*/
        /*WHERES*/
        return list;
    }
    float gap(M root, int id)const{
        float low=1e7f;
        auto m=meshes[id];
        for(unsigned i=m.start;i<m.start+m.count;++i){
            V x=pt(root,pos(vertices[indices[i]]));
            assert(fabsf(x.x)<3.99f&&x.y>25.f&&x.y<60.72f);
            low=std::min(low,x.z-ground(x.y)+.001f);
        }
        return low*1000;
    }
    void contacts(){
        for(auto a:{post,ice}){
            auto list=placed(a);
            assert(list.size()==4);
            printf("parked %s tread gap (mm)",a.k==K::Post?"post":"ice");
            for(auto& t:list){
                float d=gap(t.transform,t.mesh);
                printf(" %+.2f",d);assert(d> -5&&d<1.f);
            }
            // The black arch is not the moving tyre. Test its low point separately.
            float l=a.l,wide=a.w*.5f;
            int arch=model([&]{
                Mat tin=steel(0xc8b89d,.37);
                for(int d:{-1,1})for(int i:{-1,1}){
                    /*ARCH*/
                }
            });
            printf(", fixed arch gap %+.2f mm\n",gap(a.base(),arch));
        }
        int m=model([&]{wagonWheels(car.w*.5f*.947f,car.l*.297f,car.l*.081f,steel(),true);});
        float low=gap(car.base(),m);
        assert(low>=-.1f&&low<=1.1f);
        printf("parked saloon tyre gap %+.2f mm\n",low);
    }
    void waveCheck(const Observation& o){
        auto cam=calibrate(o);
        auto tyres=placed(post);
        for(int j=0;j<2;j++){
            V x=pt(tyres[j].transform);
            x.z=ground(x.y)-.001f;
            auto uvp=pixel(cam,x);
            printf("rear %d road under axle (%.2f,%.2f) ",j,uvp.x,uvp.y);
            assert(fabsf(uvp.y-418)<6);
        }
        puts("");
        if(o.tick!=4360)return;
        // 4300 = one-tick B after gate +330 W and 31 idle. Town tick precedes special().
        auto& s=*this;Draws l;
        float echo=.74f;for(int j=4300;j<o.tick;j++)echo-=1.f/120;
        float size=o.size;V p=o.player;Body body=Body::Cart;
        /*PULSE*/
        assert(l.size()==3);
        // Sample just the two 15 x 13 wheel bands in the recorded image.
        // Depth comes from the actual three rings. Front faces use the
        // same analytical projection, with no colour raster or post effects.
        bool covered[2][15][13]={};
        for(auto& draw:l){
            auto m=meshes.at(draw.mesh);
            for(size_t i=m.start;i<m.start+m.count;i+=3){
                V2 a[3];float maxY=-1e4f;
                for(int j=0;j<3;j++){
                    auto q=pt(draw.transform,pos(vertices.at(indices.at(i+j))));
                    a[j]=pixel(cam,q);maxY=std::max(maxY,q.y);
                }
                if(maxY>=29.28f)continue;
                auto cross=[](V2 u,V2 v){return u.x*v.y-u.y*v.x;};
                auto b=a[1]-a[0],c=a[2]-a[0];float det=cross(b,c);
                if(fabsf(det)<1e-6f)continue;
                for(int f=0;f<2;f++)for(int h=0;h<15;h++)for(int k=0;k<13;k++){
                    V2 t=uv((f?448:337)+h+.5f,408+k+.5f)-a[0];
                    float u=cross(t,c)/det,v=cross(b,t)/det;
                    if(u>=0&&v>=0&&u+v<=1)covered[f][h][k]=true;
                }
            }
        }
        int n=0;
        for(auto& q:covered)for(auto& s:q)for(bool b:s)n+=b;
        printf("gold ring coverage (before wheel y) %d/390\n",n);
        assert(n>70);
    }
};
// Use lower bar ends and three real mullion lines to recover pitch and
// facade setback from turn2857. The four RGB patches are independent.
struct Sash {
    Camera cam;
    float front=-4.64f;
    static constexpr float width=1.5142f,cy=1.183f;
    const float centerZ=ground(2.313f)+1.67f;
    Sash(){
        cam.eye=/*EYE*/;
        constexpr float yaw=/*YAW*/;
        float pitch=-.081f,tan=.509f,loss=1e8f;
        for(int pass=0;pass<5;pass++){
            float stride=.1f*powf(.12f,pass);
            float f=front,p=pitch,t=tan;
            for(int i=-10;i<=10;i++)for(int j=-10;j<=10;j++)for(int k=-10;k<=10;k++){
                float q=f+i*stride;
                if(q> -4.36f||q< -4.94f)continue;
                cam.angle(yaw,p+j*stride*.1f);cam.tangent=t+k*stride*.15f;
                if(cam.tangent<.485f)continue;
                auto m=cam.view();
                auto project=[&](V point){
                    V4 a=m*w4(point,1);
                    return uv(576,324)+a.xy*uv(576,-324)/a.w;
                };
                auto at=[](V2 a,V2 b,float x){return a.y+(b.y-a.y)*(x-a.x)/(b.x-a.x);};
                float err=0;
                auto add=[&](float x){err+=x*x;};
                for(int z=-1;z<=1;z++){
                    V bar=v(q+.190f,cy+width*.251f*z,centerZ);
                    V2 a=project(bar-Z*.695f),b=project(bar+Z*.695f);
                    const float top[]={445,546.5f,640},btm[]={446.5f,547,639.5f};
                    add(at(a.yx,b.yx,90)-top[1+z]);add(at(a.yx,b.yx,170)-btm[1+z]);
                }
                V base=v(q+.142f,cy,centerZ-.695f);
                V2 a=project(base-Y*width*.5f),b=project(base+Y*width*.5f);
                add(at(a,b,375)-227);add(at(a,b,531)-230);add(at(a,b,661)-233);
                if(err<loss){loss=err;front=q;pitch=p+j*stride*.1f;tan=cam.tangent;}
            }
        }
        cam.angle(yaw,pitch);cam.tangent=tan;
        printf("turn2857 estimated front %.3f, tan %.4f pitch %.4f, frame RMS %.3f px\n",
               front,tan,pitch,sqrtf(loss/9));
        assert(loss<36.f);
    }
    V world(float x,float y)const{
        V ray=cam.forward+cam.tangent*(cam.right*(x-576)-cam.up*(y-324))/324.f;
        return cam.eye+ray*((front+.142f-cam.eye.x)/ray.x);
    }
    V2 paneUV(V p)const{return uv((p.y-cy)/width,centerZ+.281f-p.z);}
};

int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    for(unsigned seed:{120038u,19u,49543u})testRow(seed);
    Wheels f;f.contacts();
    for(auto& o:observations)f.waveCheck(o);
    /*VISUAL*/
    puts("PASS — parked wheels, pavement, frontage geometry, draw groups, seeded layout, glass regions");
}
