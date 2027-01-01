// Use the same live inputs and collision query as the CPU camera survey.
// Sample the real view-space depth after the game's foreground masks.
#include "Renderer.hpp"
#include <cassert>
namespace {using alley::pi;}
#define main surveyCamera
#include "../收官/C/CameraEdges.cpp"
#undef main
namespace {
static void probeDoor(const Scene& s,Renderer& renderer,int h,bool calm){
    constexpr int w=768;
    renderer.resize(w,h,1);
    auto buffer=[renderer.gpu newBufferWithLength:w*h*8 options:MTLResourceStorageModeShared];
    assert(buffer);
    Game g(s);Route route(Studio,s);g.relaxed=calm;g.focus(float(w)/h);
    Shot shot;
    int anchor=-1,frames=0,nearBody=0,nearLip=0,total=0,off=0;
    float closest=100;
    for(int tick=0;tick<72*120;++tick){@autoreleasepool{
        if(anchor<0&&route.ready(g))anchor=tick;
        int t=anchor<0?-1:tick-anchor;
        if(t>=route.duration())break;
        bool pressed=false;
        auto input=anchor<0?route.approach(g):route.action(g,t,pressed);
        g.step(input);g.cues.clear();
        if(anchor<0&&!route.ready(g))continue;
        auto& c=g.camera;
        bool risk=false;
        for(const auto& b:g.scene->walls)if(b.camera&&g.liveWall(b)&&
            len2(c.eye-b.nearest(c.eye))<c.nearZ*c.nearZ){risk=true;break;}
        if(!risk)continue;
        g.compose(shot);
        [NSThread sleepForTimeInterval:.165];
        renderer.render(shot,nil,true);
        auto cmd=[renderer.queue commandBuffer];auto blit=[cmd blitCommandEncoder];
        [blit copyFromTexture:renderer.geometry sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
                sourceSize:MTLSizeMake(w,h,1) toBuffer:buffer destinationOffset:0
                destinationBytesPerRow:w*8 destinationBytesPerImage:w*h*8];
        [blit endEncoding];[cmd commit];[cmd waitUntilCompleted];assert(!cmd.error);
        auto z=(const __fp16*)buffer.contents;
        V body=c.project(g.p+Z*(g.size*.341f)),lip=c.project(g.mouth());
        float limit=.36f*std::min(body.z,lip.z);
        assert(visible(body)&&visible(lip)&&limit>c.nearZ);
        int front=0,core=0,edge=0;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            float d=z[(w*y+x)*4+3];
            closest=std::min(d,closest);
            if(d>=limit)continue;
            front++;
            auto covers=[&](V aim){
                V r=v((x+.5f)-aim.x*w,(y+.5f)-aim.y*h);
                return len2(r)<.077f*.077f*h*h;
            };
            if(covers(body))core++;
            if(covers(lip))edge++;
        }
        nearBody+=core;nearLip+=edge;off+=front;total+=w*h;
        printf("tick=%d foreground=%d body=%d lip=%d limit_m=%.4f\n",tick,front,core,edge,limit);
        frames++;
    }}
    printf("%dx%d calm=%d contacts=%d pixels=%d foreground=%d body=%d lip=%d nearest_m=%.4f\n",
           w,h,int(calm),frames,total,off,nearBody,nearLip,closest);
    fflush(stdout);assert(frames>0&&nearBody==0&&nearLip==0);
}
}
int main(){@autoreleasepool{
    alley::Scene s;s.build();
    auto d=MTLCreateSystemDefaultDevice();assert(d);
    alley::Renderer renderer(d,@"Assets",s);
    for(int height:{432,480,576})for(bool calm:{false,true})probeDoor(s,renderer,height,calm);
}}
