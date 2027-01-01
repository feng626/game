    if(mode=='f'){
        // Source ranges in 60 Hz frames. Drive one continuous 120 Hz run
        // through the gaps. No speedups, checkpoints or camera overrides.
        struct Cut { int first,end; const char *chapter; };
        constexpr Cut timeline[]={
            {26,1707,"文具盒咬穿收音机"},
            {2004,2364,"从集市滚进橘园"},
            {2852,3886,"橘园索道和江桥 07 路"},
            {4397,4560,"吞下吊脚楼"},
            {4776,5422,nullptr},
            {6270,6918,"追灯鲤，看烟花"},
            {7649,8187,"龙舟变游轮"},
            {8591,8910,"一口吞下红拱桥"},
            {9258,9470,nullptr},
            {10012,10146,"游乐港的红帆船"},
            {10364,11079,nullptr},
            {11977,12727,"穿过光环，追上云鲸"}
        };
        constexpr int total=[](auto& cuts){
            int count=0,stop=0;
            for(auto c:cuts){
                if(c.first<stop||c.end<=c.first)return 0;
                count+=c.end-c.first;stop=c.end;
            }
            return count;
        }(timeline);
        static_assert(total==60*120);
        auto path=[&](NSString *name){return [dir stringByAppendingPathComponent:name];};
        bool sketch=getenv("STILLS")!=nullptr;
        int skip=sketch?std::max(1,atoi(getenv("STILLS"))):1;
        FILE* raw=nullptr;
        if(!sketch){
            NSString *pipe=path(@"Game.bgra");
            struct stat st;
            if(lstat(pipe.fileSystemRepresentation,&st)||!S_ISFIFO(st.st_mode))return 11;
            raw=fopen(pipe.fileSystemRepresentation,"wb");
            if(!raw)return 11;
        }
        FILE* sound=fopen(path(@"Game.pcm").fileSystemRepresentation,"wb");
        if(!sound)return 11;
        ui.scoreOnly=YES;
        Mixer mixer;
        mixer.load(assets.fileSystemRepresentation);
        for(auto& track:mixer.tracks)if(track.frames.empty())return 13;
        film::Sequence route;
        int tick=0,frames=0,rendered=0;
        std::vector<std::pair<int,const char*>> titles;
        auto advance=[&](bool onScreen){
            game.step(route.play(game,tick++));
            if(onScreen){
                mixer.update(game,false);
                for(auto cue:game.cues)mixer.push(cue);
                float pcm[800];
                mixer.sample(pcm,400);
                if(fwrite(pcm,sizeof(float),800,sound)!=800)return false;
            }
            game.cues.clear();
            return true;
        };
        double sum=0;
        for(auto cut:timeline){
            if(cut.chapter)titles.emplace_back(frames,cut.chapter);
            while(tick<cut.first*2)advance(false);
            while(tick<cut.end*2)@autoreleasepool{
                if(tick==2*cut.first||tick==2*cut.end-2||!(frames%skip)){
                    game.compose(shot);
                    renderer.render(shot,nil,true);
                    auto data=renderer.pixels();
                    paintHUD(ui,data,w,h);
                    sum+=renderer.lastTime;rendered++;
                    if(data.size()!=size_t(w*h*4))return 14;
                    if(sketch)renderer.save(path([NSString stringWithFormat:@"beat-%05d.png",frames]),data.data());
                    else if(fwrite(data.data(),1,data.size(),raw)!=data.size())return 15;
                }
                if(!advance(true)||!advance(true))return 16;
                frames++;
                if(frames%600==0||tick==2*cut.end){
                    printf("Film %4d/%d, source %.2fs. %s, %.2fm, %d meals. GPU %.2fms. Elapsed %.2fs\n",
                        frames,total,tick/120.,power(game.body).name,game.size,game.swallowed,
                        1000*sum/rendered,ms(start)*.001);
                    fflush(stdout);
                }
            }
        }
        if(raw&&fclose(raw))return 17;
        if(fclose(sound))return 17;
        std::ofstream meta(path(@"Chapters.txt").fileSystemRepresentation);
        meta<<";FFMETADATA1\ntitle=一口老街 · 从文具盒到云鲸\n";
        // Include two milestones in the uninterrupted opening shots.
        titles.emplace_back(15*60,"冲出修理铺");
        titles.emplace_back(42*60,"回头吃掉出发的房子");
        std::sort(titles.begin(),titles.end());
        for(size_t i=0;i<titles.size();i++){
            meta<<"[CHAPTER]\nTIMEBASE=1/60\nSTART="<<titles[i].first
                <<"\nEND="<<(i+1<titles.size()?titles[i+1].first:frames)
                <<"\ntitle="<<titles[i].second<<"\n";
        }
        meta.close();
        if(!meta||frames!=total||!game.completed()||game.line.count()!=7||game.docks.lanterns!=7||
            game.swallowed!=663||!game.has(Body::ClipperShip)||game.formCount()!=57)return 18;
        printf("Film PASS. %d frames, %d renders, 7 nets, 7 lamps, 57 forms.\n",frames,rendered);
        return 0;
    }
