-(void)refreshLine{
    auto& p=*play;
    hud.game=p.game.get();hud.chosen=int(p.game->body);
    hud.mapLevel=0;hud.mapShift=NSZeroPoint;hud.confirm=NO;hud.restored=NO;
    hud.hover=-1;hud.restarting=0;hud.rebinding=-1;
    p.game->relaxed=hud.relaxed;
    p.applyControls();p.clearInput();p.previous=0;p.remainder=0;p.frozenQuality=-1;
    p.lastShelf=p.game->time;
    if(hud.paused)[self pauseGame];
    hud.needsDisplay=YES;
}
-(void)launchLine:(const venture::Route&)ticket{
    auto& p=*play;
    if(p.trial.active()||p.parked||p.photo||p.show||p.filePanel)return;
    venture::Route choice=ticket;
    if(unsigned(choice.start)>=venture::stations||unsigned(choice.shape)>=bodyCount||
       int(choice.rule)<0||int(choice.rule)>=venture::rules)return;
    p.stampBook(true);
    auto fresh=std::make_unique<Game>(*p.world);
    auto& original=p.excursion?*p.excursion:*p.game;
    if(choice.keep){
        fresh->unlocked=original.unlocked;
        for(int i=0;i<venture::courseRecipes;i++)if(p.pass.record.dishes&(1<<i))
            fresh->unlocked.set(int(venture::dish(i).gift));
    }
    fresh->relaxed=hud.relaxed;
    fresh->circuit.open(*fresh,choice);
    if(!p.excursion){
        p.excursion=std::move(p.game);
        p.returnClean=hud.clean;p.returnCelebrated=p.celebrated;p.returnStatus=hud.saveStatus;
    }
    p.game=std::move(fresh);p.celebrated=false;hud.clean=NO;hud.saveStatus=0;
    p.pass.ticket=choice;p.pass.section=4;p.awarded=false;p.pass.chart=false;
    [self refreshLine];
}
-(void)leaveLine{
    auto& p=*play;
    if(!p.excursion||!p.game->circuit.onboard)return;
    p.stampBook(true);
    p.game=std::move(p.excursion);
    hud.clean=p.returnClean;hud.saveStatus=p.returnStatus;p.celebrated=p.returnCelebrated;
    p.awarded=false;p.pass.reset();
    hud.visiting=bool(p.journey);
    [self refreshLine];
}
-(void)albumMove:(int)step{
    auto& p=*play;
    passes::ModelList forms(*p.game,p.pass.filter,&p.pass.record);
    if(forms.count>0)hud.chosen=forms.at(forms.row(hud.chosen)+step);
    hud.needsDisplay=YES;hud.hover=-1;
}
-(void)passAction:(int)key{
    using namespace book;
    auto& p=*play;auto& save=p.pass;auto& ticket=save.ticket;
    auto& g=*p.game;auto& line=g.circuit;auto& list=save.index;
    if(key>=FormGroup&&key<FormGroup+passes::Filters){
        int filter=key-FormGroup;
        passes::ModelList forms(g,filter,&save.record);
        if(forms.count>0){
            save.filter=filter;
            hud.chosen=forms.at(forms.row(hud.chosen));
        }
        hud.hover=-1;hud.needsDisplay=YES;return;
    }
    if(p.trial.active()||p.parked||p.photo||p.show)return;
    if(key==OpenPass){
        if(!line.onboard){
            ticket.cellar=-1;
            if(line.entrance>=0){
                ticket.cellar=ticket.start=line.entrance;
                ticket.shape=int(g.body);ticket.rule=venture::Rule::Remix;ticket.keep=true;
            }
        }
        save.section=line.onboard?4:0;
        [self showBook:Passbook];return;
    }
    if(key==PracticeBody){
        ticket.cellar=-1;ticket.rule=venture::Rule::Practice;ticket.shape=std::clamp(hud.chosen,0,bodyCount-1);
        ticket.start=(ticket.shape*13+ticket.shape/10)%venture::stations;
        save.section=0;[self showBook:Passbook];return;
    }
    if(!hud.paused||hud.page!=Passbook)return;
    auto show=[&](int section){
        save.section=section;
        save.subpage=0;
        if(section==1)list.list(save.record);
        if(section==5){
            save.chart=line.onboard&&save.chart&&!line.done;
            hud.chosen=save.chart?int(g.body):save.pick().shape;
            save.subpage=hud.chosen/12;
        }
    };
    if(key>=PageMenu&&key<=PageShapes){
        if(key==PageShapes&&line.onboard&&save.section==4&&
           (line.done||line.route.rule==venture::Rule::Practice))return;
        save.chart=key==PageShapes&&line.onboard&&save.section==4;
        show(key-PageMenu);
    }else if(key>=StopLine&&key<StopLine+venture::stations){
        int n=key-StopLine;
        if(save.section!=0)show(0);
        if(n!=ticket.start)ticket.cellar=-1;
        ticket.start=n;
    }else if(key>=ModeLine&&key<ModeLine+venture::rules){
        ticket.rule=venture::Rule(key-ModeLine);
        ticket.cellar=-1;
        if(ticket.rule==venture::Rule::Relay)save.reroll(true);
    }else if(key>=IndexGroup&&key<IndexGroup+5){
        list.group=key-IndexGroup;list.page=0;list.list(save.record);
    }else if(key>=IndexFilter&&key<IndexFilter+3){
        list.filter=key-IndexFilter;list.page=0;list.list(save.record);
    }else if(key>=FoodFirst&&key<FoodFirst+passes::entries){
        list.chosen=key-FoodFirst;
    }else if(key>=TryBody&&key<TryBody+bodyCount){
        int i=key-TryBody;hud.chosen=i;
        if(save.chart&&line.onboard&&!line.done){
            if(!g.has(Body(i))||line.route.rule==venture::Rule::Practice){
                hud.hover=-1;hud.needsDisplay=YES;return;
            }
            g.selectBody(Body(i));[self pauseGame];return;
        }
        ticket.shape=i;show(0);
    }else switch(key){
        case LaunchLine:{
            if(ticket.rule==venture::Rule::NightWalk)save.reroll(false);
            auto pending=save.pick();[self launchLine:pending];return;
        }
        case LeaveLine:[self leaveLine];return;
        case RepeatLine:if(line.onboard)[self launchLine:line.route];return;
        case AgainLine:
            if(line.onboard&&line.done){
                auto next=save.onward(line.route);
                save.code=int(next.seed);
                [self launchLine:next];
            }
            return;
        case SetKeep:ticket.keep=!ticket.keep;break;
        case SelectAuto:ticket.shape=-1;break;
        case RefreshLine:case DrawLine:save.reroll(true);show(0);break;
        case SwapFirst:case SwapLast:
            ticket.shape=(save.pick().shape+bodyCount+(key==SwapFirst?-1:1))%bodyCount;break;
        case OlderItems:case NewerItems:list.next(key==NewerItems?1:-1);break;
        case PinItem:{
            int item=list.chosen;
            if(item<0||item>=passes::entries)break;
            if(item>=passes::shops){
                ticket.start=passes::Record::station(item);
                ticket.shape=-1;ticket.rule=venture::Rule::Route;show(0);
            }else if(item>=ItemTotal&&!line.onboard){
                K kind=K(item-ItemTotal);
                int id=g.findItem(kind);
                if(id>=0&&!g.gone(id)){g.pin(id);[self pauseGame];return;}
            }else if(item<ItemTotal&&!line.onboard){
                int target=-1;float best=INFINITY;
                for(int j=0;j<int(g.food.size());j++){
                    const auto& food=g.food[j];
                    if(food.eaten>=0||int(food.kind)!=item)continue;
                    float distance=len2(food.p-g.p);
                    if(distance<best){best=distance;target=j;}
                }
                if(target>=0){
                    V delta=g.food[target].p-g.p;
                    g.viewYaw=atan2f(delta.x,delta.y);g.manualLook=2.1f;g.viewPitch=0;
                    g.notify(nameOf(ItemType(item)),2.04f);[self pauseGame];return;
                }
            }
            break;
        }
        case OlderModels:case NewerModels:{
            int n=(bodyCount+11)/12;
            save.subpage=(save.subpage+n+(key==NewerModels?1:-1))%n;
            hud.chosen=std::min(bodyCount-1,save.subpage*12+hud.chosen%12);
            break;
        }
        case JumpShape:save.chart=false;show(5);break;
        case ReviewLine:show(4);break;
        default:break;
    }
    hud.hover=-1;hud.needsDisplay=YES;
}
-(void)passKey:(int)code{
    using namespace book;
    auto& p=*play;auto& data=p.pass;
    auto& line=p.game->circuit;
    int dx=code==123?-1:code==124?1:0;
    int dy=code==126?-1:code==125?1:0;
    bool enter=code==36||code==76;
    if(code==51){if(line.onboard)[self leaveLine];else [self showBook:Pause];return;}
    if(code==48){
        int next=(data.section+1)%(line.onboard?5:4);[self passAction:PageMenu+next];return;
    }
    if(data.section==0){
        if(enter){[self passAction:LaunchLine];return;}
        if(dx)[self passAction:StopLine+(data.ticket.start+dx+venture::stations)%venture::stations];
        if(dy)[self passAction:ModeLine+(int(data.ticket.rule)+dy+venture::rules)%venture::rules];
        if(code==30||code==33)[self passAction:code==30?SwapLast:SwapFirst];
    }else if(data.section==1){
        if(enter){[self passAction:PinItem];return;}
        if(code==30||code==33||dx)[self passAction:code==33||dx<0?OlderItems:NewerItems];
        else if(dy)[self passAction:IndexGroup+(data.index.group+5+dy)%5];
    }else if(data.section==5){
        if(enter){[self passAction:TryBody+hud.chosen];return;}
        if(code==30||code==33)[self passAction:code==33?OlderModels:NewerModels];
        if(dx||dy){
            hud.chosen=(hud.chosen+dx+dy*4+bodyCount)%bodyCount;
            data.subpage=hud.chosen/12;
        }
    }else if(data.section==4&&line.onboard){
        if(enter){if(line.done)[self passAction:AgainLine];else [self pauseGame];return;}
        if(dx)[self passAction:dx<0?PageMenu:PageShapes];
    }else{
        if(dx||dy)data.subpage=1-data.subpage;
        if(enter)[self passAction:PageMenu];
    }
    hud.needsDisplay=YES;
}
