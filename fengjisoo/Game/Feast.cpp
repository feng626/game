#include "Play.hpp"
#include "BitePath.hpp"
#include "ShopFlakes.hpp"
#include "MarketGuide.hpp"
namespace alley {
void Game::burst(V pos,K kind,float k,int count){
    int slot=int(goods(kind).material);
    float q=clamp(k,.16f,41.f);
    count=std::min(count,230-(int)debris.size());
    for(int i=0;i<count;i++){
        Broken b;
        b.p=pos+rng.box(.195,.14,.098)*q;
        b.speed=unit(rng.box(1,1,.56f)+Z*.44f-heading(yaw)*.185f)*rng.rnd(.74f,3.66f)*sqrtf(q);
        b.speed.z+=.73f*sqrtf(q);
        b.size=rng.rnd(.52f,1.37f)*q;
        b.spin=rng.box(13,13,13)/sqrtf(clamp(q,.66f,5.f));
        b.type=Effect(EffectTotal+slot);
        b.ttl=rng.rnd(.32f,1.23f)*(1+.51f*smooth(1,19,k));
        // A handful of recognisable cross sections survive the cloud of crumbs.
        // Reuse the particle budget and keep the gameplay RNG stream untouched.
        if(i%3==0&&debris.size()<197){
            if(kind==K::OrangeTree)b.mesh=i%2?scene->leafSwirl:scene->citrusSlice;
            else if(kind==K::Mandarin||kind==K::Cart)b.mesh=scene->citrusSlice;
            else if(kind==K::TeaRow||kind==K::Tree||kind==K::Banyan)b.mesh=i%2?scene->leafSwirl:scene->plankEnd;
            else if(kind==K::Home||kind==K::Manor||kind==K::Roof||kind==K::Workshop||kind==K::Tower)
                b.mesh=i%2?scene->roofChip:scene->plankEnd;
            else if(slot==int(Break::Timber))b.mesh=scene->plankEnd;
            if(b.mesh>=0){
                b.gravity=9.81f*(1.f+.101f*q);
                b.size=clamp(b.size*.661f,.32f,6.18f);
                b.rest=b.size*(b.mesh==scene->citrusSlice?.041f:.027f)+.013f;
                b.ttl+=1.417f+.052f*q;
                if(b.mesh==scene->leafSwirl){b.gravity*=.47f;b.speed.z*=.58f;}
            }
        }
        b.coating=kind;
        shavings::launch(b,kind,i,q);
        debris.push_back(b);
    }
}
void Game::strike(int j,int force,bool secondary,bool jaw,const V* localHit){
    auto& a=town[j];const auto& s=scene->sites[j];
    if(a.gone())return;
    K k=s.kind;
    auto& loot=goods(k);
    a.was=shiftAt(j);
    const bool untouched=a.hp==loot.hp&&!a.removed;
    a.hp=std::max(0,a.hp-force);
    if(k==K::Ferris&&!a.removed)brakeWheel(j,time);
    if(ride.site==j)ride.tap=time;
    // Fixed rides use the saved hit clock for the brake, and a transient
    // tap clock for subsequent shakes. The damage word is unchanged.
    if(ride.site!=j||!a.removed)a.hit=time;
    float volume=clamp(s.need()/std::max(size,.25f),.22f,1);
    float pitch=clamp(1.12f-.23f*logf(.33f+s.need()),.55f,1.26f);
    V target=nearestEdge(j,p);
    target.z=std::max(a.pos.z,p.z)+std::min(size*.232f,s.half.z*.93f);
    if(scene->patterns[j].full&&k!=K::Workshop&&k!=K::Arch){
        // Aim at the contact patch on the actual surviving object. Pressing the
        // side of a plank, jumping and striking above it are different cuts.
        V jaw=mouth();
        jaw.z=clamp(jaw.z,p.z+.093f*size,p.z+.659f*size);
        target=nearestPiece(j,mix(target,jaw,.612f));
    }
    if(!secondary&&s.need()>.32f*size&&k!=K::Arch&&k!=K::Workshop)
        target=skinContact(j,mix(target,mouth(),.246f));
    if(localHit)target=*localHit;
    for(auto& m:marks)if(m.lot==j)m={};
    const uint32_t previous=a.removed;
    const auto firstLoose=rubble.size();
    cutAt(j,target,secondary);
    if(previous!=a.removed)undermine(j,previous,target,secondary);
    bool metal=loot.material==Break::Steel,wood=loot.material==Break::Timber;
    float scaleOfHit=std::min(s.need(),size);
    if(!a.hp&&!secondary&&s.need()>1.392f)intake.until=time+.326f+.324f*smooth(1.42f,12.f,s.need());
    if(!secondary||loot.form!=Body::Case){
        if(!secondary){
            lastBite=target;
            focusID=j;focusTime=1.21f;
            impact=a.hp?.47f:.65f;
        }
        const float pan=clamp(dotp(xy(target-p),camera.right)/std::max(.26f,size),-.82f,.82f);
        const float accent=(secondary?.31f:.78f)*(.68f+.32f*volume);
        const float note=pitch*(.958f+.021f*((swallowed+j+a.hp)%5));
        bool finish=!a.hp;
        if(finish&&k>=K::Buoy&&k<K::Arch)emit(Sound::Splash,.77f,clamp(note*1.34f,.68f,1.21f),pan);
        else if(finish&&(s.large()||k==K::Arch||loot.material==Break::Stone)){
            Sound slam=k==K::Home||k==K::Roof?Sound::Split:k==K::Manor&&(j%2==1)?Sound::Collapse:Sound::Rubble;
            emit(slam,accent*(k==K::Tower?1.07f:.94f),note*(1.117f+.081f*(j%4)),pan);
        }
        else if(windup(k))emit(Sound::Clack,accent*.8f,note,pan);
        else if(metal)emit((finish||a.hp%3==2)?Sound::Dent:Sound::Metal,accent*(finish?.91f:.54f),note,pan);
        else if(wood)emit(finish?(loot.hp>=3?Sound::Crate:Sound::Split):(a.hp%2?Sound::SnapDry:Sound::Wood),accent*(finish?.94f:.73f),note,pan);
        else if(loot.material==Break::Clay)emit(Sound::China,accent,note,pan);
        else if(loot.material==Break::Juicy)emit(j%3?Sound::Crunch:Sound::Fruit,accent,note,pan);
        else if(loot.material==Break::Foliage)emit(finish?Sound::Split:Sound::SnapDry,accent,note,pan);
        else if(finish&&loot.hp>=3)emit(Sound::Collapse,accent*.86f,note,pan);
        else emit(Sound::Drop,accent*.67f,note,pan);
        // Crack the surface immediately. Save one much closer, quieter
        // sound for when the teeth meet, even in a multi-object bite.
        // Blasts and collateral damage don't operate the player's jaw.
        if(jaw&&!secondary){
            if((k<K::Buoy||garden(k))&&s.need()>.20f*size)
                breakSurface(target,loot.material,scaleOfHit*(finish?1.f:.79f));
            // An enamel fitting on a timber crate should give the jaw the
            // same hard stop as the shards we actually see at the bite.
            Break skin=loot.material;
            if(sprays[0].born==time&&len2(sprays[0].origin-target)<1.e-8f)skin=sprays[0].material;
            biteRun::site(*this,j,target,skin,untouched,firstLoose);
            float load=.24f+.76f*smooth(.19f,.96f,volume);
            feeling.contact(target,time,body,BiteFeel::from(skin),load,
                            dotp(target-p,across(yaw))/(.24f*size),!finish,finish);
            bool heavy=finish&&loot.hp>=5&&(!has(loot.form)||loot.hp>=10);
            Sound close=heavy?Sound::Gulp:metal||loot.material==Break::Clay?Sound::Clack:
                wood?(finish||!(a.hp&1)?Sound::SnapDry:Sound::Wood):
                loot.material==Break::Juicy?(j%3?Sound::Fruit:Sound::Crunch):
                finish?Sound::Eat:Sound::Click2;
            float heft=heavy?.397f:(finish?.32f:.229f)*(.61f+.39f*volume);
            prepareCrunch({close,heft,note*(heavy?1.19f:finish?.886f:1.123f),pan*.41f},false);
        }
    }
    if(!secondary||debris.size()<=148)
        burst(target,k,scaleOfHit,secondary?4:a.hp?12:20+std::min(19,loot.hp*2));
    if(a.hp>0){
        if(!secondary&&chain>0)chainTTL=std::max(chainTTL,1.07f);
        return;
    }
    if(k==K::Melon){
        M fruit=lotRoot(j)*trans(Z*.191f)*scale(v(.191f,.225f,.191f))*rx(-pi*.5f);
        peel(j+1,true,fruit);
        float r=len(vec(fruit,X));
        if(jaw&&!secondary&&r>.043f*size)
            feeling.squeeze(pt(fruit),r,mouth(),-heading(yaw),O,time,true);
    }else if(k==K::Mandarin){
        V dimensions=propSize(Body::Mandarin);
        float r=dimensions.z*s.scale*.437f;
        float turn=-dotp(xy(a.pos-s.base),heading(s.yaw))/r;
        M fruit=lotRoot(j)*scale(dimensions)*trans(Z*.437f)*rx(turn)*scale(v(.474f,.481f,.431f));
        peel(j+1,false,fruit);
        float radius=len(vec(fruit,X));
        if(jaw&&!secondary&&radius>.043f*size)
            feeling.squeeze(pt(fruit),radius,mouth(),-heading(yaw),O,time,false);
    }
    if(k==K::Pot||k==K::Flask)potsherds.crack(*this,j,target,secondary);
    a.eaten=time;
    destroyed.push_back(j);
    caught[int(k)]++;townCount++;swallowed++;countBite();
    collected.set(int(k));
    // Larger prey matter more. Even the smallest metal scraps still add a little to the body.
    float rel=clamp(s.need()/std::max(lengthGoal(),.25f));
    float small=loot.nutrition*(.49f+.51f*volume);
    float retained=clamp(.70f*rel*rel+.27f*rel,.007f,.87f);
    float large=loot.nutrition*retained*(secondary?.63f:1.f);
    float gain=mix(small,large,smooth(.93f,3.8f,lengthGoal()));
    if(k==K::Bus||k==K::Workshop||k==K::Clock||k==K::Liner||k==K::Arch||(!has(loot.form)&&loot.form!=Body::Case&&k>=K::Launch))gain=loot.nutrition;
    // Bulk mobs fill the gaps between landmarks. Reserve the last growth spurt for the clouds.
    if(win>=0&&k!=K::Ferris&&k!=K::Seaplane&&k!=K::Palace&&k!=K::SkyWhale){
        float bulk=smooth(38,74,lengthGoal());
        gain*=mix(.92f,secondary?.196f:.367f,bulk)*mix(1.f,.237f,smooth(86,111,lengthGoal()));
    }
    if(!windup(k)||isBus())bonus+=gain;
    if(s.large()||k==K::Pavilion||k==K::Clock||k==K::Lighthouse)buildingCount++;
    if(largest<0||scene->sites[largest].need()<s.need())largest=j;
    growth=1;
    if(!secondary||loot.form!=Body::Case)pickup=loot.name;
    if(!secondary){
        spray(target,Z,Glint,11,1.38);
        if(!jaw){
            if(loot.hp>=5&&(!has(loot.form)||loot.hp>=10))emit(Sound::Gulp,.38f,pitch*1.22f);
            else if((townCount%3)==1||(!has(loot.form)&&!windup(k)))emit(Sound::Eat,.39f,pitch);
        }
    }
    if(k==K::Fence&&firstGate<0){
        firstGate=time;notify("石栏碎了，沿着车站往下走",2.7f);bump=.63f;
    }
    if(k==K::Workshop){
        // All objects in the workshop occupy the very same space even during the return trip.
        // Swallowing the shell carries the loose items into the inventory rather than stranding them.
        for(int n=0;n<int(town.size());n++){
            auto& o=scene->sites[n];
            if(n!=j&&!gone(n)&&o.base.y<0&&o.base.y>backWall&&fabsf(o.base.x)<2.53&&o.group>=0)strike(n,24,true);
        }
        for(auto& f:food)if(f.eaten<0&&f.p.y<0&&f.p.y>yardEnd-.25f&&
            (fabsf(f.p.x)<shopHalf+.35f||(soda.lifted>=0&&f.p.x>0&&f.p.x<fizz::farWall&&f.kind==Cap))){
            f.eaten=0;swallowed++;countBite();points++;
            if(f.kind==Key){keys++;if(keys>=3)prize=time;}
        }
        if(!has(Body::Toy)){
            unlocked.set(int(Body::Toy));countBite();swallowed++;
            recipe=int(Body::Toy);recipeTime=time;
        }
        pickup=loot.name;
    }
    if(loot.form!=Body::Case&&!has(loot.form)){
        if(garden(k)&&automatic&&!sky()&&(!secondary||k==K::Peafowl||k==K::BucketWheel)&&size<9.4f&&(time-morphed>.94f||k==K::Peafowl||k==K::BucketWheel))selectBody(loot.form,true);
        else if(windup(k)&&!big()&&!secondary&&automatic)selectBody(loot.form,true);
        else if(secondary&&k==K::Fan&&brokenShop())unlocked.set(int(loot.form));
        else if(automatic&&(!sky()||flightForm(loot.form))&&(!s.trophy()||featured(loot.form)||(!secondary&&!sky()&&time-morphed>2.83f)))selectBody(loot.form,true);
        else{unlocked.set(int(loot.form));recipe=int(loot.form);recipeTime=time;}
    }
    discover();
    if(garden(k))water(j);
    if(!returnRun&&k==K::Bus)notify(market::returnHint,3.3);
    if(returnRun&&(k==K::Ferris||k==K::Arch||k==K::Workshop)){
        emit(Sound::Steam,.81f,k==K::Arch?.842f:.936f);
        charge=1;flashTime=.26f;
        notify(k==K::Ferris?"摩天轮到手，顺风回江峡":k==K::Arch?"大桥开了，冲上岸去！":"修理铺，最后一口！",2.36f);
    }
    if(!returnRun&&k==K::Workshop){
        if(projectorShop())notify("后窗亮了！按 B 用车顶的放映机定住前方车船",3.65f);
        else if(body==Body::Workshop&&(has(Body::WindMouse)||has(Body::LionTrain)||route07.count()==3))
            notify("修理铺长脚了！看，后窗下的小车也跟来了",3.65f);
        else notify(body==Body::Workshop?"修理铺长脚了！现在可以吃掉整栋楼":"解锁长脚修理铺，按 G 可以变身",3.65f);
    }
    if(k==K::Clock)notify("钟响了，开到江里找小火轮",3.42);
}
bool Game::eatTown(bool pound,bool pressed){
    float reach=size*power(body).reach*(1.f+.139f*hotBite())*(pound?(body==Body::Melon||body==Body::Popsicle?1.62f:1.06f):mix(.764f,.588f,smooth(2,9,size)))+.051f;
    int best=-1,blocked=-1;
    int landingGoal=returnRun?sailTarget():-1;
    float score=1e5f,miss=1e5f;
    V d=heading(yaw);
    bool aim=pressed&&!pound&&!walkingBite&&body!=Body::Fan;
    V teeth=mouth(),lipHit=O;
    bool atLips=false;
    for(int j:nearby){
        const Site& s=scene->sites[j];const auto& o=town[j];
        if(windup(s.kind)&&!brokenShop())continue;
        if(s.kind==K::Peafowl&&!has(Body::BucketWheel))continue;
        if(o.gone()||fabsf(o.pos.z-p.z)>size*1.19f+.46f)
            if(o.gone()||p.z<o.pos.z||p.z>o.pos.z+s.half.z*2+size*.57f)continue;
        if(s.kind==K::Workshop&&!has(Body::Coach))continue;
        if(s.kind==K::Fan&&size<.62&&atShop())continue;
        auto area=scene->envelope[j];
        float bound=reach+(o.removed?1.48f*area.radius:area.planar);
        if(s.kind!=K::Workshop&&len2(xy(o.pos-p))>bound*bound)continue;
        V edge=nearestEdge(j,p);
        bool lip=false;
        // After the centre of a hull is gone, the stern under the back
        // bumper can be closer to the player than the bow in the mouth.
        // Permit a second candidate at the teeth, only over a real gap
        // and inside the same forward sweep used for detached fragments.
        if(!pound&&o.removed&&s.moving()&&fragmented(j)&&dotp(edge-p,d)<-.057f*size&&
           len2(xy(o.pos-p))<size*size*.36f){
            V next=nearestPiece(j,teeth);
            if(len2(xy(next-teeth))<.079f*size*size){
                V hit=skinContact(j,next);
                V gap=xy(hit-p);
                if(dotp(gap,d)>.79f*len(gap)&&len2(xy(hit-teeth))<.079f*size*size&&
                   fabsf(hit.z-teeth.z)<.39f*size){
                    edge=hit;lip=true;
                }
            }
        }
        V delta=xy(edge-p);
        float dist=len(delta);
        if(dist>(lip?std::max(reach,.728f*size*power(body).reach):reach)||!bitepath::clear(*this,j,edge))continue;
        float facing=dotp(unit(delta),d);
        // At contact the closest point may be under the jaw. Use the actual
        // direction of travel for that tiny overlap only. A new deliberate
        // tap cannot lock back on to yesterday's hole behind the bumper.
        const float ahead=dotp(delta,d);
        float assistance=aim?aimHelp:chainHelp;
        if(!pound&&assistance<1.f&&dist>size*.103f&&facing<.61f-1.61f*assistance)continue;
        float lateral=fabsf(dotp(delta,across(yaw)));
        float coast=clamp(dotp(velocity,d)*.041f,0.f,.147f*size);
        if(!pound&&dist>size*.072f){
            if(pressed&&!walkingBite&&ahead<-.057f*size-coast)continue;
            if(ahead<-.136f*size&&facing<-.23f&&s.need()>size*.31f)continue;
        }
        float cost=dist*(1.20f-.48f*facing);
        if(!pound){
            float edge=clamp((lateral-.21f*size)/(.36f*size+.01f));
            cost*=1.f+.74f*edge;
        }
        if(aim){
            // With a tap the incisor wins over a closer corner beside a
            // rear wheel. Keep the old maximum range and obstruction gate.
            float miss=std::max(.0f,lateral-.16f*size);
            float reachLip=len(xy(edge-teeth));
            cost=.78f*cost+.22f*reachLip+.51f*miss;
            // A wall about to stop our centreline takes the bite before
            // the small, drive-through props already underneath the hull.
            // Fade this at glancing angles. Keep explicit goals stronger.
            if(s.large()&&s.collision&&ahead>0.f){
                float front=1.f-smooth(.055f,.18f,lateral/size);
                float stops=1.f-smooth(.052f,.161f,(dist-radius()-coast)/size);
                cost*=1.f-.66f*front*stops;
            }
        }
        if(s.kind==K::Bus||s.kind==K::Clock||s.kind==K::Liner||s.kind==K::Workshop||s.kind>=K::Ferris)cost*=.36f;
        if(j==manualGoal)cost*=.076f;
        if(j==landingGoal&&facing>-.068f)cost*=.019f;
        if(o.hp<goods(s.kind).hp){
            float sticky=pound?.14f:mix(1.18f,.14f,smooth(-.09f,.63f,facing));
            if(aim)sticky=mix(sticky,1.f,smooth(.203f,.471f,lateral/size));
            if(assistance!=1.f)sticky=mix(1.f,sticky,clamp(assistance))+std::max(.0f,assistance-1.f)*std::min(.0f,sticky-1.f)*.23f;
            cost*=sticky;
        }
        if(!available(j)){
            if(cost<miss){blocked=j;miss=cost;}continue;
        }
        if(!big()&&s.kind!=K::Fence&&s.base.y<0&&p.y>-1.15&&size<.65)continue;
        if(cost<score){best=j;score=cost;atLips=lip;lipHit=edge;}
    }
    if(best<0){
        if(blocked>=0&&(pressed||hintDelay<=0)&&isBus()&&streetTime>=0&&hintTime<=.19f){
            focusID=blocked;focusTime=1.22f;hintDelay=3.7;
            if(scene->sites[blocked].need()>lengthGoal()+.001f)leaveMark(blocked);
            if(!eligible(blocked)&&scene->sites[blocked].kind==K::Fence)notify("还差几个橘子，咬开路边的木筐试试",1.8);
        }
        return false;
    }
    biting=0;bites++;
    auto &o=town[best];
    if(len(velocity)<.43f&&len2(xy(o.pos-p))>.02f){
        V face=(atLips?lipHit:nearestEdge(best,p))-p;
        if(len(xy(face))<.09)face=o.pos-p;
        if(!pound&&dotp(xy(face),d)>0.f){
            float turn=wrap(atan2f(face.x,face.y)-yaw);
            lockAngle=wrap(yaw+clamp(turn,-.71f,.71f));safeTurn=.116f;
        }
    }
    int force=power(body).damage+(pound?2:0)+(shoreBoost()>.22f?2:0);
    if(scene->sites[best].need()<size*.48f)force+=2;
    strike(best,force,false,true,atLips?&lipHit:nullptr);
    if(size>1.15||pound||body==Body::Fan){
        int count=0,limit=(pound?19:body==Body::Cart?8:body==Body::Dragon?14:3+int(size*.66f));
        if(compact&&!pound)limit=1;
        for(int j:nearby)if(j!=best&&available(j)){
            auto& s=scene->sites[j];auto& a=town[j];
            float threshold=reach+scene->envelope[j].planar;
            if(s.need()>size*(pound?.84:.59)||len2(xy(a.pos-p))>threshold*threshold)continue;
            if(closeness(j,p)>reach||fabsf(a.pos.z-p.z)>size*.94+.13f)continue;
            if(!bitepath::clear(*this,j))continue;
            if(!pound&&body!=Body::Fan){
                V gap=xy(nearestEdge(j,p)-p);
                // The widening shoulders can collect crumbs on the way
                // through, but shouldn't erase the next stall behind us.
                if(dotp(gap,d)<-size*(pressed?.058f:.228f)&&s.need()>size*.124f)continue;
                // A tap can take crumbs touching the lips, never the
                // second shop or the barrel beside the one we selected.
                if(aim&&(s.need()>.233f*size||len2(xy(p+gap-teeth))>.071f*size*size))continue;
            }
            strike(j,force+(pound?1:0),true);
            if(++count>=limit)break;
        }
    }
    return true;
}
}
