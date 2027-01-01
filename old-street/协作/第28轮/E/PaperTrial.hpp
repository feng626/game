#pragma once
#include "PlateView.hpp"
namespace check {
// Test-only placement. Evaluates a copied draw against the same measured
// camera and colliders. Nothing is written to Game or the room sources.
struct PaperTrial {
    const char* name;
    int first=-1,legible=-1,origLost=0,lost=0,frames=0;
    Span before,after,displaced,width,step,margin,over,critical;
    int streak=0,longest=0,until=-1;
    V last=O;
    explicit PaperTrial(const char* label):name(label){}
    void sample(const Game& g,Geometry& geo,int j,bool log){
        View f(g);
        if(f.print<0||f.actor<0)return;
        auto& card=f.list[f.print].list[0];
        Sight a(geo,f.list);
        float w=0,h=0;
        int x=scanCard(f,a,g.camera,w,h,false);
        float t=g.time-g.studio.print;
        float u=smooth(.016f,.438f,t),away=smooth(1.093f,1.705f,t);
        float front=smooth(.0f,1.f,g.portraitMix);
        float door=(g.studio.opened>=0?smooth(-.82f,-.31f,g.p.y)*(1-smooth(.16f,.73f,g.p.y)):0.f)*
            (1-smooth(.13f,.44f,fabsf(g.p.x-darkroom::doorX)));
        V at=g.p+g.size*(Z*(.705f+(.408f-.37f*front+.178f*door)*u+.069f*away)
                        +g.camera.right*((.782f+.083f*front-.149f*door)*u+.217f*away));
        // Keep the paper beside the actor during the orbit.
        auto& c=g.camera;
        float depth=c.project(at).z;
        V side=c.forward+2*c.tangent*(c.right*(.366f*c.aspect)+c.up*.277f);
        at=mix(at,c.eye+side*(depth*.93f),front*u);
        V normal=unit(g.camera.eye-at);
        float pitch=atan2f(normal.z,len(xy(normal)));
        M face=rz(atan2f(normal.x,-normal.y))*rx(-pitch-.26f*(1-u));
        V was=pt(card.transform);
        card.transform=trans(at)*face*ry(.061f+.092f*cosf(t*6.f))*scale(g.size*u*(1.f-away)*3.67f*(1-.6f*front));
        Sight b(geo,f.list);
        if(log&&front>0.f)printf("    trial frame %d front%.3f at %.3f %.3f %.3f to %.3f %.3f %.3f, ",
            j,front,c.project(was).x,c.project(was).y,c.project(was).z,c.project(at).x,c.project(at).y,c.project(at).z);
        int y=scanCard(f,b,g.camera,w,h,log&&front>0.f);
        if(first<0&&y>0)first=j;
        if(legible<0&&y*100>=95*N)legible=j;
        V p=xy(pixel(g.camera,at));
        if(j>36&&j<=150)step.add(len(p-last),j);
        last=p;
        if(j>=53&&j<=130){
            before.add(x,j);after.add(y,j);++frames;
            width.add(w,j);displaced.add(len(at-was)*1000,j);
            if(!x)++origLost;
            if(!y)++lost;
            streak=x?0:streak+1;
            if(streak>longest){longest=streak;until=j;}
            // Also test whether the revised paper covers the subject.
            // Conservative 5 x 5 footprint, plus the actual four corners.
            int any=0,important=0;
            for(int a=-2;a<=2;a++)for(int k=-2;k<=2;k++){
                V t=pt(card.transform,v(.034f*a,-.0016f,.03775f*k));
                V u=pixel(c,t);
                margin.add(std::min({u.x,u.y,W-u.x,H-u.y}),j);
                Hit h=b.hit(c.eye,t,4.f,1.008f,f.actor);
                if(!h.ok())continue;
                ++any;
                int upper;
                auto& v=geo.first(h);
                if(groundGlass(f.s,h)||teeth(f.s,h.id,v,upper)||kindOf(v)==Lamp||kindOf(v)==Glass)++important;
            }
            over.add(any,j);critical.add(important,j);
        }
        if(log)printf("    paperTrial %s %d orig%d proposed%d width%.1f h%.1f delta%.1fmm\n",
                      name,j,x,y,w,h,1000*len(at-was));
    }
    void report()const{
        if(frames)printf("PAPER %s n%d min%.0f@%d -> %.0f@%d fully hidden %d->%d steps first %d 95pct %d minW%.1f maxChange%.2fmm maxStep%.1fpx\n",
                     name,frames,before.lo,before.a,after.lo,after.a,origLost,lost,first,legible,width.lo,displaced.hi,step.hi);
        if(frames)printf("  PAPER-CHECK longest original blackout %d steps [%d..%d] trial margin %.1fpx actor behind %.0f/25 key %.0f/25\n",
                     longest,longest?until-longest+1:-1,until,margin.lo,over.hi,critical.hi);
    }
};
}
