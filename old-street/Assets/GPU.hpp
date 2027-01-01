// This layout is shared by the Objective-C++ renderer and the Metal shader.
#ifdef __METAL_VERSION__
#include <metal_stdlib>
using namespace metal;
#else
#include <simd/simd.h>
using float4=simd_float4;
using float4x4=simd_float4x4;
#endif
struct Frame {
    float4x4 camera;
    float4x4 nearLight;
    float4x4 farLight;
    float4x4 moveLight;
    float4x4 streetLight;
    float4 eyeTan;
    float4 directionAspect;
    float4 rightTime;
    float4 upSun;
    float4 sunlight;
    float4 size;
    float4 effects;
    float4 world;
    float4 anchor;
    float4 opening;
    float4 projection;
    float4 puppet;
    float4 doorway;
    float4 gust;
    float4 waterHull;
    float4 waterRing;
    float4 loft;
    float4 ripple;
    float4 pulse;
    float4 lights[5];
    float4 blob[32];
    float4 release;    // projected centre in UV, camera depth and phase
    float4x4 studioLight;
    float4 studio;     // skylight direction and door opening, negative outside
    float4 plaster;   // studio contact xyz, seconds elapsed
    float4 scuff[6];  // xyz centre, w remaining lifetime in (0,1]
    float studioDaylight; // faded daylight, including dust outside the room
    float clean;          // suppress the outline, retain physical occlusion
    float4 biteAir[2];    // cloud centre in world space, radius
    float4 biteLight;     // two strengths, 1 + side shutter lift, street shutter lift
    float4 catchUV;       // screen-space grasp centre xy and inverse crop size zw
    float4 settling[4];   // two low, spreading lobes at each real road contact
    float4 dustLight;
    float4 dustBounds;     // conservative union of projected impact footprints
    float4 atmosphere;     // local circuit, shade, water depth, breaker state
    float4 optics;         // clear span on the view axis, aperture in pixels, detail level
    float4 sunDisk;        // shadow texels per unit depth xy, light basis scale z, source radius w
    float4 heaters[4];     // receiver left pair and right pair, centre and scale
};
struct Instance {
    float4x4 matrix;
    float4 tint;
    float4 mark;
};
