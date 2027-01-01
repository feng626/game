#include "CrashLife.hpp"
#include "ChipHull.hpp"
#include "Breach.hpp"
#include "BiteSkin.hpp"
#include <bit>

namespace alley::crashlife {
using masonry::Block;
using masonry::Stock;

static float rounding(const Block& b){return std::min(.53f*b.half.x,.176f*b.half.z);}

// The axle stays in lot X. At a bank, a support point moves across the
// rounded shoulder and onto the sidewall. The contact depends on axle tilt
// and road grade, never on which way a tread block happened to rotate.
float tread(Block& b,V& hit,bool reverse){
    float r=b.half.z;
    if(b.center.z-b.radius>ground(b.center.y)+.17f+.29f*b.radius)return 0.f;
    V axle=vec(b.axes,X);
    float grade=descent(b.center.y);
    V n=v(0,-sinf(grade),cosf(grade));
    float slope=dotp(n,axle);
    V radial=axle*slope-n;
    float radialLen=len(radial);
    float shoulder=rounding(b);
    float peak=0.f,lift=0.f,load=0.f;
    // One normal impulse followed by the tangential impulse at the same
    // point. A horizontal shove on a stopped rim can start it spinning.
    auto patch=[&](V arm){
        V at=b.center+arm;
        if(at.y>=quay)return;
        float depth=fracture::bed(at)-at.z;
        if(depth<-.0014f)return;
        lift=std::max(lift,depth);
        float closing=-dotp(n,b.velocityAt(arm));
        if(closing<=0.f)return;
        if(closing>peak){peak=closing;hit=at;}
        float rebound=.39f*smooth(.53f,1.68f,closing);
        float normal=(1.f+rebound)*closing/b.weightAt(arm,n);
        b.kick(arm,n*normal);
        load+=normal;
        V drift=b.velocityAt(arm);
        V skid=drift-n*dotp(n,drift);
        float slip=len(skid);
        if(slip<.0001f)return;
        V braking=-skid/slip;
        b.kick(arm,braking*std::min(.79f*normal,slip/b.weightAt(arm,braking)));
    };
    if(radialLen>.00001f){
        V edge=radial*((r-shoulder)/radialLen)-n*shoulder;
        V width=axle*(b.half.x-shoulder);
        if(reverse)width=-width;
        patch(edge-width);
        patch(edge+width);
    }
    if(radialLen<.26f){
        // Once the hub tips over, let the rim lie flat without choosing an
        // arbitrary radial direction when the road normal is the axle.
        V face=-axle*copysignf(b.half.x-shoulder,slope)-n*shoulder;
        for(int i=0;i<4;++i){
            int k=reverse?3-i:i;
            V spoke=vec(b.axes,(k&1)?Y:Z);
            patch(face+spoke*((k&2)?r-shoulder:shoulder-r));
        }
    }
    b.center.z+=lift;
    if(load>0.f){
        // Rolling resistance scales with the impulse actually supported,
        // so the solver's extra contact passes do not multiply damping.
        float roll=dotp(b.omega,axle);
        float drag=load*r*b.invMoment.x*(.054f+.19f*slope*slope);
        b.omega-=axle*clamp(roll,-drag,drag);
    }
    return peak;
}

// Same market inventory and rolling model as Game::fruitContacts. The
// moving tyre uses the original displace slot, including after its first
// bounce. Resolve a sphere against the rounded cylinder, not against an
// empty corner of the spinning box. The axle receives the reaction too.
void rollFruit(Game& g,Block& b){
    if(b.stock!=Stock::Tyre||b.meal>=0||b.wet>=0||b.hanging()||
       b.center.z-ground(b.center.y)>b.radius+1.56f||len2(b.speed)<.64f)return;
    V axle=vec(b.axes,X);
    float bevel=rounding(b),width=b.half.x-bevel,outer=b.half.z-bevel;
    int budget=3;
    for(int i=0;i<int(g.food.size());++i){
        auto& f=g.food[i];
        if(f.eaten>=0||(f.kind!=CartOrange&&f.kind!=FallenMelon)||
           (g.tow.kind==Tow::Fruit&&g.tow.id==i)||g.goldOrange(i))continue;
        bool melon=f.kind==FallenMelon;
        float r=(melon?.199f:foodR[f.kind])*f.size;
        V d=f.p+Z*r-b.center;
        if(r<.014f||len2(d)>(b.radius+r)*(b.radius+r))continue;
        float side=dotp(d,axle);
        V radial=d-axle*side;
        V core=axle*clamp(side,-width,width)+radial*std::min(1.f,outer/std::max(.0001f,len(radial)));
        V gap=d-core;
        if(len2(gap)>(r+bevel)*(r+bevel)||len2(gap)<1.e-10f)continue;
        V n=unit(gap);
        V arm=core+n*bevel;
        // The road carries the downward component of a push. Let a
        // grounded orange roll away instead of forcing it through the kerb.
        if(!f.thrown&&n.z<0.f)n=unit(xy(n));
        float closing=dotp(b.velocityAt(arm)-f.velocity,n);
        if(closing<.097f)continue;
        float mass=r*r*r;
        float delta=closing*(melon?1.38f:1.512f)/(1.f+mass*b.weightAt(arm,n));
        if(len2(f.velocity+n*delta)>6.38f*6.38f){
            float along=dotp(f.velocity,n);
            float room=6.38f*6.38f-len2(f.velocity-n*along);
            if(room<=0.f)continue;
            delta=std::min(delta,sqrtf(room)-along);
            if(delta<=0.f)continue;
        }
        f.velocity+=n*delta;
        f.rolling=true;
        if(f.velocity.z>.26f)f.thrown=true;
        b.kick(arm,-n*(delta*mass));
        if(!--budget)break;
    }
}

namespace {
bool vehicle(K k){
    return k==K::Post||k==K::Ice||k==K::Car||k==K::Bus||
           k==K::Tram||k==K::Scooter;
}
bool woody(K k){return k==K::Tree||k==K::Banyan||k==K::Pole;}

// Keep the source lot and the source slot for the existing reach,
// occlusion, grip and power solvers. All transforms stay in lot space.
Block released(const Game& g,const FlyingPiece& c,Bounds bounds,Stock stock,float life){
    Block b;
    b.site=c.site;b.piece=c.fragment;b.stock=stock;
    b.scale=g.scene->sites[c.site].scale;
    b.axes=basis(unit(vec(c.initial,X)),unit(vec(c.initial,Y)),unit(vec(c.initial,Z)));
    b.local=bounds.center();
    b.center=pt(c.initial,b.local);
    b.half=simd_max(bounds.size()*(b.scale*.5f),v(.006f,.006f,.006f));
    b.radius=len(b.half);
    b.ttl=life;
    b.issued=b.split=b.collateral=true;
    b.claimed=g.roofRun;
    return b;
}
void mass(Block& b,float weight){
    b.invMass=1.f/std::max(.004f,weight);
    V d=b.half*b.half;
    b.invMoment=3.f*b.invMass/(d.yzx+d.zxy);
}

bool freeWheel(Game& g,const FlyingPiece& c,const CutPiece& cell,V hit){
    // Saloon wheels are baked into its body. Only the separate, complete
    // wheel that this cut released can ever leave the vehicle as a tyre.
    if(cell.draw.mesh!=g.scene->wheel||cell.next>=0)return false;
    if(fabsf(unit(vec(cell.draw.transform,Z)).x)<.998f)return false;
    Block b=released(g,c,cell.bounds,Stock::Tyre,4.19f);
    b.local=pt(cell.draw.transform);
    b.center=pt(c.initial,b.local);
    float r=len(vec(cell.draw.transform,Y))*wheelR*b.scale;
    if(r<.102f||r>.81f||b.half.x>.68f*r)return false;
    // The central boss projects farther than the tyre. The hub is not
    // the support on a turn; use the actual moulded shoulder width.
    b.half=v(.321f*r,r,r);
    b.radius=len(b.half);
    b.invMass=1.f/(1.47f*r*r*r);
    float axial=.705f*r*r,transverse=.5f*axial+b.half.x*b.half.x/3.f;
    b.invMoment=v(1.f/axial,1.f/transverse,1.f/transverse)*b.invMass;
    V axle=vec(b.axes,X),forward=vec(b.axes,Y);
    V out=axle*(b.local.x<0.f?-1.f:1.f);
    // The bite end and the player's incident velocity determine which
    // way along the road the wheel runs. Keep spin and travel coupled.
    float fore=dotp(forward,b.center-hit);
    float push=clamp(dotp(g.velocity,forward),-3.62f,3.62f);
    float shove=.56f*push+1.45f*clamp(fore/(2.f*r),-1.f,1.f)+.24f*dotp(c.speed,forward);
    float sign=fabsf(shove)>.17f?shove:dotp(forward,heading(g.yaw));
    float run=copysignf(clamp(.78f+fabsf(shove),.86f,std::min(3.37f,10.9f*r)),sign);
    float force=g.relaxed?.77f:1.f;
    run*=force;
    float lateral=clamp(.88f+.23f*dotp(c.speed,out),.58f,1.65f);
    b.speed=forward*run+out*(lateral*force)+Z*(force*clamp(.65f+1.43f*r,.78f,1.34f));
    // A world-up launch has a component along a sloping chassis. Likewise
    // world yaw adds spin when the axle is banked. Keep the launch and
    // transverse tumble, solving only the axle component so the bottom
    // of the tyre has zero longitudinal slip at release.
    V tumble=crossp(Z,out)*(.87f*force)+Z*(.16f*run);
    float roll=-dotp(b.speed,forward)/r;
    b.omega=tumble+axle*((roll-dotp(tumble,axle))/len2(axle));
    g.spall.push_back(std::move(b));
    return true;
}

// Walk only the end of the chip stream belonging to this cut. A preceding
// bite on the same site can still have a negative release age.
struct Fresh {
    std::array<int,32> slots{};
    int count=0;
    uint32_t spent=0;
    Fresh(const Game& g,int j,uint32_t detached){
        auto& cut=g.cutPattern(j);
        for(size_t i=g.chips.size();i>0&&count<int(slots.size());){
            const auto& c=g.chips[--i];
            if(c.site!=j||c.age>=0.f||c.water)break;
            auto bit=cut.fragments[c.fragment].bit;
            if(!(detached&bit))break;
            slots[count++]=int(i);
            detached&=~bit;
            if(!detached)break;
        }
    }
    bool available(const FlyingPiece& c,uint32_t bit)const{
        // Preserve the old retained bite, the actual tooth fold and at
        // least one fresh mouthful. No owner may be consumed twice.
        return !(bit&spent)&&std::popcount(spent)+1<count&&
            !(c.hull&&(c.hull->offered||c.hull->relief||c.hull->taken>=0.f));
    }
    void retire(Game& g,const CutPattern& cut)const{
        if(!spent)return;
        // slots are in descending order, so these erasures are stable.
        for(int k=0;k<count;k++){
            int at=slots[k];
            if(cut.fragments[g.chips[at].fragment].bit&spent)g.chips.erase(g.chips.begin()+at);
        }
    }
};

void axlePart(Game& g,const CutPattern& cut,Fresh& fresh,V hit,uint32_t bitten){
    if(g.spall.size()>=masonry::flakeLimit-3)return;
    int tyres=0;
    for(const auto& f:g.spall)tyres+=f.stock==Stock::Tyre;
    if(tyres>=(g.compact?2:3))return;
    int selected=-1;
    float best=1.e8f;
    for(int k=0;k<fresh.count;k++){
        auto& c=g.chips[fresh.slots[k]];
        auto& cell=cut.fragments[c.fragment];
        if(cell.draw.mesh!=g.scene->wheel||cell.next>=0||!fresh.available(c,cell.bit))continue;
        float d=len2(c.origin-hit)+(cell.bit==bitten?4.f:0.f);
        if(d<best){selected=fresh.slots[k];best=d;}
    }
    if(selected<0)return;
    auto& c=g.chips[selected];
    auto& cell=cut.fragments[c.fragment];
    if(freeWheel(g,c,cell,hit))fresh.spent|=cell.bit;
}

V position(const Vertex& t){return v(t.p.x,t.p.y,t.p.z);}
V normal(const Vertex& t){return v(t.n.x,t.n.y,t.n.z);}
void place(Vertex& t,V q,V n){
    t.p={q.x,q.y,q.z};t.n={n.x,n.y,n.z};
}
struct Pane {
    uint32_t first=0,count=0;
    float best=1.e8f;
    V outward=O;
    bool owns(uint32_t i)const{return i>=first&&i<first+count;}
};

// Builder::shell gives a bevelled window eight consecutive rings, then
// two independent cap fans. A grid cut interpolates *new* vertex indices
// and new end faces. Never put half of a window back together, or borrow
// the mirrored window on the other side. This also excludes slider decals.
bool wholeGlass(const Scene& s,uint32_t start,uint32_t count){
    if(count%48)return false;
    uint32_t n=count/48;
    if(n<12||n>40)return false;
    auto ix=s.indices.data()+start;
    uint32_t base=ix[0];
    for(uint32_t i=0;i<42*n;i++)if(ix[i]-base>=8*n)return false;
    for(uint32_t face=0;face<2;++face){
        uint32_t fan=base+8*n+face*(n+1);
        for(uint32_t i=0;i<n;++i){
            auto k=ix+42*n+3*(face*n+i);
            if(k[0]!=fan||k[1]!=fan+1+i||k[2]!=fan+1+(i+1)%n)return false;
        }
    }
    return true;
}
Pane nearestGlass(const Scene& s,const CutPiece& f,V at){
    const auto& m=s.meshes[f.draw.mesh];
    Pane pane;
    auto point=[&](uint32_t i)->const Vertex&{return s.vertices[s.indices[i]];};
    for(uint32_t i=m.start,end=m.start+m.count;i<end;){
        const auto& t=point(i);
        if((t.params&255u)!=Glass){i+=3;continue;}
        uint32_t first=i;
        do{i+=3;}while(i<end&&(point(i).params&255u)==Glass&&
                       ((point(i).color^t.color)&0xffffffu)==0);
        if(!wholeGlass(s,first,i-first))continue;
        // The two centres give both the true thickness and the normal
        // of a sloped windscreen, even when its panel is already tilted.
        uint32_t n=(i-first)/48;
        V a=pt(f.draw.transform,position(point(first+42*n)));
        V z=pt(f.draw.transform,position(point(first+45*n)));
        V centre=(a+z)*.5f;
        if(len2(z-a)<.00012f||len2(z-a)>.011f)continue;
        V out=unit(z-a);
        if(dotp(out,xy(centre))<0.f)out=-out;
        // A strike against the near-side waist cannot extract the pane
        // facing away on the opposite flank just because its mesh is cheap.
        if(fabsf(out.z)>.4f||dotp(xy(at),out)<-.13f)continue;
        float cost=len2(centre-at);
        if(cost<pane.best)pane={first,i-first,cost,out};
    }
    return pane;
}

// Bend the stamped sheet, gasket and edge stripes together. The gradient
// transports each original normal through the indentation, so the lip
// catches a moving highlight without a duplicate surface over the paint.
struct Press {
    V centre=O,out=O,right=O,up=O;
    float depth=0.f;
    bool locate(const Scene& s,const CutPiece& f,V tooth,float span){
        const auto& mesh=s.meshes[f.draw.mesh];
        float best=span*span*.29f;
        for(uint32_t i=mesh.start;i<mesh.start+mesh.count;i+=3){
            unsigned kind=s.vertices[s.indices[i]].params&255u;
            if(kind!=Enamel&&kind!=BrightMetal&&kind!=WornSteel)continue;
            V a=biteskin::at(s,f.draw,i),b=biteskin::at(s,f.draw,i+1),c=biteskin::at(s,f.draw,i+2);
            V n=crossp(b-a,c-a);
            if(len2(n)<.0000001f)continue;
            n=unit(n);
            if(fabsf(n.z)>.72f)continue;
            V near=biteskin::onTriangle(tooth,a,b,c);
            // Prefer broad bodywork over small chromed pins on the same face.
            float cost=len2(near-tooth)+(kind==Enamel?0.f:.011f*span*span);
            if(cost>=best)continue;
            best=cost;
            centre=near;
            out=dotp(xy(near),n)<0.f?-n:n;
        }
        if(len2(out)<.8f)return false;
        V lateral=unit(crossp(Z,out));
        float sign=dotp(centre,lateral)<0.f?-.217f:.217f;
        V ridge=unit(lateral+Z*sign);
        float w=clamp(span*.196f,.247f,.78f);
        right=ridge/w;
        up=unit(crossp(out,ridge))/(1.37f*w);
        depth=clamp(w*.211f,.038f,.146f);
        return true;
    }
    // A broad door can be just two triangles. When all its vertices are
    // outside the dent a vertex-only press leaves the centre pristine.
    // Add a sample INSIDE each affected face, biased a little away from
    // its edges. Neighbouring panels retain exactly the same seam and UVs.
    void refine(Carving& surface)const{
        if(depth<=0.f)return;
        float width2=1.f/len2(right);
        auto& points=surface.points;
        auto& ix=surface.triangles;
        size_t before=ix.size();
        int left=32;
        for(size_t i=0;i<before&&left&&points.size()<6144u;i+=3){
            uint32_t ia=ix[i],ib=ix[i+1],ic=ix[i+2];
            auto& a=points[ia];auto& b=points[ib];auto& c=points[ic];
            auto kind=a.params&255u;
            if(kind!=Enamel&&kind!=BrightMetal&&kind!=WornSteel)continue;
            V p=position(a),q=position(b),r=position(c);
            V lo=simd_min(p,simd_min(q,r)),hi=simd_max(p,simd_max(q,r));
            if(len2(hi-lo)<.41f*width2||len2(centre-simd_clamp(centre,lo,hi))>.41f*width2)continue;
            V n=crossp(q-p,r-p);
            float area=len2(n);
            if(area<.00056f*width2*width2||fabsf(dotp(n,out))<.57f*sqrtf(area))continue;
            V near=biteskin::onTriangle(centre,p,q,r);
            if(len2(near-centre)>.41f*width2)continue;
            float v1=clamp(dotp(n,crossp(near-p,r-p))/area);
            float v2=clamp(dotp(n,crossp(q-p,near-p))/area,0.f,1.f-v1);
            V w=v(1.f-v1-v2,v1,v2)*.91f+.03f;
            Vertex t=a;
            place(t,p*w.x+q*w.y+r*w.z,unit(normal(a)*w.x+normal(b)*w.y+normal(c)*w.z));
            t.uv=a.uv*w.x+b.uv*w.y+c.uv*w.z;
            float ao=(a.color>>24)*w.x+(b.color>>24)*w.y+(c.color>>24)*w.z;
            t.color=(uint32_t(ao+.5f)<<24)|rgb(color(a.color)*w.x+color(b.color)*w.y+color(c.color)*w.z);
            // Curvature/wear is encoded on the original bevel, not on
            // this new sample. The strain below sets its true roughness.
            t.params&=0x00ffffffu;
            uint32_t id=uint32_t(points.size());
            points.push_back(t);
            ix[i+2]=id;
            ix.insert(ix.end(),{ib,ic,id,ic,ia,id});
            --left;
        }
    }
    float bend(Vertex& t)const{
        if(depth<=0.f)return 0.f;
        V d=position(t)-centre;
        V into=out*(.207f/depth);
        V u=v(dotp(d,right),dotp(d,up),dotp(d,into));
        V q=v(1,1,1)-u*u;
        if(simd_any(q<=0.f))return 0.f;
        float product=q.x*q.y*q.z;
        float sink=depth*product*product;
        V grad=(-4.f*depth*product)*(right*(u.x*q.y*q.z)+
                up*(u.y*q.z*q.x)+into*(u.z*q.x*q.y));
        V n=normal(t);
        n=unit(n+grad*(dotp(n,out)/(1.f-dotp(grad,out))));
        place(t,position(t)-out*sink,n);
        // Only the most strained enamel loses its polished finish.
        if((t.params&255u)==Enamel){
            float rub=smooth(.17f,.35f,len(grad));
            int wear=std::max(int(t.params>>24),int(241*rub));
            int rough=std::max(int((t.params>>8)&255u),int(157*rub));
            t.params=(t.params&0x00ff00ffu)|(uint32_t(wear)<<24)|(uint32_t(rough)<<8);
        }
        return sink;
    }
};

// Vertices in the cut grid are shared with other lots. Copy only this
// cell, only on contact. Index reuse also bounds the transient GPU upload.
struct Skin {
    Carving metal,glass;
    float dent=0;
    struct Ref {uint32_t key=UINT32_MAX,value=0;};
    template<class Stamp>
    bool gather(const Scene& s,const CutPiece& f,const Stamp& press,Pane pane){
        const auto& m=s.meshes[f.draw.mesh];
        const auto& d=f.draw;
        M n=simd_transpose(simd_inverse(d.transform));
        bool tint=len2(d.tint.xyz-v(1,1,1))>.000001f;
        uint32_t capacity=std::bit_ceil(std::clamp(2u*m.count,64u,16384u));
        std::vector<Ref> seen(capacity);
        constexpr bool sheet=requires {press.refine(metal);};
        metal.triangles.reserve(m.count-pane.count+(sheet?192:0));
        metal.points.reserve(std::min(6144u,m.count/2+(sheet?32:0)));
        glass.triangles.reserve(pane.count);
        glass.points.reserve(pane.count/4);
        for(uint32_t i=m.start;i<m.start+m.count;++i){
            bool panePoint=pane.owns(i);
            auto& part=panePoint?glass:metal;
            uint32_t id=s.indices[i];
            uint32_t key=id*2u+uint32_t(panePoint);
            uint32_t k=((key*2654435761u)>>std::countl_zero(capacity-1))&(capacity-1);
            while(seen[k].key!=UINT32_MAX&&seen[k].key!=key)k=(k+1)&(capacity-1);
            auto& ref=seen[k];
            if(ref.key==UINT32_MAX){
                if(part.points.size()>=6144u)return false;
                ref={key,uint32_t(part.points.size())};
                Vertex t=s.vertices[id];
                place(t,pt(d.transform,position(t)),unit(vec(n,normal(t))));
                if(tint)t.color=(t.color&0xff000000u)|rgb(color(t.color)*d.tint.xyz);
                if(panePoint)part.bounds.add(position(t));
                part.points.push_back(t);
            }
            part.triangles.push_back(ref.value);
        }
        if constexpr(sheet)press.refine(metal);
        for(auto& t:metal.points){
            dent=std::max(dent,press.bend(t));
            metal.bounds.add(position(t));
        }
        return !metal.triangles.empty()&&(!glass.triangles.empty()||dent>.009f);
    }
};

// One contact line crosses the real pane, including its bevels. The
// laminated halves move together until the existing impact solver cleaves
// them. SplitGlaze on the two new rims carries the edge through both cuts.
CarvingPtr scorePane(const Game& g,const FlyingPiece& c,Carving glass,V out,V hit){
    auto original=std::make_shared<Carving>(std::move(glass));
    V centre=original->bounds.center(),side=unit(crossp(Z,out));
    V high=unit(crossp(out,side));
    float sign=dotp(hit-centre,side)*dotp(hit-centre,high)<0.f?1.f:-1.f;
    V line=unit(side+high*(.68f*sign));
    V point=centre+line*clamp(.16f*dotp(hit-centre,line),-.117f,.117f);
    auto scored=breach::cleave(*g.scene,g.cutPattern(c.site),c.fragment,original,point,line);
    if(!scored)return original;
    auto sheet=std::make_shared<Carving>();
    sheet->points.reserve(scored.serving->points.size()+scored.rest->points.size());
    sheet->triangles.reserve(scored.serving->triangles.size()+scored.rest->triangles.size());
    V axis=unit(crossp(line,out));
    for(int k:{-1,1}){
        const auto& half=k<0?*scored.serving:*scored.rest;
        uint32_t base=uint32_t(sheet->points.size());
        M deflect=fracture::turn(axis,.023f*k);
        for(auto t:half.points){
            V q=point+vec(deflect,position(t)-point)+line*(.0039f*k);
            place(t,q,vec(deflect,normal(t)));
            sheet->points.push_back(t);sheet->bounds.add(q);
        }
        for(uint32_t i:half.triangles)sheet->triangles.push_back(base+i);
    }
    return sheet;
}

// Hinge the original member on the remaining support. A second bite
// through that support lets go immediately through Solver::advance.
void hinge(Block& b,V pivot,V out,float turn,float delay,float hold,uint32_t bearing=0){
    if(len2(xy(out))<.001f)return;
    auto pin=std::make_shared<masonry::Fulcrum>();
    pin->pivot=pivot;pin->arm=b.center-pivot;
    pin->axis=unit(crossp(Z,out));pin->axes=b.axes;
    pin->delay=delay;pin->release=delay+hold;pin->turn=turn;
    pin->bearing=bearing;
    b.pin=std::move(pin);
}
float clearance(const Block& b){
    float gap=1.e6f;
    for(int i=0;i<8;i++){
        V p=b.center+vec(b.axes,b.half*v(i&1?1:-1,i&2?1:-1,i&4?1:-1));
        gap=std::min(gap,p.z-fracture::bed(p));
    }
    return gap;
}

bool panel(Game& g,const FlyingPiece& c,const CutPiece& f,V hit,Pane pane){
    const auto& lot=g.scene->sites[c.site];
    auto tooth=pt(simd_inverse(c.initial),hit);
    Press press;
    if(!press.locate(*g.scene,f,tooth,lot.need()/lot.scale)&&!pane.count)return false;
    Skin skin;
    if(!skin.gather(*g.scene,f,press,pane))return false;
    auto plate=released(g,c,skin.metal.bounds,Stock::Frame,3.37f);
    if(plate.radius<.154f||plate.radius>1.08f*g.size||clearance(plate)<-.26f)return false;
    plate.shape=std::make_shared<Carving>(std::move(skin.metal));
    V out=unit(xy(vec(plate.axes,pane.count?pane.outward:press.out)));
    V along=crossp(Z,out);
    // A corner tears away sooner than the heavier centre of the panel.
    float edge=clamp(dotp(plate.center-hit,along)/plate.radius,-1.f,1.f);
    float gain=g.relaxed?.67f:1.f;
    float inertia=clamp(sqrtf(plate.radius),.42f,1.63f);
    V a=plate.half;
    float kg=std::max(.046f,(a.x*a.y+a.x*a.z+a.y*a.z)*.34f);
    mass(plate,kg);
    plate.speed=(out*(.91f+.23f*inertia)+along*(.76f*edge)+.118f*c.speed)*gain;
    plate.speed.z=.346f;
    V hingeArm=vec(plate.axes,Z)*plate.half.z;
    V lever=plate.closest(hit)-plate.center;
    plate.omega=unit(crossp(lever,out))*(1.13f*gain/inertia);
    float limit=clamp(clearance(plate)/(.14f+plate.radius),0.f,.16f);
    if(limit>.012f){
        V foot=plate.center-hingeArm;
        hinge(plate,foot,out,gain*limit,.033f,.112f+.043f*inertia);
    }
    if(pane.count){
        // The pressure drives the pane clear of the seal. Keep the original
        // centre-of-mass velocity while sharing the impulse with the door.
        auto scored=scorePane(g,c,std::move(skin.glass),pane.outward,tooth);
        Block sheet=released(g,c,scored->bounds,Stock::Pane,2.79f);
        sheet.shape=std::move(scored);
        sheet.claimed=true;
        float portion=clamp(.074f*sheet.radius/plate.radius,.018f,.096f);
        mass(sheet,kg*portion);mass(plate,kg*(1.f-portion));
        V separate=(out*(1.66f+.48f*inertia)+along*(.45f*edge)+Z*.41f)*gain;
        sheet.speed=plate.speed+separate*(1.f-portion);
        plate.speed-=separate*portion;
        sheet.omega=along*(2.49f*gain)+Z*(1.42f*edge);
        // Admit the crack for a few frames before the glass leaves the sash.
        hinge(sheet,sheet.center-vec(sheet.axes,Z)*sheet.half.z,
              out,.047f*gain,.025f,.061f);
        g.spall.push_back(std::move(sheet));
    }
    g.rubble.push_back(std::move(plate));
    return true;
}

void bodywork(Game& g,const CutPattern& cut,Fresh& fresh,int site,V hit,uint32_t bitten){
    if(g.rubble.size()>=masonry::limit-4)return;
    auto k=g.scene->sites[site].kind;
    if(k!=K::Car&&k!=K::Post&&k!=K::Ice&&k!=K::Bus&&k!=K::Tram)return;
    int active=0,windows=0;
    for(auto& b:g.rubble){
        if(b.site==site&&b.age<.219f)return;
        if(b.site>=0&&vehicle(g.scene->sites[b.site].kind))++active;
    }
    if(active>=(g.compact?1:2))return;
    for(auto& b:g.spall)windows+=b.stock==Stock::Pane;
    bool window=(k==K::Bus||k==K::Tram)&&windows<2&&g.spall.size()<masonry::flakeLimit-3;
    struct Candidate { int id;float cost; };
    std::array<Candidate,32> choices;
    int n=0;
    // All cells in a cut share the same lot pose, including on slopes.
    V local=pt(simd_inverse(g.chips[fresh.slots[0]].initial),hit);
    for(int i=0;i<fresh.count;i++){
        int id=fresh.slots[i];
        const auto& c=g.chips[id];
        const auto& f=cut.fragments[c.fragment];
        if(!fresh.available(c,f.bit)||f.draw.mesh==g.scene->wheel||f.next>=0)continue;
        const auto& m=g.scene->meshes[f.draw.mesh];
        if(m.film||m.cutout||m.count<66||m.count>(g.compact?12576u:21312u))continue;
        float cost=len2(local-simd_clamp(local,f.bounds.l,f.bounds.h))+
                   .05f*len2(f.pivot-local)+(f.bit==bitten?0.f:.12f);
        choices[n++]={id,cost};
    }
    if(!n)return;
    // Spend the bounded glass search on the struck flank first. Mesh
    // order is by radius and has no relation to the driver's approach.
    std::sort(choices.begin(),choices.begin()+n,[](Candidate a,Candidate b){
        return a.cost<b.cost||(a.cost==b.cost&&a.id<b.id);
    });
    Pane pane;
    int pick=choices[0].id;
    if(window){
        uint32_t budget=g.compact?23552u:46080u;
        for(int i=0;i<n;i++){
            auto& f=cut.fragments[g.chips[choices[i].id].fragment];
            const auto& m=g.scene->meshes[f.draw.mesh];
            if(budget<m.count||f.bounds.h.z<1.59f)continue;
            budget-=m.count;
            auto candidate=nearestGlass(*g.scene,f,local);
            if(candidate.count&&candidate.best<pane.best){pane=candidate;pick=choices[i].id;}
        }
    }
    auto& c=g.chips[pick];auto& f=cut.fragments[c.fragment];
    if(panel(g,c,f,hit,pane))fresh.spent|=f.bit;
}

// A leaf card and a lamp shade can overlap a section of trunk in a box
// test without sharing wood or metal. Partition::split shares real rim
// vertices between adjacent cells. Use that common rim as the hinge.
struct Joint {
    V at=O,plane=Z;
    uint32_t bearing=0;
    void locate(const Game& g,const FlyingPiece& c,const CutPattern& cut){
        auto& s=*g.scene;
        auto& part=cut.fragments[c.fragment];
        auto& m=s.meshes[part.draw.mesh];
        std::vector<uint32_t> points(s.indices.begin()+m.start,s.indices.begin()+m.start+m.count);
        std::sort(points.begin(),points.end());
        points.erase(std::unique(points.begin(),points.end()),points.end());
        uint32_t remaining=12288;
        float best=.0f;
        auto removed=g.town[c.site].removed;
        for(const auto& f:cut.fragments){
            if(f.bit&removed)continue;
            if(simd_any(f.bounds.h+.001f<part.bounds.l)||simd_any(part.bounds.h+.001f<f.bounds.l))continue;
            const auto& other=s.meshes[f.draw.mesh];
            if(remaining<other.count)continue;
            remaining-=other.count;
            Bounds seam;int common=0;
            V first=O,line=O,area=O;
            for(uint32_t k=other.start;k<other.start+other.count;k++){
                auto id=s.indices[k];
                if(id<points.front()||id>points.back()||
                   !std::binary_search(points.begin(),points.end(),id))continue;
                auto material=s.vertices[id].params&255u;
                if(material==Leaf||material==Canopy)continue;
                V q=position(s.vertices[id]),a=pt(f.draw.transform,q);
                if(len2(a-pt(part.draw.transform,q))>.0000001f)continue;
                if(!common)first=a;
                V edge=a-first,span=crossp(line,edge);
                if(len2(span)>len2(area))area=span;
                if(len2(edge)>len2(line))line=edge;
                seam.add(a);++common;
            }
            // Three references to the same endpoint are not a cut face.
            if(common<3||len2(area)<1.e-11f)continue;
            V axis=unit(area);
            if(fabsf(axis.z)<.76f)continue;
            if(axis.z<0.f)axis=-axis;
            V seat=seam.center();
            V centre=pt(c.initial,seat-axis*dotp(seat-first,axis));
            float length=fabsf(centre.z-c.origin.z);
            float width=len(xy(seam.size()));
            if(length<.076f||width<.018f)continue;
            float score=length*std::min(width,.51f)*(centre.z<c.origin.z?1.21f:1.f);
            if(score>best){best=score;at=centre;plane=axis;bearing=f.bit;}
        }
    }
};

// Compression on one side, tension on the other. Leave the shear plane
// fixed at the stump and give only the freed end a permanent set.
struct Flex {
    V foot,dir,plane;
    float reach,amount;
    bool timberJoint;
    float bend(Vertex& t)const{
        V q=position(t),n=normal(t);
        float gap=dotp(plane,q-foot);
        float u=clamp(gap/reach);
        if(timberJoint&&fabsf(gap)<.001f&&(t.params&255u)==Timber&&fabsf(dotp(n,plane))>.99f){
            // Use the actual exposed section, with its existing inset
            // and ambient occlusion. No additional disc across the branch.
            t.params=Mat(0xe2b574,SplitFibre,.45f,.89f).packed();
            t.uv=uv(dotp(q-foot,dir),dotp(q-foot,crossp(Z,dir)))/.45f;
        }
        float tip=amount*u*u;
        V bent=unit(n-plane*(dotp(n,dir)*2.f*amount*u/reach));
        place(t,q+dir*tip,bent);
        return tip;
    }
};

// A detached spray has a real, single source in the cut word. Spread it
// from the limb that released it and let the heavier wood recoil. Do not
// generate another layer of particles, or change the game's random stream.
void shake(Game& g,Block& b,const Fresh& fresh,const CutPattern& cut,V out,uint32_t bitten){
    int left=g.compact?1:2;
    for(int i=0;i<fresh.count&&left;++i){
        auto& c=g.chips[fresh.slots[i]];
        const auto& f=cut.fragments[c.fragment];
        if(c.fragment==b.piece||c.hull||f.bit==bitten||c.origin.z<b.center.z-.16f||
           len2(c.origin-b.center)>25.f)continue;
        auto& m=g.scene->meshes[f.draw.mesh];
        bool canopy=false;
        for(uint32_t j=0;j<std::min(m.count,1440u);j+=3){
            auto surface=g.scene->vertices[g.scene->indices[m.start+j]].params&255u;
            if(surface==Leaf||surface==Canopy){canopy=true;break;}
        }
        if(!canopy)continue;
        V arm=b.closest(c.origin)-b.center;
        V radial=unit(xy(c.origin-b.center)+out*.57f);
        V delta=(radial*1.31f+Z*.45f)*(g.relaxed?.51f:1.f);
        V change=delta-.58f*c.speed;
        c.speed+=change;
        c.axis=unit(crossp(Z,radial)+c.axis*.27f);
        c.spin=clamp(c.spin*.54f,.86f,2.11f);
        c.gravity=6.91f;
        c.duration=clamp(c.duration+.29f,.84f,1.19f);
        c.age=std::max(-.186f,c.age-.039f*left);
        b.kick(arm,-change*(.027f/b.invMass));
        --left;
    }
}

void stalk(Game& g,const CutPattern& cut,Fresh& fresh,int site,V hit,uint32_t bitten){
    if(g.rubble.size()>=masonry::limit-4)return;
    int active=0;
    for(auto& b:g.rubble){
        if(b.site==site&&b.age<.163f)return;
        if(b.site>=0){
            K k=g.scene->sites[b.site].kind;
            if(woody(k)||k==K::Lamp)++active;
        }
    }
    if(active>=(g.compact?1:3))return;
    const auto& lot=g.scene->sites[site];
    bool wood=woody(lot.kind);
    int slot=-1;
    float best=1.e8f;
    for(int i=0;i<fresh.count;i++){
        auto& c=g.chips[fresh.slots[i]];
        auto& f=cut.fragments[c.fragment];
        auto& m=g.scene->meshes[f.draw.mesh];
        if(!fresh.available(c,f.bit)||f.next>=0||m.film||m.cutout||m.count<18||m.count>4728)continue;
        V extent=f.bounds.size()*lot.scale;
        // Air inside a canopy must not become an invisible bumper.
        if(extent.z<.282f||std::max(extent.x,extent.y)>1.61f*extent.z||
           len(extent)>std::min(2.03f*g.size,4.71f))continue;
        if(c.origin.z-fracture::bed(c.origin)<.12f+.43f*extent.z)continue;
        float score=len(c.origin-hit)-.31f*extent.z+(f.bit==bitten?.48f:0.f);
        if(score<best){slot=fresh.slots[i];best=score;}
    }
    if(slot<0)return;
    auto& c=g.chips[slot];
    auto& f=cut.fragments[c.fragment];
    Joint joint;
    if(g.town[site].hp)joint.locate(g,c,cut);
    V out=unit(xy(c.origin-hit)+.39f*heading(g.yaw)+.23f*xy(g.velocity));
    if(len2(out)<.5f)out=heading(g.yaw);
    V foot=f.bounds.center();foot.z=f.bounds.l.z;
    if(joint.bearing)foot=pt(simd_inverse(c.initial),joint.at);
    // The grid planes are oblique. Measure distance from the shared face
    // so even the high corner of the rim stays seated while the tip bows.
    float mid=dotp(f.bounds.center()-foot,joint.plane);
    float reach=mid+copysignf(.5f*dotp(f.bounds.size(),simd_abs(joint.plane)),mid);
    if(fabsf(reach)<.11f)return;
    float gain=g.relaxed?.61f:1.f;
    V local=unit(xy(vec(simd_transpose(c.initial),out)));
    local=unit(local-joint.plane*dotp(local,joint.plane));
    float bend=std::min(.127f,fabsf(reach)*(wood?.067f:.104f))*gain;
    Skin stem;
    if(!stem.gather(*g.scene,f,Flex{foot,local,joint.plane,reach,bend,wood&&joint.bearing},{}))return;
    if((lot.kind==K::Tree||lot.kind==K::Banyan)&&
       std::none_of(stem.metal.points.begin(),stem.metal.points.end(),[](const Vertex& v){
           auto k=v.params&255u;
           return k==Bark||k==Timber||k==SplitFibre;
       }))return;
    auto b=released(g,c,stem.metal.bounds,wood?Stock::Fixture:Stock::End,3.87f);
    b.shape=std::make_shared<Carving>(std::move(stem.metal));
    float clear=clearance(b);
    if(clear<-.034f)return;
    mass(b,clamp(b.half.z*(wood?.196f:.143f),.036f,.51f));
    float side=reach<0.f?-1.f:1.f;
    float rate=gain*clamp(1.38f/b.radius,.74f,3.51f);
    b.speed=out*(.86f*gain)+Z*.041f+c.speed*.116f;
    b.omega=crossp(Z,out)*side*rate;
    if(joint.bearing&&clear>.072f){
        float turn=std::min(wood?.284f:.352f,.421f*clear/b.radius)*gain;
        float time=clamp(.184f*sqrtf(b.radius),.143f,.269f);
        // A falling remnant no longer provides a fixed support. Match the
        // quadratic settling in shiftAt and exit before a visible gap opens.
        const auto& state=g.town[site];
        float sink=fabsf(state.was.z-state.rest.z)*lot.scale;
        if(sink>.035f){
            float support=clamp(state.settle*sqrtf(.035f/sink)-.024f,.017f,time);
            turn*=support/time;
            time=support;
        }
        hinge(b,joint.at,out*side,turn,.024f,time,joint.bearing);
    }
    if(lot.kind==K::Tree||lot.kind==K::Banyan)shake(g,b,fresh,cut,out,bitten);
    g.rubble.push_back(std::move(b));
    fresh.spent|=f.bit;
}
}

void handoff(Game& g,int site,uint32_t detached,V hit,uint32_t bitten){
    const auto& lot=g.scene->sites[site];
    const K kind=lot.kind;
    if(!vehicle(kind)&&!woody(kind)&&kind!=K::Lamp)return;
    if(lot.base.y>quay||g.town[site].pos.y<.32f||lot.scale<.1f||
       std::popcount(detached)<2||g.chips.empty())return;
    auto& cut=g.cutPattern(site);
    Fresh fresh(g,site,detached);
    if(fresh.count<2)return;
    if(vehicle(kind)){
        axlePart(g,cut,fresh,hit,bitten);
        bodywork(g,cut,fresh,site,hit,bitten);
    }else stalk(g,cut,fresh,site,hit,bitten);
    fresh.retire(g,cut);
}
}
