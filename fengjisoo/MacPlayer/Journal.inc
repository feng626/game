// All journal drawings use a 1000 x 614 ticket. Hotspots share the exact transform.
void displayAlbum(HUDView* ui,const Game& g){
    int selection=std::clamp(ui.chosen,0,bodyCount-1);
    int group=ui.pass?ui.pass->filter:passes::All;
    passes::ModelList ids(g,group,ui.pass?&ui.pass->record:nullptr);
    if(!ids.count)ids=passes::ModelList(g,passes::All,nullptr);
    int page=ids.row(selection)/12;
    text([NSString stringWithFormat:@"变身图鉴    %d / %d",g.formCount(),bodyCount],37,97,font(21,NSFontWeightBold),ink(green));
    NSArray *chapters=@[@"修理铺与街巷",@"江船与奇遇",@"老物件",@"花灯夜市",@"车轮与游园",@"海上奇遇",@"晴空航线",@"发条天井",@"山坡橘园"];
    if(ui.pass){
        NSArray *category=@[@"全部",@"已得",@"待寻",@"有章",@"试炼",@"水上",@"空中",@"室内",@"陆上"];
        for(int tag=0;tag<passes::Filters;tag++){
            NSRect choice={37.+64.51*tag,116,61,26};
            passes::ModelList hits(g,tag,&ui.pass->record);
            if(!hits.count){
                text(category[tag],NSMidX(choice),NSMidY(choice),font(12.6),ink(mid,.53),.5);
            }else bookButton(ui,FormGroup+tag,category[tag],choice,tag==group?2:0,12.6);
        }
    }
    NSString *chapter=group==passes::All?chapters[page]:fmt(@"筛选    %d 种",ids.count);
    text(chapter,463,98,font(14,NSFontWeightSemibold),ink(mid),1);
    bookButton(ui,Previous,@"‹",{484,82,30,30},0,22);
    text([NSString stringWithFormat:@"%d / %d",page+1,(ids.count+11)/12],548,97,digits(14),ink(green),.5);
    bookButton(ui,Next,@"›",{583,82,30,30},0,22);
    for(int j=0;j<12;j++){
        if(page*12+j>=ids.count)break;
        int i=ids.at(page*12+j);
        Body b=Body(i);
        bool obtained=g.has(b),active=selection==i;
        CGFloat x=37+146*(j%4),y=ui.pass?149+128*(j/4):127+138*(j/4);
        NSRect r={x,y,137,ui.pass?122.:127.};
        panel(r,8,ink(active?green:ui.hover==Form+i?0xfff7db:0xf5e5c4),ink(active?green:rule),active?2.45:1);
        panel({x+5,y+5,127,72},5,ink(0xf4ebcd));
        drawPortrait(ui,i,{x+5,y+5,127,71.44},obtained?1:.26);
        if(!obtained){
            circle(x+68.5,y+41,13.7,ink(night,.68));
            text(@"?",x+68.5,y+40,digits(18),ink(sheet),.5);
        }
        NSString* name=b==Body::Toy&&g.lionReady()&&!g.movie.all()?@"橘狮号":str(power(b).name);
        text(name,x+68.5,y+92,font(14.3,NSFontWeightSemibold),ink(active?warm:green),.5);
        if(!obtained&&g.memory(b)>0)
            progressLine(x+32,y+111,73,4,g.memory(b),active?gold:red,ink(active?sheet:green,.22));
        else{
            auto label=g.body==b?@"使用中":obtained?fmt(@"Nº %02d",i+1):@"待发现";
            text(label,x+68.5,y+111,font(11.9,NSFontWeightSemibold),ink(active?gold:g.body==b?red:mid),.5);
        }
        [ui hot:Form+i rect:r];
    }
    Body selected=Body(selection);
    bool available=g.has(selected);
    auto& detail=power(selected);
    panel({644,82,319,446},12,ink(0xf5e4bc),ink(rule),1.05);
    panel({655,93,297,167},5,ink(0xf5ebce));
    drawPortrait(ui,selection,{655,93,297,167},available?1:.62);
    if(available){
        panel({822,224,120,27},8,ink(ui.hover==ViewForm?red:night,.92),ink(sheet,.62),.9);
        text(@"上展台    空格",882,237.5,font(13.1,NSFontWeightSemibold),ink(warm),.5);
        [ui hot:ViewForm rect:{655,93,297,167}];
    }
    text([NSString stringWithFormat:@"Nº %02d   ·   %@",selection+1,available?@"已收藏":@"发现线索"],666,284,font(13.5,NSFontWeightSemibold),ink(red));
    bool costume=selected==Body::Toy&&available&&!g.movie.all();
    bool lion=costume&&g.lionReady();
    text(lion?@"橘狮号  ·  发条小巴":str(detail.name),665,314,font(24,NSFontWeightHeavy),ink(green));
    auto hint=worldPower::hint(selected);
    text(Hints::show(lion?@"按 B 抛果，按住 J 空接能加快连咬":str(hint?hint:detail.ability),ui.controls),666,345,font(14.4,NSFontWeightSemibold),ink(green));
    segment(667,365,273,0,ink(rule),1);
    NSString* clue=costume?(lion?@"跃起的果子要在落地前接住":
        [NSString stringWithFormat:@"狮头  ·  钥匙 %d/1   橘子 %d/8   破筐 %d/1",std::min(g.keys,1),std::min(g.oranges,8),std::min(g.burstCount(),1)]):str(detail.clue);
    text(clue,666,387,font(14),ink(night));
    int indoor=g.indoorLead(selected);
    int destination=indoor<0?g.findForm(selected):-1;
    if(available){
        text([NSString stringWithFormat:@"速度 ×%.2f      咬合 ×%.2f      力量 %d",detail.speed,detail.reach,detail.damage],666,421,font(13.3,NSFontWeightMedium),ink(mid));
    }else{
        if(indoor>=0){
            auto step=g.nextRoom(indoor);
            NSString *prefix=indoor==plan::FilmSet?fmt(@"电影盘   %d / 3",g.movie.total()):indoor==plan::Shell?
                fmt(@"旋钮   %d / 2",int(g.radioBox.pulled[0]>=0)+int(g.radioBox.pulled[1]>=0)):@"店内路线";
            NSString *info=[NSString stringWithFormat:@"%@   ·   %@",prefix,str(step.valid?step.name:plan::keys[indoor].place)];
            text(info,666,421,font(13.1,NSFontWeightSemibold),ink(mid));
        }else if(destination>=0){
            NSString *info=[NSString stringWithFormat:@"%@     ·     %.0f m",pinLabel(g,destination),len(xy(g.town[destination].pos-g.p))];
            for(auto& r:recipes)if(r.reward==selected)info=[NSString stringWithFormat:@"%d / %d    ·    %@",g.caught[int(r.item)],r.quantity,info];
            text(info,666,421,font(13.1,NSFontWeightSemibold),ink(mid));
        }else text(@"在修理铺里就能发现",666,421,font(13),ink(mid));
    }
    NSString* label=available?(selected==g.body?@"继续使用":@"换成这个形态"):indoor>=0?(indoor==g.paper.pin?@"取消店内路线":@"沿店内路线寻找"):destination<0?@"查看线索":g.manualGoal==destination?@"取消路线":@"标出最近的目标";
    bookButton(ui,Use,[label stringByAppendingString:@"     ↵"],{665,455,277,50},available?2:1,16);
    if(ui.pass&&!(ui.trial&&ui.trial->active())){
        text(@"方向键选择  ·  [  ] 翻页  ·  空格看模型",38,571,font(13.1),ink(mid));
        bookButton(ui,PracticeBody,@"形态试炼",{331,551,121,41},3,14);
    }else text(@"方向键选取    ·    [  ]  翻页    ·    空格看模型",38,571,font(13.4),ink(mid));
    bookButton(ui,Swap,g.automatic?@"自动变身    开":@"自动变身    关",{463,551,153,41},g.automatic?2:0,14);
}
void journalMap(HUDView *ui,const Game& g){
    if(ui.floorPage>=0&&g.planVisible()){blueprint(ui,g);return;}
    constexpr NSRect frame={36,87,574,444};
    bool sea=ui.seaChart,aboard=g.inBay();
    atlas::Chart chart(sea,aboard,g.p,v(ui.mapShift.x,ui.mapShift.y),ui.mapLevel);
    CGFloat sx=chart.sx,sy=chart.sy;
    float zoom=chart.zoom;
    auto at=[&](float x,float y)->NSPoint{auto a=chart.pixel(v(x,y));return {a.x,a.y};};
    auto location=[&](V v1){return at(v1.x,v1.y);};
    auto box=[&](float x,float y,float w,float h){NSPoint a=at(x-.5f*w,y+h*.5f);return NSMakeRect(a.x,a.y,w*sx,h*sy);};
    auto city=[&](float x,float y,float w,float h,unsigned col){[ink(col)setFill];NSRectFill(box(x,y,w,h));};
    panel(frame,10,ink(0xdad5a8),ink(rule));
    [NSGraphicsContext saveGraphicsState];
    [[NSBezierPath bezierPathWithRoundedRect:frame xRadius:10 yRadius:10] addClip];
    if(sea){
        city(0,700,1350,1600,0x5f9da6);
        for(float y=229;y<1290;y+=34)for(float x=-580;x<=580;x+=47){
            NSPoint p=at(x+14*sin(y),y);
            segment(p.x,p.y,sx*14,0,ink(0xdafbdc,.41),1.14);
        }
        for(int d:{-1,1}){
            auto coast=[&](float k,NSColor *shade){
                path({at(603*d,149),at(603*d,1311),at(534*d*k,1311),at(548*d*k,1113),
                    at(528*d*k,941),at(558*d*k,671),at(531*d*k,459),at(377*d*k,434),
                    at(242*d*k,387),at(passX+114*d*k,336),at(passX+82*d*k,296),at(passX+78*d*k,211),at(passX+116*d*k,148)},shade);
            };
            coast(.964,ink(0x96c5bd));coast(1.f,ink(0xe8cc91));coast(1.042f,ink(0x899c64));
            city(d*125,534,186,43,0xd29e65);city(161*d,385,101,29,0xe1bd8a);
            for(int j=0;j<9;j++){
                NSPoint pos=at(passX+d*34,214+j*14.7);
                circle(pos.x,pos.y,1.79,ink(0xadefff));
            }
        }
        if(!g.has(Body::Loco))panel(box(-127,451,221,32),6,nil,ink(0xe2b587),2.64);
        if(!g.has(Body::Cable))panel(box(24,369,137,21),4,nil,ink(night,.49),1.77);
        if(!g.has(Body::Carousel)){
            auto p=at(132,468);circle(p.x,p.y,sx*23,ink(0xf6cd89),ink(red),1.6);
        }
        for(int d:{-1,1})city(11+46*d,696,4.71,197,0xb3e4cf);
        if(!g.has(Body::Chopper)){
            auto p=at(305,670);circle(p.x,p.y,sx*34,ink(0x3c6d70),ink(warm),1.4);
            text(@"H",p.x,p.y,digits(12.6),ink(sheet),.5);
        }
        V prior=road(11,674);
        for(int j=0;j<3;j++){
            auto p=location(gates[j]);auto t=location(prior);
            segment(p.x,p.y,t.x-p.x,t.y-p.y,ink(0xffefab,.41),1.85);
            circle(p.x,p.y,11,ink(j<g.rings?green:0x876635),ink(0xffefad),2);
            text(j<g.rings?@"✓":fmt(@"%d",j+1),p.x,p.y,digits(12.5),ink(warm),.5);
            prior=gates[j];
        }
    }else{
    city(0,1,302,178,0xe1d5a8);
    city(0,148,327,116,0x65a9ac);
    for(float y=93;y<210;y+=5.25)for(float x=-160;x<160;x+=13){
        NSPoint p=at(x+6*sin(y),y);
        segment(p.x,p.y,sx*4,0,ink(0xf7f2b4,.32),.92);
    }
    for(float y:{-67.f,-43.f,-18.f,22.f,64.5f,79.f})city(0,y,303,5.03f,0xf9e7bb);
    for(int sign:{-1,1})for(float x:{41.f,74.f,108.f,142.f})city(x*sign,-9,5.2f,148,0xf9e7bb);
    city(0,-8,8.1f,165,0xffebbf);city(0,42,25.5,39,0xf2c789);
    city(0,42,7.8,40,0xffefca);city(signalX,signalY,32.8,26.2,0xf4e4b4);
    city(0,65,266,2.6,0xc3b387);
    city(-33,-7,42.6,48.7,0xacbf64);
    city(-33,-7,3.4,47.4,0xfbdfa4);
    city(-33,-6.35,41.5,3.2,0xfbdfa4);
    city(0,-83,302,4.8,0xf9e7bb);
    for(int j:g.scene->sluices){
        auto a=location(g.town[j].pos),o=at(-33,-6.35f);
        segment(a.x,a.y,o.x-a.x,o.y-a.y,ink(g.gone(j)?0x30898c:0xaa8a50),1.85);
    }
    if(g.docks.night)for(int n=g.docks.lanterns;n<Game::lightCount;n++){
        auto center=location(g.lampPoint(n));circle(center.x,center.y,n==g.docks.lanterns?6.71:3.1,ink(gold),ink(red),1.11);
    }
    if(!g.gone(g.scene->archID)){
        city(bridgeX,153,5.8,127,0xd76745);city(bridgeX,153,3.1,127,0xffdb86);
    }
    }
    NSBezierPath* marks[6];for(auto &p:marks)p=[NSBezierPath bezierPath];
    struct Node {NSPoint pos;int j;};
    std::vector<Node> featured;
    int id=0,active=g.manualGoal>=0?g.manualGoal:g.guide();
    for(const auto& s:g.scene->sites){
        int j=id++;
        auto &o=g.town[j];if(o.gone()||s.beyond()!=sea)continue;
        auto p=location(o.pos);if(!NSPointInRect(p,frame))continue;
        if(s.kind==K::Peafowl&&!g.has(Body::BucketWheel))continue;
        bool highlight=goods(s.kind).form!=Body::Case&&!g.has(goods(s.kind).form);
        if(garden(s.kind)&&zoom<1.68)highlight=s.kind==K::Pinwheel||s.kind==K::BucketWheel||s.kind==K::Peafowl;
        if(s.large()||s.kind==K::Pavilion){
            NSRect r=box(o.pos.x,o.pos.y,std::max(1.3f,s.half.x*1.83f),std::max(1.3f,s.half.y*1.85f));
            [marks[s.kind==K::Tower?0:1] appendBezierPathWithRect:r];
        }else if(s.kind==K::TeaRow){
            V dims=s.extent(o.yaw);
            [marks[2] appendBezierPathWithRect:box(o.pos.x,o.pos.y,dims.x*1.9,dims.y*1.9)];
        }else if(s.kind==K::Tree||s.kind==K::Banyan||s.kind==K::OrangeTree){
            CGFloat r=std::min(9.f,1.68f*zoom);
            [marks[2] appendBezierPathWithOvalInRect:{p.x-r,p.y-r,r*2,r*2}];
        }else{
            CGFloat r=std::min(5.f,std::max(1.f,s.need()*(sea?.038f:.22f))*zoom);
            int color=(s.base.y>quay?4:g.available(j)?3:5);
            [marks[color]appendBezierPathWithOvalInRect:{p.x-r,p.y-r,2*r,2*r}];
        }
        if((highlight&&(!sea||s.trophy()||zoom>1.22))||j==active)featured.push_back({p,j});
        if(zoom>1.71)[ui hot:book::Pin+j rect:{p.x-5,p.y-5,10,10}];
    }
    unsigned cols[]={0x976853,0xb78f6c,0x81a15d,0x276657,0xffe6a9,0xa18b63};
    for(int i=0;i<6;i++){[ink(cols[i],.89) setFill];[marks[i]fill];}
    // At street scale many sites offer the same form. Keep one
    // representative per form until the player zooms in to choose a site.
    if(ui.mapLevel<.95f){
        std::array<int,bodyCount> preferred;
        preferred.fill(-1);
        for(auto& q:featured){
            if(q.j==active)continue;
            auto form=int(goods(g.scene->sites[q.j].kind).form);
            int& prev=preferred[form];
            if(prev<0||len2(xy(g.town[q.j].pos-g.p))<len2(xy(g.town[prev].pos-g.p)))prev=q.j;
        }
        std::erase_if(featured,[&](const Node& n){
            return preferred[int(goods(g.scene->sites[n.j].kind).form)]!=n.j;
        });
    }
    struct Group {NSPoint pos;int j,count;};
    std::vector<Group> cells;
    cells.reserve(featured.size());
    for(auto& n:featured){
        if(n.j==active)continue;
        auto join=cells.end();
        if(ui.mapLevel<4.97)join=std::find_if(cells.begin(),cells.end(),[&](const Group& cell){
            auto dx=n.pos.x-cell.pos.x,dy=n.pos.y-cell.pos.y;
            CGFloat r=ui.mapLevel<.95f?(sea?36:52):ui.mapLevel<2?33:ui.mapLevel<3?25:17;
            return dx*dx+dy*dy<r*r;
        });
        if(join==cells.end())cells.push_back({n.pos,n.j,1});
        else{
            join->count++;
            join->pos.x+=(n.pos.x-join->pos.x)/join->count;
            join->pos.y+=(n.pos.y-join->pos.y)/join->count;
        }
    }
    if(ui.mapLevel<4.97f){
        // A moving centroid can drift next to another badge. Fold such
        // pairs until the painted circles no longer obscure one another.
        for(size_t i=0;i<cells.size();++i)for(size_t j=i+1;j<cells.size();){
            Group& a=cells[i];Group& b=cells[j];
            auto range=ui.mapLevel<.95f?41.:ui.mapLevel<2?26.:20.;
            if(hypot(a.pos.x-b.pos.x,a.pos.y-b.pos.y)>=range){++j;continue;}
            if(b.count>a.count)a.j=b.j;
            a.pos.x=(a.pos.x*a.count+b.pos.x*b.count)/(a.count+b.count);
            a.pos.y=(a.pos.y*a.count+b.pos.y*b.count)/(a.count+b.count);
            a.count+=b.count;cells.erase(cells.begin()+j);
        }
    }
    std::vector<NSRect> occupied;
    occupied.reserve(cells.size()+12);
    auto block=[&](NSPoint a,CGFloat r){return NSIntersectionRect({a.x-r,a.y-r,2*r,2*r},frame);};
    if(active>=0&&active<int(g.town.size()))occupied.push_back(block(location(g.town[active].pos),13));
    for(const auto& n:cells){
        int choice=n.count==1?book::Pin+n.j:atlas::cluster+n.j;
        bool hot=ui.hover==choice;
        CGFloat r=(n.count==1?4.42:n.count<10?9.62:11.17)+(hot?1.7:0);
        circle(n.pos.x,n.pos.y,r+1.58,ink(warm,.86));
        circle(n.pos.x,n.pos.y,r,ink(hot?0xffde75:0xfcbf4b),ink(0x783519),1.13);
        if(n.count>1)text(fmt(@"%d",n.count),n.pos.x,n.pos.y-.35,digits(n.count<10?12.2:10.9),ink(night),.5);
        auto rect=block(n.pos,r+2);
        [ui hot:choice rect:rect];
        occupied.push_back(rect);
    }
    // Move the names to a clear strip near the place they label. Preserve
    // taps on the gold seals underneath. Naming a district zooms into it.
    auto district=[&](int i){
        auto& place=atlas::districts[i];
        NSPoint a=at(place.x,place.y);
        if(!NSPointInRect(a,frame))return;
        auto f=font(12.8,NSFontWeightBold);auto caption=str(place.title);
        CGFloat wide=width(caption,f)+15;
        auto here=location(g.p);
        for(CGFloat dy:{0.,-23.,23.,-43.,43.}){
            if((i==9||i==1)&&fabs(dy)>25)continue;
            NSRect r={a.x-wide*.5,a.y-10+dy,wide,20};
            if(!NSContainsRect(NSInsetRect(frame,4.,4.),r)||NSMaxY(r)>482||
                NSIntersectsRect(r,{47,98,36,49})||NSIntersectsRect(r,block(here,17)))continue;
            if(std::any_of(occupied.begin(),occupied.end(),[&](NSRect b){return NSIntersectsRect(r,b);}))continue;
            bool hot=ui.hover==atlas::region+i;
            if(dy!=0)segment(a.x,a.y+copysign(5.,dy),0,dy-copysign(11.,dy),ink(night,.58),1);
            panel(r,5,ink(hot?red:green,.92),ink(warm,.61),.72);
            text(caption,a.x,a.y+dy-.35,f,ink(warm),.5);
            [ui hot:atlas::region+i rect:r];occupied.push_back(NSInsetRect(r,-3.,-3.));return;
        }
    };
    for(int i=sea?atlas::landCount:0;i<(sea?atlas::places:atlas::landCount);i++)district(i);
    auto player=location(aboard==sea?g.p:road(passX,sea?204:199));
    NSPoint goal=player;
    auto destination=(g.returnRun||g.chasingFish())?g.target():g.ringTarget();
    if((active>=0&&!g.gone(active))||destination.valid){
        V q=active>=0?g.town[active].pos:destination.point;
        if((q.y>harborEdge)!=sea)q=road(passX,sea?204:199);
        goal=location(q);
        CGFloat dx=goal.x-player.x,dy=goal.y-player.y;
        int n=std::max(1,int(hypot(dx,dy)/9));
        for(int i=0;i<n;i++)circle(player.x+dx*i/n,player.y+dy*i/n,1.9,ink(0xb6432e));
        circle(goal.x,goal.y,9,ink(red),ink(warm),2.14);circle(goal.x,goal.y,3.3,ink(warm));
        if(active>=0&&NSPointInRect(goal,frame)&&g.scene->sites[active].beyond()==sea)
            [ui hot:book::Pin+active rect:{goal.x-11,goal.y-11,22,22}];
    }
    if(sea==aboard){
    circle(player.x,player.y,10.6,ink(green),ink(warm),1.75);
    V dir=heading(g.viewYaw),right=across(g.viewYaw);
    auto point=[&](float dx,float dy){V q=dir*dy+right*dx;return NSPoint{player.x+q.x,player.y-q.y};};
    path({point(0,9),point(6,-5.8),point(0,-3),point(-6,-5.8)},ink(gold));
    }else circle(player.x,player.y,7,ink(0xa4eee1),ink(green),1.5);
    [NSGraphicsContext restoreGraphicsState];
    panel(frame,10,nil,ink(rule));
    panel({48,99,32,45},5,ink(night,.73));
    text(@"北",64,131,font(12,NSFontWeightBold),ink(warm),.5);
    path({{64,103},{71,119},{64,116},{57,119}},ink(gold));
    bookButton(ui,FlipMap,sea?@"‹   老街图":@"外海图   ›",{47,489,115,30},2,13);
    if(g.planVisible())bookButton(ui,AtHome,@"铺内图",{169,489,78,30},2,13);
    bookButton(ui,MapIn,@"+",{482,489,33,30},2,19);
    bookButton(ui,MapOut,@"−",{522,489,33,30},2,19);
    bookButton(ui,Center,@"◎",{562,489,33,30},2,18);
    int hovered=ui.hover>=book::Pin&&ui.hover<atlas::region?ui.hover-book::Pin:-1;
    if(hovered>=0&&hovered<int(g.town.size()))active=hovered;
    text(str(g.district()),639,100,font(22.8,NSFontWeightBold),ink(green));
    text(measure(g.size),961,101,digits(16.6),ink(red),1);
    text([NSString stringWithFormat:@"当前任务   ·   %@",str(g.objective())],639,133,font(14.3,NSFontWeightSemibold),ink(mid));
    panel({637,161,326,91},8,ink(green));
    if(active>=0&&!g.gone(active)){
        text(str(goods(g.scene->sites[active].kind).name),655,188,font(19,NSFontWeightSemibold),ink(warm));
        float dist=len(xy(g.town[active].pos-g.p));
        text(dist<1?measure(dist):[NSString stringWithFormat:@"%.1f m",dist],946,188,digits(15),ink(gold),1);
        text(pinLabel(g,active),655,224,font(14,NSFontWeightSemibold),ink(warm));
        bookButton(ui,book::Pin+active,g.manualGoal==active?@"取消标记":@"标记目标",{847,208,100,31},3,13.1);
    }else{
        auto badge=g.target();
        text(badge.valid?str(badge.name):@"沿着金色菱形走",655,188,font(17,NSFontWeightSemibold),ink(warm));
        NSString* detail=g.completed()?@"收集剩余的里程碑":g.chapter()==Goal::Flying?@"朝光环中心飞行，自动调整高度":g.win>=0?@"沿蓝色浮标驶向游乐港":@"出门后沿坡道进入老街";
        if(!g.isBus()&&g.radioBox.active)detail=@"对准喇叭布，咬开缺口再往外走";
        else if(!g.isBus())detail=@"先找到玩具公交，再沿坡道出门";
        if(badge.valid){
            float dist=len(xy(badge.point-g.p));
            text(dist<10?measure(dist):fmt(@"%d m",int(roundf(dist))),946,188,digits(15),ink(gold),1);
        }
        text(detail,655,222,font(13.9),ink(gold));
    }
    text(sea?@"外海地标":(g.amongTrees()||g.orchardRun)?@"橘园地标":@"老街地标",639,281,font(16.5,NSFontWeightBold),ink(green));
    text(g.isBus()?@"点击追踪":@"吃下玩具公交后追踪",958,281,font(12.5),ink(mid),1);
    int ids[]={g.scene->busID,g.scene->shopID,g.scene->clockID,g.scene->pavilionID,g.scene->shipID,g.scene->archID};
    if(!sea&&(g.amongTrees()||g.orchardRun)){
        for(int j=0;j<3;j++)ids[j]=g.scene->sluices[j];
        ids[3]=g.scene->rideID[int(Body::BucketWheel)];
        ids[4]=g.scene->rideID[int(Body::Peafowl)];
        ids[5]=g.scene->busID;
    }
    if(sea){
        Body key[]={Body::Cable,Body::Loco,Body::Carousel,Body::Ferris,Body::Seaplane,Body::SkyWhale};
        if(g.has(Body::Seaplane)){
            key[0]=Body::Chopper;key[1]=Body::SkyTrain;key[2]=Body::Blimp;key[3]=Body::Observatory;key[4]=Body::Palace;
        }
        for(int j=0;j<6;j++)ids[j]=g.scene->rideID[int(key[j])];
    }
    for(int n=0;n<6;n++){
        int j=ids[n];if(j<0)continue;
        CGFloat y=314.+37.45*n;
        bool hot=ui.hover==book::Pin+j||j==g.manualGoal;
        NSRect area={637,y-17,326,34};
        if(hot)panel(area,6,ink(0xead29f));
        else segment(641,y+17,321,0,ink(rule,.82),.7);
        text(str(goods(g.scene->sites[j].kind).name),644,y,font(14.5,NSFontWeightSemibold),ink(g.gone(j)?mid:green));
        NSString* status=pinLabel(g,j);
        if(!g.isBus()&&!g.gone(j)&&!windup(g.scene->sites[j].kind)&&!hot){
            float gap=len(xy(g.town[j].pos-g.p));
            status=gap<10?measure(gap):fmt(@"%d m",int(roundf(gap)));
        }
        text(status,953,y,font(13),ink(g.gone(j)||(!g.isBus()&&!hot)?mid:red),1);
        if(!g.gone(j))[ui hot:book::Pin+j rect:area];
    }
    circle(44,570,4.6,ink(0xfcbf4b),ink(0x7d3d21));
    text(@"新形态",57,570,font(13.4),ink(green));
    circle(132,570,4.6,ink(red));text(@"目标",144,570,font(13.4),ink(green));
    circle(195,570,4.6,ink(green));text(@"你",207,570,font(13.4),ink(green));
    text(@"点地名或数字放大  ·  点金点追踪",253,570,font(13.1),ink(mid));
    if(g.manualGoal>=0||plan::valid(g.paper.pin))bookButton(ui,Forget,@"恢复主线",{513,553,97,37},1,13.5);
}
void recordCard(HUDView *ui,const Game& g){
    bool arrival=ui.page==Arrival;
    int page=std::clamp(ui.stampPage,0,2);
    int start=page*12;
    text(arrival?@"鲸背上的城":@"旅行里程碑",37,102,font(24,NSFontWeightHeavy),ink(green));
    text([NSString stringWithFormat:@"盖章   %d / %d",g.challengeCount(),stampCount],209,104,font(15,NSFontWeightBold),ink(red));
    bookButton(ui,PrevRecords,@"‹",{352,87,31,34},2,20);
    text(@[@"老街篇",@"云鲸篇",@"奇遇篇"][page],427,104,font(14,NSFontWeightBold),ink(green),.5);
    bookButton(ui,FlipRecords,@"›",{471,87,31,34},2,20);
    NSString* stat=@"";if(g.largest>=0)stat=str(goods(g.scene->sites[g.largest].kind).name);
    text([NSString stringWithFormat:@"已吃 %d 件   ·   建筑 %d 栋   ·   变身 %d 种",g.swallowed,g.buildingCount,g.formCount()],960,104,font(15,NSFontWeightSemibold),ink(mid),1);
    for(int j=0;j<12;j++){
        CGFloat x=37+(j%3)*313,y=140+(j/3)*97;
        bool done=g.challenge(start+j);
        panel({x,y,300,84},7,ink(done?0xfff3d9:0xf4e3bf),ink(rule),.87);
        if(done)stampMark(x+42,y+42,26,@"达成");
        else{
            circle(x+42,y+42,24,nil,ink(rule),1);
            text(fmt(@"%02d",start+j+1),x+42,y+42,digits(15),ink(mid),.5);
        }
        text(str(challengeText[j+start][0]),x+85,y+29,font(17.3,NSFontWeightBold),ink(done?green:mid));
        text(str(challengeText[j+start][1]),x+85,y+56,font(13),ink(mid));
    }
    text([NSString stringWithFormat:@"%@ %@     ·     最长连吃 %d 件     ·     最大一口  %@",g.completed()?@"通关用时":@"游玩时间",duration(g.completed()?g.finalClock:g.activeTime),g.bestChain,stat.length?stat:@"—"],37,571,font(14),ink(green));
}
void pausePage(HUDView* ui,const Game& g){
    panel({35,88,379,440},10,ink(0xf5e5c2),ink(rule));
    drawPortrait(ui,int(g.body),{47,100,355,199.69});
    stampMark(359,277,32,ui.visiting?@"试玩":ui.restored?@"再会":g.completed()?@"通关":g.win>=0?@"过江":@"途中");
    NSString* currentName=g.lionCoach()?@"橘狮号":g.projectorBus()?@"放映小巴":str(power(g.body).name);
    text(currentName,61,332,font(23,NSFontWeightBold),ink(green));
    text(measure(g.size),390,333,digits(17.5),ink(red),1);
    text([NSString stringWithFormat:@"%@    /    吞下 %d 件    /    %@",str(g.district()),g.swallowed,duration(g.activeTime)],61,372,font(14),ink(mid));
    segment(60,399,327,0,ink(rule),1);
    text(str(g.objective()),61,437,font(17.7,NSFontWeightSemibold),ink(green));
    auto tip=Hints::show(str(g.subline()),ui.controls);CGFloat sz=std::min(14.,14.*328/std::max(1.,width(tip,font(14))));
    text(tip,61,476,font(sz),ink(mid));
    text(@"怎么玩",450,108,font(21,NSFontWeightBold),ink(green));
    const char* controls[][2]={
        {"W A S D","移动   /   方向键"},{"J","按住咬合"},
        {"空格",flightForm(g.body)?"起飞   /   降落":"起跳   /   再按下砸"},{"⇧","加速    K 夹住或甩开"},
        {"B","鸣笛   /   特技"},{"[   ]","切换已收集形态"},
        {"Q  E","转动镜头"},{"I  U","调整镜头高低"},
        {"F  X","回正   /   转身"},{"H  O","收起界面   /   拍照"},
        {ui.dragMouse?"Tab":"⇧ Tab","打开地图"},{"G","变身图鉴"}
    };
    for(int j=0;j<12;j++){
        CGFloat x=450+(j%2)*263,y=158+43.5*(j/2);
        panel({x,y-14.5,66,29},6,ink(green,.09),ink(green,.33));
        NSString* title=str(controls[j][0]);
        if(ui.controls){
            int index[]={-1,4,6,-1,7,-1,-1,-1,-1,-1,-1,-1};
            if(index[j]>=0)title=binding(ui,index[j]);
            if(j==0)title=[NSString stringWithFormat:@"%@ %@ %@ %@",binding(ui,0),binding(ui,1),binding(ui,2),binding(ui,3)];
            if(j==6||j==7||j==8){
                int a=j==6?8:j==7?14:10;
                title=[NSString stringWithFormat:@"%@  %@",binding(ui,a),binding(ui,j==8?12:a+1)];
            }
        }
        CGFloat point=std::min(13.,726./std::max(1.,width(title,font(13,NSFontWeightBold))));
        text(title,x+33,y,font(point,NSFontWeightBold),ink(green),.5);
        NSString *instruction=j==3?[NSString stringWithFormat:@"加速    %@ 夹住后松手甩",binding(ui,5)]:str(controls[j][1]);
        text(instruction,x+82,y,font(14.3,NSFontWeightMedium),ink(night));
    }
    text(ui.dragMouse?@"按住左键连咬，轻点右键或按 / 寻宝，拖动转镜头，滚轮调远近。":
         @"移动鼠标环视，左键连咬，右键寻宝，滚轮缩放，Tab 释放鼠标。",450,417,font(13.9),ink(mid));
    text(Hints::show(g.fizzMounted()?@"按回车发射弹珠。按住 8 看正面，松手回到车后。":
         @"按住 8 看正面，松手回到车后。行进连咬开启时，站定也能按 J。",ui.controls),450,441,font(13.1),ink(mid));
    bookButton(ui,CalmView,ui.relaxed?@"平稳镜头    9":@"动态镜头    9",{613,88,158,40},ui.relaxed?2:0,13.7);
    bookButton(ui,BiteAssist,ui.assisted?@"行进连咬   开   0":@"行进连咬   关   0",{782,88,175,40},ui.assisted?2:0,13.7);
    NSArray *q=@[@"节能",@"均衡",@"精细"];
    bookButton(ui,book::Sound,ui.soundOff?@"静音   M":@"声音   M",{450,475,106,45},ui.soundOff?0:2,13.1);
    bookButton(ui,Music,ui.musicOff?@"配乐关  N":@"配乐开  N",{566,475,116,45},ui.musicOff?0:2,13.1);
    bookButton(ui,Quality,[NSString stringWithFormat:@"画质  %@   V",q[ui.quality]],{692,475,139,45},0,13.1);
    bookButton(ui,Restart,ui.trial&&ui.trial->active()?@"重玩本局":ui.visiting?@"重玩开场":@"重新出发",{841,475,117,45},0,13.1);
    if(ui.trial&&ui.trial->active()){
        text(@"挑战中    ·    按 5 切换挑战或返回",38,571,font(14,NSFontWeightMedium),ink(mid));
    }else{
        NSString *status=ui.visiting?@"临时试玩，不保存进度":ui.saveStatus==2?@"保存失败，请检查磁盘空间":
            ui.restored&&ui.saveStatus==3?@"已从上一次自动备份恢复":
            ui.restored?@"已读入上次的旅程":ui.saveStatus==1?@"旅程已保存到本机":@"自动保存到本机";
        text(status,38,571,font(13.7,NSFontWeightMedium),ink(ui.saveStatus==2?red:mid));
        bookButton(ui,VisitIntro,ui.visiting?@"返回原旅程    6":@"试玩新开场    6",{255,551,164,42},ui.visiting?2:0,14);
    }
    bookButton(ui,SwitchNight,g.docks.night?@"切回白天   Y":@"点亮夜灯   Y",{431,551,142,42},g.docks.night?2:0,14);
    bookButton(ui,Shoot,@"拍照    O",{585,551,141,42},2,15.2);
}
void journal(HUDView *ui,const Game& g){
    panel({0,6,1000,614},19,ink(0x18100b,.26));
    panel({0,0,1000,614},18,ink(sheet),ink(0xaf8959),1.6);
    panel({7,7,986,600},13,nil,ink(rule),1);
    panel({7,7,986,56},13,ink(green));
    panel({7,44,986,19},0,ink(green));
    circle(42,35,16,ink(red),ink(gold),1.13);
    bolt(42,35,10,ink(gold));text(@"一口老街",69,35,font(19.8,NSFontWeightHeavy),ink(warm));
    if(ui.pass&&ui.page==Passbook){ticketArt::spread(ui,g);return;}
    NSArray *names=@[@"1   旅程",@"2   地图",@"3   图鉴",@"4   里程碑",@"5   挑战"];
    for(int j=0;j<5;j++){
        bool active=ui.page==j||(ui.page==Arrival&&j==Records)||(ui.page==Result&&j==Challenges);
        CGFloat x=209.+j*116;
        NSRect r={x,16,107,38};
        if(active||ui.hover==HomePage+j)panel(r,7,ink(active?sheet:0x336a63));
        text(names[j],NSMidX(r),NSMidY(r),font(15.1,NSFontWeightBold),ink(active?green:warm),.5);
        [ui hot:HomePage+j rect:r];
    }
    if(ui.pass&&!(ui.trial&&ui.trial->active()))bookButton(ui,OpenPass,@"通票   .",{790,16,94,38},3,14.6);
    if(ui.controls)bookButton(ui,OpenDesk,@"设置",{894,16,80,38},ui.page==Options?3:0,14.6);
    segment(33,540,934,0,ink(rule),1);
    switch(ui.page){
        case Options:controlPanel(ui,g);break;
        case Challenges:trialScreen(ui,g);return;
        case Result:trialResult(ui,g);return;
        case Album:displayAlbum(ui,g);break;
        case Map:journalMap(ui,g);break;
        case Records:case Arrival:recordCard(ui,g);break;
        default:pausePage(ui,g);break;
    }
    NSString *label=ui.trial&&ui.trial->active()?@"继续挑战":ui.page==Arrival?@"继续自由探索":ui.visiting?@"继续试玩":ui.restored?@"接着上次玩":@"继续探索";
    bookButton(ui,Resume,[label stringByAppendingString:@"      Esc"],{736,551,226,42},1,15.7);
    if(ui.confirm){
        panel({0,0,1000,614},18,ink(0x10221f,.77));
        panel({252,182,496,229},15,ink(sheet),ink(rule));
        text(@"从修理铺重新出发？",500,232,font(22,NSFontWeightBold),ink(green),.5);
        text(ui.visiting?@"只会重置当前试玩，原旅程仍然保留。":@"本次进度将重新计数，原旅程会保留在本机备份里。",500,279,font(14.6),ink(mid),.5);
        [ui hot:None rect:{-1000,-1000,3000,3000}];
        bookButton(ui,Cancel,@"取消    Esc",{290,328,203,48},2);
        bookButton(ui,Confirm,@"重新开始",{509,328,201,48},1);
    }
}
