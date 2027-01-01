#pragma once
#include "Models.hpp"
namespace alley {
// Positions and radii are in each toy's own modelling space.
// The hinge is converted to metres before rotating, including on very long ships.
struct Muzzle {
    V center=O,radius=O;
    int hue=0,teeth=0;
    float angle=.33f;
    bool valid()const{return radius.x>0;}
};
inline Muzzle muzzle(Body b){
    switch(b){
        case Body::Swan:return {v(0,.361,.734),v(.165,.098,.028),0xee7d20,0,.59f};
        case Body::Duck:return {v(0,.433,.568),v(.271,.18,.046),0xff9324,0,.72f};
        case Body::Whale:case Body::Orca:return {v(0,.273,.172),v(.322,.221,.093),0xffe8c6,11,.225f};
        case Body::SkyWhale:return {v(0,.265,.269),v(.293,.217,.092),0xf6deb4,11,.242f};
        case Body::Turtle:return {v(0,.406,.156),v(.127,.093,.052),0xf3bb57,0,.47f};
        case Body::Paddle:return {v(0,.336,.132),v(.237,.179,.075),0xc93c28,7,.226f};
        case Body::Submarine:return {v(0,.344,.173),v(.277,.163,.097),0xf0ac32,8,.246f};
        case Body::Jelly:return {v(0,.383,.568),v(.146,.122,.049),0xaf68a5,5,.593f};
        case Body::Squid:return {v(0,.327,.464),v(.12,.096,.045),0xe87088,0,.52f};
        case Body::Crab:return {v(0,.252,.283),v(.166,.142,.093),0xbb3021,8,.421f};
        case Body::Beachball:return {v(0,.367,.23),v(.279,.158,.09),0xd73629,8,.559f};
        case Body::Pelican:return {v(0,.389,.486),v(.119,.207,.119),0xed9822,0,.81f};
        case Body::Seaplane:return {v(0,.357,.332),v(.106,.149,.127),0xd03623,8,.257f};
        case Body::Chopper:return {v(0,.354,.284),v(.204,.151,.128),0xe4b340,7,.297f};
        case Body::Blimp:return {v(0,.371,.419),v(.258,.133,.104),0xb93a1e,9,.305f};
        case Body::Balloon:return {v(0,.286,.459),v(.203,.108,.037),0x952924,6,.56f};
        case Body::Kite:return {v(0,.318,.371),v(.068,.097,.069),0xf49823,0,.425f};
        case Body::SkyTrain:return {v(0,.382,.243),v(.351,.133,.099),0x2c6a66,9,.241f};
        case Body::Umbrella:case Body::Palace:case Body::Observatory:
            return {v(0,.275,.156),v(.207,.166,.086),0xbd5534,7,.482f};
        case Body::Satellite:return {v(0,.163,.351),v(.136,.156,.083),0xf0bf65,6,.358f};
        case Body::Ferris:case Body::Carousel:return {v(0,.364,.054),v(.246,.151,.051),0xd3472b,7,.204f};
        default:return {};
    }
}
inline void buildJaw(Models& m,Muzzle f){
    m.at(trans(f.center)*scale(f.radius),[&]{
        m.ball(-Z*.213,v(1,1,.818),lacquer(f.hue,.48),26,11);
        m.ball(Z*.239,v(.941,.941,.474),tire(0x411e23),24,9);
        m.ball(Z*.571+Y*.391,v(.579,.463,.186),lacquer(0xcb5e50,.388),13,6);
        // Broad porcelain ends hold a light edge in silhouette. The roots
        // stay inside the old circular sockets and leave a dark slit across
        // the tongue. Same tooth centres and tip heights, 44 faces per cap.
        const Mat porcelain(0xffedcb,Glaze,.13f,.415f,.047f);
        constexpr V2 rim[]={{-.72f,-1},{.72f,-1},{1,0},{.72f,1},{-.72f,1},{-1,0}};
        const int n=f.teeth;
        for(int i=0;i<n;i++){
            float a=(i/float(n-1)-.5f)*2.413f;
            V out=heading(a),tangent=across(a),base=out*.881f+Z*.159f;
            float height=n>8?.331f*2.1f:.386f*1.68f;
            uint32_t first=uint32_t(m.vertices.size());
            auto course=[&](float h,float w,float depth,float slope,float ao){
                for(V2 q:rim){
                    V point=base+(tangent*(w*q.x)+out*(depth*q.y))/float(n)+Z*(h*height);
                    V normal=tangent*(q.x*(q.y==0.f?1.f:.38f))+out*q.y+Z*slope;
                    // Builder transforms normals with the modelling frame.
                    // Compensate for the non-uniform muzzle radii here.
                    m.vertex(point,normal/(f.radius*f.radius),m.flat(point,normal),porcelain,ao);
                }
            };
            course(0,.95f,.58f,.0f,.38f);
            course(.46f,.91f,.54f,.04f,.71f);
            course(.83f,.83f,.44f,.135f,.96f);
            course(1,.69f,.31f,1.19f,1);
            for(uint32_t j=0;j<18;++j){
                uint32_t k=j%6==5?j-5:j+1;
                m.quadI(first+j,first+k,first+k+6,first+j+6);
            }
            for(uint32_t j=1;j<5;++j){
                m.triI(first,first+j+1,first+j);
                m.triI(first+18,first+18+j,first+19+j);
            }
        }
    });
}
}
