// Only acquire while this view owns the foreground game. The OS pointer
// stays still during relative motion, so turning never reaches a screen edge.
-(void)releaseMouseLook{
    if(!play||!play->mouse.live())return;
    auto& p=*play;
    if(p.usesSystemMouse()&&p.mouse.mode==desk::MouseLook::Relative){
        if(CGAssociateMouseAndMouseCursorPosition(true)!=kCGErrorSuccess)
            fprintf(stderr,"Window server declined cursor release.\n");
        [NSCursor unhide];
    }
    p.mouse.mode=desk::MouseLook::Off;
    p.mouse.clearMotion();
    p.held=p.drag=p.mouseTap=false;p.button=book::None;p.biteBuffer={};
    hud.hover=book::None;hud.needsDisplay=YES;
}
-(void)syncMouseLook{
    if(!play)return;
    auto& p=*play;
    if(hud.paused||hud.dragMouse||hud.cursorReleased||p.photo||p.show||
       p.filePanel||p.changingWindow||p.obscured||p.trial.finished||
       (p.usesSystemMouse()&&(!NSApp.active||!self.window.keyWindow||!self.window.visible||
                   self.window.firstResponder!=self))){
        [self releaseMouseLook];return;
    }
    if(p.mouse.mode==desk::MouseLook::Relative)return;
    if(!p.mouse.live()){
        p.mouse.clearMotion();
        hud.hover=book::None;hud.needsDisplay=YES;
        // The isolated window tests exercise the same button and delta
        // handling without touching the user's cursor or requiring focus.
        if(!p.usesSystemMouse()){p.mouse.mode=desk::MouseLook::Relative;return;}
        NSPoint here=[self convertPoint:self.window.mouseLocationOutsideOfEventStream fromView:nil];
        if(!p.smoke&&!NSPointInRect(here,NSInsetRect(self.bounds,6,6))){
            // Keyboard resume can occur with the cursor on a different screen.
            // Warp only on entry, never once per frame or mouse event.
            NSPoint c=NSMakePoint(NSMidX(self.bounds),NSMidY(self.bounds));
            c=[self.window convertPointToScreen:[self convertPoint:c toView:nil]];
            CGWarpMouseCursorPosition(CGPointMake(c.x,NSMaxY(NSScreen.screens.firstObject.frame)-c.y));
        }
        if(CGAssociateMouseAndMouseCursorPosition(false)==kCGErrorSuccess){
            p.mouse.mode=desk::MouseLook::Relative;
            [NSCursor hide];return;
        }
        p.mouse.mode=desk::MouseLook::Window;
    }
    // Fallback for a window server that refuses relative motion. The pointer
    // remains visible. Holding at either edge turns continuously, as on Web.
    NSPoint at=[self convertPoint:self.window.mouseLocationOutsideOfEventStream fromView:nil];
    CGFloat w=NSWidth(self.bounds),m=std::min(28.,w*.035);
    p.mouse.edge=NSPointInRect(at,self.bounds)&&m>0?
        std::clamp((at.x-w+m)/m,0.,1.)-std::clamp((m-at.x)/m,0.,1.):0;
}
-(void)toggleMouseLook{
    if(hud.paused||hud.dragMouse||play->photo||play->show||play->trial.finished)return;
    hud.cursorReleased=!hud.cursorReleased;
    hud.needsDisplay=YES;
    [self syncMouseLook];
}
// Explicit foreground check, separate from the offscreen suite. Exercise
// Quartz on the main thread without warping the pointer or loading a save.
-(void)checkMouseWindow{
    if(!play||!play->smoke)return;
    auto& p=*play;
    [self releaseMouseLook];
    p.controlCheck=true;p.cursorProbe=true;
    p.quality=hud.quality=2;
    [self draw];
    [self syncMouseLook];
    bool locked=p.mouse.mode==desk::MouseLook::Relative;
    [self toggleMouseLook];
    bool tab=!p.mouse.live()&&hud.cursorReleased&&!hud.paused;
    [self toggleMouseLook];
    bool again=p.mouse.mode==desk::MouseLook::Relative;
    [self showBook:book::Pause];
    bool released=!p.mouse.live()&&hud.paused;
    [self releaseMouseLook];
    fprintf(stderr,"System cursor %s. Key %d, captured %d, Tab %d, recaptured %d, paused %d. Detail %d, %dx%d, MSAA x%d.\n",
        locked&&tab&&again&&released?"PASS":"FAIL",int(self.window.keyWindow),locked,tab,again,released,p.quality,
        p.painter->width,p.painter->height,p.painter->samples);
}
