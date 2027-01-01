void tipBubble(CGFloat x,CGFloat y,NSString *line,CGFloat size=15.5,CGFloat alpha=1,BOOL bright=false){
    auto f=font(size,NSFontWeightSemibold);
    CGFloat span=std::ceil(width(line,f))+32;
    panel({x-span*.5,y-17,span,34},11,ink(bright?green:night,.88*alpha),ink(bright?gold:sheet,.4*alpha),1);
    text(line,x,y,f,ink(bright?gold:warm,alpha),.5);
}
void lineHUD(CGFloat w,CGFloat h,HUDView* ui,const Game& g){
    const auto& trip=g.circuit;
    CGFloat center=w*.5;
    auto rule=trip.route.rule;
    bool trial=rule==venture::Rule::Practice;
    bool street=trip.outdoors();
    bool timed=rule==venture::Rule::Clock||rule==venture::Rule::Sprint;
    const auto& stop=trip.stops[trip.area];
    if(!ui.clean){
        panel({24,22,249,72},15,ink(night,.88),ink(warm,.38));
        circle(55,57,21,ink(0xb74029),ink(gold),1.5);
        text(fmt(@"%02d",trip.area+1),55,57,digits(16),ink(warm),.5);
        text(str(street?venture::stopName(trip.area):venture::name(trip.area)),88,44,font(18.4,NSFontWeightHeavy),ink(warm));
        text(measure(g.size),254,44,digits(14.1),ink(gold),1);
        for(int i=0;i<venture::stations;i++){
            CGFloat x=88+i*17.14;
            bool got=trip.stops[i].stamped>=0,active=i==trip.area;
            panel({x,69,13.2,6},2.3,ink(got?gold:active?0x9bdeca:warm,got||active?1:.23));
        }
        if(!ui.scoreOnly)[ui hot:OpenPass rect:{24,22,249,72}];
        panel({w-239,22,215,72},15,ink(night,.86),ink(warm,.39));
        text(fmt(@"%d 分",trip.score),w-220,43,digits(18.6),ink(gold));
        text(timed?duration(ceilf(trip.until)):duration(trip.elapsed),w-44,43,digits(16.4),
             ink(timed&&trip.until<15?0xff9d6a:warm),1);
        NSString *counts=[NSString stringWithFormat:@"吃掉 %d   ·   隐藏 %d   ·   星章 %d",trip.count,trip.secret,trip.stars];
        if(street)counts=[NSString stringWithFormat:@"吃掉 %d   ·   楼房 %d   ·   灯 %d",trip.count,trip.burgs,trip.stars];
        text(counts,w-132,72,digits(13.7,NSFontWeightMedium),ink(warm),.5);
        if(g.chain>=3&&g.chainTTL>0){
            panel({w-180,102,156,36},8,ink(night,.77));
            text(fmt(@"连吃   ×%d",g.chain),w-165,120,font(14.3,NSFontWeightBold),ink(gold));
            progressLine(w-80,117,42,5,clamp(g.chainTTL/1.67f),gold,ink(warm,.19));
        }
        if(!ui.scoreOnly){
            bool idle=g.idle>2.71f;
            bool dish=trip.lastDish>=0&&g.time-trip.dishAt<2.46f;
            bool casual=rule==venture::Rule::Open;
            if(!trip.done){
                if(street){
                    float meters=len(xy(trip.target-g.p));
                    auto line=trip.readyAt<0?(timed?@"百秒巡街   ·   移动或咬合开始计时":@"灯市新程   ·   朝楼顶橙灯出发"):
                        [NSString stringWithFormat:@"%@    %.0f m     ·     %d / 10",str(venture::stopName(trip.area)),meters,trip.stars];
                    if(trip.readyAt>=0&&g.time-trip.impact<1.18f)line=[NSString stringWithFormat:@"点亮一盏灯    ·    %d / 10",trip.stars];
                    tipBubble(center,49,line,14.8,1,g.time-trip.impact<1.18f);
                }else if(dish){
                    auto& menu=venture::dish(trip.lastDish);
                    tipBubble(center,49,[NSString stringWithFormat:@"发现组合    %@   ·   %@",str(menu.name),str(power(menu.gift).name)],15,1,true);
                }else if(trip.order.type>0){
                    auto lead=[NSString stringWithFormat:@"%@    %d / %d",str(trip.order.title),trip.progress(),trip.targetAmount()];
                    if(trial&&trip.activated==0)lead=[lead stringByAppendingFormat:@"     ·    %@  %@",binding(ui,7),str(venture::useLabel(g.body))];
                    tipBubble(center,49,ticketArt::fit(lead,14.6,std::min(366.,w-589.)),14.6);
                }else if(!trip.gear.count&&(trip.prompt>0||idle||g.time-stop.arrived<3.212f||stop.done()||trip.route.cellar==trip.area)){
                    NSString *call=str(trip.prompt>0?trip.notice:trip.progressText());
                    if(idle&&!stop.done()&&trip.prompt==0)call=str(venture::detail(trip.area));
                    if(trip.route.cellar==trip.area&&trip.elapsed<5.13f)call=@"入口旁边有个藏了东西的箱子";
                    if(casual&&!stop.done())call=@"自由探索    ·    Z 切换体型";
                    tipBubble(center,49,ticketArt::fit(call,14.3,320),14.3,1,stop.done());
                }
                V to=trip.target-g.p;
                float delta=len(xy(to));
                if(!casual&&delta>.48f&&(!trial||trip.guide>=0)&&!g.tow.active()){
                    float cb=dotp(heading(g.viewYaw),to),side=dotp(across(g.viewYaw),to);
                    if(cb<.18f||fabsf(side)>.63f*cb){
                        CGFloat angle=atan2f(side,cb);
                        CGFloat pos=center+(w*.34)*std::clamp(angle/1.97,-1.,1.);
                        NSString *dir=cb<0&&fabsf(side)<.28f?@"回头":side<0?@"‹":@"›";
                        circle(pos,h*.414,14,ink(night,.76),ink(gold,.74));
                        text(dir,pos,h*.414,font(dir.length>1?10:22,NSFontWeightHeavy),ink(gold),.5);
                    }
                }
            }
            panel({23,h-84,240,56},12,ink(night,.86),ink(warm,.34));
            NSString *name=str(power(g.body).name);
            text(name,39,h-63,font(14.5,NSFontWeightSemibold),ink(warm));
            text([NSString stringWithFormat:@"%@   %@",binding(ui,7),str(street?worldPower::verb(g.body):
                     trip.gear.count&&trip.gear.tool!=venture::Linkage::Auger?"甩出":
                     (g.body==Body::Fan||g.body==Body::Pinwheel)?(len2(xy(g.velocity))>.0225f?"吹开":"回吸"):venture::useLabel(g.body))],
                 247,h-63,font(13.4,NSFontWeightBold),ink(gold),1);
            progressLine(39,h-46,207,5,g.charge,g.hornLock>0?0xdca976:0x8acbb5,ink(warm,.37));
            bookButton(ui,OpenPass,@"通票   .",{w-142,h-69,116,39},2,14.6);
            NSString *tip=nil;bool good=false;float alpha=1;
            auto chain=biteRun::hint(g);
            if(trip.done)tip=str(trip.progressText());
            else if(g.tow.active()){
                tip=[NSString stringWithFormat:@"倒车拖动  ·  松开 %@ 甩出  ·  %@ 咬",binding(ui,5),binding(ui,4)];
                good=true;
            }else if(trip.gear.count&&trip.gear.tool!=venture::Linkage::Auger){
                tip=[NSString stringWithFormat:@"%@  ×%d    ·    转身再按 %@ 甩出",
                     trip.gear.tool==venture::Linkage::Sling?@"吊起":@"挂车",trip.gear.count,binding(ui,7)];
                good=true;
            }else if(chain.text&&chain.alpha>.08f){
                tip=str(chain.text);alpha=chain.alpha;good=true;
            }else if(street){
                if(g.focusID>=0&&g.focusTime>0&&g.focusID<int(g.town.size())&&!g.gone(g.focusID)){
                    NSString *where=str(goods(g.scene->sites[g.focusID].kind).name);
                    if(g.available(g.focusID))tip=[NSString stringWithFormat:@"%@   ·   剩 %d 口",where,g.town[g.focusID].hp];
                    else tip=pinLabel(g,g.focusID);
                }else if(g.time-trip.impact<1.56f||g.idle>1.83f||trip.elapsed<5.3f)tip=@"咬开橙灯下的楼    ·    右键找路    ·    Z 缩放";
                else if(g.hintTime>0&&g.powerTip()&&strcmp(g.hint,g.powerTip())==0)tip=Hints::show(str(g.hint),ui.controls);
            }else if(trip.candidate>=0&&trip.candidate<int(trip.props.size())&&g.biting<0){
                const auto& item=trip.props[trip.candidate];
                const auto& info=venture::type(item.part);
                good=trip.eligible(g,item);
                if(good){
                    NSString *move=item.hp>1?[NSString stringWithFormat:@"按住 %@   ·   剩 %d 口",binding(ui,4),item.hp]:
                                              [NSString stringWithFormat:@"%@ 咬",binding(ui,4)];
                    tip=[NSString stringWithFormat:@"%@     %@",str(info.title),move];
                    if(trip.pullable(item)&&trip.elapsed<25&&g.tow.caught==0)
                        tip=[tip stringByAppendingFormat:@"    %@ 夹住",binding(ui,5)];
                }else tip=[NSString stringWithFormat:@"%@还太大   ·   先试小件",str(info.title)];
            }else if(trip.elapsed<4.76f&&g.tow.caught<1&&trip.activated==0&&g.chain<3){
                tip=[NSString stringWithFormat:@"%@   咬住吃     %@   夹住拖    %@   特技",binding(ui,4),binding(ui,5),binding(ui,7)];
            }else if(idle){
                tip=trip.area==venture::Reef?[NSString stringWithFormat:@"按住 %@ 上浮，松开下潜",binding(ui,6)]:@"按 / 转向机关";
            }
            if(tip)tipBubble(center,h-58,ticketArt::fit(tip,14.9,std::min(429.,w-589.)),14.9,alpha,good);
        }
    }
    if(ui.restarting>.01f){
        tipBubble(center,h*.43,@"松开取消重玩",16);
        progressLine(center-48,h*.43+24,96,6,float(ui.restarting),gold,ink(night));
    }
    if(ui.showStats&&ui.details)text(ui.details,w-23,164,digits(12),ink(warm),1,2);
}
