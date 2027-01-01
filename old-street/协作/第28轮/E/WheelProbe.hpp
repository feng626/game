#pragma once
#include "PlateView.hpp"
namespace check {
// Only a unit fixture at the phase reset. No Game state is advanced or changed.
inline void gearing(const Scene& s,bool rate){
    float maxError=0.f,nonWheel=0.f;
    int wheels=0;
    auto build=[&](float spin){
        Draws list;
        s.drawRig(list,cam,matrix_identity_float4x4,.87f,.19f,spin,1.25f,true);
        return list;
    };
    auto before=build(1000.f*tau),after=build(0.f);
    assert(before.size()==after.size());
    for(size_t i=0;i<before.size();i++){
        assert(before[i].mesh==after[i].mesh);
        const M a=before[i].transform,b=after[i].transform;
        if(before[i].mesh==s.wheel){
            ++wheels;
            assert(len(pt(a)-pt(b))<1e-6f);
            maxError=std::max(maxError,len(unit(vec(a,Y))-unit(vec(b,Y))));
        }else for(auto p:{O,X,Y,Z})nonWheel=std::max(nonWheel,len(pt(a,p)-pt(b,p)));
    }
    assert(wheels==4&&nonWheel<1e-6f&&maxError<.001f);
    printf("WRAP rate%d wheels%d phase gap %.5fdeg nonwheel %.8f at 1000 turns\n",int(rate),wheels,2.f*asinf(.5f*maxError)/deg,nonWheel);
}
// Downward queries against the triangle tops below the passage only.
// Include the brass tread plate, sloping paving and the cap over the kerb.
// Do not replace Game::floor or write any pose into Game.
struct Apron {
    struct Face { V a,u,v;Bounds bounds;float invDet;int id; };
    std::vector<Face> faces;
    std::vector<V> rubber;
    explicit Apron(Geometry& geo){
        const auto& s=geo.scene;
        auto include=[](Bounds b){
            return b.l.x < -3.09f&&b.h.x> -3.99f&&b.l.y<1.52f&&b.h.y>-.84f&&b.h.z>-.22f&&b.l.z<.19f;
        };
        auto tile=[&](Draw d){
            auto m=s.meshes.at(d.mesh);
            Bounds box;
            for(float x:{m.bounds.l.x,m.bounds.h.x})for(float y:{m.bounds.l.y,m.bounds.h.y})for(float z:{m.bounds.l.z,m.bounds.h.z})
                box.add(pt(d.transform,v(x,y,z)));
            if(!include(box))return;
            auto vertex=[&](int i)->const Vertex&{return s.vertices[s.indices[i]];};
            auto pos=[&](int i){return pt(d.transform,point(vertex(i)));};
            for(unsigned i=m.start;i<m.start+m.count;i+=3){
                auto n=vertex(i).n;
                if(vec(d.transform,v(n.x,n.y,n.z)).z<.3f)continue;
                V a=pos(i),b=pos(i+1),c=pos(i+2),u=b-a,w=c-a;
                float det=u.x*w.y-u.y*w.x;
                if(fabsf(det)<1e-9f)continue;
                Bounds ext;ext.add(a);ext.add(b);ext.add(c);
                if(include(ext)&&ext.h.z<.19f)faces.push_back({a,u,w,ext,1/det,d.mesh});
            }
        };
        tile({s.studio.room,matrix_identity_float4x4,{}});
        tile({s.studio.frontage,matrix_identity_float4x4,{}});
        for(auto& d:s.fixed)tile(d);
        for(auto i:geo.indices(s.wheel)){
            const auto& k=s.vertices[i];V p=point(k);
            if(kindOf(k)==Rubber&&len(xy(p))>=wheelR*.96f)rubber.push_back(p);
        }
        printf("GROUND floor triangles %zu rubber points %zu\n",faces.size(),rubber.size());
        assert(!faces.empty()&&!rubber.empty());
    }
    float surface(V p,int& id)const{
        if(p.y<-.55f)return 0.f; // cement tiles
        float z=-1e6f;
        for(auto& f:faces){
            if(p.x<f.bounds.l.x||p.x>f.bounds.h.x||p.y<f.bounds.l.y||p.y>f.bounds.h.y||z>f.bounds.h.z)continue;
            V q=p-f.a;
            float u=(q.x*f.v.y-q.y*f.v.x)*f.invDet,v=(f.u.x*q.y-f.u.y*q.x)*f.invDet;
            if(u>=-1e-5f&&v>=-1e-5f&&u+v<=1.00001f){
                float height=f.a.z+u*f.u.z+v*f.v.z;
                if(height>z){z=height;id=f.id;}
            }
        }
        return z;
    }
};
// Separate counterfactual. Tilt an in-memory copy of the whole rig using
// four real contact errors. Re-query the displaced rubber against the
// *rendered mesh*. The mouth displacement is a reason to avoid a blind fix.
struct Fit {
    Span before,after,frontShift,angle,lowerShift;
    int n=0;
    void test(const Game& g,const Apron& road,const Parts& body,int j,
              const float* gap,const float* observed){
        if(g.p.y<.25f)return;
        float track=std::min(.437f*dim.x/dim.y,.494f);
        float lift=-.00025f*(gap[0]+gap[1]+gap[2]+gap[3]);
        float pitch=atan2f(gap[0]+gap[2]-gap[1]-gap[3],1148.f*g.size);
        float bank=atan2f(gap[2]+gap[3]-gap[0]-gap[1],4000.f*track*g.size);
        M adjust=pose(g.p+Z*lift,g.yaw)*ry(bank)*rx(pitch)*rz(g.yaw)*trans(-g.p);
        int count=0;
        for(auto& d:body.list)if(d.mesh==g.scene->wheel){
            M m=adjust*d.transform;
            float minZ=1e6f,center=pt(m).z;
            for(auto q:road.rubber){
                V p=pt(m,q);
                if(p.z>center-.012f)continue;
                int id=-1;
                minZ=std::min(minZ,p.z-road.surface(p,id));
            }
            assert(minZ<1.f);
            after.add(minZ*1000,j);
            before.add(observed[count++],j);
        }
        assert(count==4);
        V tooth=pt(body.at(g.scene->rig[int(cam)].lid).transform,v(0,.431f,.19f));
        lowerShift.add(1000.f*len(pt(adjust,tooth)-tooth),j);
        frontShift.add(1000.f*len(pt(adjust,g.mouth())-g.mouth()),j);
        angle.add(pitch/deg,j);++n;
    }
    void report(const char* src)const{
        if(n)printf("  RIGID %s n%d mm [%.1f,%.1f] -> [%.1f@%d,%.1f@%d] pitch%.1fdeg shift bite %.1fmm@%d lower %.1fmm@%d\n",
            src,n,before.lo,before.hi,after.lo,after.a,after.hi,after.b,angle.hi,frontShift.hi,frontShift.b,lowerShift.hi,lowerShift.b);
    }
};
struct Tyres {
    const char* label;
    const Apron& floor;
    Span angle,diameter,clear[4],ground,body,spare,absolute,yaw,tiltNeed,bias,linear,centerGap,pixelGap;
    int frames=0,off=0,gap=0,deep=0,unknown=0,total=0;
    float distance=0,phase=0,rolled=0,shaft=0;
    Fit basedOnFloor,basedOnMesh;
    bool prepared=false;float last=0,previous=0;
    Tyres(const char* name,const Apron& model):label(name),floor(model){}
    void observe(const Game& g,int j,bool old,bool log){
        auto list=player(g);
        if(list.size()!=1){prepared=false;return;}
        auto& actor=list[0];
        const Scene& s=*g.scene;
        if(actor.id=='C')return;
        const Draw* wheel=actor.find(actor.id=='M'?s.clockWheel:s.wheel);
        if(!wheel)return;
        M base=actor.list[0].transform;
        V y=unit(vec(base,Y)),z=unit(vec(base,Z));
        V clock=vec(wheel->transform,Y);
        float turn=atan2f(-dotp(clock,z),dotp(clock,y));
        float r=len(clock)*(actor.id=='M'?1.f:wheelR);
        if(prepared){
            float d=g.travel-last;
            if(d>.00015f&&dotp(heading(g.yaw),unit(xy(g.velocity)))>.973f&&g.grounded){
                float step=wrap(turn-previous);
                distance+=d;phase+=step;rolled+=step*r;
                angle.add(step,j);diameter.add(r,j);++frames;
            }
        }
        last=g.travel;previous=turn;prepared=true;
        if(old||actor.id!='A'||j<0||!g.grounded)return;
        float gaps[4]={},physical[4]={};
        int ids[4]={};int slot=0;bool absent=false;
        auto axle=actor.at(s.rig[int(cam)].lid).transform;
        for(auto& d:actor.list)if(d.mesh==s.wheel){
            V center=pt(d.transform),q=pt(simd_inverse(axle),center);
            // axle tube is built in length units, then nested inside the jaw.
            float track=std::min(.437f*dim.x/dim.y,.494f);
            V anchor=v(copysignf(track*dim.y/dim.x,q.x),copysignf(.287f,q.y),.103f/.69f);
            shaft=std::max(shaft,len(pt(axle,anchor)-center));
            int role=(q.x>0?2:0)+(q.y>0?1:0);
            ++slot;
            float lowest=1e6f,fmin=1e6f;
            for(auto local:floor.rubber){
                V p=pt(d.transform,local);
                if(p.z>center.z-.012f)continue;
                int mi=-1;float support=floor.surface(p,mi);
                if(support< -50.f){++unknown;continue;}
                if(p.z-support<lowest){lowest=p.z-support;ids[role]=mi;}
                fmin=std::min(fmin,p.z-g.floor(p));
            }
            if(lowest>1e5f){absent=true;continue;}
            gaps[role]=1000*lowest;physical[role]=1000*fmin;
            int mi=-1;centerGap.add(1000*(center.z-.103f*g.size-floor.surface(center,mi)),j);
            V target=center-Z*(.103f*g.size);
            pixelGap.add(pixel(g.camera,target-Z*lowest).y-pixel(g.camera,target).y,j);
        }
        assert(slot==4);
        if(absent){++off;return;}
        ++total;
        basedOnFloor.test(g,floor,actor,j,physical,gaps);
        basedOnMesh.test(g,floor,actor,j,gaps,gaps);
        for(int k=0;k<4;k++){
            clear[k].add(gaps[k],j);ground.add(physical[k],j);
            absolute.add(gaps[k],j);
        }
        float minNow=*std::min_element(gaps,gaps+4),maxNow=*std::max_element(gaps,gaps+4);
        float dz=.5f*(gaps[0]+gaps[2]-gaps[1]-gaps[3]);
        float pitch=atan2f(dz,574.f*g.size)/deg;
        float lift=-.25f*(gaps[0]+gaps[1]+gaps[2]+gaps[3]);
        float residual=std::abs(.25f*(gaps[0]-gaps[1]-gaps[2]+gaps[3]));
        tiltNeed.add(pitch,j);bias.add(lift,j);linear.add(residual,j);
        body.add(minNow,j);spare.add(maxNow,j);yaw.add(g.yaw/deg,j);
        if(minNow>10)++gap;
        if(minNow< -10)++deep;
        if(log)printf("  TYRE %s +%d at x%.3f y%.3f z%.3f roll%.1f pitch%.1f LR LF RR RF mm %.1f %.1f %.1f %.1f mesh %d %d %d %d phys %.1f %.1f %.1f %.1f\n",
            label,j,g.p.x,g.p.y,g.p.z,g.bank/deg,g.tilt/deg,gaps[0],gaps[1],gaps[2],gaps[3],ids[0],ids[1],ids[2],ids[3],
            physical[0],physical[1],physical[2],physical[3]);
    }
    void stats()const{
        if(frames)printf("ROLL %s n%d travel %.4fm circumference %.4fm ratio %.5f phase %.1fdeg radius %.2f..%.2fmm\n",label,frames,distance,rolled,
                  rolled/distance,phase/deg,1000*diameter.lo,1000*diameter.hi);
        if(!total)return;
        printf("TYRES %s grounded=%d axle offset %.6fmm no surface %d points %d frames, all 4 >10mm %d any <-10mm %d\n",
               label,total,shaft*1000,unknown,off,gap,deep);
        const char* wheel[]={"LR","LF","RR","RF"};
        for(int i=0;i<4;i++)printf("  %s [%.1f@%d %.1f@%d] mm\n",wheel[i],clear[i].lo,clear[i].a,clear[i].hi,clear[i].b);
        printf("  lowest wheel max %.1f@%d mm individual mesh [%.1f..%.1f] physics [%.1f..%.1f]\n",
               body.hi,body.b,absolute.lo,absolute.hi,ground.lo,ground.hi);
        printf("  below centre [%.1f..%.1f]mm estimated gap [%.1f..%.1f]px extra pitch [%.1f..%.1f]deg vertical [%.1f..%.1f]mm residual %.1fmm@%d\n",
                centerGap.lo,centerGap.hi,pixelGap.lo,pixelGap.hi,tiltNeed.lo,tiltNeed.hi,bias.lo,bias.hi,linear.hi,linear.b);
        basedOnFloor.report("floor");basedOnMesh.report("mesh");
        assert(shaft<1e-5f);
    }
};
}
