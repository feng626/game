// All events here stay in this view. Never post an event to the OS, move the
// system cursor or use the player's journey for the test.
auto motion=[](CGEventType type,int x=0,int y=0){
    CGMouseButton b=(type==kCGEventRightMouseDragged||type==kCGEventRightMouseDown||
                     type==kCGEventRightMouseUp)?kCGMouseButtonRight:kCGMouseButtonLeft;
    CGEventRef raw=CGEventCreateMouseEvent(nullptr,type,CGPointZero,b);
    CGEventSetIntegerValueField(raw,kCGMouseEventDeltaX,x);
    CGEventSetIntegerValueField(raw,kCGMouseEventDeltaY,y);
    NSEvent* event=[NSEvent eventWithCGEvent:raw];
    CFRelease(raw);
    return event;
};
{
    auto& app=*play;
    auto parked=std::move(app.game);
    auto oldMedals=app.pass.record.medals;
    app.game=std::make_unique<Game>(*app.world);hud.game=app.game.get();
    auto& g=*app.game;
    bool checks=true;
    auto expect=[&](bool pass,const char* what){
        if(!pass){checks=false;fprintf(stderr,"Mouse check mismatch: %s\n",what);}
    };
    [self syncMouseLook];g.focus(16.f/9,5);
    expect(app.mouse.live()&&!hud.paused&&!hud.dragMouse,"live free look");
    auto right=g.camera.right;
    float start=g.viewYaw;
    // Quarter turns must be visible, then wrap without a discontinuity.
    for(int q=1;q<=4;q++){
        for(int i=0;i<8;i++){
            [self mouseMoved:motion(kCGEventMouseMoved,i==7?41:44,0)];
            app.tick(stepTime);
        }
        expect(fabsf(wrap(g.viewYaw-start-q*alley::pi*.5f))<.004f,"unbuttoned yaw");
        if(q==2)expect(dotp(g.camera.right,right)<-.85f,"back of scene visible");
    }
    expect(dotp(g.camera.right,right)>.98f&&g.time>0&&!hud.paused,"complete orbit, simulation live");
    [self mouseMoved:motion(kCGEventMouseMoved,0,60)];app.tick(stepTime);
    expect(fabsf(g.viewPitch-.198f)<.001f,"downward pitch");
    [self mouseMoved:motion(kCGEventMouseMoved,0,-620)];app.tick(stepTime);
    expect(fabsf(g.viewPitch+.56f)<.001f,"pitch limit");
    [self mouseMoved:motion(kCGEventMouseMoved,52,0)];
    [self mouseMoved:motion(kCGEventMouseMoved,48,0)];app.tick(stepTime);
    float yaw=g.viewYaw;
    for(int i=0;i<350;i++)app.tick(stepTime);
    expect(g.manualLook>0&&fabsf(wrap(g.viewYaw-start-.45f))<.004f,"coalescing and heading hold");
    [self mouseDown:motion(kCGEventLeftMouseDown)];
    [self mouseDragged:motion(kCGEventLeftMouseDragged,20,0)];
    key(13);app.tick(stepTime);
    expect(app.held&&app.pad.bite&&app.pad.y>0&&fabsf(wrap(g.viewYaw-yaw)-.09f)<.001f,"walk, eat and turn");
    [self mouseMoved:motion(kCGEventMouseMoved,90,0)];
    yaw=g.viewYaw;key(48);
    [self mouseMoved:motion(kCGEventMouseMoved,100,70)];app.tick(stepTime);
    expect(!app.mouse.live()&&hud.cursorReleased&&!hud.paused&&!app.held&&!app.pad.bite&&
           app.pad.y>0&&g.viewYaw==yaw,"Tab clears mouse only");
    [self mouseUp:motion(kCGEventLeftMouseUp)];key(13,NO);
    [self mouseDown:motion(kCGEventLeftMouseDown)];[self mouseUp:motion(kCGEventLeftMouseUp)];
    app.tick(stepTime);
    expect(app.mouse.live()&&!hud.cursorReleased&&!app.pad.bite,"click re-entry without bite");
    key(48);key(48);expect(app.mouse.live()&&!hud.paused,"Tab re-entry");
    [self rightMouseDown:motion(kCGEventRightMouseDown)];
    [self rightMouseDragged:motion(kCGEventRightMouseDragged,-32,0)];
    [self rightMouseUp:motion(kCGEventRightMouseUp)];app.tick(stepTime);
    expect(!app.drag&&fabsf(wrap(g.viewYaw-yaw)+.144f)<.001f,"right drag counted once");
    key(3);app.tick(stepTime);key(3,NO);
    expect(!app.mouse.manual&&g.viewPitch==0&&g.viewYaw==0,"F reset");
    key(31);[self syncMouseLook];expect(!app.mouse.live()&&app.photo,"photo releases");
    key(31);[self syncMouseLook];expect(app.mouse.live()&&!app.photo,"photo exit");
    [self windowChange:2 active:YES];[self syncMouseLook];
    expect(!app.mouse.live(),"fullscreen transition releases");
    [self windowChange:2 active:NO];[self syncMouseLook];
    expect(app.mouse.live(),"fullscreen exit");
    key(43);expect(!app.mouse.live()&&hud.paused,"settings release");
    [self action:book::ToggleMouse];key(53);[self syncMouseLook];
    yaw=g.viewYaw;[self mouseMoved:motion(kCGEventMouseMoved,40,0)];app.tick(stepTime);
    expect(!app.mouse.live()&&hud.dragMouse&&yaw==g.viewYaw,"legacy drag setting");
    key(48);expect(hud.paused&&hud.page==book::Map,"legacy map shortcut");
    key(43);[self action:book::ResetDesk];key(53);[self syncMouseLook];
    expect(app.mouse.live()&&!hud.dragMouse&&!hud.paused,"default free look restored");
    [self releaseMouseLook];app.clearInput();app.game=std::move(parked);
    hud.game=app.game.get();app.pass.record.medals=oldMedals;
    [self syncMouseLook];
    ok=ok&&checks;
    fprintf(stderr,"Mouse check %s. 360 degrees, pitch, walking bite, heading, Tab, click, F, photo, fullscreen, settings.\n",
            checks?"PASS":"FAIL");
}
