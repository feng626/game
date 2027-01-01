#include "Play.hpp"
#include "StreetImpact.hpp"
#include "CoachMotion.hpp"
#include "HarborSignals.hpp"
namespace alley {
// XY is a push along the path. Z is the signed turning moment at the prop.
// W keeps one shadow classification through the zero crossings of the swing.
V4 Game::StreetWind::response(V at,float clock,float reach,float rate)const{
    V4 sum{};
    if(clock-last>=lifetime)return sum;
    unsigned n=std::min(cursor,unsigned(samples.size()));
    for(unsigned i=0;i<n;i++){
        const auto& s=samples[(cursor-1-i)%samples.size()];
        float age=clock-s.point.w;
        if(age>=lifetime)break;
        if(age<0)continue;
        V r=xy(at-s.point.xyz),f=v(s.flow.x,s.flow.y);
        float side=r.y*f.x-r.x*f.y;
        float u=dotp(r,f)/(.32f+.22f*s.flow.z),v0=side/(reach+s.flow.z);
        float edge=1-u*u-v0*v0;
        if(edge<=0)continue;
        float weight=edge*s.flow.w;
        if(weight<.022f)continue;
        float t=1-age/lifetime;
        float k=.62f*weight*t*t*sinf(age*rate);
        sum.xyz+=k*v(f.x,f.y,clamp(side*2.5f,-1.f,1.f));
        sum.w=1;
    }
    sum.xyz=simd_clamp(sum.xyz,-v(1,1,1),v(1,1,1));
    return sum;
}
void Game::drawDistricts(Shot& out)const{
    auto& s=*scene;
    drawChips(out);drawRemains(out);
    potsherds.draw(*this,out);
    drawGarden(out);
    const street::Impacts impacts(*this);
    const bool flowing=time-streetWind.last<StreetWind::lifetime;
    const bool falling=impacts.landings||impacts.aloft;
    for(int j=0;j<int(town.size());j++){
        auto& a=town[j];auto& lot=s.sites[j];auto& loot=goods(lot.kind);
        bool consumed=a.gone();
        float age=time-a.eaten;
        float duration=.273f+.554f*smooth(.56f,8.6f,lot.need());
        if(consumed&&age>1.48f)continue;
        if(consumed&&(a.removed||sliced(j+1)))continue;
        if(consumed&&age>=duration)continue;
        if(windup(lot.kind)&&!consumed&&lot.kind==K::LionTrain&&!parade()&&!brokenShop())continue;
        if(lot.kind==K::Peafowl&&!has(Body::BucketWheel))continue;
        V focus=a.pos+Z*lot.half.z;
        V d=focus-camera.eye;
        float extent=s.envelope[j].radius;
        float dist=len(d);
        float recent=clamp(1.f-(time-hitAt(j))*3.78f);
        bool tree=lot.kind==K::Tree||lot.kind==K::Banyan;
        bool interior=lot.group>=0&&lot.kind!=K::Workshop&&lot.base.y<0;
        if(!consumed){
            if(windup(lot.kind)&&dist>16.f)continue;
            if(interior&&dist>23)continue;
            if(dist>47.f+extent*39.1f&&extent<3.80f)continue;
            if(dist>(lot.beyond()?512.f:313.f)&&extent<14.f)continue;
            if(lot.beyond()&&dist>891.f+extent*1.56)continue;
            if(lot.beyond()&&p.y<117&&lot.base.y>577)continue;
            if(lot.beyond()&&p.y<282&&lot.base.z>waterZ+24)continue;
            if(dist>30.f+size*2.6f+extent*2&&dotp(d,camera.forward)<-extent*1.43f)continue;
        }
        bool hero=loot.form!=Body::Case&&lot.kind!=K::Workshop&&lot.kind!=K::Fan&&lot.kind!=K::Arch;
        bool settling=a.removed&&!consumed&&time-hitAt(j)<a.settle*1.54f;
        if(settling)out.lightingKey+=uint64_t(j+1)*809;
        bool animated=(garden(lot.kind)&&dist<34&&lot.kind!=K::TeaRow&&lot.kind!=K::OrangeTree&&lot.kind!=K::Honeybox)||consumed||recent>0||settling||lot.moving()||lot.kind==K::Ferris||lot.kind==K::Carousel||lot.kind==K::Candy;
        if(tools.carrying&&!animated&&powerHolds(j)){animated=true;out.lightingKey^=uint64_t(j+1)*0x6a09e667f3bcc909ULL;}
        float limit=tree?25.f+extent*.21f:lot.large()?35.7f+extent*1.392f:hero?20.f+extent*5.1f:14.61f+extent*3.42f;
        if(lot.kind==K::Clock||lot.kind==K::Pavilion)limit=68.f;
        if(lot.kind==K::Arch||lot.kind==K::Liner)limit=198.f;
        if(lot.kind==K::Ferris||lot.kind==K::Carousel||lot.kind==K::SkyWhale||lot.kind==K::Palace)limit=495;
        if(lot.kind==K::Seaplane||lot.kind==K::Loco)limit=391;
        bool detail=dist<limit;
        V q=a.pos;
        float strike=1-float(a.hp)/loot.hp;
        M effect=matrix_identity_float4x4;
        if(animated&&recent>0){
            float impulse=recent*sinf(recent*11.59f);
            effect=trans(q+V{impulse*.015f,-.021f*impulse,.012f*recent}*lot.need())*ry(impulse*.057f)*trans(-q);
        }
        if(!consumed&&!a.removed&&a.hp<loot.hp){
            effect=effect*trans(q)*rz(.031f*strike)*ry(.055f*strike)*scale(v(1.f,1.f,1-.082f*strike))*trans(-q);
        }
        const bool hanging=lot.kind==K::Cable&&!consumed&&!a.removed&&a.hp==loot.hp;
        if(hanging)effect=effect*quayside::suspended(*this,j);
        if(consumed){
            float t=smooth(.02f,1.f,age/duration);
            float k=clamp(1-t,.011,1);
            float curve=sinf(t*pi);
            V dest=mix(q,mouth(),t)+Z*(size*.373f*curve);
            V axis=xy(p-q);
            float rot=atan2f(axis.x,axis.y);
            effect=trans(dest)*rz(-rot)*rx(-.83f*curve)*rz(rot+.66f*t*(j%2?1:-1))*scale(k)*trans(-q);
        }
        V4 breeze{};
        bool curb=detail&&dist<15.f&&q.y<60.f&&fabsf(q.x)<10.f&&
                  (flowing||impacts.count||impacts.boards||lot.kind==K::Sign);
        bool below=falling&&dist<34.f&&q.y<quay&&
                   (detail||lot.kind==K::Parasol||lot.kind==K::Lamp);
        if((curb||below)&&q.y>0&&!animated&&!relaxed&&streetTime>=0&&a.hp==loot.hp&&!a.removed){
            auto respond=[&](V at,float reach,float foot,float rate){
                if(curb&&flowing&&reach>0)breeze=streetWind.response(at,time,reach,rate);
                impacts.transmit(breeze,at,foot,rate,!curb);
            };
            switch(lot.kind){
                case K::Scooter:{
                    V front=q+heading(a.yaw)*.38f;
                    if(curb&&flowing)breeze=streetWind.response(front,time,.98f,23.4f);
                    V4 fork{};
                    impacts.transmit(fork,front,.35f,23.4f,!curb);
                    // A push to the fork's right steers the wheel clockwise.
                    breeze.z-=dotp(fork.xyz,across(a.yaw));
                    breeze.w=std::max(breeze.w,fork.w);
                    break;
                }
                case K::Parasol:
                    respond(q,1.57f,.37f,18.3f);
                    if(impacts.aloft)impacts.graze(breeze,q+Z*(1.961f*lot.scale),
                        .228f*lot.scale,1.524f*lot.scale);
                    break;
                case K::Lamp:impacts.transmit(breeze,q,.16f,13.1f,true);break;
                case K::Barrel:impacts.transmit(breeze,q,.34f,17.2f,true);break;
                case K::Cart:respond(q,1.12f,.68f,15.2f);break;
                case K::Marker:respond(q,.84f,.21f,26.1f);break;
                case K::Can:respond(q,.48f,.09f,28.7f);break;
                case K::Pail:respond(q,.47f,.18f,21.7f);break;
                case K::Bike:respond(q,.69f,.48f,17.8f);break;
                case K::Sign:
                    respond(q,.51f,.12f,24.3f);
                    if(curb&&s.busID>=0)breeze+=street::coachWake(*this,q);
                    break;
                case K::Scale:respond(q,0,.28f,24.9f);break;
                case K::Pot:{
                    respond(q,.42f,.18f,22.6f);
                    if(impacts.aloft||(curb&&impacts.boards)){
                        V base=q;
                        float scale=lot.scale;
                        if(lot.group>=0&&!s.groups[lot.group].empty()){
                            const M& pot=s.groups[lot.group].front().transform;
                            base=pt(pot);
                            scale=len(vec(pot,X));
                            if(curb)impacts.brush(breeze,base,scale);
                        }
                        if(impacts.aloft)impacts.graze(breeze,base+Z*(.359f*scale),.275f*scale);
                    }
                    break;
                }
                default:break;
            }
            // Toothprints and hand-pinned targets are anchored in lot
            // coordinates. Don't move a prop out from under either cue.
            if(breeze.w>0&&(focusID==j||manualGoal==j||
               std::any_of(marks.begin(),marks.end(),[&](const Toothprint& m){return m.lot==j;})))
                breeze={};
            if(breeze.w>0){
                breeze.xyz=simd_clamp(breeze.xyz,-v(1,1,1),v(1,1,1));
                if(lot.kind==K::Sign){
                    V push=xy(breeze.xyz);
                    V bend=push*(.017f/std::max(1.f,len(push)));
                    effect=trans(q)*basis(X,Y,Z+bend)*trans(-q);
                }
                // Use the moving shadow pass only during the brief response.
                // Refresh cached scenery on entry and exit, not each frame.
                animated=true;
                out.lightingKey^=uint64_t(j+1)*0x9e3779b97f4a7c15ULL;
            }
        }
        Draws& list=(animated||lot.kind==K::Clock)?out.moving:out.scenery;
        size_t first=list.size();
        if(a.removed&&!consumed){
            const M root=effect*lotRoot(j);
            for(const auto& piece:cutPattern(j).fragments)if(!(a.removed&piece.bit))
                list.add(piece.draw.mesh,root*piece.draw.transform,piece.draw.tint);
            if(j==s.fanID){
                const auto& blades=s.pieces[s.fan];
                for(size_t k=0;k<blades.size();k++){
                    const auto& part=s.patterns[j].fragments[k];
                    if(!(a.removed&part.bit))list.add(blades[k],root*part.draw.transform,part.draw.tint);
                }
            }
        }else if(lot.group>=0){
            // Intact groups already have world transforms. Only their fragments need lotRoot.
            if(tree&&dist>47.5f){
                // Retain the planted height of each of the five shopfront
                // trees instead of making them all 6.34 m at the far switch.
                const M root=effect*trans(q)*scale((2.f*lot.half.z)/5.71f);
                list.add(s.orchard[j%3][1],root);
                list.add(s.crowns[j%3],root);
            }else if(lot.kind==K::Roof&&dist>73){
                // Match the shop's own frontage, ridge and window spacing.
                // Use the two unchimneyed profiles. On one-storey shops the
                // unused lower course sits below grade, even on the hill.
                bool tall=lot.half.z>4.f,low=lot.half.z<2.5f;
                int shell=s.districtHome[tall?6:0][1];
                constexpr float storey=2.81f/2.934f;
                float width=2.f*lot.half.y/(tall?7.13f:6.66f);
                float depth=(2.f*lot.half.x+.01f)/(tall?6.73f:6.22f);
                float ridge=lot.half.z*2.f+.295f;
                float dz=ridge-s.meshes[shell].bounds.h.z*storey;
                V4 tone=low?V4{.92f,.93f,1.045f,1}:
                    tall?V4{.935f,1.f,1.04f,1}:V4{1.04f,1.026f,1.036f,1};
                list.add(shell,effect*trans(q+Z*dz)*rz(q.x>0?-pi*.5f:pi*.5f)*
                         scale(v(width,depth,storey)),tone);
            }else{
                for(auto& part:s.groups[lot.group]){
                    M frame=effect*part.transform;
                    if(breeze.w>0)frame=street::balance(frame,lot.kind,xy(breeze.xyz));
                    list.add(part.mesh,frame,part.tint);
                }
            }
        }else if(hero&&detail){
            M local=lotRoot(j);
            float spin=lot.moving()?time*9.33f:0.f;
            if(j==s.busID)spin=street::coachRoll(a,lot);
            if(lot.kind==K::Mandarin){
                float radius=.437f*propSize(loot.form).z*lot.scale;
                spin=dotp(xy(a.pos-lot.base),heading(lot.yaw))/(.338f*radius);
            }
            if(lot.kind==K::BucketWheel){
                for(int id:s.sluices)if(gone(id))spin+=.411f*std::max(0.f,time-town[id].eaten-1.62f);
            }
            float nibble=0;
            if(lot.kind==K::WindMouse){
                float chase=yard.round<0?0.f:time-yard.round;
                spin=yard.round>=0?std::min(.717f,chase)*43.2f+std::max(.0f,chase-1.36f)*11.6f:0;
                float sniff=.5f+.5f*cosf(time*14.23f);
                nibble=(starting()?.485f:.216f)*sniff;
                local=local*rx(.071f*sinf(time*7.28f))*
                    ry(yard.round>=0?.17f*sinf(smooth(0,.61f,chase)*pi)*yard.dodge:0.f);
            }
            // Transfer the gust through the existing steering channel.
            // The scooter's fork, mirrors and front wheel steer as a unit.
            float turn=lot.kind==K::Scooter?.178f*breeze.z:0.f;
            if(lot.kind==K::Cart&&breeze.w>0){
                float along=dotp(v(breeze.x,breeze.y),heading(a.yaw));
                turn=-.047f*clamp(along,-1.f,1.f);
            }
            s.drawRig(list,loot.form,effect*local,nibble,turn,spin,time,false);
            if(j==s.busID){
                float dip=street::coachPitch(*this);
                if(dip!=0){
                    const auto& rig=s.rig[int(Body::Coach)];
                    M swing=street::coachSwing(a,dip);
                    for(size_t k=first;k<list.size();++k)
                        if(list[k].mesh==rig.base||list[k].mesh==rig.lid)
                            list[k].transform=swing*list[k].transform;
                }
            }
        }else{
            M root=effect*lotRoot(j);
            // Turn about the inclined shaft, never about the world origin.
            if(lot.kind==K::Parasol&&breeze.w>0){
                V push=xy(breeze.xyz);
                V bend=vec(rz(a.yaw),push)*(.023f/std::max(1.f,len(push)));
                root=root*basis(X,Y,Z+bend)*rz(.098f*breeze.z);
            }
            if(lot.kind==K::Marker&&breeze.w>0){
                // Flex over the incline in the direction of passing traffic.
                // The underside of the black foot is z = .029 - .060 / 2.
                V pressure=xy(breeze.xyz);
                V bend=vec(rz(a.yaw),pressure)*(.096f/std::max(1.f,len(pressure)));
                root=root*basis(X,Y,Z+bend,.001f*bend);
            }
            if(breeze.w>0)root=street::balance(root,lot.kind,xy(breeze.xyz));
            int id=detail?lot.nearID:lot.farID;
            if(id>=0)list.add(id,root);
            if(tree)for(int t=0;t<6;t++)if(lot.nearID==s.orchard[t][0]){
                list.add(s.crowns[t],root);break;
            }
        }
        if(hanging)quayside::grip(*this,list,lot,a,dist);
        // These span the path overhead. The orchard pennants extend far
        // past the gate's collision box, and the bench can cover the camera
        // before the player ever reaches the street.
        bool openFrame=lot.kind==K::Arch||j==s.canopySign||j==s.benchID;
        // On the way home the front camera looks back across the eaves.
        // Keep the roof solid in the normal chase view and during the intro.
        if(j==s.shopID&&size>2.4f&&p.y>0&&camera.eye.y<p.y)
            openFrame=true;
        if(j==s.shopID&&!studio.intact()&&p.x<darkroom::inner&&
           camera.eye.x>darkroom::outer-.057f&&p.y<-.48f&&!big())openFrame=true;
        // During a street-side pan the studio door shares its reveal
        // with the projecting masonry of the workshop. Clip both jambs
        // and this facade together, but never the pavement under the car.
        bool apronView=lot.kind==K::Workshop&&!big()&&streetTime>=0.f&&
            p.y>.117f&&p.y<4.6f&&camera.eye.y<.59f;
        bool studioApron=apronView&&fabsf(p.x-darkroom::doorX)<2.23f;
        bool sodaApron=apronView&&!consumed&&soda.unlocked>=0&&fabsf(p.x-fizz::doorX)<2.23f;
        if(studioApron||sodaApron)openFrame=true;
        if(openFrame){
            // Reserve 35/16 for the standing workbench. Tag only this site's
            // draws, leaving the swallow animation on the original aperture.
            // The soda threshold belongs to the jamb mesh. Use the same
            // underfoot protection as the lift platform during a turn.
            const float cutTag=sodaApron?2.21875f:
                j==s.shopID&&!big()&&!studioApron?2.15625f:
                j==s.benchID&&!consumed?2.1875f:2.25f;
            for(size_t k=first;k<list.size();k++)list[k].tint.w=cutTag;
        }
        if(!openFrame&&streetTime>=0&&dist<extent*1.93f+size*5.4f&&(!consumed||age<duration*.11f)){
            V aim=p+Z*size*.341f;
            V to=aim-camera.eye;
            float t=clamp(dotp(focus-camera.eye,to)/std::max(.01f,len2(to)));
            float dx=len(xy(camera.eye+to*t-focus));
            float breadth=tree?lot.half.z*1.38f:len(xy(lot.half))+.76f;
            constexpr float clearance=.69f;
            if(dx<breadth+size*clearance&&lot.kind!=K::Workshop){
                // If the lens would be inside a building, cull the entire obstructing lot in
                // the color pass. Its position in the world and its shadow are unchanged.
                bool inside=false,cutPanels=false;
                float padding=tree?size*.18f:lot.large()?size*.24f+.37f:size*.126f;
                if(lot.half.z>.137f*size&&!tree)for(float f:{0.f,.19f,.37f,.55f,.723f}){
                    V eye=camera.eye+to*f;
                    if(eye.z<a.pos.z+lot.half.z*2+1.224f+padding&&eye.z>a.pos.z-1.89f&&closeness(j,eye)<padding+.52f){
                        // A hit along the view ray can be just one panel of 07.
                        // Keep the full hide at the lens itself.
                        cutPanels=f>0.f&&j==s.busID&&a.removed;
                        inside=!cutPanels;break;
                    }
                }
                bool pole=lot.kind==K::Pole;
                if(pole&&dx<size*.83f)inside=true;
                // The narrow trees beside the tea stalls are often completely
                // outside the driver's silhouette. A wide cylinder clips a
                // crescent from their trunks. Test distance to the horizontal
                // sightline and keep a small cone for overhanging twigs.
                bool atSide=false;
                if((tree||lot.kind==K::Kiosk)&&afterBarrier()&&size<1.88f&&s.canopySign>=0&&
                   len2(xy(lot.base-s.sites[s.canopySign].base))<72.f){
                    V arm=xy(to);
                    float z=clamp(dotp(xy(d),arm)/std::max(.001f,len2(arm)));
                    float gap=len(xy(d)-arm*z)-std::max(lot.half.x,lot.half.y);
                    // A projecting counter beside the same lane used to
                    // lose a circular slice, then the entire stall. Clear it
                    // only if the full oriented footprint stays off the ray.
                    if(tree)atSide=gap>size*(.189f+.331f*z);
                    else if(!fragmented(j)){
                        V side=unit(crossp(arm,Z));
                        float width=std::abs(dotp(side,across(a.yaw)))*lot.half.x+
                                    std::abs(dotp(side,heading(a.yaw)))*lot.half.y;
                        atSide=std::abs(dotp(side,d))-width>size*.489f;
                        if(atSide)inside=false;
                    }
                }
                for(size_t k=first;k<list.size();k++){
                    auto& draw=list[k];
                    draw.tint.w=inside?3.f:pole?1.f:atSide?1.75f:tree&&size>2.81f?2.03125f:lot.large()?2.09375f:2.f;
                    if(cutPanels){
                        // Widen the cut on panels centred inside the player
                        // clearance or reaching the core from outside it.
                        const auto& bounds=s.meshes[draw.mesh].bounds;
                        float radius=.5f*len(vec(draw.transform,bounds.size()));
                        float reach=std::max(size*clearance,size*.341f+radius);
                        if(len2(pt(draw.transform,bounds.center())-aim)<reach*reach)draw.tint.w=2.25f;
                    }
                }
            }
        }
        if(!consumed&&dist<extent*2.54f+size*9.74f){
            V4 imprint=scar(j);
            if(imprint.w!=0)for(size_t k=first;k<list.size();k++)list[k].mark=imprint;
        }
        if(lot.kind==K::Dock&&!consumed&&dist<65.f&&first<list.size()){
            M frame=a.removed?effect*lotRoot(j):list[first].transform;
            quayside::berth(*this,out.moving,j,frame,list[first].tint.w,dist);
        }
        if(!consumed&&lot.moving()&&lot.base.y>quay&&lot.base.z<waterZ+.53&&lot.kind!=K::Buoy&&lot.route!=Route::Drift)
            if(!powerHolds(j))quayside::shipWash(*this,list,j,dist);
    }
}
void Game::drawWeather(Shot& out)const{
    auto& l=out.moving;auto& s=*scene;
    paintShore(out);
    quayside::stations(*this,l);
    if(inWater()&&size>4&&grounded&&!afloat(body)&&len2(xy(velocity))>.36f*.36f){
        float speed=len(xy(velocity)),f=clamp(speed/6,.27,1.1);
        float force=smooth(.36f,2.38f,speed);
        V course=xy(velocity)/speed,sideways=crossp(course,Z);
        l.add(s.wake,basis(sideways,course,Z,road(p.x,p.y,mix(-.111f,.116f,force)))*
                     scale(v(size*1.141f,size*1.211f*f,1)));
        Random spray{2541};
        for(int j=0;j<51;j++){
            float t=fmodf(time*1.16f+spray.rnd(),1);
            float side=j%2?1:-1;
            float offset=(.156f+t*.301f)*side;
            V d=course*(.35f-.87f*t)+sideways*offset;
            V q=p+size*(d+Z*(sinf(pi*t)*spray.rnd(.01f,.124f)*force))+spray.box(.331,.395,.084);
            float radius=spray.rnd(.047f,.185f)*size*(1-t)*force;
            if(q.y>=quay&&radius>.041f)l.add(s.foam,trans(q)*scale(radius));
        }
    }
    if(time-chainAt<.58f&&comboPulse>0){
        float u=clamp((time-chainAt)/.58f);
        float mult=(time-boostAt<.58f)?1.32f:1.f;
        for(int j=0;j<13;j++){
            float a=j*tau/13+u*1.59f;
            V q=p+heading(a)*size*(.274f+.394f*sqrtf(u))*mult+Z*((.228f+.22f*sinf(pi*u)+.135f*sinf(3*a+u*2))*size);
            l.add(s.fx[Glint],trans(q)*rz(a)*rx(u*6.73f)*scale(4.58f*size*mult*sinf(.014f+u*3.114f)));
        }
    }
    // A toy horn gives a short puff ahead of the bumper. Save the three
    // full-width pulses for the actual area power behind the stone rails.
    if(echo>0&&body==Body::Toy&&!afterBarrier()&&!canProject()){
        float t=(.74f-echo)/.273f;
        if(!relaxed&&t>0&&t<1){
            V q=p+heading(yaw)*size*(.39f+.46f*t);
            float r=size*(.14f+.52f*t);
            l.add(s.wave,trans(road(q.x,q.y,.057f))*rx(descent(q.y))*rz(-yaw)*scale(v(r,r*.54f,r*.45f)));
        }
    }else if(echo>0&&!powerEcho()){
        for(int j=0;j<3;j++){
            float t=1-echo/.74f-j*.122f;if(t<=0||t>.91f)continue;
            float r=size*(.27f+t*2.5f)*power(body).reach;
            l.add(s.wave,trans(road(p.x,p.y,.053f+size*.092f*t))*rx(descent(p.y))*scale(v(r,r,r*.643f)));
        }
    }
}
void Game::drawLightShow(Shot& out)const{
    auto& s=*scene;
    float t=time-win;
    if(t>14)return;
    Random noise{6201};
    for(int i=0;i<12;i++){
        float f=(t-i*.853f)/1.819f;
        V origin=road(bridgeX+noise.rnd(-71,69),noise.rnd(148,208),noise.rnd(31,73));
        if(f<=0||f>=1.f)continue;
        int tint=std::array<int,5>{0xffca77,0xf04e37,0x4effc5,0xff9556,0xfff6ac}[i%5];
        for(int j=0;j<57;j++){
            V d=unit(noise.box());
            float mag=noise.rnd(7,23);
            V q=origin+d*mag*(1-expf(-3.72f*f))-Z*(11.83f*f*f);
            float r=noise.rnd(1.64f,6.18f)*(1-f);
            out.moving.add(s.spark,along(q-d,q+d)*scale(v(r,r,r*1.846)),w4(color(tint),1));
        }
    }
}
}
