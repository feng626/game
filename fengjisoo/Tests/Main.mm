#include "Render.hpp"
#include <cstdio>
#include <cstring>
int main(int argc,const char** argv){
    @autoreleasepool{
        if(argc<2){
            fprintf(stderr,"replay dir [width height samples] [s|m|b|h|v|l|r|d|f] [shortcut] [right]\n"
                   "s stills, m movie, b GPU benchmark, h HUD stills, v movie with HUD, l light tests, r orbit tests, d trip stills, f trip film\n");
            return 1;
        }
        int w=argc>2?atoi(argv[2]):1600, h=argc>3?atoi(argv[3]):900, s=argc>4?atoi(argv[4]):4;
        char mode=argc>5?*argv[5]:'s';
        if(w<64||h<64||w>4096||h>4096||(s!=1&&s!=4)||!strchr("smbhvlrgctanpxdf",mode))return 1;
        return replay(@"Assets",[NSString stringWithUTF8String:argv[1]],w,h,s,mode,argc>6&&atoi(argv[6]),argc>7&&atoi(argv[7]));
    }
}
