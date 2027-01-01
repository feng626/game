#pragma once
#import <Foundation/Foundation.h>
#include "../Game/Passport.hpp"
namespace alley::passes {
// Bookkeeping lives outside the historical save stream. A short array or
// bad value must never reset a player's main journey or its backup.
template<typename RecordType,typename F> void forEach(RecordType& r,F fn){
    for(auto& value:r.items)fn(value);
    for(auto& value:r.emblems)fn(value);
    for(auto& value:r.high)fn(value);
    fn(r.places);fn(r.medals);fn(r.dishes);fn(r.finished);fn(r.eaten);fn(r.best);
    fn(r.rare);fn(r.fastest);fn(r.crashes);fn(r.doors);fn(r.throws);fn(r.changes);
}
inline NSArray<NSNumber*>* encode(const Record& r){
    NSMutableArray<NSNumber*>* receipt=[NSMutableArray arrayWithObject:@2];
    forEach(r,[&](int x){[receipt addObject:@(x)];});
    return receipt;
}
inline bool decode(Record& record,NSArray *list){
    if(![list isKindOfClass:NSArray.class])return false;
    // Version 1 stored 85 station foods immediately before the form stamps.
    // Insert new slots there, leaving all later fields at their former offsets.
    constexpr int previous=shops+int(venture::Part::Sofa);
    constexpr int trailing=bodyCount+venture::rules+13;
    bool old=[list.firstObject isEqual:@1];
    if((!old&&![list.firstObject isEqual:@2])||list.count!=(old?previous:entries)+trailing)return false;
    Record restored;
    int i=1;
    bool valid=true;
    forEach(restored,[&](int& x){
        int slot=i++;
        if(old&&slot>previous&&slot<=entries){x=0;return;}
        id value=list[slot-(old&&slot>entries?entries-previous:0)];
        if(![value isKindOfClass:NSNumber.class]){valid=false;return;}
        double v=[value doubleValue];
        if(!std::isfinite(v)||v<0.||v>99999999.||v!=floor(v)){valid=false;return;}
        x=int(v);
    });
    if(!valid||!restored.valid())return false;
    record=restored;return true;
}
inline void open(Pass& p){
    auto* set=NSUserDefaults.standardUserDefaults;
    if(!decode(p.record,[set arrayForKey:@"streetStamps1"]))
        decode(p.record,[set arrayForKey:@"streetStamps1Last"]);
    p.previous=p.record;
}
inline void store(Pass& p){
    if(!p.record.valid()||p.record==p.previous)return;
    auto* set=NSUserDefaults.standardUserDefaults;
    if(p.previous.valid())[set setObject:encode(p.previous) forKey:@"streetStamps1Last"];
    [set setObject:encode(p.record) forKey:@"streetStamps1"];
    p.previous=p.record;
}
}
