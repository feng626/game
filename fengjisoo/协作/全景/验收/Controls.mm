#include "Track.hpp"
#include "../../../MacPlayer/SystemLoad.hpp"
#include "../../../MacPlayer/PanelKit.hpp"
#include "../../../MacPlayer/PassShelf.hpp"
#include "../../../MacPlayer/Atlas.hpp"
#include <memory>
using namespace run;
#include "../../../MacPlayer/KeyHints.inc"

static void padTests(){
    using D=desk::Pad;
    D d;
    unsigned all=D::Chomp|D::Ability|D::Jump|D::Clamp|D::Face|D::Dash|D::Reset|D::Launch;
    d.poll(O,O,all,true);
    require(d.down==0&&d.edge==0,"ignore held controls on pairing");
    d.poll(v(.07,.09),v(.12,-.06),0,true);
    require(len2(d.move)==0&&len2(d.view)==0,"dead zone");
    d.poll(-X,Y,all,true);
    Input in;bool bite=false;
    desk::combine(in,d,bite);
    require(in.x==-1&&in.look==1&&bite&&in.jump&&in.sprint&&in.faceCamera&&in.grip&&
            in.align&&in.honk&&in.fizzShot,"all pad actions");
    d.edge=0;
    d.poll(X,X,all,true);
    in={};in.x=-.4f;in.look=-1;
    desk::combine(in,d,bite);
    require(in.x==-.4f&&in.look==-1&&in.turn==1&&!in.align&&!in.honk&&in.jump,"edge suppression");
    d.clear();d.poll(O,O,all,true);
    require(!d.edge&&!d.down,"resume with buttons held");
    d.poll(X,Y,all,false);
    require(!d.connected&&!d.edge&&!d.down&&!len2(d.move)&&!len2(d.view),"disconnect clears joystick");
    for(int x=-100;x<=100;x++)for(int y=-100;y<=100;y++){
        d.poll(v(x*.01f,y*.01f),v(-y*.01f,x*.01f),0,true);
        require(valid(d.move)&&valid(d.view)&&len2(d.move)<=1.00001f&&len2(d.view)<=1.00001f,"stick unit limit");
    }
}
static void mapping(){
    desk::Preferences defaults;
    for(int k=0;k<128;k++)for(int i=0;i<desk::entries;i++){
        desk::Preferences one;
        bool used=one.assign(i,k);require(used==(desk::label(k)!=nullptr),"configurable controls",k);
        require(one.valid()&&(!used||one.logical(k)==desk::scan[i]),"physical to action");
        for(int j=0;j<desk::entries;j++)require(one.logical(one.keys[j])==desk::scan[j],"unique bindings",j);
    }
    desk::Preferences cfg;cfg.assign(5,38);cfg.assign(11,49);cfg.assign(0,24);
    require([Hints::show(@"K 别漏掉 J。空格 / 回车 / W / WASD / KNOT",&cfg)
             isEqualToString:@"J 别漏掉 K。↵ / ␣ / + / WASD / KNOT"],"atomic hint remap");
    for(int j=0;j<desk::Rows;j++){
        cfg.change(j,-1000);require(cfg.values[j]==desk::options[j].lo,"lower bound");
        cfg.change(j,1000);require(cfg.values[j]==desk::options[j].hi,"upper bound");
    }
    NSArray *settings=desk::encode(cfg);
    auto back=desk::decode(settings);
    require(back.valid()&&back.logical(38)==40&&back.values[desk::Zoom]==120,"decode controls");
    for(id bad in @[@30.5,@"30",@(-1),@(INFINITY),@(NAN),@4294967326ULL]){
        NSMutableArray* invalid=[settings mutableCopy];invalid[0]=bad;
        auto reset=desk::decode(invalid);
        require(reset.valid()&&reset.logical(38)==38&&reset.values[0]==100,"invalid controls discarded");
    }
    NSMutableArray* duplicates=[settings mutableCopy];duplicates[desk::Rows]=duplicates[desk::Rows+1];
    require(desk::decode(duplicates).logical(38)==defaults.logical(38),"duplicate keys discarded");
}
static void food(const Scene& map){
    using namespace passes;
    Record book;
    require(book.valid(),"empty record");
    for(int k=0;k<passes::entries;k++)if(k%3)book.items[k]=k+1;
    for(int k=0;k<bodyCount;k+=2)book.emblems[k]=k+110;
    book.medals=3571;book.places=970;book.dishes=1;book.high[2]=500;
    auto* encoded=passes::encode(book);
    Record copy;
    require(passes::decode(copy,encoded)&&copy==book&&copy.valid(),"travel stamps round trip");
    for(id bad in @[@30.5,@"30",@(-1),@(INFINITY),@(NAN),@4294967326ULL]){
        NSMutableArray* invalid=[encoded mutableCopy];invalid[9]=bad;
        require(!passes::decode(copy,invalid)&&copy==book,"corrupt number");
    }
    NSMutableArray* shortOne=[encoded mutableCopy];[shortOne removeLastObject];
    require(!passes::decode(copy,shortOne)&&copy==book,"truncated book");
    NSMutableArray* wrong=[encoded mutableCopy];wrong[0]=@7;
    require(!passes::decode(copy,wrong)&&copy==book,"unknown version");
    {
        NSMutableArray* prior=[encoded mutableCopy];prior[0]=@1;
        constexpr int end=passes::shops+int(venture::Part::Sofa);
        [prior removeObjectsInRange:NSMakeRange(1+end,passes::entries-end)];
        Record old,expected=book;
        for(int i=end;i<passes::entries;i++)expected.items[i]=0;
        require(passes::decode(old,prior)&&old==expected,"legacy index and unchanged seals");
        [prior removeLastObject];
        require(!passes::decode(old,prior)&&old==expected,"truncated old book");
    }
    Index index;
    for(int category=0;category<5;category++){
        int num[3]{};
        for(int filter=0;filter<3;filter++){
            index.group=category;index.filter=filter;index.page=0;
            index.list(book);num[filter]=index.total;
            for(int i=0;i<index.pages();i++){
                require(index.total==0||index.at(index.page*perPage)==index.chosen||i==0,"catalog focus");
                index.next(1);
            }
            require(index.page==0,"wrap pages");
        }
        require(num[0]==num[1]+num[2]&&num[0]>0,"catalog filter partition",category);
    }
    auto g=std::make_unique<Game>(map);
    int sizes[Filters]{};
    for(int f=0;f<Filters;f++){
        ModelList list(*g,f,&book);sizes[f]=list.count;
        if(list.count)require(list.at(-1)==list.ids[list.count-1]&&list.at(list.count)==list.at(0),"wrap models");
        for(int i=0;i<list.count;i++)require(list.row(list.at(i))==i,"model row");
    }
    require(sizes[All]==bodyCount&&sizes[Unlocked]+sizes[Missing]==bodyCount&&
            sizes[Certified]+sizes[New]==bodyCount&&sizes[Certified]==book.seals(),"body partition");
    Pass a,b;
    a.seed(2);b.seed(2);
    int mask=0;
    for(int i=0;i<4096;i++){
        a.reroll(true);b.reroll(true);
        auto r=a.pick();
        require(r.seed==b.ticket.seed&&r.shape==b.ticket.shape&&r.start==b.ticket.start&&
                unsigned(r.shape)<bodyCount&&unsigned(r.start)<10,"random ticket determinism");
        mask|=1<<line::taskFor(r).type;
    }
    require(std::popcount(unsigned(mask))==7,"all seven random tasks generated");
    printf("travel slots=%lu food=%d room=%d town=%d stops=%d seals=%d random=4096\n",
        (unsigned long)encoded.count,passes::entries,ItemTotal,kindCount,line::kinds,copy.seals());
}
static void mapChecks(){
    for(int sea:{0,1})for(int step=0;step<=50;step++){
        V p=v(23.f,sea?682.f:15.f);
        atlas::Chart map(sea,sea,p,v(-21,39),step*.1f);
        for(float x:{44.f,323.f,607.f})for(float y:{94.f,309.f,529.f}){
            V q=map.under(x,y);
            require(len(map.pixel(q)-v(x,y))<.0011f,"map roundtrip",step);
            atlas::Chart after(sea,sea,p,O,step*.1f+.8f);
            auto adjusted=after.pin(x,y,q);
            atlas::Chart zoom(sea,sea,p,adjusted,step*.1f+.8f);
            V expected=zoom.home+adjusted;
            if(len(zoom.center-expected)<.0001f)
                require(len(zoom.under(x,y)-q)<.00021f,"zoom at cursor",step);
        }
    }
}
static void hostLimits(){
    SystemLoad m;
    m.observe(1,false,0);
    require(m.level==0&&m.frames(1)==60&&m.limit(1600,1)==1600,"ordinary display");
    m.observe(1,true,2);
    require(m.frames(1)==30&&m.limit(1600,1)==1366&&m.samples(1)==4,"respect energy saving");
    m.observe(2,false,3.5);
    require(m.level==SystemLoad::Hot&&m.limit(1600,1)<=1290&&m.samples(1)==4,"hot limit");
    m.observe(3,true,4);
    require(m.limit(1200,1)==1152&&m.samples(1)==1&&m.frames(1)==30,"critical limit");
    require(m.frames(2)==60&&m.samples(0)==1&&m.limit(2056,2)==2056,"manual modes");
    require(m.limit(897,1)==897,"no upscaling on smaller windows");
    for(int k=0;k<15;k++){
        m.observe(1,false,5+k);
        require(m.samples(1)==1,"avoid resize bounce",k);
    }
    m.observe(1,false,24);
    require(m.samples(1)==4&&m.frames(1)==60,"restored");
    printf("adaptive power limits pass. Nominal, battery, hot, critical, recovery, manual modes.\n");
}
int main(){
    @autoreleasepool{
        auto map=std::make_unique<Scene>();map->build();
        mapping();padTests();food(*map);mapChecks();hostLimits();
    }
    return summary();
}
