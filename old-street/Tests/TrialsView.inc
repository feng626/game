    if(ui&&getenv("CUPS")){
        // Trial intros, reference cards and results use the exact same controls,
        // checkpoints and HUD objects as a human playthrough.
        auto save=[&](NSString* name,bool hud=true){
            game.focus(float(w)/h);
            game.compose(shot);renderer.render(shot,nil,true);
            auto data=renderer.pixels();if(hud)paintHUD(ui,data,w,h);
            renderer.save([dir stringByAppendingPathComponent:name],data.data());
        };
        ui.paused=YES;ui.page=book::Challenges;
        save(@"menu.png");
        ui.page=book::Map;
        for(int k=0;k<3;k++){
            ui.floorPage=k;ui.floorChoice=plan::rows(k)-1;
            save([NSString stringWithFormat:@"map-%d.png",k]);
        }
        ui.floorPage=-1;ui.page=book::Album;
        for(int k=0;k<9;k++){
            ui.chosen=k*12+1;save([NSString stringWithFormat:@"album-%d.png",k]);
        }
        ui.page=book::Records;
        for(int k=0;k<3;k++){
            ui.stampPage=k;save([NSString stringWithFormat:@"stamp-%d.png",k]);
        }
        ui.paused=NO;
        for(int mode=0;mode<CourseCount;mode++){
            Rides drive;drive.alt=1;drive.scenic=true;
            if(!trialStart(game,mode,assets.fileSystemRepresentation))return 61;
            game.camera.aspect=float(w)/h;trial.start(game,mode);ui.trialChoice=mode;
            save([NSString stringWithFormat:@"ready-%d.png",mode]);
            for(int n=0;n<300*120&&!trial.finished;n++){
                Input pad=drive.input(game,mode);
                trial.tick(game,pad);game.cues.clear();
                if(n==384)save([NSString stringWithFormat:@"play-%d.png",mode]);
                if(getenv("CARDS")&&(n+1)%120==0&&(n+1)<120*20)
                    save([NSString stringWithFormat:@"preview-%d-%02d.png",mode,(n+1)/120],false);
            }
            if(!trial.finished)return 63;
            printf("Challenge %d, score %d, %d points.\n",mode,trial.value(),trial.pickups);
            for(int n=0;n<trial.finaleTicks();n++){trial.tick(game,{});game.cues.clear();}
            ui.paused=YES;ui.page=book::Result;
            save([NSString stringWithFormat:@"result-%d.png",mode]);
            trial.close();ui.page=book::Challenges;
            save([NSString stringWithFormat:@"menu-%d.png",mode]);
            ui.paused=NO;
        }
        return 0;
    }
