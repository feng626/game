using namespace yardtest;
namespace gate {
constexpr Body form=Body::Pinwheel;
bool tooth(const Rig& r,const Draw& d,const Vertex& a){
    if(d.mesh!=r.lid&&d.mesh!=r.chin)return false;
    if(colorOf(a)==0xffedca)return a.p.z<.328f;
    return colorOf(a)==0xfff0c7&&a.p.z<.3f;
}
float gap(Geometry& geo,const Draws& q){
    auto& r=geo.scene.rig[int(form)];Span top,low;
    for(auto& d:q)geo.each(d,[&](auto& a,V p){
        if(tooth(r,d,a))(d.mesh==r.lid?top:low).add(p.z);
    });
    assert(top.lo<.8f&&low.hi>.1f);
    return (top.lo-low.hi)*1000;
}
// Sweep all three edges of each blade against the jaw carrying the eyes.
// Exclude the intended bearing at the centre by limiting to the outer 77%.
int catches(Geometry& geo,const Draws& list){
    auto& r=geo.scene.rig[int(form)];
    auto& head=link(list,r.lid);auto& fan=link(list,r.extra);
    const auto& mesh=geo.scene.meshes[r.extra];
    M rel=simd_inverse(head.transform)*fan.transform;
    auto& tree=geo.tree(r.lid);
    int n=0;
    for(unsigned i=mesh.start;i<mesh.start+mesh.count;i+=3){
        if(kind(geo.scene,i)==Glow)continue;
        for(int k=0;k<3;k++){
            V a=loc(geo.scene,i+k),b=loc(geo.scene,i+(k+1)%3);
            if(len2(b-a)<1e-12f)continue;
            if(len(xy(a))<.111f)a=mix(a,b,.39f);
            if(len(xy(b))<.111f)b=mix(b,a,.39f);
            Hit h;h.t=.9999f;
            tree.cast(0,Ray(pt(rel,a),vec(rel,b-a)),.0001f,h);
            n+=h.t<.9999f;
        }
    }
    return n;
}
struct Sample{
    int rotor=0,blade=0,back=0,up=0,low=0,crest=0,iris=0;
    float cosView=0;
};
Sample sight(Geometry& geo,const Draws& q,const Camera& c){
    Sample s;auto& r=geo.scene.rig[int(form)];
    M rot=link(q,r.extra).transform;
    V n=unit(vec(simd_transpose(simd_inverse(rot)),Z));
    s.cosView=dotp(n,unit(c.eye-pt(rot)));
    firstHits(geo,q,c,[&](const Hit& h,const Vertex& k,float x,float y){
        auto& d=q[h.draw];
        if(d.mesh==r.extra){
            s.rotor++;
            if(kindOf(k)!=Glow&&kindOf(k)!=BrightMetal){
                ++s.blade;
                if(s.cosView<0)++s.back;
            }
        }
        if(colorOf(k)==0x83c6b4)s.crest++;
        if(tooth(r,d,k))(d.mesh==r.chin?s.low:s.up)++;
        if(kindOf(k)==Rubber&&(colorOf(k)==0x282323||colorOf(k)==0x302728))s.iris++;
    });
    return s;
}
template<class A> void angles(const A& a,bool changed){
    Geometry geo(a);auto& r=a.rig[int(form)];
    Span gear,level,horizontal,vertical,depth,mount;
    std::ifstream in("eyes.txt");Follow shot;
    while(shot.read(in)){
        float az=shot.name=="wheel100"?-48:shot.name=="orchard4620"?-25:0;
        M root=shot.root(az);Span upper;int cut=0,total=0;
        for(float tangent:{.509f,.534f})for(int j=0;j<17;j++)for(int k=0;k<=8;k++){
            auto c=shot.camera(form,az,tangent);
            auto p=poseOf(a,form,k/8.f,0.f,shot.time,true,root);
            // Geometry of all eight sails repeats after 45 degrees.
            for(auto& d:p)if(d.mesh==r.extra)d.transform=d.transform*rz((tau/8)*j/17);
            Bounds bounds=extent(geo,p,&c);
            upper.add(bounds.l.y);cut+=bounds.l.y<0;total++;
        }
        printf("FRAME %s az%+.0f top %.1f..%.1fpx clipped%d/%d",shot.name.c_str(),az,upper.lo,upper.hi,cut,total);
        if(changed)assert(cut==0);
        auto c=shot.camera(form,az);
        Span hub,crest;
        for(float jaw:{0.f,1.f}){
            auto p=poseOf(a,form,jaw,0,shot.time,true,root);
            auto q=sight(geo,p,c);
            if(changed)assert(q.blade>0&&q.back==0&&q.crest>0);
            hub.add(pixel(c,pt(link(p,r.extra).transform)).y);
            if(changed)crest.add(pixel(c,pt(link(p,r.lid).transform,v(0,-.306f,.406f))).y);
            printf(" | %.0f cos%+.2f blades%d back%d stripe%d",jaw,q.cosView,q.blade,q.back,q.crest);
        }
        printf(" hubΔ%.1fpx stripeΔ%.1fpx\n",hub.size(),changed?crest.size():0.f);
    }
    for(float jaw:{0.f,.5f,1.f}){
        int caught=0;
        for(int j=0;j<32;j++){
            auto p=poseOf(a,form,jaw,0.f,1.2f);
            for(auto& d:p)if(d.mesh==r.extra)d.transform=d.transform*rz(j*tau/(32*8));
            caught+=catches(geo,p)>0;
            auto b=extent(geo,p);
            level.add(b.l.z);depth.add(b.l.y);depth.add(b.h.y);
            horizontal.add(b.size().x);vertical.add(b.h.z);
            if(changed){
                auto& lid=link(p,r.lid);
                auto& fan=link(p,r.extra);
                mount.add(len(pt(lid.transform,test::millAxle)-pt(fan.transform)));
                assert(len(pt(lid.transform,test::gatePin)-test::gatePin)<1e-5f);
            }
        }
        if(changed)assert(!caught);
        auto q=poseOf(a,form,jaw,0.f,1.2f);
        float open=gap(geo,q);
        printf("GAPE %.1f tooth vertical gap %.2fmm, vane vs upper %d/32",jaw,open,caught);
        for(float az:{180.f,135.f,-135.f}){
            auto v=sight(geo,q,inspectHero(form,az,11.f,3.25f,.57f));
            if(changed)assert(v.up&&v.low&&v.iris);
            printf(" | %+.0f top%d low%d pupils%d",az,v.up,v.low,v.iris);
        }
        puts("");
    }
    for(int cycle=0;cycle<4;cycle++){
        float last=0,minGap=1.f,maxGap=-1.f;
        for(int k=0;k<=36;k++){
            float t=cycle*.3f+k/120.f;
            float b=biteAt(k/120.f,cycle==3);
            auto q=poseOf(a,form,b,t*20.f,t);
            float delta=gap(geo,q);
            minGap=std::min(minGap,delta*.001f);maxGap=std::max(maxGap,delta*.001f);
            V u=vec(link(q,r.extra).transform,X);
            float angle=atan2f(-u.z,u.x);
            if(k)gear.add(wrap(angle-last)/deg);
            last=angle;
        }
        printf("BITE %s %d gap %.2f..%.2fmm\n",cycle==3?"air":"loaded",cycle+1,minGap*1000,maxGap*1000);
        if(changed)assert(minGap>0.f&&maxGap>.1f);
    }
    printf("CAGE bottom %.4f..%.4fm, width %.3f..%.3fm, top %.3f..%.3fm, y %.3f..%.3f; hub error %.5fmm\n",
        level.lo,level.hi,horizontal.lo,horizontal.hi,vertical.lo,vertical.hi,depth.lo,depth.hi,changed?1000*mount.hi:0.f);
    if(changed){
        assert(level.lo>=0&&level.hi<=.005f&&mount.hi<1e-5f);
        M a1=link(poseOf(a,form,1,1000*tau,36),r.extra).transform;
        M a2=link(poseOf(a,form,1,0,36),r.extra).transform;
        float err=len(pt(a1,Y*.482f)-pt(a2,Y*.482f));
        printf("ROTATION step %.3f..%.3fdeg, 1000-turn wrap tip offset %.4fmm\n",gear.lo,gear.hi,err*1000);
        assert(err<.00025f);
    }
}
}
int main(){
    setbuf(stdout,nullptr);
    original::Actor a{};test::Actor b{};
    isolate(a,b,gate::form);
    puts("original");gate::angles(a,false);
    puts("candidate");gate::angles(b,true);
}
