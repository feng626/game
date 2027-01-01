#include "Play.hpp"
#include <array>

namespace alley {
namespace {
// The crest, like the 07 coach, is made of folded tin. Work in millimetres
// here, but pass metres to the builder so lacquer has the cab's grain.
V mm(float x,float y,float z){return v(x,y,z)*.001f;}
V earPin(int side){return mm(side*56,82,185);}
const Mat cinnabar=Mat(0xc5391f,Enamel,.18f,.45f,.13f),
          marigold=Mat(0xff9c22,Glaze,.18f,.46f,.08f),
          peacock=Mat(0x087268,Glaze,.19f,.39f,.11f),
          fleece=Mat(0xffedbf,Chalk,.13f,.74f),
          gilt=Mat(0xefb443,BrightMetal,.23f,.42f,.65f);

// The fleet is complete at this last face-decoration pass. Give the
// *movable* teeth the same pale cutting edge as the folded tin. The
// separate front leaves let us leave the parked buses and hulls alone.
// Paint the existing vertices once, without another overlapping surface
// or a full-cab tint that would brighten the windows and headlamps.
void glazeEdges(Models& m){
    const Mat turned(0,Glaze,1.63f,.39f,.12f),pressed(0,Glaze,.63f,.41f,.07f);
    auto coat=[&](int id,float height,float seat=0.f){
        if(id<0)return;
        const Mesh& mesh=m.meshes[id];
        bool shutter=seat!=0.f;
        uint32_t glaze=(shutter?pressed:turned).packed();
        for(uint32_t k=mesh.start;k<mesh.start+mesh.count;++k){
            Vertex& q=m.vertices[m.indices[k]];
            if(q.params!=glaze)continue;
            uint32_t pigment=q.color&0xffffffu;
            if(shutter?pigment!=0xffe5acu:(pigment!=0xffebbbu&&pigment!=0xf8dfa0u))continue;
            // Builder::spin stores the signed distance along the tooth
            // in the second UV even for the upside-down row. The shop's
            // pressed flats instead reference the two shutter seat planes.
            float h=(shutter?q.p.z-seat:-q.uv.y*turned.tile)/height;
            V root=color(0xb78355),tip=color(pigment==0xffebbbu?0xfff6dd:0xfffbef);
            V shade=mix(root,tip,smooth(.045f,.627f,h));
            q.color=(q.color&0xff000000u)|uint32_t(rgb(shade));
        }
    };
    for(auto b:{Body::Coach,Body::Tram})coat(m.rig[int(b)].lid,.247f);
    coat(m.rig[int(Body::Launch)].lid,1.83f*.436f);
    coat(m.rig[int(Body::Liner)].lid,3.56f*.436f);
    coat(m.rig[int(Body::Dragon)].lid,.47f);
    const auto& home=m.rig[int(Body::Workshop)];
    coat(home.extra,-.388f,-.024f);
    coat(home.base,.334f,1.229f);
}

void eyebrows(Builder& b){
    // One continuous double arch. The rear bands fall back onto the roof
    // so the chase view gets the same silhouette as the windscreen.
    struct Rib {float x,front,back,top;};
    constexpr Rib profile[]={{0,165,87,191},{10,164,87,195},{17,164,88,203},
        {26,163,90,208},{33,162,91,211},{40,161,91,207},{47,158,92,205},
        {55,154,92,198},{63,149,96,193},{68,146,101,197}};
    auto section=[](Rib a,int side){
        float x=a.x*side,y=a.front,z=a.top,r=a.back;
        return std::array<V,9>{mm(x,y-4,168.6f),mm(x,y+1,174+.23f*(z-190)),
            mm(x,y+2,z-11),mm(x,y-1,z-3),mm(x,y-10,z),mm(x,y-20,z-1.5f),
            mm(x,r+16,z-5),mm(x,r+3,z-14),mm(x,r,169)};
    };
    const Mat bands[]={peacock,cinnabar,marigold,fleece,fleece,marigold,cinnabar,peacock,peacock};
    for(int d:{-1,1}){
        auto a=section(profile[0],d);
        for(size_t k=1;k<std::size(profile);k++){
            auto q=section(profile[k],d);
            for(int i=0;i<9;i++){
                int j=(i+1)%9;
                if(d>0)b.quad(a[i],a[j],q[j],q[i],bands[i]);
                else b.quad(q[i],q[j],a[j],a[i],bands[i]);
            }
            a=q;
        }
        for(int i=0;i<9;i++)b.tri(mm(d*68,125,180),a[i],a[(i+d+9)%9],cinnabar);
        V pin=earPin(d);
        b.rod(pin-Y*.010f,pin+Y*.028f,.0068f,gilt,8,-1,true);
    }
    // A mandarin in a rolled brass and jade socket.
    V fruit=mm(0,130,205);
    b.spin(fruit,{{.010,-.024},{.021,-.014},{.022,-.006}},peacock,12);
    b.spin(fruit,{{.022,-.006},{.020,-.003}},gilt,12);
    b.spin(fruit,{{.020,-.003},{.019,.005},{.013,.013},{.005,.016},{0,.014}},marigold,12);
    for(int d:{-1,1}){
        V foot=mm(0,130,216),left=mm(d*8,121,222),right=mm(d*12,134,225);
        V tip=mm(d*22,123,233),ridge=mm(d*11,126,230);
        if(d<0)std::swap(left,right);
        b.tri(foot,left,ridge,peacock);
        b.tri(left,tip,ridge,peacock);
        b.tri(tip,right,ridge,peacock);
        b.tri(right,foot,ridge,peacock);
        b.quad(foot,right,tip,left,peacock.tint(.71f));
    }
}

void cheek(Builder& b,int d){
    // This plate wraps over the two trim lines. Its three swept tips end
    // before the door handle and its bottom edge stays above the jaw seam.
    constexpr V2 tuft[]={{145,83},{142,93},{132,99},{118,102},{101,98},{79,98},
        {85,94},{55,91},{69,84},{55,78},{81,77},{69,69},{102,71},{114,65},{130,66},{141,72}};
    constexpr int n=int(std::size(tuft));
    auto rim=[&](int i,float x,float r){
        return mm(x*d,111+(tuft[i].x-111)*r,83+(tuft[i].y-83)*r);
    };
    for(int i=0;i<n;i++){
        int j=(i+n+d)%n;
        V a=rim(i,75.8f,1),q=rim(j,75.8f,1),u=rim(i,79,.83f),w=rim(j,79,.83f);
        b.quad(rim(i,72,1),rim(j,72,1),q,a,cinnabar);
        b.quad(a,q,w,u,fleece);
        b.tri(mm(d*79,111,83),u,w,peacock);
    }
    // A single chased curl, broad at the tail and pinched at the centre.
    constexpr V2 curl[]={{80,85},{95,87},{107,92},{120,94},{130,91},
        {134,85},{133,79},{126,74},{118,74},{112,78},{112,83},{117,87},{123,87},{126,84},{123,81}};
    auto point=[&](size_t i){return mm(d*79,curl[i].x,curl[i].y);};
    V a=O,q=O,t=O;
    for(size_t i=0;i<std::size(curl);i++){
        V p=point(i),f=point(std::min(i+1,std::size(curl)-1))-point(i?i-1:i);
        V w=unit(crossp(X*d,f))*(.00234f-.000112f*i);
        V crest=p+X*(d*.00142f);
        if(i){
            b.quad(a,p-w,crest,t,gilt);
            b.quad(t,crest,p+w,q,gilt);
        }else b.tri(p-w,crest,p+w,gilt);
        a=p-w;q=p+w;t=crest;
    }
    b.tri(a,q,t,gilt);
}

void ear(Builder& b){
    // A little tuft on either side of the folded ear. The concave front
    // and convex back meet on one continuous ivory rim.
    constexpr V2 edge[]={{0,3},{11,7},{19,14},{23,25},{24,37},{15,42},{10,51},
                        {0,48},{-10,51},{-15,42},{-24,37},{-23,25},{-19,14},{-11,7}};
    constexpr int n=int(std::size(edge));
    auto at=[&](int i,float radius,float depth){
        return mm(edge[i].x*radius,depth,26+(edge[i].y-26)*radius);
    };
    for(int i=0;i<n;i++){
        int j=(i+1)%n;
        V a=at(i,.37f,-10),q=at(j,.37f,-10);
        b.tri(mm(0,-11,26),a,q,marigold);
        auto fold=[&](float r,float y,Mat color){
            V u=at(i,r,y),w=at(j,r,y);
            b.quad(a,u,w,q,color);
            a=u;q=w;
        };
        fold(.70f,-8,cinnabar);
        fold(.88f,-5,peacock);
        fold(1,0,fleece);
        fold(.84f,7,fleece);
        fold(.60f,8,marigold);
        fold(.33f,4,cinnabar);
        b.tri(a,mm(0,1.5f,26),q,cinnabar.tint(.63f));
    }
}
}

void Scene::lionArt(){
    glazeEdges(*this);
    lionBrow=model([&]{
        eyebrows(*this);
        for(int d:{-1,1})cheek(*this,d);
    });
    lionEar[0]=lionEar[1]=model([&]{ear(*this);});
}

void Game::drawLion(Draws& list,M roof,float bite)const{
    list.add(scene->lionBrow,roof);
    float jaw=clamp(bite),splay=.46f-.085f*jaw,sway=0.f;
    if(!relaxed){
        // Let a new intake take over from the last pair of springs.
        splay-=(.206f+.075f*hotBite())*jaw;
        float age=(time-intake.settle)*jawTempo();
        if(intake.settle>=0.f&&age>.051f&&age<.212f){
            float release=(1.f-jaw)*(1.f-smooth(0,.041f,intake.age));
            splay+=.164f*sinf(pi*(age-.051f)/.161f)*release;
        }
        sway=-.17f*steer+.056f*sinf(4.56f*travel)*smooth(.02f,.64f,len2(xy(velocity)));
        // The puff signals the toss. Only an actual fruit at the teeth
        // primes the ears a second time. On the slope lastBite is the
        // contact on the orange, even seen from a reversed camera.
        if(hasMotion&&body==Body::Toy&&echo>0.f&&hornLock>0.f&&intake.age>=0.f&&
           time-flywheel.lastMeal<=intake.age+stepTime&&
           (intake.accent.sound==Sound::Fruit||intake.accent.sound==Sound::Crunch)){
            float catchUp=smooth(0.f,.043f,intake.age)*(1.f-smooth(.061f,.112f,intake.age));
            splay+=.147f*catchUp;
            if(!afterBarrier()){
                V to=xy(lastBite-p);
                if(len2(to)<size*size&&dotp(to,heading(yaw))>0.f)
                    sway-=.201f*catchUp*clamp(dotp(to,across(yaw))/(.119f*size),-1.f,1.f);
            }
        }
    }
    for(int d:{-1,1}){
        // One left-right flick in the horn's existing puff. No extra clock.
        float a=splay+d*sway;
        if(!relaxed&&echo>0.f){
            float u=(.74f-echo-(d>0?.028f:0.f))/.245f;
            if(u>0.f&&u<1.f)a-=.52f*sinf(tau*u)*(1.f-u);
        }
        M hinge=roof*trans(earPin(d));
        list.add(scene->lionEar[d>0],hinge*ry(d*clamp(a,.041f,.813f)));
    }
}
}
