#pragma once
namespace optics {
constexpr V dim=propSize(cameraForm);
const float zRatio=dim.z/(dim.y*.64f);
template<class A> Draws cameraPose(const A& a,float open=0,float steer=0,float angle=0,float time=0,
                                  M root=matrix_identity_float4x4,bool active=true){
    Draws q;a.poseAt(q,root,open,steer,angle,time,active);
    assert(q.size()==(active?7u:1u));
    if(active){
        assert(q[0].mesh==a.mount().lid&&q[1].mesh==a.mount().chin);
        for(int j=2;j<6;j++)assert(q[j].mesh==a.wheel);
    }
    assert(q.back().mesh==a.mount().base);return q;
}
int vertexCount(const CameraModel& a,const Draws& list){
    int n=0;
    for(auto& d:list){
        auto& m=a.meshes.at(d.mesh);
        std::set<unsigned> v;
        for(unsigned i=m.start;i<m.start+m.count;i++)v.insert(a.indices.at(i));
        n+=int(v.size());
    }
    return n;
}
void invariant(Baseline& a,Reworked& b,bool side){
    a.make();b.make();
    const auto& r=a.mount();const auto& q=b.mount();
    assert(a.meshes.size()==b.meshes.size()&&a.r.state==b.r.state);
    assert(r.base==q.base&&r.lid==q.lid&&r.chin==q.chin&&r.extra==q.extra&&r.farID==q.farID&&a.wheel==b.wheel);
    assert(r.height==q.height&&r.length==q.length&&len(r.pivot-q.pivot)==0&&r.extra==-1);
    int id=int(exhibit(cameraForm));
    assert(a.objectID[id]==b.objectID[id]&&a.distantID[id]==b.distantID[id]);
    for(size_t i=0;i<a.meshes.size();i++)
        assert(same(a,b,int(i))==(r.chin!=int(i)&&int(i)!=r.lid));
    for(auto i:b.indices)assert(i<b.vertices.size());
    for(auto& v:b.vertices){
        float n=len(normal(v));
        assert(std::isfinite(len(point(v)))&&std::isfinite(n)&&n>.99f&&n<1.01f);
    }
    auto frost=[](CameraModel& model){
        std::vector<Vertex> p;
        auto mesh=model.meshes.at(model.mount().chin);
        for(auto i=mesh.start;i<mesh.start+mesh.count;i++){
            const auto& v=vert(model,i);
            if(fabsf(v.p.y+.493f)<1e-6f&&kindOf(v)==Glaze)p.push_back(v);
        }
        return p;
    };
    auto u=frost(a),other=frost(b);
    assert(u.size()==144&&other.size()==144&&!memcmp(u.data(),other.data(),u.size()*sizeof(Vertex)));
    int samples=0;
    for(float turn:{-.49f,0.f,.49f})for(float time:{-.426847f,.0f,.426847f})for(int i=0;i<=8;i++)
    for(bool live:{false,true})for(M root:{matrix_identity_float4x4,scale(v(.575f,.908f,.474f)),rx(.145f)*scale(.58f/dim.x)}){
        auto was=cameraPose(a,i/8.f,turn,41*time,time,root,live);
        auto now=cameraPose(b,i/8.f,turn,41*time,time,root,live);
        for(size_t k=0;k<was.size();k++){
            const Draw& x=was[k];const Draw& y=now[k];
            assert(x.mesh==y.mesh&&!simd_length(x.tint-y.tint)&&!simd_length(x.mark-y.mark));
            for(int j=0;j<4;j++)assert(!simd_length(x.transform.columns[j]-y.transform.columns[j]));
        }
        samples++;
    }
    auto x=cameraPose(a),y=cameraPose(b);
    int delta=int(b.vertices.size())-int(a.vertices.size());
    printf("FIXED %d poses, base %u far %u wheel %u triangles, pivot, IDs, RNG, ordered draws, transforms and 48 ground-glass triangles intact\n",
           samples,a.meshes[r.base].count/3,a.meshes[r.farID].count/3,a.meshes[a.wheel].count/3);
    printf("BUDGET active %zu draws %d -> %d triangles (lower %u -> %u upper %u -> %u) indexed vertices %d -> %d delta %+d model bytes\n",
           y.size(),tris(a,x),tris(b,y),a.meshes[r.lid].count/3,b.meshes[r.lid].count/3,
           a.meshes[r.chin].count/3,b.meshes[r.chin].count/3,vertexCount(a,x),vertexCount(b,y),
           delta*40+(int(b.indices.size())-int(a.indices.size()))*4);
}
// Each triangle is counted, including its hidden parts. Not a GPU timing.
double projected(const CameraModel& m,const Draws& list,const Camera& c){
    double area=0;
    for(auto& d:list){
        const auto& mesh=m.meshes.at(d.mesh);
        auto corner=[&](unsigned i){return xy(pixel(c,pt(d.transform,loc(m,i))));};
        for(unsigned i=mesh.start;i<mesh.start+mesh.count;i+=3){
            V p=corner(i);
            area+=.5*std::abs(crossp(corner(i+1)-p,corner(i+2)-p).z);
        }
    }
    return area;
}
Camera station(const Follow& f,float az,float tangent,float frame=.356f){
    float s=dim.y/f.length,d=len(xy(f.eye-f.p))*s,h=(f.eye.z-f.p.z)*s;
    Camera c;c.tangent=tangent;c.eye=Z*h-heading(az*deg)*d;
    c.angle(az*deg,atan2f(.231f*dim.y-h,d)+atanf(tangent*frame));
    return c;
}
Camera checkView(float angle,float pitch=10.f,float range=2.8f){
    return inspectHero(cameraForm,angle,pitch,range,.394f);
}
V basePoint(V p){return v(p.x,p.y,p.z/zRatio);}
int screen(Geometry& geo,const Draws& list,const Camera& c){
    auto id=geo.scene.rig[int(cameraForm)].chin;
    Sight sight(geo,{{'p',list}});int visible=0;
    for(int i=-5;i<=5;i++)for(int j=-6;j<=6;j++){
        V p=pt(list.back().transform,v((i+.0004f)*.0176f,-.493f,.446f+(j+.0004f)*.022f));
        auto h=sight.hit(c.eye,p,1.0001f);
        if(h.ok()&&h.id==id&&fabsf(h.t-1.f)<.00002f&&kindOf(geo.first(h))==Glaze)visible++;
    }
    return visible;
}
}
