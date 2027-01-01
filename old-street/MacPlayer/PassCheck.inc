// Part of verifyControls. Runs only in --smoke or an internal tour, both
// of which skip every shelf, preference and save-file write.
{
    using namespace book;
    auto& app=*play;
    auto& book=app.pass;
    auto saved=book;
    bool valid=true;
    auto expect=[&](bool value,const char* stage){
        if(!value){valid=false;fprintf(stderr,"Ticket control mismatch: %s\n",stage);}
    };
    key(43);
    expect(hud.paused&&hud.page==Options,"open panel");
    [self action:PanelItem+2*desk::Shake];
    expect(app.controls.values[desk::Shake]==90&&fabsf(app.game->shakePower-.9f)<.001f,"adjust shaking");
    [self action:Rebind+5];key(38);
    expect(app.controls.logical(38)==40&&app.controls.logical(40)==38&&hud.rebinding<0,"J and K swap");
    [self action:Rebind+5];key(5);
    expect(hud.controlError&&hud.rebinding==5,"reserved shortcut");key(53);
    key(53);key(38);
    expect(!hud.paused&&app.keys[40]&&!app.keys[38],"mapped grip key");
    key(38,NO);key(43);[self action:ResetDesk];key(53);
    expect(!app.keys[40]&&app.controls.logical(38)==38&&app.controls.values[desk::Shake]==100,"no stuck key");
    key(5);[self action:FormGroup+passes::Unlocked];
    expect(book.filter==passes::Unlocked,"filter album");
    [self action:PracticeBody];
    expect(hud.paused&&hud.page==Passbook&&book.ticket.rule==venture::Rule::Practice,"shape to practice");
    key(48);
    expect(book.section==1&&book.index.total==passes::entries,"browse all food");
    key(124);
    expect(book.index.page==1,"food page");
    [self action:IndexGroup+3];[self action:FoodFirst+passes::shops+int(venture::Part::Pearl)];
    key(36);
    expect(book.section==0&&book.ticket.start==venture::Reef,"food to station");
    [self action:ModeLine+int(venture::Rule::Open)];key(36);
    expect(!hud.paused&&app.excursion&&app.game->circuit.indoors()&&app.game->circuit.area==venture::Reef,"play station");
    [self syncMouseLook];
    float beforePitch=app.game->viewPitch;
    [self mouseMoved:motion(kCGEventMouseMoved,0,32)];app.tick(stepTime);
    expect(fabsf(app.game->viewPitch-beforePitch+.1056f)<.001f,"indoor ticket pitch");
    key(3);app.tick(stepTime);key(3,NO);
    key(13);key(40);app.tick(stepTime);key(13,NO);key(40,NO);
    expect(app.pad.y>0&&app.pad.grip&&!app.pad.bite,"exclusive grip");
    key(5);
    expect(hud.paused&&book.chart&&book.section==5,"choose within station");
    [self action:TryBody+int(Body::Fan)];
    expect(!hud.paused&&app.game->body==Body::Fan,"shape switched");
    key(47);[self action:PageMenu];[self action:StopLine+1];
    [self action:ModeLine+int(venture::Rule::NightWalk)];[self action:SelectAuto];key(36);
    expect(!hud.paused&&app.game->circuit.outdoors()&&app.game->docks.night,"night market");
    uint32_t seed=app.game->circuit.route.seed;
    key(47);[self action:RepeatLine];
    expect(app.game->circuit.route.seed==seed,"replay same map");
    key(47);key(51);
    expect(!hud.paused&&!app.excursion&&!app.game->circuit.onboard&&hud.game==app.game.get()&&
           original==snapshot(*app.game),"return original journey intact");
    key(47);[self action:ModeLine+int(venture::Rule::Practice)];key(36);
    if(app.game->circuit.indoors()){
        app.game->circuit.finish(*app.game);
        key(53);app.stampBook(true);int n=book.record.finished;
        app.stampBook(true);expect(n==book.record.finished,"no duplicate award");
        int other=book.onward(app.game->circuit.route).shape;
        [self action:OpenPass];key(36);
        expect(!hud.paused&&app.excursion&&app.game->circuit.onboard&&!app.game->circuit.done&&
               app.game->circuit.route.shape==other&&n==book.record.finished,"chain to the previewed ticket");
        app.game->circuit.finish(*app.game);key(53);key(53);
    }
    expect(!hud.paused&&!app.excursion&&original==snapshot(*app.game),"exit finished tour");
    // Send state changes only to the game's view. The OS display and
    // user power settings stay untouched throughout an offscreen check.
    key(13);key(40);app.remainder=.003f;
    [self windowChange:1 active:YES];
    [self windowChange:2 active:YES];
    [self windowChange:1 active:NO];
    expect(app.changingWindow==2&&!app.keys[13]&&!app.keys[40]&&!app.remainder,"nested display transition");
    [self windowChange:2 active:NO];
    expect(!app.changingWindow&&!hud.paused&&app.previous==0,"return from full screen");
    key(38);[self displaySleep:nil];[self displayWake:nil];
    expect(hud.paused&&!app.keys[38]&&!app.remainder&&app.previous==0&&
        !app.painter->initialized&&original==snapshot(*app.game),"wake remains safely paused");
    key(53);
    expect(!hud.paused&&original==snapshot(*app.game),"wake resume");
    book=saved;
    ok=ok&&valid;
    fprintf(stderr,"Ticket input %s. Panel, J/K swap, album, food, station, night, replay, onwards, safe return, resize overlap and wake handlers.\n",
        valid?"PASS":"FAIL");
}
