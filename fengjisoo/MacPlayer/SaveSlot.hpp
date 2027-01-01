#pragma once
#import <Foundation/Foundation.h>
#include "../Game/Snapshot.hpp"
namespace alley {
// Store only this game's own binary state; no per-installation identifier or network data.
struct SaveSlot {
    NSURL *folder=nil;
    bool present=false,recovered=false;
    float last=-1;
    int lastCount=0;
    void open(NSURL *directory=nil){
        if(directory){folder=directory;return;}
        auto root=[[NSFileManager defaultManager] URLForDirectory:NSApplicationSupportDirectory
                      inDomain:NSUserDomainMask appropriateForURL:nil create:YES error:nil];
        folder=[root URLByAppendingPathComponent:@"一口老街" isDirectory:YES];
    }
    NSURL* file(NSString* name)const{return [folder URLByAppendingPathComponent:name];}
    bool restore(Game& game){
        if(!folder)return false;
        // Import the earlier journey once. Resuming a development build
        // should never replace a checkpoint used by version 4.
        for(NSString* name in @[@"走马灯阁.sav",@"走马灯阁.bak",@"山坡橘园.sav",@"山坡橘园.bak",@"发条天井.sav",@"发条天井.bak",@"云鲸巡游.sav",@"云鲸巡游.bak",@"江桥旅程.sav",@"江桥旅程.bak"]){
            auto url=file(name);NSNumber *n=nil;
            if(![url getResourceValue:&n forKey:NSURLFileSizeKey error:nil]||n.integerValue>1048576)continue;
            auto data=[NSData dataWithContentsOfURL:url options:0 error:nil];
            if(data&&resume(game,{(const uint8_t*)data.bytes,data.length})){
                last=game.activeTime;lastCount=game.swallowed;present=true;
                recovered=[name hasSuffix:@".bak"];
                // The pause page announces a recovery. A gameplay hint here
                // would mutate the saved countdown and suppress contact cues.
                return true;
            }
        }
        return false;
    }
    bool write(const Game& game,bool previousJourney=false){
        if(!folder)return false;
        auto manager=[NSFileManager defaultManager];
        if(![manager createDirectoryAtURL:folder withIntermediateDirectories:YES attributes:nil error:nil])return false;
        NSURL *path=file(@"走马灯阁.sav");
        auto bytes=snapshot(game);
        auto data=[NSData dataWithBytes:bytes.data() length:bytes.size()];
        if(present&&!recovered){
            NSData *old=[NSData dataWithContentsOfURL:path];
            if(old&&![old writeToURL:file(@"走马灯阁.bak") options:NSDataWritingAtomic error:nil])return false;
        }
        if(previousJourney&&![data writeToURL:file(@"上次的阁楼旅程.sav") options:NSDataWritingAtomic error:nil])return false;
        if(![data writeToURL:path options:NSDataWritingAtomic error:nil])return false;
        last=game.activeTime;lastCount=game.swallowed;present=true;recovered=false;
        return true;
    }
    bool timeToWrite(const Game& game)const{
        if(game.activeTime<1.72f)return false;
        return game.activeTime-last>=12.f||(game.activeTime-last>=4.f&&game.swallowed-lastCount>24);
    }
};
}
