#import <Foundation/Foundation.h>
#import <CoreText/CoreText.h>
#include "../Game/Mesh.hpp"
using namespace alley;
NSString* str(const char* p){return [NSString stringWithUTF8String:p];}
int main(){@autoreleasepool{
    // Typeset the original shop signs once. The executable needs no extra fonts.
    const int w=2048,h=sheetRows*256;
    CGColorSpaceRef gray=CGColorSpaceCreateDeviceGray();
    CGContextRef ctx=CGBitmapContextCreate(nullptr,w,h,8,w,gray,kCGImageAlphaNone);
    CGColorSpaceRelease(gray);
    if(!ctx)return 1;
    CGContextSetGrayFillColor(ctx,0,1);
    CGContextFillRect(ctx,CGRectMake(0,0,w,h));
    CGContextSetGrayFillColor(ctx,1,1);
    for(int i=0;i<LabelCount;i++)@autoreleasepool{
        bool brush=i==ShopLogo||i==Tea||i==FruitLogo||i==Garage||i==FairQuay||i==Festival||i==BayTea||i==ClockworkCourt||i==BackToShop||i==FilmClub||i==KitchenSign||i==FarmSign||i==CoralSign;
        NSString* path=brush?@"/System/Library/Fonts/Supplemental/Songti.ttc":@"/System/Library/Fonts/STHeiti Medium.ttc";
        auto descriptors=CTFontManagerCreateFontDescriptorsFromURL((__bridge CFURLRef)[NSURL fileURLWithPath:path]);
        if(!descriptors||CFArrayGetCount(descriptors)==0)return 3;
        auto face=CTFontCreateWithFontDescriptor((CTFontDescriptorRef)CFArrayGetValueAtIndex(descriptors,0),152,nullptr);
        CFRelease(descriptors);
        NSDictionary* attrs=@{(__bridge NSString*)kCTFontAttributeName:(__bridge id)face,
            (__bridge NSString*)kCTForegroundColorFromContextAttributeName:@YES};
        NSAttributedString* text=[[NSAttributedString alloc]initWithString:str(lettering[i]) attributes:attrs];
        auto line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)text);
        CGRect rect=CTLineGetBoundsWithOptions(line,kCTLineBoundsUseGlyphPathBounds);
        CGContextSaveGState(ctx);
        CGContextTranslateCTM(ctx,(i%4)*512+256,h-(i/4)*256-128);
        CGContextScaleCTM(ctx,473./std::max(1.,rect.size.width),198./std::max(1.,rect.size.height));
        CGContextSetTextMatrix(ctx,CGAffineTransformIdentity);
        CGContextSetTextPosition(ctx,-CGRectGetMidX(rect),-CGRectGetMidY(rect));
        CTLineDraw(line,ctx);CGContextRestoreGState(ctx);
        CFRelease(line);CFRelease(face);
    }
    NSData *data=[NSData dataWithBytes:CGBitmapContextGetData(ctx) length:w*h];
    CGContextRelease(ctx);
    return [data writeToFile:@"Assets/Lettering.r8" atomically:YES]?0:2;
}}
