#include "acoustic.hpp"
#include <emscripten.h>
#define API extern "C" EMSCRIPTEN_KEEPALIVE
using namespace alley;
namespace {
Mixer mixer;
AcousticPacket packet;
float stereo[4096];
}
API AcousticPacket* inputField(){return &packet;}
API void applyField(){packet.transfer<true>(mixer);}
API int16_t* track(int id,int frames){
    if(id<0||id>=int(Sound::Total)||frames<1||frames>3500000)return nullptr;
    auto& samples=mixer.tracks[id].frames;
    if(!samples.empty())return nullptr;
    samples.resize(frames*2);return samples.data();
}
API float* renderBlock(int n){
    if(n<1||n>2048)return nullptr;
    mixer.sample(stereo,n);return stereo;
}
