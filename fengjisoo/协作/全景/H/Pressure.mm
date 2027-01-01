// For the coordinator. One offscreen renderer, one queue, synchronous
// readback only in paired modes. No window, snapshots, audio or user data.
#include "../../../MacPlayer/Renderer.hpp"
#include "../../../Tests/Rides.hpp"
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <string_view>
using namespace alley;

namespace {
using Clock=std::chrono::steady_clock;
struct Probe {
    Renderer& r;
    bool pairs;
    id<MTLBuffer> plain=nil;
    std::vector<render::IndexRange> original;
    std::vector<double> samples;
    size_t different=0,peakCuts=0,peakDevice=0;
    int frames=0,wet=0,uploads=0;
    explicit Probe(Renderer& renderer,std::string_view mode):r(renderer),pairs(mode=="pairs"){
        const Scene& s=*r.scene;
        size_t narrow=0;
        for(size_t i=0;i<s.meshes.size();++i){
            const auto& m=s.meshes[i];
            const auto& range=r.indices[i];
            narrow+=range.narrow;
            assert(!(range.offset&3u)&&range.position(m.count)<=r.ib.length);
            if(!pairs)continue;
            auto* bytes=static_cast<const unsigned char*>(r.ib.contents);
            for(uint32_t j=0;j<m.count;++j){
                uint32_t raw=0;
                std::memcpy(&raw,bytes+range.position(j),range.narrow?2:4);
                assert(raw+range.base==s.indices[m.start+j]);
            }
        }
        fprintf(stderr,"index bytes %zu -> %zu, narrow %zu/%zu, sections %zu\n",
                s.indices.size()*4,size_t(r.ib.length),narrow,s.meshes.size(),r.sections.boxes.size());
        if(pairs||mode=="wide"){
            plain=[r.gpu newBufferWithBytes:s.indices.data() length:s.indices.size()*4 options:MTLResourceStorageModeShared];
            assert(plain);
            for(auto& m:s.meshes)original.push_back({size_t(m.start)*4,0,false});
            if(!pairs){r.ib=plain;r.indices.swap(original);r.trimSections=false;r.checkSightMask=false;}
        }
        puts("scene,tick,triangles,calls,fixedNear,fixedFar,moving,traffic,studio,mirror,color,trimmed,extraDraws,patches,tiles,uploads,uploadBytes,cutBytes,deviceBytes,gpuMs,wallMs,diffPixels,plain,masked,promoted,mae,delta8,maxDelta,refGpuMs");
    }
    void show(const char* label,int tick,const Shot& shot){@autoreleasepool{
        // In pairs, always visit the update logic so both sides see the
        // exact current scenery, even across widely spaced input samples.
        if(pairs)r.initialized=false;
        auto begin=Clock::now();
        r.render(shot,nil,true);
        double wall=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
        double gpu=r.lastTime*1000.;
        assert(gpu>0&&std::isfinite(gpu));
        if(frames++>=3)samples.push_back(gpu);
        auto z=r.shadowTriangles;
        int draws=r.calls,triangles=r.triangles,extra=r.extraBatches,trim=r.trimmedTriangles;
        int mirror=r.mirrorTriangles,color=r.colorTriangles,patches=r.patchedMaps,tiles=r.shadowTiles;
        size_t cut=r.cutBytes,bytes=r.uploadedBytes,device=r.gpu.currentAllocatedSize;
        int opaque=r.plainTriangles,masked=r.maskedTriangles,clear=r.clearInstances;
        assert(opaque+masked==color);
        int copies=r.cutUploads;
        uploads+=copies;wet+=r.reflecting;
        peakCuts=std::max(peakCuts,cut);peakDevice=std::max(peakDevice,device);
        if(shot.annex>=0){
            assert(!r.reflecting&&mirror==0&&r.firstDraw==r.immutableCount);
            assert(simd_all(r.frame.atmosphere==shot.atmosphere));
            for(float x:{-venture::half,venture::half})for(float h:{0.f,3.6f}){
                auto p=pt(r.frame.nearLight,v(x,shot.focus.y,h));
                assert(fabsf(p.x)<.94f&&fabsf(p.y)<.94f&&p.z>0&&p.z<1);
                for(float y:{venture::first,venture::start(venture::stations)}){
                    p=pt(r.frame.farLight,v(x,y,h));
                    assert(fabsf(p.x)<1&&fabsf(p.y)<1&&p.z>0&&p.z<1);
                }
            }
        }
        int diff=-1,delta8=0,maxDelta=0;
        double mae=0,refMs=0;
        if(pairs){
            auto a=r.pixels();
            auto compact=r.ib;
            bool prefill=getenv("FRONTONLY")!=nullptr;
            bool walls=getenv("WALLSONLY")!=nullptr;
            if(prefill)r.depthPrefill=false;
            if(walls)r.checkOcclusion=false;
            if(!prefill&&!walls){
                r.ib=plain;r.indices.swap(original);
                r.trimSections=false;r.checkSightMask=false;
            }
            r.initialized=false;
            for(auto& layer:r.coverage)layer.valid=false;
            r.render(shot,nil,true);
            auto b=r.pixels();
            assert(a.size()==b.size()&&r.cutUploads==0);
            refMs=r.lastTime*1000.;
            if(prefill)r.depthPrefill=true;
            if(walls)r.checkOcclusion=true;
            if(!prefill&&!walls){
                r.ib=compact;r.indices.swap(original);
                r.trimSections=true;r.checkSightMask=true;
            }
            diff=0;
            if(a!=b)for(size_t i=0;i<a.size();i+=4){
                int delta=0;
                for(int c=0;c<3;++c){
                    int d=abs(int(a[i+c])-int(b[i+c]));
                    mae+=d;
                    delta=std::max(delta,d);
                }
                if(delta&&diff<3)fprintf(stderr,"%s %d, pixel (%zu,%zu) difference %d\n",
                                         label,tick,(i/4)%r.width,(i/4)/r.width,delta);
                maxDelta=std::max(maxDelta,delta);delta8+=delta>8;
                diff+=delta>0||a[i+3]!=b[i+3];
            }
            mae/=3.*a.size()/4;
            different+=size_t(diff);
        }
        printf("%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%zu,%zu,%zu,%.4f,%.4f,%d,%d,%d,%d,%.7f,%d,%d,%.4f\n",
               label,tick,triangles,draws,z[0],z[1],z[2],z[3],z[4],mirror,color,trim,extra,patches,tiles,copies,
               bytes,cut,device,gpu,wall,diff,opaque,masked,clear,mae,delta8,maxDelta,refMs);
    }}
    int summary(){
        std::sort(samples.begin(),samples.end());
        if(samples.empty())return 3;
        fprintf(stderr,"frames %d, after first three n=%zu GPU p50 %.3f p95 %.3f max %.3f ms, mirror %d, uploads %d, "
                "peak cached cuts %zu, sampled device peak %zu\n",
                frames,samples.size(),samples[samples.size()/2],samples[samples.size()*95/100],samples.back(),
                wet,uploads,peakCuts,peakDevice);
        if(pairs)fprintf(stderr,"paired pixel differences %zu\n",different);
        return different?1:0;
    }
};

void trial(Probe& p,int mode){
    Game g(*p.r.scene);Rides driver;Trial run;Shot shot;
    bool ok=trialStart(g,mode,{});assert(ok);run.start(g,mode);
    bool roof=mode==RoofDash;
    if(roof)g.rotateBody(1);
    g.focus(float(p.r.width)/p.r.height);
    int every=p.pairs?32:4;
    for(int i=0;i<=512&&!run.finished;i++){
        if(i%every==0||(p.pairs&&roof&&(i==12||i==20||i==112||i==211||i==375))){
            g.compose(shot);p.show(roof?"roof":"port",i,shot);
        }
        Input pad=driver.input(g,mode);
        if(roof)pad.faceCamera=i<210;
        run.tick(g,pad);g.cues.clear();
    }
}
void room(Probe& p){
    Game g(*p.r.scene);Tour guide;Shot shot;
    g.focus(float(p.r.width)/p.r.height);
    for(int i=0;i<=840;i++){
        if(i%(p.pairs?70:8)==0){g.compose(shot);p.show("room",i,shot);}
        g.step(guide.input(g));g.cues.clear();
    }
}
void bays(Probe& p){
    Shot shot;M far{};
    for(int station=0;station<venture::stations;station++){
        Game g(*p.r.scene);
        g.camera.aspect=float(p.r.width)/p.r.height;
        g.circuit.open(g,{.start=station,.rule=venture::Rule::Open});
        for(int i=0;i<=120;i++){
            if(i%(p.pairs?60:10)==0){
                g.compose(shot);
                assert(shot.annex>=0);
                p.show("annex",station*1000+i,shot);
                if(!station&&!i)far=p.r.frame.farLight;
                else assert(std::memcmp(&far,&p.r.frame.farLight,sizeof(M))==0);
            }
            Input pad;pad.y=1;pad.bite=true;pad.honk=i==74;pad.faceCamera=i>=83;
            g.step(pad);g.cues.clear();
        }
    }
}

// A deliberately synthetic lifetime test. A CPU owner keeps every
// carving alive after 11 leave the view. The remaining one keeps drawing.
void cuts(Probe& p){
    Shot shot;
    shot.backdrop=Backdrop::Display;shot.focus=v(0,11);shot.shop=0;shot.length=1;
    shot.cam.eye=v(0,7,1);shot.cam.angle(0,-.12f);
    std::vector<CarvingPtr> held;
    for(int i=0;i<24;i++){
        auto stock=joint::timber(O,v(.103f,.103f,.134f),.006f,wood());
        auto hole=joint::scoop(v(0,-.101f,0),v(.076f,.069f,.074f),.2f,i,wood());
        auto part=joint::cut(stock,{hole},false).piece;assert(part);
        held.push_back(part);
        V at=shot.focus+v((i%4-1.5f)*.49f,0,.217f+(i/4)*.269f);
        if(i>=12)at+=X*600.f;
        shot.carvings.push_back({part,trans(at)});
        shot.carvings.push_back({part,trans(at+X*.215f)});
    }
    p.show("cuts",0,shot);
    assert(p.r.liveBuffers.size()==12);
    p.show("cuts",1,shot);assert(p.r.cutUploads==0);
    shot.carvings.resize(1);
    for(int i=2;i<=123;i++)p.show("cuts",i,shot);
    assert(p.r.liveBuffers.size()==1&&p.r.cutBytes>0);
    shot.carvings.clear();held.clear();
    p.show("cuts",124,shot);assert(p.r.liveBuffers.empty()&&!p.r.cutBytes);
}
}

int main(int argc,char** argv){@autoreleasepool{
    std::string_view mode=argc>1?argv[1]:"pairs",scene=argc>2?argv[2]:"all";
    int w=argc>3?atoi(argv[3]):1088,n=argc>4?atoi(argv[4]):4,cycles=argc>5?atoi(argv[5]):1;
    if(scene!="all"&&scene!="room"&&scene!="roof"&&scene!="port"&&scene!="annex"&&scene!="cuts")return 2;
    if((mode!="pairs"&&mode!="sample"&&mode!="wide")||w<320||w>2560||w%32||
       (n!=1&&n!=4)||cycles<1||cycles>50)return 2;
    Scene s;s.build();
    auto device=MTLCreateSystemDefaultDevice();if(!device)return 3;
    Renderer r(device,@"Assets",s);
    if(const char* level=getenv("ART_LEVEL"))r.artQuality=std::clamp(atoi(level),0,2);
    r.resize(w,w*9/16,n);
    fprintf(stderr,"baked %d, %d x %d, MSAA %d, art level %d\n",int(r.crevicesActive),r.width,r.height,n,r.artQuality);
    Probe probe(r,mode);
    for(int cycle=0;cycle<cycles;cycle++){@autoreleasepool{
        if(scene=="all"||scene=="room")room(probe);
        if(scene=="all"||scene=="roof")trial(probe,RoofDash);
        if(scene=="all"||scene=="port")trial(probe,HomeDash);
        if(scene=="all"||scene=="annex")bays(probe);
        if(scene=="cuts")cuts(probe);
    }}
    if((scene=="all"||scene=="port")&&!probe.wet)return 4;
    return probe.summary();
}}
