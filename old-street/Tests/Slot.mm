#import "../MacPlayer/SaveSlot.hpp"
#include "Expedition.hpp"
#include "../MacPlayer/PaceSlot.hpp"
#include "Rides.hpp"
#include <cassert>
using namespace alley;
int main(){
    @autoreleasepool{
        auto root=[NSURL fileURLWithPath:[@".work" stringByAppendingPathComponent:NSUUID.UUID.UUIDString] isDirectory:YES];
        SaveSlot first,second;
        first.open(root);second.open(root);
        Scene s;s.build();Game g(s),h(s);Expedition driver;
        assert(!first.restore(g));
        int writes=0;
        for(int t=0;t<360*120&&!g.completed();t++){
            g.step(driver.input(g));g.cues.clear();
            if(first.timeToWrite(g)){
                assert(first.write(g)&&second.restore(h)&&snapshot(g)==snapshot(h));
                writes++;
            }
        }
        assert(g.completed()&&writes>8);
        auto prev=snapshot(h);assert(first.write(g,true));
        assert(second.restore(h)&&h.completed());
        assert([[[NSData alloc]initWithBytes:"bad" length:3]writeToURL:first.file(@"走马灯阁.sav") atomically:YES]);
        assert(second.restore(h)&&snapshot(h)==prev&&second.recovered);
        assert(second.write(h));
        assert(first.restore(g)&&snapshot(g)==prev&&!first.recovered);
        PaceSlot swift{root};
        assert(!swift.load(RoofDash));
        Game demo(s);
        assert(trialStart(demo,RoofDash,"Assets"));
        Trial trial;trial.start(demo,RoofDash);
        assert(!swift.save(trial));
        Rides race;
        for(int k=0;k<120*120&&!trial.finished;++k){
            trial.tick(demo,race.input(demo,RoofDash));demo.cues.clear();
        }
        assert(trial.finished&&swift.save(trial));
        auto line=swift.load(RoofDash);
        assert(line&&line->score(RoofDash)==trial.value()&&!swift.load(SodaDash));
        assert([[[NSData alloc]initWithBytes:"bad" length:3]writeToURL:swift.path(RoofDash) atomically:YES]);
        assert(!swift.load(RoofDash)&&swift.save(trial)&&swift.load(RoofDash));
        assert(first.restore(g)&&snapshot(g)==prev);
        printf("Pace path: independent atomic write, reopen, truncated route rejection, journey unchanged.\n");
        printf("Pass: %d atomic writes, restart backup, recovery from truncated file and read-back in a separate slot.\n",writes);
        // This randomly named, isolated test slot is ours. Never touch user slots.
        assert([NSFileManager.defaultManager removeItemAtURL:root error:nil]);
    }
}
