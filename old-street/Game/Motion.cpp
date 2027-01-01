#include "Play.hpp"
namespace alley {
float Game::floor(V q)const{
    if(movie.upstairs&&canLaunch()&&marquee::crossing(q,-.008f))return cinema::deck;
    if(hasLoft()&&q.z>cinema::deck-.171f&&cinema::onStage(q)){
        if(cinema::onLift(q))return cinema::deck*movie.level;
        if(!cinema::fragile(q))return cinema::deck;
        if(movie.broken<0)return cinema::deck-movie.strain(q,time-movie.cracked);
        if(movie.upstairs&&!cinema::fragile(q,radius()*.43f))return cinema::deck;
    }
    if(brokenShop()||fabsf(q.x)>1.2f||big()){
        float kerb=0;
        if(!brokenShop()&&q.y>0&&q.y<19.44f&&fabsf(q.x)>3.21f&&fabsf(q.x)<6.72f)
            kerb=.115f*smooth(3.21,3.38,fabsf(q.x))*(1-smooth(.9,2.4,size));
        if(kerb>0.f&&q.x< -3.21f&&q.y<.848f)
            kerb*=darkroom::apron(q.x,q.y);
        if(kerb>0.f&&q.x>3.21f&&q.y<.936f)
            kerb*=fizz::apron(q.x,q.y);
        return ground(q.y)+kerb;
    }
    if(railReady&&fabsf(q.x)<.325f&&q.y>-.399&&q.y<-.054){
        return ledge*clamp((q.y+.384f)/.327f);
    }
    if(fabsf(q.y)<=.06&&fabsf(q.x)<1.10f&&!beyondSill(q.x))return ledge;
    return ground(q.y);
}
static void pushCircle(V& p,V& velocity,V center,float rad){
    V d=xy(p-center);
    float dist=len(d);
    if(dist>=rad)return;
    V n=dist<.00001f?-Y:d/dist;
    p+=n*(rad-dist);
    velocity-=std::min(dotp(velocity,n),.0f)*n;
}
void Game::solveWalls(){
    if(onGallery()){touchGallery();return;}
    if(dropping()&&p.z>.267f){
        p.x=clamp(p.x,cinema::plankL+.101f,cinema::plankR-.101f);
        p.y=clamp(p.y,cinema::plankBack+.106f,cinema::front-.102f);
        return;
    }
    float rad=radius();
    for(int round=0;round<2;round++){
        if(!brokenShop()&&p.y<.73f+size*.7f&&p.y>yardEnd-size*.6f&&p.x> -5.94f-size*.63f&&p.x<5.96f+size*.63f)
        for(auto &b:scene->walls){
            if(!liveWall(b))continue;
            if(p.z+size*.392f<b.lo.z||p.z>b.hi.z+.006f)continue;
            V q=b.nearest(p);
            pushCircle(p,velocity,q,rad);
            // The car is long and narrow. Two shorter end caps protect its bumpers in turns.
            if(isBus()){
                V nose=heading(yaw)*size*.295f;
                for(float end:{-1.f,1.f}){
                    V q=b.nearest(p+nose*end);
                    pushCircle(p,velocity,q-nose*end,size*.213f);
                }
            }
        }
        if(atShop()&&receiver())clampToRadio();
        if(!brokenShop()&&fabsf(p.y)<rad+.139f&&p.x>.885f-rad)touchInset();
        if(atShop()&&fabsf(p.y-sillY)<rad+.171f){
            for(int i=0;i<bars;i++)if(!yard.open(i)){
                V q=v(clamp(p.x,barCenter(i)-.066f,barCenter(i)+.066f),sillY);
                pushCircle(p,velocity,q,rad+.017f);
            }
        }
        if(atShop()&&p.y<-.86f)for(auto& f:food)if((f.kind==CableDrum||f.kind==Basin)&&f.eaten<0){
            float r=foodR[f.kind];
            if(p.z>(f.kind==Basin?.143f:.38f))continue;
            pushCircle(p,velocity,f.p,rad+r);
            if(isBus())for(int k:{1,-1}){
                pushCircle(p,velocity,f.p+heading(yaw)*size*.303f*k,size*.222f+r);
            }
        }
        for(auto& b:baskets)if(size<1.65&&b.hp&&fabs(p.y-b.base().y)<1.21&&p.z-ground(p.y)<.543f){
            V q=p-b.base(),h=v(.495,.376);
            V near=simd_clamp(q,-h,h);
            pushCircle(p,velocity,b.base()+near,rad+.016f);
        }
        if(fall<.20&&!brokenShop()&&!big()){
            for(int k=0;k<4;k++)pushCircle(p,velocity,foot(k),rad+.033f);
        }
        if(!brokenShop()&&size<1.82&&p.y>-.06&&p.y<.75+rad)for(int side:{-1,1}){
            M panel=hingePose(side,door);
            V a=pt(panel),d=vec(panel,-X*side);
            float f=clamp(dotp(d,p-a),0,shutterWidth);
            pushCircle(p,velocity,a+d*f,.035f+rad);
        }
        if(!afterBarrier()){
            if(p.y<.18){
                // Fold out the west limit only for the real studio opening.
                // Players elsewhere retain the old shop and yard boundaries.
                bool passage=!studio.intact()&&darkroom::crossing(p,rad+.109f);
                bool west=p.x<darkroom::outer&&p.y> -5.52f;
                float left=passage||west?-5.82f:-shopHalf+.1f;
                bool east=(soda.open(time)>.9f&&fizz::passage(p,rad+.106f))||
                          (p.x>fizz::outside&&p.y>fizz::rear-.07f);
                p.x=clamp(p.x,left+rad,(east?fizz::farWall:shopHalf-.1f)-rad);
                p.y=std::max(p.y,yardEnd+.113f+rad);
                if(p.y<backWall-.03f&&fabsf(p.x)>shopHalf-.25f-rad)p.x=clamp(p.x,-shopHalf+.25f+rad,shopHalf-.25f-rad);
            }else{
                // Narrow the last two metres after the fruit stands. The
                // old step at 15.74 m could kick a car sideways by 91 cm.
                float t=clamp((p.y-13.74f)*.5f);
                constexpr float street=4.07f,gate=3.157f;
                float width=mix(street,gate,t*t*(3.f-2.f*t));
                bool porch=p.x< -2.82f&&studio.opened>=0;
                porch|=p.x>2.82f&&soda.unlocked>=0;
                // Round the shoulders of the narrow apron by the closed
                // shutters. Its old width step ejected returning cars sideways.
                if(!porch)width=mix(gate,width,smooth(.46f,1.46f,p.y));
                if(p.x>2.82f&&soda.unlocked>=0)
                    width=std::max(width,gate+1.52f*(1.f-smooth(.61f,1.85f,p.y)));
                float limit=width-rad;
                if(fabsf(p.x)>limit){
                    float side=p.x>0?1.f:-1.f;
                    // Project only outward speed onto the taper tangent.
                    if(t>0.f&&t<1.f){
                        float slope=(street-gate)*3.f*t*(1.f-t);
                        V normal=unit(v(side,slope));
                        velocity-=normal*std::max(0.f,dotp(velocity,normal));
                    }else velocity.x=0;
                    p.x=side*limit;
                }
                if(p.y>16.81f-rad){velocity.y=std::min(.0f,velocity.y);p.y=16.81f-rad;}
            }
        }
        contactTown(rad);
    }
    if(brokenShop()||big()||fabsf(p.x)>1.31f)return;
    // A non-drivable sill until the board rests on it, or a slot has been bitten out.
    // Once a returning jump has cleared the top, let the suspension
    // settle on the shop floor. Do not snap to the far edge of the sill.
    bool homebound=streetTime>=0&&velocity.y<=0.f&&(p.z>=ledge-.02f||p.y<-.018f);
    if(p.y<0&&p.y>-.062f-rad*.84f&&!homebound){
        bool aligned=(railReady&&fabsf(p.x)<.32f)||beyondSill(p.x,rad*.39f);
        if(!aligned&&fabsf(p.x)<1.04){
            p.y=-.062f-rad*.84f;velocity.y=std::min(0.f,velocity.y);
            if(hintDelay<=0){
                if(!isBus())notify("门槛太高，先去拿玩具公交",1.8);
                else if(freeExit())notify(!railReady&&fractured<4?"绿门的缺口在右边":railReady?"往门中间靠一点":"对着门槛的缺口前进",1.6);
                else notify("按住咬合键，啃出一个缺口",1.45);
                hintDelay=3.35;
            }
        }
    }
    if(p.y>0&&p.y<.062f+rad*.72f&&fabsf(p.x)<1.09f&&!beyondSill(p.x,rad*.39f)&&p.z<ledge-.02f){
        p.y=.063f+rad*.72f;
        velocity.y=std::max(0.f,velocity.y);
        if(streetTime>=0&&hintDelay<=0){notify("按空格跳回店里",1.36);hintDelay=3.36;}
    }
}
void Game::aim(float dx,float dy){
    if(fabsf(dx)+fabsf(dy)>.00011){manualLook=2.5f;quickTurn=0;}
    viewYaw=wrap(viewYaw+dx);
    viewPitch=clamp(viewPitch+dy,-.56,.75);
}
static float turnStep(float dt,float remaining){
    return dt*6.04f*(.86f+.47f*sinf(remaining));
}
static float marketScale(const Game& g){
    return g.afterBarrier()?smooth(1.33f,2.94f,g.size)*(1.f-smooth(9.f,12.f,g.size)):0.f;
}
void Game::move(const Input& in,float dt){
    // F resets steering immediately. While leaving the front view, keep
    // its visible bearing in the new frame before easing out of the shot.
    const bool alignPortrait=in.align&&afterBarrier()&&portraitMix>.17f;
    const float bearing=viewYaw+orbit+portraitAngle;
    aim(in.turn*dt*2.05f,in.look*dt*1.33f);
    float remaining=quickTurn;
    if(quickTurn>0){float rate=std::min(quickTurn,turnStep(dt,quickTurn));viewYaw=wrap(viewYaw+rate);quickTurn-=rate;manualLook=2.33f;}
    if(in.align){quickTurn=0;orbit=0;manualLook=1.65;viewYaw=(big()||p.y>=.1f)&&streetTime>=0?yaw:0;viewPitch=0;zoom=1;}
    if(alignPortrait)portraitAngle=wrap(bearing-viewYaw);
    bool lookBack=in.faceCamera&&!in.align&&!starting()&&!movie.aboard&&!dropping();
    float viewBlend=lookBack?1.f:0.f;
    // Keep the original turn rate. The longer camera arm needs more
    // time to come in for a close-up as the bus grows.
    float pullRate=relaxed?5.7f:mix(9.3f,6.35f,marketScale(*this));
    portraitMix=approach(portraitMix,viewBlend,pullRate,dt);
    float front=yaw+pi-(towering(body)||afloat(body)?.894f:.596f);
    float displacement=lookBack?wrap(front-viewYaw-orbit):0.f;
    if(alignPortrait&&in.faceCamera)displacement=portraitAngle;
    // Limit angular velocity on abrupt changes in direction, including the -pi seam.
    float rate=relaxed?4.24f:8.94f;
    float step=wrap(displacement-portraitAngle)*(1-expf(-dt*(relaxed?7.f:12.f)));
    step=clamp(step,-dt*rate,dt*rate);
    if(!lookBack&&!in.align&&remaining>0.f&&portraitAngle!=0.f){
        // Releasing 8 into X can put the lens almost at the final bearing.
        // Spend this tick's fraction of the visible arc, not a full half
        // turn plus a second swing out of portrait. Steering still uses X.
        float advance=remaining-quickTurn;
        float arc=remaining-portraitAngle;
        if(arc>pi&&portraitAngle<-.05f)arc-=tau; // Keep X's side for tiny residuals.
        // Do not squeeze a late release into the last tick of X.
        // The normal portrait easing can finish any remaining offset.
        step=advance*(clamp(arc/remaining,-1.f,1.f)-1.f);
    }
    portraitAngle=wrap(portraitAngle+step);
    if(!lookBack&&fabsf(portraitAngle)<.0006f)portraitAngle=0;
    if(moveBasket(in,dt))return;
    if(movie.aboard){didJump=in.jump;velocity=O;return;}
    if(in.jump&&!didJump&&boardLift()){didJump=true;return;}
    V dir=heading(viewYaw)*in.y+across(viewYaw)*in.x;
    float strength=std::min(1.f,len(dir));
    dir=unit(dir);
    float speed=isBus()?(1.39f+size*1.245f):(.54f+size*.81f);
    float kick=in.sprint?1.62f:1;
    if(isBus()&&atShop()&&!big())speed*=.67f;
    if(earlyPower()){
        speed*=power(body).speed;
        if(yard.rush>0)speed*=1.45;
        if(fabsf(p.y-sillY)<.42f)speed*=.82f;
    }
    if(big()){
        float run=std::min(18.6f,1.20f+.97f*sqrtf(size)+size*.22f);
        speed=mix(speed,run,smooth(1.04f,2.49f,size))*power(body).speed;
        if(inWater()&&!afloat(body)&&!sky())speed*=.89f;
        if(win>=0)speed*=mix(1.f,1.624f,smooth(166,347,p.y));
        if(sky())speed*=1.21f;
        if(thrust>0)speed*=1.48f;
        if(glide>0)speed*=body==Body::Rocket?2.08f:1.53f;
    }
    speed*=1.f+.318f*shoreBoost();
    if(route07.kick>time)speed*=1.f+.342f*smooth(0,.37f,route07.kick-time);
    if(busTime>=0&&time-busTime<.33)strength*=.28;
    if(tow.active()){
        // Backing up under load is a pull. Keep the jaw planted while a
        // lateral push arcs the free end, even when the camera is moving.
        float turn=clamp(in.x+in.turn,-1.f,1.f);
        tow.turn=approach(tow.turn,turn,16.f,dt);
        yaw=wrap(yaw+tow.turn*dt*mix(3.71f,2.41f,tow.load)*(in.sprint?1.28f:1.f));
        steer=approach(steer,-.44f*tow.turn,12,dt);
        bank=approach(bank,.067f*tow.turn-.023f*tow.tension,11.f,dt);
        V tug=heading(yaw)*in.y+across(yaw)*(.46f*in.x);
        dir=unit(tug);strength=std::min(1.f,len(tug));
        speed*=1.f-.26f*tow.load-.25f*tow.tension;
    }else if(strength>.04f||safeTurn>0){
        float angle=safeTurn>0?lockAngle:atan2f(dir.x,dir.y);
        float delta=wrap(angle-yaw);
        float yawRate=safeTurn>0?23.f:isBus()?mix(8.6f,5.6f,smooth(1,30,size)):16.8f;
        yaw=follow(yaw,angle,yawRate,dt);
        steer=approach(steer,clamp(-delta,-.49,.49),10,dt);
        bank=approach(bank,clamp(delta,-.79,.79)*(isBus()?.104f:.048f),8,dt);
    }else{
        steer=approach(steer,0,10,dt);bank=approach(bank,0,9,dt);
    }
    V want=dir*strength*speed*kick;
    float damp=grounded?(isBus()?(strength==0?brakeDamping:6.2f):14.f):4.4;
    if(in.bite&&!isBus()&&!onGallery()){
        if(points<meal&&biting>=0&&biting<.237f&&growth>.53f){
            // Brace very briefly against a pickup; pressing forward should not skip a whole trail.
            want*=.36f/kick;
        }
        if(!toyHunt&&points>=meal&&fall<0&&len(xy(stoolCenter()-p))<.62) {
            V d=xy(foot(weakest())-p);
            if(len(d)<size*.728f+.083f&&dotp(dir,unit(d))>-.12){
                // Take the last few centimetres to make real contact. Steering away still releases it.
                float guide=clamp(in.assistedBite?chainHelp:aimHelp);
                V towards=unit(d)*clamp((len(d)-size*.49f-.024f)*6.f,.0f,.36f);
                want=mix(want,towards,guide);
                damp=mix(damp,27.f,guide);
            }else want*=.67f;
        }
        if(fall>=.53&&len(xy(toy()-p))<.52f)want*=.49f;
    }
    if(fall>=0&&fall<.76&&!isBus())want*=in.bite?.055f:.42f;
    if(isBus()&&focusID>=0&&focusID<int(town.size())&&intake.age>=0&&
       intake.age<.112f&&!gone(focusID)&&dash<=0&&grounded){
        const auto& target=town[focusID];
        const auto& site=scene->sites[focusID];
        float age=time-target.hit;
        if(age>=0.f&&age<.112f&&site.need()>.41f*size&&target.hp<goods(site.kind).hp){
            // A closing jaw resists the approach only. Keep strafing and
            // backing out fully available, even in the middle of a cut.
            V normal=unit(xy(nearestEdge(focusID,p)-p));
            auto m=goods(site.kind).material;
            float bite=m==Break::Stone?.79f:m==Break::Steel?.67f:m==Break::Timber?.51f:.18f;
            float resistance=bite*(1.f-smooth(.029f,.112f,age))*smooth(.02f,.7f,dotp(dir,normal));
            want-=normal*(resistance*std::max(.0f,dotp(want,normal)));
            velocity-=normal*(std::min(1.f,dt*11.f)*resistance*std::max(.0f,dotp(velocity,normal)));
        }
    }
    if(ropeAir())airSteer(dir,strength,dt);
    else if(dash<=0)velocity=mix(want,velocity,expf(-damp*dt));
    else velocity.x=approach(velocity.x,want.x,4,dt);
    if(in.jump&&!didJump){
        if(chute.bounce>=0&&time-chute.bounce<marquee::compress+.124f){
            if(!chute.stamped&&chute.fruit>=0){
                // A late tap still imparts the missing part of the spring.
                jumpSpeed+=.646f;velocity.y=std::max(4.17f,velocity.y);
                dash=std::max(dash,.519f);emit(Sound::Ding,.372f,1.287f);
            }
            chute.stamped=true;slam=requestedJump=0;
        }else if(chapter()>=Goal::Flying&&chapter()<=Goal::Finale&&!flightForm(body)&&has(Body::Seaplane)){
            selectBody(Body::Seaplane);liftFlight(true);
        }else if(flightForm(body)&&has(Body::Seaplane))liftFlight(!flying);
        else if(movie.upstairs&&movie.hits<3&&cinema::fragile(p)&&movie.broken<0&&
                (!grounded||time-lastDeckHop<.431f)){
            if(grounded){
                requestedJump=0;filmBite(size*1.177f+.045f,true,true);lastDeckHop=-10.f;
            }else{
                jumpSpeed=std::min(-4.21f*sqrtf(1+size),jumpSpeed);
                slam=.84f;requestedJump=0;
            }
        }
        else if(hover>0){hover=0;slam=.97f;jumpSpeed=-3.8f*sqrtf(size+1);}
        else if(!grounded&&jumpSpeed>-.6f*sqrtf(size+1)){jumpSpeed=-3.56f*sqrtf(1+size);slam=.72f;}
        else requestedJump=.16f;
    }
    didJump=in.jump;
    if(requestedJump>0&&grounded){
        jumpSpeed=earlyPower()?1.391f*power(body).jump:isBus()?2.62f:1.385f;
        if(big())jumpSpeed*=sqrtf(std::max(1.f,size))*(.88f+.12f*power(body).jump)*power(body).jump;
        grounded=false;requestedJump=0;
        lastDeckHop=movie.upstairs?time:-10.f;
        emit(body==Body::Hopper?Sound::Spring:Sound::Hop,.62f,isBus()?.92:1.13);
    }
    V prev=p;
    bool loading=chute.bounce>=0&&chute.fruit<0&&time-chute.bounce<marquee::compress+.007f;
    p+=velocity*dt*(loading?.107f:1.f);
    // A gentle steering guide lets a small toy push a broad board without precise alignment.
    if(!onGallery()&&isBus()&&!freeExit()&&p.y<boardY+.085&&p.y>boardY-.198f-size*.54f&&fabsf(p.x)<.405&&dir.y>.51){
        float link=.143f+size*.436f;
        p.x=approach(p.x,0,4.7f,dt);
        velocity.x*=.87;
        if(p.y+link>boardY){
            float offset=std::min(1.15f*dt,p.y+link-boardY);
            boardY+=offset;
            boardSpeed=offset/dt;
            p.y=boardY-link;
            if(boardY>=rampStop-.02f){
                railReady=true;boardY=rampStop;beamTimer=.37;
                emit(Sound::Drop,.53f,.91f);spray(v(0,-.06,.105),-Y,Chip,9,.83);
                hintTime=0;
            }
        }
    }
    // Brace at the cutting edge, not at the suspension. Once a tooth
    // is in the sill the next stroke must still reach the same notch.
    // A tap, a reversal or the fourth cut releases the bumper immediately.
    if(body==Body::Toy&&streetTime<0.f&&!railReady&&fractured>0&&fractured<4&&
       in.bite&&grounded&&prev.y<0.f&&prev.y>-.64f&&fabsf(p.x-joinery.gap)<.31f&&cosf(yaw)>.51f){
        float plane=-.062f-.621f*size;
        if(p.y>plane&&p.y>prev.y){
            p.y=std::max(plane,prev.y);
            velocity.y=std::min(0.f,velocity.y);
        }
    }
    if(!railReady&&!big()&&fractured>=4&&dir.y>.43f&&p.y<-.076f&&p.y>-.52f&&
       fabsf(p.x-joinery.gap)<.47f)p.x=approach(p.x,joinery.gap,3.9f,dt);
    if(railReady&&!big()&&p.y<-.09f&&p.y>-.68f&&fabsf(p.x)<.46f&&dir.y>.44f)p.x=approach(p.x,0,4.31,dt);
    if(isBus()&&!onGallery()){
        float prior=door;
        door=std::max(door,smooth(-1.65f,-.42f,p.y));
        if(prior<.31&&door>=.31)emit(Sound::Wood,.36,.72);
        if(prior<.97&&door>=.97)emit(Sound::Drop,.3,.82);
    }
    hitDoor(in.sprint,dt);
    tickStudio();
    if(onTrack()){
        if(in.sprint&&velocity.y>.4f)chute.wind=std::min(.61f,chute.wind+dt*velocity.y);
        else chute.wind=std::max(0.f,chute.wind-2.7f*dt);
        if(chute.wind>.227f&&in.sprint)tearBill(size*.51f,true);
    }else chute.wind=0;
    solveWalls();
    float yFloor=floor(p);
    if(isBus()&&!big()&&railReady&&grounded&&prev.y<-.075f&&p.y>=-.075f&&fabsf(p.x)<.322&&velocity.y>.36){
        jumpSpeed=1.39f;
        velocity.y=std::max(1.98f,velocity.y);dash=.223;
        grounded=false;usedRamp=true;impact=.17;emit(Sound::Hop,.41f);
        spray(v(p.x,p.y-.17,.135),-Y,Chip,17,1.02);
        for(int side:{-1,1})spray(v(p.x+side*.192f,p.y-.094,.126),X*side-Y,Chip,12,1.15);
    }
    if(grounded&&p.z-yFloor>std::max(.063f,.066f*size))grounded=false;
    if(!grounded){
        if(sky())specialFlight(dt);
        else if(hover>0){
            jumpSpeed=clamp((yFloor+size*.745f-p.z)*5.f,-size*1.1f,size*2.44f);
        }else jumpSpeed-=10.75f*dt*(1+.143f*std::max(size-1,0.f));
        p.z+=jumpSpeed*dt;
        sailCanvas(prev.z,slam>0||in.jump);
        if(hasLoft()&&!big()&&!dropping()){
            if(movie.upstairs&&p.z>2.446f){p.z=2.446f;jumpSpeed=std::min(-.1f,-.17f*fabsf(jumpSpeed));hover=0;}
            else if(!movie.upstairs&&cinema::onStage(p)&&p.z>cinema::deck-.196f){
                p.z=cinema::deck-.196f;jumpSpeed=std::min(-.1f,-.24f*fabsf(jumpSpeed));hover=0;
            }
        }
        if(!onGallery()&&atShop()&&p.y< -4.81f&&p.y> -5.86f&&fabsf(p.x)<hatchHalf){
            // Fold tall toys under the lintel. A jump hits the ceiling but never locks the player in.
            float top=pocketForm(body)?size*scene->rig[int(body)].height:body==Body::Toy?size*.57f:size*.42f;
            float roof=std::max(.052f,.742f-top);
            if(p.z>roof){p.z=roof;jumpSpeed=std::min(.0f,-.27f*fabsf(jumpSpeed));hover=0;}
        }
        if(p.z<=yFloor){
            if(jumpSpeed<-.93f){
                landing=clamp(-jumpSpeed*.29f);impact=std::max(impact,landing*.21f);
                emit(Sound::Drop,.24f+landing*.126f,isBus()?1.16f:1.52f);
                if(slam>0){
                    chew(true,true);
                    scatterParts(p,.43f+size*.64f,1.05f);impact=.61;slam=0;
                    spray(p+Z*.011,Z,Chip,12,1.08f);
                }
            }
            grounded=true;
        }
    }
    if(grounded){
        p.z=yFloor;jumpSpeed=0;slam=0;
        if(line.previous())catchRoad();
    }
    float angle=grounded?descent(p.y)*cosf(yaw):clamp(jumpSpeed*(sky()?.0089f:.142f),-.20f,.237f);
    if(isBus()&&!big()&&railReady&&fabsf(p.x)<.341&&p.y>-.52&&p.y<-.049f)angle=cosf(yaw)*.287;
    if(big()&&grounded){
        float span=size*.32f;
        float dy=cosf(yaw)*span;
        angle=atanf((ground(p.y+dy)-ground(p.y-dy))/(span*2));
        if(inWater())angle+=sinf(time*1.68f)*.021f;
    }
    tilt=approach(tilt,angle,dt>0?16:0,dt);
    float d=len(xy(p-prev));
    // Several composite rigs use fractional gearing. Keep the shaft angle
    // continuous through a full turn, including a variation in player size.
    wheelSpin+=d/(wheelR*std::max(.75f,size/busLength));
    if(wheelSpin>tau*1000.f)wheelSpin-=tau*1000.f;
    bob=wrap(bob+d*29/std::max(1.f,size*1.8f));
    travel+=d;
    if(soda.street(time)>.9f&&soda.departed<0&&prev.y<=.075f&&p.y>.075f&&
       p.x>fizz::left&&p.x<fizz::right){
        soda.departed=time;
        if(!isBus()){
            busTime=time;charge=1;growth=1;
            if(radioBox.lift<0)radioBox.lift=time;
        }
        emit(Sound::Pop,.52f,1.1f);
    }
    if(!isBus()&&inset.opened>=0&&p.y>.075f&&p.x>.97f&&p.x<shopHalf)sideDeparture();
    if(isBus()&&streetTime<0&&p.y>.25){
        streetTime=time;bump=.46;
        if(body==Body::CameraBox&&studio.departed>=0)emit(Sound::Ding,.43f,1.11f);
        else emit(Sound::Horn,.49,.91);
        if(p.x>.988f&&p.x<shopHalf&&inset.opened>=0)inset.departed=time;
        if(missingShot())notify("还有镜头没拍完，按 B 倒带。到坡中会自动返回",3.87f);
        else if(chute.cast>=0)notify("飞出画报窗！在布篷上按空格，弹得更远",2.03f);
        else if(soda.departed>=0)notify("从汽水铺上街了！按回车发射弹珠",2.82f);
        else if(studio.departed>=0)notify(body==Body::CameraBox?"到街上了   ·   按 B 洗一张 07 路小照":"推门上街了！顺着橘子往下追",2.82f);
        else notify(inset.departed>=0?"抄近路出来了！顺着橘子往下追":"驶出修理铺  ·  欢迎来到江桥街",2.82);
        for(auto& f:food)if(f.kind==Tangerine||f.kind==BigOrange)f.rolling=(f.p.y<4.5);
    }
}
void Game::tickObjects(float dt){
    tickBoards(dt);
    tickTrays(dt);
    tickRubble(dt);
    tickSmall(dt);
    for(auto& b:baskets)b.shake=std::max(0.f,b.shake-dt);
    // After the first bounce a downhill roller can meet the same crate
    // again. The bottom boards still occupy the player's collision box.
    auto meetCrate=[&](Food& f){
        if(fabsf(f.p.y-13.37f)>.61f||fabsf(f.p.x)<1.48f)return;
        float floorZ=ground(f.p.y);
        if(f.p.z-floorZ>.162f)return;
        float r=foodR[f.kind]*f.size;
        for(auto& b:baskets)if(b.hp>0){
            V q=xy(f.p-b.base()),half=v(.495f,.376f);
            V d=q-simd_clamp(q,-half,half);
            if(len2(d)>=r*r)continue;
            if(len2(d)<1.e-10f){
                // A save from an older build may already be under a slat.
                int axis=half.x-fabsf(q.x)<half.y-fabsf(q.y)?0:1;
                d[axis]=copysignf(1.f,q[axis]);
                f.p[axis]+=d[axis]*(half[axis]-fabsf(q[axis]));
            }else f.p-=d;
            V normal=unit(d);
            f.p+=normal*(r+.0006f);
            f.p.z+=ground(f.p.y)-floorZ;
            float speed=dotp(f.velocity,normal);
            if(speed<0)f.velocity-=normal*(1.34f*speed);
            if(!f.thrown){f.rolling=false;f.velocity=O;}
            break;
        }
    };
    if(fall>=0){
        float was=fall;fall+=dt;
        if(was<.39f&&fall>=.39f){scatterParts(stoolCenter(),1.04f,1.29f);emit(Sound::Drop,.57,.94);spray(stoolCenter()+Z*.033,Z,Chip,15,1.12);impact=.53;}
        if(was<.54&&fall>=.54)emit(Sound::Metal,.44,.81);
        if(was<.607f&&fall>=.607f)shedWood();
    }
    bool reelMagnet=projecting()&&goldCount()==5;
    bool rollingFruit=false;
    for(auto& f:food){
        if(f.eaten>=0){f.eaten+=dt;continue;}
        if(reelMagnet&&pullFruit(f,dt))continue;
        if(f.kind>=CartOrange){
            rollMarket(f,dt);
            rollingFruit|=f.rolling&&len2(xy(f.p-p))<169.f;
            continue;
        }
        if(f.p.y<0&&f.kind<=Key){
            if(!f.thrown&&f.kind==Marble&&!magnetic()&&!didBite&&atShop()&&grounded&&len2(velocity)>.124f){
                V d=xy(f.p-p);float r=radius()+f.size*foodR[f.kind];
                if(len2(d)<r*r&&dotp(d,velocity)>0){
                    f.thrown=f.rolling=true;
                    f.velocity=velocity*.78f+unit(d)*.36f+Z*.334f;
                }
            }
            if(f.thrown)rollParts(f,dt);
            continue;
        }
        if((f.kind==Tangerine||f.kind==BigOrange)&&streetTime>=0){
            if(f.thrown){
                f.velocity.z-=9.31f*dt;
                f.p+=f.velocity*dt;
                if(fabsf(f.p.x)>3.f){f.velocity.x*=-.59f;f.p.x=clamp(f.p.x,-3.f,3.f);}
                if(f.p.y>15.92f){f.velocity.y*=-.69f;f.p.y=15.92f;}
                float floorZ=ground(f.p.y)+.002;
                if(f.p.z<floorZ&&f.velocity.z<0){
                    f.velocity.z=-f.velocity.z*.48f;f.velocity.xy*=.751f;
                    f.p.z=floorZ;
                    if(f.velocity.z<.31f){f.thrown=false;f.velocity.x=0;f.velocity.y=std::max(.0f,f.velocity.y);}
                    else if(f.velocity.z>1.47f)emit(Sound::Fruit,.09f,1.52f+.07f*f.angle,clamp(f.p.x-p.x,-1,1));
                }
                meetCrate(f);
                f.roll=wrap(f.roll-dt*len(xy(f.velocity))/(foodR[f.kind]*f.size));
                continue;
            }
            if(!f.rolling&&f.p.y<12.6&&f.p.y-p.y<2.62)f.rolling=true;
            if(f.rolling&&f.p.y<15.76){
                f.velocity.y=approach(f.velocity.y,.35f+.105f*sinf(f.angle*18),.86f,dt);
                f.p.y+=dt*f.velocity.y;
                f.p.z=ground(f.p.y)+.002;
                f.roll=wrap(f.roll-f.velocity.y*dt/(foodR[f.kind]*f.size));
                meetCrate(f);
            }
        }
    }
    if(rollingFruit&&!reelMagnet&&size<7.4f)fruitContacts();
    for(auto &a:debris){
        if(a.clamped)continue;
        a.age+=dt;
        if(a.bounces>2)continue;
        a.speed.z-=a.gravity*dt;
        if(a.mesh==scene->leafSwirl){
            a.speed.x+=dt*sinf(a.age*10.4f+a.spin.x)*3.6f;
            a.speed.z=std::max(a.speed.z,-1.416f);
        }
        a.p+=a.speed*dt;
        float floorZ=floor(a.p)+a.rest;
        if(a.p.z<floorZ&&a.speed.z<0){
            a.p.z=floorZ;a.speed.z*=-.344;a.speed.xy*=.59;a.bounces++;
            if(a.bounces==3)a.stopped=a.age;
        }
    }
    std::erase_if(joinery.chips,[&](const WoodChip& chip){return time-chip.born>.28f;});
    std::erase_if(debris,[](const auto& a){return a.age>=a.ttl;});
}
void Game::touchFloor(V previous,bool wasGrounded,float downSpeed,float dt){
    // Emit at fixed intervals of distance on the boards. Puffs keep their
    // world coordinates when the player stops, turns or jumps away.
    if(relaxed||big()||!grounded||p.y>-.073f||p.y<-5.54f||fabsf(p.x)>5.92f||
       p.z<-.031f||p.z>.088f||brokenShop()||onGallery()||dt<=0.f){
        grit.offset=0.f;return;
    }
    V step=xy(p-previous);
    float length=len(step),width=clamp(size,.18f,.67f);
    if(length>.37f*width){grit.offset=0.f;return;}
    bool landed=!wasGrounded&&downSpeed>1.12f;
    if(!landed&&(!wasGrounded||length<dt*width*.74f)){grit.offset=0.f;return;}
    grit.offset+=length;
    if(!landed&&(time-grit.last<.052f||grit.offset<width*.127f))return;
    V travel=length>.00001f?step/length:heading(yaw);
    V side=crossp(travel,Z);
    auto leave=[&](float lateral,float aft){
        V foot=p+width*(side*lateral-travel*aft);
        foot.z=std::max(.002f,p.z)+width*.026f;
        grit.marks[grit.cursor%grit.marks.size()]=w4(foot,time);
        ++grit.cursor;
    };
    if(landed){
        leave(-.247f,.107f);leave(.247f,.084f);
    }else{
        constexpr float shift[]={.123f,-.158f,.183f,-.102f,.144f,-.189f};
        leave(shift[grit.cursor%std::size(shift)],.357f);
    }
    grit.offset=0;grit.last=time;
}
void Game::StreetWind::record(V before,V now,V velocity,float size,float clock,float dt){
    // Pin each gust to a real point on the approach, not to the chase camera.
    // Reject teleports, lateral collision corrections and slow parking.
    if(dt<=0||clock-last<.049f||size<.29f||size>7.25f||
       now.y<.55f||now.y>58.f||fabsf(now.x)>11.f)return;
    V d=xy(now-before);
    float length=len(d);
    if(length<1.42f*dt||length>14.f*dt)return;
    V dir=d/length;
    float speed=std::min(length/dt,dotp(xy(velocity),dir));
    if(speed<=1.42f)return;
    float power=smooth(1.42f,3.55f,speed);
    float span=std::min(1.63f,.33f+.30f*size);
    V bow=now+dir*(.23f+.34f*size);
    samples[cursor%samples.size()]={w4(bow,clock),V4{dir.x,dir.y,span,power}};
    ++cursor;
    last=clock;
}
void Game::step(const Input& raw,float dt){
    hasMotion=true;
    if(circuit.indoors()){circuit.tick(*this,raw,dt);return;}
    if(circuit.outdoors()&&circuit.done){
        time+=dt;tickSmall(dt);impact=std::max(0.f,impact-3.6f*dt);
        focus(camera.aspect,dt);return;
    }
    Input controls=raw;
    if(controls.grip&&controls.assistedBite)controls.bite=controls.assistedBite=false;
    if(controls.grip||tow.active()||tow.locked)gripInput(controls,dt);
    V previousPosition=p;int before=swallowed;
    const bool knewLion=lionReady();
    // The last frame of a crossing is still a valid bite. Sample a manual
    // edge on the same pose the player saw, before gravity or a fast turn
    // carries the lip away. A miss can still close on an incoming piece
    // after movement, but one press cannot consume two objects.
    bool manual=controls.bite&&!controls.assistedBite;
    bool tapped=manual&&(!heldJaw||controls.bitePulse);
    bool between=biting>=0&&biting+dt*jawTempo()<=reopen;
    bool metRoof=tapped&&!tow.active()&&!rubble.empty()&&slam<=0&&(grounded||!controls.jump)&&
                 (!between||openVolley())&&volley(biteReach(),between);
    time+=dt;
    bool input=controls.x||controls.y||controls.bite||controls.jump||controls.turn||controls.fizzShot||controls.grip;
    if(input||travel>.001||bites>0)activeTime+=dt;
    idle=input?0:idle+dt;
    auto drain=[dt](float& f,float k=1.f){f=std::max(.0f,f-dt*k);};
    drain(growth,1.65);drain(bump,1.47);drain(impact,3.44);drain(slam);
    drain(hornLock);
    drain(landing,4.16);drain(requestedJump);drain(hintTime);drain(dash);
    drain(beamTimer);drain(hintDelay);drain(manualLook);drain(safeTurn);drain(boardSpeed,3.45);
    size=approach(size,missingShot()?std::min(travelSize(),.674f):travelSize(),compact?4.08:6.65,dt);
    tickKit(dt);tickObjects(dt);tickRadio(dt);tickDial(dt);tickYard(dt);tickChips(dt);tickTown(dt);refreshNeighbors();
    tickCinema(dt);chewClock(dt);
    // Releasing and pressing the jaw at the fork is deliberate even if the
    // user hasn't stopped walking with auto-chomp turned on.
    walkingBite=controls.assistedBite;
    if(!manual||!movie.upstairs||movie.aboard||!cinema::fragile(p)||movie.broken>=0)deckGrip=false;
    else if(!heldJaw)deckGrip=true;
    heldJaw=manual;
    bool wet=inWater(),wasDown=grounded;
    float downSpeed=std::max(.0f,-jumpSpeed);
    move(controls,dt);
    bumpTrays(previousPosition);
    tickSoda(dt,controls.fizzShot);
    followPaper();
    touchShore(previousPosition,wet,wasDown,downSpeed,dt);
    touchFloor(previousPosition,wasDown,downSpeed,dt);
    if(!relaxed&&streetTime>=0&&wasDown&&grounded&&height()<.32f)
        streetWind.record(previousPosition,p,velocity,size,time,dt);
    if(biting>=0)biting+=dt*jawTempo();
    if(biting>(big()?(body==Body::Tram||body==Body::Dragon?.206f:.254f):.297f))biting=-1;
    // Fruit arrives every 17 ticks. The return stroke can close on a real
    // falling fruit before the empty wind-up ends, never on other targets.
    if(tow.active())holdJaw(dt);
    bool gripped=manual&&tow.active()&&(biting<0||(tapped&&biting>reopen))&&eatHeld();
    bool caught=gripped||metRoof||(manual&&echo>0.f&&lionCoach()&&(biting<0||biting>reopen)&&catchLion());
    if(!caught&&!tow.active()&&(controls.bite||yard.rush>0)&&(biting<0||((!didBite||tapped)&&biting>reopen)))chew(!didBite||tapped);
    // Leave the gameplay probe free to detect targets between the windups
    // of a missed bite. A held key can chomp the air without scoring a hit.
    airDelay=std::max(0.f,airDelay-dt);
    if(airJaw>=0){airJaw+=dt*jawTempo();if(airJaw>.289f)airJaw=-1;}
    if(biting>=0&&biting<.196f){airJaw=-1;airDelay=.117f;}
    else if(!tow.active()&&controls.bite&&airDelay<=0&&airJaw<0&&!movie.aboard&&!dropping()){
        airJaw=0;airDelay=(big()?.38f:.312f)/jawTempo();
    }
    didBite=controls.bite;
    listen(controls,dt,before,previousPosition);
    tendLight(controls,dt);
    if(ropeRide()){
        if(controls.honk&&hornLock<=0&&charge>=.999f){
            line.zip=time;charge=0;hornLock=.39f;emit(Sound::Wing,.64f,1.172f);
        }
    }else if(onGallery()&&controls.honk&&hornLock<=0){
        if(!movie.aboard)filmBite(size*1.33f+.116f,true,true);
        hornLock=.73f;
    }else if(controls.honk&&hornLock<=0&&dial.found>=0&&!isBus()&&body==Body::Case)blowWhistle();
    else if(earlyPower()&&controls.honk&&hornLock<=0)toyPower();
    else if(isBus()&&controls.honk&&hornLock<=0&&body==Body::CameraBox&&studio.taken>=0){
        // The shutter makes its own mechanical sound. Pressing early must
        // not restart a bus horn cooldown and delay the next photograph.
        if(charge>=.999f&&echo<=0){
            hornLock=.74f;
            special();
            if(prize>=0)spray(p+Z*(size*.539f),Z,Glint,14,1.15f);
        }
    }else if(isBus()&&controls.honk&&hornLock<=0){
        signal(.71f);hornLock=.74f;
        special(!controls.x&&!controls.y&&dash<=0);
        if(prize>=0)spray(p+Z*(size*.539f),Z,Glint,14,1.15f);
    }
    if(award<0&&prize>=0&&burstCount()==2&&finishedTime>=0){
        recordTime=activeTime;award=time;
    }
    updateBay(dt);
    float party=finishedAt>=0?finishedAt:win;
    if(party>=0&&time-party<5.25f){
        float recent=time-party;
        if(int(recent/.73f)>int((recent-dt)/.73f))emit(Sound::Pop,.52f,.86f+.16f*cosf(time*8),sinf(recent*7));
    }
    updateChapter();
    if(!knewLion&&lionCoach()){
        emit(Sound::Ratchet,.286f,1.347f);
        emit(Sound::LightBell,.407f,1.093f);
        if(!afterBarrier())notify("橘狮号！B 抛果，按住 J 接住再咬石栏",3.41f);
        else praise("橘狮号！按 B 抛果，再按住 J 空接",2.46f);
    }
    ripen();spinUp(dt);tickPower(dt);linkBites(dt);tickNeighbours(dt);
    if(afterBarrier())circuit.doorways(*this,dt);
    if(circuit.outdoors())circuit.street(*this,raw,dt);
    // A pickup may complete a pinned room after followPaper ran.
    // Clear it in the same simulation step so a reload cannot change it.
    if(plan::valid(paper.pin)&&(!planVisible()||!canPinRoom(paper.pin)))paper={};
    focus(camera.aspect,dt);
}
static float hitBox(V a,V d,V lo,V hi) {
    float near=0,far=1.f;
    for(int i=0;i<3;i++){
        if(fabsf(d[i])<.00001f){if(a[i]<lo[i]||a[i]>hi[i])return 1;continue;}
        float t=(lo[i]-a[i])/d[i],u=(hi[i]-a[i])/d[i];
        near=std::max(near,std::min(t,u));far=std::min(far,std::max(t,u));
        if(near>=far)return 1;
    }
    return near;
}
// Let a grazing edge squeeze the view before it actually hits the arm.
// The three box axes and three cross axes give the slab expansion (metres)
// just sufficient to touch this finite segment. Sample the entry just inside
// that boundary, including on parallel pans. Never relax the solid hit.
static float brushBox(V a,V d,V lo,V hi,float band,float solid=-1.f){
    V gap=simd_max(lo-simd_max(a,a+d),simd_min(a,a+d)-hi);
    float edge=std::max({gap.x,gap.y,gap.z});
    if(edge>=band)return solid<0.f?1.f:solid;
    if(solid<0.f)solid=hitBox(a,d,lo,hi);
    V start=simd_max(lo-a,a-hi);
    band=std::min(band,.54f*std::max({start.x,start.y,start.z}));
    if(band<=.001f||edge>=band)return solid;
    V half=(hi-lo)*.5f,span=simd_abs(d);
    V sep=simd_abs(crossp(d,(lo+hi)*.5f-a))-span.yzx*half.zxy-span.zxy*half.yzx;
    V cross=sep/simd_max(span.yzx+span.zxy,v(.00001f,.00001f,.00001f));
    edge=std::max({edge,cross.x,cross.y,cross.z});
    float pad=edge+std::min(.006f,.12f*band);
    if(edge>=band||pad<=0.f)return solid;
    float near=hitBox(a,d,lo-pad,hi+pad);
    return std::min(solid,mix(near,1.f,smooth(0.f,band,edge)));
}
} // namespace alley

#include "CameraFollow.hpp"

namespace alley {
// The cutaway follows the middle of the body. Test the separate line from
// the teeth to the unshortened eye, so moving out of trouble won't remove
// the very signal keeping the camera there. No secondary scene query.
static float coverAtJaw(const Game& g,int j,V lip,V arm,V back){
    const auto& site=g.scene->sites[j];
    bool tree=site.kind==K::Tree||site.kind==K::Banyan||site.kind==K::OrangeTree;
    if(!tree&&(!site.large()||site.kind==K::Workshop))return 0.f;
    const auto& lot=g.town[j];
    float size=g.size;
    if(lot.gone()||site.moving()||site.half.z<.14f*size)return 0.f;
    V from=lip-lot.pos,h=site.half;
    float rear=-dotp(from,back);
    if(rear<.36f*size)return 0.f; // Leave the target being eaten alone.
    float pad=.126f*size,band=.37f*size;
    float half=tree?std::max({.74f*h.z,h.x,h.y}):h.x+h.y;
    V span=v(half,half,1.25f*h.z)+pad+band;
    V a=from-Z*h.z,b=a+arm;
    if(simd_any(simd_min(a,b)>span)||simd_any(simd_max(a,b)<-span))return 0.f;
    float hit=1.f;
    if(lot.removed){
        // The small player's rigid cast below already tests these groups.
        // For large bodies use only surviving groups, in their leaning
        // frame. Stop at full cover. A gap must stay a gap.
        if(size<2.14f||!g.fragmented(j))return 0.f;
        M local=simd_inverse(g.lotRoot(j));
        V start=pt(local,lip),ray=vec(local,arm);
        float units=1.f/std::max(.001f,site.scale);
        const auto& cut=g.cutPattern(j);
        for(int k=0;k<cut.groups&&hit>.54f;k++){
            const auto& piece=cut.fragments[k];
            if(piece.bit&lot.removed)continue;
            hit=std::min(hit,brushBox(start,ray,piece.bounds.l-pad*units,piece.bounds.h+pad*units,band*units));
        }
    }else if(tree){
        // A tree's gameplay footprint only covers the bole. The canopy
        // begins well above the road, leaving a real route underneath.
        V crown=v(half,half,.65f*h.z);
        hit=brushBox(a,arm,-h-pad,h+pad,band);
        if(hit>.54f)hit=std::min(hit,brushBox(a-Z*(.55f*h.z),arm,-crown-pad,crown+pad,band));
    }else{
        if(lot.yaw){
            M r=rz(lot.yaw);
            a=vec(r,a);arm=vec(r,arm);
        }
        hit=brushBox(a,arm,-h-pad,h+pad,band);
    }
    return (1.f-smooth(.54f,1.f,hit))*smooth(.36f,.94f,rear/size);
}

void Game::focus(float aspect,float dt){
    if(circuit.indoors()){
        camera.aspect=aspect;
        if(dt>0)circuit.camera(*this,{},std::min(dt,.05f));
        return;
    }
    // Follow from a low shoulder position. Elevate smoothly before a wall can hide the player.
    const float response=clamp(viewResponse,.55f,1.8f);
    const float shake=relaxed?0.f:clamp(shakePower,0.f,1.4f);
    float car=isBus()?smooth(.0,.69,time-busTime):0;
    float unwind=.5f+.5f*response;
    float awake=smooth(0,.39f,travel*unwind)+smooth(0,.78f,activeTime*unwind)*.47f;
    awake=clamp(awake);
    // The trip through the shop caps length at 1.043 m. A full collector
    // can unfold past big() while the camera is still between the shutters.
    // Hand off the framing by length, not on the physics threshold.
    float folded=afterBarrier()?0.f:1.f-smooth(1.043f,1.59f,size);
    float threshold=folded*smooth(-1.62f,-.37f,p.y)*(1-smooth(.31f,2.66f,p.y));
    float outdoors=smooth(.23f,1.47f,p.y);
    outdoors+=(1.f-folded)*(1.f-outdoors);
    // The east room has its own exit. Keep the main ramp's lens and
    // scripted shoulder on the ramp, including when returning from outside.
    float sodaWing=0.f;
    if(soda.lifted>=0.f&&!brokenShop()&&!onGallery()&&!dropping()&&folded>0.f&&
       p.x>fizz::inside-.53f&&p.y>fizz::rear-.49f&&p.y<2.15f){
        sodaWing=soda.open(time)*smooth(fizz::inside-.53f,3.208f,p.x)*
                 smooth(fizz::rear-.49f,fizz::rear,p.y)*(1.f-smooth(1.49f,2.15f,p.y));
    }
    // Reveal the notch from the side when braced against a leg. Manual look always wins.
    float drift=0;
    if(fabsf(viewYaw)<.67f&&manualLook<=0){
        // Only expose wood in front of the lens and the jaw. A weakened
        // leg behind us may still win weakest(), but cannot be this bite.
        if(!relaxed&&!onGallery()&&!dropping()&&!toyHunt&&!isBus()&&points>=meal&&
           fall<.43f&&len2(xy(stoolCenter()-p))<.78f*.78f){
            V front=heading(viewYaw),right=across(viewYaw),face=heading(yaw);
            V screen=across(viewYaw+orbit);
            float total=0.f,side=0.f;
            for(int j=0;j<4;j++){
                if(fall>=0.f&&j!=brokenLeg)continue;
                V d=xy(foot(j)-p);
                if(len2(d)>=.52f*.52f)continue;
                float ahead=smooth(0.f,.142f,dotp(d,front))*smooth(.0f,.127f,dotp(d,face));
                float hidden=1.f-smooth(.17f*size,.49f*size,fabsf(dotp(d,right)));
                float weight=ahead*hidden*(1.f-smooth(.23f,.52f,len(d)));
                if(j==joinery.touched&&legHealth[j]<4)weight*=1.65f;
                // Test coverage in the neutral view. Use the current shoulder
                // only to choose a side, so revealing the notch won't undo it.
                float hand=(j&1)?1.f:-1.f;
                float inside=smooth(-.21f*size,.03f*size,hand*dotp(d,screen));
                side+=weight*hand*(1.f-2.f*inside);
                total+=weight;
            }
            drift=.52f*(side/std::max(1.f,total))*(1.f-smooth(.051f,.43f,fall));
        }else if(!relaxed&&body==Body::Toy&&!railReady&&streetTime<0.f&&p.y<0.f&&
                 fractured>0&&fractured<4&&joinery.sill.count>0&&(heldJaw||biting>=0.f||orbit>.056f)){
            // On the direct bite route, show the surviving cut on the same
            // shoulder as the push board. Do not follow an empty first tap.
            const auto& notch=joinery.sill.stroke[joinery.sill.count-1];
            V d=xy(v(notch.center.x,0.f)-p);
            float reach=1.f-smooth(.81f*size+.042f,1.12f*size+.071f,len(d));
            float facing=smooth(.14f,.81f,dotp(unit(d),heading(yaw)))*smooth(.0f,.127f,dotp(d,heading(viewYaw)));
            float hidden=1.f-smooth(.036f,.17f,fabsf(dotp(d,across(viewYaw))));
            drift=.784f*reach*facing*(.67f+.33f*hidden);
        }
        if(drift!=0.f){
            // An expired manual-look timer alone is not a new approach.
            float active=std::max(1.f-smooth(.62f,1.42f,idle),smooth(.015f,.073f,fabsf(orbit)));
            drift*=active*(1.f-smooth(.31f,.67f,fabsf(viewYaw)))*(1.f-smooth(.08f,.46f,fabsf(viewPitch)))
                  *(1.f-smooth(.01f,.57f,portraitMix))*(1.f-smooth(.103f,.28f,p.z));
        }
        if(railReady&&isBus()&&folded>0.f)
            drift+=smooth(-.87,-.16,p.y)*(1-smooth(.27,1.48,p.y))*.248f*folded*(1.f-sodaWing);
    }
    // Match drawPlayer's delayed hand-off when the old shop folds onto
    // the coach. Its roof must not lift the eye while we still see a bus.
    float bittenAt=town[scene->shopID].eaten;
    bool home=body==Body::Workshop&&prior==Body::Coach&&brokenShop()&&fabsf(morphed-bittenAt)<.1f;
    float age=time-morphed;
    float formMix=smooth(.0f,.54f,age);
    float change=home?smooth(.353f,1.123f,age):formMix;
    float coach=mix(float(prior==Body::Coach),float(body==Body::Coach),change);
    float shop=mix(float(prior==Body::Workshop),float(body==Body::Workshop),change);
    // Frame the facade by translation. A one-pixel drag starts a manual
    // look timer, so using that timer for dolly or yaw would cause a cut.
    float reveal=0;
    float chase=0;
    if(afterBarrier()){
        float level=1.f-smooth(.09f,.58f,fabsf(viewPitch));
        if(coach>0.f&&(!brokenShop()||home)){
            float lane=smooth(-1.f,2.f,p.y)*(1.f-smooth(3.75f,13.f,p.y))*(1.f-smooth(2.37f,5.2f,fabsf(p.x)));
            reveal=coach*lane*smooth(-.1f,.95f,-cosf(viewYaw))*level;
        }
        const auto& bus=town[scene->busID];
        if(size>2.9f&&(bus.eaten<0.f||time-bus.eaten<.54f)){
            V d=xy(bus.pos-p);
            float ahead=smooth(-.26f,1.16f,dotp(d,heading(viewYaw))/size);
            float near=1.f-smooth(1.32f,3.12f,len(d)/size);
            float hold=bus.eaten<0.f?1.f:1.f-smooth(.0f,.54f,time-bus.eaten);
            chase=ahead*near*hold*level*smooth(2.9f,3.94f,size);
        }
    }
    if(manualLook<=0&&chute.cast>=0&&time-chute.cast<1.85f){
        float t=time-chute.cast;
        // The steering axes never follow this slight pan over the canvas.
        drift+=.342f*smooth(.191f,.614f,t)*(1.f-smooth(.767f,1.83f,t));
    }
    if(relaxed)drift=0;
    // Ease across to the near side of a front leg as a wind-up toy arrives.
    // Do not turn it on each jaw strike. When walking across, retain the
    // previous post until the spring can release it without a jump.
    float postView=0.f;
    if(!isBus()&&!onGallery()&&!dropping()&&!toyHunt&&
       p.y>stoolY-1.073f&&p.y<stoolY+.15f&&fall<.391f){
        float x=p.x-stoolX,y=p.y-stoolY;
        // Approaching diagonally can cross the aisle just before contact.
        // Follow the approach towards the front row and drop the lead when
        // moving sideways or already against the wood.
        float lead=clamp(-.355f-y,0.f,.305f)*smooth(.12f,.65f,velocity.y);
        float projected=x+clamp(velocity.x*lead/std::max(.7f,velocity.y),-.199f,.199f);
        float side=mix(-1.f,1.f,smooth(-.173f,.173f,projected));
        float facing=(1.f-smooth(.07f,.58f,fabsf(viewYaw)))*(1.f-smooth(.06f,.43f,fabsf(viewPitch)));
        float row=smooth(-1.073f,-.688f,y)*(1.f-smooth(-.141f,.15f,y));
        float winding=mix(float(windup(prior)),float(windup(body)),smooth(0.f,.137f+.183f*smooth(.55f,1.f,response),age));
        float stance=smooth(.258f,.334f,size)*(1.f-smooth(.431f,.595f,size));
        float aisle=1.f-smooth(.244f,.694f,fabsf(x));
        postView=facing*winding*row*stance*aisle*(1.f-smooth(.0f,.391f,fall))*(1.f-smooth(.0f,.211f,p.z))*
               (1.f-smooth(.0f,.48f,portraitMix))*smooth(.66f,.93f,zoom);
        if(manualLook<=0){
            float active=std::max(1.f-smooth(.48f,1.18f,idle),smooth(.025f,.14f,fabsf(orbit)));
            drift=mix(drift,-.81f*side,postView*active);
        }
    }
    // A slow follow must still hand control back promptly on a manual pan.
    if(dt>0.f){
        float to=approach(orbit,drift,manualLook>0?11.f:6.35f*response,dt);
        if(postView>0.f&&manualLook<=0){
            float limit=dt*(relaxed?2.76f:3.21f);
            to=orbit+clamp(to-orbit,-limit,limit);
        }
        orbit=to;
    }
    float lookYaw=viewYaw+orbit+portraitAngle;
    float factor=1+(1-clamp(aspect/(16.f/9)))*.64;
    float market=marketScale(*this);
    float distanceSize=size-framing::pickupLag(*this,response);
    float dist=(distanceSize*mix(1.305f,2.285f,awake)+car*(.09+threshold*.186+outdoors*.382))*factor*zoom;
    // Match the .54 s model hand-off in drawPlayer. The camera still follows
    // the physics pivot and collision limits without a frame of added lag.
    auto heightRatio=[](Body b){
        return pocketForm(b)?propSize(b).z/propSize(b).y:0.f;
    };
    float oldHeight=heightRatio(prior),newHeight=heightRatio(body);
    float pocketWeight=mix(float(oldHeight>0),float(newHeight>0),formMix);
    float pocketHeight=mix(oldHeight,newHeight,formMix);
    const bool streetPage=marineStart>=0.f&&(body==Body::Case||body==Body::Toy||pocketForm(body));
    float toyFrame=mix(float(prior==Body::Toy),float(body==Body::Toy),formMix);
    if(streetPage&&formMix<1.f){
        constexpr float bus=.40f; // same camera scale as selectBody()
        float run=mix(marineStart,body==Body::Case?0.f:bus+newHeight,formMix);
        // Ease through the low street framing, then join the tall rig at
        // unit slope. All pocket forms have height/length above one half.
        float rise=std::max(0.f,run-bus);
        float u=clamp(rise*2.f);
        pocketHeight=rise*u*(2.f-u);
        pocketWeight=u*u*(3.f-2.f*u);
        toyFrame=smooth(0.f,bus,run)-pocketWeight;
    }
    dist*=1.f+.131f*pocketWeight+.61f*clamp(pocketHeight-.384f*pocketWeight,0.f,pocketWeight);
    float elevation=mix(.222f,.48f,awake)+viewPitch-.225*threshold-.056*outdoors-.19*std::abs(orbit);
    float broad=smooth(.99f,3.3f,size);
    // The outgoing shell still occupies the screen on the pickup tick.
    // A street vehicle can acquire the clock directly, or take back a
    // street form from it. Both ends need drawPlayer's .54 s hand-off.
    // Keep the interrupted street and marine selections separate.
    auto bell=[](Body b){return b==Body::Clock||b==Body::Pavilion;};
    auto coastal=[&](Body b){return bell(b)||afloat(b)||flightForm(b);};
    const bool changeRig=formMix<1.f&&prior!=body&&marineStart<0.f&&
        !(marineForm(prior)&&marineForm(body))&&
        (afterBarrier()||(coastal(prior)&&coastal(body)));
    auto preset=[&](auto value){
        return changeRig?mix(value(prior),value(body),formMix):value(body);
    };
    auto stature=[&](Body b){
        return bell(b)||b==Body::Beacon||b==Body::Lantern||towering(b)?1.f:
               b==Body::Lion||b==Body::Melon||b==Body::Mono||b==Body::Magnet?.68f:0.f;
    };
    float tower=preset(stature);
    // The shorter lens extension on e.g. the stone lion still uses the
    // full lift. Interpolate heights independently, including the old
    // coach or workshop contribution, to avoid a step at either endpoint.
    float raised=tower>0.f?1.f:0.f;
    if(changeRig)raised=mix(float(stature(prior)>0.f),float(stature(body)>0.f),formMix);
    float tall=.24f*raised+.24f*shop+.088f*coach;
    // A low train and a tall carousel can use the same waterline. A swap
    // starting at the river mouth must start at the *whole* outgoing
    // height, even if the bay's scenery is only partly in view. Continue
    // through the boundary, including during a release of 8.
    const bool carriedRig=marineStart>=0.f&&marineStart<=1.f;
    const bool seaChange=formMix<1.f&&marineForm(body)&&
        (carriedRig||(marineForm(prior)&&towering(prior)!=towering(body)));
    if(seaChange){
        float from=carriedRig?marineStart:float(towering(prior));
        tower=mix(from,tower,formMix);
        tall=.24f*tower;
    }
    dist*=1-.023f*broad+.238f*tower;
    elevation+=broad*.024f+smooth(8.f,27.f,size)*.187f;
    if(home||!brokenShop())elevation-=.074f*coach;
    elevation-=.073f*shop;
    elevation+=.224f*chase;
    if(reveal>0){
        dist=mix(dist,distanceSize*2.07f*factor*zoom,reveal);
        elevation=mix(elevation,.52f+viewPitch,reveal);
    }
    if(!relaxed&&manualLook<=0&&appliance(body)&&!streetPage){
        float closeUp=smooth(.132f,.43f,age)*(1-smooth(.541f,1.071f,age));
        dist*=1.f-.161f*closeUp;
        elevation-=.143f*closeUp;
    }
    elevation+=preset([&](Body b){return bell(b)?.148f:afloat(b)?-.13f:0.f;});
    if(inBay()){
        // Flight continues through the strait. Blend the offshore lens
        // between the river mouth and the exit used by updateBay().
        float flightView=transition*smooth(harborEdge,292.f,p.y);
        elevation-=.066f*smooth(228.f,416.f,p.y)+flightView*.061;
        dist*=1.f-.09f*flightView;
    }
    elevation=clamp(elevation,.087,1.281);
    V aim=p+Z*size*(mix(.106f,.231f,car)+tall);
    aim.z+=size*.348f*std::min(1.241f*pocketWeight,pocketHeight);
    if(reveal>0)aim=mix(aim,p+Z*size*.28f+heading(yaw)*size*.127f,reveal);
    if(ropeRide()||ropeAir()||(line.landed>=0&&time-line.landed<.69f))lineFocus(dist,elevation,aim);
    if(seaChange)aim.z-=.091f*size*(1.f-tower);
    else aim.z=preset([&](Body b){
        float z=aim.z;
        if(afloat(b)&&!towering(b))z-=.091f*size;
        if(flightForm(b))z-=.122f*size;
        if(b==Body::Arch)z-=.048f*size;
        return z;
    });
    // Cross the waterline in either direction without a step in the
    // focus point. The last four metres of the bank descend to the quay.
    if(p.y>quay-4.f)aim.z+=.026f*size*smooth(quay-4.f,quay+4.f,p.y);
    // Use the open rear of the radio as a proscenium. Leave enough floor
    // between the brass latch, the loose parts and the tear to read the scale.
    // Fade framing by where the player is looking. Even a single pixel of
    // input sets manualLook to 2.5, so it isn't a blend factor. The lateral
    // orbit above still releases immediately to manual steering.
    float forwardFrame=1.f-smooth(.15f,1.24f,fabsf(viewYaw));
    float turnOut=0,nest=0.f;
    if(receiver()&&!isBus()&&!onGallery()&&!dropping()){
        float since=radioBox.escaped<0?0.f:time-radioBox.escaped;
        float back=smooth(radio::back-.171f,radio::back+.067f,p.y);
        float side=1-smooth(.49f,.729f,fabsf(p.x-radio::x));
        float front=1-smooth(radio::y-.019f,radio::y+.37f,p.y);
        nest=back*side*front*(1-smooth(.0f,.374f,since));
    }
    float facingCabinet=forwardFrame*(1.f-smooth(.18f,.59f,fabsf(viewPitch)));
    if(receiver()&&radioBox.escaped>=0&&radioBox.lift>=0&&time-radioBox.escaped<1.81f){
        // Withdrawing through the cloth or tilting down to inspect the tear
        // should release the exit dolly, even with the flap still moving.
        float out=smooth(radio::y-.072f,radio::y+.084f,p.y);
        turnOut=facingCabinet*out*smooth(0,.487f,time-radioBox.escaped)*(1-smooth(.563f,1.81f,time-radioBox.escaped));
    }
    float cabinetView=nest*facingCabinet;
    if(nest>.0f){
        float cramped=std::min(dist,.381f+.028f*awake);
        float room=(.739f+.087f*awake)*factor*clamp(zoom,.72f,1.31f);
        // Blend the two radio poses first. Nest is positional and should
        // release only once, without pulling the camera back into the case.
        dist=mix(dist,mix(cramped,room,facingCabinet),nest);
        float inside=clamp(elevation-.162f*awake,.103f,.613f);
        float atBack=clamp(.241f+.024f*awake+viewPitch,.12f,.61f);
        elevation=mix(elevation,mix(inside,atBack,facingCabinet),nest);
        aim.z+=.016f*nest;
    }
    if(turnOut>0&&!relaxed){
        dist*=1.f+.137f*turnOut;
        elevation-=.21f*turnOut;
        aim.z+=.019f*turnOut;
    }
    // As the broken floor gives way, move into the low bench shot before
    // the feet touch down. Switching the height cap on landing would cut.
    float floorFrame=dropping()?1.f-smooth(0.f,cinema::deck,p.z):1.f;
    if(!brokenShop()&&p.y<.87f&&fabsf(p.x)<3.21f&&folded>0.f&&!starting()&&!onGallery()){
        float benchShot=floorFrame*(1.f-smooth(2.67f,3.208f,fabsf(p.x)))*smooth(-4.38f,-3.071f,p.y)*(1-smooth(-1.42f,-.44f,p.y));
        float low=benchShot*forwardFrame*awake*(1.f-.55f*car)*(1.f-nest)*folded;
        float sill=(1.f-smooth(.264f,.86f,p.y))*folded*(1.f-smooth(2.67f,3.208f,fabsf(p.x)));
        float crossing=smooth(-.761f,-.139f,p.y)*sill*car*forwardFrame;
        dist*=1.f-.108f*low-.058f*crossing;
        elevation=std::max(mix(.087f,.109f,sill),elevation-.172f*low-.052f*crossing);
        aim.z+=.0163f*low;
    }
    // Keep a corner of the push board and the gap between the orange
    // shutters in sight. Leave enough road beyond the roof to read the
    // next two rows of fruit. Release the dolly when steering the lens.
    float toy=car*toyFrame;
    float push=0.f,wideStreet=0.f,uphill=0.f;
    if(toy>0.f&&p.y>-2.87f&&p.y<12.2f&&folded>0.f){
        float lane=smooth(-2.87f,-2.33f,p.y)*(1.f-smooth(.42f,1.17f,fabsf(p.x)));
        float level=1.f-smooth(.09f,.49f,fabsf(viewPitch));
        float follow=toy*lane*forwardFrame*level*smooth(.68f,.97f,zoom)*folded;
        float view=smooth(-2.59f,-1.27f,p.y)*(1.f-smooth(8.04f,12.2f,p.y));
        // Keep the same lens through a look back along the open lane.
        // The player supplies the entire turn. Only make room above the
        // roof once looking uphill, and yield to pitch, zoom and front view.
        float laneView=smooth(.57f,2.54f,p.y)*(1.f-smooth(6.4f,10.f,p.y))
                      *(1.f-smooth(1.21f,3.07f,fabsf(p.x)));
        float openView=mix(forwardFrame,1.f,laneView);
        wideStreet=view*toy*openView*level*(1.f-portraitMix)*smooth(.76f,.98f,zoom)*folded;
        wideStreet*=1.f-sodaWing*(1.f-smooth(-.91f,1.49f,p.y));
        uphill=wideStreet*laneView*smooth(.08f,.94f,-cosf(viewYaw));
        dist*=1.f+wideStreet*(.209f-.074f*threshold);
        elevation-=wideStreet*(.048f-.024f*threshold)+.108f*uphill;
        push=follow*(1.f-smooth(1.65f,4.65f,p.y));
    }
    float sunRun=0.f;
    if(streetTime>=0&&chute.cast<0&&folded>0.f&&!relaxed&&time-streetTime<1.71f){
        float age=time-streetTime;
        sunRun=smooth(.046f,.693f,age)*(1.f-smooth(.791f,1.71f,age))*smooth(.251f,.931f,cosf(viewYaw));
        float carried=smooth(.05f,1.43f,velocity.y);
        float level=1.f-smooth(.09f,.49f,fabsf(viewPitch));
        sunRun*=(.42f+.58f*carried)*folded*level*(1.f-portraitMix);
        // Let splinters clear first, then lift the view to the rolling
        // fruit and the bus crossing the bottom of the hill. The existing
        // outdoor offset already pulls back over the sill.
        aim.y+=.18f*size*sunRun;
        aim.z+=.047f*size*sunRun;
        elevation+=.066f*sunRun;
    }
    if(movie.upstairs&&canLaunch()&&p.y>cinema::doorY&&p.x< -.69f&&manualLook<=0){
        float approach=smooth(-2.363f,-1.11f,p.y)*(1-smooth(-.311f,.139f,p.y));
        approach*=smooth(.69f,1.326f,-p.x);
        dist=mix(dist,std::min(dist,.943f),approach);
        elevation=mix(elevation,.251f,approach);
    }
    if(chute.cast>=0&&time-chute.cast<1.94f&&manualLook<=0&&!relaxed){
        float t=time-chute.cast;
        float airtime=smooth(.083f,.433f,t)*(1-smooth(1.093f,1.923f,t));
        elevation+=.166f*airtime;
        dist*=1.f+.198f*airtime;
        aim.z-=.184f*airtime;
    }
    float portrait=smooth(.01f,.99f,portraitMix);
    // Set up the shot before any casts. These offsets belong to the
    // camera only. In particular the input axes remain on viewYaw.
    float voyage=framing::bow(*this,preset([](Body b){return float(afloat(b));}),portrait,lookYaw);
    if(voyage>0.f){
        voyage*=relaxed?.53f:1.f;
        // A tall sail hides the water right in front of the bowsprit.
        // Move the eye off the keel and look a little farther down the run.
        aim+=heading(lookYaw)*(.142f*size*voyage);
        elevation+=(.044f+.048f*tower)*voyage;
    }
    if(portrait>0){
        elevation=mix(elevation,clamp(.129f+viewPitch,.076f,.689f),portrait);
        // A clock rolls on a chassis below its original plinth. Its dial
        // is 1.17 lengths up, well above the short car's portrait. Keep
        // the dial and the lower mechanism together while 8 is held.
        float h=preset([&](Body b){
            if(bell(b))return .411f*scene->rig[int(b)].height;
            return towering(b)?.448f:afloat(b)?.146f:isBus()?.225f+.096f*shop:.118f;
        });
        // Keep a tall toy's whole face in the frame, including while it
        // shrinks away to reveal the bus. Short cars stay in close-up.
        h=h*(1.f-pocketWeight)+.51f*pocketHeight;
        float range=preset([&](Body b){return bell(b)?1.55f:towering(b)?1.528f:1.243f;})+.78f*pocketHeight;
        if(seaChange){
            h=mix(.146f,.448f,tower);
            range=mix(1.243f,1.528f,tower);
        }
        range+=.12f*shop+.05f*chase;
        // Leave headroom for the first open-jaw close-up and its name.
        float first=toy*(1.f-smooth(1.9f,2.72f,time-busTime));
        h+=.085f*first;
        range+=.215f*first;
        dist=mix(dist,distanceSize*range*factor*clamp(zoom,.819f+.17f*market,1.82f),portrait);
        aim=mix(aim,p+Z*(h*size)+heading(yaw)*size*.066f,portrait);
    }
    // The wooden ramp is shorter than the wheelbase. Absorb part of its
    // vertical travel, then see over the nose as the road falls away.
    // Blend by height, so neither takeoff nor tyre contact flips the shot.
    if(car>0.f&&folded>0.f&&!onGallery()&&p.y>-.68f&&p.y<4.8f){
        float lane=1.f-smooth(.42f,1.47f,fabsf(p.x));
        float level=1.f-smooth(.072f,.42f,fabsf(viewPitch));
        float path=car*folded*lane*level*(1.f-portrait)*forwardFrame;
        float step=clamp(p.z-ground(p.y),0.f,.274f);
        float arc=smooth(-.68f,-.18f,p.y)*(1.f-smooth(.62f,1.55f,p.y));
        float damping=relaxed?.47f:.34f;
        aim.z-=path*arc*step*damping;
        float grade=ground(p.y)-ground(p.y+1.13f);
        float downhill=smooth(.29f,1.59f,p.y)*(1.f-smooth(2.67f,4.8f,p.y));
        elevation+=path*downhill*.42f*grade;
    }
    // The car hides the middle of its own lane on a descent. Ease onto
    // a slightly higher shoulder in the open street, then return behind
    // the car at the curb or before the crates. No target or steering input.
    float shoulder=0.f,slide=0.f;
    if(streetTime>=0&&!afterBarrier()&&p.y>1.65f&&p.y<13.f){
        float road=smooth(1.65f,4.65f,p.y)*(1.f-smooth(10.f,13.f,p.y));
        // A smoothstep's maximum slope is 1.5 / width. Even with a
        // long arm this lateral term alone cannot reverse a strafe.
        constexpr float stretch=1.8f;
        slide=std::min(size*.66f*zoom,(sidewalk-.21f)/stretch);
        float fade=std::max(.91f,slide*stretch);
        float lane=1.f-smooth(.21f,.21f+fade,fabsf(p.x));
        float face=smooth(-.27f,.93f,cosf(viewYaw))*(1.f-smooth(.07f,.58f,fabsf(viewPitch)));
        // Restore the shoulder after the front view has swung back.
        float follow=1.f-portraitMix;
        shoulder=road*lane*face*follow*follow*follow;
        elevation+=.097f*shoulder;
        // Clear the roof for the three catches. Leave the horizon and
        // steering alone, easing back before the third fruit can land.
        if(!relaxed&&lionCoach()&&echo>0.f){
            float bell=smooth(0.f,.238f,.74f-echo)*smooth(.0f,.248f,echo);
            float curb=1.f-smooth(.82f,sidewalk-.15f,fabsf(p.x));
            float angle=bell*road*curb*face*follow*follow*follow;
            shoulder+=.78f*angle;
            elevation+=.169f*angle;
        }
    }
    // An intact orange crate is opaque. Rise along an arc before its edge
    // crosses the view, instead of snapping the eye to the car's roof.
    if(streetTime>=0&&size<1.45f){
        V back=-heading(lookYaw),side=across(lookYaw);
        // The arm can sweep across a corner while rotating. Keep this
        // anticipation narrower when driving straight past the stands.
        float downhill=smooth(.73f,.996f,-back.y);
        float inner=mix(.68f,.57f,downhill),outer=mix(1.26f,1.01f,downhill)+portrait*.21f;
        for(const auto& b:baskets){
            if(!b.hp&&b.shake<=0.f)continue;
            V d=b.base()-aim;
            if(fabsf(d.y)>dist*1.074f+1.f)continue;
            V gap=simd_max(simd_abs(xy(d))-v(.53f,.41f),O);
            float clearance=std::max(.1f,len(gap));
            float rise=std::min(1.29f,atan2f(d.z+.69f+downhill*.054f,clearance));
            if(rise<=elevation)continue;
            float approach=smooth(-.74f,.24f,dotp(back,unit(xy(d))));
            float cross=1.f-smooth(inner,outer,fabsf(dotp(side,d)));
            float intact=b.hp?1.f:smooth(.0f,.231f,b.shake);
            // The short front camera only needs a small lift up close.
            float lift=rise-elevation;
            float near=1.f-smooth(.30f,.81f,clearance);
            float closeLift=std::min(lift,.36f)*near;
            lift=mix(lift,closeLift,smooth(.0f,.27f+.36f*near,portraitMix));
            float reach=1.f-smooth(dist,dist*1.074f+.28f,clearance);
            elevation+=lift*approach*cross*intact*reach;
        }
    }
    // The facade, eaves and neighbours are one continuous foreground
    // when looking back from the doorway. Lift over them on the same
    // horizontal bearing, including the front-view swing.
    if(afterBarrier()&&size>2.7f&&p.y<15.f&&p.y>-.8f&&fabsf(p.x)<10.f&&
       (bittenAt<0.f||time-bittenAt<.6f)){
        float approach=smooth(-.8f,1.8f,p.y)*(1.f-smooth(10.f,15.f,p.y));
        float street=1.f-smooth(4.2f,10.f,fabsf(p.x));
        float sweep=.5f+.5f*cosf(lookYaw);
        // Lift from the start of an 8 press if the front view will end
        // under the eaves. Avoid dipping down and crossing the roof twice.
        if(portraitMix>0.f){
            float front=yaw+pi-(towering(body)||afloat(body)?.894f:.596f);
            float wanted=.5f+.5f*cosf(front);
            sweep=mix(sweep,std::max(sweep,wanted),portraitMix);
        }
        float intact=bittenAt<0.f?1.f:1.f-smooth(.0f,.6f,time-bittenAt);
        float ridge=atan2f(5.02f-aim.z,std::max(1.3f,aim.y-.17f));
        float wall=atan2f(3.72f-aim.z,std::max(.94f,aim.y-.79f));
        float lift=std::max(0.f,std::max(ridge,wall)-elevation);
        elevation+=lift*approach*street*sweep*intact*smooth(2.7f,3.95f,size);
    }
    // From a desk-level point of view the bellows are above the old
    // framing. Make room for the top of the camera, then follow its fall.
    float studioView=0.f;
    if(!studio.intact()&&p.x< -2.74f&&p.y> -4.55f&&p.y<.05f&&!big()&&!onGallery()){
        V to=xy(darkroom::stand-p);
        float range=len(to);
        float ahead=smooth(.05f,.774f,dotp(to,heading(lookYaw))/std::max(.297f,range));
        float fall=studio.bent<0?1.f:1.f-smooth(.032f,.527f,time-studio.bent);
        float gaze=1.f-smooth(.031f,.228f,fabsf(viewPitch));
        studioView=fall*ahead*gaze*(1.f-portrait)*smooth(.46f,.89f,zoom)
                   *(1.f-smooth(1.14f,2.74f,range))*smooth(.01f,.44f,-2.74f-p.x);
        float little=1.f-smooth(.327f,.613f,size);
        studioView*=.22f+.78f*little;
        dist*=1.f+.203f*studioView;
        elevation-=.171f*studioView;
        aim.z+=.060f*studioView;
    }
    // The cap starts .567 m up, but the ball runs at .124 m. A little
    // case needs headroom for the cap. A larger car needs a view over
    // its nose. Key the framing to the floor, never to a bouncing ball,
    // a knock or the instant the third bottle opens.
    float marbleView=0.f;
    if(sodaWing>0.f&&p.y<.15f){
        float level=1.f-smooth(.064f,.39f,fabsf(viewPitch));
        float aisle=1.f-smooth(-1.19f,.15f,p.y);
        marbleView=sodaWing*aisle*folded*level*(1.f-portrait)*smooth(.67f,.97f,zoom);
        float little=1.f-smooth(.337f,.591f,size);
        float hood=smooth(.365f,.816f,size);
        aim.z+=std::min(.069f,.18f*size)*little*marbleView;
        elevation+=.111f*hood*marbleView;
    }
    if(!relaxed&&body==Body::Toy&&!railReady&&p.y<.43f&&orbit>.01f){
        // Use the live spring as a blend, even while releasing a bite.
        float bracing=smooth(.012f,.743f,orbit)*smooth(-.87f,-.45f,p.y)*(1.f-smooth(-.088f,.36f,p.y));
        elevation+=.361f*bracing;
        dist*=1.f-.102f*bracing;
    }
    // The bus can either push the board or go around it. Only the second
    // route needs a sightline to the wood before the first bite. Use the
    // distance past the board, which doesn't reset at each tooth strike.
    float sillFrame=0.f,woodView=0.f;
    if(toy>0.f&&p.y> -2.35f&&p.y<2.06f){
        float approachGate=smooth(-2.35f,-.45f,p.y)*(1.f-smooth(-.15f,2.06f,p.y));
        float acrossLip=1.f-smooth(.91f,1.84f,fabsf(p.x));
        float beyondBoard=smooth(.045f,1.18f,p.y-boardY)*(1.f-smooth(-1.22f,-.498f,boardY));
        float gaze=forwardFrame*(1.f-smooth(.128f,.486f,fabsf(viewPitch)))*(1.f-portrait);
        float passing=approachGate*acrossLip*beyondBoard*toy*gaze*folded*smooth(.66f,.94f,zoom);
        woodView=passing*smooth(-1.49f,-.51f,p.y)*(1.f-smooth(-.23f,.59f,p.y));
        woodView*=(1.f-smooth(.09f,.66f,fabsf(viewYaw)))*(1.f-smooth(.01f,.47f,portraitMix));
        if(relaxed){
            sillFrame=passing;
            elevation+=.43f*sillFrame;
            dist*=1.f-.24f*sillFrame-.038f*woodView;
        }else{
            // Hand the lift to the existing spring as it comes round.
            float lead=woodView*(1.f-smooth(.012f,.743f,orbit));
            elevation+=.239f*lead;
            dist*=1.f-.119f*lead;
        }
    }
    // Carry a fraction of the orbital angle into the framing. Keep
    // the jaw and the next support visible without steering the player.
    float jawSide=0.f,nearTurn=-.36f*orbit*postView;
    if(woodView>0.f){
        // Keep the left shoulder as the arm retracts. At the fourth cut
        // the location of the opening releases it, not a health change.
        float flank=relaxed?.132f:mix(.346f,.114f,smooth(.0f,.717f,orbit));
        jawSide=-flank*woodView;
    }
    if(!isBus()&&!toyHunt&&!onGallery()&&!dropping()&&
       fall<.38f&&p.y<stoolY+.14f&&p.y>radio::back-.17f){
        float gaze=(1.f-smooth(.07f,.58f,fabsf(viewYaw)))*(1.f-smooth(.06f,.43f,fabsf(viewPitch)));
        gaze*=(1.f-smooth(.0f,.48f,portraitMix))*smooth(.66f,.93f,zoom);
        float room=mix(.83f,1.f,smooth(1.32f,1.76f,aspect));
        gaze*=mix(float(prior==Body::Case),float(body==Body::Case),formMix);
        if(nest>0.f&&gaze>0.f){
            // The rear aperture is narrower than the arm at wide zoom.
            // Limit the ray *at* the left coil, not at the eye behind it.
            V aperture=unit(v(p.x-radio::x+.316f,std::max(.06f,p.y-radio::back)));
            float margin=dotp(aperture,across(lookYaw));
            float enter=smooth(radio::y-.317f,radio::y-.181f,p.y)*smooth(0.f,.49f,activeTime);
            float leave=1.f-smooth(radio::y-.016f,radio::y+.219f,p.y);
            jawSide=-clamp(margin,0.f,.316f*room)*nest*enter*leave*gaze;
            // Look over the lid at the torn rim. Following the actual
            // point inside the jaw would move the lens on every bite.
            float tear=nest*enter*leave*gaze;
            elevation+=.117f*tear;
            nearTurn-=.376f*jawSide;
        }
        if(gaze>0.f&&p.y>stoolY-.89f){
            // Lead the near row from either aisle. Crossing between the
            // posts blends through centre, even if the last bite was on the
            // other side. Don't double the normal view's existing orbit.
            float x=p.x-stoolX,y=p.y-stoolY;
            float row=smooth(-.89f,-.438f,y)*(1.f-smooth(-.166f,.14f,y));
            float lane=1.f-smooth(.266f,.89f,fabsf(x));
            float hand=mix(-1.f,1.f,smooth(-.19f,.19f,x));
            float braced=smooth(.251f,.346f,size)*(1.f-smooth(.022f,.38f,fall));
            float spare=1.f-.72f*smooth(.0f,.493f,fabsf(orbit));
            float weight=row*lane*gaze*braced;
            jawSide=mix(jawSide,.447f*hand*room*spare,weight);
        }
    }
    // The case lid opens towards the back of the person holding the
    // wheel. Switch shoulders on approach, before the first chip flies.
    // The real grip can then swing to either side without a camera cut.
    const auto grip=framing::grip(*this,lookYaw,portrait,response);
    float rightBank=0.f;
    if(cabinetView>0.f){
        V to=dial::center()-p;
        float lane=smooth(.061f,.219f,p.x-radio::x);
        float near=1.f-smooth(.193f,.438f,len(xy(to)));
        float row=smooth(.018f,.147f,to.y);
        // Use the viewing direction. The case can turn through a half
        // circle in place when backing out without a grip.
        float gaze=smooth(.28f,.84f,cosf(lookYaw-.617f));
        rightBank=cabinetView*lane*near*row*gaze*(1.f-portrait);
    }
    float hand=grip.weight;
    float wheel=std::max(rightBank,hand*cabinetView);
    if(wheel>0.f||hand>0.f){
        const float comfort=relaxed?.63f:1.f;
        const float read=std::max(hand,wheel);
        float bias=.151f*rightBank+.276f*hand*grip.side;
        float follow=clamp(bias,-.236f,.236f);
        jawSide=jawSide*(1.f-read)+follow*comfort;
        nearTurn*=1.f-read;
        elevation+=comfort*(.11f*read+.062f*wheel);
        // Keep the spindle and the split rim together. Out in the street
        // allow more breadth to see the far end of a plank swing round.
        dist*=1.f+comfort*(.062f*hand-.134f*wheel);
        aim.z+=size*.173f*hand*grip.rise;
    }
    V backArm=-heading(lookYaw);
    if(jawSide!=0.f)
        backArm=backArm*sqrtf(1.f-jawSide*jawSide)+across(lookYaw)*jawSide;
    V offset=(backArm*cosf(elevation)+Z*sinf(elevation))*dist*1.074f;
    if(sillFrame>0.f){
        // Narrow windows lengthen the main arm. Match that change only
        // over the notch, leaving the original street framing intact.
        float span=sillFrame+(factor-1.f)*woodView;
        offset-=across(lookYaw)*size*1.15f*zoom*span;
    }
    if(push>0.f)offset-=across(lookYaw)*size*.362f*zoom*push*(1.f-portrait);
    if(shoulder>0.f)offset-=across(lookYaw)*slide*shoulder;
    if(voyage>0.f)offset-=across(lookYaw)*size*(.211f+.223f*tower)*voyage;
    if(wheel>0.f)framing::cabinet(*this,aim,offset,wheel);
    if(reveal>0.f||chase>0.f)offset-=across(lookYaw)*size*zoom*(.53f*reveal+.59f*chase)*(1.f-portrait);
    // A long diagonal arm can cross the high edge of a door even when
    // both endpoints are in clear space. Fit only the part of the ray in
    // the doorway under its ceiling. A straight view down either aisle
    // keeps its reach, including on the return trip.
    float sodaSweep=0.f,sodaStop=1.f;
    if(soda.lifted>=0.f&&!brokenShop()&&!big()&&!onGallery()&&!dropping()&&
       p.x>.47f&&p.y>fizz::rear-.47f&&p.y<5.f)
        sodaSweep=smooth(.47f,1.67f,p.x)*smooth(fizz::rear-.47f,fizz::rear,p.y)*
                  (1.f-smooth(3.28f,5.f,p.y))*soda.open(time);
    auto underShutters=[&](V eye){
        if(sodaSweep<=0.f||eye.z<.986f||eye.z<=aim.z)return eye.z;
        V arm=eye-aim,span=simd_abs(arm);
        float high=eye.z;
        auto duck=[&](V lo,V hi,float ceiling,float opening){
            if(eye.z<=ceiling||opening<=0.f)return;
            V separation=simd_max(lo-simd_max(aim,eye),simd_min(aim,eye)-hi);
            float gap=std::max(separation.x,separation.y);
            constexpr float fringe=.37f;
            if(gap>=fringe)return;
            V centre=(lo+hi)*.5f-aim,half=(hi-lo)*.5f;
            float side=fabsf(arm.x*centre.y-arm.y*centre.x)-span.x*half.y-span.y*half.x;
            gap=std::max(gap,side/std::max(.001f,span.x+span.y));
            if(gap>=fringe)return;
            // Conservative far endpoint of the overlap. The extra shoulder
            // keeps this continuous even on a pan almost parallel to a jamb.
            V past=simd_max(lo-eye,eye-hi);
            float t=1.f-std::max({.0f,past.x/(span.x+fringe),past.y/(span.y+fringe)});
            if(t<=.001f)return;
            float top=aim.z+std::max(.024f,ceiling-aim.z)/t;
            float weight=opening*sodaSweep*(1.f-smooth(0.f,fringe,gap));
            high=std::min(high,mix(eye.z,top,weight));
        };
        // Three indicator dials project into the room below the side beam.
        duck(v(fizz::inside-.21f,fizz::back),v(fizz::outside+.044f,fizz::front),
             .986f,smooth(.53f,.91f,soda.open(time)));
        if(soda.unlocked>=0.f){
            // The painted transom and projecting bottle shelf continue
            // beyond the collision wall on the pavement side.
            float shutter=soda.street(time);
            float sill=std::min(fizz::lintel,1.325f*std::max(.91f,shutter));
            duck(v(fizz::left-.125f,fizz::window),v(fizz::right+.125f,.354f),
                 sill-.106f,smooth(.53f,.91f,shutter));
        }
        return high;
    };
    if(sodaSweep>0.f)offset.z=underShutters(aim+offset)-aim.z;
    float limit=1, divider=1;
    if(sodaSweep>0.f){
        // The brass runners stand proud of the collision boxes. Only
        // sweep the strips on the far side of the driver. If the pivot
        // is already against one, pulling the eye into it would be worse.
        auto trim=[&](V lo,V hi){
            V gap=simd_max(lo-aim,aim-hi);
            float room=std::max({gap.x,gap.y,gap.z});
            if(room<=.025f)return;
            float hit=brushBox(aim,offset,lo-.018f,hi+.018f,std::min(.29f,.098f+.29f*size));
            float weight=sodaSweep*smooth(.025f,.086f,room);
            sodaStop=std::min(sodaStop,mix(1.f,hit,weight));
        };
        V end=aim+offset;
        if(std::min(aim.x,end.x)<fizz::inside+.31f&&std::max(aim.x,end.x)>fizz::inside-.39f){
            for(float y:{fizz::back-.025f,fizz::front+.025f})
                trim(v(fizz::inside-.068f,y-.024f),v(fizz::inside,y+.024f,1.31f));
        }
        if(std::max(aim.y,end.y)>fizz::window&&std::min(aim.y,end.y)<.55f){
            for(float x:{fizz::left-.06f,fizz::right+.06f})
                trim(v(x-.06f,.102f),v(x+.06f,.224f,1.43f));
        }
        limit=std::min(limit,sodaStop);
    }
    // Low hedges and parked cars by the gate can brush the arm
    // before touching the lens. Restrict this to the garden, never traffic.
    auto lowGroveProp=[&](int j){
        const auto& s=scene->sites[j];
        if(s.kind==K::TeaRow)return true;
        if(s.kind!=K::Car||s.moving()||fragmented(j)||scene->canopySign<0)return false;
        const auto& gate=scene->sites[scene->canopySign];
        float width=2.f*gate.half.x;
        return len2(xy(s.base-gate.base))<width*width;
    };
    bool nearGrove=false;
    // Once outside, the two posts are no longer an abrupt length stop.
    // Project the arm onto the face of the opening and close it gradually
    // while the player sidesteps. The collision boxes remain unchanged.
    bool nearStudioDoor=streetTime>=0.f&&p.y>.117f&&p.y<4.6f&&
        std::abs(p.x-darkroom::doorX)<2.23f;
    // Reject remote walls before a local transform or the detailed sweep.
    // Include the lip of a towed object as well as the longest jamb fringe.
    V extent=hand>0.f?grip.point:aim;
    V sweepLo=simd_min(simd_min(aim,aim+offset),extent)-.43f;
    V sweepHi=simd_max(simd_max(aim,aim+offset),extent)+.43f;
    if(!brokenShop()&&!big())for(const auto &b:scene->walls){
        if(!b.camera||(!b.s&&(simd_any(sweepLo>b.hi)||simd_any(sweepHi<b.lo)))||!liveWall(b))continue;
        V a=aim,d=offset;
        if(b.s){a=b.local(a);d=b.localVector(d);}
        // A low jaw can fit a hole with the eye above the lintel. Allow
        // the arm to pass through the chipped plaster. The close-up mask
        // removes only the part of each remnant in front of the driver.
        if(b.binding>0&&b.binding<=64)continue;
        bool west=!studio.intact()&&p.x< -.63f&&p.y<-.48f&&p.y> -5.4f&&
                  !b.s&&b.owner==scene->shopID&&fabsf(b.lo.x-darkroom::outer)<.004f;
        float hit=hitBox(a,d,b.lo-.034f,b.hi+.034f);
        if(hand>0.f){
            V tooth=b.s?b.local(grip.point):grip.point;
            // Keep an edge that lies between eye and grip from crossing
            // the held end. At the tooth itself the contacted face belongs
            // in the shot. The independent hard pivot cast always wins.
            float cut=brushBox(tooth,a+d-tooth,b.lo,b.hi,.13f);
            float cover=hand*smooth(.034f,.23f,cut);
            divider=std::min(divider,mix(1.f,std::max(.52f,cut),cover));
        }
        if(sodaSweep>0.f&&!b.s&&((b.lo.x>fizz::inside-.54f&&b.hi.x>fizz::inside-.095f)||
           (b.owner>=0&&b.owner==scene->sodaCrate))){
            // Smooth the reveal before the corner sweeps across the arm.
            // Keep the hard hit even during the stool's fall. A lintel
            // already has its own vertical clearance, not a second jamb.
            float band=b.lo.z>=fizz::lintel-.01f?.066f:std::min(.36f,.094f+size*.37f);
            float pre=brushBox(a,d,b.lo-.034f,b.hi+.034f,band,hit);
            hit=std::min(hit,mix(hit,pre,sodaSweep));
            sodaStop=std::min(sodaStop,hit);
        }
        if(woodView>0.f&&b.owner>=0&&b.owner==scene->chestID){
            // The left edge of a wide orbit grazes the angled drawer bank.
            // Let the arm close before crossing its corner. Keep the hard hit.
            float near=brushBox(a,d,b.lo-.034f,b.hi+.034f,.19f,hit);
            hit=std::min(hit,mix(hit,near,woodView));
        }
        bool jamb=nearStudioDoor&&!b.s&&b.owner==scene->shopID&&b.lo.z==0.f&&
            std::abs(b.lo.y+.268f)<.002f&&
            (std::abs(b.lo.x-darkroom::doorX-darkroom::jamb)<.002f||
             std::abs(b.hi.x-darkroom::doorX+darkroom::jamb)<.002f);
        if(jamb&&d.y<-.001f){
            V lo=b.lo-.034f,hi=b.hi+.034f;
            float t=(hi.y-a.y)/d.y;
            if(t<1.f){
                float end=clamp((lo.y-a.y)/d.y);
                V edge=a+d*clamp(t),back=a+d*end;
                float gap=std::max({lo.x-std::max(edge.x,back.x),std::min(edge.x,back.x)-hi.x,
                                    std::min(edge.z,back.z)-hi.z,lo.z-std::max(edge.z,back.z)});
                float width=std::min(.388f,.121f+size*.517f);
                float anticipation=(1.f-smooth(.0f,width,gap))*smooth(.15f,.62f,a.y);
                divider=std::min(divider,mix(1.f,clamp(t),anticipation));
            }
            divider=std::min(divider,hit);
            continue;
        }
        // A diagonal slide can leave a soft jamb directly for the hard
        // lintel or the repair shop's west return. Ease *before* contact
        // there too. These pieces keep their original hard safety stops.
        if(nearStudioDoor&&!b.s&&b.owner==scene->shopID&&d.y<-.001f){
            bool lintel=fabsf(b.lo.z-1.17f)<.002f&&fabsf(b.lo.y+.268f)<.002f;
            bool corner=fabsf(b.lo.x-darkroom::outer)<.004f&&b.hi.y>-.27f;
            if(lintel||corner){
                float weight=smooth(.25f,.62f,p.y)*(1.f-smooth(3.7f,4.6f,p.y))
                            *(1.f-smooth(1.76f,2.23f,fabsf(p.x-darkroom::doorX)));
                float band=std::min(.32f,.103f+size*.31f);
                float pre=brushBox(a,d,b.lo-.034f,b.hi+.034f,band,hit);
                limit=std::min(limit,mix(hit,pre,weight));
                continue;
            }
        }
        // The shelf above the rear hatch is only eight centimetres thick.
        // When passing under it the eye is already height-limited. A ray
        // grazing the upper rear edge should not pull it ahead half a metre.
        const bool shelf=streetTime>=0.f&&atShop()&&!b.s&&b.owner==scene->shopID&&
            fabsf(b.hi.y+4.979f)<.002f&&fabsf(b.lo.z-.8435f)<.002f&&d.y<-.001f;
        if(shelf){
            V lo=b.lo-.034f,hi=b.hi+.034f;
            float start=(hi.y-a.y)/d.y,finish=(lo.y-a.y)/d.y;
            if(start>0.f&&start<1.f){
                V q=a+d*start,r=a+d*std::min(1.f,finish);
                V gap=simd_max(lo-simd_max(q,r),simd_min(q,r)-hi);
                float approach=1.f-smooth(.0f,.207f,std::max(gap.x,gap.z));
                divider=std::min(divider,mix(1.f,start,approach));
            }
            divider=std::min(divider,hit);
            continue;
        }
        if(west)divider=std::min(divider,hit);
        else{
            // The short edge of a return or a turned cabinet is easy to
            // miss by a few mm on the previous tick. Begin closing while
            // still clear. Leave the narrow lintels on their own solver.
            if(hit>0.f&&b.lo.z<aim.z+.038f&&b.hi.z>aim.z&&sodaSweep<=0.f){
                float band=std::min(.246f,.057f+.204f*size);
                hit=brushBox(a,d,b.lo-.034f,b.hi+.034f,band,hit);
            }
            limit=std::min(limit,hit);
        }
        if(west&&fabsf(d.x)>.001f){
            // Ease the eye in *before* it grazes the edge of a tooth mark.
            // The physical hit above is still authoritative. A smooth
            // distance band on the thin wall covers pans in both directions.
            V lo=b.lo-.034f,hi=b.hi+.034f;
            float start=((d.x>0?lo.x:hi.x)-a.x)/d.x;
            float finish=((d.x>0?hi.x:lo.x)-a.x)/d.x;
            if(start>.0f&&start<1.f&&finish>0.f){
                float end=std::min(1.f,finish);
                float h=1e3f;
                for(int i=0;i<3;i++){
                    V q=a+d*mix(start,end,i*.5f);
                    V e=simd_max(lo-q,q-hi);
                    h=std::min(h,std::max(e.y,e.z));
                }
                float width=std::min(.354f,.117f+.424f*size);
                float blend=(1.f-smooth(.0f,width,h))*smooth(.016f,.349f,start*len(d));
                divider=std::min(divider,mix(1.f,start,blend));
            }
        }
    }
    if(atShop()&&fabsf(p.y-sillY)<1.67f)for(int j=0;j<bars;j++)if(!yard.open(j))limit=std::min(limit,hitBox(aim,offset,v(barCenter(j)-.067f,sillY-.023f,0),v(barCenter(j)+.067f,sillY+.023f,.78f)));
    if(atShop()&&p.y<-.32f)for(auto& f:food)if(f.kind==CableDrum&&f.eaten<0){
        limit=std::min(limit,hitBox(aim,offset,f.p-v(.196,.196,0),f.p+v(.196,.196,.38)));
    }
    for(auto& b:baskets)if(b.hp&&size<1.45f)limit=std::min(limit,hitBox(aim,offset,b.base()-v(.53,.41,0),b.base()+v(.53,.41,.646)));
    if(!brokenShop()&&!big())for(int side:{-1,1}){
        M inverse=simd_inverse(hingePose(side,door));
        V c=-X*shutterWidth*side*.5f;
        V start=pt(inverse,aim),arm=vec(inverse,offset);
        V lo=c+v(-.267,-.061,.127),hi=c+v(.267,.061,2.76);
        limit=std::min(limit,brushBox(start,arm,lo,hi,std::min(.19f,.074f+.138f*size)));
        // During an X turn the arm sweeps across the open door edge in a
        // few frames. Look a tenth of a second ahead, never past the turn.
        if(quickTurn>0.f&&isBus()&&fabsf(p.y-.25f)<2.f){
            V travel=vec(inverse,xy(velocity));
            float speed=turnStep(1.f,quickTurn);
            float enter=smooth(.0f,.43f,pi-quickTurn);
            for(int i=1;i<=6;i++){
                float t=std::min(i/60.f,quickTurn/speed);
                float hit=hitBox(start+travel*t,vec(rz(-t*speed),arm),lo,hi);
                limit=std::min(limit,mix(1.f,hit,enter*(1-smooth(.0f,.117f,t))));
                if(t*speed>=quickTurn)break;
            }
        }else if(streetTime>=0&&isBus()&&p.y>.72f&&aim.y+offset.y<.82f&&fabsf(velocity.x)>.12f){
            // When zoomed out, the eye can still be inside the shop
            // as the bus moves sideways past an open shutter.
            V travel=vec(inverse,xy(velocity));
            for(int i=1;i<=18;i++){
                float t=i/90.f;
                float hit=hitBox(start+travel*t,arm,lo,hi);
                limit=std::min(limit,mix(hit,1.f,smooth(.0f,.21f,t)));
            }
        }
    }
    // Once the high window has led outside, the intact stool may be
    // shorter than the returning vehicle. Use its visual cutaway then.
    if(fall<0&&streetTime<0){
        float stool=1.f;
        for(int j=0;j<4;j++){
            V a=foot(j);
            stool=std::min(stool,brushBox(aim,offset,a-v(.043,.043,0),a+v(.043,.043,.31),.096f));
        }
        stool=std::min(stool,brushBox(aim,offset,stoolCenter()+v(-.293,-.168,.256),stoolCenter()+v(.293,.168,.347),.071f));
        // A leg can sweep completely across the sightline in three ticks
        // during the front-view orbit. Let the near mask clear that leg
        // while the arm eases in. Never relax a separate wall constraint.
        divider=std::min(divider,std::max(.58f,stool));
    }
    if(!isBus()&&fall>=0&&fall<1.76)limit=std::min(sodaStop,std::max(limit,.66f));
    // Once the player outgrows the road, the rigid collision solver fades
    // out. A much shorter, spring-limited rise still looks past a tree or
    // a wall at the jaw. Reuse the saved arm for both attack and release.
    float lookout=0.f,pressure=0.f;
    if(streetTime>=0.f&&afterBarrier()&&size>1.31f&&size<26.f&&p.y<quay+6.f&&
       !ropeRide()&&!ropeAir()&&!sky()){
        lookout=smooth(1.31f,2.18f,size)*(1.f-smooth(17.f,26.f,size))*
                (1.f-smooth(quay-9.f,quay+6.f,p.y))*(1.f-.58f*portrait)*
                (1.f-smooth(.114f,.59f,fabsf(viewPitch)))*smooth(.64f,.93f,zoom);
        if(relaxed)lookout*=.62f;
    }
    const bool solidTown=!big()||size<2.14f;
    const bool inspect=lookout>0.f&&dt>0.f;
    if(streetTime>=0&&(solidTown||inspect)){
        V tooth=inspect?mix(mouth(),grip.point,hand):aim;
        V sight=aim+offset-tooth;
        V back=inspect?unit(xy(offset)):O;
        if(inspect&&!relaxed&&gone(focusID)&&scene->sites[focusID].large()&&
           scene->sites[focusID].kind!=K::Workshop){
            // Keep a falling eave and its landing in frame beyond the
            // last bite. Do not pan back or follow individual loose pieces.
            float elapsed=time-town[focusID].eaten;
            pressure=.73f*smooth(.0f,.183f,elapsed)*(1.f-smooth(.46f,1.14f,elapsed));
        }
        for(int j:nearby){
            const auto& s=scene->sites[j];const auto& a=town[j];
            if(inspect&&pressure<1.f)
                pressure=std::max(pressure,coverAtJaw(*this,j,tooth,sight,back));
            if(!solidTown){
                if(pressure>=1.f)break;
                continue;
            }
            if(a.gone()||(!s.collision&&!fragmented(j)&&s.kind!=K::Workshop)||s.kind==K::Arch)continue;
            if(s.kind==K::Workshop&&(!big()||atShop()))continue;
            if(s.need()<size*.39f||s.half.z*2+1.f<aim.z-a.pos.z)continue;
            // CityDraw cuts away intervening leaves and solid pieces within
            // this radius. Resolve the eye separately below, not the arm.
            if(afterBarrier()&&lowGroveProp(j)){
                float r=scene->envelope[j].radius*1.93f+size*5.4f;
                if(len2(a.pos+Z*s.half.z-aim-offset)<r*r){
                    nearGrove=true;
                    continue;
                }
            }
            // One continuous band follows the orange-tree bounds,
            // also on an ordinary strafe or when releasing the front view.
            float canopy=(s.kind==K::OrangeTree||s.kind==K::Tree||s.kind==K::Banyan)&&afterBarrier()?
                size*mix(.32f,.69f,smooth(.0f,.13f,portraitMix)):0.f;
            if(fragmented(j)){
                M inv=simd_inverse(lotRoot(j));
                V ray=vec(inv,offset),start=pt(inv,aim);
                float border=size*.027f/std::max(.001f,s.scale);
                float fringe=canopy>0.f?.66f*canopy/std::max(.001f,s.scale):0.f;
                const auto& pieces=cutPattern(j);
                for(int k=0;k<pieces.groups;k++){
                    const auto& part=pieces.fragments[k];if(part.bit&a.removed)continue;
                    float t=hitBox(start,ray,part.bounds.l-border,part.bounds.h+border);
                    // Ease out chair fragments inside the car footprint.
                    // Keep real hits farther along the camera arm.
                    if(s.kind==K::Chair&&afterBarrier()&&s.base.y>17.f&&s.base.y<21.f)
                        t=mix(1.f,t,smooth(.31f,.57f,t*len(offset)/size));
                    if(t>.001f){
                        if(fringe>0.f)t=brushBox(start,ray,part.bounds.l-border,part.bounds.h+border,fringe,t);
                        limit=std::min(limit,t);
                    }
                }
                continue;
            }
            // These street props already receive near-camera cutaways in
            // drawDistricts. A grazing hit on their physics boxes must not
            // collapse the whole camera arm. Broken surfaces use real pieces.
            bool street=s.base.y>.6f&&s.base.y<17.1f&&fabsf(s.base.x)<6.f&&
               (s.kind==K::Tree||s.kind==K::Pole||s.kind==K::Pot||s.kind==K::Box||
                s.kind==K::Bike||s.kind==K::Fence);
            bool junction=afterBarrier()&&s.base.y>14.f&&s.base.y<24.f&&fabsf(s.base.x)<10.f&&
                (s.kind==K::Roof||s.kind==K::Lamp||s.kind==K::Sign);
            if((street||junction)&&len(a.pos+Z*s.half.z-aim-offset)<scene->envelope[j].radius*1.93f+size*5.4f)continue;
            M inv=rz(a.yaw)*trans(-a.pos);
            V point=pt(inv,aim)-Z*s.half.z;
            V ray=vec(inv,offset);
            V h=s.half+size*.047f;
            float hit=hitBox(point,ray,-h,h);
            if(hit>.001f){
                if(canopy>0.f)hit=brushBox(point,ray,-h,h,canopy,hit);
                limit=std::min(limit,hit);
            }
        }
    }
    if(big())limit=mix(limit,1.f,smooth(1.08f,2.14f,size));
    // Ease over the shared divider instead of collapsing the orbit as
    // soon as a yaw change brings the corner of the lintel into view.
    // All other blockers retain their hard safety distance.
    float desired=std::min(limit,divider);
    // A zero time step reconstructs the saved view without advancing a spring.
    if(dt>0.f){
        float speed=6.f*response;
        float soft=1.f-.174f*lookout*pressure;
        // Never speed through a divider or slow down a hard safety stop.
        float arm=divider<cameraDistance?std::max(divider,cameraDistance-2.57f*dt):
                  approach(cameraDistance,desired,speed,dt);
        if(soft<1.f)arm=std::min(arm,approach(cameraDistance,soft,speed*(soft<cameraDistance?1.63f:1.f),dt));
        cameraDistance=std::min(limit,arm);
    }
    float close=1-smooth(.117,.83,cameraDistance);
    float pull=clamp(cameraDistance-.012,.022f,1.f);
    V target=aim+offset*std::min(pull,sodaStop);
    float clearing=lookout*smooth(.0f,.174f,1.f-cameraDistance);
    target.z+=.427f*size*clearing;
    float minDist=size*mix(1.34f,1.65f,car)*(1+.12f*close);
    // Retain framing by lifting along the wall instead of putting the lens inside a bus.
    float horizontal=len(xy(target-aim));
    float lift=std::sqrt(std::max(0.f,minDist*minDist-horizontal*horizontal));
    float beforeLift=target.z;
    target.z=std::max(target.z+close*size*.47f,aim.z+lift*close);
    // The roof-clearance lift happens *after* the wall cast. Keep it
    // from pushing an already-shortened lens back into the door header.
    if(sodaSweep>0.f&&target.z>beforeLift)target.z=std::max(beforeLift,underShutters(target));
    // A returning marble can cross a low eye at up to 6.48 m/s. Leave
    // a little room over its whole run rather than chasing individual
    // bounces. Respect a deliberate low look or a front portrait.
    if(sodaSweep>0.f&&target.z<2.f*fizz::ballR+.043f){
        float railGap=std::min({target.x-fizz::outside,fizz::farWall-target.x,
                                target.y-fizz::rear,fizz::window-target.y});
        float bed=sodaSweep*smooth(-.33f,.104f,railGap)*(1.f-portrait)*
                  (1.f-smooth(.045f,.31f,fabsf(viewPitch)))*smooth(.61f,.89f,zoom);
        float clearance=std::min(2.f*fizz::ballR+.043f,aim.z+horizontal*.66f);
        target.z+=bed*clamp(clearance-target.z,0.f,.072f);
    }
    // Only lift the lens when the eye itself nears the crown. Use the
    // final shortened position and the real surviving pieces for clearance.
    if(nearGrove){
        float height=target.z;
        for(int j:nearby){
            const auto& s=scene->sites[j];
            if(gone(j)||!lowGroveProp(j))continue;
            float top=town[j].pos.z+2.32f*s.half.z;
            if(top<=target.z)continue;
            // Leaf tips extend past the box on the downhill side.
            float fade=smooth(.18f,1.31f,closeness(j,target));
            height=std::max(height,mix(target.z,top,1.f-fade));
        }
        // Match the distance relaxation as a large form outgrows the row.
        target.z=mix(target.z,height,1.f-smooth(1.37f,2.14f,size));
    }
    float bodyClearance=size*.46f;
    // Descend toward the 9.6 m channel before either end of the
    // sightline reaches the bridge deck.
    if(inWater()&&!gone(scene->archID)&&size<30.f){
        constexpr float channelHeight=7.81f;
        float channel=(1.f-smooth(26.5f,30.f,size))*(1.f-smooth(6.f,9.0f,aim.z-waterZ));
        // While the hull is still mid-channel a long arm can sweep through
        // an end pier on a turn. Ease the last few metres of reach inside
        // the span instead of lifting the lens through the deck and back.
        // The eye retracts along the player's bearing. A close frontal view,
        // either bank and the normal straight crossing use the original arm.
        float spanY=scene->sites[scene->archID].base.y;
        float overhang=fabsf(target.y-spanY)-37.25f;
        if(overhang>0.f&&channel>0.f&&fabsf(target.x-bridgeX)<32.f&&horizontal>1.31f*size){
            float mid=1.f-smooth(24.f,41.f,fabsf(p.y-spanY));
            float pier=1.f-smooth(6.8f,32.f,fabsf(target.x-bridgeX));
            float reach=smooth(1.31f*size,1.88f*size,horizontal);
            // Approach a 42.1 m half-span with zero slope at first contact.
            float trim=overhang*overhang/(overhang+4.85f);
            float amount=std::min(.18f,trim/std::max(1.f,fabsf(target.y-aim.y)));
            amount*=mid*pier*reach*channel*(1.f-portrait);
            target=mix(target,aim,amount);
            horizontal*=1.f-amount;
        }
        float x1=aim.x-bridgeX,x2=target.x-bridgeX;
        float d=x1*x2<=0?0:std::min(fabsf(x1),fabsf(x2));
        float enter=1-smooth(9,43,d);
        float safe=smooth(92,106,std::min(p.y,target.y))*(1-smooth(192,207,std::max(p.y,target.y)));
        float below=enter*safe*channel;
        if(below>0.f){
            target.z=mix(target.z,std::min(target.z,waterZ+channelHeight),below);
            aim.z=mix(aim.z,waterZ+size*.071f,below);
            // The open-water floor overtakes the deck underside at 21 m.
            // Let it descend with the eye, but keep it on a steep close
            // orbit where the lens could otherwise enter the hull.
            float clear=smooth(.67f*size,.88f*size,horizontal);
            bodyClearance=mix(bodyClearance,std::min(bodyClearance,channelHeight),clear*below);
        }
    }
    framing::overSill(*this,aim,target);
    float freeHeight=target.z;
    if(!onGallery()&&!big()&&!gone(scene->benchID)&&target.y<-.15&&p.y<-.18&&fabsf(target.x+.037f)<.87f&&fabsf(target.y+3.482f)<.685f)
        target.z=std::min(target.z,.828f);
    if(!onGallery()&&atShop()&&!big()){
        // Duck smoothly under the workbench and the low lintel on both trips through the hatch.
        // The full duck covers the entire .87 m hard cap, including its seam.
        float under=(1-smooth(.87,1.121,fabsf(target.x+.037f)))*(1-smooth(.702,1.188,fabsf(target.y+3.482f)));
        if(!gone(scene->benchID))target.z=mix(target.z,std::min(target.z,.562f),under);
        float passage=(1-smooth(.419,1.04,fabsf(target.y+5.297f)))*(1-smooth(.54,.764,fabsf(target.x)));
        float cross=(1-smooth(.42,1.21,fabsf(p.y+5.365f)))*(1-smooth(.53,1.08,fabsf(p.x)));
        float restricted=std::max(passage,cross);
        if(restricted>0){
            float height=.494f+.047f*clamp(p.z/.319f);
            target.z=mix(target.z,std::min(target.z,height),restricted);
            aim.z=mix(aim.z,std::min(aim.z,.338f),restricted);
        }
    }
    // Apply the cap relative to the falling player until contact.
    if(dropping())target.z=mix(freeHeight,std::min(freeHeight,target.z+p.z),floorFrame);
    target.z=std::max(target.z,ground(target.y)+.066f);
    if(!big()&&target.y<0&&fabsf(target.x)<2.79f)target.z=std::min(target.z,2.72f);
    if(big())target.z=std::max(target.z,ground(target.y)+bodyClearance);
    else if(streetTime>=0.f&&size>1.107f&&target.y>0.f){
        // Meet the large body's ground clearance in advance on a low pan.
        float rise=smooth(1.107f,1.37f,size)*smooth(.0f,.36f,target.y);
        target.z=std::max(target.z,ground(target.y)+mix(.066f,size*.46f,rise));
    }
    bool tvDrop=body==Body::Telly&&!isBus()&&!relaxed&&movie.hits==3&&movie.all()&&
        ((movie.upstairs&&movie.broken<0)||dropping());
    float beforeGalleryLift=target.z,beforeGalleryAim=aim.z;
    screenCamera(aim,target);
    float galleryLift=target.z-beforeGalleryLift,liftMix=1.f;
    // A tiny pan can interrupt the overhead shot in one tick. Release
    // only the height already on screen, relative to the falling player.
    // Don't acquire a new lift during a pan, or carry one through a wall
    // correction, an F reset, an intentional tilt or a change of lens.
    if(tvDrop&&dt>0.f&&manualLook>2.31f&&galleryLift==0.f&&
       portraitMix<.02f&&close<.01f&&fabsf(viewPitch)<.072f){
        bool down=dropping();
        float fallAge=time-movie.dropped;
        float headroom=down?.281f:std::min(.154f,2.771f-target.z);
        if(down)headroom*=1.f-smooth(.271f,.476f,fallAge);
        else if(!cinema::fragile(p))headroom=0.f;
        float carry=camera.eye.z+(std::min(.0f,jumpSpeed)-3.45f)*dt-target.z;
        if(carry>0.f&&headroom>0.f){
            float pan=1.f-smooth(.033f,.119f,len(xy(camera.eye-target)));
            float level=1.f-smooth(.004f,.072f,fabsf(viewPitch));
            galleryLift=std::min(carry,headroom)*pan*level;
            float blend=down?smooth(.0f,.151f,fallAge):.0f;
            target.z+=galleryLift;
            aim.z-=galleryLift*mix(.058f/.154f,.077f/.281f,blend);
        }
    }
    // When free look expires mid-fall, resume the authored lift relative to
    // the descent. Limit only the added lift, never the underlying collision
    // solution or the player's look. Preserve the matching aim adjustment.
    if(tvDrop&&dt>0.f&&galleryLift>0.f&&aim.z<beforeGalleryAim&&
       (dropping()||beforeGalleryLift>=cinema::deck+.102f)){
        float ceiling=camera.eye.z+(std::min(0.f,jumpSpeed)+1.8f)*dt;
        if(target.z>ceiling){
            liftMix=clamp((ceiling-beforeGalleryLift)/galleryLift);
            aim.z=mix(beforeGalleryAim,aim.z,liftMix);
            target.z=std::max(beforeGalleryLift,ceiling);
        }
    }
    // A jolt that reads well on a long arm can cover the entire broken
    // edge on a short one. Keep the held tooth and the wall relatively still.
    float jolts=shake*impact*impact*size*.017f*(1.f-.59f*close)*(1.f-.48f*hand);
    camera.aspect=aspect;
    camera.eye=target+across(lookYaw)*jolts*sinf(time*107)+Z*jolts*cosf(time*93);
    camera.nearZ=.0065f*factor*std::max(1.f,size*2.25f);
    // Open the distant shoreline over the second half of the channel.
    // Keep the entire bay range at the boundary in both directions.
    float horizon=715.f;
    if(p.y>154.f)horizon=mix(715.f,1297.f,smooth(154.f,harborEdge,p.y));
    camera.farZ=std::max(horizon,380.f+size*8.24f);
    camera.tangent=(mix(.566,.509,awake)+.025*threshold+.032*transition+close*.154f);
    if(!relaxed)camera.tangent+=.025f*clamp(len(velocity)*.41f)+shake*bump*.027f;
    if(atShop()&&p.y< -3.2f){
        camera.tangent+=.076f*(1.f-smooth(-4.46,-3.25,p.y))*(1.f-sodaWing);
        camera.tangent+=.068f*(1.f-smooth(.45,1.41,fabsf(p.y+5.421f)))*(1.f-sodaWing);
    }
    if(nest>0)camera.tangent=std::max(.472f,camera.tangent-.036f*nest+.061f*cabinetView);
    camera.tangent+=.049f*wideStreet;
    if(!relaxed){
        camera.tangent+=turnOut*.045f+sunRun*.012f;
        if(chute.cast>=0&&time-chute.cast<1.6f)camera.tangent+=.071f*smooth(.0f,.229f,time-chute.cast)*(1-smooth(.442f,1.594f,time-chute.cast));
        if(dropping())camera.tangent+=.055f*smooth(.0f,.193f,time-movie.dropped)*(1-smooth(.298f,.461f,time-movie.dropped));
    }
    // At close zoom, use the headroom above the
    // bus to keep the ground contact and wheels on screen.
    camera.tangent+=studioView*.041f+marbleView*.041f+.025f*hand+.017f*voyage+.066f*clearing;
    float frame=mix(.421f,.356f,awake)-.205f*reveal-.124f*shop-.069f*chase;
    frame=mix(frame,.382f,cabinetView)+.061f*uphill;
    frame-=.083f*std::max(hand,rightBank);
    // Keep the little bus at the bottom of the opening as the boards give
    // way. Use the actual camera lift and look direction, never a timer reset
    // by a one-pixel drag. Leave bearing, zoom and steering axes alone.
    if(tvDrop){
        float t=time-movie.cracked;
        float settle=smooth(.057f,.316f,t)*(1.f-smooth(.344f,.736f,t));
        V stool=xy(stoolCenter()-p);
        float ahead=smooth(.082f,.343f,dotp(stool,heading(lookYaw)))*(1.f-smooth(.177f,.412f,len2(stool)));
        float level=1.f-smooth(.052f,.371f,fabsf(viewPitch));
        float room=1.f-liftMix*smooth(0.f,.154f,galleryLift);
        frame-=.19f*settle*ahead*level*room*(1.f-portrait)*(1.f-smooth(0.f,.095f,fall));
    }
    if(market>0.f&&zoom<.96f){
        float closeZoom=1.f-smooth(.66f,.96f,zoom);
        frame-=(.25f+.162f*reveal+.21f*shop)*closeZoom*market*(1.f-portrait*portrait);
    }
    float space=camera.tangent*frame*(1-.83f*close)*(1-.85f*portrait);
    if(close>0.f&&streetTime<0.f&&!isBus()&&!onGallery()&&!dropping()&&fall<.24f){
        // Against a wall the arm tilts nearly vertical. Keep a strip of
        // ground in front of the jaw, without pushing the eye through wood.
        float room=smooth(backWall,backWall+.54f,p.y)*(1.f-smooth(-1.32f,-.82f,p.y))
                  *(1.f-smooth(2.45f,shopHalf,fabsf(p.x)));
        float low=1.f-smooth(.035f,.203f,p.z);
        float level=1.f-smooth(.07f,.47f,fabsf(viewPitch));
        space+=camera.tangent*.171f*room*low*level*close*close*(1.f-portrait)*(1.f-smooth(.0f,.24f,fall));
    }
    if(close>0.f&&marbleView>0.f){
        // With the bumper against a wall, the old workshop allowance
        // has already faded to zero. Keep a strip of lane beyond the
        // roof on the steep part of this orbit, without moving the eye.
        float east=smooth(fizz::inside,fizz::outside+.31f,p.x);
        float steep=smooth(.0f,.44f*size,target.z-aim.z-.94f*horizontal);
        float low=1.f-smooth(.055f,.24f,p.z);
        space+=camera.tangent*.202f*close*close*marbleView*east*steep*low;
    }
    float pitch=atan2f(aim.z-target.z,len(xy(aim-target)))+atanf(space);
    // When a gallery wall displaces the eye, preserve the avatar's bearing.
    V sight=xy(aim-target);
    float azimuth=onGallery()&&len2(sight)>.000016f?atan2f(sight.x,sight.y):lookYaw;
    // Centre the cutting edge on narrow screens without rotating the controls.
    camera.angle(azimuth+.289f*sillFrame+nearTurn,pitch);
}
}
