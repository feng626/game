// Use one renderer and its actual command queue. No screenshots, changes
// to the player, run ahead, window, serialisation or video capture.
#include "Renderer.hpp"
#include "Rides.hpp"
#include "TrialMoment.hpp"
#include <cassert>
#include <numeric>
#include <cstdio>
#include <cstring>
using namespace alley;
struct Depth {
    id<MTLBuffer> buffer;
    size_t elements=0;
    Depth(Renderer& r){
        for(int i=0;i<2;i++)elements+=r.shadow[i].width*r.shadow[i].height;
        buffer=[r.gpu newBufferWithLength:elements*4 options:MTLResourceStorageModeShared];
        assert(buffer);
    }
    void copy(Renderer& r){
        auto cmd=[r.queue commandBuffer];auto blit=[cmd blitCommandEncoder];
        size_t start=0;
        for(int i=0;i<2;i++){
            auto map=r.shadow[i];
            NSUInteger row=map.width*4,bytes=map.height*row;
            [blit copyFromTexture:map sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
                   sourceSize:MTLSizeMake(map.width,map.height,1) toBuffer:buffer
                   destinationOffset:start destinationBytesPerRow:row destinationBytesPerImage:bytes];
            start+=bytes;
        }
        [blit endEncoding];[cmd commit];[cmd waitUntilCompleted];assert(!cmd.error);
    }
    size_t diff(Depth& other){
        if(!memcmp(buffer.contents,other.buffer.contents,elements*4))return 0;
        size_t count=0;
        auto a=static_cast<const float*>(buffer.contents),b=static_cast<const float*>(other.buffer.contents);
        for(size_t k=0;k<elements;k++)if(a[k]!=b[k]){
            if(count==0)printf("First depth delta %zu at %.7f %.7f\n",k,a[k],b[k]);
            count++;
        }
        return count;
    }
};
static int differences(const std::vector<unsigned char>& a,const std::vector<unsigned char>& b){
    assert(a.size()==b.size());int diff=0;
    if(a!=b)for(size_t off=0;off<a.size();off+=4)diff+=memcmp(&a[off],&b[off],4)!=0;
    return diff;
}
static void ticket(const Scene& s,Renderer& r,int width){
    Game rig(s),desk(s);Trial q;TrialMoment moment;Rides route;Shot roof,pencil,card;
    assert(trialStart(rig,RoofDash,{}));q.start(rig,RoofDash);q.chase=false;
    rig.focus(16.f/9);desk.focus(16.f/9);
    for(int i=0;i<=222;++i){
        Input in=route.input(rig,RoofDash);
        if(i>=200&&i<213)in.bite=false;
        if(i==213)in.bite=in.bitePulse=true;
        if(i==211)rig.compose(roof);
        q.tick(rig,in);rig.cues.clear();moment.observe(rig,q);
    }
    assert(moment.print&&roof.catchMark.w==1.f);
    auto print=moment.open();print->compose(card,16.f/9);
    assert(!card.catchMark.w);
    for(int i=0;i<=65;i++){
        Input in;in.x=i<18?-1.f:0.f;in.bite=in.bitePulse=i==10;
        desk.step(in);desk.cues.clear();
    }
    desk.compose(pencil);assert(pencil.catchMark.w==2.f);
    for(int samples:{4,1})for(auto scene:{&roof,&pencil}){@autoreleasepool{
        r.resize(width,width*9/16,samples);
        auto read=[&](bool clean){
            [NSThread sleepForTimeInterval:.17];
            r.render(*scene,nil,true,nil,clean);
            return r.pixels();
        };
        auto base=read(false);
        assert(r.frame.catchUV.w>0.f);
        Texture first=r.msaa[0],second=r.msaa[1],depth=r.depth,hero=r.subject,out=r.output;
        Texture mirror=r.reflection,river=r.riverDepth,line=r.linear,geom=r.geometry,air=r.atmos;
        dispatch_semaphore_t ready=dispatch_semaphore_create(0);
        [NSThread sleepForTimeInterval:.17];
        r.illustrate(card,^(Texture image){
            assert(image&&image!=out&&image.width==512&&image.height==288);
            dispatch_semaphore_signal(ready);
        },true);
        assert(r.width==width&&r.height==width*9/16&&r.samples==samples);
        assert(first==r.msaa[0]&&second==r.msaa[1]&&depth==r.depth&&hero==r.subject&&out==r.output);
        assert(mirror==r.reflection&&river==r.riverDepth&&line==r.linear&&geom==r.geometry&&air==r.atmos);
        assert(!dispatch_semaphore_wait(ready,dispatch_time(DISPATCH_TIME_NOW,10*NSEC_PER_SEC)));
        assert(base==r.pixels());
        int restored=differences(base,read(false));
        auto clean=read(true);assert(!r.frame.catchUV.w);
        auto mark=scene->catchMark;scene->catchMark={};
        int quiet=differences(clean,read(true)),normal=differences(base,read(false));
        scene->catchMark=mark;
        printf("%dx%d %dx %s, restore diff=%d, clean mark diff=%d, shown mark diff=%d\n",
               r.width,r.height,r.samples,scene==&roof?"roof":"pencil",restored,quiet,normal);
        fflush(stdout);
        assert(restored==0&&quiet==0&&normal>0);
    }}
}
// Read only the normal/depth attachment and final colour. The reference
// uses a ray segment in CPU space and the nearest surface of the same shot.
static void powder(const Scene& s,Renderer& r){
    int width=r.width,height=r.height;
    int stride=width*8;assert(stride%256==0);
    auto buffer=[r.gpu newBufferWithLength:height*stride options:MTLResourceStorageModeShared];
    Trial q;long seen=0,covered=0,leaks=0;
    for(int route=0;route<2;route++){
        Game g(s);Rides nav;
        assert(trialStart(g,RoofDash,{}));q.start(g,RoofDash);
        if(route)g.rotateBody(1);
        g.focus(16.f/9);
        for(int k=0;k<1000&&!q.finished;k++){@autoreleasepool{
            auto in=nav.input(g,RoofDash);in.faceCamera=route&&k<210;
            if((route&&(k==174||k==212||k==280))||(!route&&(k==211||k==311||k==745||k==984))){
                Shot shot;g.compose(shot);
                if(simd_any(shot.dustLight>0.f)){
                    [NSThread sleepForTimeInterval:.17];
                    r.render(shot,nil,true,nil,true);
                    auto with=r.pixels();auto light=r.frame.dustLight;
                    auto cmd=[r.queue commandBuffer];auto read=[cmd blitCommandEncoder];
                    [read copyFromTexture:r.geometry sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
                            sourceSize:MTLSizeMake(width,height,1) toBuffer:buffer destinationOffset:0
                            destinationBytesPerRow:stride destinationBytesPerImage:height*stride];
                    [read endEncoding];[cmd commit];[cmd waitUntilCompleted];assert(!cmd.error);
                    shot.dustLight={};
                    [NSThread sleepForTimeInterval:.17];
                    r.render(shot,nil,true,nil,true);
                    auto without=r.pixels();
                    auto depths=(const __fp16*)buffer.contents;
                    auto& c=shot.cam;
                    int rendered=0,opaque=0,behind=0,worst=0,peak=0;
                    for(int n=0;n<width*height;n++){
                        float px=(2*((n%width)+.5f)/width-1)*c.tangent*c.aspect;
                        float py=(1-2*((n/width)+.5f)/height)*c.tangent;
                        V ray=c.forward+c.right*px+c.up*py;
                        float z=depths[n*4+3];
                        bool inside=false,blocked=false;
                        for(int j=0;j<4;j++)if(light[j]>0){
                            auto puff=shot.settling[j];V a=v(1,1,(j&1)?.512f:.394f)*puff.w;
                            V pos=(puff.xyz-c.eye)/a,d=ray/a;
                            float t=dotp(pos,d)/len2(d);
                            float lateral=len2(pos-t*d);
                            if(t<=0||lateral>1)continue;
                            float front=t-sqrtf((1.f-lateral)/len2(d));
                            if(front>z+.24f)blocked=true;else inside=true;
                        }
                        int delta=0;
                        for(int j=0;j<3;j++)delta=std::max(delta,abs(int(with[4*n+j])-without[4*n+j]));
                        if(blocked&&!inside){
                            opaque++;if(delta>2)behind++;
                            worst=std::max(worst,delta);
                        }
                        if(delta>2)rendered++;
                        peak=std::max(peak,delta);
                    }
                    printf("%d.%d changed=%d peak=%d foreground=%d leaked=%d worst=%d\n",
                            route,k,rendered,peak,opaque,behind,worst);fflush(stdout);
                    seen+=rendered;covered+=opaque;leaks+=behind;
                }
            }
            q.tick(g,in);g.cues.clear();
        }}
    }
    printf("Impact pixels above 2 levels %ld, foreground %ld, spill %ld\n",seen,covered,leaks);
    assert(seen>75&&covered>400&&leaks==0);
}
int main(int argc,char** argv){@autoreleasepool{
    int width=argc>1?atoi(argv[1]):1088;
    bool room=argc>2&&!strcmp(argv[2],"room");
    bool calm=argc>2&&!strcmp(argv[2],"calm");
    Scene s;s.build();Shot shot;
    auto device=MTLCreateSystemDefaultDevice();assert(device);
    Renderer r(device,@"Assets",s);r.resize(width,width*9/16,4);
    if(argc>2&&!strcmp(argv[2],"ticket")){ticket(s,r,width);return 0;}
    if(argc>2&&!strcmp(argv[2],"dust")){powder(s,r);return 0;}
    Depth a(r),b(r);
    Game g(s);Trial trials;Rides ride;Tour opening;
    if(!room){
        assert(trialStart(g,RoofDash,{}));trials.start(g,RoofDash);
        if(calm)g.relaxed=true;else g.rotateBody(1);
    }
    g.focus(16.f/9);
    long counts=0,repaint=0,pairs=0,depthReads=0,pixelReads=0,checked=0;
    long long baseline=0,updated=0;
    std::vector<double> A,B;
    puts("tick,maps,tiles,refTriangles,newTriangles,skipGeometry,differentPixels,differentDepth,msPatch,msFull");
    for(int i=0;i<=2400;i++){@autoreleasepool{
        if(room){
            if(i>=1770)break;
            g.step(opening.input(g));g.cues.clear();
        }else{
            if(i>=540)break;
            Input in=ride.input(g,RoofDash);in.faceCamera=i<210&&!calm;
            trials.tick(g,in);g.cues.clear();
        }
        const std::vector<int> milestones=room?std::vector<int>{1,11,28,45,56,104,174,267,339,443,506,661,890,1016,1316,1546}:
            std::vector<int>{52,72,88,95,103,112,141,178,193,219,242,295,309,338,410,505};
        if(std::find(milestones.begin(),milestones.end(),i)==milestones.end())continue;
        g.compose(shot);
        [NSThread sleepForTimeInterval:.134];
        // Force the redraw decision on both maps. A full draw is mandatory
        // on first use or whenever their actual light matrices change.
        r.initialized=false;r.render(shot,nil,true);
        auto pixels=r.pixels();
        int maps=r.patchedMaps,tile=r.shadowTiles,skip=r.shadowSavings,tri=r.triangles;
        auto ms=r.lastTime*1000.;
        if(!maps)continue;
        bool depth=(pairs%4==0);
        if(depth)a.copy(r);
        [NSThread sleepForTimeInterval:.134];
        r.initialized=false;
        for(auto& c:r.coverage)c.valid=false;
        r.render(shot,nil,true);
        if(depth)b.copy(r);
        assert(!r.patchedMaps);
        auto final=r.pixels();assert(final.size()==pixels.size());
        int err=0;
        if(final!=pixels)for(size_t k=0;k<final.size();k+=4)err+=memcmp(&pixels[k],&final[k],4)!=0;
        auto z=depth?a.diff(b):0;
        if(depth)depthReads+=a.elements;
        pixelReads+=long(final.size()/4);
        if(err||z)++counts;
        ++pairs;repaint+=maps;checked+=tile;
        baseline+=r.triangles;updated+=tri;
        A.push_back(ms);B.push_back(r.lastTime*1000.);
        printf("%d,%d,%d,%d,%d,%d,%d,%zu,%.4f,%.4f\n",i,maps,tile,r.triangles,tri,skip,err,z,ms,r.lastTime*1000.);
        fflush(stdout);
    }}
    assert(pairs>0);std::sort(A.begin(),A.end());std::sort(B.begin(),B.end());
    printf("pairs %ld, maps %ld, tiles %ld/%ld, checked %ld pixels, %ld depth values, mismatched pairs %ld\n",
            pairs,repaint,checked,1024*repaint,pixelReads,depthReads,counts);
    printf("Submitted triangles %lld -> %lld (%.2f%% reduction), sparse median %.2f -> %.2f ms, %d x %d 4x.\n",
           baseline,updated,100.*(1.-double(updated)/baseline),B[B.size()/2],A[A.size()/2],r.width,r.height);
    return counts?1:0;
}}

