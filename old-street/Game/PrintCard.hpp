#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {

// 0 banyan, 1 route 07, 2 customs clock. The caller places and animates the
// card. All coordinates in the drawing are millimetres in the XZ plane.
inline void printCard(Builder& b, int scene) {
    const int photo = (scene%3+3)%3;
    auto matte = [](int rgb) { return Mat(rgb,Solid,1,.87f); };
    const Mat paper=matte(0xfff1d8), edge=matte(0xd2b990), back=matte(0xe6d4b4);
    const Mat ink=matte(0x20373d), jade=matte(0x216255), leaf=matte(0x76a953);
    const Mat red=matte(0xc4402a), light=matte(0xffe9b6);
    const Mat sky=matte(photo==0 ? 0xf6d69f : photo==1 ? 0x9bd1cb : 0xf29a76);

    b.at(scale(.001f),[&] {
        // A recessed 116 mm square. The bottom border is left blank.
        auto rim = [](float halfX,float halfZ,float y,float z=0.f) {
            return std::array<V,4>{v(-halfX,y,z-halfZ),v(halfX,y,z-halfZ),
                                   v(halfX,y,z+halfZ),v(-halfX,y,z+halfZ)};
        };
        auto face=rim(67.5f,75,-1.6f), rear=rim(67.5f,75,1.6f);
        auto lip=rim(68,75.5f,-1.1f), heel=rim(68,75.5f,1.1f);
        auto cut=rim(58,58,-1.6f,8.5f), base=rim(58,58,-.08f,8.5f);
        for (int i=0;i<4;++i) {
            int j=(i+1)%4;
            b.quad(face[i],face[j],cut[j],cut[i],paper);
            b.quad(cut[i],cut[j],base[j],base[i],edge);
            b.quad(face[i],lip[i],lip[j],face[j],paper);
            b.quad(lip[i],heel[i],heel[j],lip[j],edge);
            b.quad(heel[i],rear[i],rear[j],heel[j],back);
        }
        b.quad(rear[3],rear[2],rear[1],rear[0],back);
        b.quad(base[0],base[1],base[2],base[3],sky);

        // Each plate meets the paper well along its own sidewalls. The six
        // heights sit below the rim. Points wind towards the viewer at -Y.
        auto press = [&](int layer,Mat color,int n,auto point,bool fan=false) {
            auto at=[](V2 p,int h){return v(p.x,-.08f-.24f*h,p.y+8.5f);};
            V first=at(point(0),layer);
            for (int j=fan?1:0;j<n;++j) {
                V2 a=point(j),c=point(j+1<n ? j+1 : int(fan));
                V p=at(a,layer),q=at(c,layer);
                if (fan || (j>0 && j+1<n)) b.tri(first,p,q,color);
                if ((a.x==c.x && fabsf(a.x)==58) || (a.y==c.y && fabsf(a.y)==58)) continue;
                b.quad(p,at(a,0),at(c,0),q,color);
            }
        };
        struct Point { float x,z; };
        auto shape = [&]<size_t N>(int h,Mat color,const Point (&pts)[N],bool fan=false) {
            static_assert(N>=3);
            press(h,color,int(N),[&](int i){return uv(pts[i].x,pts[i].z);},fan);
        };
        auto fill = [&](int h,Mat color,float x,float z,float right,float top) {
            shape(h,color,{{x,z},{right,z},{right,top},{x,top}});
        };
        auto disc = [&](int h,Mat color,float x,float z,float radius,int n) {
            press(h,color,n,[&](int i){
                float a=tau*i/n;
                return uv(x+radius*cosf(a),z+radius*sinf(a));
            });
        };

        if (photo==0) {
            // Courtyard banyan. Fan centres precede the outline of the
            // scalloped crown and the splayed, forked trunk.
            disc(1,red,34,35,17,14);
            shape(1,jade,{{-58,-58},{58,-58},{58,-34},{-58,-39}});
            shape(2,leaf,{{-58,-54},{58,-51},{58,-41},{30,-36},{-58,-45}});
            shape(2,ink,{{-11,-16},{-8,-7},{-32,12},{-39,9}});
            shape(2,ink,{{-3,-13},{3,-17},{32,6},{28,12}});
            shape(3,ink,{{-6,-19},{-38,-43},{-19,-40},{-12,-45},{-7,-39},
                        {0,-45},{6,-39},{24,-42},{9,-28},{3,-17},{12,5},
                        {-1,12},{-9,0},{-23,10},{-14,-14},{-17,-25},{-22,-30}},true);
            shape(3,ink,{{-40,-22},{-37,-18},{-34,12},{-38,13}});
            shape(3,ink,{{29,-35},{32,-34},{34,12},{30,10}});
            fill(2,ink,38,-17,40.5f,14);
            shape(4,jade,{{-4,18},{-54,3},{-45,-5},{-33,-4},{-26,1},{-13,-7},
                          {-1,-5},{8,1},{16,-3},{29,-2},{36,6},{43,5},{51,14},
                          {48,24},{38,29},{29,28},{21,38},{12,39},{5,47},{-8,50},
                          {-22,46},{-28,39},{-35,39},{-43,31},{-43,25},{-52,21},{-56,12}},true);
            shape(5,leaf,{{-19,28},{-26,22},{-11,25},{0,29},{11,30},{3,41},
                          {-7,46},{-19,42},{-24,34},{-33,33},{-36,24},{-45,20},{-49,9}},true);
        } else if (photo==1) {
            // A broadside of the cream and vermilion 07 above the river.
            disc(1,light,-34,37,14,12);
            shape(1,jade,{{-58,-58},{58,-58},{58,23},{37,36},{10,21},{-16,24},{-43,10},{-58,17}});
            shape(2,light,{{-58,-58},{58,-58},{58,-26},{-58,-19}});
            shape(3,light,{{-50,-27},{-46,-31},{46,-31},{51,-26},{51,-6},
                           {45,15},{40,19},{-42,19},{-50,14}});
            shape(4,red,{{-49,-26},{-46,-29},{47,-29},{50,-25},{50,-5},{-49,-5}});
            shape(4,ink,{{-46,-2},{46,-2},{42,12},{38,14},{-46,14}});
            for (float x : {-31.f,-14.f,3.f,20.f})
                fill(5,light,x,-3,x+3,15);
            for (float x : {-32.f,32.f}) {
                disc(5,ink,x,-30,10,10);
                disc(6,light,x,-30,4.4f,6);
            }
            fill(5,light,-11,-24,-1,-9);
            fill(6,red,-8,-21,-4,-12);
            shape(5,light,{{8,-12},{2,-24},{6,-24},{12,-12},{12,-9},{1,-9},{1,-12}});
            fill(5,light,44,-17,49,-12);
        } else {
            // The river customs clock, with its oxidised copper roof.
            disc(1,light,-40,35,12,12);
            shape(1,ink,{{0,-43},{-58,-58},{58,-58},{58,-12},{43,1},{24,-15},
                         {0,-20},{-21,-18},{-39,-8},{-58,-23}},true);
            fill(2,light,-22,-40,22,31.5f);
            fill(3,red,14,-38,21,30.5f);
            fill(3,jade,-18,-31,-11,-5);
            fill(3,jade,-8,-31,-1,-5);
            fill(3,jade,2,-31,9,-5);
            fill(4,red,-28,-58,28,-34);
            fill(5,ink,-16,-58,16,-39);
            for (float x : {-10.f,-2.f,6.f}) fill(6,light,x,-58,x+3,-42);
            fill(5,light,-30,-37,30,-32);
            fill(4,ink,-25,-4,25,-1);
            fill(4,ink,-28,30,28,33);
            shape(5,ink,{{-32,31},{32,31},{0,52}});
            shape(6,jade,{{-28,32},{5,32},{0,51}});
            shape(4,light,{{0,49},{3,53},{0,57},{-3,53}});
            disc(4,ink,-3,14,15,14);
            disc(5,light,-3,14,12.5f,14);
            shape(6,ink,{{-3,12},{5,22},{3,24},{-3,16},{-9,20},{-11,17}});
        }
    });
}

} // namespace alley::darkroom
