// Isolated CPU checks. No application, scene assets or Metal device.
#include "../../../MacPlayer/AdaptiveDetail.hpp"
#include "../../../MacPlayer/LightBounds.hpp"
#include "../../../MacPlayer/MeshStream.hpp"
#include "../../../MacPlayer/ShadowTiles.hpp"
#include <cassert>
#include <limits>
using namespace alley;

namespace {
void indices(){
    Builder scene;
    // Narrow at a large base, an alias into its second quad, an offset
    // that would be half-aligned and one real 32-bit cap-to-shell span.
    scene.indices={90000,90001,90002,90000,90002,90003,
                   90004,90005,90006,90004,90006,90007,
                   310,311,312,313,314,315,12,14,65547,60001,60002,60003};
    scene.meshes={{6,6,{}},{0,12,{}},{12,6,{}},{15,3,{}},{18,3,{}},{21,3,{}},{}};
    std::vector<render::IndexRange> ranges;
    render::IndexPlan plan(scene,ranges);
    assert(plan.bytes<scene.indices.size()*4);
    assert(ranges[0].narrow&&ranges[0].base==90000);
    assert(ranges[0].offset==ranges[1].position(6));
    assert(!ranges[2].narrow&&!ranges[3].narrow&&!ranges[4].narrow&&ranges[5].narrow);
    std::vector<uint32_t> bytes(plan.bytes/4);
    plan.copy(scene,bytes.data());
    for(size_t i=0;i<scene.meshes.size();i++){
        auto& r=ranges[i];
        auto& m=scene.meshes[i];
        assert(r.offset%4==0&&r.position(m.count)<=plan.bytes);
        for(uint32_t j=0;j<m.count;j++){
            uint32_t raw=0;
            std::memcpy(&raw,reinterpret_cast<unsigned char*>(bytes.data())+r.position(j),r.narrow?2:4);
            assert(raw+r.base==scene.indices[m.start+j]);
        }
    }
}

void sections(){
    constexpr uint32_t block=render::Sections::block,n=12;
    Builder s;
    int id=s.model([&]{
        for(uint32_t j=0;j<n;j++){
            auto p=s.vertex(X*float(j),Z,uv(0,0),Mat());
            s.indices.insert(s.indices.end(),j==n-1?3:block,p);
        }
    });
    render::Sections parts;parts.build(s);
    assert(parts.slices[id].count==n);
    for(unsigned bits=0;bits<(1u<<n);++bits){
        unsigned retained=0,end=0;
        auto keep=[&](const render::Sections::Part& p){return bits&(1u<<int(p.center.x));};
        parts.visit(id,s.meshes[id].count,keep,[&](uint32_t first,uint32_t count){
            assert(count&&first%block==0&&first+count<=s.meshes[id].count&&count%3==0);
            assert(!end||first>=end+render::Sections::minGap);
            end=first+count;
            for(uint32_t i=first;i<end;i+=block)retained|=1u<<(i/block);
        });
        assert((bits&retained)==bits);
        if(!bits)assert(!retained);
    }
}

void clipping(){
    Random r{13512};
    for(int i=0;i<100;i++){
        Camera c;c.eye=r.box(200,900,38);c.angle(r.rnd(-pi,pi),r.rnd(-1.2f,.91f));
        c.aspect=r.rnd(.75f,2.5f);c.farZ=1400;
        ClipVolume view(c.view());
        for(int j=0;j<128;j++){
            float z=r.rnd(.2f,1177.f);
            V ray=c.forward+c.tangent*(c.right*c.aspect*r.rnd(-.999f,.999f)+c.up*r.rnd(-.999f,.999f));
            V p=c.eye+z*ray,h=simd_abs(r.box(11,21,6));
            assert(view.sees(p+h*r.box(),h+.012f));
        }
        assert(!view.sees(c.eye-c.forward*3.f,v(.01f,.01f,.01f)));
    }
    assert(waterMargin(96,V4{0,0,0,1},V4{0,0,80,1})>.075f+96*.0186f+7.64f*.348f);
    M a=trans(v(.4747f,-.83414f,.7f)),b=trans(v(-.368f,.233f,.2f));
    for(float side:{3584.f,3072.f,1792.f,1536.f}){
        auto u=a,v=b;sun::lockGrid(u,side);sun::lockGrid(v,side);
        V2 shift=(u.columns[3].xy-v.columns[3].xy)*(side*.5f);
        for(int k=0;k<2;k++)assert(fabsf(shift[k]-roundf(shift[k]))<.0005f);
        assert(a.columns[3].z==u.columns[3].z&&b.columns[3].z==v.columns[3].z);
    }
}

// Independent multiset comparison. Exercise two maps consuming the same
// current list, but with different histories and asynchronous regrids.
void patches(){
    Random r{129391};
    using List=std::vector<int>;
    List live{1,2,3,4,4,5,5,5,6,7},last[2];
    sun::Layer layers[2];
    bool shifted[2]{};
    sun::Casters current;
    auto pos=[](int i){return v(-.86f+(i%12)*.143f,-.88f+(i/12)*.141f,.5f);};
    V h=v(.016f,.013f,.022f);
    for(int step=0;step<1600;step++){
        if(live.size()>1&&r.integer(2))live.erase(live.begin()+r.integer(int(live.size())));
        if(live.size()<3||(live.size()<50&&r.integer(2)))
            live.insert(live.begin()+r.integer(int(live.size()+1)),r.integer(132));
        if(step%3==0)std::reverse(live.begin(),live.end());
        if(step%8==0)std::swap(live.front(),live.back());
        Draws d;
        for(int name:live){
            d.add(name%3,trans(pos(name)));
            d.back().mark={.1f,.2f,.3f,r.rnd(.01f,.2f)};
        }
        struct Item {V center,extent;const Draw* source;int mesh;unsigned mask;};
        std::vector<Item> items;
        for(auto& draw:d)items.push_back({pt(draw.transform),h,&draw,draw.mesh,1});
        current.collect(items,0,0,int(d.size()),1,{0,0,0});
        for(int k=0;k<2;k++){
            if(k&&step%5==4)continue;
            M m=scale(k?.64f:1.f);
            bool offset=step%31==0;
            if(offset)m=trans(X*.031f)*m;
            auto* tiles=layers[k].update(m,current);
            if(offset!=shifted[k])assert(!tiles);
            else{
                sun::Tiles expected;expected.reset(m);
                int frequency[132]{};
                for(int j:live)++frequency[j];
                for(int j:last[k])--frequency[j];
                for(int j=0;j<132;j++)if(frequency[j])expected.add(pos(j),h);
                bool full=expected.full||expected.each([](int,int,int,int){})>42;
                assert(bool(tiles)==!full);
                if(tiles)assert(tiles->rows==expected.rows);
            }
            last[k]=live;shifted[k]=offset;
        }
    }
    struct Box {V center,extent;const Draw* source;int mesh;unsigned mask;};
    Draw d{0,trans(O),{}};
    std::vector<Box> b{{O,h,&d,0,1}};
    sun::Layer layer;
    auto changes=[&](uint8_t motion){return layer.update(matrix_identity_float4x4,b,0,0,1,1,{motion});};
    assert(!changes(sun::Fixed));
    d.mark={1,2,-9,.1f};assert(!changes(sun::Fixed)->count);
    d.mark={.3f,.6f,-9,0};assert(changes(sun::Fixed)->count);
    d.mark={.1f,.6f,1,.02f};assert(changes(sun::Cloth)->count);
    d.mark.w=.065f;assert(changes(sun::Cloth)->count);
    assert(!changes(sun::Sea));assert(!changes(sun::Fixed));
}

void adaptive(){
    AdaptiveDetail d;uint32_t serial=UINT32_MAX-36;double t=1;
    auto feed=[&](int n,float ms,double dt){
        while(n--){
            t+=dt;d.follow(++serial,ms,t);
            int votes=d.observed;
            d.follow(serial,46.f,t+.001);assert(votes==d.observed);
            assert(d.level>=0&&d.level<=4&&d.factor()>=.72f&&d.factor()<=1.f);
        }
    };
    feed(180,14,1./60);feed(12,29,.03);assert(!d.level);
    feed(100,14,1./60);feed(45,19,.02);assert(!d.level);
    feed(100,14,1./60);feed(70,19,.02);assert(d.level==1);
    feed(80,33,.034);assert(d.level==4);
    feed(250,14,1./60);feed(92,10,1./60);assert(d.level==4);
    feed(80,10,1./60);assert(d.level==3);
    t+=2.1;
    feed(220,9,1./60);assert(d.level==3);
    feed(720,9,1./60);assert(d.level==0);
    d.follow(++serial,std::numeric_limits<float>::quiet_NaN(),t+.12);
    d.follow(++serial,42,std::numeric_limits<double>::infinity());
    assert(!d.level&&std::isfinite(d.average));
}
}
int main(){
    indices();sections();clipping();patches();adaptive();
    puts("PASS indices, 4096 section masks, visibility, paired shadow updates and frame pacing");
}
