#pragma once
#include "Town.hpp"
#include <array>

namespace alley::worldPower {
struct Art {
    int ice=-1,jet=-1,cable=-1,cuff=-1,tip=-1,crest=-1,curl=-1;
};
// Temporary B actions in the main street only. A target is an index into
// the original town, never another edible copy or a pointer into a pool.
enum class Move : uint8_t {
    None, Wind, Magnet, Vacuum, Shear, Bore, Frost, Hose, Hoist, Train,
    Wake, Steam, Chime, Ram, Flash, Lift, Drop, Pulse
};
// A few tools have a dedicated mechanism even though the form shares a
// movement trick with another page of the collection. Movement is retained.
constexpr Move action(Body b){
    switch(b){
        case Body::Case:case Body::Toy:case Body::Count:return Move::None;
        case Body::Fan:case Body::Pinwheel:case Body::Chopper:
        case Body::SailCart:case Body::WindMouse:case Body::Peafowl:return Move::Wind;
        case Body::Magnet:return Move::Magnet;
        case Body::Workshop:case Body::Robot:case Body::MixerCar:
        case Body::Roller:case Body::Lion:return Move::Bore;
        case Body::Popsicle:return Move::Frost;
        case Body::Firetruck:case Body::Sprinkler:return Move::Hose;
        case Body::Forklift:case Body::Cable:return Move::Hoist;
        case Body::Tram:case Body::Loco:case Body::LionTrain:case Body::SkyTrain:return Move::Train;
        case Body::Launch:case Body::Dragon:case Body::Liner:case Body::ClipperShip:
        case Body::Swan:case Body::Paddle:case Body::Orca:case Body::Turtle:return Move::Wake;
        case Body::Teapot:return Move::Steam;
        case Body::Clock:return Move::Chime;
        case Body::Rocket:case Body::Mono:case Body::Post:case Body::Scoot:return Move::Ram;
        case Body::Beacon:return Move::Flash;
        case Body::Lantern:case Body::Pavilion:return Move::Lift;
        case Body::Melon:return Move::Drop;
        case Body::Cart:return Move::Vacuum;
        case Body::Coach:case Body::Arch:return Move::Pulse;
        default:break;
    }
    switch(power(b).trick){
        case Trick::Suction:return Move::Vacuum;
        case Trick::Slice:return Move::Shear;
        case Trick::Freeze:return Move::Frost;
        case Trick::Steam:return Move::Steam;
        case Trick::Chorus:return Move::Chime;
        case Trick::Rush:case Trick::Flight:return Move::Ram;
        case Trick::Flash:return Move::Flash;
        case Trick::Loft:return Move::Lift;
        case Trick::Bounce:return Move::Drop;
        default:return Move::Pulse;
    }
}
constexpr const char* verb(Body b){
    constexpr const char* words[]={"范围吞咬","吹风回吸","磁力牵引","聚拢散物","剪断架线","连钻三下",
        "冰封车船","喷水冲开","吊起散块","串起车队","推浪拍岸","蒸汽升腾","钟声三响","冲刺连撞",
        "扫亮前方","腾空卷起","弹起震地","震开硬物"};
    static_assert(std::size(words)==int(Move::Pulse)+1);
    return words[int(action(b))];
}
constexpr const char* hint(Body b){
    switch(action(b)){
        case Move::Wind:return "B 行进吹散果叶，停下往回吸";
        case Move::Magnet:return "B 吸住金属，靠近再咬";
        case Move::Vacuum:return "B 聚拢散物，近嘴吞入";
        case Move::Shear:return b==Body::TeaRow?"B 横剪枝叶，切断架线":"B 对准杆顶剪线，近处切开";
        case Move::Bore:return "B 对准一面墙，连钻三下";
        case Move::Frost:return "B 冻住这一片，绕到车船侧面";
        case Move::Hose:return b==Body::Sprinkler?"B 旋转喷水，冲开脚边果子":"B 水柱推开前方杂物";
        case Move::Hoist:return "B 吊起散块，转身甩出";
        case Move::Train:return "B 连挂邻车，带到嘴边";
        case Move::Wake:return b==Body::Dragon||b==Body::Orca||b==Body::ClipperShip?"B 破浪前冲，浪尖拍岸":"B 朝两舷推浪，拍开岸上杂物";
        case Move::Steam:return "B 蒸汽升腾，掀开身边碎物";
        case Move::Chime:return "B 连响三声，逐圈震开";
        case Move::Ram:return flightForm(b)?"B 飞行俯冲，沿途撞开":"B 冲刺，沿途连撞";
        case Move::Flash:return "B 扫亮前方，快速回充";
        case Move::Lift:return "B 腾空卷起碎屑";
        case Move::Drop:return "B 弹起，落地再震一次";
        case Move::Pulse:return "B 震开周围硬物";
        default:return nullptr;
    }
}
struct Target {
    int id=-1;
    V point=O;
    V start=O;
    float distance=0;
    bool held=false;
};
// Do not reserve a jaw hook or keep a pointer to a block. Both rubble pools
// may compact, split blocks, or be claimed by J while the boom is turning.
struct Load {
    int site=-1,piece=-1;
    V local=O,point=O;
    float birth=-1,radius=0;
    bool spall=false;
};
struct State {
    static constexpr int capacity=12;
    Move move=Move::None;
    Body owner=Body::Case;
    float birth=-100,changed=-100,duration=0,reach=0,length=0,next=0;
    V origin=O,axis=Y;
    bool braking=false,carrying=false,seeking=false;
    int count=0,beat=0;
    Load load;
    std::array<Target,capacity> slots{};
};
} // namespace alley::worldPower
