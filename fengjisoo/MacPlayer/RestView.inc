// Resize notifications can overlap a native full-screen transition. Hold
// the previous drawable until both have ended, then size the scene once.
// Pausing the display-link would also stop the pause-book's own callbacks.
-(void)windowChange:(unsigned)source active:(BOOL)on{
    if(!play)return;
    auto& p=*play;
    unsigned before=p.changingWindow;
    if(on){[self releaseMouseLook];p.changingWindow|=source;}
    else p.changingWindow&=~source;
    if(bool(before)==bool(p.changingWindow))return;
    p.clearInput();p.previous=0;p.remainder=0;p.frozenQuality=-1;
    p.count=0;p.tally=0;hud.restarting=0;
    if(!p.changingWindow){
        p.budget.previous=-1;p.host.next=0;
        if(p.photo)p.photo->dirty=true;
        hud.needsDisplay=YES;
    }
    if(!p.smoke)p.audio->update(*p.game,hud.soundOff,hud.paused||p.changingWindow||
                                 p.obscured||p.photo||p.show,!hud.musicOff);
}
-(void)viewWillStartLiveResize{
    [super viewWillStartLiveResize];[self windowChange:1 active:YES];
}
-(void)viewDidEndLiveResize{
    [super viewDidEndLiveResize];[self windowChange:1 active:NO];
}
-(void)visible:(BOOL)shown{
    if(!play||play->smoke||play->obscured==!shown)return;
    play->obscured=!shown;
    if(!shown)[self releaseMouseLook];
    if(!shown&&self.window.visible&&!play->changingWindow)[self resign];
    play->clearInput();play->previous=0;play->remainder=0;play->frozenQuality=-1;
    play->count=0;play->tally=0;
    if(shown){
        play->budget.previous=-1;play->host.next=0;
        if(play->photo)play->photo->dirty=true;
        hud.needsDisplay=YES;
    }
    play->audio->update(*play->game,hud.soundOff,!shown||hud.paused||play->photo||play->show||
                        play->changingWindow,!hud.musicOff);
}
-(void)displaySleep:(NSNotification*)note{
    if(!play)return;
    [self releaseMouseLook];
    if(!play->filePanel){
        if(play->show)[self closeShape];
        if(play->photo)[self takePhoto];
        if(!hud.paused)[self pauseGame];
        else if(!play->smoke)[self save];
    }
    play->clearInput();play->previous=0;play->remainder=0;
    play->audio->update(*play->game,hud.soundOff,true,!hud.musicOff);
}
-(void)displayWake:(NSNotification*)note{
    if(!play)return;
    auto& p=*play;
    p.clearInput();p.remainder=0;p.previous=p.tally=0;p.count=0;p.frozenQuality=-1;
    p.budget.previous=-1;p.host.next=0;
    p.painter->initialized=false;
    if(!p.smoke)[self visible:(self.window.occlusionState&NSWindowOcclusionStateVisible)!=0];
    hud.needsDisplay=YES;
}
