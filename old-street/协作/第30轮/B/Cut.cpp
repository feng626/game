// CPU geometry and input checks. No rendering or saved file IO.
#include "RiverTrip.hpp"
#include "Snapshot.hpp"
#include "Grove.hpp"
#include <cstdio>
#include <cassert>
#include <cstring>
#include <string_view>
using namespace alley;
static constexpr int tree=2884;
static bool baseline=false,reviewed=false;
static void tick(Game& g,Input in){g.step(in);g.cues.clear();}
struct Stamp {
    uint64_t key=14695981039346656037ull;
    void raw(const void* p,size_t n){
        auto a=static_cast<const uint8_t*>(p);
        for(size_t i=0;i<n;i++)key=(key^a[i])*1099511628211ull;
    }
    template<class T>void number(T x){raw(&x,sizeof x);}
    void xyz(V p){number(p.x);number(p.y);number(p.z);}
    void draw(const Draw& d){number(d.mesh);number(d.transform);number(d.tint);number(d.mark);}
};
static void inspect(const Scene& s){
    const auto& parts=s.pieces[s.rig[int(Body::OrangeTree)].base];
    assert(parts.size()==16);
    const int order[]={10,9,6,2,14,13,1,3,5,11,7,15,8,0,12,4};
    int total=0;
    Stamp state;
    for(int j=0;j<int(s.sites.size());j++)if(s.sites[j].kind==K::OrangeTree){
        auto& cut=s.patterns[j];
        assert(cut.groups==16&&cut.fragments.size()==16&&cut.full==65535);
        for(int k=0;k<16;k++){
            auto& q=cut.fragments[k];
            assert(q.draw.mesh==parts[order[k]]&&q.bit==(1u<<k)&&q.next==-1);
            state.draw(q.draw);state.xyz(q.bounds.l);state.xyz(q.bounds.h);state.xyz(q.pivot);
            state.number(q.radius);state.number(q.bit);state.number(q.next);
        }
        total++;
    }
    assert(total==26);
    for(auto& m:s.meshes){
        state.number(m.start);state.number(m.count);state.xyz(m.bounds.l);state.xyz(m.bounds.h);
        state.number(m.cutout);state.number(m.film);
    }
    state.raw(s.vertices.data(),s.vertices.size()*sizeof(Vertex));
    state.raw(s.indices.data(),s.indices.size()*sizeof(uint32_t));
    printf("proof scene=%zu/%zu/%zu grids=%d digest=%016llx\n",s.meshes.size(),s.vertices.size(),s.indices.size(),total,(unsigned long long)state.key);
}
static V point(const Vertex& v){return alley::v(v.p.x,v.p.y,v.p.z);}
static V shadeNormal(const Vertex& v){return alley::v(v.n.x,v.n.y,v.n.z);}
static int match(const Scene& s,const Carving& shape){
    const auto& pieces=s.pieces[s.rig[int(Body::OrangeTree)].base];
    for(int k:{2,3,6,7,10,11,14,15}){
        const auto& m=s.meshes[pieces[k]];
        if(simd_any(m.bounds.l<shape.bounds.l)||simd_any(m.bounds.h>shape.bounds.h)||m.count>shape.triangles.size())continue;
        size_t n=shape.triangles.size()-m.count;
        for(unsigned i=0;i<m.count;i++){
            const auto& p=shape.points.at(shape.triangles.at(n+i));
            const auto& q=s.vertices.at(s.indices.at(m.start+i));
            assert(memcmp(&p,&q,sizeof(p))==0);
        }
        return k;
    }
    assert(false);return -1;
}
// Recover the same oriented cell in local model space. Reconstruct only
// in this test. Production always uses the original live partition.
struct Grid {
    V n[3];float level[3][3]={};
    explicit Grid(const Scene& s){
        int id=s.rig[int(Body::OrangeTree)].base;
        Bounds b=s.meshes[id].bounds;
        if(reviewed){b.l=v(-.459640f,-.499128f,-.011102f);b.h=v(.520445f,.521000f,1.002000f);}
        Random r{uint32_t(92038+id*197)};
        for(int a=0;a<3;a++){
            n[a]=r.box(.178,.178,.178);n[a][a]=1;
            int count=a==2?4:2;
            for(int i=0;i<count-1;i++)
                level[a][i]=dotp(b.center(),n[a])+b.size()[a]*((i+1+r.rnd(-.132,.132))/count-.5f);
        }
    }
    float clearance(int id,V p)const{
        float x=dotp(n[0],p)-level[0][0],y=dotp(n[1],p)-level[1][0],z=dotp(n[2],p);
        return std::min({id&8?x:-x,id&4?y:-y,id&1?z-level[2][2]:level[2][2]-z,z-level[2][1]});
    }
};
static void budget(const Scene& s,const Shot& sh){
    size_t added=0,bytes=0;Grid grid(s);float margin=1;
    for(auto& part:sh.carvings){
        auto& shape=*part.object;
        int id=match(s,shape);
        auto& m=s.meshes[s.pieces[s.rig[int(Body::OrangeTree)].base][id]];
        int n=(shape.triangles.size()-m.count)/3;
        size_t b=shape.triangles.size()*sizeof(uint32_t)+shape.points.size()*sizeof(Vertex);
        added+=n;bytes+=b;
        float outside=-1,area=0,worst=1e6;
        int reversed=0;
        for(int i=0;i<3*n;i+=3){
            auto a=point(shape.points[shape.triangles[i]]),n=shadeNormal(shape.points[shape.triangles[i]]);
            auto b=point(shape.points[shape.triangles[i+1]]),c=point(shape.points[shape.triangles[i+2]]);
            for(auto p:{a,b,c})outside=std::max(outside,simd_reduce_max(simd_max(p-shape.bounds.h,shape.bounds.l-p)));
            for(auto p:{a,b,c})margin=std::min(margin,grid.clearance(id,p));
            V f=crossp(b-a,c-a);
            area+=.5f*len(f);
            worst=std::min(worst,len(f)*.5f);
            if(dotp(f,n)<=0)reversed++;
        }
        assert(n==108&&reversed==0&&outside<=.000001f&&worst>1.e-6f);
        printf("cell %2d new=%d areas %.3f %.2g bounds delta %.7f badOrientation %d bytes=%zu\n",id,n,area,worst,outside,reversed,b);
    }
    assert(sh.carvings.size()==8&&added<=864&&bytes<640000);
    printf("min plane clearance %.7f\n",margin);assert(margin>0);
    printf("caps=%zu tri=%zu transfer=%zu\n",sh.carvings.size(),added,bytes);
}
struct RayTri {V a,b,c,n;int cell;bool lid;int material=0;};
static float intersection(const RayTri& tr,V origin,V dir){
    V u=tr.b-tr.a,w=tr.c-tr.a;V h=crossp(dir,w);float d=dotp(u,h);
    if(fabsf(d)<1.e-10f)return 1.e8f;
    V off=origin-tr.a,q=crossp(off,u);
    float r=dotp(off,h)/d,l=dotp(dir,q)/d,t=dotp(w,q)/d;
    return r>=0&&l>=0&&r+l<=1&&t>.0000001f?t:1.e8f;
}
struct RayBlock {Bounds b;const Draw* d;};
static bool openTo(const Scene& s,const std::vector<RayBlock>& blocks,V eye,V point){
    V path=point-eye;
    for(auto& block:blocks){
        V p=(block.b.l-eye)/path,q=(block.b.h-eye)/path;
        float lo=std::max(0.f,simd_reduce_max(simd_min(p,q)));
        float hi=std::min(1.f,simd_reduce_min(simd_max(p,q)));
        if(lo>hi)continue;
        auto& draw=*block.d;
        auto& m=s.meshes[draw.mesh];
        M back=simd_inverse(draw.transform);
        V a=pt(back,eye),ray=vec(back,path);
        auto vert=[&](uint32_t i){auto& v=s.vertices[s.indices[i]].p;return alley::v(v.x,v.y,v.z);};
        for(unsigned i=m.start;i<m.start+m.count;i+=3)
            if(intersection({vert(i),vert(i+1),vert(i+2),O,0,false},a,ray)<.99999f)return false;
    }
    return true;
}
static void layerCheck(const Scene& s,const Shot& sh){
    auto& source=s.meshes[s.rig[int(Body::OrangeTree)].base];
    std::vector<RayTri> leaf;
    auto at=[&](uint32_t i)->const Vertex&{return s.vertices[s.indices[i]];};
    for(uint32_t i=source.start;i<source.start+source.count;i+=3){
        if((at(i).params&255)!=Leaf||!(at(i).params>>24))continue;
        V a=point(at(i)),b=point(at(i+1)),c=point(at(i+2));
        V n=crossp(b-a,c-a);
        if(dotp(n,shadeNormal(at(i)))<0)n=-n;
        leaf.push_back({a,b,c,n,0,false});
    }
    for(auto& part:sh.carvings){
        auto& shape=*part.object;
        int id=match(s,shape);
        auto& m=s.meshes[s.pieces[s.rig[int(Body::OrangeTree)].base][id]];
        unsigned n=shape.triangles.size()-m.count;
        int outside=0,near=0,tip=0;float bad=0,area=0;
        auto xyz=[&](unsigned i){return point(shape.points[shape.triangles[i]]);};
        auto filled=[&](V p){
            V dir=unit(v(.34231f,-.534f,.72f));int count=0;
            for(auto& t:leaf){
                float d=intersection(t,p,dir);
                if(d<1.e7f)count+=dotp(dir,t.n)>0?1:-1;
            }
            return count>0;
        };
        for(unsigned i=0;i<n;i+=3){
            V a=xyz(i),b=xyz(i+1),c=xyz(i+2),p=(a+b+c)/3;
            V normal=shadeNormal(shape.points[shape.triangles[i]]);
            float surfaceArea=len(crossp(b-a,c-a))*.5f;
            area+=surfaceArea;
            if(!filled(p)){
                outside++;bad+=surfaceArea;
                if(filled(p-normal*.006f)||filled(p+normal*.006f))near++;
            }
            for(auto v:{a,b,c})if(!filled(p*.1f+v*.9f))tip++;
        }
        assert(outside==0&&tip==0);
        printf("testLayer cell%d outside %d of %u (near%d tip%d) area %.2f%%\n",id,outside,n/3,near,tip,100.f*bad/area);
    }
}
static void trace(const Game& g,int k,const char* name){
    const Scene& s=*g.scene;
    Shot sh;g.compose(sh);
    std::vector<RayTri> tris;
    std::vector<RayBlock> objects;
    const Draws* layers[]={&s.fixed,&sh.scenery,&sh.moving};
    for(auto list:layers)for(auto& d:*list){
        Bounds b=s.meshes[d.mesh].bounds;
        V q=pt(d.transform,b.center()),h=b.size()*.5f;
        V half=simd_abs(vec(d.transform,X*h.x))+simd_abs(vec(d.transform,Y*h.y))+simd_abs(vec(d.transform,Z*h.z));
        objects.push_back({{q-half,q+half},&d});
    }
    for(auto& draw:sh.carvings){
        const auto& shape=*draw.object;
        auto id=match(s,shape);
        auto& m=s.meshes[s.pieces[s.rig[int(Body::OrangeTree)].base][id]];
        auto vertex=[&](unsigned i)->const Vertex&{return shape.points[shape.triangles[i]];};
        auto p=[&](unsigned i){return pt(draw.transform,point(vertex(i)));};
        for(size_t i=0;i<shape.triangles.size();i+=3){
            V a=p(i),b=p(i+1),c=p(i+2);
            V n=crossp(b-a,c-a);
            if(dotp(n,vec(draw.transform,shadeNormal(vertex(i))))<0)n=-n;
            tris.push_back({a,b,c,unit(n),id,i+m.count<shape.triangles.size(),int(vertex(i).params&255)});
        }
    }
    const auto& cam=g.camera;int n=0,miss=0,back=0,front=0,side=0,wood=0;
    float paper=0;
    Bounds hit;
    int seen[8]={};
    for(auto& candidate:tris){
        if(!candidate.lid)continue;
        V p=(candidate.a+candidate.b+candidate.c)/3;
        V pixel=cam.project(p)*v(1152,648,1);
        if(pixel.z<.01f||pixel.x<0||pixel.x>=1152||pixel.y<0||pixel.y>=648)continue;
        V dir=unit(p-cam.eye);float target=len(p-cam.eye);
        float old=1.e7f,lid=1.e7f;
        const RayTri* t=nullptr;
        for(auto& tr:tris){
            float d=intersection(tr,cam.eye,dir);
            if(tr.lid){lid=std::min(lid,d);continue;}
            if(d<old){old=d;t=&tr;}
        }
        if(lid<target-.0001f||old<target||!openTo(s,objects,cam.eye,p))continue;
        if(candidate.material==Timber)wood++;
        n++;hit.add(pixel);seen[(candidate.cell/4)*2+candidate.cell%2]++;
        if(dotp(dir,candidate.n)>0)side++;
        if(!t)miss++;
        else if(dotp(t->n,dir)>0)back++;
        else front++;
        auto pp=[&](V q){return xy(cam.project(q)*v(1152,648,1));};
        V a=pp(candidate.a),b=pp(candidate.b),c=pp(candidate.c);
        paper+=.5f*len(crossp(b-a,c-a));
    }
    if(k==4466&&std::string_view(name)=="picker")assert(n>=20&&back>=10);
    if(k==4483)assert(n>=30&&back>=15);
    V actor=cam.project(g.p)*v(1152,648,1);
    printf("trace %s%d %d centres after occlusion (back %d / holes %d / front %d) new-back %d wood %d, cells %d/%d/%d/%d .. %d/%d/%d/%d xy %.0f %.0f .. %.0f %.0f, area=%.0f actor %.0f %.0f\n",name,k,n,back,miss,front,side,wood,seen[1],seen[3],seen[5],seen[7],seen[0],seen[2],seen[4],seen[6],hit.l.x,hit.l.y,hit.h.x,hit.h.y,paper,actor.x,actor.y);
}
static void replay(const Scene& s){
    Game g(s);g.focus(16.f/9);
    RiverTrip trip;
    for(int k=0;k<4389;k++)tick(g,trip.input(g));
    assert(fabsf(g.p.x+20.914f)<.001f&&g.swallowed==51);
    V root=g.town[tree].pos;
    const auto& mesh=s.pieces[s.rig[int(Body::OrangeTree)].base];
    const Carving* saved[16]={};
    Tour driver;int fall=-1,maximum=0,active=0;
    Stamp pose,bytes,contacts;
    for(int k=4389;k<=4606;k++){
        auto& t=g.town[tree];
        if(t.gone()&&fall<0)fall=k;
        Shot loose;g.drawChips(loose);
        maximum=std::max(maximum,int(loose.carvings.size()));
        active+=!loose.carvings.empty();
        Draws canonical=loose.moving;
        for(auto& d:loose.carvings){
            int cell=match(s,*d.object);
            if(saved[cell])assert(saved[cell]==d.object.get());
            saved[cell]=d.object.get();
            canonical.add(mesh[cell],d.transform,d.tint);
        }
        std::sort(canonical.begin(),canonical.end(),[](auto& a,auto& b){
            if(a.mesh!=b.mesh)return a.mesh<b.mesh;
            return memcmp(&a.transform,&b.transform,sizeof(M))<0;
        });
        pose.number(canonical.size());
        for(auto& d:canonical)pose.draw(d);
        for(auto& q:loose.shadows)pose.number(q);
        if(k==4389||k==4429||k==4452||k==4466||k==4483||k==4518||k==4606){
            if(!baseline&&k==4452){budget(s,loose);layerCheck(s,loose);}
            if(k==4389||k==4606)assert(loose.carvings.empty());
            auto data=snapshot(g);
            bytes.raw(data.data(),data.size());
            Game loaded(s);
            assert(resume(loaded,data)&&loaded.town[tree].removed==t.removed&&loaded.town[tree].hp==t.hp);
            assert(loaded.swallowed==g.swallowed&&loaded.size==g.size&&simd_equal(loaded.p,g.p));
            for(int h=0;h<8;h++){
                V contact=root+heading(h*tau/8)*1.2f+Z*(.43f+h*.245f);
                contacts.xyz(g.skinContact(tree,contact));
                contacts.xyz(loaded.skinContact(tree,contact));
            }
            printf("k%d hp=%d collected=%d mask=%04x draws=%zu replacement=%zu\n",k,t.hp,g.swallowed,t.removed,canonical.size(),loose.carvings.size());
            if(k==4452&&!baseline){
                // Stress simultaneous breaks, using a second real tree with
                // the same model. No additional step or gameplay changes.
                Game both=g;
                for(auto c:g.chips)if(c.site==tree){
                    c.site=0;
                    while(s.sites[c.site].kind!=K::OrangeTree||c.site==tree)c.site++;
                    both.chips.push_back(c);
                }
                Shot stress;both.drawChips(stress);
                assert(stress.carvings.size()==8&&stress.moving.size()>loose.moving.size());
            }
        }
        if(!baseline&&(k==4466||k==4476||k==4483||k==4491)){
            trace(g,k,"picker");auto savedCamera=g.camera;
            g.camera.eye=root+v(-.43f,3.97f,2.77f);
            V d=root+Z*(k-fall>=20?.78f:1.43f)-g.camera.eye;
            g.camera.tangent=.56f;g.camera.angle(atan2f(d.x,d.y),atan2f(d.z,len(xy(d))));
            trace(g,k,"branch");g.camera=savedCamera;
        }
        Input pad=driver.drive(g,root,.8f,1,true);
        if(fall>=0)pad=k-fall<=80?Input{}:Input{.y=.35f,.bite=true};
        tick(g,pad);
    }
    assert(fall==4452&&maximum==(baseline?0:8));
    printf("active=%d peak=%d\n",active,maximum);
    printf("proof inputs 4389..4606 fall=%d poses=%016llx snapshots=%016llx contacts=%016llx\n",fall,(unsigned long long)pose.key,(unsigned long long)bytes.key,(unsigned long long)contacts.key);
}
int main(int argc,char** argv){
    for(int i=1;i<argc;i++){
        baseline|=std::string_view(argv[i])=="--before";
        reviewed|=std::string_view(argv[i])=="--reviewed";
    }
    setbuf(stdout,nullptr);Scene s{};s.build();inspect(s);replay(s);
}
