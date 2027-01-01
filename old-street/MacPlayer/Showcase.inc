-(void)printBook{
    // Only request visible pictures. The completion block owns its texture until
    // it has copied the pixels and never keeps the window alive.
    using namespace book;
    auto& state=*play;
    const int desiredKit=PlaySession::toyKit(*state.game);
    const bool ticket=hud.page==Result&&state.trial.finished&&state.moment.print;
    const uint64_t generation=state.moment.generation;
    if(ticket&&(state.moment.pending||hud.moment))return;
    int request=-1;
    auto propose=[&](int index,bool trip=false){
        int slot=trip?bodyCount+index:index;
        if(request>=0||index<0||slot>=bodyCount+CourseCount||state.printing[slot])return;
        NSArray<NSImage*> *pictures=trip?hud.places:hud.portraits;
        bool refresh=!trip&&index==int(Body::Toy)&&state.displayedKit!=desiredKit;
        if(index>=int(pictures.count)||(!refresh&&pictures[index].size.width>1))return;
        request=slot;
    };
    if(ticket)request=bodyCount+CourseCount;
    else if(hud.page==Album){
        propose(hud.chosen);
        passes::ModelList shown(*state.game,state.pass.filter,&state.pass.record);
        int first=(shown.row(hud.chosen)/12)*12;
        for(int i=first;i<std::min(shown.count,first+12);i++)propose(shown.at(i));
    }else if(hud.page==Passbook){
        if(state.pass.section==0)propose(state.pass.pick().shape);
        if(state.pass.section==4&&state.game->circuit.onboard)propose(int(state.game->body));
        if(state.pass.section==5){
            int first=state.pass.subpage*12;
            for(int j=first;j<std::min(bodyCount,first+12);j++)propose(j);
        }
    }else if(hud.page==Challenges||hud.page==Result){
        propose(hud.page==Result?state.trial.which:hud.trialChoice,true);
        for(const auto& course:courses)propose(int(course.photo));
    }else if(hud.page==Pause)propose(int(state.game->body));
    if(request<0)return;
    bool trip=request>=bodyCount;
    int index=trip?request-bodyCount:request;
    if(!ticket&&!state.catalog)state.catalog=std::make_unique<Game>(*state.world);
    Shot pose;
    if(ticket){
        state.moment.open()->compose(pose,16.f/9);
        state.moment.pending=true;
    }else if(trip&&index==OrchardDash)pose=orchardPostcard(*state.world);
    else if(trip&&index==LampDash)pose=ferryPostcard(*state.world);
    else if(trip&&index==HomeDash)pose=homePostcard(*state.world);
    else if(trip&&index==FilmDash)pose=cinemaPostcard(*state.world);
    else if(trip&&index==CanopyDash)pose=canopyPostcard(*state.world);
    else if(trip&&index==TreetopDash)pose=treetopPostcard(*state.world);
    else if(trip&&index==SodaDash)pose=sodaPostcard(*state.world);
    else if(trip&&index==RoofDash)pose=roofPostcard(*state.world);
    else if(!trip&&index==int(Body::Toy)){
        // Keep this one changing outfit out of the shared portrait model.
        Game coach(*state.world);
        PlaySession::fitToy(coach,*state.game);
        pose=portraitFrame(coach,Body::Toy,16.f/9.f);
    }else pose=portraitFrame(*state.catalog,trip?courses[index].photo:Body(index),16.f/9.f);
    if(!ticket)state.printing[request]=true;
    __weak LaneView *weakView=self;
    state.painter->illustrate(pose,^(Texture image){
        @autoreleasepool{
            CGImageRef print=nullptr;
            if(image){
                auto w=image.width,h=image.height;
                NSMutableData *data=[NSMutableData dataWithLength:w*h*4];
                [image getBytes:data.mutableBytes bytesPerRow:w*4 fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];
                CGDataProviderRef source=CGDataProviderCreateWithCFData((__bridge CFDataRef)data);
                auto colors=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
                if(source&&colors)print=CGImageCreate(w,h,8,32,w*4,colors,kCGBitmapByteOrder32Little|uint32_t(kCGImageAlphaNoneSkipFirst),source,nullptr,true,kCGRenderingIntentDefault);
                if(source)CGDataProviderRelease(source);
                if(colors)CGColorSpaceRelease(colors);
            }
            dispatch_async(dispatch_get_main_queue(),^{
                LaneView *view=weakView;
                if(view&&view->play&&!ticket)view->play->printing[request]=false;
                if(ticket&&view&&view->play&&generation==view->play->moment.generation){
                    view->play->moment.pending=false;
                    if(print)view.overlay.moment=[[NSImage alloc]initWithCGImage:print size:NSMakeSize(512,288)];
                    view.overlay.needsDisplay=YES;
                }else if(!ticket&&view&&view->play&&print){
                    HUDView *book=view.overlay;
                    NSMutableArray *pages=[(trip?book.places:book.portraits) mutableCopy];
                    NSImage *picture=[[NSImage alloc]initWithCGImage:print size:NSMakeSize(512,288)];
                    if(picture&&index>=0&&index<int(pages.count)){
                        bool toy=!trip&&index==int(Body::Toy);
                        if(!toy||desiredKit==PlaySession::toyKit(*view->play->game)){
                            pages[index]=picture;
                            if(toy)view->play->displayedKit=desiredKit;
                        }
                    }
                    if(trip)book.places=pages;
                    else book.portraits=pages;
                    book.needsDisplay=YES;
                }
                if(print)CGImageRelease(print);
            });
        }
    },ticket);
}
-(void)viewShape:(int)number{
    if(!hud.paused||hud.page!=book::Album||number<0||number>=bodyCount||!play->game->has(Body(number)))return;
    if(!play->show){
        play->show=std::make_unique<Turntable>(*play->world);
        play->show->spinning=!hud.relaxed;
    }
    auto& viewer=play->show->model;
    PlaySession::fitToy(viewer,*play->game);
    viewer.relaxed=hud.relaxed;
    viewer.chute=play->game->chute;
    if(viewer.chute.bounce>=0){
        viewer.chute.bounce=0;
        viewer.food=play->game->food;
        for(auto& f:viewer.food)if(f.eaten>=0)f.eaten=4.f;
    }
    viewer.unlocked=play->game->unlocked;
    viewer.route07=play->game->route07;
    viewer.inset.departed=play->game->inset.departed;
    for(int j=0;j<2;j++)viewer.inset.gap[j]=play->game->inset.gap[j];
    play->show->set(Body(number));
    play->clearInput();play->previous=0;play->frozenQuality=-1;
    hud.chosen=number;hud.displayCase=YES;hud.spinning=play->show->spinning;
    hud.needsDisplay=YES;hud.hover=-1;
    self.preferredFramesPerSecond=30;
}
-(void)closeShape{
    if(!play->show)return;
    play->show.reset();hud.displayCase=NO;hud.needsDisplay=YES;hud.hover=-1;
    play->clearInput();play->previous=0;play->frozenQuality=-1;
    self.preferredFramesPerSecond=10;
}
-(void)modelKey:(NSEvent*)event{
    using namespace book;
    int k=event.keyCode;
    if(k==53||k==5||k==35){[self closeShape];return;}
    if(k==36||k==76){[self action:Use];return;}
    if(k==123||k==124||k==33||k==30){[self action:k==123||k==33?PreviousModel:NextModel];return;}
    if(k==49){[self action:SpinModel];return;}
    if(k==3){[self action:FrontModel];return;}
    if(k==24||k==27){play->show->rotate(0,0,k==24?.124f:-.124f);return;}
    if(k==38||k==0||k==2||k==13||k==1||k==125||k==126)play->taps[k]=play->keys[k]=true;
}
-(void)drawShape:(float)dt{
    auto& session=*play;
    if(!session.show)return;
    auto drawable=self.currentDrawable;
    if(!drawable)return;
    float dx=int(session.pressed(2))-int(session.pressed(0));
    float dy=int(session.pressed(13)||session.pressed(126))-int(session.pressed(1)||session.pressed(125));
    if(dx||dy)session.show->rotate(dx*dt*1.76f,dy*dt*1.09f);
    session.show->compose(session.frame,float(session.painter->width)/session.painter->height,dt,session.pressed(38));
    session.painter->render(session.frame,drawable);
    std::fill_n(session.taps,128,false);
}
