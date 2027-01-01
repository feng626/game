// A pocket ticket has three joints: the route, the collection and
// the detachable return stub. Render in the same 1000 x 614 journal.
namespace ticketArt {
using Record=passes::Record;
using Travel=venture::Rule;
constexpr unsigned pale=0xf8e5bd,blue=0x29675e,leaf=0x5b895d,dark=0x203e3c,creamPaper=0xfff6dd;
constexpr unsigned tint[]={0xad5934,0xc17a21,0xb94231,0x317368,0x416577,0xb86730,0x38605e,0x63824b,0x407182,0x1a6477};
void heading(NSString* first,NSString *right){
    text(first,37,98,font(22,NSFontWeightBold),ink(green));
    text(right,959,99,font(14.4,NSFontWeightMedium),ink(mid),1);
}
void perforation(CGFloat x,CGFloat y,CGFloat len){
    for(int i=0;i<int(len/9);i++)segment(x+i*9,y,4.5,0,ink(0xb69a6c,.81),1.16);
}
NSString *formText(Body form){return str(power(form).name);}
NSString *prettyTime(int ticks){
    return [NSString stringWithFormat:@"%02d:%02d.%02d",ticks/6000,(ticks/100)%60,ticks%100];
}
NSString *fit(NSString *text,CGFloat size,CGFloat max){
    if(!text||width(text,font(size,NSFontWeightSemibold))<=max)return text;
    while(text.length>2&&width(text,font(size,NSFontWeightSemibold))>max-15)
        text=[text substringToIndex:text.length-1];
    return [text stringByAppendingString:@"…"];
}
void hot(HUDView *ui,int key,NSRect rect,BOOL current){
    bool hovered=ui.hover==key;
    panel(rect,9,ink(current?green:hovered?0xf0d29a:creamPaper),ink(current?green:rule,.9),1);
    [ui hot:key rect:rect];
}
void badge(CGFloat x,CGFloat y,int i,bool selected,bool taken){
    circle(x,y,14.1,ink(selected?gold:tint[i]));
    if(taken){
        segment(x-7,y-1,5.4,6.3,ink(selected?green:warm),2.8);
        segment(x-2.3,y+5,9.2,-10.6,ink(selected?green:warm),2.8);
    }else text(fmt(@"%02d",i+1),x,y,digits(12,NSFontWeightBold),ink(selected?night:warm),.5);
}
void menu(HUDView* ui,const Game& g){
    auto& travel=*ui.pass;
    auto route=travel.pick();
    auto& book=travel.record;
    int area=route.start;
    bool reroll=route.rule==Travel::Relay;
    bool practice=route.rule==Travel::Practice;
    bool outdoors=venture::city(route.rule);
    bool entrance=route.cellar==route.start&&route.rule==Travel::Remix;
    heading(entrance?@"楼下的密道":@"选一张车票",[NSString stringWithFormat:@"车站印章   %d / 10       形态试炼   %d / %d",book.journeys(),book.seals(),bodyCount]);
    // The gold service line stays behind the punches, including its right-hand turn.
    int u=37;
    for(int k=0;k<2;k++)segment(u+17,156+k*67,560,0,ink(0xca9d45),4);
    for(int i=0;i<venture::stations;i++){
        CGFloat x=u+119.*(i%5),y=129.+67.*(i/5);
        bool on=area==i;
        hot(ui,StopLine+i,{x,y,111,54},on);
        badge(x+21,y+27,i,on,!outdoors&&(book.places&(1<<i)));
        NSString* sign=str(outdoors?venture::stopName(i):venture::name(i));
        CGFloat size=std::min(14.5,14.5*64./std::max(1.,width(sign,font(14.5,NSFontWeightSemibold))));
        text(sign,x+40,y+27,font(size,NSFontWeightSemibold),ink(on?warm:green));
    }
    segment(37,273,588,0,ink(rule),1);
    text(@"玩法",38,298,font(16.8,NSFontWeightBold),ink(green));
    text([NSString stringWithFormat:@"最高分    %d",book.high[int(route.rule)]],622,298,digits(13.5),ink(mid),1);
    for(int i=0;i<venture::rules;i++){
        CGFloat x=37.+119.*(i%5),y=318.+48.*(i/5);
        bookButton(ui,ModeLine+i,str(venture::modeName(Travel(i))),{x,y,111,39},int(route.rule)==i?2:0,14.6);
    }
    text(str(venture::title(route.rule)),38,434,font(15.7,NSFontWeightSemibold),ink(night));
    auto task=venture::taskFor(route);
    if(reroll){
        text([NSString stringWithFormat:@"票号  %06d     %@   × %d",travel.code,str(task.title),task.need],38,470,font(14.4),ink(red));
        bookButton(ui,DrawLine,@"重新抽一张",{463,453,159,35},3,14.1);
    }else if(practice){
        NSString *best=book.emblems[route.shape]?prettyTime(book.emblems[route.shape]):@"未盖章";
        text([NSString stringWithFormat:@"使出一次%@，再吃下 %@ × %d",str(venture::useLabel(Body(route.shape))),str(task.title),task.need],
             38,470,font(14.9,NSFontWeightSemibold),ink(red));
        text(best,622,470,digits(14.6),ink(blue),1);
    }else if(outdoors){
        text(route.rule==Travel::Sprint?@"移动或咬合后开始倒计时。连拆、连咬和连锁撞击都加分。":@"每次新票都会改变藏宝楼的位置，夜市新添的瓜果也能吃。",38,470,font(14.5),ink(red));
    }else if(entrance){
        text(@"带着当前形态下楼。转过身，起点旁边有一只藏了宝物的木箱。",38,470,font(14.4),ink(red));
    }else text(fit(str(venture::detail(area)),14.5,582),38,470,font(14.4),ink(mid));
    NSString *foot=outdoors?@"右键找楼，Z 改变体型。返回时原来的旅程仍在。":route.rule==Travel::Open?@"按 Z 切换四档体型，沿铜轨自由走动。":
        route.rule==Travel::Reverse?@"吃到 25 厘米就能回家。":@"解开机关，吃门前的金色星章，再去下一站。";
    text(foot,38,506,font(13.5),ink(mid));
    panel({649,129,314,396},12,ink(0xf6e0ae),ink(0xb79967));
    panel({659,139,294,165},8,ink(creamPaper));
    drawPortrait(ui,route.shape,{660,139,292,164});
    if(book.emblems[route.shape])stampMark(912,182,29,@"成");
    bookButton(ui,SwapFirst,@"‹",{665,316,33,34},0,22);
    text(fit(formText(Body(route.shape)),18,197),805,332,font(18,NSFontWeightBold),ink(green),.5);
    bookButton(ui,SwapLast,@"›",{914,316,33,34},0,22);
    text([NSString stringWithFormat:@"特技   %@      ·      编号  %03d",str(outdoors?worldPower::verb(Body(route.shape)):venture::useLabel(Body(route.shape))),route.shape+1],806,368,font(13.4),ink(mid),.5);
    perforation(668,391,282);
    bookButton(ui,JumpShape,@"挑选形态",{667,405,136,40},2,14.2);
    bookButton(ui,SelectAuto,@"本地推荐",{811,405,135,40},0,14.2);
    if(route.rule!=Travel::Open&&route.rule!=Travel::Practice)
        bookButton(ui,SetKeep,route.keep?@"带上已收藏形态      开":@"带上已收藏形态      关",{667,460,279,42},route.keep?2:0,14.4);
    else text(practice?@"独立试炼，锁定本次形态":@"所有形态都已开放",806,481,font(14.8,NSFontWeightSemibold),ink(green),.5);
    if(g.circuit.onboard){
        bookButton(ui,g.circuit.done?int(LeaveLine):int(Resume),g.circuit.done?@"返回老街":@"继续本次行程",{38,552,172,42},2,15);
        text(g.circuit.done?@"已收好这次的印章":@"重新出发会结束本次行程",232,573,font(13.5),ink(mid));
    }else{
        bookButton(ui,HomePage,@"回到旅程",{38,552,132,42},0,14);
        text(@"主线会停在原地，通票单独记分",189,573,font(13.6),ink(mid));
    }
    bookButton(ui,LaunchLine,[NSString stringWithFormat:@"从%@出发      ↵",str(outdoors?venture::stopName(area):venture::name(area))],{651,551,309,43},1,16.2);
}
void illustrate(HUDView* ui,const Game& g,int key,NSRect r,bool silhouette){
    bool big=r.size.width>64;
    int side=big?212:88;
    if(!ui.specimens){
        ui.specimens=[NSCache new];
        ui.specimens.countLimit=80;
        ui.specimens.totalCostLimit=3*1024*1024;
    }
    NSNumber *tag=@(key*4+2*big+silhouette);
    NSImage *art=[ui.specimens objectForKey:tag];
    if(!art){
        auto pixels=specimen::study(*g.scene,key,side,silhouette);
        if(pixels.empty())return;
        size_t cost=pixels.size()*sizeof(specimen::Pixel);
        NSData *data=[NSData dataWithBytes:pixels.data() length:cost];
        auto provider=CGDataProviderCreateWithCFData((__bridge CFDataRef)data);
        auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto image=CGImageCreate(side,side,8,32,side*4,space,kCGImageAlphaPremultipliedLast,provider,nullptr,true,kCGRenderingIntentDefault);
        if(image){
            art=[[NSImage alloc]initWithCGImage:image size:NSMakeSize(side,side)];
            CGImageRelease(image);
        }
        CGColorSpaceRelease(space);
        CGDataProviderRelease(provider);
        if(art)[ui.specimens setObject:art forKey:tag cost:cost];
    }
    [art drawInRect:r fromRect:NSZeroRect operation:NSCompositingOperationSourceOver
           fraction:silhouette?.78:1 respectFlipped:YES hints:nil];
}
void plaque(HUDView* ui,const Game& g){
    auto& pass=*ui.pass;auto& list=pass.index;auto& book=pass.record;
    heading(@"吃过的东西",[NSString stringWithFormat:@"已收录   %d / %d     ·     单局最多吃下   %d 件",book.discovered(),passes::entries,book.eaten]);
    NSArray *groups=@[@"全部",@"修理铺",@"老街",@"十站",@"稀有"];
    for(int j=0;j<5;j++)
        bookButton(ui,IndexGroup+j,groups[j],{37.+105.*j,127,96,34},list.group==j?2:0,14.1);
    NSArray *filter=@[@"全部",@"已吃到",@"未发现"];
    for(int j=0;j<3;j++)bookButton(ui,IndexFilter+j,filter[j],{655.+105.*j,127,96,34},list.filter==j?2:0,14.1);
    for(int j=0;j<passes::perPage;j++){
        int key=list.at(list.page*passes::perPage+j);if(key<0)break;
        CGFloat x=37.+200.*(j%3),y=177.+69.*(j/3);
        bool on=key==list.chosen;
        bool found=book.owns(key);
        hot(ui,FoodFirst+key,{x,y,191,61},on);
        if(on)panel({x+4,y+7,47,47},8,ink(creamPaper),ink(gold),1.4);
        illustrate(ui,g,key,{x+6,y+9,43,43},!found&&!on);
        if(!found){
            circle(x+43,y+48,7,ink(on?gold:creamPaper),ink(on?green:0x96ab94),1);
            text(@"?",x+43,y+48,font(10.5,NSFontWeightHeavy),ink(on?green:mid),.5);
        }
        text(fit(str(Record::name(key)),14.6,128),x+56,y+20,font(14.6,NSFontWeightSemibold),ink(on?warm:found?green:mid));
        text(found?[NSString stringWithFormat:@"%@     ×%d",str(Record::material(key)),book.items[key]]:str(Record::source(key)),x+56,y+42,font(12.3),ink(on?gold:mid));
    }
    panel({650,177,310,337},11,ink(pale),ink(rule));
    int key=list.chosen;
    if(key>=0&&key<passes::entries){
        bool found=book.owns(key);
        text([NSString stringWithFormat:@"物件   %03d",key+1],670,206,digits(13),ink(mid));
        panel({757,194,59,24},12,ink(found?red:blue,.115));
        text(found?@"已收录":@"找找看",786,206,font(12.8,NSFontWeightSemibold),ink(found?red:green),.5);
        NSString *name=str(Record::name(key));
        CGFloat size=std::clamp(23.*161./std::max(1.,width(name,font(23,NSFontWeightHeavy))),15.,23.);
        text(fit(name,size,162),670,247,font(size,NSFontWeightHeavy),ink(green));
        text([NSString stringWithFormat:@"%@   ·   %@",str(Record::source(key)),str(Record::material(key))],670,280,font(14.1),ink(mid));
        circle(891,241,53,ink(creamPaper,.64),ink(rule,.48));
        illustrate(ui,g,key,{841,191,100,100},false);
        perforation(670,304,268);
        bool city=key>=ItemTotal&&key<passes::shops;
        text(city?@"参考体型":key<ItemTotal?@"近似直径":@"最长边",670,329,font(14),ink(mid));
        text(measure(Record::length(key)),939,329,digits(16.4),ink(night),1);
        float ratio=g.size/std::max(.001f,Record::length(key));
        progressLine(670,348,268,5,clamp(ratio),ratio<1?red:green,ink(rule,.45));
        text([NSString stringWithFormat:@"你现在长 %@    ·    约 %.1f 倍",measure(g.size),std::min(ratio,999.9f)],670,377,font(13.2),ink(mid));
        text(found?[NSString stringWithFormat:@"单次行程最多   %d 件",book.items[key]]:@"这一件还没吃到",670,411,font(15,NSFontWeightSemibold),ink(green));
        bool available=false;
        if(city&&!g.circuit.onboard){int id=g.findItem(K(key-ItemTotal));available=id>=0&&!g.gone(id);}
        else if(key<ItemTotal&&!g.circuit.onboard)for(auto& f:g.food)if(f.eaten<0&&int(f.kind)==key){available=true;break;}
        if(key>=passes::shops||available)bookButton(ui,PinItem,key>=passes::shops?@"查看出发站":city?@"在地图标出最近一件":@"转向最近一件",{669,450,271,43},2,14.8);
        else text(g.circuit.onboard?@"回老街后可以寻找":@"本局附近没有剩余目标",805,472,font(14),ink(mid),.5);
    }else{
        text(@"这个分类里暂时没有物件",333,315,font(17.2,NSFontWeightSemibold),ink(mid),.5);
        text(@"试试其他分类",805,345,font(17,NSFontWeightMedium),ink(mid),.5);
    }
    bookButton(ui,OlderItems,@"‹",{37,552,47,41},0,23);
    text([NSString stringWithFormat:@"%d / %d",list.page+1,list.pages()],137,573,digits(15.6),ink(green),.5);
    bookButton(ui,NewerItems,@"›",{190,552,47,41},0,23);
    text(@"同一件物品按单次行程的最高数量记录",267,573,font(13.5),ink(mid));
}
void combinations(HUDView* ui){
    auto& record=ui.pass->record;
    heading(@"三口小食谱",[NSString stringWithFormat:@"已发现   %d / %d     ·     按顺序连吃，点卡片查看起点",std::popcount(unsigned(record.dishes)),venture::courseRecipes]);
    for(int i=0;i<venture::courseRecipes;i++){
        auto& combo=venture::dish(i);
        bool unlocked=record.dishes&(1<<i);
        CGFloat x=37.+468.*(i%2),y=127.+81.*(i/2);
        NSRect card={x,y,453,72};
        panel(card,8,ink(ui.hover==StopLine+i?0xf1d5a3:unlocked?creamPaper:pale),ink(rule));
        badge(x+26,y+36,i,false,unlocked);
        text(str(combo.name),x+52,y+22,font(16.6,NSFontWeightBold),ink(green));
        text(unlocked?[NSString stringWithFormat:@"可携带   %@",formText(combo.gift)]:str(venture::name(i)),
             x+431,y+22,font(13.2),ink(unlocked?red:mid),1);
        auto food=[](venture::Part p){return str(venture::type(p).title);};
        text([NSString stringWithFormat:@"%@    →    %@    →    %@",food(combo.a),food(combo.b),food(combo.c)],
             x+52,y+50,font(14.1,NSFontWeightSemibold),ink(unlocked?red:night));
        [ui hot:StopLine+i rect:card];
    }
    text(@"第一次完成会解锁通票形态。下次出发时，打开「带上已收藏形态」即可使用。",38,573,font(13.4),ink(mid));
}
void medals(HUDView* ui){
    auto& book=ui.pass->record;
    heading(@"老街印章",[NSString stringWithFormat:@"收集   %d / %d     ·     最高连吃    %d     ·     建筑连锁    %d",std::popcount(unsigned(book.medals)),passes::StampCount,book.best,book.crashes]);
    for(int j=0;j<passes::StampCount;j++){
        CGFloat x=37.+234.*(j%4),y=129.+101.*(j/4);
        bool earned=book.stamp(j);
        panel({x,y,222,91},8,ink(earned?creamPaper:pale),ink(rule));
        circle(x+27,y+27,13,ink(earned?red:rule,.93));
        if(earned)bolt(x+27,y+27,8,ink(gold));
        else text(fmt(@"%02d",j+1),x+27,y+27,digits(11),ink(sheet),.5);
        text(str(passes::ribbon[j].title),x+51,y+27,font(15.9,NSFontWeightBold),ink(earned?green:mid));
        text(fit(str(passes::ribbon[j].goal),12.7,196),x+13,y+63,font(12.6),ink(earned?night:mid));
    }
    NSString* time=book.fastest?prettyTime(book.fastest):@"等你出发";
    text([NSString stringWithFormat:@"已完成  %d 次     ·     全线最快   %@       ·      形态印章   %d / %d",book.finished,time,book.seals(),bodyCount],38,573,font(14.3),ink(green));
}
void summary(HUDView* ui,const Game& g){
    const auto& line=g.circuit;
    auto& p=*ui.pass;
    heading(line.done?str(line.progressText()):str(venture::modeName(line.route.rule)),
            [NSString stringWithFormat:@"第 %02d 站     %@    ·    %@",line.area+1,str(line.outdoors()?venture::stopName(line.area):venture::name(line.area)),duration(line.elapsed)]);
    panel({37,128,301,393},12,ink(0xf1d7a8),ink(rule));
    panel({46,138,283,161},8,ink(creamPaper));
    drawPortrait(ui,int(g.body),{47,139,281,159});
    if(line.done&&line.badges()>0)stampMark(281,177,28,@"归");
    text(formText(g.body),187,330,font(21,NSFontWeightBold),ink(green),.5);
    text([NSString stringWithFormat:@"%@     ·     %@",measure(g.size),str(line.outdoors()?worldPower::verb(g.body):venture::useLabel(g.body))],187,364,font(14.5),ink(mid),.5);
    perforation(57,392,261);
    if(line.route.rule!=Travel::Practice&&!line.done)
        bookButton(ui,PageShapes,@"切换已携带形态   G",{58,415,258,42},2,15.2);
    else text(line.route.rule==Travel::Practice?@"本次锁定一种形态":str(venture::modeName(line.route.rule)),187,437,font(15.1,NSFontWeightSemibold),ink(night),.5);
    text([NSString stringWithFormat:@"本机最高分    %d",p.record.high[int(line.route.rule)]],187,490,digits(14.8),ink(green),.5);
    text(@"本次票面",369,145,font(16.6,NSFontWeightBold),ink(green));
    text(fmt(@"%d 分",line.score),960,144,digits(23),ink(red),1);
    segment(398,193,525,0,ink(rule),3);
    for(int i=0;i<venture::stations;i++)
        badge(399+58.5*i,193,i,i==line.area,line.stops[i].stamped>=0);
    NSString *lead=line.done?@"已记录到这台 Mac":str(line.progressText());
    if(!line.done&&line.order.type>0)
        lead=[NSString stringWithFormat:@"%@     %d / %d",str(line.challenge()),line.progress(),line.targetAmount()];
    text(lead,369,238,font(17.1,NSFontWeightSemibold),ink(night));
    text(line.done?@"打开新票可换起点、形态或新规则":line.outdoors()?@"靠近楼上的橙灯，咬开低处的墙。里面的井盖会自己升起。":str(venture::detail(line.area)),369,265,font(13.5),ink(mid));
    NSArray *names=@[@"吃下物件",@"不同种类",@"最长连吃",@"星章",@"隐藏物件",@"空中接住",@"结构冲击",@"甩出次数"];
    if(line.outdoors())names=@[@"吃下物件",@"不同种类",@"最长连吃",@"亮灯入口",@"局部开洞",@"连续开门",@"连锁撞击",@"吞下楼房"];
    const int nums[]={line.count,line.found,line.best,line.stars,line.secret,line.landings,line.crashes,line.outdoors()?line.burgs:g.tow.thrown};
    for(int i=0;i<8;i++){
        CGFloat x=369.+150.1*(i%4),y=293.+76.*(i/4);
        panel({x,y,140,67},7,ink(creamPaper),ink(rule,.6));
        text(names[i],x+11,y+18,font(12.7),ink(mid));
        text(fmt(@"%d",nums[i]),x+12,y+45,digits(20.7),ink(green));
    }
    bookButton(ui,PageMenu,@"换票出发",{369,468,155,45},2,14.8);
    bookButton(ui,RepeatLine,@"重玩这张票",{535,468,191,45},0,14.8);
    if(line.done){
        auto next=p.onward(line.route);
        NSString *label=next.rule==Travel::Practice?formText(Body(next.shape)):
                         next.rule==Travel::Relay?@"新委托":str(venture::modeName(next.rule));
        NSString *go=[NSString stringWithFormat:@"接着玩   %@   ↵",label];
        bookButton(ui,AgainLine,fit(go,14.7,202),{737,468,220,45},1,14.7);
    }else bookButton(ui,LeaveLine,@"回到原旅程    ⌫",{737,468,220,45},0,15.3);
    text(@"印章和收集会保留。回到老街后，从离开的位置继续。",38,573,font(13.8),ink(mid));
}
void shapes(HUDView* ui,const Game& g){
    auto& p=*ui.pass;
    int page=std::clamp(p.subpage,0,(bodyCount-1)/12);
    heading(p.chart?@"携带的形态":@"挑选出发形态",
        [NSString stringWithFormat:@"形态印章    %d / %d        ·       每张试炼票有指定的目标",p.record.seals(),bodyCount]);
    for(int j=0;j<12;j++){
        int i=page*12+j;
        if(i>=bodyCount)break;
        int key=TryBody+i;
        CGFloat x=37.+234.*(j%4),y=126.+134.*(j/4);
        bool active=ui.chosen==i;
        bool open=!p.chart||g.has(Body(i));
        panel({x,y,221,125},9,ink(active?green:ui.hover==key?0xf5d49d:creamPaper),ink(active?green:rule));
        drawPortrait(ui,i,{x+36,y+3,147,83},open?1:.39);
        if(p.record.emblems[i])stampMark(x+185,y+34,22,@"成",active?gold:red);
        else text(fmt(@"%03d",i+1),x+12,y+16,digits(11.4),ink(active?gold:mid));
        text(formText(Body(i)),x+111,y+93,font(14.5,NSFontWeightBold),ink(active?gold:open?green:mid),.5);
        NSString *small=p.record.emblems[i]?prettyTime(p.record.emblems[i]):str(venture::city(p.chart?g.circuit.route.rule:p.ticket.rule)?worldPower::verb(Body(i)):venture::useLabel(Body(i)));
        text(open?small:@"未携带",x+111,y+112,digits(12.2),ink(active?warm:mid),.5);
        if(open)[ui hot:key rect:{x,y,221,125}];
    }
    bookButton(ui,OlderModels,@"‹",{38,551,47,42},0,24);
    text([NSString stringWithFormat:@"%d / %d",page+1,(bodyCount+11)/12],143,573,digits(15.5),ink(green),.5);
    bookButton(ui,NewerModels,@"›",{205,551,47,42},0,24);
    text(@"方向键选取   ·   [  ]  翻页   ·   回车确认",284,573,font(13.3),ink(mid));
}
void spread(HUDView* ui,const Game& g){
    auto& p=*ui.pass;
    int section=std::clamp(p.section,0,5);
    if(section==4&&!g.circuit.onboard)section=0;
    NSArray* tabs=@[@"挑票",@"物品图鉴",@"小食谱",@"印章",@"本次行程"];
    for(int i=0;i<(g.circuit.onboard?5:4);i++){
        bool active=section==i;
        NSRect r={201.+117.*i,16,109,38};
        if(active||ui.hover==PageMenu+i)panel(r,7,ink(active?sheet:0x34695e));
        text(tabs[i],NSMidX(r),35,font(15,NSFontWeightBold),ink(active?green:warm),.5);
        [ui hot:PageMenu+i rect:r];
    }
    bookButton(ui,OpenDesk,@"设置",{882,16,88,38},0,14.8);
    segment(37,540,925,0,ink(rule),1);
    switch(section){
        case 1:plaque(ui,g);break;
        case 2:combinations(ui);break;
        case 3:medals(ui);break;
        case 4:summary(ui,g);break;
        case 5:shapes(ui,g);break;
        default:menu(ui,g);return;
    }
    if(g.circuit.onboard){
        if(g.circuit.done)bookButton(ui,LeaveLine,@"回到老街   Esc",{754,551,205,42},2,15.8);
        else bookButton(ui,Resume,@"继续行程    Esc",{754,551,205,42},1,15.8);
    }else bookButton(ui,HomePage,@"回到旅程",{754,551,205,42},2,15.6);
}
}
