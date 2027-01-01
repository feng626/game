// Loose paper repair slips live for exactly as long as the corresponding
// operation is unfamiliar. Keep the centre and the line of the jaw unobstructed.
void repairSlip(CGFloat x,CGFloat y,CGFloat a,NSString *symbol,NSString *meaning,float age,CGFloat w,float held=0){
    if(age>.51f)return;
    float done=age<0?0:smooth(.066f,.502f,age);
    [NSGraphicsContext saveGraphicsState];
    auto xf=[NSAffineTransform transform];
    [xf translateXBy:x+done*done*41 yBy:y+done*done*108-8.4*sin(done*alley::pi)];
    [xf rotateByDegrees:a+18*done];
    [xf concat];
    auto f=font(13.2,NSFontWeightBold);
    CGFloat l=width(symbol,f)+18;
    w=std::max(w,l+width(meaning,font(13.7,NSFontWeightSemibold))+23);
    CGFloat b=-w/2;
    panel({b+1,-17,w,40},4,ink(0x190f09,.34));
    panel({b,-20,w,40},4,ink(0xffe8b8),ink(0x743e20,.72),.92);
    segment(b+4,-15,w-8,0,ink(0xd37248,.66),.82);
    segment(b+4,15,w-8,0,ink(0xc08754,.55),.82);
    for(int j=-12;j<=12;j+=4)circle(b+l,j,.71,ink(0x94623b,.73));
    text(symbol,b+l*.5,.3,f,ink(red),.5);
    text(meaning,b+l+(w-l)*.5,.1,font(13.7,NSFontWeightSemibold),ink(green),.5);
    if(held>0&&age<0){
        CGFloat run=(w-l-18)*held;
        segment(b+l+9,11,run,0,ink(0xb74427),2);
        circle(b+l+9+run,11,1.78,ink(red));
    }
    if(age>=0)stampMark(w*.5-15,-6,16,@"会了");
    [NSGraphicsContext restoreGraphicsState];
}
bool firstLessons(CGFloat w,CGFloat h,HUDView* ui,const Game& g){
    const auto& e=g.ear;
    if(e.returning||g.afterBarrier()||(ui.trial&&ui.trial->active()))return false;
    float now=g.time;
    CGFloat bottom=h-46;
    bool move=e.walked<0||now-e.walked<.51f;
    bool chomp=e.taken>=0?now-e.taken<.51f:
        g.starting()&&!g.walkingBite&&!g.receiving()&&g.manualGoal<0&&!plan::valid(g.paper.pin);
    if(move||chomp){
        // Keep both tickets beside the box. When one is done the other
        // stays put, clear of the latch and the moving lower jaw.
        CGFloat left=std::max<CGFloat>(w*.212,172);
        CGFloat right=std::min<CGFloat>(w*.784,w-112);
        if(move)repairSlip(left,bottom,-2,@"W A S D",@"移动",e.walked<0?-1:now-e.walked,118);
        bool tapped=e.taken<0&&!g.heldJaw&&(g.swallowed>0||g.radioBox.hit>=0);
        if(chomp)repairSlip(right,bottom,1.7,@"左键 / J",tapped?@"按住就能连咬":@"按住连咬",e.taken<0?-1:now-e.taken,174,g.hold);
        return true;
    }
    if(g.hintTime>0||g.lost())return false;
    if(!g.tow.caught&&g.dial.found<0&&len2(g.p-dial::center())<.172f){
        V lip=O;
        if(g.dialTarget(g.mouth(),lip,true)>=0){
            repairSlip(w*.5,bottom,-1.2,@"K + S",@"夹住木瓣往后拉",-1,196);
            return true;
        }
    }
    // Once the teeth have cut the threshold, finish that lesson before
    // offering a jump. Use the same four stages as the workshop gauge.
    if(g.fractured>0&&g.fractured<4&&g.p.y>-.62f&&g.p.y<0&&
       g.grounded&&cosf(g.yaw)>.42f&&fabsf(g.p.x-g.joinery.gap)<.35f){
        auto gauge=workshopGauge(g);
        if(gauge.kind==WorkshopGauge::Threshold){
            repairSlip(w*.5,bottom,-.94,@"左键 / J",fmt(@"连咬门槛  %d / 4",gauge.filled),
                       -1,191,float(gauge.filled)/gauge.slots());
            return true;
        }
    }
    if(g.time-g.morphed<2.2f)return false;
    if(g.time-g.morphed<8.6f&&market::hasTrick(g)&&(e.used<0?market::trickReady(g):now-e.used<.51f)){
        repairSlip(w*.5,bottom,-1.35,@"B",g.projectorBus()?@"放映定格":@"试试特技",e.used<0?-1:now-e.used,123);return true;
    }
    if((g.stage()==Stage::Ramp||g.stage()==Stage::Exit||g.sideGoal())&&(e.leapt<0||now-e.leapt<.51f)){
        repairSlip(w*.5,bottom,1.21,@"空格",@"起跳，再按下砸",e.leapt<0?-1:now-e.leapt,184);return true;
    }
    return false;
}
// Enamel badges punched into the tuning dial and the little odometer.
// Reuse the same face when the toy changes from a target to the player.
void pocketBadge(CGFloat x,CGFloat y,Body kind){
    auto brass=ink(0xffd478),ivory=ink(warm),dark=ink(0x2d2821),lacquer=ink(0xc43a24);
    if(kind==Body::WindMouse){
        for(int s:{-1,1}){
            circle(x+s*8.1,y-4.1,5.3,ink(0xffad4e),brass,1.1);
            circle(x+s*8.1,y-4.1,3.05,ink(0xcf5937));
            circle(x+s*2.52,y-12,2.67,nil,brass,1.32);
        }
        segment(x,y-10,0,4,brass,1.54);
        circle(x,y+2,9,ink(0xffad45),brass,1);
        for(int s:{-1,1}){
            circle(x+s*2.97,y+.22,1.58,dark);
            circle(x+s*2.41,y+5.47,3.6,ivory);
        }
        circle(x,y+4.06,2.14,dark);
    }else if(kind==Body::Toy||kind==Body::Coach){
        for(int s:{-1,1})panel({x+s*7-2.4,y+6,4.8,6},1.4,dark,brass,.88);
        panel({x-11.2,y-11.1,22.4,20.7},4.3,ivory,brass,1);
        panel({x-10.7,y-.78,21.4,9.44},2.9,lacquer);
        for(int s:{-1,1}){
            panel({x+s*4.64-4,y-8.6,8,7.6},1.43,ink(0x284440));
            circle(x+s*7.1,y+3.77,1.96,ivory);
        }
        segment(x-6.3,y+7,12.6,0,brass,1.22);
        bolt(x,y+3,3.76,brass);
    }else bolt(x,y,12.4,ink(0xffe59b));
}
Badge radioReturns(CGFloat w,CGFloat h,HUDView *ui,const Game& g,Badge primary){
    const bool survey=g.receiving(),nightfall=g.docks.dusk>.5f;
    int main=-1;float age=g.time-g.ear.cast;
    NSPoint used[4];int count=0;
    if(survey)for(int i=0;i<g.ear.count;i++){
        auto slot=g.ear.stations[i];
        float t=age-slot.eta;if(t<0)continue;
        auto tag=g.station(i);if(!tag.valid)continue;
        bool leading=main<0;
        if(leading){primary=tag;main=i;}
        V q=g.camera.project(tag.point);
        if(q.z<=0||q.x<.067f||q.x>.933f||q.y<.176f||q.y>.787f)continue;
        CGFloat x=w*q.x,y=h*q.y;
        bool skip=false;
        for(int k=0;k<count;k++)if(hypot(x-used[k].x,y-used[k].y)<43)skip=true;
        if(skip)continue;
        used[count++]={x,y};
        float alpha=(1.f-smooth(2.96f,3.67f,age))*smooth(.0f,.1f,t);
        float fade=smooth(0,.5f,t);
        unsigned hue=nightfall?0x89ffe3:0xffdc82;
        bool fresh=slot.cabinet&&!g.has(Body::Radio);
        if(slot.lot>=0){
            Body kind=goods(g.scene->sites[slot.lot].kind).form;
            fresh=kind!=Body::Case&&!g.has(kind);
        }
        if(fresh)hue=nightfall?0xffd277:0x93ffda;
        else if(slot.place>=0||slot.ticket>=0)hue=0xffbb75;
        CGFloat rad=(leading?9.4:5.1)+1.1*sin(t*5.8);
        circle(x,y,rad+24*fade,nil,ink(hue,(1-fade)*alpha),1.75);
        circle(x,y,rad,nil,ink(0x301909,.55*alpha),3.7);
        circle(x,y,rad,nil,ink(hue,alpha),1.95);
        if(fresh){
            path({{x,y-5},{x+1.57,y-1.57},{x+5.5,y},{x+1.57,y+1.57},{x,y+5},{x-1.57,y+1.57},{x-5.5,y},{x-1.57,y-1.57}},ink(hue,alpha));
        }
        if(!leading)continue;
        NSString *line=fresh?[NSString stringWithFormat:@"新变身   %@",str(tag.name)]:str(tag.name);
        auto f=font(13.7,NSFontWeightSemibold);
        auto size=[line sizeWithAttributes:@{NSFontAttributeName:f}];
        CGFloat ww=size.width+24,tx=std::clamp(x,ww*.5+9,w-ww*.5-9);
        CGFloat half=12,ty=y-31;
        if(g.afterBarrier()&&g.brokenShop()&&!(ui.trial&&ui.trial->active())){
            // Leave the ring on the boat. Try the other side of the ring
            // before relying on the same name already shown beside the dial.
            half=std::max(half,ceil(size.height*.5)+1);
            CGFloat clearY=0;
            if(tx-ww*.5<(g.time-g.morphed<2.16f?322.f:253.f)){
                clearY=g.chain>=5&&g.chainTTL>0?180:128;
                if(g.growth>.08f&&g.pickup[0])clearY=g.chain>=5?216:174;
            }else if(tx+ww*.5>w-266)clearY=105;
            ty=y-19-half;
            if(ty-half<clearY)ty=y+19+half;
            if(ty-half<clearY)continue;
        }
        panel({tx-ww*.5,ty-half,ww,2*half},7,ink(night,alpha*.85),ink(hue,alpha*.72),.96);
        text(line,tx,ty,f,ink(hue,alpha),.5);
    }
    Badge glimpse=(ui.trial&&ui.trial->active())?Badge{}:firstWindup(g);
    if(glimpse.valid)primary=glimpse;
    if(!glimpse.valid&&g.starting()&&!survey&&!g.lost())return primary;
    // A brass receiver needle always points to the selected signal, including
    // behind the player. In open terrain the normal map takes over when needed.
    bool map=(g.afterBarrier()||g.inYard())&&(!survey&&(g.lost()||g.manualGoal>=0||g.candleRun||g.orchardRun));
    if(map){radar(87,h-96,ui,g,primary);return primary;}
    CGFloat x=66,y=h-66,r=33;
    bool hot=ui.hover==FindSignal;
    auto face=ink(night,hot?.99:.85),brass=ink(0xf4c26d,.912);
    circle(x,y+3,r+1,ink(0x190d04,.28));
    circle(x,y,r,face,brass,1.24);
    circle(x,y,r-4,nil,ink(0x9c8c62,.59),.9);
    for(int i=0;i<24;i++){
        CGFloat a=alley::pi*i/12,c=cos(a),s=sin(a),d=i%3==0?4.5:1.82;
        segment(x+26*c,y+26*s,-d*c,-d*s,ink(warm,i%3?.46:.91),1.13);
    }
    float angle=0;
    if(primary.valid){
        auto d=xy(primary.point-g.p);
        angle=atan2f(dotp(d,across(g.viewYaw)),dotp(d,heading(g.viewYaw)));
    }
    if(survey&&age<.41f)angle+=alley::pi*2*(1-smooth(0,.41f,age));
    auto at=[&](float u,float f){return NSPoint{x+cos(angle)*u+sin(angle)*f,y+sin(angle)*u-cos(angle)*f};};
    auto tint=ink(survey?(nightfall?0x83ffce:0xffe794):0xf57039);
    path({at(-3.28,4),at(0,26.5),at(3.28,4)},tint,brass,.77);
    circle(x,y,glimpse.valid?17.88:10.3,ink(green),brass,.9);
    if(glimpse.valid){
        pocketBadge(x,y+1,Body::WindMouse);
    }else if(!survey&&!plan::valid(g.paper.pin)&&g.manualGoal<0&&g.stage()==Stage::Find){
        text(@"?",x,y-.62,digits(14.5),ink(warm),.5);
    }else bolt(x,y,6.9,ink(gold));
    [ui hot:FindSignal rect:{x-r-4,y-r-4,2*r+8,2*r+8}];
    if(survey||hot||g.lost()||(g.time>5&&g.time<13&&g.ear.cast<0&&g.idle>.71f)){
        NSString *title=survey&&primary.valid?str(primary.name):@"点右键找下一口";
        auto f=font(13,NSFontWeightBold);
        CGFloat w2=width(title,f)+16;
        panel({x+23,y+9,w2,23},8,face,ink(gold,.51),.8);
        text(title,x+31,y+20.5,f,ink(warm));
        [ui hot:FindSignal rect:{x+23,y+9,w2,23}];
    }
    return primary;
}
