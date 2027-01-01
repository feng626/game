// CPU probe for the coordinator. No window, replay, player files or GPU.
#include "../../../Game/Snapshot.hpp"
#include "../../../Game/NeighboursPaths.hpp"
#include <cassert>
#include <cstdio>

using namespace alley;
namespace nb=alley::neighbours;
static_assert(sizeof(nb::State)<=1024);
namespace {
int maxDraws=0,maxTris=0;
void visit(Game& g,V point){
    g.time=10;g.busTime=1;g.streetTime=2;
    g.unlocked.set(int(Body::Toy));g.body=Body::Toy;
    g.size=.6f;g.yaw=0;g.p=point;
    g.tickNeighbours(stepTime);
    assert(g.neighbours.active);
}
void advance(Game& g,int frames){
    for(int i=0;i<frames;i++){
        g.time+=stepTime;
        g.hornLock=std::max(0.f,g.hornLock-stepTime);
        g.tickNeighbours(stepTime);
    }
}
Shot view(const Game& g,V eye,V aim){
    Shot sh;
    sh.cam.eye=eye;
    V d=aim-eye;
    sh.cam.angle(atan2f(d.x,d.y),atan2f(d.z,len(xy(d))));
    g.drawNeighbours(sh);
    assert(sh.moving.size()<=64&&sh.subjectCount==0&&sh.scenery.empty());
    int tris=0;
    for(const auto& draw:sh.moving){
        assert(draw.mesh>=0&&size_t(draw.mesh)<g.scene->meshes.size());
        auto& m=g.scene->meshes[draw.mesh];
        assert(m.count>0&&m.count%3==0);
        for(auto col:draw.transform.columns)
            assert(std::isfinite(col.x+col.y+col.z+col.w));
        assert(simd_determinant(draw.transform)>0);
        tris+=int(m.count/3);
    }
    maxDraws=std::max(maxDraws,int(sh.moving.size()));
    maxTris=std::max(maxTris,tris);
    return sh;
}
bool has(const Shot& sh,int mesh,V origin,float radius){
    for(const auto& draw:sh.moving)
        if(draw.mesh==mesh&&len2(pt(draw.transform)-origin)<radius*radius)return true;
    return false;
}

void crossing(const Scene& scene){
    Game g(scene);
    // Keep the early one-time welcome call out of this reservation check.
    // The coach still uses the actual shuttle including stops and U-turns.
    g.unlocked.set(int(Body::Coach));
    g.busTime=g.streetTime=0;g.p=road(9,13);g.size=.72f;
    const auto& lane=nb::lanes[0];
    bool waited=false,out=false,back=false;
    float gap=999;
    constexpr float dt=1.f/60.f;
    for(int i=0;i<36*60;i++){
        g.time+=dt;g.tickTown(dt);g.tickNeighbours(dt);
        auto& w=g.neighbours.foot[0];
        assert(w.distance>=0&&w.distance<=lane.length()&&!w.away);
        V foot=lane.at(w.distance);
        float clear=g.closeness(scene.busID,foot);
        gap=std::min(gap,clear);
        assert(clear>.26f);
        waited|=w.waiting;
        out|=w.distance>=lane.second();
        back|=out&&w.distance<=lane.first();
    }
    assert(waited&&out&&back&&g.town[scene.busID].offset==0);
    auto& w=g.neighbours.foot[0];
    w.distance=(lane.first()+lane.second())*.5f;
    w.direction=1;
    g.p=road(63,21);
    advance(g,1);
    assert(w.distance==lane.second());
    g.town[scene.busID].pos=road(0,23.595f);
    g.town[scene.busID].yaw=pi*.5f;
    g.p=road(9,13);
    advance(g,1);
    assert(g.closeness(scene.busID,lane.at(w.distance))>.26f);
    std::printf("07 clearance %.3f m, both crossings and a wait\n",gap);
}

void horn(const Scene& s){
    Game g(s);visit(g,road(0,11.9f));
    auto& n=g.neighbours;
    auto before=g.rng.state;
    auto bytes=snapshot(g);
    g.tickNeighbours(stepTime);
    assert(snapshot(g)==bytes);
    V stone=nb::roosts[0].at();
    auto calm=view(g,stone+v(0,-2,1),stone);
    assert(has(calm,s.neighbourArt.rest,stone,1));
    g.hornLock=.74f;
    advance(g,8);
    assert(n.cursor==1&&n.birds[0].lift==0);
    advance(g,60);
    assert(n.cursor==1&&n.birds[0].lift>.18f&&n.foot[5].alarm>0);
    assert(n.birds[2].lift==0);
    auto start=view(g,stone+v(0,-4,1.6f),stone+Z);
    assert(has(start,s.neighbourArt.dove,stone,5));
    advance(g,328);
    assert(n.birds[0].returning&&n.birds[0].rate<0);
    float height=n.birds[0].lift;
    g.hornLock=.74f;
    advance(g,70);
    assert(n.cursor==2&&n.birds[0].rate>=0&&n.birds[0].lift>height-.25f);
    advance(g,1080);
    assert(n.birds[0].lift==0&&n.foot[5].alarm==0);
    assert(g.rng.state==before&&g.swallowed==0&&g.destroyed.empty()&&g.cues.empty());
    // Actual input and Game::step wiring. Signal is still the game's own.
    g.step({.honk=true});
    assert(g.hornLock>.7f&&n.cursor>2);
}

void landing(const Scene& s){
    Game g(s);visit(g,road(13,28));
    auto& n=g.neighbours;
    auto& stone=g.rubble.emplace_back();
    stone.impactPoint=nb::roosts[1].at();
    stone.center=stone.impactPoint+Z*.38f;
    stone.radius=.54f;stone.ttl=10;stone.impact=.31f;stone.energy=5.34f;
    stone.age=stone.impact;
    for(int i=0;i<72;i++){
        g.time+=stepTime;
        if(i)stone.age+=stepTime;
        g.tickNeighbours(stepTime);
    }
    assert(n.cursor==1&&n.birds[1].lift>.4f&&n.birds[0].lift==0);
    assert(n.foot[6].alarm>0&&n.foot[6].speed>1.55f);
    auto shot=view(g,road(0,19.1f,3),road(0,28,.7f));
    assert(has(shot,s.neighbourArt.pet[1].coat,stone.impactPoint,6));
    assert(!g.destroyed.size()&&g.swallowed==0&&g.rubble.size()==1);
    Game relay(s);visit(relay,road(13,28));
    auto& dog=relay.neighbours.foot[6];
    dog.distance=nb::lanes[6].first()+1.71f;
    dog.speed=3;dog.alarm=1.5f;dog.settle=1;
    advance(relay,3);
    assert(relay.neighbours.cursor==0&&relay.neighbours.birds[1].hold>0);
    Game falling(s);visit(falling,road(10,27));
    auto& friendAt=falling.neighbours.foot[1];
    auto& beam=falling.rubble.emplace_back();
    beam.center=nb::lanes[1].at(friendAt.distance)+Z*3.f;
    beam.ttl=7;beam.radius=1.02f;beam.half=v(.63f,.73f,.31f);
    beam.speed=-Z*6.82f;
    advance(falling,1);
    assert(friendAt.alarm>0&&!friendAt.away&&falling.neighbours.cursor==0);
}

void stalls(const Scene& scene){
    Game g(scene);visit(g,road(0,51.41f));
    auto& art=scene.neighbourArt;
    auto& n=g.neighbours;
    for(int i=0;i<nb::shutters;i++){
        int id=art.front[i].site;
        assert(id>=0&&scene.sites[id].kind==K::Kiosk);
        for(int j=0;j<i;j++)assert(art.front[j].site!=id);
    }
    int id=art.front[0].site;
    const auto& root=g.lotRoot(id);
    V eye=pt(root,v(-.16f,-2.04f,1.95f)),q=pt(root,v(0,0,1.73f));
    auto open=view(g,eye,q);
    assert(has(open,art.rail,q,2.f)&&has(open,art.lamp,q,2.6f));
    g.hornLock=.74f;
    advance(g,102);
    assert(n.shops[0].drop>.96f&&n.shops[1].drop>.96f);
    assert(n.shops[2].drop==0&&n.shops[3].drop==0);
    g.docks.dusk=1;g.relaxed=true;
    auto closed=view(g,eye,q);
    bool found=false,seated=false;
    for(auto& item:closed.moving)if(item.mesh==art.lamp&&len2(pt(item.transform)-q)<7.f)
        found=item.tint.x>1.f;
    for(auto& item:closed.moving)if(item.mesh==art.rail&&len2(pt(item.transform)-q)<7.f){
        float low=pt(item.transform).z-g.town[id].pos.z-.0605f;
        seated|=low>1.15f&&low<1.20f;
    }
    assert(found&&seated);
    auto old=g.town[id];
    g.town[id].removed=1;
    advance(g,1);
    auto broken=view(g,eye,q);
    assert(!has(broken,art.lamp,q,2.6f)&&!has(broken,art.blind,q,2.6f)&&n.shops[0].drop==0);
    g.town[id]=old;g.town[id].eaten=g.time;
    assert(!has(view(g,eye,q),art.rail,q,2.6f));
    advance(g,1260);
    assert(n.shops[1].drop==0);
}

void scaleAndCulling(const Scene& scene){
    Game g(scene);visit(g,road(0,33.9f));
    auto& n=g.neighbours;
    assert(n.birds[1].hold==0);
    g.size=8.3f;g.yaw=pi;
    advance(g,38);
    assert(n.birds[1].hold>0&&n.birds[1].climb>1.f);
    assert(n.birds[3].hold==0);
    for(int i=0;i<nb::walkers;i++){
        V p=nb::lanes[i].at(n.foot[i].distance);
        view(g,p+v(0,-5.1f,2.1f),p+Z*.56f);
    }
    Shot blank;blank.backdrop=Backdrop::Display;
    g.drawNeighbours(blank);assert(blank.moving.empty());
    g.p=road(0,148);advance(g,1);
    assert(!n.active&&view(g,road(0,20,2),road(0,27)).moving.empty());
}
}
int main(){
    Scene s;s.build();
    const auto& art=s.neighbourArt;
    assert(art.trouser>=0&&art.lamp-art.trouser==27);
    unsigned triangles=0;
    for(int j=art.trouser;j<=art.lamp;j++)triangles+=s.meshes[j].count/3;
    std::printf("Neighbour atlas %d meshes / %u triangles\n",art.lamp-art.trouser+1,triangles);
    crossing(s);
    horn(s);
    landing(s);
    stalls(s);
    scaleAndCulling(s);
    std::printf("Neighbour sample peaks %d instances / %d triangles, state %zu B\n",
        maxDraws,maxTris,sizeof(nb::State));
}
