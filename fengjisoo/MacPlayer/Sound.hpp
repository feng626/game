#pragma once
#include "../Game/Mixer.hpp"
#include <AudioToolbox/AudioToolbox.h>
namespace alley {
class Audio {
    AudioQueueRef queue=nullptr;
    static void fill(void* state,AudioQueueRef q,AudioQueueBufferRef buf) {
        auto* m=(Mixer*)state;
        buf->mAudioDataByteSize=buf->mAudioDataBytesCapacity;
        m->sample((float*)buf->mAudioData,buf->mAudioDataByteSize/8);
        AudioQueueEnqueueBuffer(q,buf,0,nullptr);
    }
public:
    Mixer engine;
    bool active=false;
    // Independent of the master mute, pause and the existing score switch.
    void levels(float effects,float ambience,float score) noexcept {
        engine.levels(effects,ambience,score);
    }
    Audio(NSString *res) {
        engine.load(res.fileSystemRepresentation);
        AudioStreamBasicDescription fmt={48000,kAudioFormatLinearPCM,kAudioFormatFlagsNativeFloatPacked,8,1,8,2,32,0};
        if(AudioQueueNewOutput(&fmt,fill,&engine,nil,nil,0,&queue)!=noErr)return;
        for(int i=0;i<3;i++){
            AudioQueueBufferRef buf;
            if(AudioQueueAllocateBuffer(queue,4096,&buf)!=noErr)return;
            fill(&engine,queue,buf);
        }
        active=AudioQueueStart(queue,nullptr)==noErr;
    }
    void update(Game& g,bool muted,bool paused,bool score=true){
        engine.update(g,muted||paused,score);
        if(active&&!muted&&!paused)for(auto c:g.cues)engine.push(c);
        g.cues.clear();
    }
    ~Audio(){if(queue){AudioQueueStop(queue,true);AudioQueueDispose(queue,true);}}
};
}
