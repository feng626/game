#include "Play.hpp"
#include "Breach.hpp"
#include "ChipReturn.hpp"

namespace alley {
namespace {
V corner(const Vertex& t){return v(t.p.x,t.p.y,t.p.z);}
template<class Visit> V surface(V from,size_t count,Visit read){
    V patch=O;
    float cost=1.e9f;
    for(size_t j=0;j+2<count;j+=3){
        V a=read(j),b=read(j+1),c=read(j+2);
        V near=biteskin::onTriangle(from,a,b,c);
        float score=len2(near-from);
        if(score<cost){cost=score;patch=near;}
    }
    return patch;
}
M smallFrame(const Food& f){
    M base=pose(f.p,f.angle);
    if(f.kind==Nut&&f.p.x<-.27f&&f.p.x>-.29f)base=base*trans(Z*.010f)*ry(.86f);
    return base*scale(f.size);
}

// The iris follows the object, not the camera or the direction into which
// the camera is swinging. Look for a new target at most every 80 ms. On a
// real bite the old fixation is interrupted immediately, even while turning.
void trackEyes(Game& g,float dt){
    auto& f=g.feeling;
    if(!g.hasMotion||g.relaxed||dt<=0)return;
    bool caught=f.touch.started>=0&&f.touch.shell==g.body&&g.time-f.touch.started<.19f;
    bool drag=g.tow.active();
    if(drag||caught){
        f.look=drag?g.tow.grab:f.touch.world;
        f.interest=g.time+.065f;
        f.scan=g.time+.057f;
    }else if(g.time>=f.scan){
        f.scan=g.time+.079f;
        V front=heading(g.yaw),side=across(g.yaw);
        float best=3.51f*g.size;
        auto seek=[&](V point,float priority){
            V rel=point-g.p;
            float depth=dotp(rel,front),offset=fabsf(dotp(rel,side));
            if(depth<.04f*g.size||offset>depth+.25f*g.size||fabsf(rel.z)>.91f*g.size)return;
            float cost=(depth+1.18f*offset+.45f*fabsf(rel.z))*priority;
            if(cost>=best)return;
            best=cost;f.look=point;f.interest=g.time+.133f;
        };
        if(g.focusTime>0&&g.focusID>=0&&g.focusID<int(g.town.size())&&!g.gone(g.focusID)){
            const auto& site=g.scene->sites[g.focusID];
            seek(g.nearestEdge(g.focusID,g.p)+Z*std::min(site.half.z,.41f*g.size),.65f);
        }
        if(g.size<1.87f&&!g.onGallery()){
            float range=best*best;
            for(const auto& item:g.food){
                if(item.eaten>=0||len2(item.p-g.p)>range||!g.canEat(item))continue;
                float h=foodR[item.kind]*item.size;
                seek(item.p+Z*h+item.velocity*.041f,1.f);
            }
        }
    }
    V aim=v(clamp(g.steer*1.31f,-.83f,.83f),0,-.035f);
    if(g.time<f.interest){
        V rel=f.look-g.p;
        float ahead=std::max(.223f*g.size,dotp(rel,heading(g.yaw))-.277f*g.size);
        aim.x=clamp(dotp(rel,across(g.yaw))/ahead,-1.f,1.f);
        aim.z=clamp((rel.z-g.size*.233f)/ahead,-.93f,.89f);
        aim.y=1-smooth(.34f*g.size,1.42f*g.size,ahead);
    }
    f.eyes=mix(f.eyes,aim,1.f-expf(-dt*(drag||caught?41.f:21.f)));
}
}
void Game::taste(const Food& f){
    if(!hasMotion||relaxed||f.size<=0)return;
    using G=BiteFeel::Grain;
    float radius=foodR[f.kind]*f.size;
    V point=f.p+Z*radius;
    for(const auto& bit:handful)if(bit.food>=0&&bit.food<int(food.size())&& &food[bit.food]==&f){
        point=bit.patch;break;
    }
    G grain=G::Soft;
    switch(f.kind){
        case Eraser:grain=G::Rubber;break;
        case Pencil:case LegPiece:case RailPiece:grain=G::Fibre;break;
        case Marble:case Button:grain=G::China;break;
        case Nut:case Cap:case Screw:case Spool:case Battery:case Key:case Tin:
        case CableDrum:case Basin:grain=G::Tin;break;
        case Tangerine:case BigOrange:case CartOrange:case FallenMelon:{
            bool melon=f.kind==FallenMelon;
            point=f.p+Z*(radius*(melon?1.f:.92f));
            grain=G::Pulp;
            if(radius>.043f*size)feeling.squeeze(point,radius,mouth(),-heading(yaw),f.velocity,time,melon);
            break;
        }
        default:break;
    }
    float heft=.22f+.78f*smooth(.03f,.27f,radius/size);
    feeling.contact(point,time,body,grain,heft,dotp(point-p,across(yaw))/(.24f*size),false,true);
}
bool Game::carriedSmall(int id)const{
    for(auto& bit:handful)if(bit.food==id)return true;
    return false;
}
void Game::grabSmall(const Food& f){
    // A carried pencil is still marked as moving when eatHeld releases
    // the spring. The contact belongs to that exact release, never to a
    // projectile that happens to cross the jaw several ticks later.
    const float reach=foodR[f.kind]*f.size*1.41f+.004f;
    bool held=tow.locked&&tow.last==time&&len2(lastBite-tow.grab)<1.e-8f&&
              len2(f.p-tow.grab)<reach*reach;
    if(f.p.y>-.1f||f.p.y< -5.18f||fabsf(f.p.x)>2.461f||f.size<=0||
       ((f.thrown||f.rolling)&&!held))return;
    auto item=std::find_if(food.begin(),food.end(),[&](const Food& test){return &test==&f;});
    if(item==food.end())return;
    auto empty=std::find_if(handful.begin(),handful.end(),[](const auto& p){return p.food<0;});
    if(empty==handful.end())return;
    auto& bit=*empty;
    bit={};bit.food=int(item-food.begin());
    bit.mesh=scene->pickups[f.kind];bit.frame=smallFrame(f);bit.lip=mouth();
    auto& mesh=scene->meshes[bit.mesh];
    M inverse=simd_inverse(bit.frame);
    V local=pt(inverse,held?tow.grab:bit.lip);
    V patch=surface(local,mesh.count,[&](size_t j){
        return corner(scene->vertices[scene->indices[mesh.start+j]]);
    });
    bit.patch=pt(bit.frame,patch);lastBite=bit.patch;
    V lift=bit.lip-bit.patch;
    V axis=unit(crossp(bit.patch-pt(bit.frame,mesh.bounds.center()),lift));
    bit.axis=len2(axis)>.5f?axis:across(yaw);
    bit.turn=f.kind==Screw||f.kind==Battery?1.07f:f.kind==Button||f.kind==Cap?.893f:.694f;
    if(f.kind!=Pencil&&f.kind!=Eraser&&f.kind!=Spool)return;
    bool spool=f.kind==Spool;
    V inside=spool?-unit(xy(patch)):X*(local.x<0?1.f:-1.f);
    if(len2(inside)<.5f)inside=X;
    float tilt=clamp(local.y*3.413f,-.253f,.253f);
    V normal=unit(inside+Z*.147f+crossp(inside,Z)*tilt);
    float span=f.kind==Pencil?.033f:.011f;
    float depth=f.kind==Pencil?.021f:.009f;
    V through=spool?Z*.037f-inside*.011f:X*clamp(patch.x+inside.x*depth,-span,span);
    auto pieces=breach::snap(*scene,bit.mesh,patch,normal,through,f.kind==Pencil);
    if(!pieces)return;
    bit.portion=pieces.serving;
    bit.turn=.54f;
    auto& b=bit.offcut;
    masonry::releaseEnd(b,bit.frame,pieces.rest,f.size);
    V outward=unit(vec(bit.frame,inside));
    float side=dotp(outward,across(yaw));
    b.speed=outward*(spool?.212f:.351f)+Z*(spool?.326f:.562f)+xy(velocity)*.13f;
    if(held)b.speed+=f.velocity*.18f;
    b.omega=crossp(outward,Z)*(spool?4.72f:10.8f)+Z*(side*5.43f);
}
void Game::tickSmall(float dt){
    trackEyes(*this,dt);
    for(auto& bit:handful){
        if(bit.food<0)continue;
        bit.age+=dt*jawTempo();
        auto& b=bit.offcut;
        if(!b.shape){if(bit.age>.231f)bit={};continue;}
        b.age+=dt;
        if(b.meal>=0){
            b.meal+=dt;
            if(b.meal>.186f)bit={};
            continue;
        }
        if(b.age>b.ttl){bit={};continue;}
        bool inside=radio::inside(pt(bit.frame));
        float prior=b.impact;
        bool sealed=receiver()&&radioBox.unlatched<0&&pt(bit.frame).y>radio::back;
        masonry::rollEnd(b,dt,inside&&receiver(),sealed);
        if(prior<0&&b.impact>=0&&len2(p-b.center)<1.24f){
            bool copper=bit.mesh==scene->pickups[Spool];
            emit(copper?Sound::Metal:Sound::Clack,.129f,copper?1.45f:1.27f,earPan(b.impactPoint));
        }
    }
}
int Game::smallTarget(float reach,V& tip,V& end,bool precise)const{
    if(size>.96f||reach<.02f||!atShop()||onGallery()||dropping())return -1;
    V lip=mouth(),front=heading(yaw);
    int best=-1;float distance=reach+.016f;
    for(int i=0;i<int(handful.size());i++){
        const auto& bit=handful[i];
        auto& b=bit.offcut;
        if(bit.food<0||!b.shape||b.meal>=0||b.age>b.ttl-.45f||b.impact<0||b.age<.17f)continue;
        if(len2(p-b.center)>(reach+b.radius)*(reach+b.radius)||!bitepath::open(*this,b.center))continue;
        V from=b.local+b.localDir(lip-b.center)/b.scale;
        auto& mesh=*b.shape;
        V q=surface(from,mesh.triangles.size(),[&](size_t i){return corner(mesh.points[mesh.triangles[i]]);});
        V point=b.center+vec(b.axes,(q-b.local)*b.scale);
        if(dotp(xy(point-p),front)<.32f*len(xy(point-p))||len(point-p)>reach)continue;
        if(precise&&(dotp(xy(point-p),front)<.78f*len(xy(point-p))||
                    len2(xy(point-lip))>.098f*size*size||fabsf(point.z-lip.z)>.42f*size))continue;
        if(len(point-lip)>=distance||throughSpeaker(point))continue;
        int budget=8096;
        if(!fracture::clearReturn(*this,-1,lip,point,end,budget))continue;
        distance=len(point-lip);best=i;tip=point;
    }
    return best;
}
bool Game::biteSmall(float reach,V& tip,bool precise){
    V end=O;
    int i=smallTarget(reach,tip,end,precise);
    if(i<0)return false;
    auto& bit=handful[i];auto& b=bit.offcut;
    biteRun::end(*this,tip,b);
    b.meal=0;b.caught=tip;b.goal=end;
    // An optional short spring, distinct from the normal ten-item burst.
    // Never spend its cooldown or reset a longer run. The temporary piece
    // and its short wind disappear together on a return to the journey.
    flywheel.offcut=time;
    emit(Sound::Ratchet,.237f,1.37f,earPan(tip));
    bool copper=bit.mesh==scene->pickups[Spool];
    auto grain=copper?BiteFeel::Grain::Tin:bit.mesh==scene->pickups[Pencil]?
        BiteFeel::Grain::Fibre:BiteFeel::Grain::Rubber;
    feeling.contact(tip,time,body,grain,.36f,dotp(tip-p,across(yaw))/(.24f*size),false,true);
    if(copper)emit(Sound::Metal,.149f,1.32f,earPan(tip));
    else if(bit.mesh==scene->pickups[Pencil])breakSurface(tip,Break::Timber,.128f);
    prepareCrunch({copper?Sound::Clack:Sound::SnapDry,.321f,1.26f,earPan(tip)},false);
    impact=std::max(impact,.241f);
    return true;
}
namespace {
// Interpolate a released end towards its simulated flight without shrinking
// it on the way. After the short shear it is the actual rigid-body transform,
// well before the first legal recatch. No visual force enters the solver.
M unwind(M bent,M free,float carry){
    if(carry<=0)return bent;
    if(carry>=1)return free;
    V x=mix(vec(bent,X),vec(free,X),carry);
    V z=unit(crossp(x,mix(vec(bent,Y),vec(free,Y),carry)));
    if(len2(x)<1.e-9f||len2(z)<.5f)return free;
    x=unit(x);
    auto lengths=[](M f){return v(len(vec(f,X)),len(vec(f,Y)),len(vec(f,Z)));};
    return basis(x,crossp(z,x),z,mix(pt(bent),pt(free),carry))*
           scale(mix(lengths(bent),lengths(free),carry));
}

struct Split {
    M serving,tail;
    V seam=O;
    float release=0;
};
Split deform(const Game::Handful& bit,V patch,ItemType kind,float t){
    const bool spool=kind==Spool,rubber=kind==Eraser;
    // Use exactly the same cut plane as grabSmall. Pin the end opposite
    // the teeth to the surface until the last few fibres give way.
    float side=patch.x<0?1.f:-1.f;
    V inside=spool?-unit(xy(patch)):side*X;
    if(len2(inside)<.5f)inside=X;
    float span=kind==Pencil?.033f:.011f;
    float depth=kind==Pencil?.021f:.009f;
    V seam=spool?Z*.037f-inside*.011f:
           v(clamp(patch.x+side*depth,-span,span),0,rubber?.009f:.0078f);
    const auto& box=bit.offcut.shape->bounds;
    V fixed=spool?inside*.044f:v(side>0?box.h.x:box.l.x,0,box.l.z);
    float part=rubber?.061f:spool?.052f:.041f;
    float load=smooth(.002f,part,t)*(1-smooth(part,part+.044f,t));
    float snap=smooth(part,part+(rubber?.051f:.033f),t);
    V axis=crossp(Z,inside);
    float pitch=spool?.132f:rubber?.193f:.097f;
    M pin=bit.frame*trans(fixed)*fracture::turn(axis,pitch*load)*trans(-fixed);
    if(rubber){
        // The sleeve widens as the two colours flatten underneath it.
        // Give the width back on release so the loose piece springs free.
        float k=1.f-.31f*load;
        pin=pin*trans(fixed)*scale(v(1.f/sqrtf(k),1.f/sqrtf(k),k))*trans(-fixed);
    }
    float kink=load*(rubber?.427f:spool?.192f:.226f);
    M bend=pin*trans(seam)*fracture::turn(axis,kink)*trans(-seam);
    return {bend,pin,seam,snap};
}

void bridge(const Scene& scene,Draws& list,const Split& joint,M serving,M tail,ItemType kind){
    if(joint.release>=1.f||joint.release<=0.f)return;
    V a=pt(serving,joint.seam),b=pt(tail,joint.seam);
    if(len2(a-b)<.000004f)return;
    const float s=len(vec(tail,X)),u=joint.release;
    if(kind==Spool){
        // The copper winding unwinds from two fixed ends and parts at its
        // highest bend. The loop follows the body of the actual spool.
        V n=unit(crossp(b-a,Z));
        if(len2(n)<.5f)n=X;
        V c=mix(a,b,.45f)+(Z*.011f+n*.017f)*s*sinf(pi*u);
        float gauge=.188f*s*(1-smooth(.66f,1.f,u));
        if(gauge>.008f){
            list.add(scene.copperLink,along(a,c)*scale(v(gauge,gauge,len(c-a))));
            list.add(scene.copperLink,along(c,b)*scale(v(gauge,gauge,len(b-c))));
        }
    }else if(kind==Pencil){
        // Short cedar splinters remain attached on alternate sides.
        for(int d:{-1,1}){
            V stem=(d>0?a:b)+vec(tail,v(0,d*.0031f,.0013f));
            V tip=mix(stem,d>0?b:a,.61f);
            float width=.242f*s*(1-smooth(.3f,1.f,u));
            if(width<.01f)continue;
            M blade=along(stem,tip)*ry(-pi*.5f)*scale(v(std::min(.42f*s,len(tip-stem)/.048f),width,width));
            list.add(scene.fx[Chip],blade,{1.41f,1.27f,1.09f,1});
        }
    }else if(kind==Eraser){
        float radius=.0051f*s*(1.f-smooth(.04f,1.f,u));
        if(radius>.0002f)
            list.add(scene.biteDrop,along(a,b)*scale(v(radius,radius,.58f*len(b-a))),
                     {.58f,.43f,.83f,1});
    }
}
}
void Game::drawSmall(Shot& out)const{
    if(out.catchMark.w==2.f){out.catchMark={};out.catchEdge={};}
    const Handful* marked=nullptr;
    if(size<.96f&&atShop()&&!walkingBite&&!didBite&&
       (biting<0||biting>.099f)&&!movie.aboard&&!onGallery()){
        V where=O,goal=O;
        int chosen=smallTarget(biteReach(),where,goal,true);
        if(chosen>=0){marked=&handful[chosen];out.catchMark=w4(where,2.f);}
    }
    for(const auto& bit:handful){
        if(bit.food<0)continue;
        float t=bit.age;
        const auto& b=bit.offcut;
        bool bending=bit.portion&&b.shape&&t<.118f&&b.meal<0&&!relaxed;
        ItemType kind=bit.food<int(food.size())?food[bit.food].kind:ItemTotal;
        M serving=bit.frame;
        Split joint{};
        if(t<.177f){
            V patch=pt(simd_inverse(bit.frame),bit.patch);
            float start=.016f,swallow=.083f;
            if(bit.portion&&!relaxed){
                start=kind==Eraser?.058f:kind==Spool?.048f:.039f;
                swallow=kind==Eraser?.109f:.099f;
                if(bending){
                    joint=deform(bit,patch,kind,t);
                    serving=joint.serving;
                }
            }
            float pull=smooth(start,.176f,t);
            float shrink=1-smooth(swallow,.177f,t);
            float bend=sinf(pi*pull);
            V goal=bit.lip;
            V follow=mouth()-goal;
            goal+=follow*std::min(1.f,.39f*size/std::max(.00001f,len(follow)));
            V point=mix(pt(serving,patch),goal,pull)+Z*(size*(relaxed?.051f:.143f)*bend);
            M swing=fracture::turn(bit.axis,bend*bit.turn*(relaxed?.26f:1.f));
            V shape=v(1,1,1);
            if(!relaxed){
                float press=smooth(.038f,.107f,t)*(1-smooth(.107f,.155f,t));
                if(kind==Cap)shape+=v(.124f,-.113f,-.257f)*press;
                else if(kind==Eraser)shape+=v(.26f,.182f,-.338f)*press;
                else if(kind==Screw||kind==Battery)
                    swing=swing*fracture::turn(unit(vec(serving,X)),(kind==Screw?2.31f:.91f)*pull);
                else if(kind==Button||kind==Nut)
                    swing=swing*fracture::turn(unit(vec(serving,Z)),(kind==Button?1.92f:.69f)*pull);
            }
            M orient=serving;
            orient.columns[3]=w4(O,1);
            serving=trans(point)*swing*orient*scale(shape*std::max(.001f,shrink))*trans(-patch);
            if(bit.portion)out.carvings.push_back({bit.portion,serving});
            else out.moving.add(bit.mesh,serving);
        }
        if(!b.shape)continue;
        float u=b.meal<0?0:smooth(.013f,.184f,b.meal);
        float fade=b.meal>=0?1-smooth(.056f,.182f,b.meal):1-smooth(b.ttl-.45f,b.ttl,b.age);
        if(fade<.009f)continue;
        V point=b.center;
        if(b.meal>=0)point=mix(b.caught,b.goal,u)+(b.center-b.caught)*fade+Z*(size*.092f*sinf(pi*u));
        else point.z*=fade;
        M frame=trans(point)*b.axes*scale(b.scale*fade)*trans(-b.local);
        if(bending){
            frame=unwind(joint.tail,frame,joint.release);
            point=pt(frame,b.local);
            bridge(*scene,out.moving,joint,serving,frame,kind);
        }
        if(&bit==marked)out.catchEdge={0,0,int(out.carvings.size())};
        out.carvings.push_back({b.shape,frame});
        if(point.z<b.radius*2&&out.shadows.size()<Shot::maxContacts)
            out.contact(road(point.x,point.y),b.radius*.84f*fade);
    }
}
}
