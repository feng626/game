#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {
inline void studioEntry(Builder& b) {
    // World space. The rough opening is 1.02 x 1.225 m; the finished
    // reveals are 920 mm apart. The two leaves turn on the brass lands.
    constexpr float cx=-3.53f;
    const Mat rose=wood(0x733d2a,.75f), ebony=wood(0x432924,.67f);
    const Mat jade=paint(0x245952,.83f), copper=steel(0xbd8850,.55f);
    const Mat patina=steel(0x526b59,.71f), foot=stone(0x907963,.58f);
    auto bar=[&](float x,float y,float z,float w,float d,float h,Mat m,float fillet=0) {
        b.block(v(cx+x,y,z),v(w,d,h),m,fillet);
    };
    // Retain a shallow return in the masonry. Only the shoe and its
    // wear line run across the passage, below both moving bottom rails.
    bar(0,-.083f,.003f,.930f,.396f,.006f,foot,.0013f);
    bar(0,-.044f,.0065f,.919f,.028f,.003f,copper);
    for(int side:{-1,1}) {
        auto jamb=[&](float x,float y,float z,float w,float d,float h,Mat m,float r=0) {
            bar(side*x,y,z,w,d,h,m,r);
        };
        jamb(.494f,-.077f,.585f,.060f,.402f,1.170f,ebony.rotUV());
        jamb(.503f,-.284f,.677f,.086f,.030f,1.066f,rose.rotUV(),.004f);
        jamb(.505f,.133f,.677f,.090f,.054f,1.066f,rose.rotUV(),.005f);
        jamb(.496f,-.176f,.585f,.072f,.016f,1.154f,jade);
        jamb(.501f,.063f,.585f,.082f,.012f,1.154f,copper);
        jamb(.504f,-.288f,.066f,.086f,.032f,.132f,foot);
        jamb(.506f,.138f,.066f,.088f,.062f,.132f,foot);
        jamb(.503f,-.297f,.139f,.081f,.013f,.016f,copper);
        jamb(.505f,.158f,.139f,.084f,.021f,.016f,copper);
        // Slim brass fillets catch the side light from either approach.
        jamb(.526f,-.300f,.652f,.007f,.005f,1.012f,copper);
        jamb(.534f,.161f,.652f,.009f,.007f,1.012f,copper);
        for(float z:{.188f,.954f})
            jamb(.467f,-.030f,z,.014f,.033f,.073f,copper);
    }

    // The deep soffit joins the upper returns. On the street, one enamel
    // nameplate uses the atlas already shared with the projection gallery.
    bar(0,-.077f,1.206f,1.048f,.398f,.072f,ebony);
    bar(0,.120f,1.343f,1.088f,.056f,.279f,rose,.005f);
    bar(0,.160f,1.347f,.919f,.051f,.211f,jade,.009f);
    for(float z:{1.252f,1.442f})bar(0,.185f,z,.883f,.008f,.008f,copper);
    for(int side:{-1,1}) {
        bar(side*.486f,.152f,1.343f,.041f,.029f,.241f,copper);
        bar(side*.488f,.166f,1.343f,.019f,.016f,.167f,patina);
    }
    b.letteringPanel(v(cx,.188f,1.347f),-X*.801f,Z*.145f,FilmClub,0xffdf98);
    // Seat the bottom rail on the inset timber head. The street plate
    // starts at z=1.475 and y=0.1875. Fold the drip below that corner.
    bar(0,.121f,1.535f,1.038f,.046f,.136f,ebony);
    bar(0,.1695f,1.625f,.988f,.026f,.059f,jade);
    bar(0,.137f,1.587f,1.079f,.086f,.029f,wood(0x956342,.69f),.004f);
    bar(0,.135f,1.468f,1.096f,.084f,.025f,ebony,.003f);
    bar(0,.170f,1.4585f,1.108f,.056f,.009f,patina);
    bar(0,.193f,1.4585f,1.093f,.013f,.008f,copper);

    // Plane one continuous apron with stepped shoulders over the two posts.
    // The light chamfer follows the two shoulders into the cutout.
    const V2 edge[]={{-.532f,1.475f},{-.467f,1.475f},{-.448f,1.507f},
        {-.409f,1.507f},{-.393f,1.531f},{-.357f,1.545f},{-.256f,1.549f},
        {.256f,1.549f},{.357f,1.545f},{.393f,1.531f},{.409f,1.507f},
        {.448f,1.507f},{.467f,1.475f},{.532f,1.475f}};
    const Mat worn=wood(0xb3814e,.61f);
    V prev[5]{};
    for(int i=0;i<int(std::size(edge));i++){
        V2 p=edge[i];
        float x=cx+p.x;
        V q[]={v(x,.129f,p.y),v(x,.163f,p.y),v(x,.169f,p.y+.006f),
               v(x,.169f,1.578f),v(x,.129f,1.578f)};
        if(i==0){
            b.quad(q[0],q[4],q[3],q[2],rose,-X);
            b.tri(q[0],q[2],q[1],rose,-X);
        }else for(int j=0;j<5;j++){
            int k=(j+1)%5;
            b.quad(prev[j],prev[k],q[k],q[j],j==1?worn:j==2?rose:ebony);
        }
        for(int j=0;j<5;j++)prev[j]=q[j];
    }
    b.quad(prev[0],prev[2],prev[3],prev[4],rose,X);
    b.tri(prev[0],prev[1],prev[2],rose,X);
    for(int side:{-1,1})bar(side*.486f,.170f,1.524f,.022f,.010f,.022f,copper);

    // Three little backlit exposures on the inside. The red sail crosses
    // the same river as the studio backdrop. Keep the opening below clear.
    bar(0,-.274f,1.341f,1.083f,.030f,.276f,rose);
    bar(0,-.291f,1.340f,.802f,.014f,.220f,ebony);
    for(int s:{-1,1}) {
        bar(s*.420f,-.291f,1.340f,.043f,.018f,.234f,copper);
        bar(0,-.283f,1.340f+s*.132f,1.095f,.041f,.031f,ebony,.003f);
    }
    const Mat light(0xc18d54,Lamp), sea(0x428078,Glaze,.33f,.71f);
    const Mat sail(0x9d3322,Plaster,.42f,.78f), brown(0x482e29,Solid);
    auto ink=[&](float x,float y,float z,float w,float h,Mat m) {
        V p=v(cx+x,y,z),u=X*(w*.5f),t=Z*(h*.5f);
        b.quad(p-u-t,p+u-t,p+u+t,p-u+t,m,-Y);
    };
    for(int k=-7;k<=7;k++)for(float z:{1.250f,1.430f})
        ink(k*.051f,-.2995f,z,.022f,.008f,patina);
    for(int i=-1;i<=1;i++) {
        const float x=.249f*i;
        bar(x,-.298f,1.340f,.222f,.007f,.143f,light);
        ink(x,-.3025f,1.286f,.221f,.034f,sea);
        V p=v(cx+x+i*.040f,-.304f,1.300f);
        b.quad(p+v(-.042f,0,-.009f),p+v(.039f,0,-.009f),
               p+v(.064f,0,.008f),p+v(-.057f,0,.008f),brown,-Y);
        b.tri(p+v(-.053f,0,.014f),p+v(-.008f,0,.014f),p+v(-.008f,0,.087f),sail,-Y);
        b.tri(p+v(.006f,0,.014f),p+v(.048f,0,.014f),p+v(.006f,0,.066f),sail,-Y);
        ink(x+i*.040f,-.3055f,1.349f,.006f,.088f,brown);
    }
    b.rod(v(cx-.187f,-.301f,1.373f),v(cx-.187f,-.304f,1.373f),.020f,sail,10,-1,true);
    b.tri(v(cx+.140f,-.304f,1.304f),v(cx+.223f,-.304f,1.304f),v(cx+.140f,-.304f,1.363f),patina,-Y);
}
} // namespace alley::darkroom
