// Only the two receiver builders are compiled. No renderer or game link.
#include "World.hpp"
#include <cassert>
#include <cstring>
namespace alley {
/*CLIP*/
struct Test:Scene{
    unsigned i0=0,i1=0,v0=0,v1=0;
    void build(bool changed){
        if(!changed){/*BEFORE*/}
        else{/*AFTER*/}
    }
    const Vertex& vertexAt(unsigned k)const{return vertices[indices[k]];}
    V point(unsigned k)const{auto p=vertexAt(k).p;return v(p.x,p.y,p.z);}
    V pos(unsigned j)const{auto a=vertices.at(j).p;return v(a.x,a.y,a.z);}
    bool blocked(V eye,V q)const{
        // Intersect a segment against the opaque assembly before the target.
        V ray=q-eye;
        for(int id:{receiverSide[0],dial}){
            auto mesh=meshes[id];
            for(unsigned i=mesh.start;i<mesh.start+mesh.count;i+=3){
                V a=point(i),u=point(i+1)-a,w=point(i+2)-a;
                V h=crossp(ray,w),r=eye-a;
                float det=dotp(u,h);
                if(fabsf(det)<1.e-10f)continue;
                float b=dotp(r,h)/det;
                if(b<0||b>1)continue;
                V p=crossp(r,u);
                float c=dotp(ray,p)/det;
                if(c<0||c+b>1)continue;
                float t=dotp(w,p)/det;
                if(t>0&&t<.99995f)return true;
            }
        }
        return false;
    }
};
struct Frame{
    const char *name;
    V eye;
    V screws[4];
    // Focal length and pitch recovered from four cheek screws. CSV eye
    // coordinates rounded to millimetres, yaw fixed at the listed 0.03.
    Camera fit()const{
        Camera c;c.eye=eye-radio::start();
        float error=1.e20f,tangent=1,pitch=0;
        for(int i=-1900;i<=500;i++){
            float tilt=i*.0001f;
            c.angle(.03f,tilt);
            float cross=0,area=0,norm=0;
            for(int k=0;k<4;k++){
                V d=v(k%2?.454f:-.454f,-.066f,k<2?.329f:.103f)-c.eye;
                V ray=v(dotp(d,c.right),-dotp(d,c.up))/dotp(d,c.forward);
                V obs=screws[k]-v(576,324);
                cross+=dotp(ray,obs);area+=len2(ray);norm+=len2(obs);
            }
            float focal=cross/area,err=norm-focal*cross;
            if(err<error){error=err;pitch=tilt;tangent=324.f/focal;}
        }
        printf("%s fitted pitch %.4f, tan %.4f, screw RMS %.2f px\n",name,pitch,tangent,sqrtf(fmaxf(0,error/8)));
        assert(error<8*7*7);
        c.angle(.03f,pitch);c.tangent=tangent;
        return c;
    }
};

static V socket(){return v(-radio::half-.019f+.074f,-.368f,.065f);}
static bool same(Bounds a,Bounds b){return len2(a.l-b.l)==0&&len2(a.h-b.h)==0;}
void unchanged(const Test& a,const Test& b){
    assert(a.r.state==b.r.state&&a.meshes.size()==b.meshes.size());
    assert(a.receiverSide[0]==b.receiverSide[0]&&a.receiverSide[1]==b.receiverSide[1]);
    assert(a.i0==b.i0&&a.v0==b.v0&&a.vertices.size()-a.v1==b.vertices.size()-b.v1);
    assert(a.indices.size()-a.i1==b.indices.size()-b.i1);
    assert(!memcmp(a.vertices.data(),b.vertices.data(),a.v0*sizeof(Vertex)));
    assert(!memcmp(&a.vertices[a.v1],&b.vertices[b.v1],(a.vertices.size()-a.v1)*sizeof(Vertex)));
    for(unsigned k=0;k<a.indices.size();k++)if(k<a.i0||k>=a.i1){
        unsigned q=k<a.i0?k:k-a.i1+b.i1;
        assert(!memcmp(&a.vertexAt(k),&b.vertexAt(q),sizeof(Vertex)));
    }
    for(size_t j=0;j<a.meshes.size();j++){
        const auto m=a.meshes[j],n=b.meshes[j];
        assert(same(m.bounds,n.bounds)&&m.cutout==n.cutout&&m.film==n.film);
        assert(m.count==n.count+(int(j)==b.receiverSide[0]?a.i1-b.i1:0));
        assert(m.start==n.start+(int(j)>b.receiverSide[0]?a.i1-b.i1:0));
    }
    for(int i=0;i<radio::patches;i++){
        const auto& m=a.grille[i];const auto& n=b.grille[i];
        assert(same(m.bounds,n.bounds)&&len2(m.center-n.center)==0&&m.edge==n.edge);
        assert(m.mesh==n.mesh&&m.adjacent==n.adjacent&&m.seams.size()==n.seams.size());
        for(size_t j=0;j<m.seams.size();j++)
            assert(!memcmp(&m.seams[j],&n.seams[j],sizeof(m.seams[j])));
    }
    printf("PASS %zu mesh IDs/bounds/flags; %d cloth cells and seams; outside edit identical; RNG %u\n",
        b.meshes.size(),radio::patches,b.r.state);
    printf("coil V %u -> %u, T %u -> %u; left bank T %u -> %u; vertex/index bytes saved %zu\n",
        a.v1-a.v0,b.v1-b.v0,(a.i1-a.i0)/3,(b.i1-b.i0)/3,a.meshes[a.receiverSide[0]].count/3,
        b.meshes[b.receiverSide[0]].count/3,(a.v1-b.v1)*sizeof(Vertex)+(a.i1-b.i1)*sizeof(uint32_t));
    assert(a.v1>b.v1&&a.i1>b.i1);
}
void geometry(const Test& s){
    const V a=socket();
    float lining=1,beam=1,area=1;
    for(unsigned i=s.i0;i<s.i1;i++){
        assert(s.indices[i]>=s.v0&&s.indices[i]<s.v1);
        V p=s.point(i);auto n=s.vertexAt(i).n;
        V normal=v(n.x,n.y,n.z);
        assert(fabsf(len2(normal)-1)<1.e-5f&&std::isfinite(len2(p)));
        lining=fminf(lining,p.x+radio::half-.0095f);
        beam=fminf(beam,.071f-sqrtf(1.2f)/4.27f-(p.x+radio::x-.524f*p.y));
        if((i-s.i0)%3==0){
            V face=crossp(s.point(i+1)-p,s.point(i+2)-p);
            assert(dotp(face,normal)>0);
            area=fminf(area,len(face)*.5f);
        }
    }
    printf("clearance lining %.3f mm, light cone %.2f mm, min triangle area %.3f mm^2\n",lining*1e3f,beam*1e3f,area*1e6f);
    assert(lining>0&&beam>0&&area>1.e-9f);
    constexpr int steps=22,n=6,end=18*steps;
    unsigned helix=s.v0+(steps+1)*2*4,clip=helix+(end+1)*n;
    assert(s.v1-clip==128);
    V high=a+v(.046,0,.29),low=a+v(.056,-.048,.14),axis=unit(high-low);
    V seat=mix(high,low,.091f/.15f),across=unit(crossp(axis,xy(seat-a))),out=crossp(across,axis);
    float root=0,inner=0,outer=1;
    for(unsigned j=clip;j<s.v1;j++){
        V p=s.pos(j),d=p-seat;
        float x=dotp(d,out),r=len(d-axis*dotp(d,axis));
        if(x<-.02f)root=fmaxf(root,len(xy(p-a)));
        else if(r<.004f)inner=fmaxf(inner,r);
        else outer=fminf(outer,r*cosf(pi/12));
    }
    float hold=.037f*cosf(pi/steps)-root;
    printf("saddle roots inside core by >= %.3f mm; grip ri %.3f / ro >= %.3f mm; lead %.3f..3.600 mm\n",
        hold*1e3f,inner*1e3f,outer*1e3f,3.6f*cosf(pi/6));
    assert(root>0&&hold>0&&inner>0&&inner<.0036f*cosf(pi/6)&&outer>.0036f);
    // Distance to the existing lead or to a box enclosing the whole saddle.
    auto distances=[&](V p){
        V d=p-seat;
        V u=v(dotp(d,out),dotp(d,across),dotp(d,axis));
        V q=simd_clamp(u,v(-.0265f,-.0058f,-.0052f),v(.0058f,.0058f,.0052f));
        return v(len2(d-axis*dotp(d,axis)),len2(u-q));
    };
    V c[end+1];
    float minLead=1,minClip=1,minStep=1;
    for(int j=0;j<=end;j++){
        V p=O;
        for(int i=0;i<n;i++)p+=s.pos(helix+j*n+i);
        c[j]=p/n;
        for(int i=0;i<n;i++){
            V q=s.pos(helix+j*n+i);
            assert(fabsf(len(q-c[j])-.00445f)<2.e-7f);
            if(j==0||j==end){
                float z=j?.27f:.064f;
                assert(fabsf(q.z-a.z-z)<.011f&&len(xy(q-a))<.054f*cosf(pi/18));
            }
        }
        if(j>=steps)minStep=fminf(minStep,c[j].z-c[j-steps].z);
        if(!j)continue;
        assert(c[j].z>c[j-1].z);
        // Squared distance to a line/convex box along each segment is convex.
        for(int k=0;k<2;k++){
            float lo=0,hi=1;
            for(int t=0;t<20;t++){
                float l=(2*lo+hi)/3,h=(lo+2*hi)/3;
                if(distances(mix(c[j-1],c[j],l))[k]<distances(mix(c[j-1],c[j],h))[k])hi=h;else lo=l;
            }
            float dist=sqrtf(distances(mix(c[j-1],c[j],(lo+hi)*.5f))[k])-.00445f;
            if(!k)minLead=fminf(minLead,dist-.0036f);else minClip=fminf(minClip,dist);
        }
    }
    printf("18 turns, both ends inside caps, min axial pitch %.3f mm; wire to sloped lead %.3f mm, to saddle box %.3f mm\n",
        minStep*1e3f,minLead*1e3f,minClip*1e3f);
    assert(minLead>.00005f&&minClip>.00005f&&minStep>.0095f);
}

void inspect(const Test& s,Frame f,bool active=true){
    Camera c=f.fit();
    auto px=[&](V p){return c.project(p)*v(1152,648,1);};
    float grille=1e4,objects=1e4;
    for(float z:{0.f,radio::top})grille=fminf(grille,px(v(-.411f,-.004f,z)).x);
    // World-space boxes wider than the full pencil and both left nuts, at rest.
    for(V p:{v(-.275,-3.42,.08),v(-.318,-3.328,.024),v(-.276,-3.287,.024)})
        for(int d:{-1,1})for(float z:{0.f,.025f})
            objects=fminf(objects,px(xy(p)+v(-p.z,d*p.z,z)-radio::start()).x);
    Bounds all,paper,strap,visible;
    int count=0,grip=0;
    for(unsigned i=s.i0;i<s.i1;i+=3){
        int col=s.vertexAt(i).color&0xffffff;
        auto p=s.point(i),q=s.point(i+1),r=s.point(i+2);
        for(V z:{p,q,r}){
            all.add(px(z));
            if(col==0xb28b59)paper.add(px(z));
            if(col==0x987249)strap.add(px(z));
        }
        if(col!=0xb28b59&&col!=0x987249)continue;
        V center=(p+q+r)/3.f,u=px(center);
        if(u.x<0||u.x>=1152||u.y<0||u.y>=648||u.z<c.nearZ||dotp(crossp(q-p,r-p),c.eye-center)<=0)continue;
        if(s.blocked(c.eye,center))continue;
        if(col==0xb28b59){count++;visible.add(u);}else grip++;
    }
    printf("  coil x %.1f..%.1f, sleeve %.1f x %.1f px (%d visible centroids), saddle %.1f x %.1f px (%d); to grille %.1f, pencil/nuts %.1f px\n",
        all.l.x,all.h.x,paper.size().x,paper.size().y,count,strap.size().x,strap.size().y,grip,
        grille-all.h.x,objects-all.h.x);
    assert(grille>all.h.x&&objects>all.h.x);
    if(active)assert(count>=6&&grip&&visible.size().y>8);
    // Probe angular perturbations of the same eye, not movement or live camera behaviour.
    float clearance=10000;
    float pitch=asinf(c.forward.z);
    for(float yaw:{-.11f,.03f,.17f})for(float d:{-.105f,0.f,.105f}){
        c.angle(yaw,pitch+d);
        float right=-1e4f,left=1e4f;
        for(unsigned j=s.v0;j<s.v1;j++)right=fmaxf(right,px(s.pos(j)).x);
        for(float z:{0.f,radio::top})left=fminf(left,px(v(-.411f,-.004f,z)).x);
        for(V p:{v(-.275,-3.42,.08),v(-.318,-3.328,.024),v(-.276,-3.287,.024)})
            for(int k:{-1,1})for(float z:{0.f,.025f})
                left=fminf(left,px(xy(p)+v(-p.z,k*p.z,z)-radio::start()).x);
        clearance=fminf(clearance,left-right);
    }
    printf("  projected grille/object gap, 3 x 3 angle sweep (including off-screen): >=%.1f px\n",clearance);
    assert(clearance>0);
}
void check(){
    Test a,b;
    a.build(false);b.build(true);
    unchanged(a,b);
    geometry(b);
    inspect(b,{"radio",/*radio*/,{v(341,261),v(827,261),v(341,381),v(824,380)}});
    inspect(b,{"mouth",/*mouth*/,{v(313,254),v(861,256),v(313,390),v(855,390)}});
    inspect(b,{"glimpse",/*glimpse*/,{v(256,248),v(917,246),v(256,411),v(917,410)}});
    inspect(b,{"tear",/*tear*/,{v(188,234),v(981,236),v(196,432),v(972,429)}},false);
}
}
int main(){setbuf(stdout,nullptr);alley::check();}
