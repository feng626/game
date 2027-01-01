void radar(CGFloat x,CGFloat y,HUDView *ui,const Game& g,const Badge& target){
    CGFloat r=57;
    circle(x,y+2,r+2,ink(0x251a0b,.17));
    circle(x,y,r+1,ink(night,.77),ink(warm,.63),1.4);
    circle(x,y,r-5,nil,ink(warm,.19));
    circle(x,y,r*.52,nil,ink(warm,.14));
    float range=g.atShop()?4.98f:clamp(g.size*4.34f+7.5f,11,g.inBay()?360:165);
    auto vector=[&](V q)->NSPoint{
        V v1=xy(q-g.p)*float(r-5)/range;
        return NSPoint{x+dotp(v1,across(g.viewYaw)),y-dotp(v1,heading(g.viewYaw))};
    };
    auto inside=[&](NSPoint t){return hypot(t.x-x,t.y-y)<r-5;};
    if(fabs(g.p.y-quay)<range*1.18){
        [NSGraphicsContext saveGraphicsState];
        [[NSBezierPath bezierPathWithOvalInRect:{x-r+3,y-r+3,r*2-6,r*2-6}]addClip];
        path({vector(v(-570,quay)),vector(v(570,quay)),vector(v(570,600)),vector(v(-570,600))},ink(0x64bfc9,.27));
        [NSGraphicsContext restoreGraphicsState];
    }
    // Keep the number of markers bounded even when the view spans a thousand objects.
    NSBezierPath *dots=[NSBezierPath bezierPath],*solid=[NSBezierPath bezierPath];
    int plotted=0;
    for(int j:g.nearby){
        if(g.gone(j))continue;
        auto& s=g.scene->sites[j];
        bool unique=goods(s.kind).form!=Body::Case&&!g.has(goods(s.kind).form);
        if(!unique&&s.need()<range*.026f&&s.need()<g.size*.41f)continue;
        auto pt=vector(g.town[j].pos);
        if(!inside(pt))continue;
        bool can=g.available(j);
        CGFloat half=can?1.65:1.33;
        if(can&&goods(s.kind).form!=Body::Case&&!g.has(goods(s.kind).form)){
            circle(pt.x,pt.y,2.88,ink(gold));continue;
        }
        [(can?dots:solid)appendBezierPathWithOvalInRect:{pt.x-half,pt.y-half,2*half,2*half}];
        if(++plotted>=145)break;
    }
    [ink(0xffefc2,.78)setFill];[dots fill];[ink(0xc1bda3,.35)setFill];[solid fill];
    NSPoint north=vector(g.p+Y*range);
    text(@"北",north.x,north.y,font(10.6,NSFontWeightBold),ink(gold),.5,3);
    if(target.valid){
        NSPoint q=vector(target.point);CGFloat d=std::max(1.,hypot(q.x-x,q.y-y)),m=std::min(1.,(r-6)/d);
        CGFloat u=x+(q.x-x)*m,vv=y+(q.y-y)*m;
        circle(u,vv,4.6,ink(0xeb6c38),ink(warm),1.38);
    }
    path({{x,y-8},{x+6,y+6},{x,y+3},{x-6,y+6}},ink(gold),ink(night),1.34);
    panel({x-45,y+44,90,23},9,ink(night,.91),ink(warm,.42),.8);
    text(ui.dragMouse?@"地图   Tab":@"地图  ⇧ Tab",x,y+55,font(12.4,NSFontWeightSemibold),ink(warm),.5);
    [ui hot:TabMap rect:{x-r,y-r,r*2,2*r+12}];
}
#include "Listening.inc"
// A successful return means the badge already drew the bitten object's
// health. All off-screen, hidden, stale or differently named targets keep
// the usual separate bite readout.
bool waymarker(CGFloat w,CGFloat h,const Badge& b,const Game& g,const SlopeGuide *slope=nullptr,int focus=-1){
    Stage stage=g.stage();
    if(!b.valid||stage==Stage::WaitForFall)return false;
    CGFloat c=w*.5;
    V p=g.camera.project(b.point);
    V rel=xy(b.point-g.p);
    float d=len(rel),ahead=dotp(rel,heading(g.viewYaw));
    const bool chasing=market::local(g)&&!g.receiving()&&
        (g.chapter()==Goal::Chase||g.chapter()==Goal::Return);
    // The chase camera can see a missed orange between the lens and
    // the rear axle. Lifting that diamond over the roof says “forward”.
    // Use the same U-turn as the bite hint, even when still on screen.
    constexpr float rear=2.587f;
    bool behind=(slope&&slope->behind)||(chasing&&ahead<cosf(rear)*d);
    bool edge=behind||p.z<0||p.x<.06f||p.x>.94f||p.y<.139f||p.y>.823f;
    CGFloat ox=clamp(p.x,.072f,.928f)*w,oy=clamp(p.y,.198f,.796f)*h-9+sin(g.time*4.4)*3;
    CGFloat angle=0;
    if(edge){
        float right=dotp(rel,across(g.viewYaw));
        angle=atan2f(right,ahead);
        float k=fabs(angle);bool vertical=k<.561f||k>rear;
        if(vertical){
            ox=w*(.5f+right/std::max(.001f,d)*.43f);oy=h*(ahead<0?.808f:.213f);
            if(behind){
                // The rear of a six-metre bus fills the lower centre.
                // Give an actual U-turn a stable place next to the dial.
                ox=.239f*w;oy=.737f*h;
            }
        }else{
            ox=w*(right<0?.07f:.93f);oy=h*(.524f-.266f*ahead/std::max(.001f,d));
        }
    }
    if(!edge&&fabs(ox-c)<.112*w&&oy>.478*h)oy=.477*h+sin(g.time*4.4)*3;
    if(chasing){
        if(ox<268||ox>w-254)oy=std::max(oy,std::min(.36*h,188.));
        else if(fabs(ox-c)<172.)oy=std::max(oy,129.);
    }
    bool show=!edge||plan::valid(g.paper.pin)||g.lost()||g.manualGoal>=0||g.receiving()||stage!=Stage::Find;
    if((stage==Stage::Market||stage==Stage::BiteWood||stage==Stage::Exit||stage==Stage::Complete)&&
       d<g.size*.79f&&g.idle<1.23f&&!(behind&&slope&&slope->blocked))show=false;
    if(!show)return false;
    auto yellow=ink(gold),cream=ink(warm);
    if(edge){
        auto a=[&](CGFloat u,CGFloat t){return NSPoint{ox+cos(angle)*u+sin(angle)*t,oy+sin(angle)*u-cos(angle)*t};};
        if(behind){
            // A target behind the rear axle needs a turn, even when the
            // camera can still see it. Keep the symbol clear of the roof.
            circle(ox,oy,14.8,ink(night,.92),ink(warm,.75),1.1);
            auto turn=[NSBezierPath bezierPath];
            [turn moveToPoint:{ox-5.7,oy+6.8}];
            [turn lineToPoint:{ox-5.7,oy-2.6}];
            [turn curveToPoint:{ox+5.4,oy-2.6} controlPoint1:{ox-5.7,oy-10.3} controlPoint2:{ox+5.4,oy-10.3}];
            [turn lineToPoint:{ox+5.4,oy+2}];
            turn.lineWidth=2.9;turn.lineCapStyle=NSLineCapStyleRound;
            [yellow setStroke];[turn stroke];
            path({{ox+.4,oy+.8},{ox+10.4,oy+.8},{ox+5.4,oy+8.3}},yellow);
        }else path({a(0,10.2),a(-9,-7),a(0,-4),a(9,-7)},yellow,ink(night,.9),1.31);
    }else{
        path({{ox,oy+10},{ox-8,oy-1},{ox,oy-10},{ox+8,oy-1}},ink(0xdb6523),ink(0xffedb0),1.72);
        circle(ox,oy-1,2.66,cream);
    }
    if(edge||g.idle>2.7||stage==Stage::GetBus||g.afterBarrier()||plan::valid(g.paper.pin)){
        if(focus>=0&&!edge&&g.available(focus)&&oy>174&&ox>334&&ox<w-284){
            Badge hit=g.beacon(focus);
            if(hit.valid&&len2(hit.point-b.point)<.000001f&&strcmp(b.name,hit.name)==0){
                auto& item=g.town[focus];
                auto info=[NSString stringWithFormat:@"%@    剩余 %d",str(hit.name),item.hp];
                auto face=font(13.5,NSFontWeightSemibold);
                CGFloat l=std::ceil(width(info,face))+28;
                CGFloat a=ox-l*.5,y=oy-50;
                panel({a,y,l,35},9,ink(night,.88),ink(warm,.36),.85);
                text(info,ox,y+13,face,cream,.5);
                progressLine(a+12,y+25,l-24,4,float(item.hp)/goods(g.scene->sites[focus].kind).hp,0xf5884a,ink(warm,.27));
                return true;
            }
        }
        NSString* tag=g.afterBarrier()?[NSString stringWithFormat:@"%@  %.0f m",str(b.name),d]:str(b.name);
        if(behind&&(!slope||!slope->blocked))tag=[NSString stringWithFormat:@"X 回头  ·  %@",str(b.name)];
        CGFloat y=oy-24;
        auto f=font(13.1,NSFontWeightSemibold);CGFloat l=width(tag,f)+19;
        CGFloat x=std::clamp(ox,14+l*.5,w-14-l*.5);
        if(g.afterBarrier())panel({x-l*.5,y-11,l,22},7,ink(night,.84),ink(warm,.38),.83);
        text(tag,x,y,f,cream,.5,g.afterBarrier()?0:4);
    }
    return false;
}
// Only show the part at the player's feet. The rest remains on the map.
void drawPinnedTrail(CGFloat w,CGFloat h,const Game& g){
    if(!plan::valid(g.paper.pin)||g.paper.route.size()<2||g.receiving()||g.movie.aboard||
        g.dropping()||g.portraitMix>.36f)return;
    const float stride=clamp(g.size*.55f,.099f,.245f);
    const float span=std::max(.75f,stride*11);
    float dist=g.size*.667f+stride*(g.relaxed?.42f:fmodf(g.time*2.2f,1.f));
    V last=g.p;
    float past=0;
    for(size_t i=1;i<g.paper.route.size()&&dist<span;i++){
        V next=g.paper.route[i];
        float length=len(xy(next-last));
        if(length<.006f)continue;
        while(dist<past+length&&dist<span){
            V q=mix(last,next,clamp((dist-past)/length));
            q.z=(g.onGallery()?cinema::deck:.0f)+.016f;
            V pt=g.camera.project(q);
            if(pt.z>0&&pt.x>.054f&&pt.x<.946f&&pt.y>.19f&&pt.y<.818f){
                CGFloat x=pt.x*w,y=pt.y*h;
                float m=1-smooth(span*.47f,span,dist);
                float bottom=smooth(.476f,.69f,pt.y)*(1-smooth(.055f,.161f,fabsf(.5f-pt.x)));
                float strength=.87f*m*(1-bottom);
                if(strength>.09f)circle(x,y,1.33+m*1.85,ink(gold,strength),ink(night,strength*.92f),1.06);
            }
            dist+=stride;
        }
        last=next;past+=length;
    }
}
// Two small ticket stubs appear after the last reel. They mark a route
// like the floor plan, without pausing, teleporting or choosing an exit.
bool chooseExit(CGFloat w,CGFloat h,HUDView *ui,const Game &g){
    if(!g.atFork()||g.receiving()||g.portraitMix>.18f||plan::valid(g.paper.pin))return false;
    float t=g.time-g.movie.film;
    if(t<1.03f||(t>7.15f&&g.idle<1.39f)||g.movie.hits>0)return false;
    CGFloat y=h-48;
    CGFloat span=std::min(185.,(w-342.)*.5);
    for(int i=0;i<2;i++){
        int act=RoomMark+(i?plan::Floor:plan::HighWindow);
        CGFloat x=w*.5+(i?.5:-.5)*(span+9.);
        NSRect box={x-span*.5,y-24,span,48};
        bool hovered=ui.hover==act;
        unsigned accent=i?0xffbc73:0x97f3d5;
        panel(box,10,ink(hovered?green:night,.921),ink(accent,hovered?1:.6),hovered?1.6:.91);
        CGFloat a=NSMinX(box)+23;
        if(i){
            key(@"B",a,y,25);
        }else{
            // Paper goldfish with two forked tail fins.
            path({{a-5,y},{a-13,y-8},{a-13,y+8}},ink(accent));
            path({{a-9,y},{a,y-7},{a+10,y},{a,y+7}},ink(accent));
            circle(a+4,y-1.4,1.3,ink(night));
        }
        text(i?@"砸穿木板":@"飞出画报窗",a+22,y-9,font(14.2,NSFontWeightBold),ink(warm));
        text(i?@"回铺子接小巴":@"沿铜轨去接金橘",a+22,y+10,font(12.2,NSFontWeightSemibold),ink(accent));
        [ui hot:act rect:box];
    }
    return true;
}
// Reuse the size card. A long strip means a push; separate marks count
// chunks of wood or pieces of fruit. Do not cover the target with a label.
void drawWorkshopGauge(const WorkshopGauge& gauge){
    using W=WorkshopGauge;
    NSString *label=gauge.kind==W::Leg?@"凳腿":gauge.kind==W::Threshold?@"门槛":
        gauge.kind==W::Plank?@"推板":@"橘子";
    auto pale=ink(warm,.93),track=ink(0xe7dfbd,.24);
    text(label,85,67,font(11.6,NSFontWeightSemibold),pale);
    if(gauge.kind==W::Plank){
        progressLine(116,64.5,111,5.5,gauge.pushed,gold,track);
        return;
    }
    int count=gauge.slots();
    CGFloat pitch=115./count;
    auto on=ink(gauge.kind==W::Oranges?0xffac41:gold);
    for(int i=0;i<count;++i){
        CGFloat x=116+i*pitch;
        if(gauge.kind==W::Oranges)
            circle(x+4.7,67,4.4,i<gauge.filled?on:track);
        else panel({x,64,pitch-4,6.2},2.1,i<gauge.filled?on:track);
    }
}
// Keep both tips on the stone rail. Raising a conventional diamond above
// this low target makes it point at the moving coach behind the fence.
void fenceMarker(CGFloat w,CGFloat h,const Game& g,int id){
    if(g.focusID==id&&g.focusTime>0)return;
    V center=g.town[id].pos+Z*g.scene->sites[id].half.z;
    V anchor=g.camera.project(center);
    if(anchor.z<=0||anchor.x<.085f||anchor.x>.915f||anchor.y<.16f||anchor.y>.78f){
        waymarker(w,h,g.beacon(id),g);
        return;
    }
    float d=len(xy(g.nearestEdge(id,g.p)-g.p));
    float opacity=smooth(.79f,1.77f,d);
    if(opacity<.03f)return;
    for(int side:{-1,1}){
        V q=g.camera.project(center+X*(side*.32f));
        if(q.z<=0)continue;
        CGFloat x=q.x*w,y=q.y*h;
        path({{x+side*7,y-5},{x,y},{x+side*7,y+5}},ink(gold,opacity),ink(night,.92f*opacity),1.25);
    }
}
// The debris is sometimes entirely behind the workshop's roof from the
// chase camera. Attach the cue to the actual catch, never the lot centre.
bool volleyPrompt(CGFloat w,CGFloat h,HUDView* ui,const Game& g){
    auto hit=ui.catchMark;
    bool pencil=hit.w==2.f;
    if(hit.w<=0||ui.scoreOnly||ui.paused||(!pencil&&(!g.big()||g.rubble.empty()))||
       (ui.trial&&ui.trial->finished))return false;
    V q=g.camera.project(hit.xyz);
    if(q.z<=0||q.x<.051f||q.x>.949f||q.y<.137f||q.y>.892f)return false;
    CGFloat x=q.x*w,y=q.y*h;
    CGFloat r=g.relaxed?9:9+1.5*sin(g.time*15.7);
    // Keep the key beside the target so the movement of its edge can
    // still be read. The calm setting uses a fixed, non-pulsing pin.
    CGFloat side=x<w*.48?-1:1;
    if(x<136||x>w-136)side=-side;
    CGFloat mid=x+side*65,top=y<.36*h?y+34:y-35;
    auto line=ink(0xffdb78);
    segment(x,y,side*38,top-y,ink(night),3.6);
    segment(x,y,side*38,top-y,line,1.7);
    circle(x,y,r,ink(night,.37),ink(night,.9),4);
    circle(x,y,r,nil,line,2.2);
    path({{x-4,y-1},{x,y+3},{x+4,y-1}},nil,ink(0xfff4bf),2.2);
    panel({mid-37,top-14,74,28},9,ink(night,.96),line,1.25f);
    panel({mid-33,top-10,21,20},5,line);
    text(@"J",mid-22.5,top,font(width(@"J",font(13))>17?10:13,NSFontWeightHeavy),ink(night),.5);
    text(pencil?@"补咬":@"空接",mid+10,top,font(14,NSFontWeightHeavy),ink(warm),.5);
    return true;
}
void fieldHUD(CGFloat w,CGFloat h,HUDView* ui,const Game& g){
    CGFloat c=w*.5;
    if(!ui.clean){
        if(!ui.scoreOnly)drawPinnedTrail(w,h,g);
        auto cream=ink(warm);auto yellow=ink(gold);
        bool open=g.afterBarrier();
        const bool inStudio=g.studioGuide().valid;
        bool miniature=g.earlyPower()||g.inYard()||(g.toyHunt&&g.miniatures());
        bool collection=g.isBus()||miniature||g.formCount()>1;
        Stage stage=g.stage();
        bool race=ui.trial&&ui.trial->active();
        const bool onStreet=!race&&!ui.scoreOnly&&market::local(g)&&!g.atBasket()&&!g.showBasket();
        const Goal goal=onStreet?g.chapter():Goal::Intro;
        const int prize=goal==Goal::Chase?g.scene->busID:goal==Goal::Return?g.scene->shopID:-1;
        bool closeUp=prize>=0&&g.closeness(prize,g.p)<.84f*g.size&&
            (g.focusID==prize||g.time-g.town[prize].hit<1.24f);
        bool renewed=g.time-g.flywheel.renewed<.891f;
        const char* skill=g.powerTip();
        const char* ability=skill?skill:power(g.body).ability;
        auto streak=ui.scoreOnly?biteRun::Hint{}:biteRun::hint(g);
        const bool accent=streak.text&&streak.alpha>.075f;
        const bool urgent=streak.link==biteRun::Link::Warning;
        auto formName=[&]()->NSString*{
            return g.lionCoach()?@"橘狮号":g.projectorBus()?@"放映小巴":g.projectorShop()?@"流动电影院":g.projectorTV()?@"皮影电视":str(power(g.body).name);
        };
        // Beyond the gate, even an empty area bite sets echo. Only ask for
        // a catch while a real, uneaten fruit is still in flight.
        bool lionCatch=!ui.scoreOnly&&hill::inFlight(g);
        auto slope=ui.scoreOnly||race?SlopeGuide{}:slopeGuide(g);
        const bool intro=g.starting()&&!g.swallowed&&!race;
        const bool littleGift=!ui.scoreOnly&&!race&&!open&&!g.projectorBus()&&
             (g.body==Body::WindMouse||g.body==Body::Toy)&&g.time-g.morphed<2.16f;
        // One name and one ability in the existing album tab. A new body
        // can easily share a frame with a destination, pickup and combo.
        // Leave the centre open for the silhouette and the next target.
        const bool changing=g.time-g.morphed<2.16f;
        const bool inlineForm=changing&&open&&collection&&!ui.scoreOnly&&!race&&
            !g.onGallery()&&!g.lost()&&!g.ropeRide()&&!g.atBasket()&&!g.showBasket();
        // Leave the sightline from the radio to the first bus unobstructed.
        // Detailed guidance stays available for pins, active help, detours,
        // competitions, the gallery and moments when the player stops moving.
        bool sodaGoal=g.sodaGuide().valid;
        bool simple=!sodaGoal&&!ui.scoreOnly&&!race&&!open&&!g.lost()&&!g.receiving()&&
            !g.onGallery()&&!g.projectorBus()&&!g.sideGoal()&&!g.cabinetSide()&&
            !plan::valid(g.paper.pin)&&g.manualGoal<0&&g.p.y<1.71f&&!g.inYard()&&
            !g.ropeRide()&&!g.toyHunt&&!g.reelRun&&!g.atBasket()&&(g.streetTime<0||g.time-g.streetTime<.81f);
        if(simple&&!intro){
            bool boost=g.hotBite()>.03f;
            panel({26,24,183,45},16,ink(night,.83),ink(warm,.49),.95);
            circle(49,46,16.2,ink(red),ink(gold,.94),1.08);
            pocketBadge(49,46,g.body);
            text(measure(g.size),74,45,digits(16.4),cream);
            text(fmt(@"× %d",g.swallowed),196,45,digits(13,NSFontWeightSemibold),yellow,1);
            if(boost)progressLine(75,58,121,3,g.windLeft(),0x8ae5d6,ink(warm,.28));
            else if(!g.isBus())progressLine(75,58,121,3,clamp(float(g.points)/meal),gold,ink(warm,.28));
            if(collection)[ui hot:TabAlbum rect:{26,24,183,45}];
            if(littleGift||boost||lionCatch||accent){
                auto label=lionCatch?@"橘狮号  ·  按住 J 接果":littleGift?[NSString stringWithFormat:@"%@   ·   %@",formName(),str(ability)]:
                    accent?[NSString stringWithFormat:@"%@   × %d",str(streak.text),g.chain]:
                    g.time-g.flywheel.offcut<1.325f?@"补咬成功  ·  按住 J 快咬":
                    (g.chain>1?fmt(renewed?@"续上快咬  × %d":@"快咬  × %d",g.chain):@"快咬");
                text(label,32,86,font(13.5,NSFontWeightBold),cream,0,4);
            }
            if(ui.assisted){
                circle(199,27,10,ink(green),ink(gold,.8),1);
                text(@"连",199,27,font(10.8,NSFontWeightBold),cream,.5);
                [ui hot:BiteAssist rect:{188,16,23,23}];
            }
        }else if(!intro||ui.scoreOnly){
        panel({27,26,218,62},17,ink(0x251b14,.23));
        panel({26,23,218,62},17,ink(night,.918),ink(0xf4dc9b,.54),1);
        circle(54,54,20.6,ink(red),ink(0xffdc8d,.94),1.5);
        pocketBadge(54,54,g.body);
        auto n=measure(g.size);
        text(n,85,45,digits(19.7),cream);
        text(fmt(@"× %d",g.swallowed),227,46,digits(13.5,NSFontWeightSemibold),yellow,1);
        float pct=stage==Stage::Complete?g.size/g.nextLength():g.isBus()?g.oranges/8.f:float(g.points)/meal;
        if(g.canopyRun)pct=g.goldCount()*.2f;
        if(g.followGrove())pct=g.size/(g.irrigation()<3?1.16f:g.has(Body::BucketWheel)?3.37f:2.96f);
        auto gauge=ui.scoreOnly||race?WorkshopGauge{}:workshopGauge(g);
        if(slope.step==SlopeGuide::Fruit||(slope.step!=SlopeGuide::None&&g.time-g.finishedTime<.48f))
            gauge={WorkshopGauge::Oranges,std::clamp(g.oranges,0,8)};
        if(gauge.kind!=WorkshopGauge::Hidden)drawWorkshopGauge(gauge);
        else if(slope.step==SlopeGuide::Grow){
            text(@"79 cm",85,67,digits(11.3),cream);
            progressLine(128,64,99,6,clamp(g.lengthGoal()/toll),gold,ink(0xe7dfbd,.24));
        }else if(slope.step==SlopeGuide::Fence){
            bool crate=slope.crate>=0;
            int total=crate?3:goods(K::Fence).hp;
            int left=crate?g.baskets[slope.crate].hp:g.town[slope.fence].hp;
            text(crate?@"橘筐":@"石栏",85,67,font(11.6,NSFontWeightSemibold),cream);
            CGFloat pitch=115./total;
            for(int i=0;i<total;++i)
                panel({116+i*pitch,64,pitch-4,6.2},2.1,ink(i<total-left?gold:0xe7dfbd,i<total-left?1:.24));
        }else if(goal==Goal::Market){
            text(@"3.95 m",85,67,digits(11.3),cream);
            progressLine(133,64,94,6,clamp(g.lengthGoal()/goods(K::Bus).required),gold,ink(0xe7dfbd,.27));
        }else if(prize>=0){
            int total=goods(g.scene->sites[prize].kind).hp;
            int bitten=total-g.town[prize].hp;
            text(goal==Goal::Chase?@"07 路":@"修理铺",85,67,font(11.5,NSFontWeightBold),cream);
            CGFloat pitch=102./total;
            for(int i=0;i<total;i++)
                panel({127+i*pitch,64,pitch-(total>8?2.:3.1),6.3},1.5,
                    ink(i<bitten?gold:0xe7dfbd,i<bitten?1:.3));
        }else progressLine(85,65,142,5.1,pct,g.growth>.5f?0xffefaa:gold,ink(0xe7dfbd,.18));
        if(collection||ui.scoreOnly){
            NSString* form=formName();
            bool hillHint=!ui.scoreOnly&&!race&&hill::juggling(g)&&!g.receiving()&&g.manualGoal<0&&
                          !plan::valid(g.paper.pin)&&g.quickTurn<.05f&&g.portraitMix<.17f;
            bool airborne=hillHint&&g.echo>.103f;
            bool canToss=hillHint&&g.hornLock<=0&&hill::offer(g).fruit>=0;
            NSString* title=ui.scoreOnly?form:lionCatch?@"橘狮号   ·   按住 J 空接":littleGift||inlineForm||(race&&changing)?
                [NSString stringWithFormat:@"%@   ·   %@",form,str(ability)]:
                airborne?[NSString stringWithFormat:@"%@   ·   按住 J 接橘子",form]:
                canToss?[NSString stringWithFormat:@"%@   ·   B 弹起橘子",form]:
                [NSString stringWithFormat:@"%@   ·   图鉴 G",form];
            auto f=font(13.3,NSFontWeightSemibold);CGFloat l=width(title,f)+29;
            if(inlineForm&&l>286){
                f=font(13.3*257/(l-29),NSFontWeightSemibold);
                l=std::ceil(width(title,f))+29;
            }
            bool light=littleGift||airborne||inlineForm;
            panel({27,92,l,29},10,ink(light?sheet:night,ui.hover==TabAlbum||light?.96:.78),ink(warm,.31));
            text(title,41,106.5,f,light?ink(green):canToss?yellow:cream);
            [ui hot:TabAlbum rect:{26,23,std::max<CGFloat>(218,l+1),100}];
        }
        if(ui.assisted){
            circle(235,27,11.3,ink(green),ink(gold),1.17);
            text(@"连",235,26.8,font(11.2,NSFontWeightHeavy),ink(warm),.5);
            [ui hot:BiteAssist rect:{223,15,24,24}];
        }
        }
        // For the replay keep the actual name, size, count and progress
        // while omitting menu actions, guidance and contextual key prompts.
        if(ui.scoreOnly)return;
        CGFloat xPause=w-44;
        circle(xPause,43,19.6,ink(night,ui.hover==Open?.95:.79),ink(warm,.49));
        for(int d:{-1,1})panel({xPause+d*3.8-1.64,36,3.28,14},1.42,cream);
        [ui hot:Open rect:{xPause-20,23,40,40}];
        if(ui.visiting&&!race){
            text(@"试玩",xPause,76,font(11.8,NSFontWeightBold),cream,.5,3);
        }
        NSString *extra=@"";
        if(g.roofRun||g.sodaRun)extra=@"";
        else if(sodaGoal)extra=g.nearSoda()&&g.soda.unlocked<0?fmt(@"   %d / 3",g.soda.down()):@"";
        else if(g.ropeRide())extra=fmt(@"   %d / 7",g.line.count());
        else if(g.atBasket()||g.showBasket()||g.ropeAir()||g.treetopRun)extra=@"";
        else if(g.canopyRun)extra=@"";
        else if(g.onGallery()||g.needReels())extra=fmt(@"   %d / 3",g.movie.total());
        else if(g.chasingFish())extra=fmt(@"   %d / 7",g.docks.lanterns);
        else if(inStudio||g.toyHunt||g.starting())extra=@"";
        else if(g.followGrove())extra=g.irrigation()<3?fmt(@"   %d / 3",g.irrigation()):@"";
        else if(g.cabinetSide())extra=[NSString stringWithFormat:@"   %d / %d",g.miniatures(),toyCount];
        else if(stage==Stage::Find)extra=fmt(@"  %d%%",int(roundf(100.f*g.points/meal)));
        else if(stage==Stage::BiteWood&&!g.dropping())extra=fmt(@"  %d / 4",4-g.legHealth[workshopPost(g)]);
        else if(stage==Stage::Market)extra=fmt(@"  %d / 8",g.oranges);
        else if(g.chapter()==Goal::Park)extra=fmt(@"   %d / 3",g.parkCount());
        else if(g.chapter()==Goal::Flying)extra=fmt(@"   %d / 3",g.rings);
        else if(g.completed()&&g.formCount()<bodyCount)extra=[NSString stringWithFormat:@"   %d / %d",g.formCount(),bodyCount];
        else if(g.completed()&&g.keys<3)extra=fmt(@"   %d / 3",g.keys);
        else if(g.completed()&&g.burstCount()<2)extra=fmt(@"   %d / 2",g.burstCount());
        else if(g.completed()&&g.buildingCount<50)extra=fmt(@"   %d / 50",g.buildingCount);
        else if(g.completed()&&g.swallowed<1000)extra=fmt(@"   %d / 1000",g.swallowed);
        else if(g.completed()&&g.swallowed<1500)extra=fmt(@"   %d / 1500",g.swallowed);
        bool pinned=g.manualGoal>=0&&(stage==Stage::Complete||(g.manualGoal>=seaLayout&&g.manualGoal<clockLayout&&g.atShop()))&&!g.gone(g.manualGoal);
        if(pinned||plan::valid(g.paper.pin))extra=@"";
        NSString *title=pinned?[NSString stringWithFormat:@"已标记   %@",str(goods(g.scene->sites[g.manualGoal].kind).name)]:str(g.objective());
        auto fTitle=font(15.7,NSFontWeightSemibold);
        CGFloat boxWidth=std::ceil(width(title,fTitle)+width(extra,fTitle))+50;
        bool help=g.lost()||pinned||plan::valid(g.paper.pin)||race||g.receiving();
        bool riding=g.atBasket()||g.showBasket()||g.ropeRide()||g.ropeAir();
        bool rescue=slope.counting()&&slope.next.valid&&slope.blocked;
        bool task=inStudio||help||riding||g.reelRun||g.returnRun||g.onGallery()||g.liftReady()||g.chasingFish()||g.followGrove()||g.cabinetSide()||g.sideGoal()||stage==Stage::WaitForFall||stage==Stage::GetBus||
            (stage==Stage::Exit&&g.time-g.busTime<8.4f)||(g.afterBarrier()&&g.time-g.sectionTime<3.9f);
        if((task||sodaGoal)&&!simple){
        CGFloat bx=w-77-boxWidth;
        panel({bx,23,boxWidth,40},13,ink(night,.89),ink(warm,.44),.9);
        path({{bx+13,43},{bx+19,36},{bx+25,43},{bx+19,50}},yellow);
        CGFloat nr=text(title,bx+32,43,fTitle,cream);
        text(extra,bx+32+nr,43,fTitle,yellow);
        [ui hot:TabMap rect:{bx,23,boxWidth,40}];
        }
        if(!simple&&(open||miniature||g.canProject()||g.onGallery()||(g.body==Body::CameraBox&&g.studio.taken>=0))){
            NSString *location=g.sky()?[NSString stringWithFormat:@"%@    ·    离地 %.0f m",str(g.district()),g.p.z-g.floor(g.p)]:str(g.district());
            if((!inlineForm||g.sky())&&!(task&&[title isEqualToString:location]))text(location,w-81,84,font(14.7,NSFontWeightBold),cream,1,4);
            if(g.ropeRide()||g.atBasket()){
                panel({w-177,h-103,152,31},10,ink(night,.851),ink(warm,.33));
                key(@"空格",w-146,h-87,45);
                text(g.ropeRide()?@"跳下竹筐":@"登上竹筐",w-114,h-87,font(13.1,NSFontWeightSemibold),cream);
            }
            if(g.completed()){
                CGFloat y=h-(flightForm(g.body)?145:105);
                panel({w-159,y,134,32},11,ink(night,.843),ink(warm,.31));
                key(@"Z",w-137,y+16,23);
                text(g.compact?@"恢复体型":@"缩小体型",w-114,y+16,font(13.2,NSFontWeightSemibold),cream);
            }
            if(flightForm(g.body)&&g.has(Body::Seaplane)){
                panel({w-159,h-105,134,32},11,ink(night,.843),ink(warm,.31));
                key(@"空格",w-129,h-89,39);
                text(g.sky()?@"降落":@"起飞",w-94,h-89,font(13.2,NSFontWeightSemibold),cream);
            }
            if(g.ropeRide()||g.onGallery()||market::hasTrick(g)){
            bool ready=g.ropeRide()||g.onGallery()?g.charge>=.999f:market::trickReady(g);
            panel({w-159,h-64,134,41},12,ink(night,.865),ink(warm,.34));
            key(@"B",w-137,h-44,23);
            bool playing=g.projecting();
            NSString *trick=g.ropeRide()?(g.time-g.line.zip<1.442f?@"顺风中":ready?@"张翅兜果":@"充能中"):
                g.onGallery()?(g.onTrack()?@"冲破画报":@"重击木板"):
                playing?@"放映中":!ready?@"充能中":g.canProject()?(g.goldCount()==5?@"定格吸果":@"放映定格"):
                g.body==Body::CameraBox&&g.studio.taken>=0&&!g.afterBarrier()?@"洗照片":
                g.earlyPower()&&g.body==Body::Radio?@"磁力收集":
                g.earlyPower()&&g.body==Body::Telly?@"闪光重咬":g.sky()?@"空中冲刺":
                g.lionCoach()?@"吞咬抛果":open&&power(g.body).trick==Trick::Pulse?@"范围吞咬":@"特技就绪";
            if(ready&&!playing&&!g.sky()&&skill)trick=str(worldPower::verb(g.body));
            text(trick,w-114,h-50,font(13.2,NSFontWeightSemibold),ready||playing?yellow:cream);
            progressLine(w-114,h-36,72,4,playing?g.reelLeft():g.charge,ready||playing?gold:0x99ddd0,ink(warm,.24));
            }
        }
        if(g.fizzMounted()&&!g.onGallery()&&!g.dropping()&&!g.ropeRide()&&!ui.scoreOnly){
            float charge=g.fizzPressure();
            bool ready=charge>=1;
            CGFloat y=h-64;
            if(!simple&&(open||miniature||g.canProject())&&market::hasTrick(g))y-=44;
            if(g.completed()||g.shoreBoost()>.044f)y=std::min(y,h-148.);
            panel({w-159,y,134,39},12,ink(night,.88),ink(0x99ddd0,.52));
            key(@"回车",w-132,y+19,37);
            text(ready?@"弹珠炮":[NSString stringWithFormat:@"%.1f 秒",ceilf(fizz::recharge*(1-charge)*10.f)*.1f],w-104,y+14,
                font(13.05,NSFontWeightBold),ready?ink(0xaaffec):cream);
            progressLine(w-103,y+26,61,3.5,charge,ready?0x74ecd5:0xeac574,ink(warm,.23));
        }
        if(g.shoreBoost()>.044f){
            CGFloat pulse=g.shoreBoost();
            panel({w-159,h-104,134,31},10,ink(night,.86*pulse),ink(gold,.76*pulse),1);
            bolt(w-142,h-89,7,ink(gold,pulse));
            text(@"借浪   咬力 +2",w-128,h-89,font(13.1,NSFontWeightBold),ink(warm,pulse));
        }
        float punch=-1;
        for(auto& slip:g.route07.slips)punch=std::max(punch,slip.taken);
        bool justPunched=punch>=0&&g.time-punch<2.518f;
        bool ticketStop=g.route07.held>g.time;
        bool approach=goal==Goal::Chase&&g.town[prize].hp==goods(K::Bus).hp&&
            len2(g.town[prize].pos-g.p)<27*27;
        if(g.route07.issued>0&&!g.has(Body::Coach)&&!g.receiving()&&
           (justPunched||approach||ticketStop)){
            int tickets=g.route07.count();
            float hold=g.route07.held-g.time;
            if(tickets<3||hold>0){
                CGFloat x=w-199,y=110;
                panel({x,y,171,39},10,ink(night,.831),ink(gold,.569),.86);
                if(tickets<3){
                    text(approach?@"集齐停车":@"07 路",x+9,y+19.5,font(approach?11.6:13.2,NSFontWeightBold),ink(warm));
                    for(int i=0;i<3;i++){
                        CGFloat py=y+19.5;
                        if(justPunched&&i==tickets-1)py-=4.6*sin(alley::pi*clamp((g.time-punch)*2.6f));
                        CGFloat px=x+62+i*35;
                        panel({px,py-9.5,29,19},2,ink(i<tickets?gold:0x3b5349),ink(sheet,.73),.92);
                        text(@"07",px+14.5,py,digits(10),ink(i<tickets?red:warm),.5);
                        for(int d:{0,29})circle(px+d,py,2.3,ink(night));
                    }
                }else{
                    text(@"已停车，快咬！",x+13,y+14,font(13.5,NSFontWeightSemibold),ink(warm));
                    progressLine(x+14,y+26,143,4,hold/4.547f,gold,ink(warm,.2));
                }
            }
        }
        const bool runPanel=!simple&&g.chain>=5&&g.chainTTL>0;
        if(runPanel){
            CGFloat y=collection?146:107;
            bool hot=g.hotBite()>.029f;
            auto label=fmt(hot?(renewed?@"续咬  × %d":@"快咬  × %d"):@"连吃  × %d",g.chain);
            CGFloat pulse=g.relaxed?0.f:std::max(.0f,1-(g.time-g.chainAt)/.44f);
            NSString* detail=nil;
            float opacity=1;
            if(accent){
                detail=str(streak.text);opacity=streak.alpha;
            }else if(g.time-g.boostAt<1.34&&open){
                detail=@"特技充能 +";
                opacity=std::min(1.f,float(1.34-(g.time-g.boostAt))*2.3f);
            }
            auto f=font(14.1,NSFontWeightBold);
            auto strong=digits(17.2+2.6*pulse,NSFontWeightHeavy);
            CGFloat bar=std::max<CGFloat>(88,width(label,digits(19.8,NSFontWeightHeavy)));
            CGFloat rw=bar+25+(detail?width(detail,f)+23:0);
            panel({27,y-17,rw,hot?45.:40.},11,ink(night,.842),ink(urgent?0xffad6f:gold,urgent?.76:.33),.95);
            text(label,39,y-1,strong,yellow);
            if(detail){
                panel({bar+50,y-7,1,14},.5,ink(warm,.25));
                text(detail,bar+61,y,f,ink(urgent?0xffb374:0xaef4dc,opacity));
            }
            progressLine(39,y+13,rw-24,3.2,clamp(g.chainTTL/2.74f),urgent?0xff9662:gold,ink(warm,.19));
            if(hot)progressLine(39,y+19,rw-24,2.7,g.windLeft(),0x99ffdc,ink(warm,.15));
        }
        if(accent&&!simple&&!inlineForm&&!runPanel&&!intro){
            auto label=str(streak.text);auto f=font(15.2,NSFontWeightHeavy);
            CGFloat y=collection?143:108;
            panel({27,y-14,width(label,f)+24,28},9,ink(night,.83*streak.alpha));
            text(label,39,y,f,ink(0xa8ecd2,streak.alpha));
        }else if(!simple&&!inlineForm&&g.growth>.08&&g.pickup[0]&&!(runPanel&&accent)){
            CGFloat alpha=std::min(1.f,g.growth*4.f);
            CGFloat y=(runPanel?191:143)+(collection?0:-35)+(g.relaxed?0:g.growth*9);
            auto label=[NSString stringWithFormat:@"+  %@",str(g.pickup)];
            auto f=font(14.1,NSFontWeightSemibold);
            panel({27,y-13,width(label,f)+22,26},8,ink(night,.73*alpha));
            text(label,38,y,f,ink(warm,alpha));
        }
        Badge b=slope.next.valid?slope.next:g.target();
        Badge station=radioReturns(w,h,ui,g,b);
        bool important=inStudio||riding||(g.onGallery()&&!g.atFork())||(g.chute.bounce>0&&g.time-g.chute.bounce<3.11f&&g.goldCount()<5)||g.reelRun||g.returnRun||g.chasingFish()||g.followGrove()||g.cabinetSide()||stage==Stage::GetBus||
            (open&&g.time-g.sectionTime<3.9f)||g.sideGoal();
        bool joined=false;
        bool focusCard=g.focusID>=0&&!g.gone(g.focusID)&&g.focusTime>0&&collection&&g.focusID!=prize;
        bool streetCard=open&&!race&&!g.receiving()&&!riding&&!g.lost()&&!g.sideGoal()&&!g.followGrove()&&
            !g.chasingFish()&&!g.candleRun&&!g.orchardRun&&g.manualGoal<0&&!plan::valid(g.paper.pin);
        const bool catchable=volleyPrompt(w,h,ui,g);
        if(catchable){
            joined=true;
        }else if(g.receiving()){
            V hit=g.camera.project(station.point);
            if(station.valid&&(hit.z<=0||hit.x<.067||hit.x>.933||hit.y<.176||hit.y>.787||!g.ear.count))waymarker(w,h,station,g);
            else if(station.valid&&prize>=0&&!closeUp&&g.portraitMix<.36f&&g.quickTurn<.08f){
                // Swallowing the bus can retire every ticket in one bite.
                // A pending echo still owns the marker. A spent one does not.
                int i=0;
                while(i<g.ear.count&&!g.station(i).valid)++i;
                if(i==g.ear.count)waymarker(w,h,station,g);
            }
        }else if(slope.step==SlopeGuide::Fence){
            if(slope.next.valid)fenceMarker(w,h,g,slope.fence);
        }else if(prize>=0){
            // Stay with a moving target even after the chapter toast fades.
            // Once the player has made contact, leave the jaw and roof clear.
            if(!closeUp&&g.portraitMix<.36f&&g.quickTurn<.08f)waymarker(w,h,b,g);
        }else if(help||important||slope.next.valid||
           (goal==Goal::Market&&(g.ear.blocked>.47f||g.time-g.ear.lastAction>1.42f))){
            // During X or 8 the hill guide yields. An idle player would
            // otherwise briefly get a different fruit from g.target().
            bool turning=!open&&g.isBus()&&g.streetTime>=0&&!race&&!important&&
                g.manualGoal<0&&!plan::valid(g.paper.pin)&&(g.quickTurn>.05f||g.portraitMix>.17f);
            if(!turning)joined=waymarker(w,h,b,g,slope.next.valid?&slope:nullptr,focusCard&&streetCard?g.focusID:-1);
        }
        // A held bite can nick the adjacent segment as we cross. During
        // the crossing cue its hit points read like a second locked gate.
        bool crossing=open&&g.time-g.firstGate<1.48f&&g.manualGoal<0;
        bool onFence=g.focusID>=0&&g.scene->sites[g.focusID].kind==K::Fence&&(slope.step!=SlopeGuide::None||crossing);
        if(focusCard&&!onFence&&!joined){
            int j=g.focusID;
            auto& s=g.scene->sites[j];
            auto& o=g.town[j];
            bool eat=g.available(j);
            bool shortfall=!eat&&g.eligible(j)&&s.need()>.001f;
            auto info=[NSString stringWithFormat:@"%@    %@",str(goods(s.kind).name),eat?fmt(@"剩余 %d",o.hp):pinLabel(g,j)];
            if(shortfall)info=[NSString stringWithFormat:@"%@    %@  /  %@",str(goods(s.kind).name),measure(g.lengthGoal()),measure(s.need())];
            auto f=font(13.5,NSFontWeightSemibold);
            CGFloat l=width(info,f)+32,y=h-102;
            // Keep loose bite information off the player's rear wheels.
            // Leave the lower-left receiver and its hover help unobstructed.
            CGFloat x=streetCard&&l<237&&ui.hover!=FindSignal?123+l*.5:c;
            panel({x-l*.5,y-17,l,(eat||shortfall)?38.:32.},10,ink(night,.84),ink(warm,.28));
            text(info,x,y-((eat||shortfall)?3:0),f,eat?cream:yellow,.5);
            if(eat)progressLine(x-l*.5+14,y+9,l-28,4,float(o.hp)/goods(s.kind).hp,0xf5884a,ink(warm,.26));
            if(shortfall)progressLine(x-l*.5+14,y+9,l-28,4,g.lengthGoal()/s.need(),0x9addc8,ink(warm,.26));
        }
        // A tap opportunity and its acknowledgement take priority over the
        // standing "hold to bite" ticket. Keep its time and state intact.
        bool teach=!catchable&&g.time-g.flywheel.offcut>=1.325f;
        bool holding=teach&&g.tow.active()&&!ui.scoreOnly;
        bool cellar=teach&&!race&&!holding&&!ui.scoreOnly&&g.circuit.entrance>=0&&
            (g.time-g.circuit.nextChime<3.3f||g.idle>1.7f);
        bool lessons=!inStudio&&!holding&&!cellar&&teach&&(chooseExit(w,h,ui,g)||firstLessons(w,h,ui,g));
        bool tips=g.hintTime>0||rescue||g.lost()||stage==Stage::WaitForFall||(g.receiving()&&g.ear.count==0);
        bool routeCard=goal==Goal::Return&&task&&!simple&&!g.lost()&&g.hintTime>0&&g.hint==market::returnHint;
        if(holding){
            if(g.tow.caught<=2||g.time-g.tow.began<1.4f)
                tipBubble(c,h-46,@"S 后拉   ·   左右摆动   ·   松开 K 甩出   ·   J 咬",14.2,1,true);
            progressLine(c-60,h-27,120,3,clamp(g.tow.tension),g.tow.tension>.86f?0xff955c:gold,ink(night,.66));
        }else if(cellar){
            auto msg=[NSString stringWithFormat:@"暗道通往%@   ·   按 . 下楼",str(venture::name(g.circuit.entrance))];
            tipBubble(c,h-43,msg,15.1,1,true);
            [ui hot:OpenPass rect:{c-155,h-63,310,40}];
        }else if(teach&&!lessons&&tips&&!routeCard&&!(changing&&g.hintTime>0&&strcmp(g.hint,ability)==0)){
            CGFloat y=h-41;
            auto line=str(g.hintTime>0?g.hint:g.subline());
            if(slope.crate>=0&&g.hintTime>0&&std::strstr(g.hint,"橘子集齐了"))
                line=@"对准橘筐按住 J，接住滚出来的橘子";
            if(rescue&&(g.hintTime<=0||onFence||g.ear.blocked>.39f)){
                if(slope.basket)line=slope.behind?@"按 X 回头，咬开橘筐":@"对准橘筐，按住 J 咬开";
                else if(slope.behind)line=@"按 X 回头，追上漏掉的橘子";
                else if(slope.step==SlopeGuide::Grow)line=@"再吃几口，长到 79 厘米";
                else {
                    float right=dotp(unit(xy(slope.next.point-g.p)),across(g.viewYaw));
                    line=fmt(right<-.33f?@"还差 %d 个橘子，往左追":
                        right>.33f?@"还差 %d 个橘子，往右追":@"还差 %d 个橘子，往前追",std::max(1,8-g.oranges));
                }
            }
            if(g.hintTime<=0&&pinned)line=[NSString stringWithFormat:@"%@    ·    在地图中取消标记",pinLabel(g,g.manualGoal)];
            auto face=font(14.3,NSFontWeightMedium);auto ww=width(line,face)+41;
            panel({c-ww/2,y-18,ww,36},13,ink(night,.865),ink(warm,.29));
            text(line,c,y,face,g.hintTime>0?yellow:cream,.5);
        }
        bool finale=g.completed()&&g.time-g.finishedAt<5.62;
        bool winner=finale||(g.win>=0&&g.time-g.win<4.48);
        bool keyAward=g.award>=0&&g.time-g.award<3.44;
        bool morph=changing,recipe=g.recipe>=0&&g.time-g.recipeTime<2.36&&!closeUp;
        bool showRecipe=recipe&&(!morph||littleGift||g.recipeTime>g.morphed+.16f);
        if(littleGift||inlineForm)morph=false;
        // A temporary unlock in a challenge belongs only to this run.
        // Preserve the fixed clocks and put the form under the size gauge.
        bool showBanner=!race&&(winner||morph||keyAward||showRecipe);
        if(showBanner){
            float age=g.time-(finale?g.finishedAt:winner?g.win:showRecipe?g.recipeTime:morph?g.morphed:g.award);
            float life=finale?5.62f:winner?4.48f:showRecipe?2.36f:morph?2.16f:3.44f;
            CGFloat y=21-112*(1-smooth(0,.23f,age)*(1-smooth(life-.32f,life,age)));
            NSString* label=finale?@"驮城云鲸   ·   旅程达成":winner?@"一口过江   ·   驶向游乐港":showRecipe?str(power(Body(g.recipe)).name):morph?formName():@"发条钥匙到手";
            NSString* detail=winner?[NSString stringWithFormat:@"%@    ·    已吃 %d 件",duration(finale?g.finalClock:g.winClock),g.swallowed]:showRecipe?@"已收入图鉴    ·    G 切换":morph?(g.body==Body::CameraBox&&g.studio.taken>=0&&!g.afterBarrier()?@"B 快门   ·   换个街区再拍一张":str(ability)):@"铜钥匙与橘筐全收集";
            panel({c-139,y+3,278,64},12,ink(0x24140a,.23));
            panel({c-139,y,278,64},12,ink(sheet),ink(0x563718),1.26);
            panel({c-134,y+5,268,54},8,nil,ink(0x9c642b,.62),.88);
            circle(c-104,y+32,18.8,ink(red));bolt(c-104,y+32,11.6,ink(0xffe4a0));
            text(label,c+19,y+21,font(16.4,NSFontWeightHeavy),ink(green),.5);
            text(detail,c+19,y+43,font(12.8,NSFontWeightMedium),ink(0x8e432d),.5);
        }
        if(auto* memory=g.reminder();memory&&!showBanner&&!inlineForm&&!g.receiving()&&!race){
            V pos=memory->lot>=0?g.town[memory->lot].pos:g.food[memory->loose].p;
            NSString* name=memory->lot>=0?str(goods(g.scene->sites[memory->lot].kind).name):str(nameOf(g.food[memory->loose].kind));
            auto line=[NSString stringWithFormat:@"%@现在能咬了",name];
            auto label=[NSString stringWithFormat:@"%@    ·    右键寻找",measure(len(xy(pos-g.p)))];
            CGFloat y=21-93*(1-smooth(0,.241f,g.time-g.recalled)*(1-smooth(3.93f,4.26f,g.time-g.recalled)));
            panel({c-119,y,238,56},10,ink(0x153a32,.924),ink(gold,.776),1.07);
            stampMark(c-88,y+28,18,@"可咬",gold);
            text(line,c-58,y+18,font(14.3,NSFontWeightBold),ink(warm));
            text(label,c-58,y+39,font(12.4,NSFontWeightMedium),ink(gold));
            [ui hot:FindSignal rect:{c-119,y,238,56}];
        }
        trialWatch(w,h,ui,g);
        if(ui.showStats)text(ui.details?:@"",w-27,h-(flightForm(g.body)?124:open?84:31)-(g.completed()?40:0)-(g.fizzMounted()?82:0),font(12),cream,1,4);
    }
    if(ui.restarting>.04){
        panel({c-85,h*.4-17,170,48},12,ink(night,.92));
        text(@"按住 R 重新开始",c,h*.4,font(14),ink(warm),.5);
        panel({c-62,h*.4+16,124*ui.restarting,4},2,ink(gold));
    }
}
