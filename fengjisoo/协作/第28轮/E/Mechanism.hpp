#pragma once
#include "PlateView.hpp"
namespace check {
// Material-specific first hits: camera lamp and front glass, physical teeth
// of both jaws, rear shaft samples. Camera and target are in world space.
struct Features {
    int lamp=0,lens=0,lower=0,upper=0;
    unsigned blocker=0;
    float rowWidth=0;
};
inline Features faceCheck(const Game& g,const View& f,const Sight& ray,const Camera& c){
    Features r;const auto& m=f.s;
    auto optical=[&](V p,Surface kind){
        Hit h=ray.hit(c.eye,pt(f.base(),p));
        if(kind==Lamp&&h.ok()&&kindOf(ray.geo.first(h))!=Lamp)r.blocker=colorOf(ray.geo.first(h));
        return h.ok()&&h.group==f.actor&&h.id==m.rig[int(cam)].base&&kindOf(ray.geo.first(h))==kind;
    };
    for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++){
        r.lamp+=optical(v(.015f*i,.051f,.817f+.0125f*j),Lamp);
        r.lens+=optical(v(.014f*i,.463f,.417f+.019f*j),Glass);
    }
    // Aim only at the mouths and record nearest front tooth triangles.
    Box mouth;
    for(auto& d:f.hero().list)if(d.mesh==m.rig[int(cam)].lid||d.mesh==m.rig[int(cam)].chin){
        ray.geo.each(d,[&](const Vertex& vertex,V p){
            int top;
            if(teeth(m,d.mesh,vertex,top))mouth.add(pixel(c,p));
        });
    }
    r.rowWidth=mouth.x.size();
    for(int k=1;k<=1536;k++){
        float u=mix(mouth.x.lo,mouth.x.hi,seq(k,2)),v=mix(mouth.y.lo,mouth.y.hi,seq(k,3));
        if(u<0||v<0||u>=W||v>=H)continue;
        auto h=ray.hit(c.eye,castAt(c,u,v,mouth.z.hi+.005f));
        int top;
        if(h.ok()&&h.group==f.actor&&teeth(m,h.id,ray.geo.first(h),top)){
            if(top)r.upper++;else r.lower++;
        }
    }
    return r;
}
inline void jawCheck(const Game& g,Geometry& geo,const char* label){
    View f(g,true);Sight ray(geo,f.list);auto& m=f.s;
    auto& rig=m.rig[int(cam)];int crossed=0,tests=0,steel=0;
    // Check both directions. Exclude edges ending exactly on a surface.
    for(int id:{rig.chin,rig.lid}){
        auto& from=f.hero().at(id);
        int other=id==rig.chin?rig.lid:rig.chin;
        M to=simd_inverse(f.hero().at(other).transform)*from.transform;
        auto& tree=geo.tree(other);
        auto msg=m.meshes.at(id);
        auto vertex=[&](int j)->const Vertex&{return m.vertices[m.indices[j]];};
        for(unsigned j=msg.start;j<msg.start+msg.count;j+=3){
            int up;
            if(!teeth(m,id,vertex(j),up))continue;
            for(int k=0;k<3;k++){
                V a=pt(to,point(vertex(j+k))),b=pt(to,point(vertex(j+(k+1)%3)));
                if(len2(b-a)<1.e-13f)continue;
                Hit h;h.t=.99998f;tests++;
                tree.cast(0,Ray(a,b-a),.00002f,h);
                if(h.t<.99998f){
                    int t;
                    if(teeth(m,other,vertex(h.index),t))crossed++;
                    else steel++;
                }
            }
        }
    }
    printf("JAWS %s opening%.2f J%.3f edges%d tooth hits%d other hits%d\n",label,f.opening(),g.chompAmount(),tests,crossed,steel);
    for(float phi:{180.f,135.f,-135.f}){
        Camera c=inspect(g,phi,11.f);
        auto q=faceCheck(g,f,ray,c);
        printf("  front %+.0f lamp %d/81 lens %d/81 teeth U%d L%d in %.1fpx blocker #%06x\n",phi,q.lamp,q.lens,q.upper,q.lower,q.rowWidth,q.blocker);
    }
    printf("  ANGLE %s rear yaw, incidence, clear portrait and wide out of %d, portrait width/height",label,N);
    for(float phi:{0.f,35.f,45.f,60.f,65.f,70.f,75.f,80.f,85.f,-45.f,-65.f}){
        Camera c=inspect(g,phi,17.f);
        auto p=measure(f,ray,c),wide=measure(f,ray,c,.18f,.112f);
        printf(" | %+.0f %.1f %d %d %.0f/%.0f",phi,p.normal,p.ok,wide.ok,p.width,p.height);
    }
    puts("");
}
inline int shaftHoles(const View& f,const Sight& ray,const Camera& c){
    int miss=0;
    M base=f.lower()*scale(v(dim.y/dim.x,1.f,1.f/.69f));
    float at=std::min(dim.x*.437f/dim.y,.494f);
    for(float s:{-1.f,1.f})for(int j=0;j<=48;j++){
        V p=pt(base,v(mix(.301f,at,j/48.f)*s,-.287f,.103f));
        if(!ray.hit(c.eye,p,1.0001f,0.f,f.actor).ok())++miss;
    }
    return miss;
}
inline void seam(const Game& g,Geometry& geo,const char* label,int row=-1){
    View f(g,true);Sight ray(geo,f.list);auto& m=f.s;
    auto& r=m.rig[int(cam)];
    M head=f.base();
    auto c=g.camera;V o=c.eye;
    int total=0,miss=0,suspect=0,matte=0,plate=0,ink=0,glow=0,coplanar=0,ties=0,parallelTies=0;
    Span depth,ys;std::map<unsigned,int> seen;
    // On the same 1152 x 648 basis as Room.mm. Target the junction of
    // the upper carriage's rolled lip and lower edge of the camera back.
    for(int x=-48;x<=48;x++)for(int z=-3;z<=3;z++){
        V p=pt(head,v(.005f*x,-.42f,.12f));
        V px=pixel(c,p);float y=(row>=0?row:px.y)+z+.193f;
        ys.add(y);
        V end=castAt(c,px.x,y,px.z+.276f);
        Hit h=ray.hit(o,end);
        ++total;
        if(!h.ok()){++miss;continue;}
        auto& first=geo.first(h);int kind=kindOf(first);seen[colorOf(first)]++;
        if(kind==Enamel)++matte;
        if(h.id==r.chin)++plate;
        if(h.id==r.base)++ink;
        if(kind==Lamp||kind==Glow)++glow;
        float lenRay=len(end-o);
        // Shared triangles at the same depth count only if the receiving
        // mesh or material differs. Also try the first surface just behind.
        Hit next=ray.hit(o,end,1.01f,h.t+1e-6f/lenRay);
        if(next.ok()&&(next.id!=h.id||colorOf(geo.first(next))!=colorOf(first))){
            float span=1000*(next.t-h.t)*lenRay;
            depth.add(span);
            auto norm=[&](Hit b){
                M matrix=f.hero().list[b.draw].transform;
                auto loc=[&](unsigned k){return pt(matrix,point(m.vertices[m.indices[b.index+k]]));};
                return unit(crossp(loc(1)-loc(0),loc(2)-loc(0)));
            };
            auto clipZ=[&](Hit b){auto q=c.view()*w4(mix(o,end,b.t),1);return q.z/q.w;};
            if(span<.05f){
                ++suspect;
                bool same=std::abs(dotp(norm(h),norm(next)))>.999f;
                bool tie=clipZ(h)==clipZ(next);
                coplanar+=same;ties+=tie;parallelTies+=same&&tie;
            }
        }
    }
    printf("SEAM %s y%.1f..%.1f gaps%d/%d casing%d upper%d base%d glow%d closePairs<.05mm %d min %.4fmm parallel%d depthTies%d parallelTies%d shaftmiss%d/98",
          label,ys.lo,ys.hi,miss,total,matte,plate,ink,glow,suspect,depth.lo,coplanar,ties,parallelTies,shaftHoles(f,ray,c));
    for(auto [id,n]:seen)if(n>3)printf(" #%06x=%d",id,n);
    puts("");
}
}
