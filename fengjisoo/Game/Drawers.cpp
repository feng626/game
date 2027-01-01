#include "Play.hpp"
#include <cassert>

namespace alley {
namespace {
M slide(int index,float t){
    float pull=0;
    if(t>=0){
        float j=std::max(.0f,t-.22f);
        pull=smooth(0,.235f,t)*(1-smooth(.72f,1.36f,t));
        pull+=.088f*expf(-6.51f*j)*sinf(24.f*j);
    }
    float tilt=.249f*smooth(.13f,.265f,t)*(1-smooth(.48f,.85f,t));
    return bin::cabinet()*trans(v((index-1)*.436f,-.337f-.239f*pull,.134f-.057f*pull))*rx(tilt);
}
float scaleOf(int i,int j){return j==0?1.84f:.863f+.129f*((i+j)%3);}
const V pullPin=v(0,.024,-.036);
// Each resting drawer is the joined range of the two adjacent models below.
constexpr int drawerBox(int closed){return closed-2;}
constexpr int drawerPull(int closed){return closed-1;}
}
void Scene::drawerArt(){
    Mat almond=wood(0xbe854b,.346f),patina=steel(0x7e6a50,.54f),brz=brass(0xedbd68),liner=Mat(0x45251a,Straw,.3,.89);
    Mat ivory(0xffe4a1,Glaze,.18f,.34f,.14f),iron=steel(0x49362c,.59f);
    Random rng{321754};
    for(int i=0;i<bin::total;i++){
        int color=bin::colours[i];
        int box=model([&]{
            auto enamel=Mat(0x275553,WornSteel,.48,.54,.25).edge(.34).pan(.372f*i,.745f*i);
            block(v(0,.131,-.055),v(.41,.281,.014),almond,.002);
            block(v(0,.125,-.048),v(.39,.253,.003),liner);
            block(v(0,.269,.0),v(.41,.014,.117),almond,.002);
            for(int x:{-1,1}){
                block(v(x*.198,.136,.001),v(.012,.259,.115),almond.rotUV(),.002);
                block(v(x*.198,.136,.059),v(.013,.26,.003),patina);
                block(v(x*.207,.138,-.009),v(.007,.259,.021),patina,.002);
            }
            // The first marble is visible in the dark mouth from floor level.
            // Keep the low lip clear all the way to the right-hand runner:
            // the launch carries the ball sideways as well as forwards.
            block(v(0,-.009,-.062),v(.425,.033,.028),enamel,.002);
            block(v(0,-.026,-.051),v(.349,.006,.005),brz);
            for(int x:{-1,1}){
                block(v(x*.20575,0,.01),v(.0135,.018,.132),enamel,.002);
                V p=v(x*.191,-.025,-.062);
                rod(p,p-Y*.004,.006,patina,8,-1,true);
                block(p-Y*.004,v(.008,.0008,.002),iron);
                V pin=pullPin+X*(x*.128f);
                block(pin,v(.025,.026,.029),iron,.002);
                rod(pin-X*.018f,pin+X*.018f,.012,brz,10,-1,true);
                for(int k=0;k<9;k++){
                    V a=v(x*rng.rnd(.016,.176),-.02596,rng.rnd(-.073,-.061));
                    tri(a,a+X*.006,a+v(.002,0,rng.rnd(.003,.008)),patina,-Y);
                }
            }
        });
        int pull=model([&]{
            // The enamel grip sits exactly on the original bite anchor.
            V grip=v(0,-.064,.032);
            rod(grip-X*.105f,grip+X*.105f,.0178,lacquer(color),14,-1,true);
            for(int x:{-1,1}){
                V axis=X*x;
                rod(pullPin+axis*.128f,grip+axis*.099f,.0128,brz,10);
                rod(grip+axis*.074f,grip+axis*.11f,.0205,brz,12,-1,true);
            }
            // Keep the one, two or three marks readable without colour.
            for(int n=0;n<=i;n++){
                V tick=grip+X*((n-i*.5f)*.028f);
                rod(tick-X*.004f,tick+X*.004f,.0186,ivory,14);
            }
        });
        trays[i]=joined(box,pull);
        assert(drawerBox(trays[i])==box&&drawerPull(trays[i])==pull);
        stars[i]=model([&]{
            V a=Z*.018f;
            ball(a,.018,Mat(color,Glaze,.18,.135,.19),20,12);
            for(float k:{-1.f,1.f}){
                ring(a,unit(v(.48*k,1,.21)),.01782,.00058,brz,20,4);
                // A glass star follows the curve instead of sinking into the
                // sphere at its centre. Both faces take the actual room light.
                auto point=[&](int j){
                    float angle=j*tau/10,r=j%2?.0046f:.0098f;
                    return a+v(k*r*sinf(angle),k*(j%2?.0182f:.01594f),r*cosf(angle));
                };
                for(int j=0;j<10;j++)
                    tri(a+Y*(k*.01886f),point(j),point(j+1),ivory,Y*k);
            }
        });
    }
}
void Game::drawKit(Shot& out)const{
    if(brokenShop()||gone(scene->chestID)||fragmented(scene->chestID)||len2(p)>314.f)return;
    for(int i=0;i<bin::total;i++){
        float t=kit.opened[i]<0?-1.f:time-kit.opened[i];
        bool empty=kit.start[i]>=0;
        M local=slide(i,t);
        int tray=scene->trays[i];
        if(t<=0)out.moving.add(tray,local);
        else{
            // The latch swings clear, recoils on release and hangs down
            // after the tray retracts. Time alone never marks it empty.
            float spent=empty?smooth(.54f,1.08f,t):0.f;
            float flick=empty&&!relaxed?smooth(.23f,.276f,t)*(1-smooth(.276f,.403f,t)):0.f;
            float angle=.49f*smooth(0,.172f,t)+.075f*flick+.12f*spent;
            M swing=trans(pullPin)*rx(angle)*trans(-pullPin);
            float shade=1.f-.35f*spent;
            out.moving.add(drawerBox(tray),local);
            out.moving.add(drawerPull(tray),local*swing,V4{shade,shade,shade,1});
        }
        if(!empty){
            // Draw the actual first piece through the slot. Ease its foot to
            // tickKit's release height before the normal food draw takes over.
            V foot=pt(local,bin::seat(0));
            foot.z=mix(foot.z,std::max(.065f,foot.z),smooth(.161f,.23f,t));
            out.moving.add(scene->stars[i],trans(foot)*scale(scaleOf(i,0)));
            if(t>=0)for(int j=1;j<bin::items;j++)
                out.moving.add(scene->pickups[bin::item(i,j)],local*trans(bin::seat(j))*scale(scaleOf(i,j)));
        }
    }
    if(magnetic()){
        float r=size*.68f;
        for(int j=0;j<12;j++){
            float a=time*5.1f+j*tau/12;
            V pos=p+heading(a)*r+Z*(.078f+.047f*sinf(2.17f*a+time));
            out.moving.add(scene->fx[Glint],trans(pos)*rz(-a)*scale(.3f+.272f*(j%3)));
        }
    }
}
bool Game::pullDrawer(float reach,bool pound){
    if(!atShop()||big()||gone(scene->chestID)||fragmented(scene->chestID)||p.x>-.719f||p.y< -2.58f||p.y>-.99f||p.z>.38f)return false;
    int chosen=-1;float cost=1e6;
    for(int i=0;i<bin::total;i++){
        if(kit.opened[i]>=0)continue;
        V q=pt(bin::cabinet(),bin::handle(i));
        V rel=xy(q-p);
        float d=len(rel);
        if(d>reach+.136f)continue;
        float score=d*(1.02f-.373f*dotp(heading(yaw),unit(rel)));
        if(score<cost){cost=score;chosen=i;}
    }
    if(chosen<0)return false;
    V q=pt(bin::cabinet(),bin::handle(chosen));
    kit.opened[chosen]=time;
    if(pound)for(int i=0;i<bin::total;i++)if(kit.opened[i]<0)kit.opened[i]=time+std::abs(i-chosen)*.136f;
    lockAngle=atan2f(q.x-p.x,q.y-p.y);safeTurn=.189f;
    biting=0;bites++;impact=.5f;
    if(firstBite<0)firstBite=time;
    emit(Sound::Drawer,.729f,1.028f,earPan(q));emit(Sound::Spring,.258f,.81f+.119f*chosen,earPan(q));
    spray(q,unit(p-q),Pin,6,.641);
    return true;
}
void Game::tickKit(float dt){
    if(brokenShop()||gone(scene->chestID))return;
    for(int i=0;i<bin::total;i++){
        if(kit.opened[i]<0){
            if(atShop()&&!big()&&time-kit.hint>9.36f&&hintTime<=0&&len(pt(bin::cabinet(),bin::handle(i))-p)<.54f){
                if(!toyHunt)notify("咬住彩色拉手，里面有东西",1.69f);
                kit.hint=time;
            }
            continue;
        }
        float age=time-kit.opened[i];
        if(age<.23f||kit.start[i]>=0||food.size()+bin::items>=760)continue;
        M frame=slide(i,.23f);
        kit.start[i]=int(food.size());
        Random r{84413u+uint32_t(i)};
        for(int j=0;j<bin::items;j++){
            V q=pt(frame,bin::seat(j));
            q.z=std::max(.065f,q.z);
            auto kind=bin::item(i,j);
            Food f{q,kind,r.rnd(-pi,pi),scaleOf(i,j)};
            f.thrown=f.rolling=true;
            // The deep centre groove releases one glass bead straight down the
            // runner. Loose parts fan out. Both leave along the actual new face.
            V kick=v(r.rnd(.093f,.68f),r.rnd(-1.33f,-.713f),r.rnd(.619f,1.33f));
            if(j==0)kick=v(.117f*(i-1),kick.y*.58f,kick.z*.77f);
            else if(bin::seat(j).x<0)kick.x=-kick.x;
            f.velocity=vec(bin::cabinet(),kick);
            food.push_back(f);
        }
        emit(Sound::Marbles,.514f,.949f+.096f*i,earPan(pt(frame)));
    }
    if(!magnetic()||onGallery())return;
    // The magnet attracts only loose pieces from this room. A drawer cannot
    // pull a key through the grille, or empty a distant market stall.
    float span=body==Body::Radio?1.56f:std::min(1.22f,.53f+size);
    for(auto& f:food){
        if(f.kind>Key||!canEat(f)||(p.y<sillY)!=(f.p.y<sillY)||f.p.y>=0)continue;
        V delta=mouth()-f.p;
        float d=len(delta);
        if(d>span||kit.gem(int(&f-food.data()))>=0)continue;
        if(d<.067f+radius()*.36f){swallow(f);continue;}
        float pull=clamp(1-d/span);
        f.thrown=true;f.rolling=true;
        f.velocity=mix(f.velocity,unit(delta)*(1.442f+1.584f*pull)+Z*.739f,clamp(dt*(6.18f+13.76f*pull)));
    }
}
void Game::polish(int n){
    int i=kit.gem(n);
    if(i<0)return;
    int count=0;
    for(int k:kit.start)if(k>=0&&food[k].eaten>=0)count++;
    pickup=i==0?"红星弹珠":i==1?"海蓝弹珠":"琥珀弹珠";
    kit.magnet=std::max(time,kit.magnet)+(count==3?7.f:3.91f);
    emit(Sound::LightBell,.54f,1.066f+.109f*i);
    notify(count==3?"三色珠集齐，跳起再下砸试试":"磁力弹珠，靠近就能吸走零件",2.22);
    if(count==3){
        yard.force=std::max(8.f,yard.force);charge=1;
        spray(mouth(),Z,Glint,21,1.16f);
    }
}
}
