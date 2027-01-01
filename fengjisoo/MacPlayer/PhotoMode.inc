-(void)takePhoto{
    auto& p=*play;if(p.filePanel)return;
    if(p.photo){
        bool back=p.photo->inTicket;
        hud.photo=nullptr;p.photo.reset();p.clearInput();p.previous=0;
        hud.photoStatus=nil;hud.needsDisplay=YES;hud.hover=-1;
        if(back){hud.paused=YES;hud.page=book::Result;p.frozenQuality=-1;}
        self.preferredFramesPerSecond=back?10:60;
        return;
    }
    bool ticket=p.trial.finished&&hud.paused&&hud.page==book::Result&&p.moment.print;
    if(p.trial.finished&&!ticket&&(hud.paused||p.trial.settling>=p.trial.finaleTicks()))return;
    [self releaseMouseLook];
    if(ticket)hud.paused=NO;
    else if(hud.paused)[self pauseGame];
    p.clearInput();p.remainder=0;p.previous=0;p.frozenQuality=-1;
    p.photo=ticket?p.moment.open():std::make_unique<Photo>(*p.game);
    hud.photo=p.photo.get();hud.hover=-1;hud.needsDisplay=YES;
    p.audio->update(*p.game,hud.soundOff,true,!hud.musicOff);
    self.preferredFramesPerSecond=30;
}
-(void)photoKey:(NSEvent*)event{
    if(!play->photo||play->filePanel)return;
    auto& p=*play;int k=event.keyCode;
    switch(k){
        case 31:case 53:case 35:[self takePhoto];return;
        case 36:case 76:[self exportPhoto];return;
        case 7:p.photo->face();break;
        case 3:
            if(p.photo->inTicket)p.photo=p.moment.open();
            else *p.photo=Photo(*p.game);
            hud.photo=p.photo.get();
            break;
        case 30:case 33:p.photo->stops=clamp(p.photo->stops+(k==30?.25f:-.25f),-2.f,2.f);p.photo->dirty=true;break;
        case 5:p.photo->grid=!p.photo->grid;break;
        case 4:p.photo->hidden=!p.photo->hidden;break;
        case 24:case 27:p.photo->adjust(0,0,k==24?.073f:-.073f);break;
        default:p.keys[k]=p.taps[k]=true;
    }
    hud.photoStatus=nil;hud.needsDisplay=YES;
}
-(void)panPhoto:(NSEvent*)e{
    if(!play->photo)return;
    play->photo->adjust(e.deltaX*.006,-e.deltaY*.0051);
    hud.photoStatus=nil;hud.needsDisplay=YES;
}
-(void)drawPhoto:(float)dt{
    auto& p=*play;
    if(p.filePanel||!p.photo)return;
    int x=int(p.pressed(124)||p.pressed(2))-int(p.pressed(123)||p.pressed(0));
    int y=int(p.pressed(126)||p.pressed(13))-int(p.pressed(125)||p.pressed(1));
    std::fill_n(p.taps,128,false);
    if(x||y){p.photo->adjust(x*dt*1.493f,y*dt*1.043f);hud.needsDisplay=YES;}
    if(!p.photo->dirty&&p.frameW==p.painter->width&&p.frameH==p.painter->height)return;
    auto drawable=self.currentDrawable;if(!drawable)return;
    p.frameW=p.painter->width;p.frameH=p.painter->height;
    p.photo->compose(p.frame,float(p.frameW)/p.frameH);
    p.painter->render(p.frame,drawable,false,nil,p.photo->inTicket);
}
-(void)exportPhoto{
    auto& p=*play;
    if(p.filePanel||!p.photo||p.smoke)return;
    p.filePanel=true;p.clearInput();
    NSSavePanel *panel=[NSSavePanel savePanel];
    panel.allowedContentTypes=@[UTTypePNG];panel.canCreateDirectories=YES;
    NSDateFormatter* stamp=[NSDateFormatter new];
    stamp.locale=[[NSLocale alloc]initWithLocaleIdentifier:@"en_US_POSIX"];stamp.dateFormat=@"yyyyMMdd-HHmmss";
    panel.nameFieldStringValue=[NSString stringWithFormat:@"一口老街-%s-%@.png",p.photo->pose.district(),[stamp stringFromDate:[NSDate date]]];
    [panel beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse choice){
        auto& current=*self->play;
        current.filePanel=false;
        if(choice==NSModalResponseOK&&current.photo){
            try{
                current.stagePhoto(panel.URL.path);
                self->hud.photoStatus=@"照片已保存";
            }catch(const std::exception& err){
                self->hud.photoStatus=@"未能保存，换个文件夹试试";
                NSLog(@"Photo: %s",err.what());
            }
            current.photo->hidden=false;
            self->hud.needsDisplay=YES;
        }
        [self.window makeFirstResponder:self];
    }];
}
