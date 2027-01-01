#pragma once
#include "Mixer.hpp"

namespace alley {
// Only the sound field and short-lived contacts cross the AudioWorklet port.
// All voice lifetimes, cooldowns, reflections and mixing use the shared mixer.
struct AcousticPacket {
    float values[40]{};
    uint32_t contacts=0,cues=0;
    std::array<acoustics::Gesture,16> hits{};
    std::array<Cue,64> sounds{};
    template<bool read> void transfer(Mixer& mix){
        auto& a=mix.listener;
        std::atomic<float>* slots[]={
            &mix.volume,&mix.ambient,&mix.drive,&mix.wheelGain,&mix.harbor,&mix.music,&mix.flying,&mix.latitude,
            &mix.groveGain,&mix.nightGain,&mix.room.closed,&mix.room.walls,&mix.room.hole,&mix.room.hard,
            &mix.cabinet.gain,&mix.cabinet.direction,&mix.fan.gain,&mix.fan.direction,
            &mix.traffic.gain,&mix.traffic.direction,&mix.flow.gain,&mix.flow.direction,
            &a.weight,&a.fibre.gain,&a.fibre.side,&a.tin.gain,&a.tin.side,&a.mortar.gain,&a.mortar.side,
            &a.blind.gain,&a.blind.side,&a.wings.gain,&a.wings.side,
            &mix.effectsGain.requested,&mix.ambienceGain.requested,&mix.scoreGain.requested
        };
        static_assert(std::size(slots)<=40);
        for(size_t i=0;i<std::size(slots);++i){
            if constexpr(read)slots[i]->store(values[i]);
            else values[i]=slots[i]->load();
        }
        if constexpr(read){
            for(unsigned i=0;i<contacts&&i<hits.size();++i)a.post(hits[i]);
            for(unsigned i=0;i<cues&&i<sounds.size();++i)mix.push(sounds[i]);
        }else{
            contacts=0;
            a.drain([&](const auto& hit){if(contacts<hits.size())hits[contacts++]=hit;});
        }
    }
};
}
