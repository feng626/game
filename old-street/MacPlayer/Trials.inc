NSString* courseStamp(int cs){
    return [NSString stringWithFormat:@"%02d:%02d.%02d",cs/6000,(cs/100)%60,cs%100];
}
NSString* courseTime(int ticks){return courseStamp(Trial::hundredths(ticks));}
NSString* scoreLabel(int course,int value){
    return !value?@"还没有记录":course==StreetDash?fmt(@"%d 件",value):courseTime(value);
}
NSString* metalName(int level){
    return @[@"完赛",@"铜章",@"银章",@"金章"][std::clamp(level,0,3)];
}
void drawCoursePhoto(HUDView* ui,int id,NSRect box,bool ticket=false){
    [NSGraphicsContext saveGraphicsState];
    [[NSBezierPath bezierPathWithRoundedRect:box xRadius:7 yRadius:7] addClip];
    if(ticket&&ui.moment)[ui.moment drawInRect:box fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
    else if(id<int(ui.places.count)&&ui.places[id].size.width>1)[ui.places[id] drawInRect:box fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
    else drawPortrait(ui,int(courses[id].photo),box);
    [NSGraphicsContext restoreGraphicsState];
    panel(box,7,nil,ink(0x6a593e,.56));
}
// Small folded bird used in both the route selector and the live split.
void swiftPin(CGFloat x,CGFloat y,CGFloat radius,bool lit){
    const auto fill=ink(lit?0x72dbbf:0xada999);
    path({{x-radius,y-radius*.21},{x,y-radius*.33},{x+radius,y-radius*.21},
          {x+radius*.27,y+radius*.13},{x+radius*.25,y+radius*.67},
          {x,y+radius*.32},{x-radius*.26,y+radius*.67},{x-radius*.27,y+radius*.13}},fill);
    path({{x-radius*.28,y},{x,y-radius*.63},{x+radius*.22,y},{x,y+radius*.41}},ink(lit?gold:warm));
    path({{x-radius,y-radius*.21},{x-radius*.64,y-radius*.24},{x-radius*.57,y+radius*.012}},ink(red));
    path({{x+radius,y-radius*.21},{x+radius*.64,y-radius*.24},{x+radius*.57,y+radius*.012}},ink(red));
}
NSString* splitText(const Trial& q,int delta){
    if(!delta)return @"与纸燕齐平";
    if(q.which==StreetDash)return fmt(delta>0?@"领先 %d 件":@"落后 %d 件",abs(delta));
    return [NSString stringWithFormat:delta>0?@"快 %.2f 秒":@"慢 %.2f 秒",abs(delta)/120.];
}
NSString* nextTarget(const Trial& q){
    if(q.medal()>=3)return q.better?@"金章到手  ·  新的个人纪录":q.which==StreetDash?@"金章到手  ·  再多吃一件":@"金章到手  ·  再快一步";
    int next=q.medal()+1;
    auto& spec=courses[q.which];
    int threshold=next==3?spec.gold:next==2?spec.silver:spec.bronze;
    return q.which==StreetDash?[NSString stringWithFormat:@"再吃 %d 件拿%@",threshold-q.pickups,metalName(next)]:
          [NSString stringWithFormat:@"再快 %.2f 秒拿%@",(q.ticks-120*threshold)/120.,metalName(next)];
}
void trialScreen(HUDView* ui,const Game& g){
    Trial empty;const auto& q=ui.trial?*ui.trial:empty;
    int chosen=std::clamp(ui.trialChoice,0,CourseCount-1);
    auto& pick=courses[chosen];
    text(@"挑一局玩",38,105,font(23,NSFontWeightHeavy),ink(green));
    text(@"方向键选择  ·  回车开局",439,106,font(13),ink(mid),1);
    for(int i=0;i<CourseCount;i++){
        auto& spec=courses[i];
        bool selected=i==chosen;
        int act=TrialChoice+i;
        const CGFloat step=410./CourseCount,y=123+i*step,h=step-2.25,cy=y+h*.5;
        NSRect r={36,y,406,h};
        panel(r,8,ink(selected?green:ui.hover==act?0xfff7e3:0xf8e9ca),ink(selected?green:rule),1);
        drawPortrait(ui,int(spec.photo),{44,cy-14.1,50,28.2},1);
        CGFloat nameWidth=text(str(spec.name),103,cy,font(14.5,NSFontWeightBold),ink(selected?warm:green));
        int best=q.record[i];
        bool active=q.which==i&&q.active()&&!q.finished;
        if(active||(!best&&i>=SodaDash)){
            CGFloat x=106+nameWidth;
            panel({x,cy-8,active?32.:22.,16},5,ink(selected?gold:red));
            text(active?@"本局":@"新",x+(active?16.:11.),cy,font(10,NSFontWeightBold),ink(selected?night:warm),.5);
        }
        auto line=best?[NSString stringWithFormat:@"%@  %@",metalName(q.medal(i,best)),scoreLabel(i,best)]:str(spec.route);
        text(line,401,cy,digits(12.45,NSFontWeightSemibold),ink(selected?gold:mid),1);
        text(@"›",421,cy,font(22,NSFontWeightMedium),ink(selected?warm:rule),.5);
        [ui hot:act rect:r];
    }
    panel({466,87,498,436},11,ink(0xf7e5bf),ink(rule));
    drawCoursePhoto(ui,chosen,{478,99,474,266.63});
    panel({493,114,154,30},10,ink(night,.86));
    text(str(pick.route),570,129,font(13.3,NSFontWeightSemibold),ink(warm),.5);
    bool line=q.routes[chosen]!=nullptr;
    NSRect toggle={785,114,152,30};
    panel(toggle,9,ink(ui.hover==PaperChase?green:night,.92),ink(q.chase?gold:warm,.65),1);
    swiftPin(805,129,12,q.chase);
    text(q.chase?@"纸燕领跑   开   7":@"纸燕领跑   关   7",876,129,font(13.1,NSFontWeightBold),ink(warm),.5);
    [ui hot:PaperChase rect:toggle];
    if(q.chase){
        auto lineText=line?[NSString stringWithFormat:@"纸燕成绩   %@",scoreLabel(chosen,q.routes[chosen]->score(chosen))]:@"完赛后，纸燕会沿你的路线领飞";
        CGFloat span=width(lineText,font(12.7,NSFontWeightSemibold))+26;
        panel({494,323,span,28},8,ink(night,.87));
        text(lineText,507,337,font(12.7,NSFontWeightSemibold),ink(warm));
    }
    text(str(pick.aim),486,393,font(20,NSFontWeightBold),ink(green));
    auto hint=str(pick.hint);
    text(hint,486,426,font(std::min(14.1,14.1*455./std::max(1.,width(hint,font(14.1))))),ink(mid));
    segment(485,452,459,0,ink(rule),1);
    int levels[]={pick.bronze,pick.silver,pick.gold};
    for(int i=0;i<3;i++){
        CGFloat x=491+155*i;
        text(metalName(i+1),x,484,font(13.7,NSFontWeightHeavy),ink(i==2?0x9f5921:green));
        auto val=chosen==StreetDash?fmt(@"%d 件",levels[i]):duration(levels[i]);
        text(val,x+42,484,digits(17,NSFontWeightBold),ink(night));
    }
    if(ui.trialError)text(@"未读到挑战资源，请重新打开完整的应用。",38,572,font(14),ink(red));
    else if(q.active())bookButton(ui,EndTrial,ui.visiting?@"返回开场试玩    ⌫":@"返回原旅程    ⌫",{36,551,197,42},0,15);
    else text(@"单独计分，主线进度会保留。成绩只存本机。",38,572,font(14),ink(mid));
    if(q.active()&&!q.finished)bookButton(ui,Resume,@"继续本局    Esc",{544,551,179,42},2);
    else bookButton(ui,Resume,ui.visiting?@"返回试玩    Esc":q.active()?@"返回原旅程    Esc":@"返回旅程    Esc",{544,551,179,42},2);
    bookButton(ui,BeginTrial,chosen==q.which?@"再来一局      ↵":@"开始挑战      ↵",{736,551,226,42},1,16);
}
void trialResult(HUDView* ui,const Game& g){
    if(!ui.trial||!ui.trial->active()){trialScreen(ui,g);return;}
    auto& q=*ui.trial;int i=q.which;
    panel({35,93,930,418},14,ink(0xfff5dd),ink(rule),1.2);
    for(int j=0;j<26;j++)segment(537,101+j*15.6,0,7,ink(rule,.66),1.21);
    text(@"江桥挑战券",65,128,font(14,NSFontWeightBold),ink(mid));
    text(str(courses[i].name),65,175,font(31,NSFontWeightHeavy),ink(green));
    text(str(courses[i].route),503,176,font(14),ink(mid),1);
    NSRect view={64,200,445,250.3};
    drawCoursePhoto(ui,i,view,true);
    if(ui.momentTick>0){
        [ui hot:Shoot rect:view];
        auto label=[NSString stringWithFormat:@"%@    ·    O  回看",courseTime(ui.momentTick)];
        auto face=digits(13.3,NSFontWeightSemibold);
        CGFloat tag=width(label,face)+29;
        panel({496-tag,212,tag,29},9,ink(night,.91),ink(ui.hover==Shoot?gold:warm,.72));
        text(label,496-tag*.5,226.5,face,ink(warm),.5);
    }
    text(q.better?@"个人新纪录":i==StreetDash?@"本局吞吃":@"本局用时",577,158,font(20,NSFontWeightBold),ink(q.better?red:green));
    text(i==StreetDash?fmt(@"%d 件",q.value()):courseTime(q.value()),577,216,digits(45,NSFontWeightHeavy),ink(green));
    stampMark(885,179,47,metalName(q.medal()),q.medal()==3?red:green);
    segment(577,268,342,0,ink(rule),1);
    auto goal=nextTarget(q);
    CGFloat band=width(goal,font(14.1,NSFontWeightBold))+33;
    panel({78,404,band,33},8,ink(night,.928),ink(warm,.53));
    text(goal,94,420,font(14.1,NSFontWeightBold),ink(gold));
    bool sweep=i==StreetDash;
    auto times=Trial::sectors(q.trace,i);
    auto shown=Trial::clockSplits(times);
    bool matched=q.chase&&q.rival;
    auto then=matched?Trial::sectors(*q.rival,i):times;
    for(int n=0;n<3;n++){
        CGFloat x=64+n*151;
        if(n)segment(x-9,459,0,41,ink(rule,.9),1.);
        NSString *name=sweep?@[@"前 20 秒",@"中间 20 秒",@"后 20 秒"][n]:
            i==RoofDash?@[@"第一栋",@"第二栋",@"第三栋"][n]:@[@"前段",@"中段",@"后段"][n];
        text(name,x+4,468,font(12,NSFontWeightSemibold),ink(mid));
        auto score=sweep?fmt(@"%d 件",times[n]):times[n]?courseStamp(shown[n]):@"同时达成";
        text(score,x+4,489,digits(15,NSFontWeightBold),ink(green));
        if(!matched)continue;
        int lead=(sweep?1:-1)*(times[n]-then[n]);
        NSString* delta=!lead?@"持平":sweep?fmt(lead>0?@"多 %d":@"少 %d",abs(lead)):
            [NSString stringWithFormat:lead>0?@"快 %.2f":@"慢 %.2f",abs(lead)/120.];
        text(delta,x+133,489,digits(12.3,NSFontWeightSemibold),ink(lead>0?0x137054:lead<0?red:mid),1);
    }
    NSString* pace=q.unsaved?@"仅本次有效":q.replaced?@"路线已更新":@"保留最快路线";
    if(i==StreetDash&&!q.replaced&&!q.unsaved)pace=@"保留最高分路线";
    if(q.rival&&!q.unsaved){
        int old=q.rival->score(i);
        pace=splitText(q,i==StreetDash?q.value()-old:old-q.value());
    }
    NSArray* labels=@[@"原纪录",i==RoofDash?@"空接  /  落地接":@"吃下物件",@"最长连吃",q.chase?@"纸燕领跑":@"最后形态"];
    NSArray* numbers=@[scoreLabel(i,q.old),i==RoofDash?[NSString stringWithFormat:@"%d  /  %d",g.roofCatches,g.roofScoops]:fmt(@"%d 件",q.pickups),fmt(@"%d 件",q.highest),q.chase?pace:str(power(g.body).name)];
    for(int j=0;j<4;j++){
        text(labels[j],577,306+j*46,font(15),ink(mid));
        text(numbers[j],919,306+j*46,digits(17,NSFontWeightBold),ink(green),1);
    }
    text(@"旅程进度保持在出发前的位置",37,571,font(14),ink(mid));
    bookButton(ui,EndTrial,ui.visiting?@"返回试玩    Esc":@"返回原旅程    Esc",{365,551,177,42},0);
    bookButton(ui,TabTrials,@"换个挑战    5",{553,551,171,42},2);
    bookButton(ui,Restart,@"再来一局     ↵",{736,551,226,42},1,16);
}
void trialWatch(CGFloat w,CGFloat h,HUDView *ui,const Game& g){
    if(!ui.trial||!ui.trial->active())return;
    auto& q=*ui.trial;int mode=q.which;
    bool race=mode==StreetDash;
    NSString* objective=race?fmt(@"%d 件",q.pickups):[NSString stringWithFormat:@"%d / %d",q.stage(g),mode==ToyDash?12:(mode==FerryDash||mode==HomeDash||mode==TreetopDash||mode==RoofDash)?3:mode==LampDash?Game::lightCount:mode==FilmDash?6:5];
    NSString* value=courseTime(race?std::max(0,7200-q.ticks):q.ticks);
    CGFloat x=w*.5,y=23;
    panel({x-135,y,270,39},12,ink(night,.91),ink(warm,.47));
    text(q.finished?@"完赛":race?@"剩余":@"用时",x-117,y+19.5,font(13,NSFontWeightBold),ink(warm));
    text(value,x-73,y+19.5,digits(18),ink(race&&q.ticks>=6600?0xff8a61:gold));
    segment(x+31,y+9,0,21,ink(warm,.36),.8);
    if(mode==CanopyDash){
        for(int i=0;i<5;i++){
            int slot=g.chute.fruit+i;
            float age=(g.chute.fruit>=0&&slot<int(g.food.size()))?g.food[slot].eaten:-1.f;
            CGFloat dx=x+49+i*16.4;
            CGFloat lift=age<0||age>.312f||ui.relaxed?0:sin(age*alley::pi/.312f);
            CGFloat dy=y+20.5-lift*3.6f,r=5.49+lift*1.66;
            circle(dx,dy,r,ink(age>=0?0xff9a28:night),ink(age>=0?gold:warm,age>=0?1:.52),1.15);
            if(age<0)continue;
            circle(dx-1.9,dy-1.76,1.29,ink(0xffefaf));
            path({{dx-.93,dy-r},{dx+1.71,dy-r-3.53},{dx+6.07,dy-r-3.14},{dx+3.18,dy-r+.17}},ink(0x99df9b));
        }
    }else text(objective,x+80,y+19.5,digits(16),ink(warm),.5);
    [ui hot:TabTrials rect:{x-135,y,270,39}];
    if(q.chase&&q.rival&&!q.finished){
        int progress=q.stage(g);
        int lead=q.gap(progress);
        bool split=q.started&&(race||(progress>0&&progress<=int(q.trace.gates.size())&&q.rival->gates[progress-1]));
        NSString* line=split?(race?splitText(q,lead):[NSString stringWithFormat:@"到第 %d 段   %@",progress,splitText(q,lead)]):
            [NSString stringWithFormat:@"纸燕   %@   ·   7 隐藏",scoreLabel(mode,q.rival->score(mode))];
        NSFont* face=digits(12.9,NSFontWeightSemibold);
        CGFloat span=width(line,face)+50,top=y+44;
        NSRect chip={x-span*.5,top,span,26};
        panel(chip,8,ink(night,.91),ink(warm,.41),.95);
        swiftPin(NSMinX(chip)+17,top+13,11,true);
        text(line,NSMinX(chip)+34,top+13,face,ink(!split?warm:lead==0?gold:lead>0?0x81e5b9:0xffac89));
        [ui hot:PaperChase rect:chip];
    }
    if(!q.started){
        auto& c=courses[mode];
        CGFloat p=h*.701;
        panel({x-233,p-45,466,91},13,ink(night,.94),ink(gold,.78));
        text(str(c.aim),x,p-16,font(20.3,NSFontWeightHeavy),ink(warm),.5);
        text(mode==RoofDash?@"按住 J 拆墙   ·   瓦片亮起金边时，松开再点 J 空接":mode==TreetopDash?@"按空格上筐   ·   A D 摆筐   ·   按住 J 咬三串长大":mode==CanopyDash?@"按住 W + J 冲出窗户   ·   快落到条纹篷上时按空格":mode==HomeDash?@"按住 J 咬摩天轮   ·   按住 8 看船首":mode==FilmDash?@"空格上楼   ·   先吃幕前两只电影盘":mode==LampDash?@"按 J 开始追灯   ·   B 释放特技":mode==SkyDash?@"按空格起飞   ·   Esc 打开挑战菜单":@"移动或按 J 开始计时   ·   Esc 打开挑战菜单",x,p+19,font(14.2,NSFontWeightSemibold),ink(gold),.5);
    }
}
