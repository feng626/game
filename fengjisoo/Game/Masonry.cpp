#include "Play.hpp"
#include "ChipReturn.hpp"
#include "Breach.hpp"
#include "CrashLife.hpp"
#include <bit>

namespace alley {
namespace masonry {
static bool building(K k){
    return k==K::Home||k==K::Manor||k==K::Tower||k==K::Kiosk||
           k==K::News||k==K::Roof||k==K::Stand;
}
// At each sample of the bottom face, only the topmost storey below it
// carries load. This excludes the ground floor seen through a hole, and
// keeps a cornice attached when a support on the far side is bitten.
struct Bearing {
    V fall=O;
    uint32_t left=0;
    float strain=0;
};
static int cantilever(const CutPattern& cut,uint32_t before,uint32_t after,float q,V hit,Bearing& seat){
    float best=0;int found=-1;
    for(int i=0;i<cut.groups;i++){
        auto& top=cut.fragments[i];if(top.bit&after)continue;
        auto& box=top.bounds;
        V mid=box.center(),extent=box.size();
        if(box.l.z<q*.061f||top.radius<.045f*q)continue;
        const float slack=.024f*q;
        std::array<float,9> high;high.fill(-1.e5f);
        uint32_t bearing[9]{};
        for(int j=0;j<cut.groups;j++){
            auto& support=cut.fragments[j];
            if((before&support.bit)||i==j)continue;
            auto& b=support.bounds;
            if(b.l.z>=box.l.z-.037f*q||b.h.z<box.l.z-.051f*q||
               b.center().z>=mid.z-.032f*q)continue;
            if(b.h.x<box.l.x||b.l.x>box.h.x||b.h.y<box.l.y||b.l.y>box.h.y)continue;
            float level=std::min(b.h.z,box.l.z);
            for(int n=0;n<9;n++){
                V sample=mid+extent*v((n%3-1)*.378f,(n/3-1)*.378f);
                if(sample.x<b.l.x-slack||sample.x>b.h.x+slack||
                   sample.y<b.l.y-slack||sample.y>b.h.y+slack)continue;
                if(high[n]<level-slack)bearing[n]=0;
                if(high[n]<=level+slack)bearing[n]|=support.bit;
                high[n]=std::max(high[n],level);
            }
        }
        int lost=0,still=0;
        V load=O,empty=O;
        uint32_t left=0;
        for(int n=0;n<9;++n)if(bearing[n]){
            int w=n==4?4:1;
            V arm=extent*v((n%3-1)*.378f,(n/3-1)*.378f)*float(w);
            if(bearing[n]&~after){
                still+=w;load+=arm;left|=bearing[n]&~after;
            }else {lost+=w;empty+=arm;}
        }
        if(lost<3||lost*2<=still*3||(bearing[4]&~after))continue;
        float score=(lost-still)*top.radius/(q+.41f*len(mid-hit));
        if(score>best){
            best=score;found=i;
            seat={unit(empty/float(lost)-load/float(std::max(1,still))),left,
                  float(still)/float(still+lost)};
        }
    }
    return found;
}
static void fit(Block& b,Bounds bb,M frame,float floor=.013f){
    b.local=bb.center();b.center=pt(frame,b.local);
    b.axes=basis(unit(vec(frame,X)),unit(vec(frame,Y)),unit(vec(frame,Z)));
    b.half=simd_max(bb.size()*(b.scale*.5f),V{floor,floor,floor});
    b.radius=len(b.half);
    b.invMass=1.f/std::max(.034f,b.half.x*b.half.y*b.half.z);
    V sq=b.half*b.half;
    b.invMoment=3.f*b.invMass/(sq.yzx+sq.zxy);
}
static void hang(Block& b,V out,int wave,bool finish,bool gentle,const Bearing& support){
    // Keep one short edge attached while the weight rolls out over it.
    // Lowest storeys already in the pavement must go to the ground solver.
    V foot=b.center+b.furthest(-Z);
    float clear=foot.z-fracture::bed(foot);
    if(clear<.082f||b.radius<.208f||len2(out)<.5f)return;
    // A lower edge in the pavement cannot pivot through the road. The
    // midpoint clearance over a sloping kerb overstates the usable gap.
    for(int i=0;i<8;++i){
        V at=b.center+vec(b.axes,b.half*v(i&1?1:-1,i&2?1:-1,i&4?1:-1));
        clear=std::min(clear,at.z-fracture::bed(at));
    }
    if(clear<.038f)return;
    V toGap=xy(vec(b.axes,support.fall));
    if(len2(toGap)>.28f)out=unit(out*.46f+toGap*.72f);
    auto p=std::make_shared<Fulcrum>();
    V local=b.localDir(out);
    V lever=Z*b.half.z;
    int k=fabsf(local.x)>fabsf(local.y)?0:1;
    lever[k]=copysignf(b.half[k]*.897f,local[k]);
    p->arm=vec(b.axes,lever);
    p->pivot=b.center-p->arm;
    p->axis=unit(crossp(Z,out));p->axes=b.axes;
    float inertia=clamp(sqrtf(b.radius)*.83f,.49f,1.63f);
    p->bearing=support.left;
    p->hold=clamp(.77f*support.strain+.061f*wave,.0f,.31f);
    p->delay=.014f+.063f*wave+.105f*support.strain;
    p->release=p->delay+inertia*(finish?.126f:.157f)+.49f*p->hold;
    p->turn=std::min((gentle?.055f:finish?.156f:.129f)+p->hold*(gentle?.1f:.396f),
                     .36f*clear/b.radius);
    b.pin=std::move(p);
}
static void lean(Block& b){
    const auto& p=*b.pin;
    float t=clamp((b.age-p.delay)/(p.release-p.delay));
    // The last strip of intact wall arrests the roll briefly. The
    // attached edge stays on the same world-space hinge throughout.
    t=(t-p.hold*smooth(.255f,.745f,t))/(1.f-p.hold);
    float angle=p.turn*t*t;
    M roll=fracture::turn(p.axis,angle);
    b.axes=roll*p.axes;
    b.center=p.pivot+vec(roll,p.arm);
}
static void unhook(Game& g,Block& b){
    // The angular speed reached at the seam continues after release.
    // Limit the tangential kick on exceptionally tall storeys.
    auto& h=*b.pin;
    float reached=clamp((b.age-h.delay)/(h.release-h.delay));
    V w=h.axis*(2*h.turn*reached/((h.release-h.delay)*(1.f-h.hold)));
    V impulse=crossp(w,b.center-h.pivot);
    b.speed+=impulse*std::min(.85f,2.18f/std::max(.001f,len(impulse)));
    b.omega=.56f*b.omega+.73f*w;
    if(len2(h.pivot-g.p)<g.size*g.size*6.25f&&h.turn>.082f){
        bool timber=b.stock==Stock::Fixture||goods(g.scene->sites[b.site].kind).material==Break::Timber;
        g.emit(timber?Sound::SnapDry:Sound::Shear,.224f,clamp(1.f-.109f*b.radius,.58f,.98f),g.earPan(h.pivot));
    }
    b.pin.reset();
}
static void stripFooting(const Game& g,Block& b,M root){
    // A house spans a hill on a buried brick skirt. Releasing that
    // underground volume into the collision solver would propel the
    // section upwards by a whole storey in one physics step.
    V ext=simd_abs(vec(b.axes,X))*b.half.x+simd_abs(vec(b.axes,Y))*b.half.y+
          simd_abs(vec(b.axes,Z))*b.half.z;
    V mid=b.center;
    float lo=mid.y-ext.y,hi=mid.y+ext.y;
    float low=ground(lo),high=ground(hi);
    if(mid.z-ext.z>=low+.145f||mid.z+ext.z<=high||hi-lo<.01f)return;
    float slope=(high-low)/(hi-lo);
    float base=(low+high)*.5f;
    // At the ends of the two hills use the highest intervening point,
    // including a change in grade between both corners of the box.
    for(float y:{.0f,.5f,1.1f,20.1f,24.5f,77.f,86.f}){
        if(lo<y&&y<hi)base=std::max(base,ground(y)-(y-mid.y)*slope);
    }
    V at=v(mid.x,mid.y,base+.002f);
    V up=unit(v(0,-slope,1));
    V local=unit(b.localDir(up));
    float half=dotp(simd_abs(local),b.half);
    if(dotp(mid-at,up)>=half-.008f)return;
    V plane=pt(simd_inverse(root),at);
    V side=unit(crossp(local,X));
    if(len2(side)<.5f)return;
    M roads=basis(crossp(side,local),side,local);
    auto shape=breach::foundation(*g.scene,g.cutPattern(b.site),b.piece,b.shape,
                                  plane,local,simd_transpose(roads));
    if(!shape)return;
    b.shape=std::move(shape);
    fit(b,b.shape->bounds,root*roads);
}
static Block release(const Game& g,int j,int i,M root,V target,int wave,bool finish,CarvingPtr custom={},
                     const Bearing& support={}){
    auto& lot=g.scene->sites[j];auto& cut=g.cutPattern(j);
    auto& cell=cut.fragments[i];
    Block b;
    b.site=j;b.piece=i;
    b.scale=lot.scale;
    // Accessory pieces sharing the cell's damage bit keep their original
    // transform. A distant strand of trim must not turn into an invisible wall.
    auto bb=cell.bounds;
    for(int n=cell.next;n>=0;n=cut.fragments[n].next){
        auto bounds=cut.fragments[n].bounds;
        if(len(bounds.center()-cell.pivot)<cell.radius*1.14f){
            bb.add(bounds.l);bb.add(bounds.h);
        }
    }
    if(custom){b.shape=std::move(custom);bb=b.shape->bounds;}
    fit(b,bb,root);
    if(lot.large()&&lot.base.y<quay)stripFooting(g,b,root);
    V outward=unit(xy(b.center-g.town[j].pos));
    if(len2(outward)<.1f)outward=unit(xy(target-g.town[j].pos));
    if(len2(outward)<.1f)outward=heading(lot.yaw);
    V right=crossp(outward,Z);
    float offset=clamp(dotp(xy(target-b.center),right)/std::max(.16f,b.radius),-1,1);
    float lift=sqrtf(clamp(lot.need(),.44f,21.f));
    float speed=lift*(finish?.821f:.503f);
    // A member peels out into the void opened by the jaw, then tumbles
    // over the sill. The side of the bite determines the twisting couple.
    b.speed=outward*(speed*(1.f+.062f*wave))+right*(speed*offset*.32f)-Z*(lift*.043f*wave);
    b.omega=(crossp(Z,outward)*(finish?1.96f:1.37f)+Z*(offset*.936f)+
        outward*((i&1)?.31f:-.26f))*(1.86f/lift);
    b.ttl=clamp(4.36f+.54f*lift+.17f*wave,4.5f,6.86f);
    if(lot.large())hang(b,outward,wave,finish,g.relaxed,support);
    return b;
}
static V bounded(V velocity,float maximum){
    return len2(velocity)>maximum*maximum?unit(velocity)*maximum:velocity;
}
#include "RubbleGrip.inc"
#include "RubbleWater.inc"
static void integrate(Block& b,float dt){
    b.speed.z-=9.81f*dt;
    b.center+=b.speed*dt;
    float spin=len(b.omega);
    if(spin<.0001f)return;
    V axis=b.omega/spin;
    V dx=unit(rot(vec(b.axes,X),axis,spin*dt));
    V dy=rot(vec(b.axes,Y),axis,spin*dt);
    V dz=unit(crossp(dx,dy));
    b.axes=basis(dx,crossp(dz,dx),dz);
}
// Contact impulse with rotational mass, once along the normal then along
// the actual sliding direction. The road has infinite mass.
static float solve(Block& a,Block* b,V ra,V rb,V normal,float bounce,float friction=.67f){
    auto relative=[&]{return a.velocityAt(ra)-(b?b->velocityAt(rb):O);};
    auto mass=[&](V n){return a.weightAt(ra,n)+(b?b->weightAt(rb,n):0.f);};
    auto apply=[&](V j){a.kick(ra,j);if(b)b->kick(rb,-j);};
    float in=-dotp(normal,relative());
    if(in<=0.f)return 0;
    float load=in*(in>.89f?1.f+bounce:1.f)/mass(normal);
    apply(normal*load);
    V v=relative();V skid=v-normal*dotp(normal,v);
    float slip=len(skid);
    if(slip>.0002f){
        V tangent=skid/slip;
        apply(-tangent*std::min(load*friction,slip/mass(tangent)));
    }
    return in;
}
static float land(Block& a,V& tap,bool reverse,bool street=false){
    if(a.stock==Stock::Tyre)return crashlife::tread(a,tap,reverse);
    float impact=0,lift=0;
    if(a.center.z-a.radius>ground(a.center.y)+.143f+.26f*a.radius)return 0;
    // Resolve all contacting corners in alternating order, so a flat roof
    // does not rock forever about the corner with the lowest index.
    for(int k=0;k<8;k++){
        int i=reverse?7-k:k;
        V arm=vec(a.axes,a.half*v((i&1)?1:-1,(i&2)?1:-1,(i&4)?1:-1));
        V at=a.center+arm;
        if(street&&a.center.y>=quay&&at.y>=quay)continue;
        float depth=(street?fracture::bed(at):ground(at.y))-at.z;
        if(depth<-.0012f)continue;
        lift=std::max(lift,depth);
        float s=descent(at.y);
        float in=solve(a,nullptr,arm,O,v(0,-sinf(s),cosf(s)),.182f);
        if(in>impact){impact=in;tap=at;}
    }
    a.center.z+=lift;
    return impact;
}
void releaseEnd(Block& b,M frame,CarvingPtr piece,float scale){
    b={};b.scale=scale;b.shape=std::move(piece);
    fit(b,b.shape->bounds,frame,.0012f);
    b.ttl=3.34f;
}
void rollEnd(Block& b,float dt,bool inRadio,bool sealed){
    if(b.rest>.174f||b.meal>=0)return;
    float was=b.rest;
    integrate(b,dt);
    auto check=[&](V n,float limit){
        V arm=b.furthest(-n);
        float depth=limit-dotp(b.center+arm,n);
        if(depth<=0)return;
        b.center+=n*depth;
        solve(b,nullptr,arm,O,n,.333f);
    };
    if(inRadio){
        check(X,radio::x-.493f);check(-X,-radio::x-.493f);
        check(Y,radio::back+.019f);
    }else{
        check(X,-2.469f);check(-X,-2.469f);check(Y,-5.21f);
        check(-Y,.019f);
    }
    if(sealed){
        if(inRadio)check(-Y,-radio::y+.013f);
        else if(fabsf(b.center.x-radio::x)<radio::half)check(Y,radio::y+.027f);
    }
    for(int i=0;i<3;i++){
        V pt=O;
        float thud=land(b,pt,i&1,true);
        if(b.impact<0&&thud>.252f){b.impact=b.age;b.impactPoint=pt;b.energy=thud;}
    }
    b.omega=bounded(b.omega,24.f);
    if(len2(b.speed)+len2(b.omega)*b.radius*b.radius<.0039f)b.rest=was+dt;
    if(b.rest>.174f)b.speed=b.omega=O;
}
static bool intersection(const Block& a,const Block& b,V& normal,float& depth){
    V gap=a.center-b.center;
    float range=a.radius+b.radius;
    if(len2(gap)>range*range)return false;
    depth=1.e6f;normal=O;
    auto overlap=[&](V axis){
        float l2=len2(axis);
        if(l2<1.e-7f)return true;
        axis/=sqrtf(l2);
        float d=dotp(gap,axis);
        float r=dotp(a.half,simd_abs(a.localDir(axis)))+dotp(b.half,simd_abs(b.localDir(axis)));
        if(fabsf(d)>=r)return false;
        if(r-fabsf(d)<depth){depth=r-fabsf(d);normal=d>=0?axis:-axis;}
        return true;
    };
    for(int i=0;i<3;i++){
        if(!overlap(a.axes.columns[i].xyz)||!overlap(b.axes.columns[i].xyz))return false;
    }
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)
        if(!overlap(crossp(a.axes.columns[i].xyz,b.axes.columns[j].xyz)))return false;
    return true;
}
static float collide(Block& a,Block& b,V* point=nullptr){
    float depth=0;V normal=O;
    if(!intersection(a,b,normal,depth))return 0;
    float distance=.74f*std::max(.0f,depth-.0009f);
    if(point)distance=std::min(distance,.118f*std::min(a.radius,b.radius));
    V split=normal*(distance/(a.invMass+b.invMass));
    a.center+=split*a.invMass;b.center-=split*b.invMass;
    // A separating contact can still push a sleeping neighbour into the
    // floor. It needs the ground pass even if no velocity impulse follows.
    if(depth>.0009f){a.rest=0;b.rest=0;}
    // A face contact should use the portion shared by both faces.
    V at=(a.closest(b.center+b.furthest(normal))+b.closest(a.center+a.furthest(-normal)))*.5f;
    if(point)*point=at;
    return solve(a,&b,at-a.center,at-b.center,normal,.135f);
}
#include "RubbleContents.inc"
// Static masonry only. Keep the broad phase local to each slab, including
// a piece that has fallen far behind the player. Authoring extends roofs
// over property lines. Let a pre-existing overlap separate before responding.
static Block wallCore(const Game& g,int j){
    auto& site=g.scene->sites[j];auto& lot=g.town[j];
    Block wall;
    wall.half=site.half*v(.946f,.949f,.774f);
    wall.center=lot.pos+Z*wall.half.z;
    wall.axes=rz(-lot.yaw);wall.radius=len(wall.half);
    return wall;
}
static void neighbours(Game& g,Block& b){
    if(b.neighbourCount>=0&&len2(xy(b.center-b.tested))<.58f*.58f)return;
    auto old=b.neighbours;
    int prior=b.neighbourCount;
    b.neighbourCount=0;b.tested=b.center;
    g.around(b.center,b.radius+1.06f,g.shotLots);
    for(int w=0;w<int(g.shotLots.size());++w)
    for(uint64_t bits=g.shotLots[w];bits;bits&=bits-1){
        int j=64*w+std::countr_zero(bits);
        if(j==b.site||g.town[j].removed)continue;
        auto& lot=g.scene->sites[j];
        if(!lot.collision||lot.moving()||!lot.large()||lot.kind==K::Workshop)continue;
        auto wall=wallCore(g,j);
        if(len(xy(b.center-wall.closest(b.center)))>b.radius+1.05f)continue;
        bool skip=false;
        if(prior<0){
            V n=O;float d=0;
            skip=intersection(b,wall,n,d)&&d>.018f;
        }else for(int i=0;i<prior;++i)if(old[i].lot==j)skip=old[i].initialOverlap;
        b.neighbours[b.neighbourCount++]={j,skip};
        if(b.neighbourCount==int(b.neighbours.size()))return;
    }
}
struct Impact {int lot=-1;V point=O;bool wall=false;float impulse=0,remaining=0;};
static void meetWalls(const Game& g,Block& b,Impact* load=nullptr){
    for(int i=0;i<b.neighbourCount;++i){
        auto& item=b.neighbours[i];int j=item.lot;
        if(g.gone(j)||g.town[j].removed)continue;
        Block wall=wallCore(g,j);
        V n=O;float d=0;
        if(!intersection(b,wall,n,d)){item.initialOverlap=false;continue;}
        if(item.initialOverlap)continue;
        V hit=(b.closest(wall.center+wall.furthest(n))+wall.closest(b.center+b.furthest(-n)))*.5f;
        V arm=hit-b.center;
        b.center+=n*(.931f*std::max(0.f,d-.00065f));
        float speed=solve(b,nullptr,arm,O,n,.146f);
        if(speed>.28f)++b.wallContacts;
        if(!load||speed<2.16f||b.collision>=0||b.collateral||b.piece<0||b.hook||b.ttl-b.age<1.57f||
           b.radius<.61f||fabsf(n.z)>.91f||b.age<.059f||g.town[j].hp<2||
           g.time-g.wreckage.lastStrike<.327f||!g.scene->sites[b.site].large()||
           !g.available(j)||!g.scene->patterns[j].full)continue;
        float strength=speed*clamp(sqrtf(b.radius*.53f),.47f,1.44f);
        if(strength<2.47f||strength<=load->impulse)continue;
        // Charge the force to this slab. The adjacent house can lose
        // a single HP, never its final one. A secondary collapse cannot
        // trigger an unbounded chain of further property damage.
        b.collision=j;
        *load={j,wall.closest(hit),true,strength,b.ttl-b.age};
    }
}
// A hard pavement hit can throw a short end. It owns the severed
// triangles, inherits momentum at its centre, and cannot split again.
static bool flake(Game& g,Block& b){
    if(b.impact<0||b.energy<4.72f||b.age-b.impact>.0584f||b.split||
       b.radius<.596f||b.jaw||b.hook||b.wet>=0||b.meal>=0||b.ttl-b.age<1.28f||
       g.spall.size()>=flakeLimit)return false;
    if(!g.scene->sites[b.site].large()||len2(b.center-g.p)>g.size*g.size*23.f)return false;
    b.split=true;
    V corner=b.local+b.localDir(b.impactPoint-b.center)/b.scale;
    V offset=b.local-corner;
    int k=0;
    for(int i=1;i<3;i++)if(fabsf(offset[i])>fabsf(offset[k]))k=i;
    V normal=unit(offset)*.43f;
    normal[k]+=copysignf(.81f,offset[k]);
    auto part=breach::impact(*g.scene,g.cutPattern(b.site),b.piece,b.shape,corner,normal);
    if(!part)return false;
    Block shortEnd=b;
    M frame=trans(b.center)*b.axes*scale(b.scale)*trans(-b.local);
    fit(shortEnd,part.serving->bounds,frame);
    if(shortEnd.radius<.129f||shortEnd.radius>b.radius*.974f)return false;
    float mass=b.invMass;
    shortEnd.shape=part.serving;shortEnd.stock=Stock::End;
    shortEnd.freeOfParent=false;shortEnd.issued=true;
    shortEnd.impact=-1;shortEnd.age=0;
    shortEnd.energy=0;shortEnd.ttl=std::min(b.ttl-b.age,2.47f+.206f*shortEnd.radius);
    fit(b,part.rest->bounds,frame);
    b.shape=part.rest;
    float share=clamp(b.invMass/(shortEnd.invMass+b.invMass),.112f,.458f);
    giveMass(shortEnd,mass/share);giveMass(b,mass/(1-share));
    shortEnd.neighbourCount=b.neighbourCount=-1;
    shortEnd.rest=b.rest=0;
    // Relative velocity from the old rotation plus a separating impulse.
    // Equal and opposite changes keep the pre-split linear momentum.
    V dir=unit(shortEnd.center-b.center);
    V away=unit(dir+Z*(.53f-clamp(dir.z,-1.f,.48f)));
    V relative=crossp(b.omega,shortEnd.center-b.center)+away*clamp(b.energy*.296f,1.03f,3.67f);
    shortEnd.speed=b.speed+relative*(1-share);
    b.speed-=relative*share;
    shortEnd.omega+=crossp(dir,away)*(clamp(b.energy*.77f,1.59f,6.09f)/(.7f+shortEnd.radius));
    V point=O;
    land(b,point,false,true);land(shortEnd,point,true,true);
    b.speed=bounded(b.speed,34.f);b.omega=bounded(b.omega,11.f);
    shortEnd.speed=bounded(shortEnd.speed,28.f);shortEnd.omega=bounded(shortEnd.omega,13.f);
    g.spall.push_back(std::move(shortEnd));
    return true;
}
// A kinematic back and two shoulders, open at the tooth line. Use the
// actual displacement over a step, including the sweep around a turn.
// A moving cabin can bat a loose tile without steering the player's rig.
struct Cabin {
    Block skin;
    V point=O,normal=O,drift=O;
    float strength=0.f;
    bool timber=false,reset=false;
    float wheel=0,track=0,pitch=0;
    int axles=0;
    V rear=O;
    Cabin(Game& g,float dt){
        if(!g.isBus()||!g.big()||g.p.y<.1f||g.size>26.f||g.size<1.29f||dt<=0)return;
        auto& hist=g.shellTap;
        V fwd=heading(g.yaw);
        bool house=g.body==Body::Workshop;
        bool boat=afloat(g.body)||g.body==Body::ClipperShip;
        bool coach=g.body==Body::Coach||g.body==Body::Tram;
        // Leave high spars, the moving upper jaw and the space between
        // the wheels out of the collision shape.
        float top=house?.673f:boat?.195f:clamp(g.scene->rig[int(g.body)].height*.82f,.178f,.638f);
        float width=house?.379f:boat?.119f:coach?.134f:clamp(.791f*g.radius()/g.size,.118f,.342f);
        float floor=house?.092f:boat?.016f:.049f;
        float halfY=house?.282f:coach?.306f:.241f;
        skin.half=v(width,halfY,.5f*(top-floor))*g.size;
        skin.center=g.p+(fwd*(-.133f)+Z*(.5f*(top+floor)))*g.size;
        skin.axes=rz(-g.yaw);
        skin.radius=len(skin.half);
        if((coach||house)&&g.grounded&&!g.inWater()&&fabsf(g.p.z-ground(g.p.y))<g.size*.112f){
            float span=g.size/g.scene->rig[int(g.body)].length;
            // Hubs from drawRig. Do not replace the clear aisle between
            // the wheels with a full-width low collision box.
            wheel=span*(house?.606f:.419f);
            track=span*(house?2.667f:g.body==Body::Coach?1.026f:1.119f);
            pitch=house?span*1.415f:.642f*g.size;
            axles=house?4:2;
            rear=g.p-fwd*(pitch*.5f*(axles-1));
        }
        float span=g.time-hist.stamp;
        reset=span<.48f*dt||span>1.5f*dt||hist.form!=int(g.body)||
              len2(g.p-hist.previous)>std::max(.54f,dt*dt*2000.f);
        if(!reset){
            float turn=clamp(wrap(hist.turn-g.yaw)/dt,-3.9f,3.9f);
            skin.omega=Z*turn;
            skin.speed=bounded((g.p-hist.previous)/dt+crossp(skin.omega,skin.center-g.p),19.f);
        }
        hist.previous=g.p;hist.turn=g.yaw;hist.form=int(g.body);hist.stamp=g.time;
    }
    bool rollOver(V p,float radius,V& normal,V& velocity)const{
        if(reset||!axles||radius>wheel*1.91f||p.z-ground(p.y)>2*wheel+radius+.14f)return false;
        V q=skin.localDir(p-rear);
        if(fabsf(fabsf(q.x)-track)>wheel*.48f+radius)return false;
        int index=std::clamp(int(floorf(q.y/pitch+.5f)),0,axles-1);
        float side=q.x>0?1.f:-1.f;
        V center=rear+vec(skin.axes,v(track*side,pitch*index));
        center.z=fracture::bed(center)+wheel;
        V in=p-center;
        if(len2(in)>(wheel+radius)*(wheel+radius))return false;
        V forward=skin.axes.columns[1].xyz;
        V outward=skin.axes.columns[0].xyz*side;
        V push=unit(xy(in)+outward*(wheel*.28f));
        velocity=skin.velocityAt(center-skin.center);
        if(dotp(push,velocity)<.26f)return false;
        normal=unit(push+outward*.29f+Z*.38f);
        // Carry only a fraction of the tread motion on a near-ground hit.
        velocity=bounded(velocity-forward*(.36f*dotp(velocity,forward)),7.65f);
        return true;
    }
    void touch(Game& g,Block& b){
        if(reset)b.clearOfHull=false;
        if(skin.radius<=0||b.radius>1.13f*g.size||b.age>=b.ttl-.66f||b.hanging()||b.meal>=0||
           (b.wet>=0&&!b.floating))return;
        float depth=0;
        V n=O;
        if(!intersection(b,skin,n,depth)){
            b.clearOfHull=true;
            V motion=O;
            if(b.age-b.deflected>.143f&&rollOver(b.center,b.radius,n,motion)){
                V arm=b.furthest(-n);
                float approach=dotp(motion-b.velocityAt(arm),n);
                if(approach>.27f){
                    b.kick(arm,n*(approach*1.13f/b.weightAt(arm,n)));
                    b.deflected=b.age;
                    ++g.wreckage.wheelHits;
                }
            }
            return;
        }
        // Start embedded members without an explosive separating force.
        // A wheel passing above a small chip must not pin it into the road.
        if(!b.clearOfHull)return;
        if(n.z<-.33f||depth>std::min(.118f*g.size,.735f*b.radius)){
            b.clearOfHull=false;
            return;
        }
        V at=(b.closest(skin.center+skin.furthest(n))+skin.closest(b.center+b.furthest(-n)))*.5f;
        V fwd=skin.axes.columns[1].xyz;
        if(dotp(n,fwd)>.56f&&fabsf(dotp(at-skin.center,skin.axes.columns[0].xyz))<.77f*skin.half.x){
            b.clearOfHull=false;
            return;
        }
        V r=at-b.center,s=at-skin.center;
        float load=solve(b,&skin,r,s,n,.214f,.394f);
        float lift=std::min(.025f*g.size,.82f*std::max(0.f,depth-.0012f));
        if(lift>0){b.center+=n*lift;b.rest=0;}
        if(load<1.12f||b.age-b.deflected<.139f)return;
        b.deflected=b.age;
        if(n.z>.67f)++g.shellTap.roofs;else ++g.shellTap.sides;
        float force=load*clamp(sqrtf(b.radius/g.size)*1.96f,.266f,1.f);
        if(force<=strength)return;
        strength=force;point=at;normal=n;
        drift=bounded(b.velocityAt(r)*.32f+skin.velocityAt(s)*.23f,5.15f);
        timber=b.stock==Stock::Fixture||goods(g.scene->sites[b.site].kind).material==Break::Timber;
    }
    void finish(Game& g){
        auto& echo=g.shellTap;
        if(strength<1.24f||g.time-echo.hit<.135f)return;
        echo.hit=g.time;echo.at=point;echo.outward=normal;echo.drift=drift;echo.wood=timber;
        echo.strength=clamp(strength*.134f,.28f,1.f);
        g.emit(timber?Sound::Wood:Sound::Dent,.12f+.241f*echo.strength,
               clamp(1.17f-.035f*g.size,.731f,1.093f),g.earPan(point));
    }
};
// A loose piece only transmits its first hard impact. Never finish a
// collectible by proxy. Defer the cut until after the rigid-body iteration
// because a fruit stand can make new bodies and release its own inventory.
static Impact brush(Game& g,Block& body){
    if(body.collateral||body.collision>=0||body.ttl-body.age<1.57f||
       (body.impact>=0&&body.age-body.deflected>.32f)||body.age<.061f||
       body.center.z-ground(body.center.y)>body.radius+2.67f)return {};
    float energy=len(body.speed);
    if(energy<1.42f)return {};
    for(int j:g.nearby){
        if(j==body.site)continue;
        auto& site=g.scene->sites[j];
        if(site.moving()||!site.collision)continue;
        K k=site.kind;
        if(k!=K::Box&&k!=K::BoatCrate&&k!=K::Stand&&k!=K::Barrel&&k!=K::Cart&&
           k!=K::Chair&&k!=K::Stool&&k!=K::Car&&k!=K::Post)continue;
        const auto& lot=g.town[j];if(lot.gone()||lot.hp<2||lot.removed)continue;
        V center=lot.pos+Z*site.half.z;
        float size=len(site.half),range=body.radius+size;
        if(len2(body.center-center)>range*range||body.radius<.29f*size||
           !g.available(j)||!g.scene->patterns[j].full)continue;
        Block prop;
        prop.center=center;prop.axes=rz(-lot.yaw);
        prop.half=site.half;prop.radius=size;
        V n=O;float depth=0;
        if(!intersection(body,prop,n,depth)||depth>.46f*size)continue;
        V point=prop.closest(body.center+body.furthest(-n));
        V arm=point-body.center;
        if(dotp(body.velocityAt(arm),n)>-1.26f)continue;
        body.center+=n*(depth*.74f);
        solve(body,nullptr,arm,O,n,.13f);
        body.collision=j;
        return {j,point,false,0,body.ttl-body.age};
    }
    return {};
}
static void displace(Game& g,const Block& b){
    if(b.center.z-ground(b.center.y)>b.radius+1.56f||b.impact>=0||len2(b.speed)<.64f)return;
    for(auto& f:g.food){
        if(f.eaten>=0||(f.kind<CartOrange&&f.kind!=BigOrange&&f.kind!=Tangerine))continue;
        float r=foodR[f.kind]*f.size;
        V center=f.p+Z*r;
        if(len2(center-b.center)>(b.radius+r)*(b.radius+r))continue;
        V at=b.closest(center),delta=center-at;
        if(len2(delta)>r*r)continue;
        V contact=b.velocityAt(at-b.center);
        V n=unit(delta);
        float speed=dotp(contact-f.velocity,n);
        if(speed<.48f)continue;
        V out=unit(xy(center-b.center)+xy(n)*r*.61f);
        if(len2(out)<.5f)out=X;
        // On downward strikes the fruit rolls out sideways instead of
        // getting wedged or teleporting into the collector's mouth.
        V impulse=unit(out+Z*(.51f+.12f*fabsf(n.z)))*clamp(speed*.62f,.54f,4.38f);
        f.velocity=bounded(f.velocity*.49f+impulse,6.38f);
        f.thrown=f.rolling=true;
    }
}
// A heavy contact lifts two unequal fans along the road. Keep clouds in
// world space, independent of the piece sliding, splitting or being eaten.
static void liftDust(Game& g,const Block& b,float visible){
    V q=b.impactPoint;
    if(g.relaxed||b.energy<2.83f||b.radius<.42f||q.y>=quay)return;
    q.z=fracture::bed(q);
    const float heat=smooth(2.4f,10.8f,b.energy);
    const float scale=clamp(sqrtf(b.radius)*(.712f+.499f*heat),.41f,2.42f)*sqrtf(visible);
    const float strength=(.14f+.27f*heat)*smooth(.27f,1.07f,b.radius)*visible;
    int slot=-1;
    float low=1.e6f;
    for(int i=0;i<int(g.settling.size());i++){
        auto& cloud=g.settling[i];
        float t=g.time-cloud.at;
        if(t>=cloud.life){if(low>0){low=0;slot=i;}continue;}
        if(t<.12f&&len2(xy(cloud.contact-q))<.24f*scale*scale){
            if(t<stepTime*.5f&&strength>cloud.strength){slot=i;break;}
            return;
        }
        // Resolve simultaneous impacts by strength. After that, avoid a
        // hard cut from a visible cloud to a new one on the far pavement.
        if(t>stepTime*.5f&&t<cloud.life*.793f)continue;
        float current=cloud.strength*(1.f-smooth(.22f,1.f,t/cloud.life));
        if(current<strength&&current<low){slot=i;low=current;}
    }
    if(slot<0)return;
    V slide=xy(b.velocityAt(q-b.center));
    V out=unit(xy(q-b.center));
    if(len2(out)<.01f)out=Y;
    V d=unit(slide+out*1.53f);
    if(len2(d)<.01f)d=out;
    g.settling[slot]={q,d,g.time,scale,strength,.58f+.19f*sqrtf(scale)};
}
static void drawDust(const Game& g,Shot& out){
    out.settling={};out.dustLight={};
    if(g.relaxed)return;
    for(int i=0;i<int(g.settling.size());++i){
        auto& cloud=g.settling[i];
        float age=g.time-cloud.at;
        if(age<0||age>=cloud.life)continue;
        float u=age/cloud.life;
        float spread=1.f-(1.f-u)*(1.f-u);
        V side=crossp(Z,cloud.drift);
        for(int j=0;j<2;++j){
            int k=i*2+j;
            float r=cloud.scale*(j?.163f+.67f*spread:.21f+.82f*spread);
            V motion=cloud.drift*(j?.104f+.153f*spread:.096f+.596f*spread);
            motion+=side*(j?-.608f:.349f)*spread;
            V p=cloud.contact+motion*cloud.scale;
            p.z+=ground(p.y)-ground(cloud.contact.y)+r*(.127f+.154f*u);
            float fade=smooth(.0f,j?.15f:.076f,u)*(1.f-smooth(.187f,j?.894f:1.f,u));
            fade*=smooth(.91f,1.69f,len(p-g.camera.eye)/r);
            if(fade<.001f)continue;
            out.settling[k]=w4(p,r);
            out.dustLight[k]=cloud.strength*fade*(j?.78f:1.f);
        }
    }
}
#include "RubbleChips.inc"
#include "RubbleStep.inc"
// The loft uses the same contact model as structural rubble. It only needs
// the first 1.3 seconds. The release pose is reconstructed from hammer and
// the deck clock, so loading in midair does not need 44 extra save records.
void drop(Fall& fall,float dt){
    ++fall.steps;
    for(auto& b:fall.wood){
        b.age+=dt;
        if(b.age<0)continue;
        integrate(b,dt);
        // Keep the short ends of the boards in the playable aisle.
        // They can still slide along the wall after hitting a case.
        auto bound=[&](V n,float limit){
            V arm=b.furthest(-n);
            float penetration=limit-dotp(b.center+arm,n);
            if(penetration<=0)return;
            b.center+=n*penetration;
            solve(b,nullptr,arm,O,n,.247f);
        };
        if(b.center.z<.68f){
            bound(X,-1.226f);bound(-X,-1.253f);
            bound(Y,-3.024f);bound(-Y,.369f);
        }
    }
    for(int pass=0;pass<3;++pass){
        if(pass!=2)for(int i=0;i<int(fall.wood.size());++i){
            auto& b=fall.wood[i];if(b.age<=.012f)continue;
            for(int j=0;j<i;j++){
                auto& other=fall.wood[j];if(other.age<=.012f)continue;
                collide(b,other);
            }
        }
        for(auto& b:fall.wood)if(b.age>=0){
            if(b.center.z<b.radius+.005f){
                V at=O;float energy=land(b,at,pass&1);
                if(energy>.88f&&b.impact<0)b.impact=fall.steps*dt;
            }
            b.speed=bounded(b.speed,7.f);
            b.omega=bounded(b.omega,20.f);
        }
    }
}
} // namespace masonry

bool Game::cutCorner(int site,int piece,M base,V hit,V inward){
    if(rubble.size()>=masonry::limit||len2(inward)<.5f)return false;
    const auto& lot=scene->sites[site];
    // Blend face contact and approach. A strike on a thin window return
    // still opens the wall behind it, even with the jaw halfway inside.
    V goal=mouth(),point=pt(base,hit);
    V step=unit(vec(simd_inverse(base),unit(xy(point-p))));
    if(dotp(step,inward)<0)inward=-inward;
    V cut=unit(inward*.677f+step*.323f);
    float diameter=std::min(size,lot.need()*1.273f)/lot.scale;
    auto pieces=breach::grip(*scene,cutPattern(site),piece,hit,cut,diameter);
    if(!pieces)return false;
    auto b=masonry::release(*this,site,piece,base,point,0,town[site].hp==0,pieces.rest);
    auto tip=std::make_shared<masonry::Jaw>();
    tip->frame=base;tip->piece=std::move(pieces.serving);
    tip->point=point;tip->goal=goal;
    V side=unit(crossp(Z,point-p));
    tip->axis=len2(side)>.5f?side:across(yaw);
    tip->duration=clamp(.217f+.035f*sqrtf(size),.233f,.382f);
    b.jaw=std::move(tip);
    // Bite off-centre and the free side swings wide. The piece keeps
    // its yaw even when the player immediately changes direction.
    V pull=unit(xy(p-point));
    float weight=clamp(.83f/(.37f+b.radius),.157f,.61f);
    b.speed+=pull*weight;
    b.omega+=crossp(point-b.center,pull)*(.496f*weight);
    rubble.push_back(std::move(b));
    return true;
}
void Game::undermine(int j,uint32_t previous,V target,bool secondary){
    const auto& lot=scene->sites[j];
    if(lot.base.y>quay){
        if(!secondary)masonry::castOff(*this,j,target,previous);
        return;
    }
    if(!masonry::building(lot.kind)||lot.moving()||
       rubble.size()>=masonry::limit||lot.need()<size*.158f||
       (secondary&&len2(xy(target-p))>size*size*6.25f))return;
    auto& a=town[j];const auto& cut=cutPattern(j);
    if(cut.groups<3)return;
    const M seat=lotRoot(j);
    int budget=std::min(masonry::limit-int(rubble.size()),secondary?1:lot.large()?3:2);
    if(a.hp>0){
        // The remaining HP still belongs to the original object. Let the
        // fracture advance along a newly opened load path, never making
        // the last bite invisible or awarding the detached bits twice.
        int keep=std::max(2,std::min(cut.groups/2,a.hp));
        uint32_t prior=previous;
        float q=lot.need()/std::max(lot.scale,.001f);
        V point=pt(simd_inverse(seat),target);
        for(int k=0;k<budget&&std::popcount(cut.full&~a.removed)>keep;k++){
            masonry::Bearing bearing;
            int i=masonry::cantilever(cut,prior,a.removed,q,point,bearing);
            if(i<0)break;
            prior=a.removed;
            a.removed|=cut.fragments[i].bit;
            rubble.push_back(masonry::release(*this,j,i,seat,target,k,false,{},bearing));
            rubble.back().collateral=secondary;
        }
        if(a.removed!=prior&&prior!=previous){
            a.rest=loadBearing(j);
            float drop=std::max(0.f,a.was.z-a.rest.z)*lot.scale;
            a.settle=clamp(sqrtf(.43f*drop/(1.f+lot.need()*.137f))+.127f,.18f,.763f);
        }
        return;
    }
    // Handoff, not a copy: retain a jawful of newly detached pieces for the
    // swallow, and allow the heaviest distant roof / gable to land behind it.
    uint32_t free=cut.full&~previous;
    for(auto& b:rubble)if(b.site==j&&b.jaw)free&=~cut.fragments[b.piece].bit;
    int keep=std::max(1,std::popcount(free)/3);
    uint32_t given=0;
    for(int k=0;k<budget&&std::popcount(free)>keep;k++){
        int index=-1;float best=0;
        for(int i=0;i<int(chips.size());i++){
            const auto& c=chips[i];
            if(c.site!=j||c.age>=0||c.hull)continue;
            auto& f=cut.fragments[c.fragment];if(!(f.bit&free))continue;
            float h=std::max(.0f,c.origin.z-a.pos.z);
            float score=f.radius*(.6f*len(c.origin-target)+.9f*h+.02f);
            if(score>best){best=score;index=i;}
        }
        if(index<0)break;
        auto& chip=chips[index];auto& f=cut.fragments[chip.fragment];
        rubble.push_back(masonry::release(*this,j,chip.fragment,chip.initial,target,k,true));
        rubble.back().collateral=secondary;
        free&=~f.bit;given|=f.bit;
    }
    if(given)std::erase_if(chips,[&](auto& c){
        return c.site==j&&c.age<0&&(cut.fragments[c.fragment].bit&given);
    });
}
void Game::tickRubble(float dt){
    if(rubble.empty()&&spall.empty()&&!wreckage.loose){
        if(masonry::gripping(*this))wreckage.grip={};
        wreckage.fullRate=wreckage.lowRate=wreckage.asleep=0;
        return;
    }
    masonry::Solver(*this,dt).run();
}
int Game::rubbleTarget(float reach,V& contact,V& aim,bool falling)const{
    if((rubble.empty()&&spall.empty())||reach<.01f||(falling&&time-lastCatch<.157f)||
       time-wreckage.lastCut<.089f)return -1;
    float best=falling?.347f*size:1.e6f;
    int pick=-1;
    for(auto* list:{&rubble,&spall})for(auto& b:*list)
        if(b.meal>=0&&b.meal<.078f)return -1;
    V teeth=mouth(),fwd=heading(yaw);
    int faceBudget=32768,occlusionBudget=24576;
    int total=int(rubble.size()+spall.size());
    if(!falling&&masonry::gripping(*this)){
        // A held slab may still be sliding. Its attachment is already a
        // point on the real mesh. Recheck reach and occlusion, and never
        // switch to a different fallen object underneath it.
        for(int i=0;i<total;++i){
            const auto& b=i<int(rubble.size())?rubble[i]:spall[i-rubble.size()];
            if(b.hook!=wreckage.grip.hook)continue;
            if(b.jaw||b.meal>=0||b.age>b.ttl-.68f||b.radius>1.08f*size)return -1;
            V tip=b.center+vec(b.axes,wreckage.grip.local);
            V d=xy(tip-p);float range=len(d);
            if(range>reach||dotp(fwd,d)<.56f*range||fabsf(tip.z-teeth.z)>.53f*size||
               fabsf(dotp(d,across(yaw)))>.273f*size||
               !fracture::clearReturn(*this,b.site,teeth,tip,aim,occlusionBudget))return -1;
            contact=tip;return i;
        }
        return -1;
    }
    for(int i=0;i<total&&faceBudget>0;i++){
        const auto& b=i<int(rubble.size())?rubble[i]:spall[i-rubble.size()];
        if(b.meal>=0||b.hook||b.hanging()||b.age>b.ttl-.68f||b.radius>1.08f*size||
           b.stock==masonry::Stock::Pane||b.stock==masonry::Stock::Shard||
           (b.wet>=0&&!b.floating&&b.center.z<waterZ))continue;
        // A quiet landing may never produce a heavy thud. A slab that has
        // bounced high or was relaunched by the cannon cannot be caught yet.
        if(falling){
            // Only a first, still descending roof can be volleyed. Angular
            // velocity matters when the nearer edge is on the upswing.
            if(b.split||b.impact>=0||b.claimed||b.age<.158f||b.speed.z>-.62f||
               !scene->sites[b.site].large()||len2(b.closest(teeth)-teeth)>best*best)continue;
        }else if(b.jaw||(!b.floating&&b.rest<.068f&&
                 (b.impact<0||len(b.speed)+len(b.omega)*b.radius>2.46f)))continue;
        if(len(xy(b.center-p))>reach+b.radius||dotp(b.center-p,fwd)<-b.radius)continue;
        // The collision box includes eaves and decorative trim. Test the
        // actual detached triangles so an empty arch cannot be swallowed.
        V from=b.local+b.localDir(teeth-b.center)/b.scale;
        auto& cut=cutPattern(b.site);
        V hit=O;
        float score=best;
        auto candidate=[&](V a,V bb,V c){
            V q=biteskin::onTriangle(from,a,bb,c);
            V tip=b.center+vec(b.axes,(q-b.local)*b.scale),d=xy(tip-p);
            float gap=len(d),front=dotp(d,fwd);
            if(gap>reach||front<.39f*gap||fabsf(tip.z-teeth.z)>.53f*size)return;
            // Ground pickups have to roll between the teeth. A loose
            // shard at the outer wheel should not beat the next wall.
            if(!falling&&(front<.60f*gap||fabsf(dotp(d,across(yaw)))>.273f*size))return;
            if(falling&&(front<.68f*gap||tip.z<ground(tip.y)+.064f*size||
               b.velocityAt(tip-b.center).z>-.33f))return;
            float cost=len(tip-teeth)+.31f*(gap-front);
            if(cost<score){score=cost;hit=tip;}
        };
        if(b.shape){
            auto& body=*b.shape;
            auto vertex=[&](size_t k){
                auto& pos=body.points[body.triangles[k]].p;
                return v(pos.x,pos.y,pos.z);
            };
            for(size_t k=0;k+2<body.triangles.size()&&faceBudget>0;k+=3,--faceBudget)
                candidate(vertex(k),vertex(k+1),vertex(k+2));
        }else for(int n=b.piece;n>=0&&faceBudget>0;n=cut.fragments[n].next){
            auto& f=cut.fragments[n];
            auto& mesh=scene->meshes[f.draw.mesh];
            if(mesh.cutout||mesh.film)continue;
            if(len(simd_clamp(from,f.bounds.l,f.bounds.h)-from)*b.scale>=score)continue;
            for(uint32_t k=mesh.start;k+2<mesh.start+mesh.count&&faceBudget>0;k+=3,--faceBudget){
                V a=biteskin::at(*scene,f.draw,k),bb=biteskin::at(*scene,f.draw,k+1),c=biteskin::at(*scene,f.draw,k+2);
                candidate(a,bb,c);
            }
        }
        V goal=O;
        if(score<best&&fracture::clearReturn(*this,b.site,teeth,hit,goal,occlusionBudget)){
            best=score;pick=i;contact=hit;aim=goal;
        }
    }
    return pick;
}
bool Game::biteRubble(float reach,V& contact,bool falling){
    V aim=O;
    int index=rubbleTarget(reach,contact,aim,falling);
    if(index<0)return false;
    auto& b=index<int(rubble.size())?rubble[index]:spall[index-rubble.size()];
    if(b.hook){
        if(b.hanging())masonry::unhook(*this,b);
        masonry::clearGrip(*this,&b);
    }
    if(falling){
        biteRun::roof(*this,contact,b);
        ++roofCatches;lastCatch=time;b.claimed=true;
        flywheel.tension=time-.218f;flywheel.count=0;
        charge=roofRun?1.f:std::min(1.f,charge+.236f);
        emit(Sound::Ratchet,.326f,1.183f,earPan(contact));
        emit(Sound::Ding,.43f,1.26f,earPan(contact));
        notify(roofRun?"空接落瓦！快咬开启，特技充满了":"空接落瓦！快咬开启",1.59f);
    }else if(roofRun&&!b.claimed){
        ++roofScoops;
        // A cracked slab is still one recharge, even if the player can
        // deliberately finish both ends with successive taps.
        for(auto* list:{&rubble,&spall})for(auto& other:*list)
            if(b.site==other.site&&b.piece==other.piece)other.claimed=true;
        charge=1;
        notify("接住落瓦，特技充满了",1.51f);
    }
    if(falling||!masonry::smallerBite(*this,b,contact,aim)){
        b.meal=0;b.caught=contact;b.goal=aim;
        b.fixedGoal=len2(aim-mouth())>.000001f;
    }
    // Re-evaluate both tiers when the bottom changes shape or is eaten.
    masonry::wakePile(*this,b);
    return true;
}
int Game::fallingTarget(V& target)const{
    if(rubble.empty()||!big()||movie.aboard||dropping())return -1;
    V goal=O;
    return rubbleTarget(biteReach(),target,goal,true);
}
bool Game::volley(float reach,bool onStroke){
    V at=O;
    if(!big()||movie.aboard||dropping()||!biteRubble(reach,at,true))return false;
    V d=xy(at-p);
    if(len(d)>.052f&&len(velocity)<.29f){
        lockAngle=atan2f(d.x,d.y);safeTurn=.116f;
    }
    // A tile entering an already open jaw rides the current stroke.
    // Keep both its closing time and the one-stroke counter.
    if(!onStroke){biting=0;++bites;}
    if(firstBite<0)firstBite=time;
    lastBite=at;impact=std::max(impact,.41f);
    prepareCrunch({Sound::Crunch,.447f,.84f,earPan(at)*.61f},false);
    return true;
}
void Game::drawRubble(Shot& out)const{
    masonry::drawDust(*this,out);
    masonry::drawWakes(*this,out);
    masonry::drawChips(*this,out);
    out.catchMark={};out.catchEdge={};
    const auto& hit=shellTap;
    float since=time-hit.hit;
    if(!relaxed&&since>=0&&since<.478f&&len2(hit.at-p)<size*size*5.4f){
        V normal=hit.outward;
        V side=unit(crossp(normal,fabsf(normal.z)>.88f?X:Z));
        V across=crossp(normal,side);
        float s=clamp(size*.186f,.41f,1.86f)*hit.strength;
        for(int i=0;i<5;i++){
            float phase=i*2.4f;
            float fade=1.f-smooth(.09f+.012f*i,.373f+.026f*i,since);
            if(fade<.01f)continue;
            V launch=(normal*(1.18f+.21f*i)+side*sinf(phase)*1.53f+across*cosf(phase)*1.71f+Z*.84f)*sqrtf(s);
            V q=hit.at+(hit.drift+launch)*since-Z*(4.905f*since*since)+normal*(s*.033f);
            if(q.z<fracture::bed(q))continue;
            M part=trans(q)*rz(phase+since*8.13f)*ry(phase+since*16.31f)*scale(s*fade*(.19f+.028f*i));
            out.moving.add(hit.wood?scene->plankEnd:scene->roofChip,part);
        }
    }
    // A tap can be buffered through the return stroke. Don't blink the
    // target on each automatic stroke while the same edge stays in reach.
    V target=O;
    int id=fallingTarget(target);
    const auto* marked=id<0?nullptr:id<int(rubble.size())?&rubble[id]:&spall[id-rubble.size()];
    for(const auto* list:{&rubble,&spall})for(const auto& b:*list){
        if(len2(b.center-p)>camera.farZ*camera.farZ)continue;
        float pull=b.meal>=0?smooth(.011f,.248f,b.meal):0;
        float shrink=b.meal>=0?1-smooth(.0f,.224f,b.meal):1-smooth(b.ttl-.66f,b.ttl,b.age);
        if(shrink<.012f)continue;
        V center=b.center;
        if(b.meal>=0){
            // Pull at the bitten corner first. No snap to centre on contact.
            V end=b.goal;
            if(!b.fixedGoal){
                V follow=mouth()-end;
                end+=follow*(pull*std::min(1.f,.23f*size/std::max(.001f,len(follow))));
            }
            center=mix(b.caught,end,pull)+(b.center-b.caught)*shrink;
            center.z+=.12f*size*sinf(pi*pull);
        }else if(shrink<1&&b.wet<0){
            center.z=mix(ground(center.y),center.z,shrink);
        }
        M frame=trans(center)*b.axes*scale(b.scale*shrink)*trans(-b.local);
        auto& cut=cutPattern(b.site);
        if(b.pin)masonry::drawJoint(*this,out,b);
        if(b.jaw){
            const auto& bite=*b.jaw;
            float t=clamp((b.age-bite.start)/bite.duration);
            float bend=sinf(pi*t);
            float intake=smooth(.077f,1.f,t);
            float amount=1-smooth(.083f,.994f,t);
            V follow=bite.fixedGoal?O:mouth()-bite.goal;
            V end=bite.goal+follow*std::min(1.f,.381f*size/std::max(.001f,len(follow)));
            V lip=mix(bite.point,end,intake);
            lip+=Z*(size*(relaxed?.053f:.113f)*bend);
            M swing=fracture::turn(bite.axis,(relaxed?.162f:.612f)*bend);
            if(amount>.009f)out.carvings.push_back({bite.piece,
                trans(lip)*swing*scale(amount)*trans(-bite.point)*bite.frame,{1,1,1,2.09375f}});
        }
        int first=int(out.moving.size());
        if(b.shape)out.carvings.push_back({b.shape,frame,{1,1,1,2.09375f}});
        else for(int k=b.piece;k>=0;k=cut.fragments[k].next){
            const auto& d=cut.fragments[k].draw;
            auto tint=d.tint;tint.w=2.09375f;
            out.moving.add(d.mesh,frame*d.transform,tint);
        }
        if(&b==marked){
            out.catchMark=w4(target,1.f);
            out.catchEdge={first,int(out.moving.size())-first,b.shape?int(out.carvings.size())-1:-1};
        }
        if(b.impact>=0&&b.meal<0&&b.wet<0&&out.shadows.size()<20){
            V low=center+b.furthest(-Z)*shrink;
            float near=1-smooth(.04f,.43f*b.radius+.1f,low.z-fracture::bed(low));
            if(near>0.f)out.contact(road(center.x,center.y),.56f*b.radius*shrink*near);
        }
    }
}
}
