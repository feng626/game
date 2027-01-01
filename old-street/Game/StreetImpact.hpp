#pragma once
#include "LooseBoard.hpp"

namespace alley::street {
// A short visual response, sampled at the time of the shot. No secondary
// damage, saved timers or particle allocation. A strike on a fixed object
// travels from its nearest face, not from the player's current position.
struct Impacts {
    struct Hit {
        V foot,right,half;
        float age,reach,power;
    };
    struct Slat {
        V centre,arm,push;
        float inverse;
    };
    static constexpr unsigned taps=6,falls=3;
    std::array<Hit,taps+falls> hits;
    std::array<Slat,6> slats;
    std::array<const masonry::Block*,falls> airborne;
    unsigned count=0,boards=0,landings=0,aloft=0;
    static constexpr float life=.54f;

    explicit Impacts(const Game& g){
        if(g.relaxed||g.streetTime<0)return;
        // Detached members can land well after the player has moved on.
        // Sample the first contact recorded by the solver, never a guessed
        // impact at the old building centre or the new position of the jaw.
        for(const auto& b:g.rubble){
            if(b.meal>=0||b.age>=b.ttl-.66f||b.center.y<0||b.center.y>quay+4)continue;
            if(b.impact>=0){
                float age=b.age-b.impact;
                if(count==falls||age<0||age>=life||b.energy<1.26f)continue;
                float span=clamp(.51f*b.radius,.24f,1.f);
                float energy=clamp((b.energy-1.26f)*.16f);
                float reach=.67f+span*.81f+energy*.46f;
                hits[count++]={b.impactPoint,X,O,age,reach,(.28f+.72f*energy)*span};
            }else if(aloft<falls&&b.age>.061f&&b.rest<.05f&&
                     b.center.z-ground(b.center.y)<b.radius+2.85f&&
                     len2(b.speed)+len2(b.omega)*b.radius*b.radius>.82f){
                airborne[aloft++]=&b;
            }
        }
        landings=count;
        if(g.size>7.25f||g.p.y< -2.f||g.p.y>64.f||fabsf(g.p.x)>15.f)return;
        auto contact=[&](int j){
            const auto& a=g.town[j];
            const float age=g.time-a.hit;
            if(age<0||age>=life||a.hit<0||a.pos.y<=0||a.pos.y>60.f||fabsf(a.pos.x)>10.f)return;
            const auto& s=g.scene->sites[j];
            if(s.moving()||a.hp==goods(s.kind).hp)return;
            float reach,power;
            switch(s.kind){
                case K::Fence:reach=1.95f;power=1.f;break;
                case K::Cart:case K::Stand:case K::Scooter:reach=1.45f;power=.93f;break;
                case K::Bike:case K::Scale:case K::Chair:case K::Box:case K::Stool:
                case K::Pot:case K::Pail:case K::Sign:reach=.97f;power=.77f;break;
                case K::Can:case K::Flask:case K::Melon:case K::Pineapple:
                    reach=.53f;power=.46f;break;
                default:return;
            }
            hits[count++]={a.pos,across(a.yaw),xy(s.half),age,reach,power*(a.gone()?1.f:.56f)};
        };
        // The neighbourhood drops gone lots on refresh. Use the actual
        // swallowed tail for those, even after a move into the next cell.
        for(auto it=g.destroyed.rbegin();it!=g.destroyed.rend()&&count<landings+taps;++it){
            if(g.time-g.town[*it].eaten>=life)break;
            contact(*it);
        }
        if(!g.chips.empty()||(g.focusID>=0&&g.time-g.town[g.focusID].hit<life))for(int j:g.nearby){
            if(count==landings+taps)break;
            if(!g.town[j].gone())contact(j);
        }

        // Only the slats reaching the pavement can brush the plants. Reuse
        // the visible board's axis, including its spin, pitch and street grade.
        if(g.p.y<6.f||g.p.y>22.f)return;
        for(const auto& d:g.debris){
            if(!d.board||d.taken>=0||d.mesh<0||fabsf(d.p.x)<2.79f)continue;
            float rest=d.stopped<0?0:d.age-d.stopped;
            if(rest>=.26f)continue;
            V flow=xy(d.speed);
            float speed=len(flow);
            if(speed<.045f)continue;
            M m=boardPose(g,d,O);
            const auto& bounds=g.scene->meshes[d.mesh].bounds;
            V arm=vec(m,X*(.5f*bounds.size().x));
            float kick=std::min(1.f,speed*.71f+.13f);
            if(d.stopped>=0)kick*=(1-smooth(0,.26f,rest))*cosf(22.f*rest);
            slats[boards++]={pt(m,bounds.center()),arm,flow*(kick/speed),1.f/std::max(.0001f,len2(arm))};
            if(boards==slats.size())break;
        }
    }

    // A finite travel time separates two neighbours' reactions. Keep the
    // shadow class stable when the spring crosses zero on the return stroke.
    void transmit(V4& force,V at,float foot,float rate,bool groundOnly=false)const{
        for(unsigned i=0;i<(groundOnly?landings:count);++i){
            const auto& h=hits[i];
            V d=xy(at-h.foot);
            float limit=foot+h.reach+h.half.x+h.half.y;
            if(len2(d)>limit*limit)continue;
            V right=h.right,along=crossp(Z,right);
            V r=d-right*clamp(dotp(right,d),-h.half.x,h.half.x)
                 -along*clamp(dotp(along,d),-h.half.y,h.half.y);
            float distance=len(r),gap=std::max(.0f,distance-foot);
            if(gap>=h.reach||distance<.001f)continue;
            if(i<landings&&fabsf(at.z-ground(h.foot.y))>.27f+.28f*distance)continue;
            float k=h.power*(1-smooth(.07f,1.f,gap/h.reach));
            if(k<.047f)continue;
            // All neighbours of the same strike move into the shadow pass
            // together, even though the pulse reaches their feet in sequence.
            force.w=1;
            float t=h.age-gap*.061f;
            if(t<=0||t>=.418f)continue;
            float tail=1.f-t/.418f;
            V direction=r/distance;
            float moment=clamp(crossp(direction,d).z*2.4f,-1.f,1.f);
            force.xyz+=v(direction.x,direction.y,moment)*(1.47f*k*tail*tail*sinf(t*rate));
        }
    }

    void brush(V4& force,V base,float scale)const{
        V crown=base+Z*(.359f*scale);
        float reach=.275f*scale+.087f;
        for(unsigned i=0;i<boards;++i){
            const auto& b=slats[i];
            V delta=crown-b.centre;
            V gap=delta-b.arm*clamp(dotp(delta,b.arm)*b.inverse,-1.f,1.f);
            float weight=1-len2(gap)/(reach*reach);
            if(weight<=.032f)continue;
            force.xyz+=b.push*(weight*weight);
            force.w=1;
        }
    }

    // Resolve the nearby edge of the cloth or potted crown against a
    // moving oriented box. Spin at the touched point can outweigh the
    // centre's translation. This never damages or moves a gameplay site.
    void graze(V4& force,V centre,float radius,float canopy=0)const{
        for(unsigned i=0;i<aloft;++i){
            const auto& b=*airborne[i];
            float reach=radius+canopy+b.radius;
            if(len2(centre-b.center)>reach*reach)continue;
            V lever=O;
            if(canopy>0){
                V to=xy(b.closest(centre)-centre);
                float along=std::min(len(to),canopy);
                lever=unit(to)*along+Z*((canopy-along)*.29f);
            }
            V at=centre+lever,touch=b.closest(at),gap=at-touch;
            float strength=1-len2(gap)/(radius*radius);
            if(strength<.045f)continue;
            V speed=b.velocityAt(touch-b.center);
            float closing=dotp(speed,unit(gap));
            if(closing<-.17f)continue;
            V away=unit(xy(at-b.center));
            V flow=xy(speed)+away*(.38f*std::max(.0f,-speed.z));
            float gain=clamp(.31f*len(flow))*strength*strength;
            if(gain<.037f)continue;
            V push=unit(flow)*gain;
            force.xyz+=push+Z*clamp(crossp(lever,push).z,-1.f,1.f);
            force.w=1;
        }
    }
};

// Pivot on the supporting vertex of a turned base. Use its own axes even
// when the lot is a world-space group with a separately rotated mesh.
inline M rock(M root,V push,float radius,float bottom,int sides,float radians){
    float strength=std::min(1.f,len(push));
    if(strength<.001f)return root;
    V local=vec(simd_transpose(root),push);
    float a=atan2f(local.y,local.x);
    float step=tau/sides,angle=roundf(a/step)*step;
    V pivot=v(radius*cosf(angle),radius*sinf(angle),bottom);
    return root*trans(pivot)*rz(a)*ry(radians*strength)*rz(-a)*trans(-pivot);
}

inline M balance(M root,K kind,V push){
    switch(kind){
        case K::Can:return rock(root,push,.080f,.002f,22,.151f);
        case K::Pail:return rock(root,push,.136f,0,20,.098f);
        case K::Barrel:return rock(root,push,.333f,-.003f,21,.061f);
        case K::Lamp:{
            V bend=xy(vec(simd_transpose(root),push))*.011f;
            return root*basis(X,Y,Z+bend);
        }
        case K::Pot:return rock(root,push,.104f,0,20,.089f);
        case K::Bike:{
            // Both tyre contacts lie on local X. A gust along the bicycle
            // should leave it upright, even on the opposite pavement.
            float side=dotp(unit(vec(root,Y)),push);
            return root*rx(-.067f*clamp(side,-1.f,1.f));
        }
        case K::Scale:{
            V bend=xy(vec(simd_transpose(root),push))*.026f;
            return root*basis(X,Y,Z+bend,-.0075f*bend);
        }
        default:return root;
    }
}
}
