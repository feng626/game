using namespace yardtest;
namespace hedge {
constexpr Body form=Body::TeaRow;
constexpr V pin={0,-.381f,.388f},bud={0,-.359f,.819f},bloom={0,-.169f,.127f};
bool tooth(const Rig& r,const Draw& d,const Vertex& a){
    if(d.mesh!=r.lid&&d.mesh!=r.chin)return false;
    return colorOf(a)==0xffebc6||(colorOf(a)==0xfff0c7&&a.p.z<.47f);
}
bool flower(const Vertex& v){return colorOf(v)==0xffedc7||colorOf(v)==0xf49b19;}
float gap(Geometry& geo,const Draws& q){
    auto& r=geo.scene.rig[int(form)];Span top,low;
    for(auto& d:q)geo.each(d,[&](auto& a,V p){
        if(tooth(r,d,a))(d.mesh==r.lid?top:low).add(p.z);
    });
    assert(top.lo<.95f&&low.hi>.12f);
    return top.lo-low.hi;
}
struct Reads{
    int n=0,extra=0,petals=0,pollen=0,wood=0,up=0,low=0,eye=0,tongue=0,back=0;
    int moving=0,track=0;
    Span x,y;
    int lobes[5]{};
    int visiblePetals()const{
        int count=0;
        for(int samples:lobes)count+=samples>0;
        return count;
    }
    float share(int count)const{return n?100.f*count/n:0;}
};
// First hits only. Track a material point through its rigid transform and
// cast to it again in the open pose to discard hidden motion.
Reads sight(Geometry& geo,const Draws& q,const Camera& c,const Draws* open=nullptr){
    const auto& r=geo.scene.rig[int(form)]; Reads view;
    Sight next(geo,{{'p',open?*open:q}});
    std::vector<M> step;
    if(open)for(auto& d:q)step.push_back(link(*open,d.mesh).transform*simd_inverse(d.transform));
    Bounds rect=extent(geo,q,&c);
    auto& ornament=geo.scene.meshes[r.extra];
    unsigned first=ornament.start;
    while(first<ornament.start+ornament.count&&ink(geo.scene,first)!=0xffedc7)first+=3;
    firstHits(geo,q,c,[&](const Hit& h,const Vertex& k,float x,float y){
        auto& d=q[h.draw];
        view.n++;
        if(d.mesh==r.extra){
            view.extra++;
            if(flower(k)){
                if(colorOf(k)==0xffedc7){
                    int petal=(h.index-first)/(8*4*6);
                    assert(petal>=0&&petal<5);
                    view.lobes[petal]++;
                    ++view.petals;
                }else ++view.pollen;
                view.x.add(x);view.y.add(y);
            }
        }
        if(d.mesh==r.base)view.back++;
        if(kindOf(k)==Timber)view.wood++;
        if(tooth(r,d,k))(d.mesh==r.lid?view.up:view.low)++;
        if(colorOf(k)==0x302728)view.eye++;
        if(colorOf(k)==0xd45243)view.tongue++;
        if(!open)return;
        V hit=mix(c.eye,castAt(c,x,y,rect.h.z+.01f),h.t);
        V p=pt(step[h.draw],hit);
        if(len(xy(pixel(c,p))-v(x,y))>=6.f){
            view.moving++;
            if(!next.hit(c.eye,p,.9999f).ok())view.track++;
        }
    });
    assert(view.n>100);
    return view;
}
template<class A>void views(const A& a,bool changed,Geometry& geo){
    std::ifstream in("eyes.txt");Follow shot;int rows=0;
    auto& r=a.rig[int(form)];
    while(shot.read(in)){
        // For a standstill turn we only know the camera. Include the
        // previous forward direction as well as both shoulder brackets.
        rows++;float az=shot.name=="grove-leave"?39.f:0.f;
        M root=shot.root(az);
        Camera c=shot.camera(form,az);
        auto closed=poseOf(a,form,0,0,shot.time,true,root);
        auto full=poseOf(a,form,1,0,shot.time,true,root);
        auto v=sight(geo,closed,c,&full);
        auto w=sight(geo,full,c);
        auto center=[&](auto& q){return pixel(c,pt(link(q,r.extra).transform,bloom));};
        printf("CHASE %s az%+.0f n%d static%.1f%% extra%.2f%% wood%.1f%% bud%.1f%% %.0fx%.0fpx open%.1f%% track6 %.1f%%/%.1f%% delta%+.1fpx\n",
               shot.name.c_str(),az,v.n,v.share(v.back),v.share(v.extra),v.share(v.wood),v.share(v.petals+v.pollen),
               v.petals?v.x.size():0.f,v.petals?v.y.size():0.f,w.share(w.petals+w.pollen),
               v.share(v.track),v.share(v.moving),changed?center(full).y-center(closed).y:0.f);
        if(changed)assert(v.visiblePetals()==5&&w.visiblePetals()==5&&v.wood&&w.wood&&v.share(v.track)>50.f);
    }
    assert(rows==5);
    for(float b:{0.f,.5f,1.f}){
        auto q=poseOf(a,form,b,0,1.13f);
        printf("JAW %.1f vertical gap%+.2fmm",b,gap(geo,q)*1000);
        for(float angle:{180.f,145.85f,-135.f,90.f}){
            auto v=sight(geo,q,inspectHero(form,angle,11.f,3.25f,.49f));
            if(changed){assert(v.up&&v.low&&v.eye);if(b>=.5f)assert(v.tongue);}
            printf(" | %+.1f upper%d lower%d eyes%d tongue%d",angle,v.up,v.low,v.eye,v.tongue);
        }
        puts("");
    }
}
// Only the rod and two pairs of leaves may grow into the upper shell.
// Check the five petals and the pollen button against all lid triangles.
bool crossing(Geometry& geo,const Draws& q){
    auto& r=geo.scene.rig[int(form)];
    M rel=simd_inverse(link(q,r.lid).transform)*link(q,r.extra).transform;
    const auto& m=geo.scene.meshes[r.extra];auto& tree=geo.tree(r.lid);
    for(unsigned j=m.start;j<m.start+m.count;j+=3){
        if(!flower(vert(geo.scene,j)))continue;
        for(int i=0;i<3;i++){
            V p=loc(geo.scene,j+i),u=loc(geo.scene,j+(i+1)%3);
            if(len2(p-u)<1e-12f)continue;
            Hit h;h.t=.99999f;
            tree.cast(0,Ray(pt(rel,p),vec(rel,u-p)),.00001f,h);
            if(h.t<.99999f)return true;
        }
    }
    return false;
}
template<class A>void stress(const A& a,bool changed,Geometry& geo){
    auto& r=a.rig[int(form)];
    Span z,h,x,y,g,swivel,mount;int caught=0,n=0;
    for(int k=0;k<=8;k++)for(float sign:{-1.f,0.f,1.f})for(float s:{-1.f,0.f,1.f})for(float wind:{-1.f,1.f}){
        auto q=poseOf(a,form,k/8.f,s*pi*.5f/.143f,wind*pi*.5f/3.71f,true,matrix_identity_float4x4,.49f*sign);
        auto b=extent(geo,q);
        z.add(b.l.z);h.add(b.h.z);x.add(b.size().x);y.add(b.l.y);y.add(b.h.y);g.add(gap(geo,q)*1000);
        n++;
        if(!changed)continue;
        auto head=link(q,r.lid).transform,branch=link(q,r.extra).transform;
        swivel.add(len(pt(head,pin)-pt(link(q,r.chin).transform,pin)));
        mount.add(len(pt(head,bud)-pt(branch)));
        caught+=crossing(geo,q);
    }
    printf("CAGE samples%d bottom%.4f..%.4f top%.3f..%.3f width%.3f..%.3f y%.3f..%.3f tooth%.2f..%.2fmm\n",
           n,z.lo,z.hi,h.lo,h.hi,x.lo,x.hi,y.lo,y.hi,g.lo,g.hi);
    if(!changed)return;
    float phase=1000*tau;
    M prev=link(poseOf(a,form,.7f,phase,36),r.extra).transform;
    M post=link(poseOf(a,form,.7f,0,36),r.extra).transform;
    float drift=len(pt(prev,bloom+X*.43f)-pt(post,bloom+X*.43f));
    printf("JOINT pivot %.6fmm branch %.6fmm flower skin cuts %d/%d rollover %.5fmm\n",swivel.hi*1000,mount.hi*1000,caught,n,drift*1000);
    assert(!caught);
    assert(z.lo>=0&&z.hi<=.013f&&g.lo>0&&swivel.hi<1e-5f&&mount.hi<1e-5f&&drift<.0001f);
    for(int i=0;i<4;i++){
        Span span;
        for(int k=0;k<=36;k++){
            float t=i*.3f+k/120.f;
            auto q=poseOf(a,form,biteAt(k/120.f,i==3),t*20.f,t);
            span.add(gap(geo,q)*1000);
        }
        printf("CYCLE %d %s gap %.2f..%.2fmm\n",i+1,i==3?"air":"loaded",span.lo,span.hi);
        assert(span.lo>0&&span.hi>150);
    }
}

// Sum the projected triangle areas before depth testing. The projected
// surface is an upper bound on coverage. It is not a Metal timing.
double coverage(Geometry& geo,const Draws& list,const Camera& c){
    double area=0;
    for(auto& d:list){
        const auto& mesh=geo.scene.meshes[d.mesh];
        auto corner=[&](unsigned j){return xy(pixel(c,pt(d.transform,loc(geo.scene,j))));};
        for(unsigned i=mesh.start;i<mesh.start+mesh.count;i+=3){
            V p=corner(i);
            area+=.5*std::abs(crossp(corner(i+1)-p,corner(i+2)-p).z);
        }
    }
    return area;
}
// Measure the old and new closed and open bodies under the same lens,
// including deliberately exaggerated rear steering and roll.
void sweep(const original::Actor& a,const test::Actor& b){
    Geometry before(a),after(b);
    std::ifstream in("eyes.txt");Follow f;
    int n=0;
    Span ratio,petals,wood,tip,low,turn,roll,far,center,lobes;
    int all=0;
    auto& r=b.rig[int(form)];
    while(f.read(in)){
        for(float az:{-45.f,0.f,45.f})for(float tangent:{.509f,.534f}){
            auto c=f.camera(form,az,tangent);
            M root=f.root(az);
            for(float angle:{-.49f,.49f}){
                float direction=angle<0?-1.f:1.f;
                float shaft=direction*pi*.5f/.143f,clock=direction*pi*.5f/3.71f;
                for(float jaw:{0.f,1.f}){
                    auto old=poseOf(a,form,jaw,shaft,clock,true,root,angle);
                    auto now=poseOf(b,form,jaw,shaft,clock,true,root,angle);
                    ratio.add(coverage(after,now,c)/coverage(before,old,c));
                    auto rect=extent(after,now,&c);
                    tip.add(rect.l.y);low.add(H-rect.h.y);far.add(rect.l.z);
                    auto v=sight(after,now,c);
                    petals.add(v.share(v.petals+v.pollen));
                    wood.add(v.share(v.wood));
                    center.add(v.pollen);lobes.add(v.visiblePetals());all+=v.visiblePetals()==5;
                    n++;
                }
            }
            auto offset=[&](float swivel,float shaft){
                auto q=poseOf(b,form,0,shaft,f.time,true,root,swivel);
                return xy(pixel(c,pt(link(q,r.extra).transform,bloom)));
            };
            turn.add(len(offset(-.49f,0)-offset(.49f,0)));
            roll.add(len(offset(0,pi*.5f/.143f)-offset(0,-pi*.5f/.143f)));
        }
    }
    printf("SHOULDER %d views y clearance top %.1fpx bottom %.1fpx nearest %.3fm sample bud %.2f..%.2f%% pollen min %.0f rays, wood %.2f..%.2f%%\n",
           n,tip.lo,low.lo,far.lo,petals.lo,petals.hi,center.lo,wood.lo,wood.hi);
    printf("BLOOM min %.0f petals seen, all five %d/%d\n",lobes.lo,all,n);
    printf("MOTION flower center steering %.1f..%.1fpx shaft %.1f..%.1fpx | projected area ratio %.3f..%.3f\n",
           turn.lo,turn.hi,roll.lo,roll.hi,ratio.lo,ratio.hi);
    assert(n==120&&tip.lo>0&&low.lo>0&&far.lo>0&&petals.lo>1.f&&wood.lo>5.f&&center.lo>0);
    assert(roll.lo>1.f&&turn.lo>1.f&&ratio.hi<1.f&&lobes.lo==5);
}
// Test that the new sugar teeth sit in the lips and that both ends of
// each woven bamboo strip actually go inside the bevelled core or a rolled rim.
void seats(const test::Actor& b){
    Geometry geo(b);
    auto& r=b.rig[int(form)];
    Span clearance,overlap;
    int roots=0;
    for(int id:{r.chin,r.lid}){
        auto& tr=geo.tree(id);
        for(int j=-2;j<=2;j++){
            V a=v(.139f*j,.6f-.008f*j*j,.397f);
            Ray line(a,id==r.lid?Z:-Z);
            Span ceramic,jaw;
            for(auto& f:tr.triangles){
                float distance=f.cast(line,.17f,-.001f);
                if(distance>=.17f)continue;
                unsigned col=ink(b,f.j);
                if(col==0xffebc6)ceramic.add(distance);
                if(col==0x407b39||col==0xb33f25)jaw.add(distance);
            }
            overlap.add(std::min(ceramic.hi,jaw.hi)-std::max(ceramic.lo,jaw.lo));roots++;
        }
    }
    int ends=0;
    auto& strip=b.meshes[r.chin];
    std::set<unsigned> ids;
    for(unsigned j=strip.start;j<strip.start+strip.count;j++){
        auto ix=b.indices[j];
        if(!ids.insert(ix).second||kind(b,j)!=Timber)continue;
        V p=simd_abs(loc(b,j));
        if(fabsf(p.z-.073f)>1e-5f&&fabsf(p.z-.265f)>1e-5f)continue;
        // Test the actual horizontal profile of the two rolled rims.
        float x=p.z<.15f?.654f:.695f,y=p.z<.15f?.462f:.498f;
        clearance.add(std::min({x-p.x,y-p.y,x+y-.062f-p.x-p.y}));ends++;
    }
    printf("SEAT %d lip/tooth pairs min overlap %.2fmm, %d strip endpoints, min horizontal rim margin %.2fmm\n",roots,overlap.lo*1000,ends,clearance.lo*1000);
    assert(roots==10&&ends==96&&clearance.lo>0&&overlap.lo>.01f);
}

template<class A>void run(const A& a,bool changed){
    Geometry geo(a);views(a,changed,geo);stress(a,changed,geo);
}
}
int main(){
    setbuf(stdout,nullptr);
    original::Actor a{};test::Actor b{};
    isolate(a,b,hedge::form);
    puts("original");hedge::run(a,false);
    puts("candidate");hedge::run(b,true);
    hedge::seats(b);hedge::sweep(a,b);
}
