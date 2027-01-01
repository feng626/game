// Small standalone CPU calculation. The Python driver inserts the floor loop
// from the snapshot and the independently patched copy. No game or rendering.
#include "Mesh.hpp"
#include <cassert>
#include <cstring>
#include <numeric>
using namespace alley;
struct Floor:Builder{
    // Same constants and pre-shop random stream as Objects and Decor.
    static constexpr float backWall=-5.48f,hatchHalf=.672f;
    std::vector<uint32_t> firsts;
    uint32_t patinaState=0;
    void make(bool candidate){
        for(int j=0;j<3*9*2*2+2*2*7+41*8;j++)r.get();
        if(candidate){/*NEW*/}else{/*OLD*/}
    }
};
// Integral over actual, unmodified 2048x2048 JPEG channels. A rectangular
// integral approximates mip and anisotropic filtering; no image is generated.
struct Channel {
    static constexpr int n=2048,w=n+1;
    std::vector<uint32_t> prefix;
    Channel(int grain,Channel* extra=nullptr):prefix(w*w){
        if(grain<0)return;
        unsigned char row[3*n];
        for(int y=0;y<n;y++) {
            assert(fread(row,1,sizeof(row),stdin)==sizeof(row));
            uint32_t sum=0,red=0;
            for(int x=0;x<n;x++){
                const unsigned char* p=row+3*x;
                sum+=grain==1?(28*p[0]+55*p[1]+17*p[2]+50)/100:grain==2?p[0]:p[1];
                prefix[(y+1)*w+x+1]=prefix[y*w+x+1]+sum;
                if(extra){red+=p[0];extra->prefix[(y+1)*w+x+1]=extra->prefix[y*w+x+1]+red;}
            }
        }
    }
    double at(double x,double y) const{
        int i=std::min(int(x),n-1),j=std::min(int(y),n-1);
        double u=x-i,v=y-j;
        auto p=&prefix[w*j+i];
        return (1-v)*((1-u)*p[0]+u*p[1])+v*((1-u)*p[w]+u*p[w+1]);
    }
    double sample(double cx,double cy,double dx,double dy)const{
        dx=std::max(1.,dx);dy=std::max(1.,dy);
        double x=cx-.5*dx,y=cy-.5*dy;
        x-=n*floor(x/n);y-=n*floor(y/n);
        double endX=std::min(double(n),x+dx),endY=std::min(double(n),y+dy);
        auto area=[&](double l,double b,double r,double t){return at(r,t)-at(l,t)-at(r,b)+at(l,b);};
        double sum=area(x,y,endX,endY);
        if(x+dx>n)sum+=area(0,y,x+dx-n,endY);
        if(y+dy>n)sum+=area(x,0,endX,y+dy-n);
        if(x+dx>n&&y+dy>n)sum+=at(x+dx-n,y+dy-n);
        return sum/(dx*dy*255.);
    }
};
struct Material {
    Channel base{false},wood{true};
    // Near contribution of the aligned 01C layer for marked strips.
    float amplitude=.80f;
    struct Sample{
        double x,y,u,v,du,dv,g;
        bool strip;
    };
    static Sample from(const Floor& f,int i){
        auto k=f.firsts[i];
        auto a=f.vertices[k],b=f.vertices[k+4];
        double du=(b.uv.x-a.uv.x)/(b.p.x-a.p.x)*2048.;
        double dv=(b.uv.y-a.uv.y)/(b.p.y-a.p.y)*2048.;
        return {a.p.x,a.p.y,2048.*a.uv.x,2048.*a.uv.y,du,dv,double((a.color>>8)&255),(a.params>>24)==255u};
    }
    // Green channel of kind 0 before pow/lighting, at z=-.00015 on the
    // interior of a board, with the real A10 stock, tint, UV and shader mix.
    double G(Sample m,double x,double y,double wx,double wy,V2 alt={0,0})const{
        double u=m.u+(x-m.x)*m.du,v=m.v+(y-m.y)*m.dv;
        if(m.strip)alt=uv(-.25f,.54f);
        double dx=wx*fabs(m.du),dy=wy*fabs(m.dv);
        float a=base.sample(u,v,dx,dy);
        float detail=alt.x!=0?wood.sample(alt.x*v,alt.y*u,fabs(alt.x)*dy,fabs(alt.y)*dx):
                            wood.sample(5.*u,1.27*v,5.*dx,1.27*dy);
        float stain=clamp((detail-.19f)*7.f);
        float footprint=std::max(dx,dy)/2048.;
        float grain=(alt.x!=0?amplitude:1.f)-.64f*smooth(.00075f,.006f,footprint);
        float c=m.g*(a/.49f)*mix(.788f,.69f+.55f*stain,grain);
        float s=fabsf(float(u/256.)-roundf(float(u/256.)));
        float blur=clamp(4.f*dx/2048,.005f,.25f);
        float radius=std::max(.008f,blur);
        float joint=(1.f-smooth(radius-blur,radius+blur,s))*(.008f/radius);
        c*=1.f-.42f*joint;
        float smoothWood=1.f-smooth(-.33f,.09f,y);
        return (c-m.g*.56f)*(1.31f-.29f*smoothWood)+m.g*.56f;
    }
};
// Keep 16 mm comparisons and their filtered footprint inside each cut.
V2 locate(auto lo,auto hi,int j,int k) {
    double x=(lo.x+hi.x)*.5+(k-4)*.12*(hi.x-lo.x-.058)+.0025*sin(3.41*j);
    double y=(lo.y+hi.y)*.5+(j-5)*.095*(hi.y-lo.y-.058)+.002*cos(1.27*k);
    assert(x>lo.x+.026 && x<hi.x-.026 && y>lo.y+.026 && y<hi.y-.026);
    return uv(x,y);
}
struct Stats{
    double x=0,y=0,mean=0,yMove=0,xMove=0,side=0,rx=0,ry=0,wsum=0,range=0,weight=0;
    int boards=0;
};
Stats scan(const Floor& f,const Material& tex,double wx,double wy,double axial=1,double lateral=1,V2 alt={0,0},int zone=0){
    Stats s;
    for(size_t i=0;i<f.firsts.size();i++) {
        const auto& a=f.vertices[f.firsts[i]];const auto& b=f.vertices[f.firsts[i]+4];
        double cx=(a.p.x+b.p.x)*.5,cy=(a.p.y+b.p.y)*.5;
        if(b.p.y-a.p.y<.14||b.p.x-a.p.x<.13)continue;
        bool route=fabs(cx)<=.99&&b.p.y>=-4.2;
        if(zone==3 ? route : !route)continue;
        if(zone==1&&cy>-2.6)continue;
        if(zone==2&&cy<=-2.6)continue;
        Material::Sample m=Material::from(f,int(i));
        m.v+=m.dv*(cy-a.p.y)*(1.-axial);m.dv*=axial;
        m.u+=m.du*(cx-a.p.x)*(1.-lateral);m.du*=lateral;
        double g0=0,area=(b.p.x-a.p.x)*(b.p.y-a.p.y);
        int n=0;
        for(int j=0;j<11;j++)for(int k=0;k<9;k++){
            V2 p=locate(a.p,b.p,j,k);
            double px=p.x,py=p.y;
            auto green=[&](double x,double y){return tex.G(m,px+x,py+y,wx,wy,alt);};
            double g=green(0,0),x1=green(.006,0),y1=green(0,.006);
            double dx=green(.0006,0),dy=green(0,.0016),sid=green(.00065,.0016);
            s.mean+=area*g;s.weight+=area;
            s.x+=area*fabs(x1-g);s.y+=area*fabs(y1-g);
            s.xMove+=area*fabs(dx-g);s.yMove+=area*fabs(dy-g);
            s.side+=area*fabs(sid-g);
            s.rx+=area*fabs(g-green(.016,0));s.ry+=area*fabs(g-green(0,.016));
            g0+=g;++n;
        }
        double m0=g0/n;
        s.wsum+=m0;s.range+=m0*m0;s.boards++;
    }
    return s;
}
void print(const char* name,const Stats& s) {
    printf("%10s N%2d mean G %5.2f; board SD %4.2f; 6mm x/y %5.2f/%5.2f (%.3f); 16mm %.3f; dG along %.3f across %.3f oblique %.3f\n",
        name,s.boards,s.mean/s.weight,sqrt(s.range/s.boards-pow(s.wsum/s.boards,2)),
        s.x/s.weight,s.y/s.weight,s.x/s.y,s.rx/s.ry,s.yMove/s.weight,s.xMove/s.weight,s.side/s.weight);
}
// Isolate only the secondary normal's perturbation (01N), not the
// unchanged normal and roughness from 00N, 00R or screen-space lighting.
struct Secondary {
    Channel r{-1},g{3,&r};
    V2 sample(Material::Sample m,double x,double y,double wx,double wy,bool patch)const{
        double u=m.u+(x-m.x)*m.du,v=m.v+(y-m.y)*m.dv;
        double dx=wx*fabs(m.du),dy=wy*fabs(m.dv);
        double a=patch?-.25*v:5.*u,b=patch?.54*u:1.27*v;
        double sx=patch?.25*dy:5.*dx,sy=patch?.54*dx:1.27*dy;
        float rx=r.sample(a,b,sx,sy)-.5f,gy=g.sample(a,b,sx,sy)-.5f;
        V2 fibres=patch?uv(-gy*.54f,rx*.25f):uv(rx,gy);
        float footprint=std::max(dx,dy)/2048.;
        float grain=(patch?.80f:1.f)-.64f*smooth(.00075f,.006f,footprint);
        float strength=1.29f-.47f*(1.f-smooth(-.33f,.09f,y));
        V2 scales=uv(m.du,-m.dv);scales/=simd_reduce_max(scales);
        return scales*fibres*(1.44f*grain*strength);
    }
    void test(const Floor& f,double wx,double wy)const{
        double rms[2]={},movement[2]={},area=0;
        for(size_t i=0;i<f.firsts.size();++i){
            auto m=Material::from(f,int(i));
            auto hi=f.vertices[f.firsts[i]+4].p;
            double cx=(m.x+hi.x)*.5;
            if(fabs(cx)>.99||hi.y< -4.2||hi.y-m.y<.14||hi.x-m.x<.13)continue;
            double w=(hi.x-m.x)*(hi.y-m.y);
            for(int j=0;j<11;j++)for(int k=0;k<9;k++){
                V2 p=locate(v(m.x,m.y),hi,j,k);
                double px=p.x,py=p.y;
                for(int q=0;q<2;q++){
                    auto a=sample(m,px,py,wx,wy,q);
                    auto b=sample(m,px+.00065,py+.0016,wx,wy,q);
                    rms[q]+=w*simd_length_squared(a);movement[q]+=w*simd_length(b-a);
                }
                area+=w;
            }
        }
        assert(movement[1]<movement[0] && rms[1]<1.05*rms[0]);
        printf("01N %.1f x %.1f mm: slope RMS %.5f -> %.5f; oblique %.5f -> %.5f\n",
               wx*1000,wy*1000,sqrt(rms[0]/area),sqrt(rms[1]/area),movement[0]/area,movement[1]/area);
    }
};
int main(){
    Floor old,candidate;
    old.make(false);candidate.make(true);
    {
    Material mat;
    assert(old.patinaState==candidate.patinaState && old.r.state==candidate.r.state);
    assert(old.indices==candidate.indices && old.vertices.size()==candidate.vertices.size());
    assert(old.firsts==candidate.firsts && old.firsts.size()==208);
    size_t marked=0,triangles=0;
    for(size_t i=0;i<old.vertices.size();i++){
        Vertex a=old.vertices[i],b=candidate.vertices[i];
        if((a.params&255u)==Boards){
            assert((a.params>>24)==0u);
            a.params|=0xff000000u;
            ++marked;
        }
        assert(!memcmp(&a,&b,sizeof(a)));
    }
    assert(marked==8*old.firsts.size());
    for(size_t i=0;i<old.indices.size();i+=3){
        int count=0;
        for(int j=0;j<3;j++){
            auto vtx=candidate.vertices[old.indices[i+j]];
            count+=((vtx.params&255u)==Boards && (vtx.params>>24)==255u);
        }
        assert(count==0||count==3);triangles+=count==3;
    }
    assert(triangles==10*old.firsts.size());
    printf("floor %zu boards; marked %zu/%zu vertices and %zu/%zu triangles; identical geometry, colours, UV, roughness and random states\n",
        old.firsts.size(),marked,old.vertices.size(),triangles,old.indices.size()/3);
    // Five unmarked timber cases plus the F26 glass tag as controls.
    for(auto material:{Mat(0x96704b,Boards,2.46,.86),Mat(0xac7546,Boards,1.65),
        Mat(0x956140,Boards,1.151f,.668f),Mat(0xbc8251,Boards,6.37,.65),
        Mat(0xb0845a,Boards,2.834),Mat(0x733b19,Glass,1,.32f,.24f).edge(1.f)}){
        uint32_t p=material.packed();assert((p&255u)!=Boards || (p>>24)!=255u);
    }
    for(auto p:{uv(.001f,.002f),uv(.002f,.005f),uv(.0038f,.011f),uv(.006f,.019f)}){
        printf("footprint %.2f x %.2f mm\n",p.x*1000,p.y*1000);
        auto a=scan(old,mat,p.x,p.y);
        print("before",a);
        /*STUDY*/
        auto b=scan(candidate,mat,p.x,p.y);
        print("candidate",b);
        assert(b.boards==a.boards && a.boards==61);
        assert(fabs((b.mean-a.mean)/a.weight)<1.1 && b.x/b.y>a.x/a.y && b.rx/b.ry>a.rx/a.ry);
        assert(b.yMove<a.yMove && b.side<a.side && b.xMove<1.05*a.xMove);
    }
    // Separate region: outside the route, different boards, more grazing angles.
    for(auto p:{uv(.00135f,.0027f),uv(.0029f,.0043f),uv(.0042f,.0021f),uv(.0046f,.0094f),uv(.007f,.021f)}){
        auto a=scan(old,mat,p.x,p.y,1,1,uv(0,0),3);
        auto b=scan(candidate,mat,p.x,p.y,1,1,uv(0,0),3);
        assert(a.boards==128 && b.boards==a.boards && fabs((b.mean-a.mean)/a.weight)<1.1);
        assert(b.x/b.y>a.x/a.y && b.side<a.side && b.yMove<a.yMove && b.xMove<a.xMove*1.03);
        printf("holdout %d boards %.2fx%.2fmm: mean %+.2f, x/y %.3f -> %.3f, along %+.1f%% cross %+.1f%% oblique %+.1f%%\n",
            a.boards,p.x*1000,p.y*1000,(b.mean-a.mean)/a.weight,a.x/a.y,b.x/b.y,100*(b.yMove/a.yMove-1),
            100*(b.xMove/a.xMove-1),100*(b.side/a.side-1));
    }
    /*FITTED*/
    }
    Secondary add;
    for(auto p:{uv(.001f,.002f),uv(.002f,.005f),uv(.0038f,.011f),uv(.006f,.019f)})add.test(old,p.x,p.y);
}
