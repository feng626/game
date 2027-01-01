// Source for the field guide art and the two seasonal challenge tickets.
// Compose still lifes directly, without a game loop, a player controller or a window.
#include "Studio.hpp"
#include "../Game/Showcase.hpp"
using namespace alley;
int main(int argc,const char**argv){@autoreleasepool{
    Scene town;town.build();
    Renderer art(MTLCreateSystemDefaultDevice(),@"Assets",town);
    art.resize(960,540,4);
    art.render(orchardPostcard(town),nil,true);art.save(@"Assets/Starts/4.png");
    art.render(ferryPostcard(town),nil,true);art.save(@"Assets/Starts/5.png");
    art.resize(512,288,4);
    setenv("ALBUM_FROM","96",0);setenv("ALBUM_END","108",0);
    return portraits(@"Assets/Album",town,art);
}}
