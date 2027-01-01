#pragma once
#include "Mesh.hpp"

namespace alley::workshop {
// Called inside one signPlank model. Keep the centre and the print in the
// original coordinates so the same board can leave the joined sign in flight.
inline void orangeSlat(Builder& b,int i,int count,V c,float pitch,float hi,Random& r){
    constexpr float lo=.125f,face=.0135f;
    float w=pitch-.0045f,left=i>0?.001f:0.f,right=i+1<count?.001f:0.f;
    float bevel=.0027f+(left+right)*.5f;
    Mat ink=Mat(0x226859,Stencil,.61f,.639f).tint(r.rnd(.879f,1.075f))
                  .rotUV().pan(.32f*i,.424f*i).edge(.4f);
    Mat core=wood(i%3?0xc78a4d:0xad7240,.34f),end=wood(0xddaa6a,.24f);
    size_t first=b.vertices.size();
    b.block(c+X*((right-left)*.5f),v(w+left+right,face*2,hi-lo),ink,bevel);
    // block() duplicates the face vertices at each bevel. Keep only the
    // two flat faces stencilled. The bevel runs from paint to exposed wood.
    for(size_t j=first;j<b.vertices.size();j++){
        auto& q=b.vertices[j];
        float ny=fabsf(q.n.y);
        if(ny>.999f)continue;
        bool across=fabsf(q.n.z)>.999f;
        Mat grain=across?end:core;
        q.params=grain.packed();
        q.uv=(across?uv(q.p.x,q.p.y):uv(-q.p.z,q.p.y+q.p.x))/grain.tile;
        int colour=blend(grain.col,ink.col,.87f*smooth(.23f,.96f,ny));
        q.color=(q.color&0xff000000u)|uint32_t(colour);
    }

    Mat heel(0x574031,WornSteel,.2f,.72f,.32f),pin=steel(0xa97d52,.57f);
    Mat ivory(0xffedbc,Solid,.73f,.61f),slot(0x472e1e);
    for(int s:{-1,1}){
        V out=Y*float(s),centre=v(c.x,c.y+face*s,0);
        for(float h:{lo+.032f,hi-.024f}){
            V at=centre+Z*h;
            // Flatten a short offcut under the replacement nails on the street side.
            if(s>0&&((i==2&&h>.2f)||(i==10&&h<.2f))){
                b.block(at+out*.00014f,v(.068f,.00083f,.021f),heel);
                V tail=at+out*.00076f;
                b.tri(tail+v(-.031f,0,.007f),tail+v(-.015f,0,.005f),tail+v(-.029f,0,.001f),pin,out);
            }
            b.at(trans(at)*rx(-s*.5f*pi)*rz(.57f*i+3.5f*h),[&]{
                // Keep the rivet inside the 31 mm depth used when this board lands.
                b.spin(O,{{.011f,-.0003f},{.0073f,.001f}},heel,7);
                b.spin(O,{{.0073f,.001f},{.0055f,.0017f},{0,.0017f}},pin,7);
                V p=Z*.00194f,u=X*.0044f,t=Y*.0011f;
                b.quad(p-u-t,p+u-t,p+u+t,p-u+t,slot,Z);
            });
        }
        // Preserve the old local random sequence. Only keep a few splits
        // close to the paint, with a longer lifted edge on the weather side.
        for(int k=0;k<10;k++){
            float x=r.rnd(-.051f,.048f),z=r.rnd(lo+.041f,hi-.039f);
            float length=r.rnd(.004f,.017f);
            if(k>=4)continue;
            V p=centre+v(x,.00032f*s,z);
            b.tri(p,p-X*(s*.0027f),p+Z*length,end,out);
        }
        if(s>0&&hi>.83f){
            float sign=i%2?1.f:-1.f;
            V p=centre+v(sign*.056f,.00037f,hi-.011f);
            V lip=p-X*(.007f*sign)-Z*.008f,tip=p-Z*(.045f+.012f*(i%3));
            if(sign>0)std::swap(lip,tip);
            b.tri(p,lip,tip,core,Y);
        }
        for(int k:{-1,1}){
            V p=centre+out*.00046f+Z*(lo+.057f+k*.009f);
            V u=-X*(s*(w*.5f-.0035f)),t=Z*.003f;
            b.quad(p-u-t,p+u-t,p+u+t,p-u+t,ivory,out);
        }
    }
}
} // namespace alley::workshop
