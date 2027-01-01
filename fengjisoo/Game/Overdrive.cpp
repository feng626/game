#include "Play.hpp"
namespace alley {

void Scene::recoilArt(){
    // The spring leaf has a short return under its rim. Keep the root in
    // the tray, and carry the lightning on the same plane as the red face.
    tongue=model([&]{
        const Mat face(0xc64532,BoltPaint,.18f,.56f,.16f),edge(0xb67339,BrightMetal,.26f,.51f,.56f),
                  back(0x5d231e),ink(0xffc16b,BoltPaint,.16f,.56f,.08f);
        struct Station { float y,w,roll; };
        const Station profile[]={
            {-.056f,.014f,0},{-.024f,.017f,-.00019f},{.013f,.021f,0},{.047f,.023f,0},
            {.065f,.022f,0},{.079f,.020f,.00021f},{.086f,.017f,.00019f},
            {.089f,.014f,-.00008f},{.091f,.009f,-.00068f}
        };
        constexpr float slope=.016f;
        auto plane=[](float y){return .03364f+slope*y;};
        auto section=[&](Station s){
            float z=plane(s.y)+s.roll;
            auto p=[&](float x,float dz){return v(x,s.y,z-dz);};
            return std::array<V,6>{p(-s.w+.0014f,0),p(s.w-.0014f,0),
                p(s.w,.00068f),p(s.w-.0013f,.0027f),p(-s.w+.0013f,.0027f),p(-s.w,.00068f)};
        };
        auto row=section(profile[0]);
        for(size_t i=1;i<std::size(profile);++i){
            auto next=section(profile[i]);
            for(int j=0;j<6;j++){
                int k=(j+1)%6;
                quad(row[j],row[k],next[k],next[j],j==0?face:(j==1||j==5?edge:back));
            }
            row=next;
        }
        for(int j=1;j<5;j++)tri(row[0],row[j],row[j+1],back);
        for(int k:{-1,1})bolts(v(k*.009f,-.024f,.03285f),.0026f,edge);
        streak(v(0,.039f,plane(.039f)+.0002f),(Y+Z*slope)*.047f,-X*.037f,ink);
    });
    for(int i=0;i<2;i++)sparkle[i]=model([&]{
        Mat light(i?0x71e8d4:0xffae41,Glow,.23f,.86f);
        rod(-Z*.5f,Z*.5f,1,light,5,.63f,true);
    });
}
void Game::spinUp(float dt){
    float hot=hotBite();
    auto& motor=flywheel;
    if(hot>0&&(earlyPower()||isBus()))charge=std::min(1.f,charge+hot*dt*.093f);
    if(hot<=0||relaxed){motor.count=0;return;}
    if(time-motor.sampled<.022f)return;
    motor.sampled=time;
    V tail=p-heading(yaw)*size*.266f+Z*(size*(.149f+.023f*cosf(time*12.49f)));
    auto record=[&](auto& points,V q){
        for(int i=motor.count-1;i>=0;i--)if(i+1<Flywheel::slots)points[i+1]=points[i];
        points[0]=q;
    };
    float width=(body==Body::Case?.237f:body==Body::Workshop?.344f:.266f)*size;
    record(motor.left,tail-across(yaw)*width);record(motor.right,tail+across(yaw)*width);
    motor.count=std::min(motor.count+1,Flywheel::slots);
}
void Game::drawSparks(Shot& out)const{
    if(relaxed||flywheel.count<2||hotBite()<.03f)return;
    float weight=hotBite()*.0145f*size;
    auto ribbon=[&](const auto& history){
        for(int i=1;i<flywheel.count;i++){
            float u=float(i)/Flywheel::slots;
            V a=history[i-1],b=history[i];
            float l=len(b-a);
            if(l<.001f*size||l>size*.527f)continue;
            float r=weight*(1-u)*(1-u)*smooth(.0f,.033f,l/size);
            if(r<.00067f*size)continue;
            out.moving.add(scene->sparkle[docks.dusk>.54f],along(a,b)*scale(v(r,r,l*1.21f)));
        }
    };
    ribbon(flywheel.left);ribbon(flywheel.right);
}
}
