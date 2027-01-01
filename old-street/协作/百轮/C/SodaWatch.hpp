#pragma once
// Optional observer for D's own live input run. No input generation, render,
// file access, state changes, or initial pose requirements.
#include "Play.hpp"
#include "BitePath.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace alley::sodaqa {
struct Passage {
    int last=0,in=0,out=0,diagonalIn=0,diagonalOut=0;
    float start=0;
    // Cross both faces with space to spare. Reset at the wall, not when
    // lingering inside the thickness of the opening or backing out halfway.
    void take(float along,float lateral,float lo,float hi,float a,float b,bool clear){
        if(!clear||lateral<=a||lateral>=b){last=0;return;}
        int side=along<lo?-1:along>hi?1:0;
        if(!side)return;
        if(last&&side!=last){
            bool diagonal=fabsf(lateral-start)>.094f;
            if(side>0){++in;diagonalIn+=diagonal;}
            else{++out;diagonalOut+=diagonal;}
        }
        start=lateral;
        last=side;
    }
};

struct Peak {
    float high=0.f;
    int at=-1;
    void take(float x,int step){if(x>high){high=x;at=step;}}
    void print(const char* name)const{std::printf(" %s=%.5f@%d",name,high,at);}
};
struct Screen {
    int seen=0,total=0;
    bool sample(const Camera& c,V point){
        V q=c.project(point);
        bool on=q.z>c.nearZ&&q.z<c.farZ&&q.x>=0.f&&q.x<=1.f&&q.y>=0.f&&q.y<=1.f;
        ++total;seen+=on;return on;
    }
    void print(const char* name)const{std::printf(" %s=%d/%d",name,seen,total);}
};
// The door stops blocking movement at 91%, but its moving lower edge
// remains in drawSoda until 100%. Keep this separate from solid contacts.
struct ShutterTail {
    int frames=0,near=0,rays=0,first=-1;
    void take(const Game& g,int tick,V core,bool exit){
        float lift=exit?g.soda.street(g.time):g.soda.open(g.time);
        if(lift>=1.f||g.soda.solid(exit?fizz::Exit:fizz::Pocket,g.time))return;
        const auto& art=g.scene->sodaArt;
        int id=exit?art.shutter:art.slats;
        if(id<0||id>=int(g.scene->meshes.size()))return;
        ++frames;
        const auto& bounds=g.scene->meshes[id].bounds;
        V base=exit?v(fizz::doorX,-.087f,1.325f*lift):
                    v((fizz::inside+fizz::outside)*.5f,fizz::mouthY,1.325f*lift);
        auto local=[&](V q){V d=q-base;return exit?d:v(d.y,-d.x,d.z);};
        V eye=local(g.camera.eye);
        bool touch=simd_all(eye>=bounds.l-g.camera.nearZ)&&simd_all(eye<=bounds.h+g.camera.nearZ);
        bool cross=bitepath::crosses(eye,local(core),bounds.l,bounds.h);
        near+=touch;rays+=cross;
        if((touch||cross)&&first<0)first=tick;
    }
    void print(const char* name)const{
        std::printf(" %s(frames/near/ray)=%d/%d/%d@%d",name,frames,near,rays,first);
    }
};
struct Watch {
    Passage side,street;
    ShutterTail slats,shutter;
    Screen centre,lip,marble,cap;
    Peak arm,relative,tilt,field,reset,bearing,page,contact;
    Camera previous{};
    V pos=O;
    float oldArm=1.f,knocked=-1.f;
    int n=0,previousTick=-2,bad=0,inside=0,nearWall=0,crossed=0;
    int nearBall=0,nearCap=0,banks=0,firstWall=-1,firstRay=-1;
    int portraits=0,turns=0,swaps=0,framesAfter=0;
    Body old=Body::Case;
    static bool finite(V v){
        return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
    }
    static bool inView(const Game& g,V at){
        V d=xy(at-g.p);
        return g.portraitMix<.12f&&fabsf(g.viewPitch)<.23f&&
               len2(d)<(1.42f+g.size)*(1.42f+g.size)&&dotp(d,heading(g.viewYaw))>.84f*len(d);
    }
    void take(const Game& g,const Input& input,int tick,bool trace=false){
        bool active=g.soda.lifted>=0.f&&!g.brokenShop()&&!g.big()&&
                    g.p.x>.52f&&g.p.y>fizz::rear-.4f&&g.p.y<4.85f;
        if(!active){side.last=street.last=0;return;}
        const auto& c=g.camera;
        ++n;
        if(!finite(c.eye)||!finite(c.forward)||!finite(c.right)||!finite(c.up)||
           !std::isfinite(c.tangent+c.aspect+c.nearZ+c.farZ+g.cameraDistance+g.size)||
           c.nearZ<=0.f||c.farZ<=c.nearZ||c.tangent<=0.f||c.aspect<=0.f||g.size<=0.f||
           g.cameraDistance<0.f||g.cameraDistance>1.001f||
           fabsf(len(c.forward)-1.f)>.002f||fabsf(len(c.right)-1.f)>.002f||
           fabsf(len(c.up)-1.f)>.002f||fabsf(dotp(c.forward,c.right))>.002f||
           fabsf(dotp(c.forward,c.up))>.002f||fabsf(dotp(c.up,c.right))>.002f){
            ++bad;return;
        }
        side.take(g.p.x,g.p.y,fizz::inside-.183f,fizz::outside+.183f,
                  fizz::back,fizz::front,!g.soda.solid(fizz::Pocket,g.time));
        street.take(g.p.y,g.p.x,fizz::window-.081f,.196f,
                    fizz::left,fizz::right,!g.soda.solid(fizz::Exit,g.time));
        if(g.p.x>2.12f&&!g.onGallery()&&!g.dropping()){
            float miss=len(c.right-across(g.viewYaw+g.orbit+g.portraitAngle));
            bearing.take(miss,tick);
            if(miss>.002f)++bad;
        }
        V core=g.p+Z*(.341f*g.size);
        slats.take(g,tick,core,false);
        shutter.take(g,tick,core,true);
        bool centred=centre.sample(c,core);
        lip.sample(c,g.mouth());
        bool clipped=false,near=false,ray=false;
        for(const auto& b:g.scene->walls){
            if(!b.camera||!g.liveWall(b))continue;
            bool room=b.binding>=fizz::Pocket||
                (b.lo.x>fizz::inside-.01f&&b.hi.x>=fizz::outside-.01f);
            if(!room)continue;
            V a=b.local(c.eye);
            clipped|=simd_all(a>b.lo+.0001f)&&simd_all(a<b.hi-.0001f);
            near|=len2(b.nearest(c.eye)-c.eye)<c.nearZ*c.nearZ;
            ray|=bitepath::crosses(a,b.local(core),b.lo,b.hi);
        }
        inside+=clipped;nearWall+=near;crossed+=ray;
        if(clipped&&firstWall<0)firstWall=tick;
        if(ray&&firstRay<0)firstRay=tick;
        if(g.nearSoda()||c.eye.x>fizz::inside){
            const auto& ball=g.soda.ball;
            if(inView(g,ball.p))marble.sample(c,ball.p);
            nearBall+=len(c.eye-ball.p)<1.047f*fizz::ballR+c.nearZ;
            for(int i=0;i<fizz::bottles;i++){
                const auto& pin=g.soda.pins[i];
                if(pin.open>=0.f)continue;
                V top=pt(fizz::tilt(i,pin),Z*.563f);
                if(inView(g,top))cap.sample(c,top);
                nearCap+=len(c.eye-top)<.056f+c.nearZ;
            }
            if(ball.knocked>=0.f&&ball.knocked!=knocked){knocked=ball.knocked;++banks;}
        }
        bool change=false;
        if(previousTick==tick-1){
            change=old!=g.body;swaps+=change;
            float delta=len((c.eye-g.p)-(previous.eye-pos))/g.size;
            float angle=atan2f(len(crossp(c.forward,previous.forward)),dotp(c.forward,previous.forward))/deg;
            if(input.align)reset.take(angle,tick);
            else{
                relative.take(delta,tick);tilt.take(angle,tick);
                field.take(2.f*fabsf(atanf(c.tangent)-atanf(previous.tangent))/deg,tick);
                arm.take(oldArm-g.cameraDistance,tick);
                if(change)page.take(delta,tick);
                if(knocked>=0.f&&g.time-knocked<.26f)contact.take(delta,tick);
            }
        }
        portraits+=input.faceCamera;turns+=g.quickTurn>0.f;
        framesAfter+=g.soda.departed>=0.f&&g.p.y>.45f;
        if(trace||clipped||change)std::printf(
            "soda @%d p=%.4f,%.4f,%.4f L=%.4f body=%d eye=%.4f,%.4f,%.4f "
            "arm=%.5f yaw=%.4f pitch=%.4f gate=%.3f,%.3f pins=%d "
            "core=%d near=%d inside=%d ray=%d key=%.3f,%.3f,%.3f,%.3f J%d 8%d X%d F%d\n",
            tick,g.p.x,g.p.y,g.p.z,g.size,int(g.body),c.eye.x,c.eye.y,c.eye.z,g.cameraDistance,
            g.viewYaw,g.viewPitch,g.soda.open(g.time),g.soda.street(g.time),g.soda.down(),
            int(centred),int(near),int(clipped),int(ray),input.x,input.y,input.turn,input.look,
            int(input.bite),int(input.faceCamera),int(g.quickTurn>0.f),int(input.align));
        previous=c;pos=g.p;old=g.body;previousTick=tick;oldArm=g.cameraDistance;
    }
    // Bit 1: invalid camera/axis or eye inside a solid. Bit 2: incomplete
    // physical route. Near-plane, body rays and screen margins are leads for D.
    int report(const Game& g,bool detour=false)const{
        std::printf("soda n=%d side=+%d/-%d diag=+%d/-%d street=+%d/-%d "
            "pin=%d hit=%d swaps=%d portrait=%d turn=%d after=%d bad=%d "
            "solid=%d@%d ray=%d@%d near=%d ballClose=%d capClose=%d",
            n,side.in,side.out,side.diagonalIn,side.diagonalOut,street.in,street.out,
            g.soda.down(),banks,swaps,portraits,turns,framesAfter,bad,
            inside,firstWall,crossed,firstRay,nearWall,nearBall,nearCap);
        slats.print("sideTail");shutter.print("streetTail");
        centre.print("core");lip.print("lip");marble.print("marble");cap.print("cap");
        relative.print("rigL");arm.print("pull");tilt.print("angleD");field.print("fovD");
        reset.print("FD");bearing.print("yawResidual");page.print("swapL");contact.print("hitL");
        bool full=side.in>0&&street.in>0&&g.soda.departed>=0.f&&
                  g.soda.down()==fizz::bottles&&framesAfter>0;
        if(detour)full&=side.in>=3&&side.out>=2&&side.diagonalIn>=2&&side.diagonalOut>=2&&
                       turns>0&&portraits>0&&swaps>=2&&banks>0&&marble.total>0&&cap.total>0;
        std::printf(" coverage=%s\n",full?"complete":"MISS");
        return ((bad||inside)?1:0)|(full?0:2);
    }
};
}
