#pragma once
#include "../MacPlayer/Renderer.hpp"
#include "../Game/Showcase.hpp"
namespace alley {
// Product photos for the field guide are rendered by the game itself. Framing is based
// on actual projected vertices, including the jaw, flags, rotor and working suspension.
static int portraits(NSString* directory,Scene& scene,Renderer& renderer){
    renderer.initialized=false;
    Game model(scene);model.size=1;model.time=1.78;
    int from=getenv("ALBUM_FROM")?std::max(0,atoi(getenv("ALBUM_FROM"))):0;
    int to=getenv("ALBUM_END")?std::min(bodyCount,atoi(getenv("ALBUM_END"))):bodyCount;
    for(int index=from;index<to;index++)@autoreleasepool{
        Body b=Body(index);
        Shot sh=portraitFrame(model,b,float(renderer.width)/renderer.height);
        if(sh.moving.empty())return 17;
        renderer.render(sh,nil,true);
        NSString *fn=[NSString stringWithFormat:@"%02d.png",index];
        renderer.save([directory stringByAppendingPathComponent:fn]);
        printf("Portrait %s  %s\n",fn.UTF8String,power(b).name);
    }
    return 0;
}
}
