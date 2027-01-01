#include "Play.hpp"
#include "VentureFrame.hpp"
namespace alley::venture {
namespace {
using P=Part;
using S=Substance;
V limitV(V a,float speed){return len2(a)>speed*speed?unit(a)*speed:a;}
M rotation(V axis,float angle){
    if(angle==0)return matrix_identity_float4x4;
    axis=unit(axis);
    return basis(rot(X,axis,angle),rot(Y,axis,angle),rot(Z,axis,angle));
}
void orthogonal(M& m){
    V x=unit(m.columns[0].xyz),z=unit(crossp(x,m.columns[1].xyz));
    m=basis(x,crossp(z,x),z);
}
float bounce(P material){
    switch(type(material).surface){
        case S::Rubber:return .76f;
        case S::Glass:return .29f;
        case S::Cloth:return .08f;
        case S::Steel:return .23f;
        case S::Fruit:return .34f;
        default:return .17f;
    }
}
float inertia(const Prop& a){
    return 1.f/(a.weight*std::max(.0032f,len2(a.span)*.281f));
}
float invAt(const Prop& a,V point,V along){
    return a.free()?1.f/a.weight+len2(crossp(point-a.at,along))*inertia(a):0.f;
}
struct Patch {
    float depth=1.e5f;
    V axis=O,q=O;
};
// Pair normals always point from A into B. Long planks need the edge
// axes as well as the six face axes. Spheres meet the closest real edge.
bool solidContact(const Prop& a,const Prop& b,Patch& hit){
    V delta=b.at-a.at;
    if(type(a.part).round||type(b.part).round){
        bool round=type(a.part).round;
        const auto& sphere=round?a:b;
        const auto& peer=round?b:a;
        V edge=peer.closest(sphere.at);
        V gap=edge-sphere.at;
        float r=sphere.span.x;
        if(len2(gap)>=r*r)return false;
        hit.depth=r-len(gap);
        hit.axis=len2(gap)<1.e-10f?unit(delta):unit(gap)*(round?1.f:-1.f);
        if(len2(hit.axis)<.1f)hit.axis=Z;
        hit.q=edge;
        return true;
    }
    auto test=[&](V axis){
        if(len2(axis)<1.e-6f)return true;
        V n=unit(axis);
        float along=dotp(delta,n);
        float overlap=a.support(n)+b.support(n)-fabsf(along);
        if(overlap<=0)return false;
        if(overlap<hit.depth){hit.depth=overlap;hit.axis=n*(along<0?-1.f:1.f);}
        return true;
    };
    for(int k=0;k<3;k++)
        if(!test(a.axes.columns[k].xyz)||!test(b.axes.columns[k].xyz))return false;
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)
        if(!test(crossp(a.axes.columns[i].xyz,b.axes.columns[j].xyz)))return false;
    V start=a.closest(b.at),end=b.closest(a.at);
    hit.q=mix(a.closest(end),b.closest(start),.5f);
    return true;
}
bool manifold(const Prop& a,const Prop& b,Patch& hit){
    using joinery::openFrame;
    bool front=openFrame(a.part),back=openFrame(b.part);
    if(!front&&!back)return solidContact(a,b,hit);
    // Broad rejection in the rack's frame avoids testing eight boards
    // against every jar. Only the deepest contact corrects the two bodies.
    if(!solidContact(a,b,hit))return false;
    const Prop& frame=front?a:b;
    const Prop& peer=front?b:a;
    if(front&&back&&a.part==P::Shelf&&b.part==P::Shelf){
        // Adjacent full-width shelf units meet at the leading/top corner.
        // The collision normal at that edge is the normal of the envelope.
        if(fabsf(a.at.x-b.at.x)<.03f&&fabsf(a.axes.columns[0].x)>.999f&&
           fabsf(b.axes.columns[0].x)>.999f)return true;
    }
    float depth=0;
    Prop plank;
    plank.part=P::Plank;plank.axes=frame.axes;
    auto touch=[&](const Prop& other){
        Patch candidate;
        if(solidContact(plank,other,candidate)&&candidate.depth>depth){
            depth=candidate.depth;hit=candidate;
            if(!front)hit.axis=-hit.axis;
        }
    };
    joinery::visit(frame,[&](V offset,V h){
        V diff=simd_abs(frame.inverse(peer.at)-offset);
        if(simd_any(diff>h+peer.radius))return false;
        plank.span=h;plank.at=frame.toWorld(offset);
        if(front&&back){
            Prop rail;rail.part=P::Plank;rail.axes=peer.axes;
            joinery::visit(peer,[&](V center,V radius){
                rail.at=peer.toWorld(center);rail.span=radius;
                if(len2(rail.at-plank.at)<2.f*(len2(h)+len2(radius)))touch(rail);
                return false;
            });
        }else touch(peer);
        return false;
    });
    return depth>0;
}
}
float Prop::support(V axis)const{
    if(type(part).round)return span.x;
    return dotp(span,simd_abs(vec(simd_transpose(axes),axis)));
}
V Prop::forcePoint(V direction)const{
    if(type(part).round)return at+unit(direction)*span.x;
    V axis=vec(simd_transpose(axes),direction);
    auto sign=[](float k){return fabsf(k)<.0015f?0.f:copysignf(1.f,k);};
    return toWorld(span*v(sign(axis.x),sign(axis.y),sign(axis.z)));
}
V Prop::closest(V point)const{
    if(type(part).round)return at+limitV(point-at,span.x);
    return toWorld(simd_clamp(inverse(point),-span,span));
}
void Prop::push(V point,V force){
    if(!free()||len2(force)<1.e-10f)return;
    motion=limitV(motion+force/weight,12.f);
    spin=limitV(spin+crossp(point-at,force)*inertia(*this),31.f);
    if(len2(force)>.0025f*weight*weight)rest=0;
}
void State::launch(Game& g,int i,V point,V speed){
    if(i<0||i>=int(props.size()))return;
    auto& b=props[i];
    if(!b.available())return;
    b.flags&=~(Fixed|Rests|Joint|Rotates);
    b.parent=-1;b.rest=0;b.action=g.time;
    b.push(point,limitV(speed,10.f)*b.weight);
}
void State::load(Game& g,int i,V at,V force,bool direct){
    auto& b=props[i];if(!b.available()||b.has(NoPush))return;
    if(b.has(Joint)&&len2(b.joint)>.01f){
        V axis=unit(crossp(Z,b.joint));
        float arm=std::max(.14f,b.span.z);
        float angular=dotp(crossp(at-b.pivot,force),axis)/(b.weight*arm*arm*1.32f);
        float along=dotp(xy(force),b.joint);
        float lever=along/std::max(1.f,b.weight*arm);
        // Biting a low foot can still upset the weight above it.
        b.rate=clamp(b.rate+angular+.87f*lever,-2.17f,5.87f);
        if(direct||len(force)>b.weight*.42f){
            if(b.action<0)b.action=g.time;
            b.rate=std::max(b.rate,direct?1.96f:1.28f);
        }
        return;
    }
    if(b.has(Rests)){
        if(len2(force)<b.weight*b.weight*.021f)return;
        launch(g,i,at,O);
    }
    if(b.has(Fixed)){
        if(direct&&(b.has(Breakaway)||b.part==P::Desk||b.part==P::Crate))launch(g,i,at,O);
        else return;
    }
    b.push(at,force);
}
void State::bend(Game& g,int index,float dt){
    auto& b=props[index];
    if(!b.available())return;
    auto& station=stops[b.zone];
    if(b.has(Rests)){
        if(b.parent<0||!props[b.parent].available()){
            launch(g,index,b.at,O);return;
        }
        auto& rack=props[b.parent];
        if(rack.part==P::Belt){
            // The belt idles until the first tooth hits it or a barrel.
            if(station.started>=0&&station.light>.5f)b.local.y+=dt*1.85f;
            if(b.local.y>rack.span.y+b.span.y*.6f){
                launch(g,index,b.at,Y*2.21f+Z*.14f);
                return;
            }
        }
        V target=rack.toWorld(b.local),up=rack.axes.columns[2].xyz;
        float angle=dotp(up,Z);
        if(angle<.939f||len2(rack.spin)>8.4f||rack.free()){
            V slide=unit(up*dotp(up,Z)-Z);
            V kick=rack.velocity(target)+slide*clamp(1.96f*(1-angle)+.49f,.19f,1.43f);
            b.at=target;launch(g,index,b.at,limitV(kick,5.1f));
            b.spin+=rack.spin*.43f;
        }else{
            b.at=target;
            b.axes=rack.axes*pose(O,.17f*sinf(float(index)*12.73f));
        }
        return;
    }
    if(!b.has(Joint)||len2(b.joint)<.01f||b.action<0)return;
    float height=std::max(.14f,b.span.z);
    float gravity=std::min(7.47f,5.36f/height);
    b.rate=clamp(b.rate+dt*(gravity*sinf(b.angle)+.24f-b.rate*.28f),.06f,5.31f);
    float step=std::min(dt*b.rate,1.489f-b.angle);
    if(step<=.000001f)return;
    b.angle+=step;
    V axis=unit(crossp(Z,b.joint));
    M rot=rotation(axis,step);
    V old=b.at;
    b.at=b.pivot+vec(rot,b.at-b.pivot);
    b.axes=rot*b.axes;
    b.motion=(b.at-old)/dt;b.spin=axis*b.rate;
    if(b.angle>.86f&&b.zone==Grocer&&index==station.hook[3]&&!station.done())collect(g,b.zone);
    if(b.angle>=1.48f||b.at.z-b.support(Z)<-.016f){
        launch(g,index,b.at,O);
        b.at.z=std::max(b.at.z,b.support(Z));
        b.motion*=.49f;b.spin*=.61f;
    }
}
void State::roll(Game& g,int index,float dt){
    auto& a=props[index];
    bool held=g.tow.active()&&g.tow.id==index;
    if(!a.free()||(a.rest>.31f&&!held))return;
    if(a.frost>g.time&&!held){
        a.motion*=expf(-dt*12.f);a.spin*=expf(-dt*14.f);
    }
    bool sea=a.zone==Reef;
    const auto& d=type(a.part);
    a.motion.z-=dt*(sea?2.25f:9.81f);
    if(a.has(Floaty)&&sea)a.motion.z+=dt*clamp((.671f-a.at.z)*3.1f+2.25f,-2.f,5.f);
    if(a.has(Flies)&&a.action>=0){
        float u=g.time-a.action;
        if(u<1.72f)a.motion+=v(sinf(u*12.5f)*13,cosf(7.71f*u)*8.6f+4.f,12.1f+8.7f*sinf(14.f*u))*dt;
        else a.flags&=~Flies;
    }
    a.motion*=expf(-dt*(sea?1.59f:d.surface==S::Paper?.96f:.21f));
    a.spin*=expf(-dt*(sea?1.85f:.53f));
    a.at+=a.motion*dt;
    if(len2(a.spin)>.0001f){
        a.axes=rotation(a.spin,len(a.spin)*dt)*a.axes;
        orthogonal(a.axes);
    }
    auto rebound=[&](V normal,float depth){
        if(depth<=0)return;
        a.at+=normal*depth;
        V touch=a.forcePoint(-normal);
        V vel=a.velocity(touch);
        float vdot=dotp(vel,normal);
        if(vdot>=-.003f)return;
        float rebound=vdot<-1.f?bounce(a.part):.02f;
        float scalar=-(1+rebound)*vdot/invAt(a,touch,normal);
        V along=vel-normal*vdot,t=unit(along);
        // An axle transmits the normal impulse while its wheels spin on the
        // track. Keep full lateral grip, including on a sideways landing.
        bool cart=a.has(Rolling)&&(a.part==P::Engine||a.part==P::Wagon);
        float rolling=cart&&normal.z>.98f?fabsf(dotp(t,a.axes.columns[1].xyz)):0;
        float mu=.45f-.411f*rolling*rolling;
        float stop=len2(t)>.03f?std::min(mu*scalar,len(along)/invAt(a,touch,t)):0;
        float old=a.rest;
        a.push(touch,normal*scalar-t*stop);
        if(vdot>-.5f)a.rest=old;
        if(vdot< -1.29f&&g.time-a.cool>.12f){
            a.cool=g.time;
            if(len2(a.at-g.p)<57.f){
                auto cue=d.surface==S::Steel?Sound::Metal:d.surface==S::Rubber?Sound::Spring:
                         d.surface==S::Glass||d.surface==S::Porcelain?Sound::China:Sound::Drop;
                g.emit(cue,clamp(-vdot*.053f,.071f,.32f),1.36f-.014f*std::min(30.f,a.weight),g.earPan(a.at));
            }
            if(vdot< -2.51f)event(g,index,touch,-vdot,false);
        }
    };
    float bottom=a.at.z-a.support(Z);
    rebound(Z,-bottom);
    rebound(-Z,a.at.z+a.support(Z)-3.71f);
    // The gate has two solid shoulders and a central, open lane. A thrown
    // object stays in its authored bay, so sleeping adjacent bays own no
    // cross-boundary references. Jaws release at the gate before changing bay.
    float xRoom=half-.09f-a.support(X);
    rebound(X,-xRoom-a.at.x);rebound(-X,a.at.x-xRoom);
    float front=start(a.zone)+.13f+a.support(Y),back=start(a.zone+1)-.13f-a.support(Y);
    rebound(Y,front-a.at.y);rebound(-Y,a.at.y-back);
    if(bottom<.014f){
        bool wheel=a.has(Rolling)&&(a.part==P::Engine||a.part==P::Wagon);
        float friction=wheel?.52f:d.round?(a.part==P::RubberBall?.34f:1.09f):d.surface==S::Rubber?6.9f:4.6f;
        a.motion.xy*=expf(-friction*dt);
        float spinDrag=a.part==P::RubberBall?.43f:d.round?1.44f:5.1f;
        a.spin*=expf(-spinDrag*dt);
        // A nearly flat face is a stable resting manifold. Damp sub-pixel
        // rebounds rather than resolving the same corner 120 times a second.
        if(!held&&len2(a.motion)+len2(a.spin)*a.radius*a.radius<.038f){
            a.rest+=dt;
            if(a.rest>.17f){a.motion*=.43f;a.spin*=.42f;}
            if(a.rest>.31f){a.at.z=a.support(Z);a.motion=a.spin=O;}
        }else a.rest=0;
    }else a.rest=0;
}
void State::collisions(Game& g,int lo,int hi,float dt){
    auto moving=[](const Prop& p){
        if(p.free())return p.rest<.307f;
        return (p.has(Joint)&&p.action>=0)||(p.has(Rolling)&&len2(p.motion)>.004f);
    };
    for(int i=lo;i<hi;i++){
        auto& a=props[i];if(!a.available()||a.has(NoPush))continue;
        bool active=moving(a);
        for(int j=i+1;j<hi;j++){
            auto& b=props[j];
            if(!b.available()||b.has(NoPush)||a.parent==j||b.parent==i)continue;
            if(!active&&!moving(b))continue;
            float reach=a.radius+b.radius;
            if(len2(a.at-b.at)>reach*reach)continue;
            Patch hit;if(!manifold(a,b,hit))continue;
            V n=hit.axis;V dv=a.velocity(hit.q)-b.velocity(hit.q);
            float speed=dotp(dv,n);
            if(speed>.186f){
                auto cascade=[&](Prop& x,int at,Prop& other,V dir){
                    if(x.has(Joint)&&x.action<0&&other.has(Joint)&&other.action>=0&&other.angle>.21f){
                        load(g,at,hit.q,dir*x.weight*.76f,true);
                        if(x.action>=0){
                            x.rate=2.22f;crashes++;
                            g.emit(x.part==P::Lamp?Sound::Metal:Sound::Wood,.28f,
                                   .82f+.081f*(at%5),g.earPan(hit.q));
                        }
                    }else if(x.zone==Works&&x.part==P::Strut&&x.has(Support)&&
                             other.part==P::Lamp&&other.angle>.075f&&speed>.74f){
                        // An actual strike from a lamp buckles one post.
                        // Disengage only this end of the scaffolding.
                        breakOff(g,at,hit.q);
                        x.flags&=~Support;x.hp=1;++x.collisions;
                        launch(g,at,hit.q,dir*std::min(2.86f,.61f*speed));
                        sprinkle(g,at,hit.q,dir,7,.93f);
                    }else if(x.has(Breakaway|Rests)&&speed>1.01f&&other.weight>.16f*x.weight)
                        launch(g,at,hit.q,dir*.24f*speed);
                };
                cascade(a,i,b,-n);cascade(b,j,a,n);
            }
            if(!a.free()&&!b.free()){
                // Anchored controls can still be struck by a moving hinge.
                // Compute this before skipping the zero inverse-mass pair.
                if(speed>.42f){
                    auto trigger=[&](int id,const Prop& striker){
                        auto& key=props[id];
                        if(!key.has(Button|Switch)||key.has(Joint)||!striker.has(Joint)||striker.action<0||
                           key.cool>g.time-.079f||striker.weight<.071f*key.weight)return;
                        ++key.collisions;key.cool=g.time;
                        event(g,id,hit.q,speed,false);
                    };
                    trigger(j,a);trigger(i,b);
                }
                continue;
            }
            float wa=a.free()?1.f/a.weight:0,wb=b.free()?1.f/b.weight:0;
            float correction=std::min(.101f,.63f*std::max(.0f,hit.depth-.0014f))/(wa+wb);
            a.at-=n*(correction*wa);b.at+=n*(correction*wb);
            if(speed<=.011f)continue;
            float impulse=(1+std::min(bounce(a.part),bounce(b.part)))*speed/
                std::max(.0001f,invAt(a,hit.q,n)+invAt(b,hit.q,n));
            a.push(hit.q,-n*impulse);b.push(hit.q,n*impulse);
            if(speed>.42f){
                auto response=[&](int id,int other){
                    auto& piece=props[id];
                    if(g.time-piece.cool<.079f||props[other].weight<piece.weight*.071f)return;
                    if(piece.part==P::Bridge){
                        if(piece.zone!=Works||other!=stops[Works].hook[1]||!piece.has(Fixed))return;
                    }
                    if(piece.has(Button|Switch|Hot|Joint)||piece.part==P::Bottle||piece.part==P::Jam||
                       piece.part==P::Stone||piece.part==P::Bridge||
                       (piece.zone==Toys&&piece.has(Breakaway)&&props[other].has(Rolling))){
                        piece.cool=g.time;++piece.collisions;
                        event(g,id,hit.q,speed,false);
                    }
                };
                response(i,j);response(j,i);
            }
        }
    }
}
void State::physics(Game& g,float dt){
    // At most one active bay and its two thresholds. All other rigid
    // bodies are frozen, with their positions available on the return trip.
    for(int n=std::max(0,area-1);n<=std::min(stations-1,area+1);n++){
        auto& stop=stops[n];
        if(n!=area&&stop.arrived<0)continue;
        if(n!=area&&std::abs(g.p.y-(start(n)+bay*.5f))>9.31f)continue;
        machines(g,n,dt);
        for(int i=stop.first;i<stop.end;i++)if(props[i].has(Joint|Rests))bend(g,i,dt);
        for(int i=stop.first;i<stop.end;i++)roll(g,i,dt);
        collisions(g,stop.first,stop.end,dt);
    }
    bitsTick(g,dt);
}
}
