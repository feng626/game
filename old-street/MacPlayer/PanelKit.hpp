#pragma once
#import <GameController/GameController.h>
#include "Preferences.hpp"

namespace alley::desk {
inline NSArray<NSNumber*> *encode(const Preferences& opts){
    auto values=[NSMutableArray arrayWithCapacity:Rows+entries];
    for(int x:opts.values)[values addObject:@(x)];
    for(int x:opts.keys)[values addObject:@(x)];
    return values;
}
inline void archive(const Preferences& opts){
    if(opts.valid())[NSUserDefaults.standardUserDefaults setObject:encode(opts) forKey:@"deskControls1"];
}
inline Preferences decode(NSArray *list){
    if(![list isKindOfClass:NSArray.class]||list.count!=Rows+entries)return {};
    for(id item in list){
        if(![item isKindOfClass:NSNumber.class])return {};
        double value=[item doubleValue];
        if(!std::isfinite(value)||value<0||value>200||floor(value)!=value)return {};
    }
    Preferences result;
    for(int i=0;i<Rows;i++)result.values[i]=[list[i] intValue];
    for(int i=0;i<entries;i++)result.keys[i]=[list[i+Rows] intValue];
    return result.valid()?result:Preferences{};
}
inline Preferences restore(){
    return decode([NSUserDefaults.standardUserDefaults arrayForKey:@"deskControls1"]);
}
struct Reader {
    Pad state;
    double nextCheck=0;
    __weak GCController *last=nil;
    void sample(double now){
        if(!state.connected&&now<nextCheck)return;
        nextCheck=now+.65;
        GCController *controller=GCController.current;
        if(!controller.extendedGamepad){
            for(GCController *option in GCController.controllers)
                if(option.extendedGamepad){controller=option;break;}
        }
        auto device=controller.extendedGamepad;
        if(controller!=last){state={};last=controller;}
        if(!device){state={};return;}
        unsigned bits=0;
        auto add=[&](GCControllerButtonInput* key,Pad::Button button){
            if(key.isPressed)bits|=button;
        };
        add(device.buttonA,Pad::Jump);add(device.buttonB,Pad::Ability);
        add(device.buttonX,Pad::Chomp);add(device.buttonY,Pad::Launch);
        add(device.rightTrigger,Pad::Chomp);add(device.leftTrigger,Pad::Clamp);
        add(device.leftShoulder,Pad::Dash);add(device.rightShoulder,Pad::Face);
        add(device.leftThumbstickButton,Pad::Signal);add(device.rightThumbstickButton,Pad::Reset);
        add(device.buttonMenu,Pad::Pause);add(device.buttonOptions,Pad::Pause);
        add(device.dpad.right,Pad::East);add(device.dpad.left,Pad::West);
        add(device.dpad.down,Pad::South);add(device.dpad.up,Pad::North);
        auto stick=[](GCControllerDirectionPad *d){return v(d.xAxis.value,d.yAxis.value);};
        state.poll(stick(device.leftThumbstick),stick(device.rightThumbstick),bits,true);
    }
};
inline void combine(Input& pad,const Pad& stick,bool& chomp){
    if(!stick.connected)return;
    if(!pad.x)pad.x=stick.move.x;
    if(!pad.y)pad.y=stick.move.y;
    if(!pad.turn)pad.turn=stick.view.x;
    if(!pad.look)pad.look=stick.view.y;
    chomp|=stick.pressed(Pad::Chomp);
    pad.jump|=stick.pressed(Pad::Jump);
    pad.sprint|=stick.pressed(Pad::Dash);
    pad.faceCamera|=stick.pressed(Pad::Face);
    pad.grip|=stick.pressed(Pad::Clamp);
    pad.align|=stick.once(Pad::Reset);
    pad.honk|=stick.once(Pad::Ability);
    pad.fizzShot|=stick.once(Pad::Launch);
}
}
