#include "Play.hpp"
#include "SwallowSpring.hpp"
#include "LooseBoard.hpp"
#include "ShopFlakes.hpp"
#include "HillHorn.hpp"
namespace alley {
namespace {
// The lens may pass only centimetres from a knob or a flying spark.
// Keep projected diameter below 0.5% of the view height for dust,
// 1.8% for glints. Leave the emitter, spin and random stream alone.
void fitMotes(Draws& draws,const Models& models,const Camera& cam,V player,float length){
    V ray=player+Z*(.30f*length)-cam.eye;
    float proj=1.f/std::max(.01f,len2(ray));
    int dust=models.fx[Dust],shine=models.fx[Glint];
    for(auto& draw:draws){
        if(draw.mesh!=dust&&draw.mesh!=shine)continue;
        bool spark=draw.mesh==shine;
        M& m=draw.transform;
        V rel=pt(m)-cam.eye;
        float depth=dotp(cam.forward,rel);
        if(depth<=0.f)continue;
        float scale=len(vec(m,Z));
        float cap=depth*cam.tangent*(spark?3.5f:4.12f);
        float start=.74f*cap;
        float fade=smooth(cam.nearZ,cam.nearZ+.143f,depth);
        if(scale>start){
            // Rational shoulder: value and slope both meet at start.
            float d=scale-start,room=cap-start;
            fade*=(start+d*room/(d+room))/scale;
        }
        if(spark){
            // When a foreground fitting gets cut away, its sparkle must
            // not survive on the player's back. Keep sparks at the bite.
            float t=dotp(rel,ray)*proj;
            if(t>0.f&&t<.88f){
                float r=length*(.051f+.42f*t);
                float edge=1.f-smooth(.54f*r*r,1.58f*r*r,len2(rel-t*ray));
                fade*=1.f-edge*(1.f-smooth(.65f,.88f,t));
            }
        }
        if(fade<1.f)for(int i=0;i<3;i++)m.columns[i]*=std::max(.0001f,fade);
    }
}
// Small chips on the straight grade between the baskets and the crossing.
// Preserve the centre's simulated bounce, measuring it above the corner
// touching the pavement. The old .003 m pad belongs to the physics only.
bool marketChip(Draws& draws,const Scene& s,const Broken& d,float k){
    const int slot=int(d.type)-EffectTotal;
    const bool plank=d.mesh>=0&&d.mesh==s.plankEnd;
    if(d.board||(d.mesh>=0&&!plank)||(plank&&slot!=int(Break::Timber)))return false;
    if(slot!=int(Break::Timber)&&slot!=int(Break::Stone)&&slot!=int(Break::Foam))return false;
    // Fade the correction out before the sidewalk and road profile changes.
    float edge=std::min(3.21f-fabsf(d.p.x),std::min(d.p.y-(roadEnd-4.f),20.1f-d.p.y));
    if(edge<=0)return false;
    float z=ground(d.p.y),air=std::max(0.f,d.p.z-z-d.rest);
    int id=plank?d.mesh:s.flakes[slot];
    const auto& mesh=s.meshes[id];
    auto& box=mesh.bounds;
    // Keep the eligibility boundary fixed while a resting chip fades.
    float radius=d.size*len(simd_max(simd_abs(box.l),simd_abs(box.h)));
    float band=2*radius+.038f;
    if(air>=band||edge<=radius)return false;
    float weight=(1-smooth(0,band,air))*smooth(radius,radius+.16f,edge);

    float t=d.stopped<0?d.age:d.stopped;
    float settle=d.stopped<0?0:smooth(0,.123f,d.age-t);
    float roll=t*d.spin.x,bank=roll*(plank?.781f:.85f);
    // The final bounce kills yaw. Tip to the nearer face instead of
    // snapping flat, or winding all the way back to the original face.
    if(settle>0){
        roll-=remainderf(roll,pi)*settle;
        bank-=remainderf(bank,pi)*settle;
    }
    const float slope=descent(roadEnd);
    M r=rx(slope*settle)*rz(t*d.spin.z+d.azimuth)*rx(roll)*ry(bank);
    V up=vec(simd_transpose(r),v(0,-tanf(slope),1));
    float support=.5f*dotp(simd_abs(up),box.size())-dotp(up,box.center());
    if(settle<1&&(plank||slot!=int(Break::Timber))){
        // The split stone and the stepped end of a plank need their
        // actual outline until they rest on a broad face.
        support=0;
        for(uint32_t i=mesh.start;i<mesh.start+mesh.count;i++){
            const auto& q=s.vertices[s.indices[i]].p;
            support=std::max(support,-dotp(up,v(q.x,q.y,q.z)));
        }
    }
    V p=d.p;
    p.z=mix(p.z,z+air+k*support,weight);
    draws.add(id,trans(p)*r*scale(k));
    return true;
}
}
void Game::drawCopper(Shot& out,int foodID)const{
    const Food& f=food[foodID];
    int k=winding::pulled(f.roll);
    if(!k)return;
    for(const auto& hit:marks)if(hit.loose==foodID){
        float dt=time-hit.bitten;
        // A new mark on the bare wood is a normal toothprint, not a pull.
        if(dt<0||dt>=winding::snapTime||fabsf(hit.at.z-winding::tornHeight(k))>.001f)return;
        float u=dt/winding::snapTime;
        V d=unit(xy(hit.at)),side=crossp(Z,d);
        V origin=f.p+d*winding::radius+Z*hit.at.z;
        V lip=mouth(),tip=mix(origin,lip,smooth(.0f,.44f,u));
        float slack=(1-smooth(.47f,.97f,u))*(relaxed?.63f:1.f);
        V a=mix(origin,lip,smooth(.61f,1.f,u));
        float span=len(tip-a);
        if(span>.001f&&span<1.f){
            // Unspool at the cut and straighten at the lip. A fixed number
            // of little copper links is reused only during the release.
            float twist=tau*(1.88f-1.33f*u);
            V last=a;
            constexpr int steps=16;
            for(int j=1;j<=steps;j++){
                float t=float(j)/steps,angle=t*twist-3.61f*u;
                float r=std::min(.044f,span*.37f)*sinf(t*pi)*slack;
                V b=mix(a,tip,t)+(side*cosf(angle)+Z*(sinf(angle)+.63f)+d*.51f)*r;
                float length=len(b-last);
                if(length>.0007f)out.moving.add(scene->copperLink,along(last,b)*scale(v(1,1,length+.002f)));
                last=b;
            }
        }
        return;
    }
}
M Game::seatPose()const{
    float t=clamp(fall/.389f);
    int hits=4-*std::min_element(legHealth,legHealth+4);
    int bad=joinery.touched>=0?joinery.touched:weakest();
    float tHit=time-joinery.knock;
    float shake=relaxed?0:.045f*sinf(tHit*41.8f)*expf(-tHit*10.71f);
    float lean=stoolTilt+(.022f*std::max(0,hits)+shake)*((bad&1)?1:-1);
    if(fall>=0)lean=mix(stoolTilt+.059f*throwSide,.0f,t)+throwSide*sinf(pi*t)*.543f;
    float base=mix(topZ,.021,t*t)+.045f*fabsf(sinf((fall-.389f)*15))*expf(-10*std::max(0.f,fall-.389f))*(fall>=.389f);
    if(railReady)base=.051+.021*beamTimer;
    float a=railReady?.323f:0;
    return trans(v(stoolX,boardY,base))*rz(-stoolYaw*(1-t))*ry(lean)*rx(a);
}
void Game::drawStool(Shot& s)const{
    auto& m=*scene;auto &l=s.moving;
    const size_t first=l.size();
    const size_t cutStart=s.carvings.size();
    M board=seatPose();
    l.add(m.board,board);
    if(fall<.607f)for(int i=0;i<4;i++){
        if(fall<0)s.contact(foot(i),.083f);
        drawPost(s,i,postPose(i));
    }
    for(int k:{-1,1}){
        M rail=pose(stoolCenter(),stoolYaw)*trans(v(0,.103*k,.122))*ry(stoolTilt*.47f);
        if(fall>=0){
            float f=smooth(0,.565,fall);
            rail=pose(mix(pt(rail),stoolCenter()+v(-k*.713,k*.351,.022),f),f*k*1.234)*rx(f*pi);
        }
        if(fall<.607)l.add(m.rail,rail);
    }
    if(!has(Body::Toy)||time-busTime<.242||(time-morphed<.242&&body==Body::Toy&&fall>=0&&fall<2.3)){
        float a=smooth(0,.24,time-busTime);
        if(!has(Body::Toy))a=0;
        else if(body==Body::Toy&&time-morphed<.242)a=smooth(0,.24,time-morphed);
        V stop=mix(toy(),mouth(),a);
        float t=smooth(.0,.91,fall);
        float beta=mix(-stoolTilt,0,t)-throwSide*.73f*sinf(pi*t);
        M root=pose(stop,toyYaw+stoolYaw+throwSide*.41f*t)*rx(beta)*rz(.52*t)*scale(1-a*.992f);
        m.drawBus(l,root,0,t*18);
        for(int j:{-1,0,1})s.contact(pt(root,Y*(j*.097f)),.114);
    }
    if(fall>.37){
        for(int i=-2;i<=2;i++)s.contact(v(i*.116,boardY,.0),.204);
    }
    if(fall<0&&!big()){
        // Preserve the contact end of an intact or carved leg while the
        // camera passes through the brace. Both shapes use one aperture.
        float tag=streetTime>=0?2.25f:1.75f;
        for(size_t j=first;j<l.size();++j)l[j].tint.w=tag;
        for(size_t j=cutStart;j<s.carvings.size();++j)s.carvings[j].tint.w=tag;
    }
    drawJoinery(s);
}
// At full compression the two outer axle pairs meet at the same footprint.
// Keep the handover tied to the actual wheel mounts in drawRig().
static V foldedAxles(const Scene& m,Body b){
    if(b==Body::Toy)return v(.18f*busLength/axleX,.25f*busLength/axleY,.75f);
    if(b!=Body::Coach&&b!=Body::Workshop&&b!=Body::Post&&b!=Body::Popsicle)
        return v(.90f,.84f,.72f);
    const auto& r=m.rig[int(b)];
    float track=b==Body::Coach?1.026f:b==Body::Workshop?2.667f:b==Body::Post?.668f:.786f;
    float span=b==Body::Coach?.321f:b==Body::Workshop?1.5f*1.415f/r.length:.297f;
    return v(.18f*r.length/track,.25f/span,.36f/r.height);
}
// Normalised beam, wheelbase and height of the part of a shell that can
// fold. This lets a tall mast and a low hull meet at one silhouette instead
// of shrinking both models down to a point at the moment of the handoff.
static V foldedShell(const Scene& m,Body b){
    V extents=v(.61f,1,.52f);
    if(b==Body::Case)extents=v(.414f,1,.227f);
    else if(b==Body::Toy)extents=v(.415f,1,.483f);
    else if(b>=Body::Alarm){
        V d=propSize(b);
        extents=d/std::max(.01f,d.y);
    }else{
        const auto& rig=m.rig[int(b)];
        if(rig.base>=0&&rig.length>0){
            auto span=m.meshes[rig.base].bounds.size();
            extents=v(span.x/rig.length,1,rig.height);
        }
    }
    return simd_clamp(extents,v(.268f,1,.217f),v(1.231f,1,1.281f));
}
void Game::drawPlayer(Shot& sh)const {
    auto &m=*scene;
    float car=isBus()?smooth(.08f,.43f,time-busTime):0;
    if(circuit.indoors())car=body==Body::Case?0.f:1.f;
    float speed=clamp(len(velocity)*1.35f/std::max(1.f,size));
    float b=chompAmount();
    const auto hit=bitepose::read(*this);
    b=bitepose::opening(*this,hit,b);
    float biteSnap=smooth(.136f,.17f,biting)*(1-smooth(.17f,.236f,biting));
    float wiggle=.026f*sinf(bob)*speed,hop=.011f*speed*fabsf(cosf(bob));
    // Leave the display poses as authored. On the road the jaw,
    // springs and catches take the load, not the tyres or the hull.
    float q=hasMotion?0.f:biteSnap;
    float rebound=time-intake.settle;
    float flex=!hasMotion&&rebound<.31f?sinf(44.f*rebound)*expf(-rebound*14.f):0.f;
    float squash=landing*.061f+q*.034f+flex*.047f;
    float thud=time-movie.landing;
    if(thud>=0.f&&thud<.45f){
        float bounce=cosf(25.11f*thud)*expf(-thud*9.814f);
        squash+=.094f*bounce;
        wiggle+=.073f*sinf(thud*23.6f)*expf(-thud*8.3f);
    }
    float pulse=hasMotion?0.f:growth*.076f*sinf(growth*4.4f);
    float baseRise=(big()?std::abs(sinf(tilt))*size*.042f:0.f);
    float crossfall=!circuit.indoors()&&big()?(ground(p.y+size*.39f)-ground(p.y-size*.39f))/(size*.78f):0.f;
    float lean=atanf(crossfall*sinf(yaw));
    if(circuit.indoors()){
        if(circuit.area==venture::Reef)baseRise+=(1.f+sinf(time*1.87f))*.014f*size;
    }else if(inWater()){baseRise+=sinf(time*1.87f)*.093f;lean+=sinf(time*1.54f)*.024f;}
    float shove=.036f*b-.018f*biteSnap-.016f*flex;
    if(hasMotion){
        float reach=airJaw>=0.f?.024f:.036f;
        shove=(reach*b-.020f*hit.press+.006f*hit.returning-.008f*hit.swallow-.014f*hit.throat)*
              (1.f-.43f*smooth(7.f,33.f,size));
        if(tow.active()){
            // Tension runs to the loaded shoulder. The chassis responds
            // in the opposite direction without moving the collision feet.
            float tension=clamp(tow.tension);
            shove-=tension*.014f;
            wiggle-=hit.side*tension*(relaxed?.003f:.024f);
        }
    }
    float throwJaw=shove*size*(relaxed?.26f:1.f);
    M root=pose(p+heading(yaw)*throwJaw+Z*(size*(.0033f+hop)+baseRise),yaw)*ry(bank+wiggle+lean)*rx(tilt+shore.tilt)*scale(v(1+squash,1+q*.044,1-squash));
    // Workshop toys can be acquired before the ramp puzzle. Scale the whole rig from the same physical pivot.
    bool toyPose=pocketForm(body)||(!isBus()&&morphed>=0)||(body==Body::Toy&&morphed>=busTime&&time-morphed<.66f);
    // Taking the folding camera also enables the road controls. It must
    // not replay the first pencil-case-to-bus transformation over the mouse.
    const bool unfold=body==Body::CameraBox&&morphed>=0.f&&morphed==studio.taken&&
        (prior==Body::Case||prior==Body::WindMouse||prior==Body::Toy);
    // Taking the soda alley straight out of the shop also sets busTime.
    // A tin that never took the toy keeps a single lid and a single rack.
    if(toyPose||unfold||(hasMotion&&isBus()&&(morphed>=busTime||body==Body::Case)))car=1;
    if(circuit.indoors()&&body==Body::Case)car=0;
    M footprint=root;
    Body supported=Body::Case;
    float support=1.f;
    if(car<.994){
        float k=size/playerLength*(1-car*.945f)*(1+pulse);
        M a=root*scale(k);
        support=1.f-car*.945f;
        footprint=root*scale(support);
        bitepose::caseWithCatches(*this,sh,a,b,biteSnap,hit);
    }
    if(car>.005){
        M a=root*scale((car+sin(pi*car)*.16f)*(1+pulse*.42));
        bool home=body==Body::Workshop&&prior==Body::Coach&&brokenShop()&&fabsf(morphed-town[m.shopID].eaten)<.1f;
        float f=clamp((time-morphed-(home?.353f:0.f))/(home?.77f:.54f));
        if(home&&f<.48f)b=1.f-smooth(.15f,.48f,f);
        int target=home?m.shopID:m.busID;
        bool drive=f<1.f&&(home||body==Body::Coach)&&prior!=body&&morphed>=0&&
            target>=0&&target<int(town.size())&&town[target].eaten==morphed;
        // During a fold use the larger of the two visible footprints.
        // This is only the soft grounding shadow. Neither the actor's
        // actual size nor its collision volume changes here.
        if(car>=.994f)support=0.f;
        auto showBody=[&](Body shape,M frame,float jaw){
            if(hasMotion){
                float span=len(vec(frame,Y));
                if(span>support){footprint=frame;support=span;supported=shape;}
            }
            drawActor(sh,shape,frame,jaw);
        };
        // Let the new toy spring out of the old shell. The lens is
        // already pulling out of the radio at the first transformation.
        // Keep a body on the floor, even in the middle of that move.
        if(hasMotion&&f<1.f&&prior==body){
            // Selecting A, B, A in one key repeat leaves prior == body.
            // Never submit two identical racks, jaws and sets of wheels.
            showBody(body,a,b);
        }else if(unfold&&f<1.f){
            // Match the rear axles at the fold. The incoming camera still
            // has a short distance to travel when the new jaws take over.
            constexpr float snap=.54f*.39f;
            float age=time-morphed;
            bool old=age<snap,box=prior==Body::Case,mouse=prior==Body::WindMouse;
            V pressed=old?(box?v(1.31f,.91f,1.119f):mouse?v(1.025f,.983f,1.043f):v(1.302f,.924f,.782f)):
                          (box?v(.478f,1.066f,.452f):mouse?v(.575f,.908f,.474f):v(.50f,1.03f,.566f));
            float load=smooth(.073f,snap,age)*(1.f-smooth(snap,.454f,age));
            float spring=relaxed?0.f:sinf(pi*smooth(.31f,.54f,age));
            V stretch=mix(v(1,1,1),pressed,load)+v(.033f,.020f,.052f)*spring;
            float rest=box?.136f:mouse?.266f:.333f;
            float jaw=old?smooth(.028f,.12f,age)*mix(.67f,rest,smooth(.125f,.209f,age)):
                          (box?.82f:mouse?.78f:.707f)*(1.f-smooth(snap,.305f,age));
            float shift=mouse?(old?-.028f:.031f)*size*load:0.f;
            showBody(old?prior:body,a*trans(Y*shift)*scale(stretch),std::max(b,jaw));
        }else if(hasMotion&&f<1.f&&morphed>=0.f&&shellChange<0.f&&!home&&!drive){
            // selectBody retains the previous shell for the first .16 s
            // of a manual page. Exchange one intact rig at that very point
            // so a second page starts on the shell the player can see.
            float age=time-morphed;
            float tuck=bitepose::stroke(age,.019f,.16f,.417f);
            float rotate=relaxed?0.f:.118f*tuck;
            float span=1.f-(relaxed?.084f:.191f)*tuck;
            showBody(age<=.16f?prior:body,a*rz(rotate)*scale(span),b);
        }else if(f<1.f&&(prior==Body::Case||windup(prior))&&(windup(body)||body==Body::Toy)&&prior!=body){
            // Exchange shells at full compression. No frame has two
            // sets of wheels or a wind-up key poking through a closed lid.
            constexpr float snap=.385f;
            float load=smooth(.08f,snap,f)*(1.f-smooth(snap,.674f,f));
            float release=sinf(pi*smooth(snap,.891f,f));
            float kick=sinf(pi*smooth(.536f,1.f,f));
            float turn=relaxed?0.f:-.194f*load+.048f*release;
            V stretch=v(1.f-.134f*load,1.f-.232f*load,1.f-.382f*load);
            stretch+=v(.068f*release,.07f*release,.123f*release-.042f*kick);
            showBody(f<snap?prior:body,a*rz(turn)*scale(stretch),b*(1.f-load));
        }else if(drive){
            // Feast and selectBody share a timestamp only on acquisition.
            // Draw once, from the unscaled vehicle frame. Match the axles
            // under compression, then open the new body on the rebound.
            constexpr float snap=.39f;
            Body active=f<snap?prior:body;
            float load=smooth(.045f,snap,f)*(1.f-smooth(snap,.83f,f));
            float spring=relaxed?0.f:sinf(pi*smooth(.55f,1.f,f));
            V shape=mix(v(1,1,1),foldedAxles(m,active),load)+v(.043f,.051f,.069f)*spring;
            showBody(active,a*scale(shape),b*(1.f-load));
        }else if(hasMotion&&f<1.f&&shellChange>=0&&morphed==shellChange){
            constexpr float seam=.39f;
            const bool old=f<seam;
            const Body active=old?prior:body;
            V from=foldedShell(m,prior),to=foldedShell(m,body);
            V common=v(.844f*sqrtf(from.x*to.x),.758f,.673f*sqrtf(from.z*to.z));
            V folded=simd_clamp(common/(old?from:to),v(.518f,.7f,.422f),v(1.25f,1,1.215f));
            float compress=smooth(.051f,seam,f);
            float x=compress*(1.f-smooth(seam,.796f,f));
            float y=compress*(1.f-smooth(seam,.701f,f));
            float z=compress*(1.f-smooth(seam,.86f,f));
            float lift=relaxed?0.f:bitepose::stroke(f,.537f,.796f,.969f);
            float settle=relaxed?0.f:bitepose::stroke(f,.772f,.897f,1.f);
            V s=v(1,1,1)+(folded-v(1,1,1))*v(x,y,z);
            s+=v(.029f,.066f,.103f)*lift+v(.012f,-.014f,-.051f)*settle;
            float roll=relaxed?0.f:-.167f*x+.059f*lift;
            float reveal=old||relaxed?0.f:.309f*bitepose::stroke(f,.407f,.669f,.959f);
            float jaw=std::max(b*(1.f-x),reveal);
            if(biting>=0.f&&time-biting>morphed)jaw=std::max(jaw,b);
            showBody(active,a*rz(roll)*scale(s),jaw);
        }else{
            if(f<.56){
                float shrink=1-smooth(.0,.56f,f)*.971f;
                showBody(prior,a*scale(shrink)*rz(-f*1.37f),b);
            }
            if(f>.218){
                float show=smooth(.218,.87,f)+sinf(smooth(.39,1,f)*pi)*.138f;
                showBody(body,a*scale(show)*rz(.57f*(1-show)),b);
            }
        }
    }
    if(!hasMotion)footprint=root;
    float width=hasMotion?std::min(support,len(vec(footprint,X))):1.f;
    if(supported==Body::Workshop){
        // The bogies run outside the usual centre strip (x = 2.667 m).
        // Tuck one shadow under each pair rather than darkening the road
        // ahead of the teeth with one very large footprint.
        float unit=size/m.rig[int(supported)].length;
        sh.contact(pt(footprint),size*.32f*width);
        for(int x:{-1,1})for(int y:{-1,1})
            sh.contact(pt(footprint,v(2.38f*x,1.415f*y)*unit),size*.194f*width);
    }else for(int j=-1;j<=1;j++)
        sh.contact(pt(footprint,Y*(j*size*.298f)),size*.32f*width);
}
void Game::compose(Shot& out)const{
    if(circuit.indoors()){circuit.compose(*this,out);return;}
    out.annex=-1;out.atmosphere={};
    auto& m=*scene;
    auto& l=out.moving;
    out.shadows.clear();l.clear();out.scenery.clear();out.carvings.clear();out.length=size;out.shop=brokenShop()?0:1;
    out.studioOpen=-1;out.plaster={0,0,0,9};
    out.opening={};out.ripple={};out.pulse={};out.catchMark={};out.catchEdge={};
    out.loft={};
    out.release={};
    // Synchronize to the same axle handoff as drawPlayer, including the
    // pause while a workshop folds onto its bus. Nothing drives the lens.
    if(!relaxed&&shellChange>=0.f&&time-shellChange<.956f&&portraitMix<.04f&&quickTurn<.04f){
        bool house=body==Body::Workshop&&prior==Body::Coach&&brokenShop()&&
            fabsf(shellChange-town[m.shopID].eaten)<.001f;
        bool first=body==Body::Toy&&busTime==shellChange;
        float swap=house?.353f+.77f*.39f:first?.118f:.54f*.39f;
        float elapsed=time-shellChange-swap;
        float phase=(elapsed+.078f)/.314f;
        if(phase>0.f&&phase<1.f){
            float center=clamp(m.rig[int(body)].height*.37f,.228f,.423f);
            if(body==Body::Toy)center=.247f;
            V point=camera.project(p+Z*(size*center));
            if(point.z>.626f*size&&point.x>.12f&&point.x<.88f&&point.y>.125f&&point.y<.908f)
                out.release=w4(point,phase);
        }
    }
    out.scuff={};
    if(!relaxed&&!big()&&!brokenShop()&&time-grit.last<FloorDust::life){
        size_t active=0;
        for(V4 mark:grit.marks){
            float age=(time-mark.w)/FloorDust::life;
            if(mark.w<=0.f||age<0.f||age>=1.f)continue;
            float span=clamp(size,.18f,.67f);
            V lift=v(.031f*age,-.097f*age,age*(.28f-.086f*age))*span;
            out.scuff[active++]=w4(mark.xyz+lift,1.f-age);
        }
    }
    if(movie.hits&&hasLoft()&&!big()&&len2(p-cinema::heart)<49.f){
        float spread=(movie.hits-1.f+smooth(.0f,.227f,time-movie.cracked))/3.f;
        out.loft={movie.hammer.x,movie.hammer.y,spread,movie.broken<0?-1.f:time-movie.broken};
    }
    out.reelCount=movie.total();
    out.puppet={yaw,chompAmount(),appliance(body)?1.f:0.f,onGallery()?1.f:0.f};
    float lightAge=time-movie.burst;
    float projectionGain=projecting()?smooth(.0f,.123f,lightAge)*(1-smooth(2.456f,2.816f,lightAge)):0.f;
    out.projection={sinf(yaw),cosf(yaw),projectionGain,hasLoft()&&!big()&&len2(p-v(0,-3.f))<42.f?1.f:0.f};
    out.backdrop=Backdrop::Town;out.exposure=1;
    out.doorway={};out.gust={};out.waterHull={};out.waterRing={};
    if(!brokenShop()&&!big()&&fabsf(p.x)<5.1f&&p.y<6.f){
        float torn=0,sum=0;
        for(int i=0;i<wicket::total;i++)if(inset.missing(i)){
            sum+=wicket::panel(i%wicket::columns,i/wicket::columns).x;torn++;
        }
        float opened=inset.strike>=0?smooth(.0f,.21f,time-inset.strike):streetTime>=0&&inset.departed<0?1.f:0.f;
        float rip=clamp(torn*.053f);
        float gapX=torn>0?sum/torn:wicket::center;
        out.doorway={door,opened,gapX,rip};
        float when=std::max(inset.last,inset.strike);
        float lapse=when<0?6.f:time-when;
        float wind=when==inset.strike?1.f:inset.opened<0?.28f:.76f;
        float canopy=gone(m.treeID[0])?0.f:1.f;
        out.gust={when==inset.strike?.0f:gapX,lapse,wind,canopy};
        if(!relaxed){
            float outside=streetTime>=0?1.f-smooth(.073f,.933f,time-streetTime):0.f;
            float enter=1.f-smooth(-1.42f,.413f,p.y);
            float stepIn=smooth(-3.38f,-2.86f,p.y);
            out.exposure=1.f+.046f*enter*stepIn+.113f*outside+.064f*wind*(1.f-smooth(.074f,.351f,lapse));
        }
    }
    if(receiving()){
        out.ripple=w4(ear.source,ear.radius);
        out.pulse={time-ear.cast,0,0,0};
    }
    // X is the horn age. Positive Y is falling sawdust age and negative Y
    // is the strength of a patch of foam. ZW mark the respective source.
    // Each effect can be reconstructed after a save without storing particles.
    if(fall>0.f&&fall<1.76f&&brokenLeg>=0&&!brokenShop()&&!relaxed){
        V at=foot(brokenLeg);
        out.pulse.y=fall;out.pulse.z=at.x;out.pulse.w=at.y;
    }
    out.lightingKey=uint64_t(destroyed.size())*131+uint64_t(townCount)+uint64_t(damageRevision)*71437u;
    out.party=win>=0?smooth(0,1.5,time-win)*(1-smooth(7,18,time-win)):0;out.cam=camera;out.focus=p;out.time=time;out.flash=relaxed?0:std::max(bump*bump,flashTime);
    if(town[scene->shopID].hit>=0||focusID>=0){
        out.lightingKey+=uint64_t(town[scene->shopID].hp)*113219;
        if(focusID>=0)out.lightingKey+=uint64_t(focusID+1)*21871+uint64_t(town[focusID].hp);
    }
    if(!brokenShop())for(int side:{-1,1}){
        float knock=clamp(float(14-town[m.shopID].hp)*.089f);
        if(knock<.99f)l.add(m.shutter[side>0],hingePose(side,door)*ry(-knock*side*.87f)*rx(-knock*.44f));
    }
    out.subjectStart=int(l.size());
    drawPlayer(out);
    drawFizzRig(out);
    out.subjectCount=int(l.size())-out.subjectStart;
    drawSparks(out);drawPower(out);
    drawSlices(out);
    drawRadio(out);
    drawDial(out);
    drawInset(out);
    drawMarquee(out);
    drawKit(out);
    drawTrays(out);
    drawRubble(out);
    drawSmall(out);drawLinks(out);
    drawSoda(out);
    drawCinema(out);
    drawYard(out);
    drawStudio(out);
    if(!brokenShop()&&len2(p)<3600)drawStool(out);
    if(len2(p)<5200)drawBaskets(out);
    auto& spots=out.shadowCandidates;
    spots.clear();
    if(p.x< -3.f){
        // Retain the close contacts even when the lens points elsewhere.
        // Up to four more rolling fruit can borrow distant pickup slots.
        struct Fruit { float priority=0,radius=0;size_t index=0; };
        std::array<Fruit,5> best{};
        float crowd=0;
        for(int j:routes){
            const auto& lot=m.sites[j];
            if(lot.kind!=K::Mandarin)continue;
            const auto& fruit=town[j];
            // Eating removes the contact now, but eases the next one into its place.
            float hold=fruit.gone()?1-smooth(0,.46f,time-fruit.eaten):1.f;
            if(hold<=0)continue;
            V foot=fruit.pos;
            float d=len2(foot-p);
            if(d>=256.f)continue;
            crowd+=hold*(1-smooth(28.f,53.f,d));
            float r=lot.half.x*1.28f;
            float near=r*(1-smooth(16.f,42.25f,d));
            V rel=foot-camera.eye;
            // Keep the demand envelope stable during the bite zoom.
            float depth=dotp(rel,camera.forward),h=depth*.56f;
            float border=std::min(h-fabsf(dotp(rel,camera.up)),
                                  h*camera.aspect-fabsf(dotp(rel,camera.right)));
            float view=smooth(-.65f,1.12f,border)*(1-smooth(14.f,19.f,depth));
            float far=r*(1-smooth(132.f,228.f,d))*(1-smooth(16.5f,18.f,foot.y));
            if(std::max(near,far)<.014f)continue;
            // GroveLand's curved walks are 31-35 mm above the turf.
            // Soften across the brick lip. Outside the arch is the asphalt.
            bool south=foot.y< -5.62f;
            float a=south?(-5.28f-foot.y)*.28f:(16.07f-foot.y)*.47f;
            float x=foot.x+(south?33.05f:32.94f)-(south?1.49f:1.05f)*sinf(a);
            float slope=(south?.4172f:.4935f)*cosf(a);
            float edge=fabsf(x)-(south?1.291f:1.74f)*sqrtf(1+slope*slope);
            float grade=mix(south?.05f:.046f,.015f,smooth(-.13f,.27f,edge));
            foot.z=ground(foot.y)+(foot.y>16.77f?-.031f:grade);
            if(far>near){
                Fruit q{hold*(far-near)/sqrtf(1.f+d),fruit.gone()?0.f:mix(near,far,view),spots.size()};
                for(auto& slot:best)if(q.priority>slot.priority)std::swap(slot,q);
            }
            spots.push_back({d,foot,fruit.gone()?0.f:near});
        }
        // The first stretch beyond the arch is already dense with close fruit.
        float spare=(1-smooth(2.f,4.f,crowd))*(1-smooth(16.f,18.f,p.y));
        for(auto& q:best)if(q.priority>best.back().priority){
            auto& f=spots[q.index];
            float t=smooth(0.f,.412f,1-best.back().priority/q.priority);
            f.radius=mix(f.radius,q.radius,t*spare);
        }
        std::erase_if(spots,[](auto& f){return f.radius<.014f;});
    }
    // Share the loose fruit's contact budget. Fade before the edge of the
    // cached neighbourhood so crossing a cell never pops a whole shadow.
    if(p.y>18.f&&p.y<62.f&&size<4.f)for(int j:nearby){
        const auto& lot=m.sites[j];
        if((lot.kind!=K::Melon&&lot.kind!=K::Pineapple)||town[j].gone())continue;
        V at=town[j].pos;
        float d=len2(at-p);
        if(d<12.25f){
            float r=lot.half.x*1.47f;
            spots.push_back({d,at,r*(1.f-smooth(6.25f,12.25f,d))});
        }
    }
    int ribbons=!relaxed&&hill::inFlight(*this)?3:0;
    for(auto& f:food){
        if(f.eaten>.206f||(f.eaten<0&&len2(f.p-p)>2704))continue;
        if(f.eaten>=0&&(sliced(-1-int(&f-food.data()))||carriedSmall(int(&f-food.data()))))continue;
        float age=f.eaten*jawTempo();
        float u=smooth(.002f,.153f,age),r=foodR[f.kind]*f.size;
        if(u>=1.f)continue;
        float a=u*pi;
        V lip=mouth();
        float drawIn=smooth(.093f,.151f,age);
        V q=mix(f.p,lip,u)+Z*(std::min(len(f.p-lip)*.38f,size*.146f)*sinf(a));
        q-=heading(yaw)*size*.092f*drawIn;
        if(u>0)q+=across(yaw)*sinf(a)*size*.046f*sinf(f.angle);
        if(ribbons>0&&f.eaten<0&&f.thrown&&len2(f.p-p)<42.25f*size*size&&
           (hill::citrus(f)||f.kind==CartOrange||f.kind==FallenMelon)&&!goldOrange(int(&f-food.data()))){
            // A short tapered trail reconstructed behind the actual fruit
            // from the discrete ballistic integrator. No particles to save.
            --ribbons;
            float age=std::max(0.f,.74f-echo);
            float rise=f.p.z-ground(f.p.y);
            float height=smooth(.017f,.109f,rise);
            float gravity=hill::citrus(f)?9.31f:9.81f;
            V center=q+Z*(.94f*r),tail=center;
            for(int i=0;i<4&&height>.01f;++i){
                float back=std::min(age,.036f*(i+1));
                V tip=center-f.velocity*back-Z*(.5f*gravity*back*(back-stepTime));
                float d=len(tip-tail);
                if(d<.002f)break;
                float width=height*r*(2.75f-.568f*i);
                l.add(m.spark,along(tail,tip)*scale(v(width,width,d*4.09f)),
                      V4{1.f,.97f-.122f*i,.655f-.129f*i,1.75f});
                tail=tip;
                if(back>=age)break;
            }
            if(height>.01f){
                V glint=center+Z*r*1.73f;
                float gleam=r*height*(46.f+13.f*sinf(age*25.f+f.angle));
                l.add(m.fx[Glint],trans(glint)*rz(-viewYaw)*ry(.27f)*scale(v(gleam*.47f,gleam*.58f,gleam)));
                l.add(m.fx[Glint],trans(glint)*rz(-viewYaw)*ry(1.84f)*scale(v(gleam*.41f,gleam*.58f,gleam*.81f)));
            }
        }
        if(f.eaten<0&&goldOrange(int(&f-food.data()))){
            int index=int(&f-food.data())-chute.fruit;
            float theta=4.686f*time+index;
            for(int j=0;j<3;j++){
                V mote=q+heading(theta+j*2.094f)*r*1.32f+Z*r*(1.472f+.48f*sinf(1.69f*theta+3.833f*j));
                l.add(m.fx[Glint],trans(mote)*ry(-theta+j)*scale(1.106f+.288f*sinf(theta*2.41f+j)));
            }
        }
        if(f.kind==Key){
            q.z+=.007+.006*sinf(time*2.7f+q.x);
            if(len(q-p)<1.33f)l.add(m.fx[Glint],trans(q+v(.025,0,.024))*scale(1.3f+.67f*sinf(time*6)));
        }
        float k=f.size*(1-.129f*u-.846f*smooth(.074f,.147f,age));
        M root=pose(q,f.angle+.65f*a);
        int jewel=f.kind==Marble?kit.gem(int(&f-food.data())):-1;
        if(f.kind==Marble){
            root=trans(q+Z*r)*rz(-f.angle)*rx(f.roll)*trans(-Z*r);
            if(jewel>=0&&len2(f.p-p)<6.77f&&f.eaten<0){
                l.add(m.fx[Glint],trans(q+Z*(2*r+.015f))*ry(time*2.56f)*scale(1.04f+.31f*sinf(time*5.4f)));
            }
        }
        else if(f.kind==Tangerine||f.kind==BigOrange||f.kind>=CartOrange){
            float pivot=r*.92f;
            if(f.kind<CartOrange&&f.thrown&&f.eaten<0){
                // A fruit leaves its woven pad at unit scale. Expand about
                // the same core as hitBasket over the first six steps. A
                // previous toss hasn't rolled from zero on this impact.
                const auto& box=baskets[f.p.x>0];
                float dt=.231f-box.shake;
                if(dt<.05f&&len2(f.p-box.base())<1.f&&
                   fabsf(wrap(f.roll+dt*len(xy(f.velocity))/r))<.001f){
                    k=mix(1.f,f.size,smooth(0,.05f,dt));
                    pivot=foodR[f.kind]*k*.92f;
                }
            }
            root=trans(q+Z*(r*.92f))*rz(-f.angle)*rx(f.roll)*trans(-Z*pivot);
        }
        else if(f.kind==LegPiece){
            int index=int(&f-food.data());
            if(loosePost(index)){
                M leg=root*ry(f.roll)*rx(.29f*a)*scale(k)*trans(-Z*.1375f);
                drawPost(out,index-joinery.fallen,leg);
                if(f.eaten<0)spots.push_back({len2(f.p-p),f.p,r*1.42f});
                continue;
            }
            root=root*ry(f.roll)*trans(-Z*.1375f);
        }
        else if(f.kind==RailPiece){
            int n=int(&f-food.data());
            if(shedBoard(n)){
                int part=cinema::saved[n-movie.fallen];
                V pivot=cinema::board(part)-Z*.031f;
                l.add(m.gallery.wood[part],root*rx(f.roll+.29f*a)*scale(k)*trans(-pivot));
                if(f.eaten<0)spots.push_back({len2(f.p-p),f.p,r*1.07f});
                continue;
            }
            root=root*rx(pi);
        }
        else if(f.kind==Nut&&f.p.x<-.27&&f.p.x>-.29)root=root*trans(Z*.010)*ry(.86);
        int mesh=jewel>=0?m.stars[jewel]:m.pickups[f.kind];
        if(f.kind==CableDrum){
            mesh=m.spoolAfter[winding::pulled(f.roll)];
            if(f.eaten<0)drawCopper(out,int(&f-food.data()));
        }
        l.add(mesh,root*rx(.29f*a)*scale(k));
        // A sideways bite can fling a loose orange into the chasing lens.
        // Cut away only the airborne foreground, never the fruit ahead or
        // an orange already on the ground that the player can steer toward.
        if(f.thrown&&f.eaten<0&&(f.kind==Tangerine||f.kind==BigOrange))
            l.back().tint.w=1.75f; // same narrow cone as the flying slats
        if(f.kind==Tin&&f.eaten<0&&portraitMix>.05f)l.back().tint.w=2.25f;
        if((f.kind==CableDrum||f.kind==Basin)&&f.eaten<0)l.back().mark=scar(-1,int(&f-food.data()));
        // A tree releases nine oranges at once. While they are above
        // the floor contact cylinder, keep those slots for rolling fruit.
        if(f.kind==CartOrange&&f.thrown&&f.p.x< -12.f&&f.p.x> -55.f&&
           f.p.y<16.77f&&f.p.y> -31.8f&&
           f.p.z-ground(f.p.y)>r*1.42f+.13f)continue;
        if(f.eaten<0)spots.push_back({len2(f.p-p),f.p,r*1.42f});
    }
    // Only unused GPU contact slots can reach the ground shader. Stop at
    // this exact budget, especially when a whole market cart falls over.
    size_t free=Shot::maxContacts-std::min(out.shadows.size(),Shot::maxContacts);
    size_t count=std::min(free,spots.size());
    if(count){
        auto nearer=[](const auto& a,const auto& b){return a.d<b.d;};
        if(spots.size()<=64)std::sort(spots.begin(),spots.end(),nearer);
        else std::partial_sort(spots.begin(),spots.begin()+count,spots.end(),nearer);
        for(size_t i=0;i<count;i++)out.contact(spots[i].p,spots[i].radius);
    }
    V lips=debris.empty()?O:mouth();
    for(const auto& d:debris){
        if(d.board&&d.mesh>=0){
            if(boardSize(d)>.001f){
                M frame=boardPose(*this,d,lips);
                l.add(d.mesh,frame,V4{1,1,1,d.stopped<0?1.75f:1.f});
            }
            continue;
        }
        float u=d.age/d.ttl;
        float k=d.size*(1-smooth(.73f,1.f,u));
        if(k>.001f&&d.type>=EffectTotal&&shavings::draw(*this,l,d,k,d.coating))continue;
        if(k>.001f&&d.type>=EffectTotal&&marketChip(l,m,d,k))continue;
        if(d.mesh>=0&&k>.001f){
            float t=d.stopped<0?d.age:d.stopped;
            float settle=d.stopped<0?0:smooth(.0f,.123f,d.age-d.stopped);
            float slope=descent(d.p.y);
            M yawed=rz(d.azimuth+d.spin.z*t);
            float roll=t*d.spin.x;
            M model=trans(d.p)*rx(slope*settle)*yawed*
                rx(wrap(roll)*(1-settle))*ry(wrap(roll*.781f)*(1-settle));
            l.add(d.mesh,model*scale(k));
        }else if(k>.001){
            int mesh=d.type>=EffectTotal?m.flakes[int(d.type)-EffectTotal]:m.fx[d.type];
            M model=trans(d.p);
            if(d.type==Chip&&d.stopped>=0){
                float settle=smooth(0,.118f,d.age-d.stopped);
                float roll=d.stopped*d.spin.x;
                model=model*rx(descent(d.p.y)*settle)*rz(d.stopped*d.spin.z)*
                    rx(wrap(roll)*(1-settle))*ry(wrap(roll*.85f)*(1-settle));
            }else{
                float a=d.bounces>2?0:d.age*d.spin.x;
                model=model*rz(d.age*d.spin.z)*rx(a)*ry(a*.85);
                if(d.type==Glint&&len2(d.p-lips)<.16f*size*size)
                    k*=.52f+.48f*smooth(.055f*size,.40f*size,len(d.p-lips));
            }
            l.add(mesh,model*scale(k));
        }
    }
    if(!brokenShop()&&!gone(m.fanID)&&!fragmented(m.fanID)&&len2(p)<1200)
        l.add(m.fan,trans(m.fanHub)*rz(-.855)*rx(pi/2)*rz(time*7.22f)*scale(1.064));
    Random mote{937367};
    if(atShop()||(!brokenShop()&&p.y<2&&fabsf(p.x)<4))for(int i=0;i<147;i++){
        V pos=v(mote.rnd(-1.46,1.46),mote.rnd(-3.37,-.02),mote.rnd(.066,1.61));
        pos+=v(.104*sinf(i+time*.7),.056*cosf(i*5+time*.54),.041*sinf(2*i+time));
        // Advance the stream even when the lens culls a speck. Otherwise
        // walking past one particle relocates every following one.
        float grain=mote.rnd(.39,1.36);
        if(pos.y>camera.eye.y-1)l.add(m.fx[Dust],trans(pos)*scale(grain));
    }
    if(out.pulse.y>0.f){
        Random saw{2185369u+unsigned(brokenLeg)*83189u};
        for(int i=0;i<38;i++){
            // First the splintered joint, then the broad seat striking
            // both edges at .389 s. Large flecks settle before fine grit.
            bool second=i>=16;
            float t=fall-(second?.389f:0.f)-saw.rnd(.001f,.081f);
            V source=second?stoolCenter()+v(saw.rnd(-.366f,.366f),saw.rnd(-.166f,.166f),.016f):
                              foot(brokenLeg)+Z*saw.rnd(.03f,.143f);
            float weight=saw.rnd(.5f,1.f),angle=saw.rnd(-pi,pi);
            V impulse=heading(angle)*saw.rnd(.301f,1.07f)+Z*saw.rnd(.21f,.883f);
            float life=1.474f-.528f*weight;
            if(t<0.f||t>=life)continue;
            V pos=source+impulse*((1.f-expf(-t*2.84f))*.352f)-v(.083f*t,.168f*t,.191f*weight*t*t);
            if(pos.z<=.004f)continue;
            float size0=(.332f+.938f*weight)*smooth(.0f,.057f,t)*(1.f-smooth(.33f,life,t))*smooth(.0f,.024f,pos.z);
            if(size0>.06f)l.add(m.fx[Dust],trans(pos)*scale(size0));
        }
    }
    if(out.gust.z>0&&out.gust.y<1.78f&&!relaxed){
        Random breeze{7490393};
        for(int j=0;j<57;j++){
            float t=out.gust.y-breeze.rnd(.01f,.289f);
            V q=v(out.gust.x+breeze.rnd(-.532,.537),breeze.rnd(-.021,.245),breeze.rnd(.043f,.72f));
            V wind=breeze.box(.79f,.434f,.351f)-Y*(1.468f*out.gust.z);
            if(t<0||t>1.47f)continue;
            q+=wind*(1-expf(-2.08f*t))+.124f*Z*sinf(t*4.12f+j*.412f);
            q.z-=.267f*t*t;
            if(q.z<.013f)continue;
            float size0=(1-smooth(.519f,1.47f,t))*(.417f+out.gust.z*.578f);
            if(size0>.01f)l.add(m.fx[Dust],trans(q)*scale(size0));
        }
    }
    drawDistricts(out);drawWeather(out);drawBay(out);drawTraffic(out);
    drawNeighbours(out);
    if(afterBarrier())circuit.drawDoors(*this,out);
    drawLine(out);
    drawFestivities(out);
    if(win>=0)drawLightShow(out);
    drawSprays(out);
    if(!brokenShop()){
        out.biteLight.z=1.f+soda.open(time);
        out.biteLight.w=soda.street(time);
    }
    fitMotes(l,m,camera,p,size);
}
void Game::drawActor(Shot& sh,Body b,M root,float bite)const{
    const auto& m=*scene;auto &l=sh.moving;
    if(b==Body::Case){
        auto hit=b==body?bitepose::read(*this):bitepose::Stroke{};
        bitepose::caseWithCatches(*this,sh,root*scale(size/playerLength),bite,0,hit);
        return;
    }
    if(b==Body::Toy){
        M a=root*scale(size/busLength);
        const auto hit=b==body?bitepose::read(*this):bitepose::Stroke{};
        auto first=l.size();
        M roof=drawLoadedToy(*this,l,a,bite,hit);
        if(hasMotion){
            bitepose::catches(*this,l,roof,true,bite,hit);
            bitepose::lampShades(*this,l,roof,bite,hit);
            bitepose::watch(*this,l,b,first,bite,hit);
        }
        if(lionReady()&&!movie.all())drawLion(l,roof,bite);
        m.clockFace(l,roof*trans(v(0,-.105f,.174f))*scale(.0196f),windDial(),hotBite()>.031f);
        if(movie.all()){
            M stand=roof*trans(v(.019f,.073f,.175f))*scale(.126f);
            l.add(m.gallery.projectorKit,stand);
            for(int k:{-1,1})l.add(m.gallery.disc,stand*trans(v(-.136f,k*.152f,.232f))*rx(time*(projecting()?14.6f:2.33f)));
        }
        hangCarp(l,roof*trans(v(-.072f,-.086f,.159f)),.126f,.106f,bite);
        if(prize>=0){
            float u=clamp((time-prize)/.42f);
            float s=smooth(0,.92,u)+.16f*sinf(pi*u);
            if(s>.01f)l.add(m.winder,roof*trans(v(0,-.018,.172))*rz(time*.69f+travel*3.11f)*scale(s));
        }
        float tyre=hasMotion?len(vec(a,Y))*busLength:size;
        for(int i:{-1,1})for(int j:{-1,1})sh.contact(pt(a,wheelOffset(i,j)-Z*wheelR),tyre*.09f);
        return;
    }
    const Rig& rig=m.rig[int(b)];
    M a=root*scale(size/rig.length);
    if(pocketForm(b)&&p.y< -4.46f&&p.y> -6.23f&&atShop()&&fabsf(p.x)<hatchHalf+.37f){
        float tuck=smooth(4.46f,4.864f,-p.y)*(1-smooth(5.854f,6.23f,-p.y));
        float h=rig.height*size*(b==Body::Hopper?1.226f:1.14f);
        a=a*scale(v(1,1,mix(1.f,clamp((.729f-p.z)/h,.45f,1),tuck)));
    }
    if(hasMotion&&bitepose::drawVehicle(*this,sh,b,a,bite))return;
    auto first=l.size();
    m.drawRig(l,b,a,bite,steer,wheelSpin,time,true);
    if(hasMotion)bitepose::watch(*this,l,b,first,bite,b==body?bitepose::read(*this):bitepose::Stroke{});
    // Project the last print on the moving ground-glass back. The top jaw
    // carries the screen and the viewfinder, so it also carries the image.
    // Reuse the little illustrations, including their original proportions.
    if(b==Body::CameraBox&&studio.print>=0.f&&studio.taken>=0.f){
        const float age=time-studio.print;
        const float reveal=relaxed?1.f:smooth(.024f,.236f,age);
        if(reveal>.002f)for(size_t j=first;j<l.size();j++)if(l[j].mesh==rig.chin){
            V dims=propSize(b);
            float height=dims.z/(dims.y*.64f),ratio=dims.z/dims.x;
            M film=l[j].transform*trans(v(0,-.496f,.446f*height))*
                   scale(v(1.92f*ratio*reveal,.72f,1.92f*height*reveal));
            l.add(m.studio.print[studio.scene],film);
            l.back().mark={smooth(.091f,.788f,age),relaxed?0.f:1.f-smooth(.0f,.36f,age),-2.f,0.f};
            break;
        }
    }
    if(b==Body::Telly&&body==b&&!relaxed){
        // A per-instance signal keeps the other TVs in the street steady.
        float warm=smooth(.133f,.483f,time-morphed);
        float age=time-movie.landing;
        float sweep=age>=0.f&&age<.437f?age/.437f:-1.f;
        for(auto j=first;j<l.size();j++)if(l[j].mesh==rig.lid)
            l[j].mark={warm,sweep,1.f,.0f};
    }
    if(b==Body::Telly){
        V d=propSize(b);
        M mast=a*trans(v(-.429f,-.331f,.133f)*d);
        hangCarp(l,mast,.671f*d.z,.372f*d.y,bite);
    }
    if(b==Body::Workshop)carryKeepsakes(sh,a,bite);
}
}
