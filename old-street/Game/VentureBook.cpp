#include "Venture.hpp"
namespace alley::venture {
namespace {
using S=Substance;
constexpr V cm(int x,int y,int z){return V{x*.01f,y*.01f,z*.01f};}
constexpr Type book[]={
    {"椰香薄饼",S::Crumb,cm(18,18,3),1,1,0.15f,0xd69345}, // Cookie
    {"蜂蜜发糕",S::Crumb,cm(24,22,13),2,1,0.22f,0xf4b655}, // Cake
    {"蜜桃",S::Fruit,cm(18,17,17),3,1,0.17f,0xdb7051,true}, // Peach
    {"青皮橘",S::Fruit,cm(16,16,15),3,1,0.15f,0xe99324,true}, // Orange
    {"梨子",S::Fruit,cm(16,16,21),3,1,0.2f,0xc8c853,true}, // Pear
    {"玻璃糖罐",S::Glass,cm(21,21,25),6,2,0.27f,0xc6402d}, // Jam
    {"搪瓷茶缸",S::Porcelain,cm(21,16,18),4,1,0.21f,0xdbe8d9}, // Mug
    {"铁煎锅",S::Steel,cm(36,61,9),9,2,0.39f,0x393f44}, // Pan
    {"铜水壶",S::Steel,cm(34,27,34),9,2,0.42f,0xb47835}, // Kettle
    {"花皮瓜",S::Fruit,cm(38,44,37),8,2,0.34f,0x248454,true}, // Melon
    {"炖锅",S::Porcelain,cm(41,33,22),10,2,0.36f,0xc15437}, // Pot
    {"汽水瓶",S::Glass,cm(14,14,37),5,2,0.21f,0x4c9283}, // Bottle
    {"鲜奶瓶",S::Glass,cm(15,15,32),5,2,0.19f,0xf3e9cd}, // Milk
    {"豌豆罐",S::Steel,cm(17,17,23),4,1,0.23f,0xb34c33}, // Can
    {"桃汁盒",S::Paper,cm(16,13,26),3,1,0.14f,0xffaf3f}, // Juice
    {"糖果匣",S::Paper,cm(26,17,16),2,1,0.19f,0x4c9889}, // Box
    {"燕麦片",S::Paper,cm(24,12,36),3,1,0.23f,0xc75d3e}, // Cereal
    {"方孔钱",S::Steel,cm(13,13,3),2,1,0.1f,0xe8b353}, // Coin
    {"车站星章",S::Steel,cm(31,12,31),4,1,0.01f,0xf8bc45}, // Star
    {"扭蛋",S::Rubber,cm(21,21,21),3,1,0.13f,0xe7733a,true}, // Capsule
    {"课间铃",S::Steel,cm(30,30,28),7,2,0.28f,0xcb9343}, // Bell
    {"玩具轮胎",S::Rubber,cm(15,36,36),6,2,0.22f,0x344841}, // Wheel
    {"发条赛车",S::Steel,cm(32,51,24),9,2,0.38f,0xd84c35}, // Car
    {"小火车头",S::Steel,cm(44,83,62),20,3,0.56f,0x307c67}, // Engine
    {"小车厢",S::Wood,cm(42,73,43),10,2,0.38f,0x9a4329}, // Wagon
    {"小布熊",S::Cloth,cm(38,28,48),4,2,0.27f,0xbb7b40}, // Teddy
    {"点数积木",S::Wood,cm(23,23,23),7,1,0.17f,0xf9e1b4}, // Die
    {"彩漆积木",S::Wood,cm(35,25,19),5,1,0.21f,0xda5841}, // Brick
    {"小队旗",S::Cloth,cm(29,5,23),1,1,0.14f,0xc43c30}, // Flag
    {"纸飞机",S::Paper,cm(27,36,7),1,1,0.08f,0xf7d89a}, // Paper
    {"橙皮篮球",S::Rubber,cm(34,34,34),6,1,0.18f,0xd16b31,true}, // RubberBall
    {"篮筐",S::Steel,cm(66,67,20),13,2,0.36f,0xcc4a2b}, // Hoop
    {"长木尺",S::Wood,cm(65,8,3),3,2,0.26f,0xcea362}, // Ruler
    {"彩页课本",S::Paper,cm(30,39,6),4,1,0.21f,0x2d837b}, // Book
    {"粉笔盒",S::Paper,cm(20,11,14),3,1,0.19f,0xf0bf47}, // Chalk
    {"旧书包",S::Cloth,cm(38,23,43),6,2,0.24f,0x456f8a}, // Case
    {"一摞练习本",S::Paper,cm(30,39,21),7,2,0.25f,0xaac1b0}, // Stack
    {"课桌",S::Wood,cm(102,64,72),31,3,0.63f,0x995e31}, // Desk
    {"砧木台面",S::Wood,cm(201,91,12),34,4,0.54f,0xc78d50}, // Top
    {"桌脚",S::Wood,cm(13,13,69),5,2,0.14f,0x925637}, // Leg
    {"杂货架",S::Wood,cm(151,58,152),37,4,0.52f,0x41867b}, // Shelf
    {"立柱",S::Wood,cm(15,16,129),9,2,0.19f,0x90663c}, // Pillar
    {"红闸门",S::Steel,cm(172,14,117),36,4,0.63f,0xb7422a}, // Gate
    {"格子柜",S::Wood,cm(95,50,145),28,4,0.61f,0x648481}, // Locker
    {"暗格",S::Wood,cm(77,51,40),13,2,0.33f,0xac754a}, // Drawer
    {"旧冰箱",S::Steel,cm(92,83,157),44,4,0.62f,0xf0dba9}, // Fridge
    {"水龙头",S::Steel,cm(34,37,52),9,2,0.25f,0xae8a52}, // Tap
    {"铸铁水管",S::Steel,cm(36,123,36),14,3,0.38f,0x347c76}, // Tube
    {"铜芯线",S::Rope,cm(7,7,110),2,2,0.11f,0x613f28}, // Wire
    {"铜线圈",S::Steel,cm(43,43,49),13,2,0.37f,0xb96c39}, // Coil
    {"齿轮",S::Steel,cm(68,18,68),17,3,0.4f,0x9f733c}, // Gear
    {"传送带",S::Rubber,cm(123,356,42),52,5,0.89f,0x34444b}, // Belt
    {"工字钢",S::Steel,cm(224,26,28),29,4,0.54f,0x9a4b3d}, // Beam
    {"红铁桶",S::Steel,cm(47,47,78),16,2,0.34f,0xb7422a}, // Drum
    {"起重钩",S::Steel,cm(42,22,56),15,2,0.41f,0xf9ad30}, // Hook
    {"配重石",S::Rock,cm(97,83,91),70,4,0.63f,0x777771}, // Stone
    {"脚手板",S::Wood,cm(204,41,11),13,3,0.31f,0xbc8343}, // Plank
    {"木撑杆",S::Wood,cm(16,16,182),11,2,0.23f,0xbc7535}, // Strut
    {"铸铁灯柱",S::Steel,cm(41,41,178),15,3,0.38f,0x2c625e}, // Lamp
    {"漏气球",S::Rubber,cm(35,35,41),1,1,0.17f,0xda5b45,true}, // Balloon
    {"路锥",S::Rubber,cm(34,34,51),5,1,0.15f,0xdb5934}, // Traffic
    {"道岔信号",S::Steel,cm(37,34,133),10,2,0.33f,0x315c4e}, // Signal
    {"枕木",S::Wood,cm(142,18,14),12,2,0.35f,0x825737}, // Tie
    {"轨道",S::Steel,cm(14,186,16),26,3,0.42f,0x868481}, // Rail
    {"田间拖拉机",S::Steel,cm(91,152,95),49,4,0.73f,0xb3321c}, // Tractor
    {"竹篓",S::Cloth,cm(51,51,44),10,2,0.28f,0xce9453}, // Bushel
    {"甜玉米",S::Fruit,cm(19,17,43),4,1,0.19f,0xf0b22c}, // Corn
    {"草垛",S::Cloth,cm(86,52,53),12,2,0.32f,0xd29e42}, // Hay
    {"红萝卜",S::Fruit,cm(23,22,34),3,1,0.17f,0xb73c38}, // Beet
    {"板条箱",S::Wood,cm(67,49,54),15,2,0.39f,0xa86431}, // Crate
    {"铆钉水箱",S::Steel,cm(134,118,139),46,4,0.49f,0x3c8997}, // Tank
    {"井盖",S::Steel,cm(81,81,11),21,3,0.38f,0x445f63}, // Lid
    {"红阀门",S::Steel,cm(56,24,56),12,2,0.28f,0xd64b38}, // Valve
    {"石桥面",S::Rock,cm(269,91,24),64,5,0.66f,0xb58558}, // Bridge
    {"救生圈",S::Rubber,cm(55,55,16),6,1,0.17f,0xdb5732}, // Float
    {"扇珊瑚",S::Rock,cm(56,22,62),10,2,0.34f,0xdd6d5c}, // SeaFan
    {"蚌壳",S::Porcelain,cm(44,33,24),9,2,0.23f,0xb69776}, // Shell
    {"月光珠",S::Glass,cm(18,18,18),3,1,0.1f,0xb8e6e7,true}, // Pearl
    {"水下石柱",S::Rock,cm(51,51,142),33,4,0.51f,0x71a299}, // Ancient
    {"沉船桅杆",S::Wood,cm(13,14,207),19,3,0.37f,0x98592d}, // Mast
    {"橡木酒桶",S::Wood,cm(49,49,73),16,3,0.33f,0x946132}, // Barrel
    {"船长铜箱",S::Wood,cm(82,59,64),24,3,0.36f,0x81502b}, // Treasure
    {"船锚",S::Steel,cm(91,23,101),33,4,0.67f,0x425657}, // Anchor
    {"海星",S::Rubber,cm(36,39,9),3,1,0.16f,0xe76c3a}, // Starfish
    {"玻璃浮标",S::Glass,cm(29,29,29),4,2,0.23f,0x4bb4b2,true}, // FloatGlass
    {"弹簧沙发",S::Cloth,cm(153,78,88),32,4,0.58f,0x247466}, // Sofa
    {"蓝燕车徽",S::Steel,cm(19,12,6),2,1,0.11f,0x20658e}, // SwiftPin
};
static_assert(std::size(book)==kinds);
}
const Type& type(Part part){return book[int(part)];}
const char* name(int n){
    constexpr const char* names[]={"铜壶厨房","橘子超市","风车玩具店","榕树小学","水轮机厂","跨江工地","云雀车站","河湾农场","地下泵房","沉船花园"};
    return names[std::clamp(n,0,stations-1)];
}
const char* mission(int n){
    constexpr const char* tasks[]={"咬断桌脚，放滚糖罐","推倒一排货架","咬开气球结，放出小火车","把球送到课间铃","让传送带的铁桶撞开闸门","咬断吊索，放下配重","扯开车厢，让出信号灯","放水，把熟瓜冲出篱笆","扳开红阀门，冲破井盖","拆开桅杆，找到船长的箱子"};
    return tasks[std::clamp(n,0,stations-1)];
}
const char* detail(int n){
    constexpr const char* tips[]={"抽屉里藏着硬币。拉倒桌脚，滚下来的糖罐能撞铃。","冲向第一排的底脚，或者咬住上沿往外扯。","扯断气球底下的绳，火车会带着扭蛋撞向积木。","碰一下篮球，再按夹持，朝着红底的铃甩开。","咬断铜芯线会让传送带停转。也能自己推桶。","让配重砸中桥面，也能从下面拆支撑。","从车尾开始咬，或者用夹持扯开车钩。","水箱流出的水能推动瓜果。草垛后面有好东西。","水压会推开井盖。走进水流跳得更高。","向前游，按住跳跃上浮，松开下潜。珍珠藏在蚌里。"};
    return tips[std::clamp(n,0,stations-1)];
}
Body lineForm(int n){
    constexpr Body forms[]={Body::Case,Body::Fan,Body::WindMouse,Body::Hopper,Body::Magnet,Body::Forklift,Body::Loco,Body::Tractor,Body::Firetruck,Body::Submarine};
    return forms[std::clamp(n,0,stations-1)];
}
const char* modeName(Rule r){
    constexpr const char* titles[]={"十站环线","随心吞","小不点","越吃越小","末班车","随机委托","回程暗线","形态试炼","百秒巡街","灯市新程"};
    static_assert(std::size(titles)==rules);
    return titles[std::clamp(int(r),0,rules-1)];
}
const char* title(Rule r){
    constexpr const char* goals[]={"串起十站机关，找到金色星章。","所有形态、所有尺寸都能直接试。","保持小体型，用机关打开大件。","从大块头吃回口袋大小。","两分钟内让尽可能多的机关转起来。","按票面的目标完成本地委托。","改变布置，循着隐藏通道回到老街。","按当前形态的特长完成专属试炼。","回到整座老街，100 秒内掀开尽量多的井盖。","夜市开张了。拆开十处藏宝楼，找到灯下的暗道。"};
    static_assert(std::size(goals)==rules);
    return goals[std::clamp(int(r),0,rules-1)];
}
}
