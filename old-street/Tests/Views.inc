    if(mode=='d'){
        int step=getenv("STILLS")?std::max(1,atoi(getenv("STILLS"))):120;
        int first=getenv("BEG")?std::max(0,int(lround(atof(getenv("BEG"))*120))):0;
        int end=getenv("TO")?int(lround(atof(getenv("TO"))*120)):120*300;
        bool overlay=getenv("HUD")!=nullptr;
        ui.scoreOnly=getenv("COMPACT")!=nullptr;
        film::Sequence route;
        if(getenv("PATH_ID"))route.tour.shop.path=ShopRoutes::Path(atoi(getenv("PATH_ID")));
        int section=-1;
        const bool profile=getenv("PROFILE_GPU")!=nullptr;
        std::array<std::vector<double>,16> bySection;
        double sum=0;int frames=0;
        for(int i=0;i<end;i++)@autoreleasepool{
            auto& tour=route.tour;
            if(section!=tour.part){
                section=tour.part;printf("Section %02d at %6.2fs. %.2fm. %d swallowed, %s\n",section,i/120.f,game.size,game.swallowed,power(game.body).name);fflush(stdout);
            }
            if(profile&&i>=first&&(i-first)%step==0){
                game.compose(shot);renderer.render(shot,nil,true);
                if(frames>8&&section>=0&&section<16)bySection[section].push_back(renderer.lastTime*1e3);
                sum+=renderer.lastTime;frames++;
            }else if(i>=first&&(i-first)%step==0){
                game.compose(shot);renderer.render(shot,nil,true);
                sum+=renderer.lastTime;frames++;
                auto data=renderer.pixels();if(overlay)paintHUD(ui,data,w,h);
                if(getenv("LIGHTMETER")){
                    // Sample the same two RGBA16Float buffers immediately before
                    // the display transform. Helps catch channel clipping at dusk.
                    auto mem=[renderer.gpu newBufferWithLength:512 options:MTLResourceStorageModeShared];
                    auto cmd=[renderer.queue commandBuffer];
                    auto blit=[cmd blitCommandEncoder];
                    const int x=w*5/9,y=h/25;
                    for(int k=0;k<2;k++){
                        Texture tex=k?renderer.geometry:renderer.linear;
                        [blit copyFromTexture:tex sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(x,y,0)
                             sourceSize:MTLSizeMake(1,1,1) toBuffer:mem destinationOffset:256*k destinationBytesPerRow:256 destinationBytesPerImage:256];
                    }
                    [blit endEncoding];[cmd commit];[cmd waitUntilCompleted];
                    auto hdr=(__fp16*)mem.contents;
                    auto rgb=data.data()+(y*w+x)*4;
                    printf("Dusk %.2f, depth %.3f linear %.5f %.5f %.5f rgb %d %d %d\n",shot.dusk,float(hdr[131]),float(hdr[0]),float(hdr[1]),float(hdr[2]),rgb[2],rgb[1],rgb[0]);
                }
                renderer.save([dir stringByAppendingPathComponent:[NSString stringWithFormat:@"take-%05d.png",i]],data.data());
            }
            if(tour.arrived>=0&&game.time-tour.arrived>=6.09f)break;
            game.step(route.play(game,i));game.cues.clear();
        }
        if(profile)for(size_t n=0;n<bySection.size();n++){
            auto& row=bySection[n];
            if(row.empty())continue;
            std::sort(row.begin(),row.end());
            printf("GPU %02zu samples %4zu mean %5.2fms p50 %5.2fms p95 %5.2fms max %5.2fms\n",n,row.size(),
                std::accumulate(row.begin(),row.end(),0.)/row.size(),row[row.size()/2],row[row.size()*95/100],row.back());
        }
        printf("Trip: %.2fs, %d stills, GPU %.2fms. %d objects, %d forms, %d nets, %d lamps\n",
             game.time,frames,1000*sum/std::max(1,frames),game.swallowed,game.formCount(),game.line.count(),game.docks.lanterns);
        return end<120*300||game.completed()?0:8;
    }
