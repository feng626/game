#import "Overlay.hpp"
#include "Specimen.hpp"
#include "../Game/WorkshopGuide.hpp"
#include "../Game/SlopeGuide.hpp"
#include "../Game/MarketGuide.hpp"
#include "../Game/HillHorn.hpp"
#include <cstring>
// NSRect is a CGRect, naturally expressed with four coordinates.
#pragma clang diagnostic ignored "-Wmissing-braces"
namespace {
using namespace alley;
NSColor *ink(unsigned c,CGFloat a=1){
    return [NSColor colorWithSRGBRed:((c>>16)&255)/255. green:((c>>8)&255)/255. blue:(c&255)/255. alpha:a];
}
NSFont *font(CGFloat sz,CGFloat weight=NSFontWeightMedium){
    return [NSFont systemFontOfSize:sz weight:weight];
}
void panel(NSRect rect,CGFloat rad,NSColor *fill,NSColor *line=nil,CGFloat sw=1){
    auto p=[NSBezierPath bezierPathWithRoundedRect:rect xRadius:rad yRadius:rad];
    if(fill){[fill setFill];[p fill];}
    if(line){[line setStroke];p.lineWidth=sw;[p stroke];}
}
void circle(CGFloat x,CGFloat y,CGFloat r,NSColor *fill,NSColor *line=nil,CGFloat sw=1){
    auto p=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x-r,y-r,2*r,2*r)];
    if(fill){[fill setFill];[p fill];}
    if(line){[line setStroke];p.lineWidth=sw;[p stroke];}
}
void path(std::initializer_list<NSPoint> pts, NSColor* fill,NSColor* stroke=nil,CGFloat width=1){
    NSBezierPath* p=[NSBezierPath bezierPath];bool first=true;
    for(const auto& t:pts){if(first)[p moveToPoint:t];else [p lineToPoint:t];first=false;}
    [p closePath];
    if(fill){[fill setFill];[p fill];}
    if(stroke){[stroke setStroke];p.lineWidth=width;p.lineJoinStyle=NSLineJoinStyleRound;[p stroke];}
}
#include "KeyHints.inc"
CGFloat width(NSString *s,NSFont *f){return [Hints::show(s) sizeWithAttributes:@{NSFontAttributeName:f}].width;}
CGFloat text(NSString *s,CGFloat x,CGFloat y,NSFont *f,NSColor *c,float pivot=0,CGFloat shadow=0){
    s=Hints::show(s);
    NSMutableDictionary *d=[@{NSFontAttributeName:f,NSForegroundColorAttributeName:c} mutableCopy];
    if(shadow>0){
        NSShadow *shade=[NSShadow new];shade.shadowColor=ink(0x140e09,.97);shade.shadowBlurRadius=shadow;shade.shadowOffset=NSMakeSize(.25,-1);d[NSShadowAttributeName]=shade;
    }
    NSSize a=[s sizeWithAttributes:d];
    [s drawAtPoint:NSMakePoint(round(x-a.width*pivot),round(y-a.height*.5)) withAttributes:d];
    return a.width;
}
NSString *str(const char* a){return [NSString stringWithUTF8String:a];}
NSString *fmt(NSString* temp,int value){return [NSString stringWithFormat:temp,value];}
void bolt(CGFloat x,CGFloat y,CGFloat s,NSColor *c){
    path({{x+s*.53,y-s},{x-s*.78,y+s*.12},{x-s*.06,y+s*.12},{x-s*.36,y+s},
          {x+s*.84,y-s*.24},{x+s*.12,y-s*.19}},c);
}
void key(NSString* label,CGFloat x,CGFloat y,CGFloat w,bool reverse=false){
    panel(NSMakeRect(x-w*.5,y-11,w,22),5,reverse?ink(0x3b5753,.63):ink(0xffefcf,.15),ink(0xffeaca,.46),.8);
    CGFloat fit=std::min(12.5,12.5*(w-4.)/std::max(1.,width(label,font(12.5,NSFontWeightSemibold))));
    text(label,x,y,font(fit,NSFontWeightSemibold),ink(0xffefcf),.5);
}
CGFloat unitScale(NSSize size){return std::min(size.width/1060.,size.height/689.);}
constexpr unsigned gold=0xffd579,warm=0xfff4d8,night=0x132b29,red=0xb9442c;
constexpr unsigned sheet=0xffefd0,rule=0xc4ae80,green=0x134e49,mid=0x626c56;
using namespace book;
NSFont *digits(CGFloat s,CGFloat w=NSFontWeightBold){
    return [NSFont monospacedDigitSystemFontOfSize:s weight:w];
}
NSString *measure(float length){
    return length<1?[NSString stringWithFormat:@"%.1f cm",length*100]:[NSString stringWithFormat:@"%.2f m",length];
}
NSString *duration(float t){
    int seconds=std::max(0,int(t));
    if(seconds>=3600)return [NSString stringWithFormat:@"%d:%02d:%02d",seconds/3600,(seconds/60)%60,seconds%60];
    return [NSString stringWithFormat:@"%02d:%02d",seconds/60,seconds%60];
}
void segment(CGFloat x,CGFloat y,CGFloat w,CGFloat h,NSColor* color,CGFloat size){
    auto p=[NSBezierPath bezierPath];[p moveToPoint:{x,y}];[p lineToPoint:{x+w,y+h}];
    p.lineWidth=size;[color setStroke];[p stroke];
}
void drawPortrait(HUDView *ui,int number,NSRect r,CGFloat alpha=1){
    if(number<0||number>=int(ui.portraits.count))return;
    [ui.portraits[number] drawInRect:r fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:alpha respectFlipped:YES hints:nil];
}
void bookButton(HUDView *ui,int a,NSString *s,NSRect r,int style=0,CGFloat size=14.8){
    bool hot=ui.hover==a;
    NSColor *bg=style==1?ink(hot?0xce5135:red):style==2?ink(hot?0x316d63:green):style==3?ink(hot?warm:gold):ink(hot?0xf0d8a0:0xf8e6bf);
    panel(r,7,bg,style==0?ink(rule):nil,1);
    text(s,NSMidX(r),NSMidY(r)-.25,font(size,NSFontWeightSemibold),ink(style==1||style==2?warm:green),.5);
    [ui hot:a rect:r];
}
void stampMark(CGFloat x,CGFloat y,CGFloat r,NSString *word,unsigned col=red){
    [NSGraphicsContext saveGraphicsState];
    auto transform=[NSAffineTransform transform];[transform translateXBy:x yBy:y];[transform rotateByDegrees:-13];[transform concat];
    circle(0,0,r,nil,ink(col,.94),r*.061);
    circle(0,0,r*.862,nil,ink(col,.75),r*.025);
    text(word,0,-.5,font(r*.625,NSFontWeightHeavy),ink(col),.5);
    for(int d:{-1,1}){
        CGFloat y=r*.519*d;
        segment(-r*.466,y,r*.932,0,ink(col),r*.046);
        circle(0,r*.708*d,r*.055,ink(col));
    }
    [NSGraphicsContext restoreGraphicsState];
}
void progressLine(CGFloat x,CGFloat y,CGFloat l,CGFloat h,float f,unsigned fg,NSColor* bg){
    panel({x,y,l,h},h*.5,bg);
    if(f>0)panel({x,y,std::max(h,l*clamp(f)),h},h*.5,ink(fg));
}
const char* challengeText[][2]={
    {"第一道门","从修理铺上街"},{"钥匙串","找齐 3 把铜钥匙"},{"满地是橘","打破两筐橘子"},
    {"末班车","追上并吃掉 07 路"},{"回头一口","吞下自己的修理铺"},{"停不下来","连续吃下 30 件物品"},
    {"登高望远","收集钟楼和望江阁"},{"百舸争流","收集龙舟和远航号"},{"拆迁队","吞下 50 栋建筑"},
    {"一口过江","吞下江桥主拱"},{"千口之旅","吃下 1,000 件物品"},{"熟门熟路","解锁 24 种变身"},
    {"峡口听潮","沿蓝色航标驶出江峡"},{"游园三宝","集齐火车、缆车和木马"},{"转到天上","吃掉环江摩天轮"},
    {"第一次离水","驾驶飞行形态升空"},{"一路穿云","穿越全部三道金环"},{"云端访客","吞下云上天宫"},
    {"鲸背上的城","成为驮城云鲸"},{"旧物新生","集齐 12 件老物件"},{"夜市收摊","集齐 12 种夜市形态"},
    {"海上奇遇","集齐 12 种海上形态"},{"飞行家","集齐 12 种飞行形态"},{"百变老街","集齐全部 108 种变身"},
    {"发条醒了","变成第一只发条玩具"},{"玩具工坊","找齐任意 4 只发条玩具"},{"鸣锣开道","拿到醒狮小火车"},
    {"一柜珍藏","集齐全部 12 只发条玩具"},{"一口花蜜","收集采蜜小飞机和打滚蜜橘"},{"茶田小径","咬掉 18 段茶篱"},
    {"三水归池","咬开三道风车闸"},{"花开山坡","拿到百花孔雀"},{"满园春色","集齐全部 12 种橘园形态"},
    {"夜游江桥","在江上点亮一盏鲤鱼灯"},{"灯火通明","点亮江上全部七盏灯"},{"筷子停不下","一趟旅程吃下 1,500 件"}
};
static_assert(std::size(challengeText)==stampCount);
NSString *pinLabel(const Game& g,int i){
    if(i<0)return @"主线指引";
    auto& s=g.scene->sites[i];
    if(g.gone(i))return @"已吞下";
    if(windup(s.kind)&&!g.brokenShop()){
        if(!g.atShop())return @"回修理铺";
        if(s.base.y<backWall&&!g.inYard())return @"去后柜下面的天井";
        if(s.kind==K::LionTrain&&!g.parade())return @"先撞倒积木";
        if(s.base.y>backWall&&g.inYard())return @"返回修理铺";
    }
    if(!g.isBus()&&!windup(s.kind))return @"先吃玩具公交";
    if(!g.eligible(i)){
        if(s.kind==K::BucketWheel&&g.irrigation()<3)return @"先开三道风车闸";
        if(s.kind==K::Peafowl&&!g.has(Body::BucketWheel))return @"先吞大筒车";
        if(s.beyond()&&g.win<0)return @"先吞江桥";
        if(s.kind==K::Ferris)return @"先集齐游园三宝";
        if(s.kind==K::Seaplane)return @"先吃摩天轮";
        if(!garden(s.kind)&&!windup(s.kind)&&s.kind>=K::Chopper&&!g.has(Body::Seaplane))return @"先吃水上机";
        if(s.kind==K::Palace&&g.rings<3)return @"先穿三道金环";
        if(s.kind==K::SkyWhale&&!g.has(Body::Palace))return @"先吃天宫";
        if(s.base.z>waterZ+23&&s.beyond()&&!g.sky())return @"请先起飞";
        if(s.kind==K::Workshop)return @"先吃 07 路";
        if(s.kind==K::Clock)return @"先吃修理铺";
        if(s.kind==K::Liner)return @"先吃小火轮";
        if(s.kind==K::Launch)return @"先吃钟楼";
        if(s.kind==K::Arch)return @"先吃远航号";
        if(s.kind==K::Fence)return @"先吃 8 个橘子";
        if(s.kind==K::Fan)return @"回修理铺";
        return @"先到集市";
    }
    if(!g.available(i))return [NSString stringWithFormat:@"需 %@",measure(s.need())];
    return @"现在能吃";
}
#include "PhotoFrame.inc"
#include "Trials.inc"
#include "Blueprint.inc"
#include "ControlPanel.inc"
#include "Tickets.inc"
#include "LineHUD.inc"
#include "Journal.inc"
#include "Compass.inc"
#include "DisplayCase.inc"
}
@implementation HUDView
-(BOOL)isFlipped{return YES;}
-(BOOL)isOpaque{return NO;}
-(NSView*)hitTest:(NSPoint)pt{return nil;}
-(void)loadPortraits:(NSString*)directory{
    NSMutableArray* images=[NSMutableArray new];
    for(int i=0;i<alley::bodyCount;i++){
        NSString* file=[directory stringByAppendingPathComponent:fmt(@"Album/%02d.png",i)];
        NSImage *image=[[NSImage alloc]initWithContentsOfFile:file];
        if(!image)image=[[NSImage alloc]initWithSize:NSMakeSize(1,1)];
        [images addObject:image];
    }
    self.portraits=images;
    NSMutableArray* scenes=[NSMutableArray new];
    for(int i=0;i<CourseCount;i++){
        NSString* file=[directory stringByAppendingPathComponent:fmt(@"Starts/%d.png",i)];
        NSImage* image=[[NSImage alloc]initWithContentsOfFile:file];
        if(!image)image=[[NSImage alloc]initWithSize:NSMakeSize(1,1)];
        [scenes addObject:image];
    }
    self.places=scenes;
}
-(void)hot:(int)action rect:(NSRect)r{areas.push_back({r,action});}
-(CGFloat)interfaceScale{
    auto s=self.bounds.size;
    CGFloat zoom=self.controls?self.controls->factor(desk::Zoom):1.;
    // Keep the journal and action coordinates in a common safe rectangle.
    CGFloat limit=self.paused?std::min(s.width/1012.,s.height/627.):std::min(s.width/912.,s.height/577.);
    return std::min(limit,unitScale(s)*zoom);
}
-(int)actionAt:(NSPoint)windowPoint{
    CGFloat k=[self interfaceScale];if(k<=0)return -1;
    NSPoint p=[self convertPoint:windowPoint fromView:nil];
    p.x/=k;p.y/=k;
    if(self.paused&&!self.displayCase){
        p.x-=self.bounds.size.width/k*.5-500;
        p.y-=self.bounds.size.height/k*.5-307;
    }
    for(auto i=areas.rbegin();i!=areas.rend();i++)
        if(NSPointInRect(p,i->rect))return i->id;
    return -1;
}
-(void)drawRect:(NSRect)dirty{
    if(!self.game)return;
    CGFloat k=[self interfaceScale];
    if(k<=0)return;
    CGFloat w=self.bounds.size.width/k,h=self.bounds.size.height/k;
    [NSGraphicsContext saveGraphicsState];
    auto *scale=[NSAffineTransform transform];[scale scaleBy:k];[scale concat];
    areas.clear();
    if(self.displayCase){displayCaseHUD(w,h,self,*self.game);}
    else if(self.paused){
        panel(NSMakeRect(0,0,w,h),0,ink(0x130f08,.56));
        auto *offset=[NSAffineTransform transform];[offset translateXBy:w*.5-500 yBy:h*.5-307];[offset concat];
        journal(self,*self.game);
    }else if(self.photo)photoFrame(w,h,self);
    else if(self.game->circuit.onboard)lineHUD(w,h,self,*self.game);
    else {
        Hints context(self.controls);
        fieldHUD(w,h,self,*self.game);
    }
    if(self.cursorReleased&&!self.paused&&!self.clean&&!self.photo&&!self.displayCase){
        panel({w*.5-119,h-28,238,24},10,ink(night,.88),ink(warm,.28));
        text(@"鼠标已释放    ·    按 Tab 或点画面恢复",w*.5,h-16,font(12.6,NSFontWeightSemibold),ink(warm),.5);
    }
    [NSGraphicsContext restoreGraphicsState];
}
@end
