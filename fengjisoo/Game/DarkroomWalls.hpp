#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {
inline void darkroomWalls(Builder& b) {
    const Mat lime(0xe2caa7,Plaster,2.51f,.89f), wash(0x557e72,Plaster,1.91f,.85f);
    const Mat post=wood(0x65412c,.79f), ebony=wood(0x402c27,.61f);
    const Mat jade(0x29746e,Glaze,.37f,.39f,.08f), copper=steel(0xb38a53,.55f);

    // All rebates face into the masonry. The west cabinet and the walk
    // need the full clear width, including at the foot of the wall.
    auto wall=[&](bool west) {
        const V origin=west?v(-5.82f,-5.44f):v(-5.88f,-5.44f);
        const V alongWall=west?Y:X, inward=west?X:Y;
        const float length=west?5.17f:3.1375f, depth=west?.06f:.05f;
        auto course=[&](float l,float r,float low,float high,float back,float front,Mat m,float bevel=0.f) {
            V p=origin+alongWall*((l+r)*.5f)-inward*((front+back)*.5f)+Z*((low+high)*.5f);
            b.block(p,alongWall*(r-l)+inward*(back-front)+Z*(high-low),m,bevel);
        };
        course(0,length,0,2.976f,depth,.012f,lime);
        course(0,length,2.976f,3,depth,0,ebony);
        course(.003f,length-.003f,.056f,.767f,.016f,.008f,wash);
        course(.004f,length-.004f,.001f,.111f,.017f,.003f,ebony,.002f);
        course(.004f,length-.004f,.731f,.798f,.017f,.003f,post,.002f);
        course(.006f,length-.006f,.739f,.752f,.005f,.0017f,jade);
        course(.003f,length-.003f,2.851f,2.976f,.016f,.004f,post,.003f);
        course(.008f,length-.008f,2.837f,2.863f,.017f,.002f,ebony);
        auto stud=[&](float l,float r) {
            course(l,r,.151f,2.976f,.023f,0,post.rotUV());
            course(l,r,.001f,.151f,.023f,0,ebony);
        };
        if(west) {
            stud(.002f,.105f);
            stud(2.808f,2.916f); // supports the open edge above the tree court
            stud(length-.099f,length-.002f);
        } else {
            stud(.001f,.159f);      // close the return at the southwest corner
            stud(length-.094f,length-.002f);
        }
    };
    wall(true);
    wall(false);

    // A photographer's roll backdrop. Image right is -X when facing south.
    // The rods, cloth, wall plates and pull are all within 70 mm of the wall.
    auto at=[](float u,float z,float d) {return v(-3.987f-u,-5.44f+d,z);};
    const Mat linen(0xe5ca96,Plaster,.81f,.94f), silk(0x9c3527,Straw,.29f,.81f);
    for(int sign:{-1,1}) {
        float end=sign*.986f;
        b.block(at(end,2.146f,.008f),v(.074f,.049f,.156f),ebony.rotUV(),.004f);
        b.block(at(end,2.139f,.04f),v(.044f,.048f,.071f),copper,.006f);
        for(float z:{2.088f,2.201f})
            b.block(at(end,z,.033f),v(.012f,.007f,.012f),copper,.002f);
        b.block(at(end,.919f,.032f),v(.023f,.048f,.048f),jade,.006f);
        for(float z:{.919f,2.139f}) {
            b.rod(at(sign*.938f,z,.032f),at(sign*.98f,z,.032f),.023f,copper,12);
        }
    }
    b.rod(at(-.982f,2.139f,.032f),at(.982f,2.139f,.032f),.022f,ebony,16);
    b.rod(at(-.982f,.919f,.032f),at(.982f,.919f,.032f),.0198f,ebony,14);
    b.block(at(0,1.529f,.045f),v(1.852f,.008f,1.221f),linen,.0016f);

    // Painted river scenery. Shared edges divide the sky, the two banks and
    // the water. A few raised brush strokes give the red sails their battens.
    auto ink=[](int hue) {return Mat(hue,Plaster,.81f,.91f);};
    auto washBand=[&](float u,float w,float z,float h,float d,int hue) {
        b.quad(at(u,z,d),at(w,z,d),at(w,h,d),at(u,h,d),ink(hue),Y);
    };
    constexpr float face=.051f, sea=1.316f;
    auto graded=[&](V a,V c,V e,V f) {
        auto point=[&](V p) {
            int hue=p.z>sea?blend(0xf9d194,0x9dbdb6,(p.z-sea)/(2.09f-sea))
                           :blend(0x285e68,0x73a49a,(p.z-.966f)/(sea-.966f));
            return b.vertex(p,Y,uv(p.x,-p.z),ink(hue));
        };
        auto i=point(a);
        point(c);point(e);point(f);
        b.quadI(i,i+1,i+2,i+3);
    };
    struct Ridge {float u,nearZ,farZ;};
    constexpr Ridge hills[]={
        {-.879f,1.565f,1.768f},{-.778f,1.514f,1.847f},{-.689f,1.526f,1.816f},
        {-.551f,1.419f,1.627f},{-.456f,1.387f,1.647f},{-.283f,1.352f,1.481f},
        {-.106f,1.341f,1.419f},{.083f,1.344f,1.486f},{.264f,1.385f,1.494f},
        {.393f,1.408f,1.557f},{.548f,1.459f,1.541f},{.646f,1.544f,1.679f},
        {.724f,1.614f,1.718f},{.879f,1.671f,1.899f}
    };
    for(int i=1;i<int(std::size(hills));i++) {
        auto a=hills[i-1],c=hills[i];
        auto strip=[&](float l,float r,float upperL,float upperR,int hue) {
            b.quad(at(a.u,l,face),at(c.u,r,face),at(c.u,upperR,face),at(a.u,upperL,face),ink(hue),Y);
        };
        graded(at(a.u,a.farZ,face),at(c.u,c.farZ,face),at(c.u,2.09f,face),at(a.u,2.09f,face));
        strip(a.nearZ,c.nearZ,a.farZ,c.farZ,0x86a59a);
        strip(sea,sea,a.nearZ,c.nearZ,0x306564);
    }
    graded(at(-.879f,.966f,face),at(.879f,.966f,face),at(.879f,sea,face),at(-.879f,sea,face));
    for(int side:{-1,1}) {
        float u=.901f*side;
        washBand(u-.004f,u+.004f,.942f,2.117f,face,0x946840);
    }
    constexpr float sunU=.343f,sunZ=1.783f;
    auto disc=[&](int i) {
        float a=tau*(i%32)/32.f;
        return at(sunU+.166f*cosf(a),sunZ+.166f*sinf(a),.053f);
    };
    for(int i=0;i<32;i++) b.tri(at(sunU,sunZ,.053f),disc(i),disc(i+1),ink(0xd85832),Y);
    washBand(.117f,.437f,1.696f,1.715f,.055f,0xf9e1b2);
    washBand(.396f,.57f,1.727f,1.735f,.055f,0xffe4b6);
    washBand(.212f,.466f,1.261f,1.279f,.053f,0xf5be73);
    washBand(.297f,.54f,1.217f,1.229f,.053f,0xf3d6a0);
    washBand(.263f,.398f,1.154f,1.174f,.053f,0xda8a55);
    washBand(.14f,.323f,1.089f,1.098f,.053f,0xf4c37a);
    washBand(-.744f,-.308f,1.106f,1.124f,.053f,0x31585a);
    washBand(-.415f,.074f,1.063f,1.078f,.053f,0x83bbb0);
    b.quad(at(-.49f,1.158f,.053f),at(-.062f,1.158f,.053f),
           at(.086f,1.279f,.053f),at(-.62f,1.244f,.053f),ink(0x342e28),Y);
    b.quad(at(-.568f,1.238f,.057f),at(.04f,1.258f,.057f),
           at(.059f,1.272f,.057f),at(-.589f,1.25f,.057f),ink(0xf3b85f),Y);
    auto sail=[&](float x,float z,float w,float h) {
        washBand(x-.013f,x+.007f,1.226f,z+h+.048f,.055f,0x503128);
        auto edge=[&](float t) {return x+w*(.952f+.365f*t-1.042f*t*t);};
        auto hem=[&](float t) {return z+h*(t-.089f+.157f*t);};
        for(int i=0;i<4;i++) {
            float a=i*.25f,c=a+.25f;
            b.quad(at(x,z+h*a,.057f),at(edge(a),hem(a),.057f),
                   at(edge(c),hem(c),.057f),at(x,z+h*c,.057f),ink(i%2?0xbb3922:0xdc4c25),Y);
            b.quad(at(x,z+h*a,.059f),at(edge(a),hem(a),.059f),
                   at(edge(a),hem(a)+.009f,.059f),at(x,z+h*a+.009f,.059f),ink(0x782e23),Y);
        }
    };
    sail(-.548f,1.311f,.157f,.304f);
    sail(-.334f,1.337f,.344f,.522f);
    b.tri(at(-.465f,1.857f,.057f),at(-.333f,1.861f,.057f),at(-.333f,1.904f,.057f),ink(0xb23a20),Y);

    // A glazed counterweight on the side nearest the entrance.
    b.rod(at(-.986f,2.125f,.049f),at(-.986f,1.28f,.049f),.004f,ebony,6);
    b.block(at(-.986f,1.286f,.049f),v(.029f,.026f,.062f),jade,.01f);
    b.block(at(-.986f,1.257f,.049f),v(.029f,.032f,.012f),copper,.003f);
    b.rod(at(-.986f,1.255f,.049f),at(-.986f,1.176f,.049f),.009f,silk,10,.017f,true);
}
} // namespace alley::darkroom
