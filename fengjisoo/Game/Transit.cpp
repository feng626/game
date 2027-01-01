#include "Play.hpp"
#include "CoachMotion.hpp"

namespace alley {
void Scene::transitArt(){
    passStub=model([&]{
        // Chalk shades both sides. One folded sheet, clipped at the tear line.
        // The route ink is typeset separately on each face, never mirrored.
        Mat cream(0xffebad,Chalk),vermilion(0xad321e,Chalk),teal(0x154844,Chalk);
        V left=v(-.56,0,.014),flat=X*(-.48f),end=X*.25f,fold=X*.30f;
        V high=Y*.257f,notch=Y*.207f;
        quad(left-high,flat-high,flat+high,left+high,vermilion);
        quad(flat-high,end-high,end+high,flat+high,cream);
        quad(end-high,fold-notch,fold+notch,end+high,cream);
        for(int side:{-1,1}){
            V z=Z*(.004f*side);
            letteringPanel(v(-.103,0,0)+z,X*.688f,Y*(.285f*side),BusRoute,teal.col);
            for(int d:{-1,1}){
                V a=z+Y*(d*.211f),u=Y*.014f,x=X*.345f;
                a.x=-.103f;
                quad(a-x-u,a+x-u,a+x+u,a-x+u,vermilion);
            }
        }
        // Leave a real hole in the green counterfoil so the road shows through.
        at(trans(fold)*ry(-.082f),[&]{
            V c=X*.13f;
            for(int j=0;j<16;j++){
                auto ray=[](int i){float a=(i%16)*(tau/16);return v(cosf(a),sinf(a));};
                auto edge=[](V n){return n*(.13f/std::max(fabsf(n.x),fabsf(n.y)));};
                V a=ray(j),b=ray(j+1);
                quad(c+edge(a),c+edge(b),c+b*.086f,c+a*.086f,teal);
                quad(c+a*.086f,c+b*.086f,c+b*.061f,c+a*.061f,cream);
            }
            for(int d:{-1,1}){
                V u=Y*(d*.13f),p=notch*d,t=high*d+X*.05f;
                quad(u,u+2*c,high*d+2*c,t,teal,Z*d);
                tri(u,t,p,teal,Z*d);
            }
        });
    });
    brakeLamp=model([&]{
        ball(O,v(.121,.034,.081),Mat(0xff3812,Lamp),11,6);
        ring(O,Y,.111,.011,brass(),16,5);
    });
    hotWheel=model([&]{
        for(int x:{-1,1}){
            V a=v(x*.168,0,.024),b=v(x*.166,-.276,.008);
            tri(a-X*.017,a+X*.017,b,Mat(0xffbf57,Lamp),Z);
        }
    });
}
float Game::routeClock(int j,float trip,float dt,bool stopped){
    const auto& s=scene->sites[j];auto& o=town[j];
    if(trip<=0||dt<=0)return trip;
    o.taillight=std::max(0.f,o.taillight-3.5f*dt);
    float scale=1;
    const auto k=s.kind;
    const auto path=s.route;
    bool bus=k==K::Bus;
    bool land=bus||path==Route::Car||path==Route::Post||path==Route::Tram||path==Route::Trot;
    bool boat=path==Route::Steam||path==Route::Dragon||path==Route::Ship;
    bool allowed=land||boat||path==Route::FastLane||path==Route::Broadway;
    const bool damaged=o.hp<goods(k).hp&&o.hit>=0;
    if(stopped||(bus&&route07.held>time)||(damaged&&time-o.hit<2.92f))scale=0;
    else if(allowed&&afterBarrier()&&!damaged){
        V diff=xy(o.pos-p);
        float distance=len(diff),range=std::min(57.f,std::max(4.f,1.9f*size+1.53f*s.half.y));
        // A moving toy gets one short burst of speed. It then runs out of
        // steam and slows down. A stationary player can always intercept it.
        if(time-o.startled>12.f&&distance<range&&available(j)&&s.need()>.29f*size&&
           fabsf(o.pos.z-p.z)<size*.91f&&len2(velocity)>.052f){
            V n=unit(diff);
            if(dotp(unit(velocity),n)>.36f&&dotp(heading(o.yaw),n)>.239f){
                o.startled=time;
                if(time-route07.rang>1.96f&&s.need()>.441f*size){
                    float pan=clamp(dotp(n,camera.right),-.83f,.83f);
                    emit(boat?Sound::Steam:path==Route::Tram?Sound::Ding:Sound::Horn,
                        bus?.296f:.181f,boat?.86f:bus?.942f:1.277f,pan);
                    route07.rang=time;
                }
            }
        }
        float t=time-o.startled;
        float punch=smooth(.0f,.23f,t)*(1-smooth(.54f,.98f,t));
        float brake=smooth(.764f,1.31f,t)*(1-smooth(2.35f,3.9f,t));
        scale+=punch*(boat?.142f:.241f)-brake*(bus?.539f:boat?.294f:.407f);
    }else if(damaged)scale=.608f;
    // Road traffic yields to a smaller toy in front of its bumper. Keep the
    // phase of this particular vehicle, so it rolls on when the lane is clear.
    if(land&&scale>0&&!damaged&&afterBarrier()&&size<s.need()&&!sky()&&fabsf(p.z-o.pos.z)<s.half.z*2.f){
        V rel=xy(p-o.pos);
        float ahead=dotp(heading(o.yaw),rel)-s.half.y;
        float acrossLane=fabsf(dotp(across(o.yaw),rel))-s.half.x;
        float r=radius();
        if(ahead>-.087f&&ahead<r+1.79f&&acrossLane<r+.157f){
            float brake=smooth(r-.008f,r+1.76f,ahead);
            float clear=smooth(r-.149f,r+.157f,acrossLane);
            scale*=std::max(clear,brake);
            if(scale<.62f)o.taillight=1;
            if(time-route07.rang>3.27f&&ahead<r+.56f&&acrossLane<r-.132f){
                emit(path==Route::Tram?Sound::Ding:Sound::Horn,.214f,bus?.846f:1.24f,earPan(o.pos));
                route07.rang=time;
            }
        }
    }
    if(!damaged&&scale>0&&time<o.waitTill){
        if(boat)scale*=.78f;
        if(path==Route::Car||path==Route::Post){
            scale*=.74f;
            if(time+.31f<o.waitTill)o.taillight=1;
        }
    }
    // Preserve each object's own clock across a freeze spell or a bite.
    // Rejoining a route never requires a dash across the whole street.
    o.offset+=dt*(scale-1.f);
    return std::max(.0f,trip+o.offset);
}
void Game::meetBus(float dt){
    if(has(Body::Coach)||gone(scene->busID)||route07.issued>=0)return;
    const auto& bus=town[scene->busID];
    float age=time-streetTime;
    if(age<0||age>1.278f||dt<=0)return;
    auto hit=[&](float t){return age>=t&&age-dt<t;};
    if(hit(.683f))emit(Sound::Horn,.326f,.782f,earPan(bus.pos));
    if(hit(.981f))emit(Sound::Horn,.244f,.841f,earPan(bus.pos));
    if(!hit(1.204f))return;
    // This is the real 07 at the first stop. A punched ticket sails uphill
    // from the passenger window. It can be caught in flight or on the road.
    auto& slip=route07.slips[0];
    slip.from=pt(lotRoot(scene->busID),v(1.112f,.621f,1.946f));
    slip.at=road(.087f,7.678f,.222f);
    slip.heading=.113f;
    slip.dropped=route07.issued=time;
    emit(Sound::Punch,.234f,.946f,earPan(slip.from));
}
namespace {
constexpr float roadMargin=.751f;
bool firstStop(const Game::Fare& f){return f.at.y<15.72f&&f.dropped>=0;}
float lifetime(const Game::Fare& f){return firstStop(f)?19.8f:8.54f;}
}
void Game::dropFare(V tail,float angle){
    auto& ride=route07;
    if(time-ride.issued<=1.011f||ride.count()>=3||ride.held>time)return;
    V along=heading(angle),side=across(angle);
    const auto& bus=scene->sites[scene->busID];
    V center=tail+along*bus.half.y,rel=xy(p-center);
    // A rider returning from the market meets a side window first. Leave
    // the nose open to a direct intercept. A station stop also allows a pass.
    float ahead=dotp(rel,along),lane=dotp(rel,side);
    bool behind=ahead<1.97f-bus.half.y;
    bool flank=fabsf(lane)>bus.half.x+1.f&&fabsf(lane)>.72f*fabsf(ahead)&&len2(rel)<12.5f*12.5f;
    if(!behind&&!flank)return;
    if(dotp(velocity,unit(-rel))<=.46f&&!(behind&&dotp(velocity,along)>.46f))return;
    float sign=lane<0?-1.f:1.f;
    bool window=!behind;
    for(const auto& t:ride.slips)
        if(t.dropped>=0&&!firstStop(t)&&time-t.dropped<lifetime(t))window=false;
    for(int i=0;i<3;i++){
        auto& slip=ride.slips[i];
        if(slip.taken>=0||(slip.dropped>=0&&time-slip.dropped<lifetime(slip)+.25f))continue;
        V from,at;
        if(window){
            // The paper carries forward from the passenger window. Only the
            // choice of window depends on the rider; the arc is set at release.
            from=center+along*1.93f+side*(1.112f*sign)+Z*1.946f;
            at=from+along*2.54f+side*(2.55f*sign);
        }else{
            from=tail+Z*1.31f;
            at=tail-along*.87f+side*(sign*(i==2?1.35f:.52f));
        }
        // Keep the landing on the street between the overhanging shopfronts.
        if(fabsf(at.x)>4.62f)at.y=clamp(at.y,19.91f,24.7f);
        at.z=ground(at.y)+.56f;
        // Don't lay another ticket where the last one is (or just was).
        float gap=2.f*(radius()+roadMargin);
        for(const auto& t:ride.slips)
            if(t.dropped>=0&&time-t.dropped<lifetime(t)&&len2(xy(at-t.at))<gap*gap)return;
        bool first=ride.issued<0;
        slip.dropped=ride.issued=time;
        slip.from=from;
        slip.heading=angle;
        slip.at=at;
        emit(Sound::Punch,.493f,1.127f,earPan(slip.from));
        if(first)praise("沿车票追上去，三张就能让 07 路停车",2.92f);
        return;
    }
}
namespace {
V drift(const Game::Fare& f,float time){
    float age=time-f.dropped;
    if(firstStop(f)){
        float u=smooth(.0f,2.763f,age);
        float flutter=sinf(pi*u);
        V q=mix(f.from,f.at,u)+Z*(1.822f*flutter);
        q.x+=flutter*(.674f*sinf(age*3.438f)-.449f);
        q.z+=.091f*sinf(age*4.46f);
        return q;
    }
    float u=smooth(.011f,.823f,age);
    return mix(f.from,f.at,u)+Z*(.491f*sinf(pi*u)+u*(.092f*sinf(age*3.6f)))+
           across(f.heading)*(.219f*sinf(8.2f*u)*sinf(pi*u));
}
}
Badge Game::fare(int index)const{
    if(index<0||index>=3||has(Body::Coach)||gone(scene->busID))return {};
    auto& f=route07.slips[index];
    if(f.taken>=0||f.dropped<0||time-f.dropped>lifetime(f))return {};
    return {drift(f,time)+Z*.172f,"07 路车票",true};
}
void Game::tickFares(float dt){
    if(has(Body::Coach)||gone(scene->busID))return;
    for(auto& ticket:route07.slips){
        if(ticket.dropped<0||ticket.taken>=0||time-ticket.dropped>lifetime(ticket))continue;
        V at=drift(ticket,time);
        bool early=firstStop(ticket);
        // Let a fresh road ticket clear the window before a moving rider
        // can catch it. The introductory uphill throw keeps its original rules.
        if(!early&&(time-ticket.dropped<.18f||len2(xy(velocity))<.01f))continue;
        float reach=radius()+(early?.928f:roadMargin);
        if(len2(xy(p-at))>reach*reach||fabsf(p.z-at.z)>size*(early?1.82f:.64f))continue;
        ticket.taken=time;
        int count=route07.count();
        route07.kick=time+1.439f;charge=std::min(1.f,charge+.231f);
        emit(Sound::Ding,.531f,.854f+count*.148f);spray(at,unit(at-p)+Z,Glint,11,1.31f);
        if(early&&count==1)praise("07 路送来一张票，集齐三张它会停车",2.53f);
        if(count==3){
            route07.held=time+4.547f;
            emit(Sound::Steam,.354f,1.18f);
            notify("铃响了，07 路停车！按住 J 咬住它",2.43f);
        }
    }
}
void Game::drawTraffic(Shot& out)const{
    if(streetTime<0)return;
    const auto& bus=town[scene->busID];
    float clock=time-streetTime;
    auto sprungBody=[&]{
        M root=lotRoot(scene->busID);
        float dip=street::coachPitch(*this);
        return dip!=0?street::coachSwing(bus,dip)*root:root;
    };
    if(!reelRun&&!bus.gone()&&clock<1.48f){
        for(int j=0;j<2;j++){
            float u=(clock-(j?.981f:.683f))/.232f;
            if(u<=0||u>=1)continue;
            const M body=sprungBody();
            for(int d:{-1,1}){
                V lamp=pt(body,v(.81f*d,3.422f,1.228f));
                out.moving.add(scene->fx[Glint],trans(lamp)*rz(u*pi)*scale(13.37f*sinf(pi*u)));
                V wink=pt(body,v(1.112f,2.694f*d,2.48f));
                out.moving.add(scene->fx[Glint],trans(wink)*ry(u*pi)*scale(8.48f*sinf(pi*u)));
            }
        }
    }
    if(!bus.gone()&&route07.issued>=0){
        for(auto& ticket:route07.slips){
            if(ticket.dropped<0)continue;
            float age=time-ticket.dropped,since=time-ticket.taken;
            float ttl=lifetime(ticket);
            if(age>ttl||(ticket.taken>=0&&since>.224f))continue;
            float picked=ticket.taken>=0?smooth(0,.224f,since):0;
            V q=mix(drift(ticket,time),mouth(),picked);
            float size=(1.f-smooth(ttl-.7f,ttl,age))*(1.f-picked)*(firstStop(ticket)?.511f:1.f);
            if(size<.017f||len2(q-p)>2704)continue;
            // The paper catches air on its leading face. Bank in the actual
            // launch direction, then settle at the end of the existing arc.
            float course=ticket.heading,lean=.454f+.091f*cosf(age*2.8f),bank=0;
            float flight=firstStop(ticket)?2.763f:.823f;
            if(age<flight){
                V way=unit(xy(ticket.at-ticket.from));
                float side=dotp(way,across(course)),along=dotp(way,heading(course));
                float lift=1-smooth(0,.62f*flight,age),curl=sinf(pi*age/flight);
                lean=mix(lean,-.93f*along,lift)+.23f*curl*cosf(age*9.6f);
                bank=side*(1.08f*lift+.77f*curl*sinf(14.4f*age));
                course+=side*.24f*curl;
            }
            // React at the actual slip. Keep its centre on drift() for
            // picking it up, even as a passing wheel lifts the leading edge.
            if(!relaxed&&age>.72f*flight&&time-streetWind.last<StreetWind::lifetime){
                V4 gust=streetWind.response(q,time,.87f,27.8f);
                if(gust.w>0){
                    float lift=.34f*dotp(gust.xyz,heading(course));
                    float roll=-.61f*dotp(gust.xyz,across(course));
                    float turn=-.24f*gust.z;
                    float h=q.z-ground(q.y);
                    float k=(1-picked)*smooth(.72f*flight,flight,age)*(1-smooth(.76f,1.42f,h));
                    // Reserve the downhill clearance under the folded corner.
                    // Bound its extra travel by card radius times angular travel.
                    const auto& box=scene->meshes[scene->passStub].bounds;
                    V extent=simd_max(simd_abs(box.l),simd_abs(box.h));
                    V up=vec(simd_transpose(rx(lean)*ry(bank)),Z);
                    float radius=len(extent),grade=q.y<23.8f?.145f:.25f;
                    float room=(h-.003f)/size-dotp(extent,simd_abs(up))-grade*radius;
                    float travel=radius*(fabsf(lift)+fabsf(roll)+fabsf(turn));
                    k=std::min(k,std::max(0.f,room)/std::max(.0001f,travel));
                    lean+=lift*k;bank+=roll*k;course+=turn*k;
                }
            }
            M m=pose(q,course)*rx(lean)*ry(bank)*scale(size);
            out.moving.add(scene->passStub,m);
            out.moving.add(scene->fx[Glint],trans(q+Z*.38f)*rz(time*1.068f)*scale(size*6.1f));
            out.contact(road(q.x,q.y,.02f),.514f*size);
        }
        if(route07.held>time&&len2(xy(bus.pos-p))<1600.f&&!bus.removed){
            const M body=sprungBody();
            for(int s:{-1,1}){
                out.moving.add(scene->brakeLamp,body*trans(v(.83f*s,-3.403f,.822f)));
            }
        }
    }
    for(int j:routes){
        const auto& s=scene->sites[j];auto& a=town[j];
        if(!(a.taillight>.04f)||(s.route!=Route::Car&&s.route!=Route::Post)||a.removed||a.gone()||len2(a.pos-p)>2304.f)continue;
        for(int d:{-1,1}){
            auto hub=pose(a.pos,a.yaw)*trans(v(d*s.half.x*.758f,-s.half.y-.061f,s.half.z*.8125f));
            out.moving.add(scene->brakeLamp,hub*scale(.56f+.52f*smooth(0,.7f,a.taillight)));
        }
    }
    if(route07.kick>time&&!relaxed){
        float k=size*smooth(0,.21f,route07.kick-time);
        out.moving.add(scene->hotWheel,pose(p-heading(yaw)*size*.243f+Z*(size*.061f),yaw)*rx(tilt)*scale(k));
    }
}
}
