#include "Rays.hpp"
#include "Example.hpp"
using namespace check;
namespace {
struct Scan {
    char id;
    float length=0,angle=0,zlo=0,zhi=0;
    Box box;
    V jaw=O;
    float mouthError=0,offset=0;
    Scan(Geometry& x,const Parts& group,const Game& g):id(group.id){
        const auto& m=*g.scene;
        auto base=group.list.front().transform;
        V forward=unit(vec(base,Y)),up=unit(vec(base,Z));
        length=len(vec(base,Y))*(id=='C'?playerLength:id=='T'?busLength:1.f);
        int topId=id=='C'?m.lid:id=='M'?m.rig[int(mouse)].lid:id=='T'?m.upperBite:m.rig[int(cam)].chin;
        int lowId=id=='M'?m.rig[int(mouse)].chin:group.list.front().mesh;
        auto direction=[&](int mesh){V d=unit(vec(group.at(mesh).transform,Y));return atan2f(dotp(up,d),dotp(forward,d));};
        angle=(direction(topId)-direction(lowId))/deg;
        Bounds jawBox[2];int count[2]={};
        auto project=g.camera.view();
        Span z;
        for(auto& d:group.list)x.each(d,[&](const Vertex& vertex,V p){
            int upper;
            if(teeth(m,d.mesh,vertex,upper)){jawBox[upper].add(p);++count[upper];}
            auto q=project*w4(p,1.f);
            if(q.w>g.camera.nearZ)box.add(v((1+q.x/q.w)*.5f*W,(1-q.y/q.w)*.5f*H,q.w));
            z.add(p.z-g.p.z);
        });
        assert(count[0]&&count[1]);
        zlo=z.lo;zhi=z.hi;
        jaw=(jawBox[0].center()+jawBox[1].center())*.5f;
        mouthError=len(jaw-g.mouth())/g.size;
        offset=dotp(jaw-g.mouth(),heading(g.yaw))/g.size;
    }
};
struct Sample {
    int total=0,photo=0,inbound=0,wrong=0,upper=0,lower=0,camUpper=0,camLower=0,multi=0;
    float area=0;
    float percent(int n)const{return n*100.f/std::max(total,1);}
};
Sample sample(const Sight& scene,const Groups& list,const Game& g,Camera c,const Box& limits,int trials){
    Sample out;
    float x0=clamp(limits.x.lo,0,W),x1=clamp(limits.x.hi,0,W),y0=clamp(limits.y.lo,0,H),y1=clamp(limits.y.hi,0,H);
    assert(x1>x0&&y1>y0);
    int visible[8]={};
    for(int k=1;k<=trials;k++){
        float x=mix(x0,x1,seq(k,2)),y=mix(y0,y1,seq(k,3));
        auto p=castAt(c,x,y,limits.z.hi+.01f);
        Hit h=scene.hit(c.eye,p,1.f);
        if(!h.ok())continue;
        char part=list.at(h.group).id;
        if(part=='S'){out.inbound++;continue;}
        out.total++;visible[h.group]++;
        if(part=='A')out.photo++;
        else if(part!=name(g.prior))out.wrong++;
        int up;
        if(teeth(*g.scene,h.id,scene.geo.first(h),up)){
            if(up)out.upper++;else out.lower++;
            if(part=='A'){if(up)out.camUpper++;else out.camLower++;}
        }
    }
    out.area=(x1-x0)*(y1-y0)*out.total/trials;
    for(int n:visible)if(n>0&&n>=out.total*.015f)out.multi++;
    return out;
}
Box viewBounds(Geometry& geom,const Groups& list,const Camera& c){
    M project=c.view();Box b;
    for(auto& p:list)if(p.id!='S')for(auto& d:p.list){
        // Use transformed bounds for sample placement only. The ray casts
        // below still use every triangle and the real perspective.
        auto box=geom.scene.meshes.at(d.mesh).bounds;
        M proj=project*d.transform;
        for(float x:{box.l.x,box.h.x})for(float y:{box.l.y,box.h.y})for(float z:{box.l.z,box.h.z}){
            auto q=proj*w4(v(x,y,z),1);
            if(q.w>c.nearZ)b.add(v((1+q.x/q.w)*.5f*W,(1-q.y/q.w)*.5f*H,q.w));
        }
    }
    return b;
}
struct Audit {
    bool example=false,detail=false;
    int missing=0,noHit=0,wrong=0,visibleWrong=0,duplicate=0,triple=0,many=0,pierce=0,firstA=-1,prominent=-1;
    int ready=-1,subLast=-1,firstCross=-1,lastCross=-1,lastWrong=-1;
    int count=0,frontBoth=0,turnedBoth=0;
    int oldLast=-1,opened=-1,closed=-1,firstReadable=-1;
    float prevHeight=0,previous=0;
    V previousJaw=O;
    float refArea=0,areaRef=0;

    float swapHeight=0,swapLip=0,swapMid=0,swapWidth=0,swapArea=0,previousWidth=0,previousArea=0;
    Span height,volume,shift,head,err,errFront,expansion,jump,wrongArea,teethA;
    explicit Audit(bool e,bool log):example(e),detail(log){}
    void inspectStep(Geometry& scene,const Game& g,const Groups& obs,const Parts& pick,int j){
        if(j>73)return;
        Groups list=example?sampleSwap(g):obs;
        if(example&&j>=66){
            assert(obs.size()==list.size()&&list[0].list.size()==obs[0].list.size());
            for(size_t k=0;k<list[0].list.size();k++){
                for(int col=0;col<4;col++)assert(simd_length(obs[0].list[k].transform.columns[col]-list[0].list[k].transform.columns[col])<.00001f);
            }
        }
        ++count;
        int n=int(list.size());
        if(!n){missing++;return;}
        bool repeated=false,other=false;
        std::set<char> names;
        std::vector<Scan> a;
        Box box;int main=0;float longest=0;
        std::string code;
        for(int k=0;k<n;k++){
            auto& step=list.at(k);code+=step.id;
            if(!names.insert(step.id).second)repeated=true;
            if(step.id!='A'&&step.id!=name(g.prior))other=true;
            if(step.id=='A'&&firstA<0)firstA=j;
            if(step.id==name(g.prior))oldLast=j;
            auto& m=a.emplace_back(scene,step,g);
            if(m.length>longest){longest=m.length;main=k;}
            box.take(m.box);
        }
        if(other){++wrong;lastWrong=j;}
        if(n>=3)++triple;
        if(repeated)++duplicate;
        if(!pick.list.empty()){list.push_back(pick);subLast=j;}
        Sight sight(scene,list);
        bool crosses=false;
        for(int k=0;k<n;k++)for(int h=k+1;h<n;h++)if(!crosses){
            int small=a[k].length<a[h].length?k:h;
            if(sight.crosses(list[small],k+h-small))crosses=true;
        }
        if(crosses){
            pierce++;
            if(firstCross<0)firstCross=j;
            lastCross=j;
        }
        auto shots=sample(sight,list,g,g.camera,box,1024);
        if(!shots.total)++noHit;
        if(shots.multi>1)++many;
        if(shots.percent(shots.wrong)>50.f)visibleWrong++;
        wrongArea.add(shots.percent(shots.wrong),j);
        if(ready<0&&shots.percent(shots.photo)>=50.f)ready=j;
        if(firstReadable<0&&shots.percent(shots.photo)>=10.f)firstReadable=j;
        if(prominent<0&&shots.percent(shots.photo)>=95.f)prominent=j;
        if(!j)refArea=shots.area;
        if(j==73)areaRef=shots.area;
        height.add(box.y.size(),j);volume.add(shots.area,j);expansion.add(longest/g.size,j);
        auto& hero=a[main];
        err.add(hero.mouthError,j);errFront.add(hero.offset,j);
        if(j>0){
            jump.add(len(hero.jaw-previousJaw)/g.size,j);
            if(j==26){
                swapHeight=box.y.size()-prevHeight;
                swapWidth=box.x.size()-previousWidth;
                swapLip=len(hero.jaw-previousJaw)/g.size;
                swapMid=box.y.mid()-previous;
                swapArea=100.f*(shots.area/previousArea-1);
            }
            head.add(fabsf(box.y.size()-prevHeight),j);
            shift.add(fabsf(box.y.mid()-previous),j);
        }
        if(opened<0&&hero.angle>15)opened=j;
        if(opened>=0&&closed<0&&hero.angle<8)closed=j;
        previousArea=shots.area;previousWidth=box.x.size();prevHeight=box.y.size();previous=box.y.mid();previousJaw=hero.jaw;
        if(auto p=group(list,'A')){
            auto& model=a.at(size_t(p-list.data()));
            if(model.length>g.size*.3f)teethA.add(model.angle,j);
        }
        bool testAngle=j==0||j==10||j==20||j==25||j==26||j==31||j==35||j==42||j==57;
        Sample face{},side{};
        if(testAngle){
            auto f=inspect(g,180.f,9.f),s=inspect(g,135.f,9.f);
            face=sample(sight,list,g,f,viewBounds(scene,list,f),3072);
            side=sample(sight,list,g,s,viewBounds(scene,list,s),3072);
            if(face.upper&&face.lower)frontBoth++;
            if(side.upper&&side.lower)turnedBoth++;
        }
        if(detail||testAngle||j==73){
            printf("  %c %2d %3s x%d len%.3f w%.0f h%.0f area%5.0f A%3.0f%% wrong%3.0f%% %.1fdeg J%.2f dm%.3fL f%.3f S%.0fmm",
                 example?'X':'O',j,code.c_str(),int(crosses),longest/g.size,box.x.size(),box.y.size(),shots.area,shots.percent(shots.photo),
                 shots.percent(shots.wrong),hero.angle,g.chompAmount(),hero.mouthError,hero.offset,
                 pick.list.empty()?0:len(vec(pick.list[0].transform,Y))*1000);
            if(testAngle)printf(" teeth F%d/%d 45deg=%d/%d (A %d/%d %d/%d)",face.upper,face.lower,side.upper,side.lower,
                  face.camUpper,face.camLower,side.camUpper,side.camLower);
            puts("");
        }
    }
    void summary(const char* path)const{
        printf("RESULT %s %s frames %d missing %d noHit %d wrong %d (last %d majority %d) duplicate %d triple %d multi %d intersects %d [%d..%d]\n",
               path,example?"trial":"actual",count,missing,noHit,wrong,lastWrong,visibleWrong,duplicate,triple,many,pierce,firstCross,lastCross);
        printf("  min height %.1f@%d area %.0f@%d [initial %.0f=%.1f%% final %.0f=%.1f%%] minLongest %.3fL@%d maxStepHeight %.1f@%d mid %.1f@%d\n",
               height.lo,height.a,volume.lo,volume.a,refArea,100*volume.lo/refArea,areaRef,100*volume.lo/areaRef,expansion.lo,expansion.a,head.hi,head.b,shift.hi,shift.b);
        printf("  A start/10/50/95%% %d/%d/%d/%d oldLast %d Slast %d opens/closes %d/%d cam>=.3L max angle %.2f@%d both front/45 %d/%d\n",
               firstA,firstReadable,ready,prominent,oldLast,subLast,opened,closed,teethA.hi,teethA.b,frontBoth,turnedBoth);
        printf("  swap step dh%.1f dw%.1f y%.1f area%+.1f%% mouthStep%.3fL\n",swapHeight,swapWidth,swapMid,swapArea,swapLip);
        printf("  max lip proxy vs Game::mouth %.3fL@%d forward [%.3f..%.3f]L max lip step %.3fL@%d\n",
               err.hi,err.b,errFront.lo,errFront.hi,jump.hi,jump.b);
        assert(count==74&&missing==0&&noHit==0);
        if(example){
            assert(!wrong&&!duplicate&&!triple&&!many&&!pierce&&ready==26&&oldLast==25);
            assert(fabsf(swapHeight)<10.f&&fabsf(swapWidth)<12.f&&fabsf(swapMid)<12.f);
            assert(expansion.lo>.85f&&volume.lo>.9f*refArea);
        }
    }
};
}
int main(int argc,char** argv){
    bool detail=false,example=true,strict=false,failed=false;
    for(int i=1;i<argc;i++){
        detail|=std::strcmp(argv[i],"detail")==0;
        example&=std::strcmp(argv[i],"current")!=0;
        strict|=std::strcmp(argv[i],"single")==0;
    }
    setbuf(stdout,nullptr);
    Scene s;s.build();Geometry geo(s);
    for(auto& lane:routes){
        Game g(s);start(g,lane);t::Trip trip;
        Audit actual(false,detail),trial(true,detail);
        int first=-1;
        Groups before;float lastH=0;
        while(!trip.stopped()){
            advance(g,trip.next(g));
            if(g.studio.taken<0){
                if(g.studio.bent>=0){
                    before=player(g);
                    lastH=Scan(geo,before[0],g).box.y.size();
                }
                continue;
            }
            int j=tick(g.time-g.studio.taken);
            if(j>73)continue;
            assert(g.body==cam&&g.prior==lane.expected&&g.morphed==g.studio.taken);
            auto a=player(g);auto pickup=subject(g);
            if(!j){
                first=lane.ticks()+trip.ticks;
                auto model=example?sampleSwap(g):a;
                printf("trigger lastH %.2f firstH %.2f trialH %.2f\n",lastH,Scan(geo,a[0],g).box.y.size(),Scan(geo,model[0],g).box.y.size());
                assert(before.size()==1&&before[0].id==name(g.prior));
                printf("ROUTE %s trigger=%d t=%.4f before=%c prevL=%.3f L%.3f pos%.3f,%.3f turn%.2f eye %.3f,%.3f,%.3f\n",lane.name,
                       first,g.time,before[0].id,Scan(geo,before[0],g).length,g.size,g.p.x,g.p.y,g.yaw/deg,g.camera.eye.x,g.camera.eye.y,g.camera.eye.z);
            }
            actual.inspectStep(geo,g,a,pickup,j);
            if(example)trial.inspectStep(geo,g,a,pickup,j);
        }
        assert(trip.done()&&first>0);
        printf("END %s tick%d street=%.4f\n",lane.name,lane.ticks()+trip.ticks,g.streetTime);
        actual.summary(lane.name);
        if(example)trial.summary(lane.name);
        if(strict&&(actual.wrong||actual.triple||actual.duplicate||actual.many||actual.pierce||
                    actual.missing||actual.noHit||actual.prominent<0)){
            printf("SINGLE SHELL CHECK FAILED %s\n",lane.name);
            failed=true;
        }
    }
    return failed?4:0;
}
