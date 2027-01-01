#include "Play.hpp"
#include "StudioFloor.hpp"
#include "DarkroomWalls.hpp"
#include "BanyanWell.hpp"
#include "StoryShelf.hpp"
#include "StudioRoof.hpp"
#include "KeepsakeBoard.hpp"
#include "CameraStand.hpp"
#include "PrintCard.hpp"
#include "StudioEntry.hpp"
#include "StudioLeaf.hpp"
#include "WallPress.hpp"
#include "SwingSliver.hpp"

namespace alley {
namespace {
// Small pieces of a torn paper photograph on the green wall. The oval
// viewfinder is centred on the part the player can knock out first.
void patchMark(Builder& b){
    using namespace darkroom;
    constexpr float x=inner+.0013f;
    constexpr float y=-4.266f,z=.377f;
    auto panel=[&](float layer,float a,float h,float w,float d,Mat m){
        V p=v(x+layer,y+a,z+h),u=Y*(.5f*w),up=Z*(.5f*d);
        b.quad(p-u-up,p+u-up,p+u+up,p-u+up,m,X);
    };
    Mat ivory(0xe3c796),blue(0x274756),rust(0xae422d);
    panel(0,0,0,.379f,.311f,ivory);
    panel(.0004f,0,.014f,.354f,.245f,blue);
    panel(.0009f,0,.003f,.218f,.126f,ivory);
    panel(.001f,-.015f,.081f,.088f,.043f,ivory);
    panel(.0013f,0,.014f,.214f,.038f,rust);
    auto spot=[&](float a,float h,float r,Mat ink,float d){
        V p=v(x+d,y+a,z+h);
        for(int i=0;i<20;++i){
            float t=tau*i/20,s=tau*(i+1)/20;
            b.tri(p,p+(Y*cosf(t)+Z*sinf(t))*r,p+(Y*cosf(s)+Z*sinf(s))*r,ink);
        }
    };
    spot(.006f,.005f,.060f,ivory,.0017f);
    spot(.006f,.005f,.046f,blue,.0021f);
    spot(.019f,.026f,.012f,ivory,.0025f);
    panel(.0025f,-.043f,-.132f,.264f,.0064f,rust);
    for(int side:{-1,1}){
        V p=v(x+.0032f,y+side*.151f,z+.145f);
        V r=.039f*Y+side*.013f*Z,d=-side*.006f*Y+.018f*Z;
        b.quad(p-r-d,p+r-d,p+r+d,p-r+d,Mat(0xc0a276));
    }
}
}
void Scene::studioArt(){
    using namespace darkroom;
    auto& a=studio;
    // All auxiliary meshes are appended after the saved groups. A dormant
    // wall takes one draw. The same vertices split into eight rows or cells.
    for(int i=0;i<64;++i)a.section[i]=model([&]{plasterCell(*this,i);});
    a.whole=joined(a.section[0],a.section[63]);
    for(int j=0;j<8;j++)a.row[j]=joined(a.section[8*j],a.section[8*j+7]);
    a.chip=model([&]{plasterChip(*this);});
    a.frame=model([&]{patchMark(*this);});
    a.inside[0]=model([&]{studioFloor(*this);});
    a.inside[1]=model([&]{banyanWell(*this);});
    a.inside[2]=model([&]{darkroomWalls(*this);});
    a.inside[3]=model([&]{studioRoof(*this);});
    a.inside[4]=model([&]{storyShelf(*this);});
    a.inside[5]=model([&]{keepsakeBoard(*this);});
    a.inside[6]=model([&]{
        // The existing workshop has a cream exterior. Line the opposite
        // face in the same claret limewash as the revealed wall sections.
        auto lining=[&](float y0,float y1,float z0,float z1){
            float x=outer-.001f;
            quad(v(x,y0,z0),v(x,y0,z1),v(x,y1,z1),v(x,y1,z0),Mat(0x9c4135,Plaster,2.46f,.87f),-X);
        };
        // The board ends in the workshop stop at x=-2.69. Bridge the
        // wall bed rather than leaving the street visible beneath a bite.
        // Keep the timber flush so the wheels cross it without a step.
        const float x=(inner+outer)*.5f, y=(back+front)*.5f;
        block(v(x,y,-.0088f),v(.136f,front-back,.020f),wood(0x694127),.001f);
        for(float side:{-.051f,.051f}){
            block(v(x+side,y,.0015f),v(.0055f,front-back,.0008f),steel(0x92714d,.68f));
            for(int k=0;k<=4;k++)spin(v(x+side,back+.055f+k*(front-back-.11f)*.25f,.0021f),
                                      {{.0052f,-.0004f},{.0046f,.00013f},{0,.0002f}},steel(0x785539,.61f),8);
        }
        lining(-5.44f,back,0,3.06f);
        lining(front,-.27f,0,3.06f);
        lining(back,front,1.48f,3.06f);
        // Plaster stops on the old seams of the patch. Two solid trim
        // strips seal the chalk hairlines seen when looking along the wall.
        for(float y:{back,front})
            block(v(outer-.006f,y,.741f),v(.019f,.033f,1.482f),wood(0x623325),.0023f);
    });
    a.room=joined(a.inside[0],a.inside[6]);
    StandCuts cuts;
    a.rail=model([&]{cameraStand(*this,&cuts);});
    a.frontage=model([&]{studioEntry(*this);});
    for(int side:{-1,1})a.leaf[side>0]=model([&]{studioLeaf(*this,side);});
    for(int i=0;i<3;i++)a.print[i]=model([&]{printCard(*this,i);});
    cuts.attach(*this,a.rail,pieces);
    auto solid=[&](V lo,V hi,int tag=0,bool cam=true){
        walls.push_back({lo,hi,cam,shopID,1,0,tag});
    };
    solid(v(-5.88f,-5.52f,0),v(-5.82f,-.27f,3.07f));
    solid(v(-5.82f,-5.5f,0),v(outer,-5.44f,3.07f));
    solid(v(-5.87f,-.268f,0),v(doorX-jamb,.102f,3.145f));
    solid(v(doorX+jamb,-.268f,0),v(-2.743f,.102f,3.145f));
    solid(v(doorX-jamb,-.268f,1.17f),v(doorX+jamb,.102f,3.145f));
    solid(v(doorX-jamb,-.088f,0),v(doorX+jamb,0,1.17f),Door);
    solid(v(-5.26f,-4.22f,-.05f),v(-4.02f,-2.98f,.17f));
    solid(darkroom::tree-v(.405f,.416f,0),darkroom::tree+v(.405f,.416f,3.5f));
    solid(v(-5.82f,-2.405f,0),v(-5.355f,-.515f,.711f));
    V trolley=stand-heading(standYaw)*.0645f;
    obstacle(trolley+Z*.176f,v(.634f,.511f,.352f),true,standYaw);
    walls.back().owner=shopID;walls.back().binding=Plinth;
    for(int i=0;i<64;i++){
        V c=middle(i);
        V d=v(.0575f,span*.5f,rise*.5f);
        solid(c-d,c+d,1+i);
    }
}
}
