#pragma once
#import <Foundation/Foundation.h>
#include "../Game/Trials.hpp"
namespace alley {
// One replaceable line per challenge. No input events, photographs or
// journey data are written here, even during a replay of the intro.
struct PaceSlot {
    NSURL *root;
    NSURL* folder()const{return [root URLByAppendingPathComponent:@"纸燕" isDirectory:YES];}
    NSURL* path(int mode)const{
        return [folder() URLByAppendingPathComponent:[NSString stringWithFormat:@"%02d.swt",mode+1]];
    }
    RaceLine load(int mode)const{
        if(!root||mode<0||mode>=CourseCount)return {};
        NSNumber *size=nil;auto file=path(mode);
        if(![file getResourceValue:&size forKey:NSURLFileSizeKey error:nil]||
           !size||size.unsignedLongLongValue>Pace::byteLimit)return {};
        auto data=[NSData dataWithContentsOfURL:file options:0 error:nil];
        if(!data)return {};
        return Pace::decode(mode,(const uint8_t*)data.bytes,data.length);
    }
    bool save(const Trial& q)const{
        if(!root||!q.active()||!q.finished||!q.replaced||!q.routes[q.which])return false;
        auto line=q.routes[q.which];
        auto bytes=line->encode(q.which);
        if(bytes.empty()||bytes.size()>Pace::byteLimit)return false;
        auto manager=NSFileManager.defaultManager;
        if(![manager createDirectoryAtURL:folder() withIntermediateDirectories:YES attributes:nil error:nil])return false;
        auto previous=load(q.which);
        if(previous){
            int old=previous->score(q.which),now=line->score(q.which);
            if(q.which==StreetDash?old>=now:old<=now)return true;
        }
        auto data=[NSData dataWithBytes:bytes.data() length:bytes.size()];
        return [data writeToURL:path(q.which) options:NSDataWritingAtomic error:nil];
    }
};
}
