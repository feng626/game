#import <AppKit/AppKit.h>
#include <initializer_list>
static NSColor* ink(int c){return [NSColor colorWithSRGBRed:(c>>16)/255. green:((c>>8)&255)/255. blue:(c&255)/255. alpha:1];}
static void plate(CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat r,int a,int b){
    auto p=[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x,y,w,h) xRadius:r yRadius:r];
    auto g=[[NSGradient alloc]initWithStartingColor:ink(a) endingColor:ink(b)];
    [g drawInBezierPath:p angle:-79];
}
int main(){@autoreleasepool{
    auto rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:1024 pixelsHigh:1024 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:4096 bitsPerPixel:32];
    [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithBitmapImageRep:rep]];
    auto shadow=[NSShadow new];shadow.shadowColor=[[NSColor blackColor]colorWithAlphaComponent:.38];shadow.shadowBlurRadius=27;shadow.shadowOffset=NSMakeSize(0,-15);
    [NSGraphicsContext saveGraphicsState];[shadow set];plate(92,92,840,840,192,0x407268,0x102525);[NSGraphicsContext restoreGraphicsState];
    plate(108,108,808,808,179,0xf1be6a,0x9e5928);plate(117,117,790,790,171,0xc83e21,0x771e10);
    plate(119,238,786,662,159,0xffdc7a,0x7b5024);plate(119,262,786,638,151,0xf97439,0xb11e17);
    plate(141,287,742,589,133,0xffb15e,0xed6228);plate(147,293,730,577,128,0xe94b28,0xb22316);
    for(int i=0;i<2;i++){
        auto p=[NSBezierPath bezierPath];[p moveToPoint:NSMakePoint(650,807)];
        [p lineToPoint:NSMakePoint(309,548)];[p lineToPoint:NSMakePoint(488,548)];
        [p lineToPoint:NSMakePoint(374,341)];[p lineToPoint:NSMakePoint(725,616)];
        [p lineToPoint:NSMakePoint(545,616)];[p closePath];
        if(i==0){auto x=[NSAffineTransform transform];[x translateXBy:0 yBy:-12];[p transformUsingAffineTransform:x];[ink(0x8f2819) set];[p fill];}
        else{auto g=[[NSGradient alloc]initWithStartingColor:ink(0xffffd2) endingColor:ink(0xffc35c)];[g drawInBezierPath:p angle:-90];}
    }
    for(int i:{241,642})plate(i,226,136,48,16,0xffed9c,0x7d4519);
    plate(432,158,160,151,26,0x92401b,0x5f2312);plate(439,172,146,137,19,0xfed577,0xb37332);
    plate(464,199,96,72,12,0x642313,0x9f4c20);plate(459,220,106,69,14,0xffe29a,0xc28132);
    NSData* image=[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    return [image writeToFile:@".work/AppIcon.png" atomically:YES]?0:1;
}}
