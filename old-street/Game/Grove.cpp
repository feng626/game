#include "Play.hpp"
#include "Grove.hpp"
namespace alley {
using namespace grove;
void Scene::citrusGrove(){
    // Leave all old lot IDs stable. Sixteen blocks reappear on the southern lane.
    // Previously eaten ones remain eaten when a player brings an older save.
    for(int i=0;i<legacyTown;i++){
        auto& s=sites[i];V p=s.base;
        if(p.x> -11.85f||p.x< -54.48f||p.y>16.54f||p.y< -30.96f||s.group>=0||s.moving())continue;
        float x[]={-16.54,-25.72,-34.9,-49.64},y[]={11.83,1.70,-13.45,-23.58};
        int col=0,row=0;
        for(int n=1;n<4;n++){
            if(fabsf(p.x-x[n])<fabsf(p.x-x[col]))col=n;
            if(fabsf(p.y-y[n])<fabsf(p.y-y[row]))row=n;
        }
        float lane=-135.f+(4*col+row)*18.f;
        s.base=road(lane+p.x-x[col],-91.85f+p.y-y[row],p.z-ground(p.y));
        replanted.push_back(i);
    }
    Random seed{927341};
    auto grow=[&](K k,V p,float a=0,float z=1,Route route=Route::Fixed,float lift=0){
        if(k==K::Mandarin)route=Route::Roll;
        int j=put(k,p.x,p.y,a,z,route,0,lift);
        if(k==K::TeaRow)sites[j].collision=true;
        return j;
    };
    for(int i=0;i<3;i++)sluices[i]=grow(K::Pinwheel,gate[i],i==2?0:(i==0?-1:1)*.628f);
    grow(K::BucketWheel,hub);
    grow(K::Peafowl,hub,0,1,Route::Float);
    grow(K::Harvester,hub,0,1,Route::Harvest);
    grow(K::Honeybee,v(-12,21.1f),-pi/2,1,Route::Pollen,.231f);
    grow(K::Honeybee,v(-25,14.8f),-.87,1,Route::Pollen,.231f);
    grow(K::Honeybee,v(-44,-14.8f),.7,1,Route::Pollen,.231f);
    // A real hedge. Each section has its own oriented collider and cross section.
    auto row=[&](V from,V to,int count){
        V d=(to-from)/float(count);
        float angle=atan2f(-d.y,d.x);
        for(int n=0;n<count;n++)grow(K::TeaRow,from+d*(n+.5f),angle,seed.rnd(.978f,1.027f)*len(d)/1.50f);
    };
    for(float s:{-1.f,1.f}){
        auto pt=[&](float x,float y){return hub+v(s*x,y);};
        row(pt(3.7,20.1),pt(17.21,20.1),9);
        row(pt(17.24,19.5),pt(17.24,13.47),4);
        row(pt(6.48,16.33),pt(13.9,16.33),5);
        row(pt(6.51,15.53),pt(6.51,9.44),4);
        row(pt(6.46,6.48),pt(9.5,6.48),2);
        row(pt(10.78,5.5),pt(16.74,5.5),4);
        row(pt(16.78,4.69),pt(16.78,-2.83),5);
        row(pt(10.7,-2.57),pt(13.77,-2.57),2);
        row(pt(3.98,-5.36),pt(11.38,-5.36),5);
        row(pt(4.11,-6),pt(4.11,-13.5),5);
        row(pt(14.8,-8.28),pt(14.8,-15.83),5);
        row(pt(14.86,-16.38),pt(8.9,-16.38),4);
        row(pt(8.83,-11.67),pt(8.83,-15.72),3);
        row(pt(1.9,-21.61),pt(16.83,-21.61),10);
        for(int i=0;i<7;i++){
            V p=pt(18.89,16.5f-i*6.15f);
            grow(K::OrangeTree,p,seed.rnd(-pi,pi),seed.rnd(.86f,1.15f));
            grow(K::Toadstool,p+v(-1.03*s,-1.524),seed.rnd(-pi,pi),seed.rnd(.84f,1.07f));
        }
        for(V t:{pt(8.4,18.24),pt(15.3,18.32),pt(11.43,1.277),pt(5.62,-18.81),pt(10.31,-18.82),pt(11.76,-8.89)}){
            grow(K::OrangeTree,t,seed.rnd(-pi,pi),seed.rnd(.9f,1.12f));
            grow(K::Mandarin,t+v(-.986*s,.78),seed.rnd(-pi,pi),.91);
        }
        for(V t:{pt(15.13,12.12),pt(14.1,7.26),pt(6.13,-7.26),pt(7.31,-18.79)}){
            grow(K::Honeybox,t,-s*.79f);
            grow(K::Toadstool,t+v(1.19*s,.47),-s,seed.rnd(.78f,1.14f));
        }
        grow(K::Scarecrow,pt(4.81,14.46),-.79*s);
        grow(K::Scarecrow,pt(6.47,-12.47),-s*1.59);
        for(V q:{pt(7.91,12.21),pt(4.73,4.49),pt(10.48,-14.01),pt(1.63,-17)})
            grow(K::Sprinkler,q,-1.1*s);
        for(int k=0;k<6;k++)grow(K::Mandarin,pt(1.63f+s*1.09f*sinf(k*2.1f),20.47f-k*2.585f),seed.rnd(-pi,pi),seed.rnd(.719f,1.15f));
        for(int k=0;k<9;k++)grow(K::Mandarin,pt(seed.rnd(1.1f,2.8f),-5.83-k*1.53f),seed.rnd(-pi,pi),seed.rnd(.72,1.1f));
    }
    for(int k=0;k<11;k++)grow(K::Mandarin,v(-10.73f-1.989f*k,20.2f+1.28f*sinf(k*.431f)),seed.rnd(-.92,.92),seed.rnd(.68,.944));
    groveLand();
}
void Game::driveGarden(int j,float clock,float dt){
    auto& a=town[j];auto& s=scene->sites[j];
    if(dt>0&&time-a.hit<1.26f)return;
    V q=s.base;float yaw=s.yaw;
    if(s.route==Route::Roll){
        float a=1.82f*clock+.433f*j;
        // Short, reversible rolls. A bitten, scattered fruit continues from its actual hit.
        q+=heading(yaw)*(.336f*sinf(a)+.089f*sinf(a*2.0f+.43f))*s.scale;
        q.z=ground(q.y)+.006f;
    }else if(s.route==Route::Pollen){
        float b=clock*.91f+.813f*j;
        q+=v(2.62f*cosf(b),1.053f*sinf(b*2),0);
        q.z=ground(q.y)+.247f+.183f*sinf(clock*3.81f+j);
        yaw=atan2f(-2.62f*sinf(b),2.106f*cosf(b*2));
    }else if(s.route==Route::Harvest){
        float t=clock*.216f+.241f;
        q=carriage(t);V n=carriage(t+.017f)-q;
        yaw=atan2f(n.x,n.y);q.z=ground(q.y);
    }else if(s.route==Route::Float){
        int wheel=scene->rideID[int(Body::BucketWheel)];
        if(!gone(wheel))return;
        float age=std::max(0.f,time-town[wheel].eaten),t=age*.577f+.82f;
        q=mix(hub,mast(t),smooth(-.04f,1.79f,age));
        V n=mast(t+.05f)-mast(t);
        yaw=atan2f(n.x,n.y);q.z=ground(q.y)+.231f+.228f*sinf(age*3.78f);
    }
    float k=dt==0||a.hit<0?1.f:1-expf(-3.38f*dt);
    a.pos=mix(a.pos,q,k);a.yaw=follow(a.yaw,yaw,13,dt);
    if(dt==0)a.yaw=yaw;
}
int nearestSluice(const Game& game){
    float dist=1e6f;int best=-1;
    for(int i:game.scene->sluices)if(!game.gone(i)){
        float d=len2(xy(game.town[i].pos-game.p));if(d<dist){dist=d;best=i;}
    }
    return best;
}
const char* Game::gardenTitle()const{
    if(lengthGoal()<1.16f)return "吃蜜橘，长到 1.16 米";
    if(irrigation()<3)return "咬开风车闸";
    if(lengthGoal()<2.96f)return "咬穿茶篱，长到 2.96 米";
    if(!has(Body::BucketWheel))return "吞下大筒车";
    return "追上百花孔雀";
}
int Game::gardenGuide()const{
    if(irrigation()<3&&lengthGoal()>=1.16f)return nearestSluice(*this);
    if(has(Body::BucketWheel))return scene->rideID[int(Body::Peafowl)];
    if(lengthGoal()>=2.96f)return scene->rideID[int(Body::BucketWheel)];
    int best=-1;float d=1.e9f;
    // The last two oranges outside can be closer than the first pair
    // inside the arch. While entering, favour visible fruit on this lane.
    const V arch=scene->canopySign>=0?scene->sites[scene->canopySign].base:O;
    const V face=heading(viewYaw);
    const bool entering=scene->canopySign>=0&&lengthGoal()<1.16f&&
        fabsf(p.x-arch.x)<3.1f&&p.y>arch.y-1.67f&&p.y<arch.y+2.14f&&face.y<-.24f;
    int lane=-1;float cost=1.e9f;
    for(int j=clockLayout;j<int(town.size());j++)if(available(j)){
        const auto& s=scene->sites[j];float q=len2(xy(town[j].pos-p))*(has(goods(s.kind).form)?1.f:.38f);
        if(q<d){best=j;d=q;}
        if(entering&&s.kind==K::Mandarin){
            const V delta=xy(town[j].pos-p);
            float ahead=dotp(face,delta);
            if(delta.y<-.08f&&fabsf(town[j].pos.x-arch.x)<3.05f&&
               ahead>0.f&&ahead*ahead>.12f*len2(delta)&&len2(delta)<44.f&&q<cost){
                lane=j;cost=q;
            }
        }
    }
    return lane>=0?lane:best;
}
Badge Game::gardenGoal()const{
    int best=gardenGuide();
    return best<0?Badge{road(-31.9,19.11,.66),"橘园入口",true}:beacon(best);
}
void Game::visitGarden(float dt){
    if(vine.welcome<0&&size<2.76f&&p.y>17.77f&&p.y<24.72f&&!orchardRun){
        vine.welcome=time;
        if(manualGoal<0)notify("左边蜜蜂去橘园，直走逛集市",2.9f);
    }
    if(amongTrees()&&!has(Body::Peafowl)&&manualGoal<0&&size<9.6f){
        if(vine.entered<0||time-vine.reminder>14.4f){
            if(vine.entered<0)notify("山坡橘园   ·   咬开风车闸，给果树浇水",3.08f);
            vine.reminder=time;vine.follow=true;
        }
        if(vine.entered<0)vine.entered=time;
    }else if(!orchardRun&&(p.x> -9.91f||p.x< -59||p.y>21.4f||p.y< -34.6f))vine.follow=false;
    if(!amongTrees()&&len2(xy(p-hub))>2304)return;
    if(body==Body::Honeybee&&len(velocity)>.31f&&time-vine.buzz>.108f){
        vine.buzz=time;spray(p-heading(yaw)*size*.32f+Z*size*.34f,Z,Glint,1,.86f);
    }
    for(int i=0;i<3;i++){
        int j=scene->sluices[i];if(!gone(j))continue;
        float since=time-town[j].eaten;
        if(since<1.79f&&since-dt<1.62f&&since>=1.62f){
            emit(Sound::Axle,.63f,.894f+.108f*i);
            spray(hub+Z*.43f,Z,Glint,24,1.77);
        }
    }
}
void Game::water(int j){
    auto& a=town[j];auto& s=scene->sites[j];auto k=s.kind;
    if(k==K::Honeybee&&size<4)emit(Sound::Bee,.53f,1.f);
    if(k==K::TeaRow){
        if(size<7.f)emit(Sound::Shear,.57f,.814f+.069f*(j%5));
        if(debris.size()<148)spray(a.pos+Z*.53f,unit(xy(a.pos-p))+Z*.6f,LeafBit,8,1.26f);
        return;
    }
    if(k==K::OrangeTree){
        M spot=lotRoot(j)*scale(propSize(Body::OrangeTree));
        for(int n=0;n<9&&food.size()<544;n++){
            V fruit=pt(spot,tangerine(n));
            float ang=tau*n/9.f;
            Food f{fruit-Z*.11f,CartOrange,ang,1.78f*s.scale};
            f.velocity=unit(xy(fruit-a.pos))*(1.19f+.21f*(n%5))+Z*(.74f+.33f*(n%4));
            f.rolling=f.thrown=true;food.push_back(f);
        }
        if(size<6)emit(Sound::FruitDrop,.77f,1.02);
        return;
    }
    if(k==K::Pinwheel){
        charge=1.f;vine.mist=time;
        emit(Sound::Chime,.69f,.74f+irrigation()*.214f);
        emit(Sound::Sluice,.68f,1.04f+.083f*irrigation());
        spray(a.pos+Z*.46f,Z,Glint,24,1.57f);
        if(!has(Body::Coach)||orchardRun){
            notify(irrigation()==1?"第一道水流来了  ·  还剩两道闸":irrigation()==2?"听，水车动了  ·  最后一道闸":"三道水流汇齐  ·  大筒车可以吃了",2.52f);
        }
    }
    if(k==K::BucketWheel){
        charge=1.f;
        emit(Sound::Gong,.57f,1.19f);emit(Sound::Splash,.67f,.854f);
        if(size<10)notify("花车出来了！追上百花孔雀",2.86f);
        spray(hub+Z*1.83,Z,LeafBit,62,2.36f);
    }
    if(k==K::Peafowl){
        charge=1.f;vine.follow=false;
        emit(Sound::Chime,.64f,1.62f);emit(Sound::Wing,.71f,1.02f);
        if(lineOpen())notify("筒车旁的运果筐到了，按空格搭去集市",3.21f);
        else if(size<10)notify("百花盛开   ·   按 B 张开翅膀",2.81f);
        spray(a.pos+Z*1.49f,Z,Glint,55,2.41f);
    }
}
}
