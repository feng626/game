#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {
inline void studioLeaf(Builder& b,int side) {
    // Pivot local. u runs from the jamb to the meeting stile. The pin is
    // on the street face, so the heel clears the jamb on an outward push.
    auto at=[&](float u,float y,float z){return v(-side*u,y,z);};
    auto bar=[&](float u,float y,float z,float w,float d,float h,Mat m,float bevel=0) {
        b.block(at(u,y,z),v(w,d,h),m,bevel);
    };
    const Mat rail=wood(side<0?0x793621:0x803a25,.69f);
    const Mat frame=wood(0x713223,.78f).rotUV(), shadow=wood(0x482822,.72f);
    const Mat field=wood(side<0?0x91442a:0x8a4128,.62f).rotUV();
    const Mat copper=steel(0xb68246,.52f), ring=brass(0xe0ac58), patina=steel(0x60503a,.69f);
    const Mat cut=window(0x8ebbb1), putty(0xaaa880,Glaze,.57f,.74f);

    // Set one datum for the lock rail, the through bolts and the daylight
    // opening. Keep street light in the low camera as it nears the wood.
    constexpr float lock=.358f, lightBase=lock+.048f;
    constexpr float panelTop=lock-.027f, mid=(panelTop+.080f)*.5f;
    // Two stiles and three tenoned rails. A deeper bevel on the meeting
    // edges leaves clearance when the two doors just start to swing.
    bar(.027f,-.025f,.5915f,.048f,.046f,1.147f,frame,.0035f);
    bar(.426f,-.024f,.5915f,.062f,.042f,1.147f,frame,.0085f);
    bar(.2235f,-.025f,.055f,.359f,.041f,.066f,rail,.003f);
    bar(.2235f,-.025f,lock,.359f,.041f,.070f,rail,.003f);
    bar(.2235f,-.025f,1.132f,.359f,.041f,.058f,rail,.003f);
    for(float u:{.030f,.422f})for(float z:{.055f,lock,1.132f})
        bar(u,-.025f,z,.019f,.050f,.014f,wood(0xb16a3d,.36f));

    // Recessed old mahogany panel with a raised, chamfered field. The
    // bronze kick line and the glass ledge return on both faces.
    bar(.223f,-.025f,mid,.352f,.022f,panelTop-.080f,shadow.rotUV());
    bar(.223f,-.025f,mid,.302f,.035f,panelTop-.142f,field,.012f);
    bar(.223f,-.025f,.073f,.338f,.047f,.006f,copper);
    bar(.223f,-.025f,lightBase-.015f,.343f,.049f,.012f,shadow,.002f);
    bar(.223f,-.025f,lightBase-.008f,.338f,.033f,.006f,putty);

    // Only the polished edge is Glass. The large light at eye height and
    // the three small lights in the fan are open to the street and to sun.
    bar(.223f,-.025f,.954f,.358f,.031f,.026f,rail,.002f);
    constexpr float lipBottom=lightBase-.006f, lipTop=.941f;
    for(float u:{.0535f,.3925f}) {
        bar(u,-.025f,(lipBottom+lipTop)*.5f,.005f,.009f,lipTop-lipBottom,cut);
        bar(u,-.025f,1.035f,.005f,.009f,.136f,cut);
    }
    for(float z:{lightBase-.0025f,.9385f,.9695f,1.1005f})
        bar(.223f,-.025f,z,.334f,.009f,.005f,cut);
    for(float direction:{-1.f,1.f}) {
        V a=at(.223f+direction*.146f,-.025f,.961f);
        V c=at(.223f+direction*.074f,-.025f,1.109f);
        b.beam(a,c,.015f,.023f,wood(0x86412c,.35f),.002f,Y);
    }

    // Wraparound straps meet the small brass lands of StudioEntry. Their
    // only hinge line is local (0,0), shared at every opening angle.
    for(float z:{.188f,.954f}) {
        bar(.022f,-.026f,z,.044f,.052f,.055f,copper);
        b.rod(at(.0315f,-.054f,z),at(.0315f,.001f,z),.0068f,patina,8,-1,true);
    }
    // Each ring hangs on a through-stud. Keep both pulls well inboard
    // of the stile so neither pinches the other door or the side return.
    bar(.350f,-.025f,lock+.003f,.045f,.054f,.049f,patina,.005f);
    b.rod(at(.350f,-.071f,lock+.019f),at(.350f,.021f,lock+.019f),.0115f,copper,10,-1,true);
    for(int face:{-1,1})
        b.ring(at(.350f,-.025f+face*.039f,lock-.014f),Y*face,.036f,.0062f,ring,16,6);
}
} // namespace alley::darkroom
