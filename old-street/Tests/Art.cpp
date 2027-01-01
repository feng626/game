// CPU-only regression checks for the adaptive presets, cloud shells,
// and per-assembly ambient visibility. No user preferences or save files.
#include "../MacPlayer/AdaptiveDetail.hpp"
#include "../MacPlayer/SystemLoad.hpp"
#include "../MacPlayer/Crevices.hpp"
#include "../MacPlayer/Occlusion.hpp"
#include "../Game/World.hpp"
#include <cassert>
#include <fstream>
#include <unordered_map>
using namespace alley;
namespace {
void scales(){
    SystemLoad sys;
    sys.observe(0,false,0);
    assert(sys.nominal&&sys.limit(5000,1)==2048&&sys.frames(1)==60);
    AdaptiveDetail budget;
    uint32_t counter=UINT32_MAX-56;
    double t=0;
    auto run=[&](int count,float ms){
        for(int i=0;i<count;i++){
            t+=std::max(1./60,ms*.001);
            budget.follow(++counter,ms,t,sys.nominal);
            auto width=budget.ceiling();
            assert(width==1600||width==1808||width==2048);
            assert(budget.level==0||budget.surplus==0);
            assert(budget.surplus==0||sys.nominal);
            budget.follow(counter,44.f,t+.0001,sys.nominal);
            assert(width==budget.ceiling());
        }
    };
    run(149,8);assert(!budget.surplus);
    run(45,8);assert(budget.ceiling()==1808);
    run(273,9);assert(budget.ceiling()==2048);
    run(1,46);run(10,14);assert(budget.ceiling()==2048);
    run(22,26);assert(budget.ceiling()==1600);
    run(240,8);assert(!budget.surplus); // cooldown
    run(270,8);assert(budget.surplus==1);
    t+=2.;run(1,7);assert(budget.ceiling()==1600);
    run(470,9);assert(budget.ceiling()==2048);
    sys.observe(1,false,t);run(1,7);assert(budget.ceiling()==1600);
    sys.observe(1,true,t);run(550,7);assert(sys.limit(budget.ceiling(),1)==1366);
    sys.observe(2,false,t);run(30,14);assert(sys.limit(1600,1)==1284);
    sys.observe(3,false,t);run(5,15);assert(sys.samples(1)==1&&sys.limit(1600,1)==1152);
    sys.observe(0,false,t+2.);assert(!sys.nominal);
    sys.observe(0,false,t+20.);assert(sys.nominal);
    assert(sys.limit(2056,2)==2056&&sys.samples(2)==4&&sys.samples(0)==1);
    printf("Adaptive 1600/1808/2048, sample rollover, pause, spike, sustained pressure, cooldown, thermal caps OK\n");
    // M2 lowers its clocks when waiting for display refresh. Timely
    // frames between 14 and 15 ms must still recover from heavy scenes.
    sys.observe(0,false,t+30.);
    budget={};run(222,14.55f);assert(budget.ceiling()==1808);
    run(297,15.06f);assert(budget.ceiling()==2048);
    run(240,15.36f);assert(budget.ceiling()==2048);
    run(14,27);assert(budget.ceiling()==1600);
    run(430,14.4f);assert(budget.ceiling()==1600);
    run(100,14.4f);assert(budget.ceiling()==1808);
    run(24,21.f);assert(budget.ceiling()==1600);
    run(500,14.3f);assert(budget.ceiling()==1808);
    run(24,21.f);assert(budget.ceiling()==1600&&budget.holdUntil-t>16.);
    run(620,14.3f);assert(budget.ceiling()==1600);
    budget={};run(132,19.4f);assert(budget.level==1);
    run(246,14.f);assert(!budget.level&&!budget.surplus);
    run(133,19.f);assert(budget.level==1&&budget.recoverAfter>t);
    run(250,14.f);assert(budget.level==1);
    run(267,14.f);assert(budget.level==0);
    // CPU-bound delivery and repeated spikes cannot earn an upgrade.
    budget={};
    for(int i=0;i<625;++i){t+=1./30.;budget.follow(++counter,i<307?14.f:8.f,t,true);}
    assert(!budget.surplus);
    budget={};
    for(int i=0;i<150;++i){run(4,13.8f);run(1,18.5f);}
    assert(!budget.surplus);
    printf("Paced recovery, spike rejection, slow callbacks and repeated failed upshifts OK\n");
}
void occluders(){
    Builder mesh;
    auto panel=[&](float l,float r){
        mesh.quad(v(l,3,-2),v(r,3,-2),v(r,3,2),v(l,3,2),Mat(0xeeeeee),-Y);
    };
    int open=mesh.model([&]{panel(-3.f,-.012f);panel(.012f,3.f);});
    int solid=mesh.model([&]{panel(-3.f,3.f);});
    render::Occlusion g;g.build(mesh);
    Camera cam;
    auto place=[&](int i,M matrix){
        g.clear(cam.view(),uv(1.f/1600,1.f/900));
        auto b=mesh.meshes[i].bounds;
        g.add(i,matrix,pt(matrix,b.center()),b.size()*.5f);
    };
    V small=v(.021f,.029f,.021f);
    for(float x:{-1.f,1.f}){
        M m=scale(v(x,1,1));
        place(open,m);
        assert(g.filled>0);
        assert(!g.hidden(v(0,5,0),small)); // a seam narrower than a tile
        assert(!g.hidden(v(.27f,5,0),small+X*.29f));
        assert(g.hidden(v(1.51f,5,0),small));
        place(solid,m);
        assert(g.hidden(v(0,5,0),small));
        assert(!g.hidden(v(0,3.002f,0),small));
        assert(!g.hidden(v(0,.019f,0),small));
        assert(!g.hidden(v(0,2,0),small));
    }
    cam.eye=v(0,3.1f,0);
    place(solid,matrix_identity_float4x4);
    assert(!g.filled&&!g.hidden(v(0,8,0),small));
    printf("Occlusion tests: narrow gap, reversal, foreground, depth ties and camera crossing OK\n");
}
void lamps(const Scene& s){
    size_t total=0;
    int used=0;
    for(const auto& home:s.districtHome){
        auto mesh=s.meshes.at(home[1]);
        size_t panes=0;
        for(unsigned j=mesh.start;j<mesh.start+mesh.count;j+=3){
            auto& a=s.vertices[s.indices[j]];
            if(a.params!=0xd3009e0cu)continue;
            assert(j+6<=mesh.start+mesh.count);
            float u=a.uv.x;
            assert(u>=0&&u<=14&&int(u)%2==0&&u==int(u));
            used|=1<<(int(u)/2);
            int corners=0;
            for(int k=0;k<6;++k){
                auto& b=s.vertices[s.indices[j+k]];
                assert(b.params==a.params);
                float x=b.uv.x-u,y=b.uv.y;
                assert((x==0||x==1)&&(y==0||y==1));
                corners|=1<<int(x+2*y);
            }
            assert(corners==15);++panes;j+=3;
        }
        assert(panes>=12);
        total+=panes;
    }
    assert(used==255);
    for(int id:{s.objectID[int(K::Clock)],s.distantID[int(K::Clock)]}){
        int faces=0;
        auto& m=s.meshes.at(id);
        for(unsigned i=m.start;i<m.start+m.count;i++){
            auto& v=s.vertices[s.indices[i]];
            if((v.color&0xffffffu)==0xf4dab0u&&v.params==0x009e16u){
                float x=std::abs(v.p.x),y=std::abs(v.p.y);
                assert(std::hypot(std::min(x,y),v.p.z-15.929f)<1.978f);
                assert(std::max(x,y)>3.3f);
                faces|=1<<(x>y?int(v.p.x<0.f):2+int(v.p.y<0.f));
            }
        }
        assert(faces==15);
    }
    printf("%zu distant windows, 12 house styles, 8 circuits, four clock faces at both distances OK\n",total);
}
void seams(const Scene& scene){
    std::ifstream file("Assets/Crevices.r8",std::ios::binary|std::ios::ate);
    assert(file);
    std::vector<uint8_t> bytes(size_t(file.tellg()));file.seekg(0);
    assert(bytes.size()==scene.vertices.size()+sizeof(crevices::Header));
    file.read(reinterpret_cast<char*>(bytes.data()),bytes.size());assert(file);
    auto copy=scene.vertices;
    assert(crevices::apply(scene,bytes,copy.data()));
    size_t dark=0;
    for(size_t i=0;i<copy.size();++i){
        auto& a=scene.vertices[i];auto& b=copy[i];
        uint32_t tint=b.color;
        assert((a.color&0xffffffu)==(tint&0xffffffu));
        assert(tint<=a.color);
        dark+=tint<a.color;
        b.color=a.color;
        assert(!std::memcmp(&a,&b,sizeof(a)));
    }
    assert(dark>100000);
    auto unchanged=[&]{assert(!std::memcmp(scene.vertices.data(),copy.data(),copy.size()*sizeof(Vertex)));};
    for(size_t i:{size_t(0),size_t(16),bytes.size()-1}){
        bytes[i]^=1;assert(!crevices::apply(scene,bytes,copy.data()));unchanged();bytes[i]^=1;
    }
    Builder small;
    small.model([&]{small.block(O,v(1,2,3),Mat(0xd2c4aa));});
    auto signature=crevices::fingerprint(small);
    small.vertices[2].p.z+=.01f;
    assert(signature!=crevices::fingerprint(small));
    auto changed=crevices::fingerprint(small);
    std::swap(small.indices[1],small.indices[2]);
    assert(changed!=crevices::fingerprint(small));
    bytes.pop_back();assert(!crevices::apply(scene,bytes,copy.data()));unchanged();
    printf("%zu vertex occlusions. Untouched positions, colour, materials, transforms. Reject corrupt or stale files OK\n",dark);
}
void clouds(const Scene& s){
    size_t total=0;
    for(int id:s.clouds){
        auto m=s.meshes[id];
        assert(m.count>180);
        std::unordered_map<uint64_t,std::pair<int,int>> edges;
        for(uint32_t j=m.start;j<m.start+m.count;j+=3){
            V p[3];
            for(int i=0;i<3;++i){
                uint32_t a=s.indices[j+i],b=s.indices[j+(i+1)%3];
                auto& vert=s.vertices.at(a);
                assert(vert.params==0xff00cb1du);
                assert(fabsf(len2(v(vert.n.x,vert.n.y,vert.n.z))-1)<.001f);
                p[i]=v(vert.p.x,vert.p.y,vert.p.z);
                auto& edge=edges[uint64_t(std::min(a,b))<<32|std::max(a,b)];
                ++edge.first;edge.second+=a<b?1:-1;
            }
            assert(len2(crossp(p[1]-p[0],p[2]-p[0]))>1.e-23f);
        }
        for(auto& [key,p]:edges)assert(p.first==2&&p.second==0);
        total+=m.count/3;
    }
    printf("Closed cloud meshes, %zu triangles in 4 banks, consistent edges and normals OK\n",total);
}
}
int main(int argc,char**){
    scales();occluders();Scene scene;scene.build();
    clouds(scene);lamps(scene);
    if(argc==1)seams(scene);
}
