#include "Play.hpp"
#include "Snapshot.hpp"
#include "Geometry.hpp"
#include <string_view>
#include <cassert>
#include <cstdio>
using namespace alley;
using namespace geometry;

static bool old=false;
constexpr V pixels={1152,648,1};
static void tick(Game& g,Input in={.y=1,.bite=true}){g.step(in);g.cues.clear();}
static void saved(const Game& g){
    auto bytes=snapshot(g);
    Game copy(*g.scene);
    assert(resume(copy,bytes)&&snapshot(copy)==bytes);
}
static uint64_t hash(const Game& g){
    uint64_t result=14695981039346656037ull;
    for(auto c:snapshot(g))result=(result^uint8_t(c))*1099511628211ull;
    return result;
}
static bool isCitrus(int kind){return kind==Tangerine||kind==BigOrange;}
// Triangle hit in local metres. Ignore coplanar and upward rays.
static float under(const Part& deck,V p){
    float best=-100;
    for(auto& t:deck.faces){
        V n=crossp(t.b-t.a,t.c-t.a);
        if(fabsf(n.z)<1.e-10f)continue;
        V q=p;q.z=p.z+dotp(t.a-p,n)/n.z;
        if(q.z>p.z+.015f||q.z<best)continue;
        auto ok=[&](V a,V b){return crossp(b-a,q-a).z/n.z>=-1.e-5f;};
        if(ok(t.a,t.b)&&ok(t.b,t.c)&&ok(t.c,t.a))best=q.z;
    }
    return best;
}
static bool clear(V eye,V goal,const std::vector<Part>& group){
    Bounds ray;ray.add(eye);ray.add(goal);
    for(auto& item:group)if(overlaps(ray,item.box))for(auto& t:item.faces)
        if(through(eye,goal,t))return false;
    return true;
}
struct Report {
    int count=0,collisions=0,seen=0,air=0,loose=0;
    float low=10,high=-10,height=0;
    int extent=-1;
};
static Report sample(const Game& g,int side,bool verbose,bool checkEye){
    const Scene& s=*g.scene;auto& b=g.baskets[side];assert(b.hp>0);
    Shot sh;g.drawBaskets(sh);
    M base=pose(O);
    std::vector<Part> other;
    std::vector<Draw> fruit;
    std::vector<int> index;
    for(int i=0;i<15;i++)if(!b.removed(i+12))index.push_back(i);
    for(auto& d:sh.moving){
        if(pt(d.transform).x*b.side<0)continue;
        if(d.mesh==s.hamper)base=d.transform;
        else if(d.mesh==s.pickups[Tangerine]||d.mesh==s.pickups[BigOrange])fruit.push_back(d);

    }
    assert(fruit.size()==index.size());
    if(checkEye){
        Shot full;g.compose(full);
        for(auto& d:full.moving)
            if(d.mesh==s.hamper||d.mesh==s.hoop[0]||d.mesh==s.hoop[1]||d.mesh==s.basketLabel||
               d.mesh==s.pickups[Tangerine]||d.mesh==s.pickups[BigOrange]||d.mesh==s.pickups[Tin]){
                V center=pt(d.transform);
                if(len2(center-b.base())<6.25f)other.emplace_back(s,d.mesh,d.transform);
            }
        Shot player;g.drawPlayer(player);
        for(auto& d:player.moving)other.emplace_back(s,d.mesh,d.transform);
    }
    M inv=simd_inverse(base);
    Part deck(s,s.hamper,pose(O));
    Report r;
    for(size_t j=0;j<fruit.size();j++){
        int i=index[j];auto& d=fruit[j];Part ball(s,d.mesh,inv*d.transform);
        float z=ball.box.l.z;
        V foot=pt(inv*d.transform);
        foot.z=z;
        float shelf=under(deck,foot);
        float gap=1.54f*(z-shelf);
        bool hit=crosses(deck,ball);
        if(hit)r.collisions++;
        r.count++;r.low=std::min(r.low,gap);r.high=std::max(r.high,gap);
        if(gap>.075f)r.loose++;
        int px=0;
        if(checkEye){
            // Sample the empty space below each slot. Do not count sky in a
            // hidden part of the box. The ray must pass the front of the car.
            int open=0;float top=9999,bottom=0;V key{};
            for(int k=0;k<=40;k++){
                float h=.008f+.009f*k;
                if(h>=gap)break;
                V q=pt(base,foot-Z*(h/1.54f));
                V u=g.camera.project(q)*pixels;
                if(u.x<1||u.x>1151||u.y<1||u.y>647||u.z<=0||!clear(g.camera.eye,q,other)){
                    open=0;continue;
                }
                if(!open){top=u.y;bottom=u.y;}
                open++;top=std::min(top,u.y);bottom=std::max(bottom,u.y);
                if(bottom-top>px){px=int(lroundf(bottom-top));key=u;}
            }
            if(px>=4){r.seen++;r.air+=px;}
            if(px>r.extent){r.extent=px;r.height=key.x;}
        }
        if(verbose)printf(" slot=%2d gap=%+.3f mm wood=%d open=%dpx\n",i,gap*1000,hit,px);
    }
    if(old&&b.shake==0)assert(r.low>.39f&&r.loose==int(fruit.size()));
    if(!old){
        assert(!r.loose&&r.low>0&&r.high<.0362f&&!r.collisions);
        if(b.shake==0)assert(r.high<.0002f);
    }
    return r;
}
// Use the actual draw list for all loose fruit, including the previous
// volley. Match cores by position, independently of their rendered scale.
static void ejection(Game g,int side,size_t start,int previous,int hit){
    auto& s=*g.scene;
    auto& b=g.baskets[side];int freed=b.missing&~previous;
    float worst=0,expanded=0,sizeError=0,angle=0;
    int first=0,later=0,older=0;
    for(size_t j=start;j<g.food.size();j++){
        auto& f=g.food[j];float r=foodR[f.kind];
        V center=f.p+Z*(.92f*r*f.size);
        int index=-1;
        float d=100;
        for(int i=0;i<15;i++)if(freed&(1<<(12+i))){
            float l=len(b.centerOfFruit(i)+Z*(.92f*r)-center);
            if(l<d){index=i;d=l;}
        }
        assert(index>=0&&f.kind==(index%3==1?Tangerine:BigOrange));
        freed^=1<<(index+12);worst=std::max(worst,d);
        angle=std::max(angle,fabsf(wrap(1.04f*index-f.angle)));
    }
    assert(!(freed>>12)&&worst<.00001f);
    for(int n=0;n<=8;n++){
        Shot sh;g.compose(sh);
        Part deck;
        if(b.hp)for(auto& d:sh.moving)if(d.mesh==s.hamper&&pt(d.transform).x*b.side>0)
            deck=Part(s,d.mesh,d.transform);
        for(size_t j=0;j<g.food.size();j++){
            auto& f=g.food[j];if(!isCitrus(f.kind)||!f.thrown||f.eaten>=0)continue;
            float r=foodR[f.kind];
            V center=f.p+Z*(.92f*r*f.size);
            const Draw *found=nullptr;
            float best=100;
            for(auto& d:sh.moving)if(d.mesh==s.pickups[f.kind]&&d.tint.w==1.75f){
                float dist=len(pt(d.transform,Z*(.92f*r))-center);
                if(dist<best){best=dist;found=&d;}
            }
            assert(found&&best<.00001f);worst=std::max(worst,best);
            float factor=len(vec(found->transform,X));
            float want=j<start||old?f.size:mix(1,f.size,smooth(0,.05f,n*stepTime));
            sizeError=std::max(sizeError,fabsf(factor-want));
            if(j<start){older++;continue;}
            if(n==0)expanded=std::max(expanded,fabsf(factor-1.f));
            if(b.hp&&crosses(Part(s,found->mesh,found->transform),deck)){
                if(hit>0)printf("  cross %d+%d fruit=%zu scale %.3f\n",hit,n,j-start,factor);
                if(n==0)first++;else later++;
            }
        }
        tick(g);
    }
    printf("   release max centre delta %.5fmm first size delta %.3f%% touches %d/%d prior samples %d scale error %.8f yaw<=%.2fdeg\n",
           worst*1000,expanded*100,first,later,older,sizeError,angle/deg);
    assert(sizeError<.00001f);
    if(!old)assert(first==0&&later==0&&expanded<.00001f);
}
static void route(const Scene& s,float aim){
    int side=aim>0;Game g(s);g.focus(16.f/9);g.aim(aim*deg,0);
    int previous=0;
    int then=g.baskets[side].hp,last=-1,added=0;
    if(aim==8.f){
        for(int d=0;d<2;d++){
            auto r=sample(g,d,false,false);
            printf("rest side%d %d slots unsupported=%d wood overlap=%d gap %.3f..%.3f mm\n",d,r.count,r.loose,r.collisions,1000*r.low,1000*r.high);
        }
    }
    for(int k=1;k<=1650;k++){
        size_t count=g.food.size();
        tick(g);auto& b=g.baskets[side];
        if(b.hp!=then){
            for(size_t i=count;i<g.food.size();i++)assert(isCitrus(g.food[i].kind));
            assert(k==(side?1366:1384)+36*(2-b.hp));
            last=k;added+=int(g.food.size()-count);then=b.hp;
            printf("angle %.2f step=%d hp=%d missing=%x new=%zd total=%d player=(%.3f,%.3f) breath=%.3f\n",aim,k,b.hp,b.missing,g.food.size()-count,added,g.p.x,g.p.y,b.shake);
            ejection(g,side,count,previous,k);previous=b.missing;
            assert(added==(b.hp==2?3:b.hp==1?7:15));
            saved(g);
            if(b.hp){
                Game pause=g;
                for(int n=1;n<=96;n++)tick(pause,n>32?Input{.y=-1}:Input{});
                auto r=sample(pause,side,false,true);
                printf(" release+96 hp%d gap %.3f..%.3fmm wood=%d foot-rays=%d visible<=%dpx x%.0f\n",b.hp,r.low*1000,r.high*1000,r.collisions,r.seen,r.extent,r.height);
                if(old&&b.hp==1)assert(r.seen>0&&r.extent>=36);
                assert(pause.baskets[side].hp==b.hp&&g.swallowed==pause.swallowed);
                saved(pause);
            }
        }
        if(!old&&last>=0&&b.hp&&k-last<29)sample(g,side,false,false);
        if(last>=0&&b.hp&&(k-last==0||k-last==7||k-last==18||k-last==30)){
            auto r=sample(g,side,false,true);
            printf(" +%d %d left gap %.3f..%.3fmm wood=%d open=%d max=%dpx x%.0f\n",k-last,r.count,r.low*1000,r.high*1000,r.collisions,r.seen,r.extent,r.height);
        }
        if(aim==8&&k==1459)assert(fabsf(g.p.x-2.398f)<.001f&&fabsf(g.p.y-12.889f)<.001f&&g.swallowed==15);
        if(aim==8&&k==1459)printf("slat (%+.4f %.4f %.4f) %.3f eaten=%d\n",g.p.x,g.p.y,g.p.z,g.size,g.swallowed);
    }
    assert(hash(g)==(side?0x7983603c6c40a364ull:0x5462c163fe2d6406ull));
    printf("end %.2f hp=%d count=%d oranges=%d hash=%llx\n",aim,g.baskets[side].hp,g.swallowed,g.oranges,(unsigned long long)hash(g));
}
int main(int argc,char**argv){
    setbuf(stdout,nullptr);
    for(int i=1;i<argc;i++)old|=std::string_view(argv[i])=="--base";
    Scene s{};s.build();
    assert(s.hamper==2704&&s.hoop[0]==2705&&s.hoop[1]==2706&&s.meshes.size()==2807);
    printf("hamper=%d triangles=%u hoops=%d/%d meshes=%zu v=%zu indices=%zu\n",s.hamper,s.meshes[s.hamper].count/3,s.hoop[0],s.hoop[1],s.meshes.size(),s.vertices.size(),s.indices.size());
    for(float aim:{8.f,-11.5f})route(s,aim);
}
