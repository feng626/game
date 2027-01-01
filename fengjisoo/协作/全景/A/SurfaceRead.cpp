// Read-only statistics in Renderer::source's native byte space, no Metal.
// From project root, one JPEG path per argument. Output is normalized 0..1.
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>

namespace {
struct Stats {
    unsigned bins[256]{};
    double sum=0;
    void add(unsigned n){++bins[n];sum+=n;}
    double q(double f,size_t count)const {
        size_t stop=size_t(f*(count-1)),total=0;
        for(unsigned i=0;i<256;++i)if((total+=bins[i])>stop)return i/255.;
        return 1;
    }
    double avg(size_t count)const{return sum/(count*255.);}
};
bool read(const char* file) {
    auto url=CFURLCreateFromFileSystemRepresentation(nullptr,reinterpret_cast<const UInt8*>(file),strlen(file),false);
    if(!url)return false;
    auto source=CGImageSourceCreateWithURL(url,nullptr);
    CFRelease(url);
    if(!source)return false;
    CGImageRef image=CGImageSourceCreateImageAtIndex(source,0,nullptr);
    CFRelease(source);
    if(!image)return false;
    size_t w=CGImageGetWidth(image),h=CGImageGetHeight(image);
    auto space=CGColorSpaceCreateDeviceRGB();
    auto ctx=CGBitmapContextCreate(nullptr,w,h,8,4*w,space,uint32_t(kCGImageAlphaNoneSkipLast)|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);
    if(!ctx){CGImageRelease(image);return false;}
    CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);
    CGImageRelease(image);
    auto p=static_cast<unsigned char*>(CGBitmapContextGetData(ctx));
    std::array<Stats,4> s{};
    size_t n=w*h;
    for(size_t i=0;i<n;++i,p+=4){
        for(int j=0;j<3;++j)s[j].add(p[j]);
        s[3].add((30*p[0]+59*p[1]+11*p[2]+50)/100);
    }
    CGContextRelease(ctx);
    const char* name=strrchr(file,'/');
    printf("%-8s  avg",name?name+1:file);
    for(auto& c:s)printf(" %.3f",c.avg(n));
    printf("   luma");
    for(double quantile:{.02,.16,.5,.84,.98,.995})printf(" %.3f",s[3].q(quantile,n));
    printf("   green");
    for(double quantile:{.02,.5,.98})printf(" %.3f",s[1].q(quantile,n));
    puts("");
    return true;
}
}
int main(int argc,char** argv) {
    for(int i=1;i<argc;++i)if(!read(argv[i]))return 1;
    return 0;
}
