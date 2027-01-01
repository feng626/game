// A diagram from the repairman's notebook. World +Y is uphill on paper.
void blueprint(HUDView* ui,const Game& g){
    constexpr NSRect area={36,87,574,444};
    const int page=std::clamp(int(ui.floorPage),0,2),rows=plan::rows(page);
    const int hover=ui.hover-RoomMark;
    const int row=plan::floorOf(hover)==page?plan::lineOf(hover):
        std::clamp(int(ui.floorChoice),0,rows-1);
    const int goal=plan::number(page,row);
    const bool here=page==g.floorNumber();
    NSString *names[]={@"修理铺",@"走马灯阁",@"发条天井"};
    NSString *levels[]={@"01   一层",@"02   夹层",@"03   后院"};
    CGFloat s=page==0?44.7:page==1?90.:65.;
    const CGFloat cx=323.,cy=329.;
    const float centerY=page==0?backWall*.5f:page==1?(cinema::front+cinema::back)*.5f:(sillY+yardEnd)*.5f;
    auto point=[&](V q)->NSPoint{return {cx+q.x*s,cy-(q.y-centerY)*s};};
    auto box=[&](V q,CGFloat dx,CGFloat dy)->NSRect{
        auto a=point(q);return {a.x-dx*s*.5,a.y-dy*s*.5,dx*s,dy*s};
    };
    auto line=[&](V a,V b,NSColor* paint,CGFloat w){
        auto t=point(a),u=point(b);segment(t.x,t.y,u.x-t.x,u.y-t.y,paint,w);
    };
    auto pip=[&](V p,CGFloat r,NSColor *c){
        auto a=point(p);circle(a.x,a.y,r,c);
    };
    NSColor *floorInk=ink(0x205450),*card=ink(0x143c3c),*inner=ink(0x9bd8b9,.56);
    NSColor *edge=ink(0xeddbad),*outline=ink(0x0e302f),*brass=ink(gold);
    panel(area,11,card,ink(green),1.5);
    [NSGraphicsContext saveGraphicsState];
    [[NSBezierPath bezierPathWithRoundedRect:area xRadius:11 yRadius:11] addClip];
    for(int j=-12;j<=12;j++)segment(cx+j*23,88,0,442,ink(0x99e2cd,j%4?.052:.12),.75);
    for(int j=-11;j<=10;j++)segment(36,cy+j*23,574,0,ink(0x99e2cd,j%4?.052:.12),.75);
    constexpr unsigned paperInk=0xbee8ca;
    segment(49,140,547,0,ink(paperInk,.36),.8);
    for(int i=0;i<3;i++){
        CGFloat x=48.+117*i;
        bookButton(ui,ShopMap+i,names[i],{x,98,109,32},page==i?3:2,13.7);
        if(g.floorNumber()==i)circle(x+9,114,3.25,ink(page==i?red:gold));
    }
    bookButton(ui,TownMap,@"老街图    空格",{458,98,139,32},2,13.6);
    CGFloat half=page==1?(cinema::right-cinema::left)*.5f:shopHalf;
    float low=page==1?cinema::back:page==2?yardEnd:backWall;
    float high=page==1?cinema::front:page==2?sillY:0;
    auto rect=box(v(page==1?(cinema::right+cinema::left)*.5f:0,centerY),half*2,high-low);
    panel(NSOffsetRect(rect,0,5),3,ink(0x0a2524,.66));
    panel(rect,3,floorInk,edge,2.5);
    panel(NSInsetRect(rect,4,4),1,nil,ink(paperInk,.22),1);
    for(int j=1;j<30;j++){
        float y=low+.25f*j;
        if(y<high)line(v(-half+.086f,y),v(half-.086f,y),ink(paperInk,.094),.65);
    }
    auto hatch=[&]{
        float y=page==0?backWall:sillY;
        line(v(-hatchHalf,y),v(hatchHalf,y),floorInk,5.2);
        for(int i=0;i<bars;i++){
            for(int j=0;j<splinters;j++)if(!g.yard.missing(i,j)){
                V q=v(barCenter(i),y+.063f*(j-1));
                panel(box(q,.125,.059),.6,ink(j==2?0xae7e4d:0xe9ba75));
            }
        }
    };
    auto lift=[&]{
        if(!g.hasLoft()||g.toyHunt)return;
        auto liftZone=box(cinema::lift,cinema::well*2,cinema::well*2);
        panel(liftZone,4,ink(0x153839),ink(0xe4c678),1.6);
        auto p=point(cinema::lift);
        circle(p.x,p.y,cinema::well*s*.69,nil,ink(0xb2a270),.85);
        for(int dir:{-1,1}){
            CGFloat delta=dir*s*.136;
            path({{p.x,p.y+delta*1.55},{p.x-5.5,p.y+delta*.59},{p.x+5.5,p.y+delta*.59}},brass);
        }
    };
    if(page==0){
        hatch();lift();
        // The studio shares the workshop's west wall. Mirror the exact cells
        // and door angle here so the paper also describes a return route.
        {
            namespace photo=alley::darkroom;
            const auto& st=g.studio;
            const float left=-5.82f,right=photo::inner;
            const auto studio=box(v((left+right)*.5f,-2.72f),right-left,5.44f);
            panel(NSOffsetRect(studio,0,5),2,ink(0x0a2524,.66));
            panel(studio,2,ink(0x2b6153),edge,2.5);
            auto timber=ink(0xe0ac72,.8);
            for(int i=0;i<17;i++){
                float x=left+.15f+i*.183f;
                line(v(x,-2.63f),v(x,-5.38f),ink(0xffddab,.13),.9);
            }
            const auto oak=photo::tree;
            panel(box(oak,1.29f,1.29f),5,ink(0x103b35),ink(0x89b899,.86),1.3);
            for(int i=0;i<7;i++){
                float a=i*(2*alley::pi/7.f);
                V q=oak+v(cosf(a),sinf(a))*.266f;
                pip(q,12.5,ink(i%2?0x408764:0x549365));
            }
            pip(oak,10.2,ink(0x6f9e64));
            pip(oak,4.1,ink(0xb87f49));
            panel(box(v(-5.574f,-1.46f),.388f,1.84f),2,ink(0x683e32),timber,1.15);
            for(int i=0;i<4;i++)pip(v(-5.574f,-2.15f+i*.46f),2.13,timber);
            for(int i=0;i<8;i++){
                for(int j=0;j<3;j++){
                    const float y=photo::back+(i+.5f)*photo::span;
                    auto plate=box(v(right+(j-1)*.049f,y),.052,photo::span-.009f);
                    panel(plate,.45,st.missing(i+j*8)?floorInk:ink(j==1?0xffce89:0xd47955));
                }
            }
            auto wall=point(v(right+.192f,(photo::back+photo::front)*.5f));
            if(st.intact()){
                panel({wall.x-6,wall.y-4,12,8},1.5,edge,outline,.5);
                circle(wall.x,wall.y,2.9,card);
            }
            line(v(photo::doorX-photo::jamb,0),v(photo::doorX+photo::jamb,0),card,6);
            for(int side:{-1,1}){
                M pivot=photo::hinge(side,st.swing(g.time));
                line(pt(pivot),pt(pivot,-X*side*photo::jamb),timber,3.);
            }
            auto label=point(v(-4.38f,-.419f));
            text(@"照相馆",label.x,label.y,font(12.6,NSFontWeightBold),ink(0xffedcd),.5);
        }
        // The two shutters and the falling bottle icons on the paper
        // share the world state. The dot on the track is the loose ball.
        {
            const auto& f=g.soda;
            const float left=fizz::inside,right=fizz::farWall;
            const auto room=box(v((left+right)*.5f,fizz::rear*.5f),right-left,-fizz::rear);
            panel(NSOffsetRect(room,0,5),2,ink(0x0a2524,.66));
            panel(room,2,ink(0x19565b),edge,2.5);
            for(int i=1;i<7;i++)line(v(left+.443f*i,-.08f),v(left+.443f*i,fizz::rear+.08f),ink(0xb2ffdd,.103),.8);
            for(int i=1;i<12;i++)line(v(left+.09f,-.447f*i),v(right-.09f,-.447f*i),ink(0xb2ffdd,.103),.8);
            auto shutter=[&](V a,V b,float lift){
                line(a,b,card,6);
                if(lift<.95f){
                    line(a,b,ink(0xde8450,1-.72*lift),4.3);
                    for(int n=1;n<6;n++)pip(mix(a,b,n/6.f),1.07,ink(0xffedb3,.9-.6*lift));
                }else{
                    for(int n=1;n<6;n++)pip(mix(a,b,n/6.f),1.4,ink(0x82efba));
                }
            };
            shutter(v(left,fizz::back),v(left,fizz::front),f.open(g.time));
            shutter(v(fizz::left,0),v(fizz::right,0),f.street(g.time));
            int hues[]={0xf69b64,0xf4d975,0x7de4c6};
            for(int n=0;n<fizz::bottles;n++){
                V at=fizz::spot(n);
                const auto& pin=f.pins[n];
                V top=at+pin.dir*(.5f*sinf(pin.angle));
                line(at,top,ink(hues[n]),7.5);
                pip(at,7.5,outline);pip(at,6.3,ink(hues[n]));
                pip(top,2.87,pin.open>=0?outline:edge);
            }
            pip(f.ball.p,6,outline);pip(f.ball.p,4.85,ink(0x99dff3));
            pip(f.ball.p+v(-.047f,.036f),1.6,ink(warm));
            V c=v(chime::x(0),chime::y(0));
            line(c-Y*.515f,c+Y*.515f,ink(0xf1c575),4.8);
            for(int n:{0,1})if(!g.trays[0].down(n)){
                V foot=pt(chime::base(0),chime::anchor(n));
                pip(foot,4.47,outline);pip(foot,3.67,ink(red));
            }
            auto label=point(v(4.206f,-.407f));
            text(@"汽水铺",label.x,label.y,font(12.6,NSFontWeightBold),ink(0xffedcd),.5);
        }
        // The two exits show the current opening, even when only one course
        // of boards has been chewed out.
        line(v(-doorHalf,0),v(doorHalf,0),card,6);
        for(int i=0;i<wicket::columns;i++)for(int j=0;j<wicket::rows;j++){
            V a=wicket::panel(i,j);a.y=(j-2.5f)*.039f;
            panel(box(a,wicket::width-.008,.036),.4,g.inset.missing(wicket::slot(i,j))?outline:ink(0x73b68a));
        }
        for(int side:{-1,1}){
            V root=v(side*doorHalf,0);
            V edgePos=root+v(-side*.855f*cosf(g.door*1.48f),-.855f*sinf(g.door*1.48f));
            line(root,edgePos,inner,4);
        }
        M drawer=bin::cabinet();
        for(int i=0;i<bin::total;i++){
            bool open=g.kit.opened[i]>=0;
            V a=bin::handle(i)-Y*(open?.213f:0);
            V p=pt(drawer,a);
            auto xy=[&](float x,float y){return point(pt(drawer,a+v(x,y)));};
            path({xy(-.21,0),xy(.21,0),xy(.21,.6),xy(-.21,.6)},ink(0x463d2c),ink(bin::colours[i]),1.65);
            pip(p,2.34,ink(open?0xfcedcd:bin::colours[i]));
        }
        if(g.fall<0){
            panel(box(stoolCenter(),.949,.653),4,ink(0x975e40,.7),ink(0xf0ba77),1.35);
            for(int j=0;j<4;j++)pip(g.foot(j),3,ink(0xf1d69e));
        }else panel(box(v(0,g.boardY),.958,.566),3,ink(0x97673b),edge,1.2);
        panel(box(v(radio::x,-3.482),1.64,1.26),2,ink(0x263a34,.32),inner);
        if(g.receiver()){
            panel(box(v(radio::x,(radio::y+radio::back)*.5f),radio::half*2,radio::y-radio::back),4,outline,inner,1.3);
            for(int j:{-1,1})if(g.radioBox.pulled[j>0]<0)pip(v(radio::x+j*.441f,radio::y),3,brass);
            for(int i=0;i<radio::cols;i++){
                float x=radio::x+((i+.5f)/radio::cols-.5f)*.88f;
                if(!g.grilleOpen(x,0,.019,.104))pip(v(x,radio::y),1.3,brass);
            }
        }
    }else if(page==1){
        lift();
        panel(box(cinema::lantern,.502,.474),4,outline,edge,1.2);
        if(!g.reelRun&&!g.toyHunt){
            auto exit=point(marquee::hinge);
            CGFloat w=marquee::half*s;
            NSColor* runway=g.movie.all()?brass:inner;
            for(int sign:{-1,1})segment(exit.x+sign*w,exit.y,0,-19,runway,1.9);
            for(int k=1;k<=4;k++)segment(exit.x-w,exit.y-k*4,w*2,0,runway,1.3);
        }
        for(int i=0;i<cinema::columns;i++)for(int j=0;j<cinema::rows;j++){
            int k=i+cinema::columns*j;
            V q=cinema::at(k);q.y+=.033f*(j-2.5f);
            panel(box(q,cinema::dx-.013,.031),.25,g.movie.lost(k)?outline:ink(0xffe8b5,.82));
        }
        for(int i=0;i<cinema::parts;i++){
            V a=cinema::board(i);
            panel(box(a,cinema::width-.013,cinema::length-.012),.5,
                g.movie.broken>=0?outline:ink((i/11+i%11)%2?0x907349:0x816239));
        }
        if(g.movie.cracked>=0&&g.movie.broken<0){
            for(int i=0;i<5;i++){
                V d=heading(i*1.275f)*.222f;
                line(g.movie.hammer,g.movie.hammer+d,outline,1.55);
            }
        }
        if(g.movie.broken>=0)text(@"↓  一层",cx,point(cinema::heart).y+38,font(12),ink(0xe5ce9c),.5);
    }else{
        hatch();
        for(int j=0;j<dominoCount;j++){
            V orientation=heading(tileYaw(j));
            V longEdge=across(tileYaw(j))*.099f;
            V q=tileBase(j)+orientation*(g.yard.swing[j]*.051f);
            line(q-longEdge,q+longEdge,ink(j%3==0?0xf8956c:j%3==1?0xfbd277:0x82c89a),g.yard.swing[j]>.64f?2.:4.);
        }
        auto drum=point(courtGong());
        circle(drum.x,drum.y,8.6,outline,brass,1.5);circle(drum.x,drum.y,2.7,brass);
    }
    if(page!=1){
        for(auto& f:g.food){
            if(f.eaten>=0||fabsf(f.p.x)>shopHalf||f.p.y>high||f.p.y<low)continue;
            bool large=f.kind==CableDrum||f.kind==Basin;
            pip(f.p,large?foodR[f.kind]*s:f.kind==Marble?2.92:1.86,
                large?ink(0x092f32,.81):ink(f.kind==Marble?0xffbf6b:0x89debb,.87));
        }
    }
    const Badge target=g.nextRoom(goal);
    const bool allowed=g.canPinRoom(goal);
    NSPoint origin=point(g.p);
    if(here&&allowed&&target.valid){
        auto route=g.starting()?std::vector<V>{g.p,target.point}:g.roomPath(target.point);
        [NSGraphicsContext saveGraphicsState];
        NSRectClip(NSMakeRect(46,145,552,373));
        for(size_t j=1;j<route.size();j++){
            auto a=point(route[j-1]),b=point(route[j]);
            CGFloat length=hypot(b.y-a.y,b.x-a.x);
            segment(a.x,a.y,b.x-a.x,b.y-a.y,ink(0x072c2c,.72),4.9);
            int pieces=std::max(1,int(round(length/7.6)));
            for(int k=0;k<pieces;k++){
                CGFloat t=(k+.5)/pieces;
                circle(a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,1.87,brass);
            }
        }
        if(!route.empty()){
            NSPoint tip=point(route.back());
            circle(tip.x,tip.y,6.25,nil,brass,1.4);
        }
        [NSGraphicsContext restoreGraphicsState];
    }
    // Stable label placement. Keep the reel to the right of the lift
    // selectable and fan out labels when the toys bunch up at the gong.
    NSPoint markers[plan::perFloor+3]={};
    for(int i=0;i<rows;i++){
        int keyID=plan::number(page,i);
        auto place=g.roomPlace(keyID);
        if(!place.valid)continue;
        NSPoint a=point(place.point),b=a;
        a.x=std::clamp(a.x,58.,588.);
        a.y=std::clamp(a.y,153.,511.);
        for(int attempt=0;attempt<68;attempt++){
            CGFloat rad=attempt?(24.+12.*((attempt-1)/10)):0;
            CGFloat phi=attempt*(2*alley::pi/10.f)+i*.736;
            b={a.x+rad*cos(phi),a.y+rad*sin(phi)};
            if(b.x<69||b.x>577||b.y<161||b.y>497)continue;
            bool clear=!here||hypot(origin.x-b.x,origin.y-b.y)>34;
            for(int j=0;j<i;j++)clear=clear&&hypot(markers[j].x-b.x,markers[j].y-b.y)>33;
            if(clear)break;
        }
        markers[i]=b;
        if(hypot(a.x-b.x,a.y-b.y)>2.){
            segment(a.x,a.y,b.x-a.x,b.y-a.y,outline,3.3);
            segment(a.x,a.y,b.x-a.x,b.y-a.y,edge,1.);
            circle(a.x,a.y,2.45,edge,outline,.82);
        }
    }
    for(int i=0;i<rows;i++){
        int keyID=plan::number(page,i);
        auto b=markers[i];if(!b.x)continue;
        bool active=i==row,pinned=g.paper.pin==keyID,done=g.roomDone(keyID);
        bool free=g.canPinRoom(keyID);
        CGFloat r=active?13.25:11.5;
        circle(b.x,b.y+2,r,ink(0x012423,.87));
        if(pinned||active)circle(b.x,b.y,r+3,nil,ink(pinned?0xf88c64:gold),1.42);
        circle(b.x,b.y,r,ink(!free?0x285554:active?gold:pinned?red:sheet),outline,1.3);
        text(done?@"✓":fmt(@"%d",i+1),b.x,b.y-.4,digits(13.7,NSFontWeightHeavy),
             ink(!free?0xb1dac8:pinned&&!active?warm:night),.5);
        if(free)[ui hot:RoomMark+keyID rect:NSMakeRect(b.x-16,b.y-16,32,32)];
    }
    if(here){
        V f=heading(g.viewYaw),r=across(g.viewYaw);
        auto local=[&](float x,float y)->NSPoint{
            V q=r*x+f*y;return {origin.x+q.x,origin.y-q.y};
        };
        path({local(-9,6),local(-8,13),local(0,20),local(8,13),local(9,6)},brass,outline,1.5);
        circle(origin.x,origin.y,9.3,outline,ink(warm),1.6);
        circle(origin.x,origin.y,5.5,ink(0x7ae5ae));
    }
    segment(54,501,s,0,ink(paperInk),1.2);
    for(int i=0;i<=4;i++)segment(54+s*i*.25,501,0,i%2?-3.5:-6,ink(paperInk),1.2);
    text(@"1 m",54,513,digits(10.5),ink(paperInk));
    text(levels[page],591,511,font(11.8,NSFontWeightBold),ink(paperInk),1);
    [NSGraphicsContext restoreGraphicsState];

    text(names[page],638,102,font(23,NSFontWeightHeavy),ink(green));
    text(here?@"你在这里":[@"你在" stringByAppendingString:names[g.floorNumber()]],
         958,104,font(13.1,NSFontWeightSemibold),ink(here?green:mid),1);
    panel({637,128,326,107},10,ink(green));
    circle(661,153,12.5,brass);
    text(fmt(@"%d",row+1),661,153,digits(14.5),ink(night),.5);
    text(str(plan::keys[goal].place),682,152,font(17.3,NSFontWeightBold),ink(warm));
    text(str(plan::keys[goal].clue),652,181,font(14.3),ink(warm));
    NSString* next=nil;
    if(g.roomDone(goal))next=@"已经完成";
    else if(!allowed)next=page==1&&g.size>.81f?@"升降台装不下现在的你":@"这次行程暂不开放";
    else if(target.valid)next=[@"下一步   " stringByAppendingString:str(target.name)];
    else next=@"站稳之后再出发";
    text(next,652,210,font(13,NSFontWeightSemibold),brass);
    for(int i=0;i<rows;i++){
        int keyID=plan::number(page,i);
        bool chosen=i==row,pinned=keyID==g.paper.pin,done=g.roomDone(keyID),free=g.canPinRoom(keyID);
        CGFloat step=rows>8?29.13:rows>7?32.89:rows>6?37.85:43.6;
        CGFloat y=(rows>6?261.:264.)+i*step;
        NSRect button={637,y-step*.5+1,326,step-2};
        if(chosen)panel(button,7,ink(0xefd7a4));
        else segment(642,y+step*.5,316,0,ink(rule,.78),.72);
        circle(659,y,11.5,ink(free?chosen?green:red:0xc4b590));
        text(done?@"✓":fmt(@"%d",i+1),659,y-.3,digits(12.5),ink(warm),.5);
        text(str(plan::keys[keyID].place),682,y,font(15,NSFontWeightSemibold),ink(free?green:mid));
        if(!done&&keyID==plan::Soda)text(fmt(@"%d / 3",g.soda.down()),823,y,digits(12),ink(mid),.5);
        if(!done&&keyID==plan::FilmSet)text(fmt(@"%d / 3",g.movie.total()),823,y,digits(12),ink(mid),.5);
        if(!done&&keyID==plan::Shell)text(fmt(@"%d / 3",int(g.radioBox.pulled[0]>=0)+int(g.radioBox.pulled[1]>=0)),823,y,digits(12),ink(mid),.5);
        NSString *state=done?@"已完成":!free?@"未开放":pinned?@"取消标记":chosen?@"标记   ↵":@"标记";
        text(state,951,y,font(12.7,NSFontWeightSemibold),ink(free?red:mid),1);
        if(free)[ui hot:RoomMark+keyID rect:button];
    }
    if(g.paper.pin>=0&&plan::valid(g.paper.pin))
        text([@"正前往    " stringByAppendingString:str(plan::keys[g.paper.pin].place)],641,524,font(12.9),ink(red));
    else text(@"标记后，路口会出现下一步提示",641,524,font(12.5),ink(mid));
    circle(45,570,5.8,ink(0x79d5a6),ink(green),1.8);text(@"你",58,570,font(13.4),ink(green));
    for(int i=0;i<3;i++)circle(100+7*i,570,2.16,ink(0xb1691c));
    text(@"路线",124,570,font(13.4),ink(green));
    circle(190,570,3,ink(0x448778));text(@"零件",199,570,font(13.4),ink(green));
    text(@"←  →  换层       ↑  ↓  选地点       回车标记       空格切换老街",266,570,font(13.4),ink(mid));
    if(g.manualGoal>=0||plan::valid(g.paper.pin))bookButton(ui,Forget,@"恢复主线",{826,551,137,39},1,13.6);
}
