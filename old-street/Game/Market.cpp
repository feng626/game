#include "Play.hpp"
namespace alley {
// When a stool comes apart the pieces keep their landing pose and become ordinary food.
void Game::shedWood(){
    joinery.fallen=int(food.size());
    for(int i=0;i<4;i++){
        int side=i&1?1:-1,j=i&2?1:-1;
        float yaw=side*(i*.76f+.26f);
        V foot=stoolCenter()+v(side*(.483+i*.125),.271f*j+.104,.035);
        V midpoint=foot+across(yaw)*(.1375f*side);
        food.push_back({midpoint,LegPiece,yaw,1});
        food.back().roll=side*1.546f;
    }
    for(int k:{-1,1})
        food.push_back({stoolCenter()+v(-k*.713,k*.351,.022),RailPiece,float(k)*1.234f,1});
}
void Game::spillMarket(int j,M root){
    // The top layer was part of the stand until the first impact. Change ownership once,
    // keeping its actual positions, and let it scatter away from the incoming bite.
    const auto& lot=scene->sites[j];
    bool oranges=lot.kind==K::Cart;
    int total=oranges?8:4;
    Random toss{uint32_t(1278103+j*275)};
    V away=unit(xy(town[j].pos-p));V side=crossp(away,Z);
    if(len2(away)<.001f){away=heading(yaw);side=across(yaw);}
    int placed=0;
    for(int k=0;k<total;k++){
        V a=oranges?scene->fruitTop[k]:v((k-1.5f)*.381f,0,1.18f);
        V point=pt(root,a);
        float scale=lot.scale*(oranges?1.507f:1.f);
        V launch=away*toss.rnd(.69,2.82)+side*toss.rnd(-2.94,2.94)+Z*toss.rnd(1.35,2.83);
        if(food.size()>=544)break;
        Food f{point-Z*(oranges?.11f:.188f)*lot.scale,oranges?CartOrange:FallenMelon,atan2f(launch.x,launch.y),scale};
        f.velocity=launch;f.rolling=true;f.thrown=true;
        food.push_back(f);placed++;
    }
    if(placed&&size<3.96f)emit(oranges?Sound::Fruit:Sound::Pop,.474,.817);
}
namespace {
void marketWalls(const Game& g,Food& f){
    // Only moving fruit reaches here. Query the static map at the fruit, not
    // the car: a player may have rounded the corner before the last bounce.
    const Scene& scene=*g.scene;
    bool melon=f.kind==FallenMelon;
    float r=(melon?.228f:foodR[f.kind])*f.size; // longest rolling profile
    float reach=r+.05f;
    for(int n=0;n<int(scene.zones.size());){
        const auto& zone=scene.zones[n++];
        const auto& b=zone.box;
        if(f.p.x<b.l.x-reach||f.p.x>b.h.x+reach||f.p.y<b.l.y-reach||f.p.y>b.h.y+reach){
            n=zone.next;continue;
        }
        for(int k=zone.first;k<zone.limit;k++){
            int j=scene.lots[k];
            const Site& s=scene.sites[j];
            if(s.kind!=K::Home&&s.kind!=K::Manor&&s.kind!=K::Tower)continue;
            if(!s.collision||g.gone(j)||g.fragmented(j))continue;
            const auto& wall=g.town[j];
            V delta=f.p-wall.pos;
            float bound=scene.envelope[j].planar+reach;
            if(len2(xy(delta))>bound*bound||delta.z>2*s.half.z||delta.z+2*r< -1.57f*s.scale)continue;
            // Same brick base as buildHouses. Resolve corners radially so
            // glancing fruit keeps travelling along the pavement.
            V right=across(wall.yaw),along=heading(wall.yaw);
            V local=v(dotp(delta,right),dotp(delta,along));
            V half=xy(s.half)+v(.027f,.0275f)*s.scale;
            V gap=local-simd_clamp(local,-half,half);
            float d2=len2(gap);
            if(d2>=r*r)continue;
            float d;
            V normal;
            if(d2<1.e-12f){
                // A squeeze can put the centre on or behind the face.
                // Use signed depth to the nearest exposed side.
                V depth=half-simd_abs(local);
                int axis=depth.x<depth.y?0:1;
                d=-depth[axis];
                normal=(axis?along:right)*copysignf(1.f,local[axis]);
            }else{
                d=sqrtf(d2);
                normal=(right*gap.x+along*gap.y)/d;
            }
            f.p+=normal*(r-d+.0002f);
            float in=dotp(normal,f.velocity);
            if(in<0)f.velocity-=normal*(in*(melon?1.37f:1.49f));
        }
    }
}
}
void Game::rollMarket(Food& f,float dt){
    if(!f.rolling)return;
    bool melon=f.kind==FallenMelon;
    if(f.thrown)f.velocity.z-=dt*9.81f;
    else{
        f.velocity.y+=dt*1.1f;
        f.velocity.xy*=expf(-2.21f*dt);
    }
    f.p+=f.velocity*dt;
    marketWalls(*this,f);
    float z=ground(f.p.y)+.003f;
    if(f.p.z<=z||!f.thrown){
        f.p.z=z;
        if(f.thrown){
            float speed=std::abs(f.velocity.z);
            float pan=clamp(dotp(across(viewYaw),f.p-p)/std::max(.6f,size),-.92f,.92f);
            if(speed>2.2f)emit(melon?Sound::Drop:Sound::Fruit,.163f,(melon?.864f:1.31f)+f.angle*.044f,pan);
            f.velocity.z=speed*(melon?.332f:.528f);
            f.velocity.xy*=.744f;
            if(f.velocity.z<.39f){f.thrown=false;f.velocity.z=0;}
        }else if(len(xy(f.velocity))<.56f){f.velocity=O;f.rolling=false;}
    }
    float speed=len(xy(f.velocity));if(speed>.076f)f.angle=atan2f(f.velocity.x,f.velocity.y);
    f.roll=wrap(f.roll-speed*dt/(foodR[f.kind]*f.size));
}
// A melon ploughs into the loose oranges on the ground. Resolve only the
// local spill, ordered by the leading x face and then by persistent food ID.
// Both participants keep their original lifetime and pickup value.
void Game::fruitContacts(){
    struct Sphere { float left,radius;Food* f; };
    std::array<Sphere,64> row;
    size_t n=0;
    for(auto& f:food){
        if(f.kind<CartOrange||f.eaten>=0||len2(xy(f.p-p))>169.f)continue;
        float radius=(f.kind==FallenMelon?.199f:foodR[f.kind])*f.size;
        row[n++]={f.p.x-radius,radius,&f};
        if(n==row.size())break;
    }
    if(n<2)return;
    std::sort(row.begin(),row.begin()+n,[](auto a,auto b){
        return a.left!=b.left?a.left<b.left:a.f<b.f;
    });
    float hardest=1.34f;
    V contact=O;
    bool ripe=false;
    for(size_t i=0;i+1<n;i++){
        Food& a=*row[i].f;
        float ra=row[i].radius;
        for(size_t j=i+1;j<n&&row[j].left<a.p.x+ra;j++){
            Food& b=*row[j].f;
            if(!a.rolling&&!b.rolling)continue;
            float rb=row[j].radius,limit=ra+rb;
            V arm=xy(b.p-a.p);
            float vertical=b.p.z+rb-(a.p.z+ra);
            float reach2=limit*limit-vertical*vertical;
            if(reach2<=.129f*limit*limit||len2(arm)>=reach2)continue;
            float distance=len(arm);
            V normal=distance>.0001f?arm/distance:X;
            float approachSpeed=dotp(a.velocity-b.velocity,normal);
            // A vertical landing can have zero closing speed in XY. Separate
            // the skins even then, without waking a resting fruit or adding energy.
            bool impact=approachSpeed>.027f;
            float overlap=sqrtf(reach2)-distance;
            if(!impact&&overlap<.0005f)continue;
            float ma=ra*ra*ra,mb=rb*rb*rb;
            float weight=mb/(ma+mb);
            bool melon=a.kind==FallenMelon||b.kind==FallenMelon;
            float impulse=impact?approachSpeed*(melon?1.38f:1.512f):0.f;
            if(impact)overlap=std::min(overlap,.63f*limit);
            else{
                // A passive correction cannot push either centre by more
                // than its own radius, including a concentric pair.
                float share=std::min(ra,std::max(overlap-rb,weight*overlap));
                weight=share/overlap;
            }
            auto move=[&](Food& item,float sign){
                item.p+=normal*(overlap*sign);
                if(impact){
                    item.velocity+=normal*(impulse*sign);
                    item.rolling=true;
                }
                marketWalls(*this,item);
                float floorZ=ground(item.p.y)+.003f;
                item.p.z=item.thrown?std::max(item.p.z,floorZ):floorZ;
                if(len2(xy(item.velocity))>.007f)item.angle=atan2f(item.velocity.x,item.velocity.y);
            };
            move(a,-weight);move(b,1.f-weight);
            if(approachSpeed>hardest){
                contact=a.p+normal*ra;hardest=approachSpeed;ripe=melon;
            }
        }
    }
    if(hardest>1.34f)
        emit(ripe?Sound::Drop:Sound::Fruit,clamp(hardest*.043f,.074f,.219f),
             ripe?.885f:1.317f,earPan(contact));
}
}
