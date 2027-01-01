#pragma once
#include "Mesh.hpp"
namespace alley::cinema {
// The projectionist built a timber gallery above the workbench. Its stage is
// in the same coordinate system as the radio, the stool and the street.
constexpr float deck=1.579f,doorY=-3.036f;
constexpr float left=-2.319f,right=2.304f,back=-4.871f,front=-1.406f;
constexpr float liftX=-1.491f,liftY=-3.719f,well=.378f;
constexpr V lift={liftX,liftY,0},lantern={.783f,-4.452f,deck+.561f};
constexpr int columns=14,rows=6,patches=columns*rows,words=(patches+31)/32;
constexpr float canvasL=-2.287f,canvasR=1.224f,canvasH=1.248f;
constexpr float dx=(canvasR-canvasL)/columns,dz=canvasH/rows;
constexpr float plankL=-.785f,plankR=.785f,plankBack=-2.787f;
constexpr int boards=11,sections=4,parts=boards*sections;
constexpr float width=(plankR-plankL)/boards,length=(front-plankBack)/sections;
constexpr V heart={0,-2.098f,deck};
inline bool onStage(V p,float border=0){
    return p.x>left+border&&p.x<right-border&&p.y>back+border&&p.y<front-border;
}
inline bool onLift(V p,float border=.0f){
    return fabsf(p.x-liftX)<well-border&&fabsf(p.y-liftY)<well-border;
}
inline bool fragile(V p,float border=.0f){
    return p.x>plankL+border&&p.x<plankR-border&&p.y>plankBack+border&&p.y<front-border;
}
inline V at(int j){
    return v(canvasL+dx*(j%columns+.5f),doorY,deck+dz*(j/columns+.5f));
}
inline V board(int j){
    return v(plankL+width*(j%boards+.5f),plankBack+length*(j/boards+.5f),deck);
}
constexpr int cans=3;
constexpr V can[cans]={{-1.039f,-3.694f,deck},{.117f,-3.416f,deck},{.047f,-2.215f,deck}};
constexpr int saved[]={4,8,13,26,33,39};
constexpr int keep=int(std::size(saved));
inline bool kept(int j){for(int n:saved)if(n==j)return true;return false;}
struct Room {
    int base=-1,hoist=-1,cord=-1,pulley=-1,bulb=-1,projector=-1,disc=-1,reel=-1;
    int spindle=-1,screen=-1,stage=-1,beam=-1,arrow=-1,projectorKit=-1;
    int cloth[patches]={},wood[parts]={};
    int poster[3]={};
};
struct Show {
    bool enabled=true,upstairs=false,aboard=false,down=false;
    float change=-10,level=0,depart=-10,arrived=-10,help=-10;
    float pierced=-10,breach=-10,film=-10,cracked=-10,broken=-10,dropped=-10,landing=-10,burst=-10;
    float holeX=liftX,cutX=liftX,cutZ=.22f;
    int hits=0,fallen=-1;
    V hammer=heart;
    uint32_t torn[words]={};
    float strip[patches]={};
    float collected[cans]={-10,-10,-10};
    // Pressure travels down the boards faster than it travels across them.
    // Both the physical floor and the drawn deck sample this same surface.
    float strain(V q,float age)const{
        if(hits==0||age<0)return .0f;
        V d=xy(q-hammer);d.x*=1.22f;d.y*=.89f;
        float distance=len(d),t=age-distance*.168f;
        float steady=.0041f*float(hits-1+smooth(0,.093f,t));
        float give=hits==3?.052f*smooth(.097f,.291f,t):.0f;
        t=std::max(.0f,t);
        float wave=.039f*sinf(29.7f*t)*expf(-13.71f*t);
        float edge=std::min({plankR-q.x,q.x-plankL,q.y-plankBack,front-q.y});
        float support=smooth(.0f,.129f,edge);
        return support*(1-smooth(.13f,1.04f,distance))*(steady+wave+give);
    }
    bool lost(int j)const{return (torn[j/32]&(1u<<(j%32)))!=0;}
    int total()const{
        int n=0;
        for(float t:collected)n+=t>=0;
        return n;
    }
    bool all()const{return total()==cans;}
};
}
