#pragma once
#include "../../第27轮/E/Rays.hpp"

namespace check {
constexpr V dim=propSize(cam);
constexpr float plateY=-.493f,plateZ=.446f;
constexpr unsigned frost=0x0006c616u;
constexpr int nx=11,ny=13,N=nx*ny;
inline V glass(float x,float z){return v(x,plateY,plateZ+z);}
inline bool groundGlass(const Scene& s,const Hit& h){
    return h.ok()&&h.id==s.rig[int(cam)].chin&&s.vertices[s.indices[h.index]].params==frost;
}
inline bool cardId(const Scene& s,int id){
    for(int j=0;j<3;j++)if(s.studio.print[j]==id)return true;
    return false;
}
struct View {
    Groups list;
    const Scene& s;
    int actor=-1,print=-1,room=-1;
    int printed=0;
    explicit View(const Game& g,bool local=false):list(player(g)),s(*g.scene){
        for(int i=0;i<int(list.size());i++)if(list[i].id=='A')actor=i;
        if(local)return;
        Shot stage;g.drawStudio(stage);Parts paper{'P',{}},other{'R',{}},pickup{'S',{}};
        auto& rig=s.rig[int(cam)];
        for(auto& d:stage.moving){
            if(cardId(s,d.mesh))paper.list.push_back(d);
            else if(d.mesh==rig.base||d.mesh==rig.lid||d.mesh==rig.chin||d.mesh==s.wheel)pickup.list.push_back(d);
            else if(d.mesh==s.studio.leaf[0]||d.mesh==s.studio.leaf[1])other.list.push_back(d);
        }
        for(auto& d:stage.scenery)if(d.mesh==s.studio.room||d.mesh==s.studio.frontage)other.list.push_back(d);
        if(!paper.list.empty()){print=int(list.size());list.push_back(paper);printed=int(paper.list.size());}
        if(!pickup.list.empty())list.push_back(pickup);
        if(!other.list.empty()){room=int(list.size());list.push_back(other);}
    }
    const Parts& hero()const{return list.at(actor);}
    M base()const{return hero().at(s.rig[int(cam)].base).transform;}
    M upper()const{return hero().at(s.rig[int(cam)].chin).transform;}
    M lower()const{return hero().at(s.rig[int(cam)].lid).transform;}
    V panel(float x,float z)const{return pt(base(),glass(x,z));}
    float opening()const{
        V y=unit(vec(upper(),Y));
        return atan2f(dotp(y,unit(vec(lower(),Z))),dotp(y,unit(vec(lower(),Y))))/deg;
    }
    float incidence(const Camera& camera)const{
        V n=unit(crossp(vec(base(),X),vec(base(),Z)));
        return acosf(clamp(dotp(n,unit(camera.eye-panel(0,0))),-1,1))/deg;
    }
    float width(const Camera& c,float x)const{
        return len(xy(pixel(c,panel(-x,0))-pixel(c,panel(x,0))));
    }
    float height(const Camera& c,float z)const{
        return len(xy(pixel(c,panel(0,-z))-pixel(c,panel(0,z))));
    }
};
struct Result {
    int ok=0,paper=0,self=0,other=0,old=0,room=0,outside=0,bad=0;
    float depth=0,normal=0,width=0,height=0,error=0;
    bool front=false;
};
inline float sampleNode(int q,int n){
    // Avoid shooting down a shared triangle edge with an exact 0 coordinate.
    return q==n/2?.000411f:2.f*q/(n-1)-1.f;
}
inline Result measure(const View& f,const Sight& ray,const Camera& c,float hw=.088f,float hh=.132f){
    Result q;q.normal=f.incidence(c);q.width=f.width(c,hw);q.height=f.height(c,hh);
    q.front=q.normal<90.f;
    const auto base=f.base(),up=f.upper();
    for(int y=0;y<ny;y++)for(int x=0;x<nx;x++){
        V p=glass(hw*sampleNode(x,nx),hh*sampleNode(y,ny));
        V at=pt(base,p);
        q.error=std::max(q.error,len(pt(up,p*v(1,1,dim.z/(dim.y*.64f)))-at));
        if(!inFrustum(c,c.project(at))){++q.outside;continue;}
        Hit h=ray.hit(c.eye,at,1.0001f);
        if(!h.ok()){q.bad++;continue;}
        if(h.group==f.actor){
            if(groundGlass(f.s,h)){++q.ok;q.depth=std::max(q.depth,std::abs(1.f-h.t)*len(c.eye-at));}
            else if(cardId(f.s,h.id))++q.paper;
            else ++q.self;
        }
        else if(h.group==f.print)++q.paper;
        else if(h.group==f.room)++q.room;
        else if(f.list[h.group].id=='S')++q.other;
        else ++q.old;
    }
    return q;
}
inline int scanCard(const View& f,const Sight& ray,const Camera& c,float& width,float& height,bool log){
    if(f.print<0)return -1;
    auto& p=f.list[f.print].list[0];
    auto at=[&](float x,float z){return pt(p.transform,v(x,-.0016f,z));};
    width=len(xy(pixel(c,at(-.068f,0))-pixel(c,at(.068f,0))));
    height=len(xy(pixel(c,at(0,-.0755f))-pixel(c,at(0,.0755f))));
    int ok=0,body=0,out=0,room=0,bad=0,other=0;
    for(int y=0;y<ny;y++)for(int x=0;x<nx;x++){
        V target=at(.065f*sampleNode(x,nx),.072f*sampleNode(y,ny));
        if(!inFrustum(c,c.project(target))){++out;continue;}
        Hit h=ray.hit(c.eye,target,1.01f);
        if(!h.ok())++bad;
        else if(h.group==f.print&&h.id==p.mesh)++ok;
        else if(h.group==f.room)++room;
        else if(h.group==f.actor)++body;
        else ++other;
    }
    if(log)printf("    print visible%d/%d actor%d room%d off%d other%d miss%d\n",ok,N,body,room,out,other,bad);
    return ok;
}
struct Summary {
    const char* name=nullptr;
    Span yaw,angle,opening,visibility,fullWidth,fullHeight,printVis,printWidth,printTime,peak,frontVisible,readable;
    Span paperBlock,cover,occluded,self,early,miss,bad,depth,registration,flash;
    int first=-1,mostly=-1,plate=-1;
    int frames=0,visible=0,blanks=0,flat=0,photo=0,backFacing=0,behind=0,seen=0,windows=0;
    explicit Summary(const char* n):name(n){}
    void add(const Game& g,Geometry& geo,int j,bool log){
        View f(g);Sight ray(geo,f.list);
        float w=0,h=0;
        int card=scanCard(f,ray,g.camera,w,h,log);
        flash.add(g.flashTime,j);
        if(card>=0){
            if(first<0&&card>0)first=j;
            if(mostly<0&&card*100>=95*N)mostly=j;
            if(j>=53&&j<=130)peak.add(card,j);
            printTime.add(float(j),j);
            if(w>20.f){printVis.add(float(card),j);printWidth.add(w,j);++photo;}
        }
        if(f.actor<0){
            if(log)printf("  %s %d no-camera card=%d w=%.1f flash=%.3f\n",name,j,card,w,g.flashTime);
            ++blanks;return;
        }
        ++frames;
        auto q=measure(f,ray,g.camera);
        assert(q.ok+q.outside+q.paper+q.self+q.room+q.bad+q.old+q.other==N);
        V mid=pixel(g.camera,f.panel(0,0));
        float az=angleToEye(g,g.p);
        if(log)printf("  %s %d yaw%.1f incidence%.1f gape%.1f J%.3f pane%d/%d P%d body%d room%d prior%d subject%d off%d miss%d mid%.1f,%.1f %.1fx%.1f card=%d %.1fx%.1f flash%.3f\n",
            name,j,az,q.normal,f.opening(),g.chompAmount(),q.ok,N,q.paper,q.self,q.room,q.old,q.other,q.outside,q.bad,mid.x,mid.y,
            q.width,q.height,card,w,h,g.flashTime);
        registration.add(q.error,j);depth.add(q.depth,j);
        if(q.width<10.f||q.height<10.f){++flat;return;}
        if(q.front)backFacing++;else behind++;
        if(q.ok==N&&plate<0)plate=j;
        if(q.ok==N)readable.add(q.normal,j);
        if(q.front)frontVisible.add(float(q.ok),j);
        yaw.add(az,j);angle.add(q.normal,j);opening.add(f.opening(),j);
        occluded.add(float(q.room),j);cover.add(float(q.old+q.other),j);self.add(float(q.self),j);
        early.add(float(q.outside),j);bad.add(float(q.bad),j);
        paperBlock.add(float(q.paper),j);
        visible+=q.ok==N;seen+=q.ok>0;
        if(q.normal<=60){
            ++windows;
            visibility.add(float(q.ok),j);fullWidth.add(q.width,j);fullHeight.add(q.height,j);
            miss.add(float(q.bad+q.room+q.paper+q.old+q.other+q.outside+q.self),j);
        }
    }
    void report()const{
        printf("WINDOW %s frames%d noA%d <10px%d seen%d all%d rear%d away%d yaw[%.1f,%.1f] normal[%.1f,%.1f] jaw[%.1f,%.1f]\n",
            name,frames,blanks,flat,seen,visible,backFacing,behind,yaw.lo,yaw.hi,angle.lo,angle.hi,opening.lo,opening.hi);
        if(windows)printf("  <=60deg %d steps min %.0f/%d@%d panel %.1f..%.1f x %.1f..%.1f px\n",
            windows,visibility.lo,N,visibility.a,fullWidth.lo,fullWidth.hi,fullHeight.lo,fullHeight.hi);
        printf("  max blocks paper %.0f@%d self %.0f@%d room %.0f@%d prior+S %.0f@%d outside %.0f misses %.0f matrix %.5f mm first-hit tolerance %.5f mm\n",
            paperBlock.hi,paperBlock.b,self.hi,self.b,occluded.hi,occluded.b,cover.hi,cover.b,early.hi,bad.hi,1000*registration.hi,1000*depth.hi);
        if(photo)printf("  floating print %.0f..%.0f steps >=20px %d frames min %.0f/%d@%d peak %.1fpx flash%.3f\n",
            printTime.lo,printTime.hi,photo,printVis.lo,N,printVis.a,printWidth.hi,flash.hi);
        if(frontVisible.lo<1e8f)printf("  first complete panel @%d max clear incidence %.2f@%d frontMin %.0f/%d@%d\n",plate,readable.hi,readable.b,frontVisible.lo,N,frontVisible.a);
        if(photo)printf("  first floating hit@%d 95pct@%d plateau min %.0f@%d\n",first,mostly,peak.lo,peak.a);
        assert(registration.hi<.00001f);
    }
};
}
