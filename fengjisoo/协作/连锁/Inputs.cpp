// Locate transient contact frames from controls, without a GPU.
#include "Rides.hpp"
#include <cassert>
using namespace alley;
int main(int argc,char** argv){
    setbuf(stdout,nullptr);
    Scene s;s.build();Trial q;
    for(int kind=0;kind<5;kind++){
        Game g(s);Rides d;
        if(kind==4){
            printf("Start %.4f %.4f yaw=%.3f size=%.3f\n",g.p.x,g.p.y,g.yaw,g.size);
            for(int n=0;n<480;++n){
                Input pad=d.chase.drive(g,g.food[0].p,.685f,.383f,false);
                pad.bite=n>=10&&g.food[0].eaten<0;
                if(g.food[0].eaten>=0)pad={};
                int count=g.swallowed;
                g.step(pad);g.cues.clear();
                if(g.swallowed!=count)printf("At %d ate %s at %.3f %.3f\n",n,g.pickup,g.p.x,g.p.y);
                if(g.food[0].eaten>=0){
                    for(auto& a:g.handful)if(a.food==0&&a.offcut.shape){
                        if(n%10==0&&n<180){
                            auto q=g.camera.project(a.offcut.center);
                            printf("End %d age %.3f x=%.3f y=%.3f (%.3f,%.3f)\n",n,a.age,a.offcut.center.x,a.offcut.center.y,q.x,q.y);
                        }
                    }
                }
            }
            break;
        }
        assert(trialStart(g,RoofDash,{}));q.start(g,RoofDash);
        if(kind==1||kind==2)g.rotateBody(1);
        if(kind==3)d.scenic=true;
        int window=0,prior=0,seen=0,split=0;
        int peak=0;float weight=0;
        for(int t=0;t<120*90&&!q.finished;++t){
            auto pad=d.input(g,RoofDash);pad.faceCamera=kind==2&&t<210;
            V point=O,end=O;int id=g.rubbleTarget(g.size*.728f*power(g.body).reach*(1.f+.113f*g.hotBite())+.037f,point,end,true);
            if(id>=0)++window;
            else if(window){printf("Air %d %d..%d (%d ticks)\n",kind,t-window,t-1,window);window=0;}
            for(auto& b:g.rubble){
                if(b.jaw&&b.age<=.0001f){
                    auto uv=g.camera.project(b.jaw->point);
                    printf("Jaw %d %d slot %d:%d at %.2f %.2f | %.3f %.3f | %zu+%zu\n",kind,t,b.site,b.piece,g.p.x,g.p.y,uv.x,uv.y,b.jaw->piece->triangles.size()/3,b.shape->triangles.size()/3);
                }
            }
            for(auto& b:g.spall)if(b.age<.0001f&&split++<10){
                auto q=g.camera.project(b.center);
                printf("Impact %d %d at %.3f %.3f\n",kind,t,q.x,q.y);
            }
            if(q.rival&&t%30==0){
                auto a=q.rival->sample(t);
                V uv=g.camera.project(a.foot+Z*(a.size*.54f));
                if(uv.x>.13&&uv.x<.87&&uv.y>.18&&uv.y<.74&&uv.z>0&&len(a.foot-g.p)>g.size*.9f&&seen++<12)
                    printf("Bird %d %d %.2f %.2f range %.2f\n",kind,t,uv.x,uv.y,uv.z);
            }
            if(t%4==0){
                Shot shot;g.drawRubble(shot);
                float sum=0;
                for(int i=0;i<4;i++)if(shot.dustLight[i]>0){
                    auto z=shot.settling[i];
                    V uv=g.camera.project(z.xyz);
                    if(uv.z>0&&uv.x>.055f&&uv.x<.945f&&uv.y>.125f&&uv.y<.93f)
                        sum+=shot.dustLight[i]*z.w*z.w/(uv.z*uv.z+.01f);
                }
                if(sum>weight){weight=sum;peak=t;}
            }
            q.tick(g,pad);g.cues.clear();
            if(prior!=q.stage(g)){prior=q.stage(g);printf("Gate %d %d %d\n",kind,t,prior);}
        }
        printf("Dust %d largest projected fan at %d (%.7f)\n",kind,peak,weight);
        printf("Finish %d %d %d\n",kind,q.ticks,q.finished);
    }
}
