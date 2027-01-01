-(void)deskChanged{
    play->applyControls();play->applyMixer();
    if(!play->smoke)desk::archive(play->controls);
    [self setNeedsDisplay:YES];hud.needsDisplay=YES;hud.hover=-1;
}
-(void)deskAction:(int)button{
    using namespace book;
    if(!hud.paused||hud.page!=Options)return;
    hud.controlError=NO;
    if(button==ResetDesk||button==ToggleMouse){
        if(button==ResetDesk)play->controls.defaults();
        hud.dragMouse=button==ResetDesk?NO:!hud.dragMouse;
        hud.cursorReleased=NO;hud.rebinding=-1;
        if(!play->smoke)[NSUserDefaults.standardUserDefaults setBool:hud.dragMouse forKey:@"dragMouse"];
    }else if(button>=Rebind&&button<Rebind+desk::entries){
        hud.rebinding=(hud.rebinding==button-Rebind)?-1:button-Rebind;
        hud.needsDisplay=YES;return;
    }else if(button>=PanelItem&&button<PanelItem+2*desk::Rows){
        hud.rebinding=-1;hud.controlRow=(button-PanelItem)/2;
        play->controls.change(hud.controlRow,(button-PanelItem)%2?1:-1);
    }else return;
    [self deskChanged];
}
-(void)deskKey:(int)code{
    if(hud.rebinding>=0){
        if(code==53){hud.rebinding=-1;hud.controlError=NO;}
        else if(play->controls.assign(hud.rebinding,code)){
            hud.rebinding=-1;hud.controlError=NO;[self deskChanged];
        }else hud.controlError=YES;
    }else if(code==126||code==125){
        hud.controlRow=(hud.controlRow+(code==125?1:-1)+desk::Rows)%desk::Rows;
    }else if(code==123||code==124){
        play->controls.change(hud.controlRow,code==124?1:-1);
        [self deskChanged];
    }
    hud.needsDisplay=YES;
}
-(void)sampleController:(double)now{
    using P=desk::Pad;
    auto& device=play->reader;
    auto& state=device.state;
    bool connected=state.connected;
    device.sample(now);
    if(connected!=state.connected){
        hud.padPresent=state.connected;hud.needsDisplay=YES;
        if(connected&&!hud.paused&&!play->photo&&!play->show){
            [self showBook:book::Pause];
            return;
        }
    }
    if(!state.connected||!state.edge)return;
    if(state.once(P::Pause)){[self pauseGame];state.clear();return;}
    if(play->photo||play->show){state.edge=0;return;}
    if(hud.paused){
        int dx=int(state.once(P::East))-int(state.once(P::West));
        int dy=int(state.once(P::South))-int(state.once(P::North));
        bool select=state.once(P::Jump),back=state.once(P::Ability);
        if(hud.confirm){if(back)[self action:book::Cancel];}
        else if(back)[self pauseGame];
        else if(hud.page==book::Passbook){
            if(state.once(P::Face))[self passKey:48];
            else if(state.once(P::Dash))[self passKey:51];
            else if(dx)[self passKey:dx>0?124:123];
            else if(dy)[self passKey:dy>0?125:126];
            else if(select)[self passKey:36];
        }else if(hud.page==book::Options){
            if(dx)[self deskKey:dx>0?124:123];
            if(dy)[self deskKey:dy>0?125:126];
        }else if(hud.page==book::Challenges){
            hud.trialChoice=(hud.trialChoice+CourseCount+dx+dy)%CourseCount;
            if(select)[self action:book::BeginTrial];
        }else if(hud.page==book::Album){
            [self albumMove:dx+dy*4];
            if(select)[self action:book::Use];
        }else if(hud.page==book::Result){
            if(select)[self restartLevel];
        }else if(state.once(P::Launch))[self action:book::OpenPass];
        else if(select)[self pauseGame];
        else if(state.once(P::Dash))[self showBook:book::Album];
        else if(state.once(P::Face))[self showBook:book::Challenges];
        else if(dx)[self showBook:dx>0?book::Options:book::Map];
        else if(dy)[self showBook:dy>0?book::Challenges:book::Album];
        state.edge=0;hud.needsDisplay=YES;return;
    }
    auto& g=*play->game;
    if(state.once(P::West)||state.once(P::East))g.rotateBody(state.once(P::West)?-1:1);
    if(state.once(P::Signal)||state.once(P::North))[self action:book::FindSignal];
    if(state.once(P::South))g.quickTurn=alley::pi;
    state.edge&=~unsigned(P::West|P::East|P::Signal|P::North|P::South);
}
