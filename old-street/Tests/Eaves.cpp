#include "Rides.hpp"
#include "../Game/Breach.hpp"
#include "../Game/ChipHull.hpp"
#include "../MacPlayer/ShadowTiles.hpp"
#include "../MacPlayer/BiteBuffer.hpp"
#include <cassert>
#include <chrono>
using namespace alley;
namespace {
V position(const Vertex& t){return v(t.p.x,t.p.y,t.p.z);}
void healthy(const Carving& a){
    assert(!a.points.empty()&&!a.triangles.empty()&&a.triangles.size()%3==0);
    for(auto i:a.triangles)assert(i<a.points.size());
    for(auto& p:a.points){
        V q=position(p);
        assert(std::isfinite(len2(q))&&std::isfinite(p.uv.x+p.uv.y));
        assert(len2(q-simd_clamp(q,a.bounds.l,a.bounds.h))<1.e-9f);
        assert(std::isfinite(p.n.x+p.n.y+p.n.z));
    }
}
double area(const Carving& a,bool core){
    double total=0;
    for(size_t k=0;k<a.triangles.size();k+=3){
        auto vertex=[&](int e){return position(a.points[a.triangles[k+e]]);};
        auto material=a.points[a.triangles[k]].params&255u;
        if(core!=(material==SplitBrick||material==SplitFibre||material==SplitGlaze))continue;
        total+=.5*len(crossp(vertex(1)-vertex(0),vertex(2)-vertex(0)));
    }
    return total;
}
void geometry(Scene& s){
    // The original area must be conserved and both halves must expose
    // identical new rim area, even for a cut crossing an old corner.
    auto id=s.model([&]{s.block(O,v(4,.36f,3),Mat(0xf6e9a1,Plaster,.332,.84));});
    CutPattern grid;
    grid.fragments.push_back({{id,matrix_identity_float4x4,{1,1,1,1}},O,3,1,-1,s.meshes[id].bounds});
    grid.groups=grid.full=1;
    Random r{367971u};
    int n=0;float total=0;
    for(int i=0;i<144;i++){
        V hit=v(r.rnd(-1.97f,1.97f),-.18f,r.rnd(-1.48f,1.48f));
        V in=unit(Y+r.box(.41f,0,.19f));
        auto cut=breach::grip(s,grid,0,hit,in,r.rnd(1.17f,5.67f));
        assert(cut&&cut.rims>=1);
        healthy(*cut.serving);healthy(*cut.rest);
        auto& a=*cut.serving;auto& b=*cut.rest;
        double skin=area(a,false)+area(b,false);
        assert(fabs(skin-29.04)<.00017);
        assert(area(a,true)>.005&&fabs(area(a,true)-area(b,true))<.00003);
        assert(len2(hit-simd_clamp(hit,a.bounds.l,a.bounds.h))<.00001f);
        total+=area(a,true);++n;
    }
    auto a=breach::grip(s,grid,0,v(-1,-.18,0),Y,3.4f);
    auto b=breach::grip(s,grid,0,v(1,-.18,0),Y,3.4f);
    assert(a.serving->bounds.center().x<-.67f&&b.serving->bounds.center().x>.67f);
    assert(!breach::grip(s,grid,0,v(8,8,8),Z,0));
    printf("Clipping: %d dental cuts, original skin 29.04 m2 conserved per cut, paired rims %.3f m2\n",n,total);
}
void houses(const Scene& s){
    int layouts=0,total=0,grips=0,release=0,falls=0,doublet=0,tip=0,checked=0;
    int landings=0,fans=0,retained=0;
    std::vector<double> cost;
    for(int style=0;style<12;style++){
        int site=-1;
        for(int i=0;i<int(s.sites.size());i++)if(s.sites[i].nearID==s.districtHome[style][0]){
            if(site<0||s.sites[i].base.y<s.sites[site].base.y)site=i;
            ++total;
        }
        assert(site>=0);
        auto& lot=s.sites[site];auto& slots=s.patterns[site];
        assert(slots.groups==(style>=9?24:18));
        bool open=false;
        for(auto& cell:slots.fragments){
            auto& mesh=s.meshes[cell.draw.mesh];
            for(size_t k=mesh.start;k<size_t(mesh.start+mesh.count);k+=3){
                auto kind=s.vertices[s.indices[k]].params&255;
                if(kind==RoomPrint){open=true;break;}
            }
        }
        assert(open);layouts++;
        for(int side=0;side<4;side++){
            Game g(s);
            assert(trialStart(g,RoofDash,{}));g.roofRun=false;
            g.hasMotion=true;g.time=25;g.bonus=g.size=lot.need();
            V out=heading(lot.yaw+side*.5f*pi);
            g.p=lot.base+out*((side%2?lot.half.x:lot.half.y)+.365f*g.size);
            g.yaw=g.viewYaw=atan2f(-out.x,-out.y);
            g.neighborOrigin=v(-1201,-301);g.refreshNeighbors();
            auto then=std::chrono::steady_clock::now();
            g.strike(site,2,false,true);
            cost.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-then).count());
            ++checked;
            int score=g.swallowed;
            auto before=g.town[site].removed;
            assert(before&&before!=slots.full);
            for(auto& b:g.rubble){
                release+=int(b.hanging());
                // A skirt embedded into the hill must never be launched up
                // an entire storey by the first contact correction.
                if(!b.hanging()){
                    for(int corner=0;corner<8;++corner){
                        V q=b.center+vec(b.axes,b.half*v(corner&1?1:-1,corner&2?1:-1,corner&4?1:-1));
                        assert(ground(q.y)-q.z<.044f);
                    }
                }
                if(!b.jaw)continue;
                assert(b.shape&&b.jaw->piece);grips++;
                healthy(*b.shape);healthy(*b.jaw->piece);
                assert(len(b.jaw->point-g.lastBite)<.001f);
                for(auto& c:g.chips)assert(c.site!=b.site||c.fragment!=b.piece);
                Game paused=g;
                auto saved=snapshot(g);Game restored(s);
                assert(resume(restored,saved)&&restored.rubble.empty()&&restored.spall.empty());
                assert(restored.town[site].removed==before&&len(restored.town[site].rest-g.town[site].rest)<.001f);
                assert(paused.rubble.size()==g.rubble.size());
            }
            int impacts=0,sub=0;
            for(int t=0;t<885;t++){
                g.time+=stepTime;
                g.tickRubble(stepTime);g.tickChips(stepTime);
                assert(g.rubble.size()<=masonry::limit&&g.spall.size()<=masonry::flakeLimit);
                for(auto& cloud:g.settling)if(cloud.at==g.time){
                    bool found=false;
                    for(auto& b:g.rubble)if(b.impact==b.age&&b.energy>=2.83f&&
                        len2(xy(b.impactPoint-cloud.contact))<.000001f)found=true;
                    assert(found&&cloud.contact.y<quay&&cloud.strength>0);
                    assert(fabsf(cloud.contact.z-fracture::bed(cloud.contact))<.0001f);
                    ++landings;
                }
                sub=std::max(sub,int(g.spall.size()));
                for(auto* pool:{&g.rubble,&g.spall})for(auto& b:*pool){
                    assert(std::isfinite(len2(b.center))&&std::isfinite(len2(b.speed)));
                    assert(std::isfinite(len2(b.omega))&&b.radius>0);
                    if(b.hanging()){
                        V at=b.center-vec(b.axes,vec(simd_transpose(b.pin->axes),b.pin->arm));
                        assert(len(at-b.pin->pivot)<.00021f);++tip;
                    }
                    if(b.impact==b.age)impacts++;
                }
                if(t%83==0){
                    Shot out;g.drawRubble(out);
                    for(int n=0;n<4;n++)if(out.dustLight[n]>0){
                        auto& cloud=g.settling[n/2];
                        assert(g.time>=cloud.at&&g.time<cloud.at+cloud.life+.0001f);
                        assert(out.dustLight[n]<=.413f&&out.settling[n].w>0.f);
                        assert(len(out.settling[n].xyz-cloud.contact)<cloud.scale*1.61f);
                        ++fans;
                    }
                    if(retained<12&&simd_any(out.dustLight>0.f)){
                        Game empty=g;empty.rubble.clear();empty.spall.clear();Shot shot;
                        empty.drawRubble(shot);assert(simd_all(shot.dustLight==out.dustLight));
                        empty.relaxed=true;empty.drawRubble(shot);assert(!simd_any(shot.dustLight>0.f));
                        empty.relaxed=false;empty.time+=1.5f;empty.drawRubble(shot);
                        assert(!simd_any(shot.dustLight>0.f));retained++;
                    }
                    for(auto& cut:out.carvings)for(auto& v:cut.transform.columns)assert(std::isfinite(v.x+v.y+v.z+v.w));
                }
            }
            falls+=impacts;doublet+=sub;
            assert(g.rubble.empty()&&g.spall.empty());
            assert(g.town[site].removed==before&&g.swallowed==score);
        }
    }
    std::sort(cost.begin(),cost.end());
    printf("Houses: %d lots / %d models / %d strikes / %d local grips / %d hinges (%d poses) / %d first impacts / %d secondary bodies. Contact CPU median %.3f p95 %.3f ms\n",
        total,layouts,checked,grips,release,tip,falls,doublet,cost[cost.size()/2],cost[cost.size()*95/100]);
    assert(layouts==12&&grips>=36&&tip>=24&&release>=8&&falls>=22&&doublet>=3);
    printf("Dust: %d floor contacts, %d active lobes sampled, %d early removals, calm and expiry checks\n",
           landings,fans,retained);
    assert(landings>=12&&fans>12&&retained==12);
}
void desktop(const Scene& s){
    int halves=0,retakes=0,turn=0;
    for(auto item:{Nut,Button,Pencil,Eraser,Cap,Screw,Spool,Battery}){
        for(int sign:{-1,1}){
            Game g(s);
            g.food.clear();
            g.food.push_back({v(-.036f,-3.416f,.00071f),item});
            auto& f=g.food.back();
            g.p=f.p+X*(sign*.178f);g.p.z=0;g.yaw=-sign*.5f*pi;
            g.swallow(f);
            auto& bit=g.handful[0];
            assert(bit.food==0&&g.carriedSmall(0));
            ++turn;
            bool split=item==Pencil||item==Eraser||item==Spool;
            if(split){
                printf("Desk %s side %d split=%d\n",nameOf(item),sign,int(bool(bit.portion)));
                assert(bit.portion&&bit.offcut.shape);
                healthy(*bit.portion);healthy(*bit.offcut.shape);
                if(item==Pencil)assert(bit.portion->bounds.center().x*sign>0);
                halves++;
            }
            int points=g.points,count=g.swallowed;
            for(int n=0;n<475;n++){
                g.tickSmall(stepTime);g.time+=stepTime;
                if(n%21==0){
                    Shot sh;g.drawSmall(sh);
                    for(auto& d:sh.carvings)for(auto& c:d.transform.columns)assert(std::isfinite(c.x+c.y+c.z+c.w));
                }
                if(n==111&&split){
                    auto& block=bit.offcut;
                    assert(block.impact>=0&&block.center.y<radio::y+.001f);
                    V at=O;
                    g.p=block.center-Y*.122f;g.p.z=0;
                    g.yaw=pi;assert(!g.biteSmall(.25f,at));
                    g.yaw=0;
                    if(g.biteSmall(.25f,at)){
                        retakes++;assert(!g.biteSmall(.25f,at));
                    }
                }
            }
            assert(!g.carriedSmall(0)&&g.points==points&&g.swallowed==count);
        }
    }
    printf("Desk: %d edge pulls, %d severed ends, %d controlled retakes\n",turn,halves,retakes);
    int marked=0,repeats=0;
    for(int move:{9,18,26}){
        Game g(s);g.focus(16.f/9);
        for(int k=0;k<=421;k++){
            Input in;in.x=k<move?-1.f:0.f;in.bite=in.bitePulse=k==10;
            g.step(in);g.cues.clear();
            if(k<40||k%60!=0)continue;
            Shot out;g.drawSmall(out);
            Game test=g;
            int weight=test.points,count=test.swallowed,chain=test.chain;
            auto fresh=test.flywheel.tension;
            Input tap;tap.bitePulse=tap.bite=true;
            test.step(tap);
            if(k==420){
                assert(out.catchMark.w==0.f&&test.flywheel.offcut<0&&test.swallowed>count);
                continue;
            }
            if(k==360){assert(test.flywheel.offcut<0);continue;}
            assert(test.handful.front().offcut.meal>=0&&test.hotBite()>.99f);
            assert(test.points==weight&&test.swallowed==count&&test.chain==chain&&test.flywheel.tension==fresh);
            if(out.catchMark.w==2.f){
                assert(out.catchEdge.carving>=0&&out.catchEdge.carving<int(out.carvings.size()));
                assert(out.carvings[out.catchEdge.carving].object==g.handful.front().offcut.shape);
                ++marked;
            }
            ++repeats;
            test.drawSmall(out);assert(out.catchMark.w==0.f&&out.catchEdge.carving<0);
            Game resumeTest(s);assert(resume(resumeTest,snapshot(test)));
            assert(resumeTest.swallowed==count&&!resumeTest.carriedSmall(0));
            for(int i=0;i<230;i++){test.step({});test.cues.clear();}
            assert(!test.carriedSmall(0)&&test.hotBite()==0.f);
        }
    }
    for(int assist:{0,1}){
        Game g(s);g.focus(16.f/9);
        for(int i=0;i<186;++i){
            Input in;in.x=i<18?-1.f:0.f;in.bite=i>=10;in.assistedBite=bool(assist);
            g.step(in);g.cues.clear();
        }
        assert(g.swallowed>=2&&g.flywheel.offcut<0);
    }
    assert(repeats==15&&marked>=10);
    printf("First pencil: %d timed retakes, %d priority cues, no extra nutrition; held, assisted, late and expired checks passed\n",repeats,marked);
    assert(retakes>=4);
}
void longLine(const Scene& s){
    Game g(s);Pace line;
    for(int tick=0;tick<=183000;tick++){
        g.yaw=.17f*tick;g.p=heading(g.yaw)*.63f;
        line.note(g,tick,tick/40000,tick==183000);
    }
    assert(line.stride>8&&line.marks.size()<Pace::capacity);
    assert(line.marks.front().tick==0&&line.marks.back().tick==183000);
    auto bytes=line.encode(RoofDash);
    auto decoded=Pace::decode(RoofDash,bytes.data(),bytes.size());assert(decoded);
    assert(decoded->sample(-100).tick==0&&decoded->sample(184000).tick==183000);
    assert(decoded->gates[0]==40000&&decoded->gates[2]==120000);
    for(size_t n=0;n<bytes.size();n+=103){
        assert(!Pace::decode(RoofDash,bytes.data(),n));
    }
    Trial q;q.chase=false;q.record[RoofDash]=183;q.routes[RoofDash]=decoded;
    q.close();assert(!q.chase&&q.routes[RoofDash]&&q.record[RoofDash]==183);
    printf("Long route: %.1f min, %zu retained marks at stride %d, %zu bytes\n",183000./7200,line.marks.size(),line.stride,bytes.size());
}
void relay(const Scene& s){
    Trial q;
    int bestWindow=0,caught=0,picture=0,validPins=0;
    for(int kind=0;kind<3;kind++){
        Game g(s);assert(trialStart(g,RoofDash,{}));
        q.start(g,RoofDash);Rides d;
        if(kind==1){d.scenic=true;g.rotateBody(1);}
        bool attempted=false;
        int window=0,first=-1,final=-1;
        for(int n=0;n<120*100&&!q.finished;n++){
            auto pad=d.input(g,RoofDash);
            V at=O,end=O;
            float reach=g.size*.728f*power(g.body).reach*(1.f+.113f*g.hotBite())+.037f;
            int id=g.rubbleTarget(reach,at,end,true);
            if(id>=0&&window==0){
                for(bool calm:{false,true}){
                    auto copy=g;copy.relaxed=calm;
                    Shot frame;copy.drawRubble(frame);
                    assert(frame.catchMark.w==1.f&&len(frame.catchMark.xyz-at)<.00001f);
                    auto edge=frame.catchEdge;
                    assert((edge.carving>=0)!=(edge.count>0));
                    if(edge.carving>=0)assert(edge.carving<int(frame.carvings.size()));
                    else assert(edge.first>=0&&edge.first+edge.count<=int(frame.moving.size()));
                    ++validPins;
                    copy.rubble.clear();copy.spall.clear();copy.drawRubble(frame);
                    assert(frame.catchMark.w==0.f&&!frame.catchEdge.count&&frame.catchEdge.carving<0);
                }
            }
            if(id>=0){
                if(first<0)first=n;
                ++window;bestWindow=std::max(bestWindow,window);
            }else window=0;
            if(kind==2&&!attempted&&window>=1&&window<=14){
                pad.bite=false;
                if(window==14){pad.bite=true;pad.bitePulse=true;attempted=true;}
            }
            int eaten=g.swallowed,before=g.roofCatches;
            q.tick(g,pad);g.cues.clear();
            if(g.roofCatches!=before){
                ++caught;final=n;
                assert(g.swallowed==eaten&&g.hotBite()>.91f&&g.charge>.98f);
            }
            if(n%20==0&&q.rival){
                auto snap=snapshot(g);
                Shot shot;q.drawPace(g,shot);if(!shot.moving.empty())picture++;
                assert(snapshot(g)==snap);
            }
        }
        printf("Controls: relay %d, first opportunity %d, tap caught at %d, longest window %.3f s, finish %.3f s\n",kind,first,final,bestWindow/120.,q.ticks/120.);
        assert(q.finished);
    }
    printf("Catch markers: %d valid, no retained markers after removal\n",validPins);
    assert(caught>=1&&picture>0&&validPins>0);
}
void timing(const Scene& s){
    Game g(s);assert(trialStart(g,RoofDash,{}));
    g.focus(16.f/9);
    Trial run;run.start(g,RoofDash);
    Rides ride;
    int total=0,caught=0,queued=0,latest=0,interruptions=0,clamped=0,shortBuffer=0;
    for(int k=0;k<380&&!run.finished;k++){
        auto held=ride.input(g,RoofDash);
        V at=O;
        int id=g.fallingTarget(at);
        if(id>=0){
            Shot out;g.drawRubble(out);
            assert(out.catchMark.w==1&&len(out.catchMark.xyz-at)<.0001f);
            ++total;
            // Fork with the same motion, the same roof and the same key
            // edge. Release before the next tick. The control branch uses
            // the normal 108 ms buffer and the regular reopening time.
            for(int rule:{0,1}){
                auto attempt=g;auto driver=ride;auto trial=run;
                BiteBuffer buffer;
                bool fired=false;
                for(int t=0;t<=22;t++){
                    auto in=t?driver.input(attempt,RoofDash):held;
                    bool ready=attempt.biting<0||attempt.biting+stepTime*attempt.jawTempo()>Game::reopen;
                    in.bitePulse=rule?buffer.sampleJaw(attempt,t==0,true,stepTime):
                                      buffer.sample(t==0,ready,true,stepTime);
                    in.bite=in.bitePulse;
                    if(in.bitePulse){
                        assert(!fired);
                        fired=true;
                        if(rule){if(t>0)++queued;latest=std::max(latest,t);}
                    }
                    int eaten=attempt.swallowed,strokes=attempt.bites;
                    trial.tick(attempt,in);attempt.cues.clear();
                    if(attempt.roofCatches>0){
                        assert(in.bitePulse&&attempt.roofCatches==1&&attempt.swallowed==eaten);
                        if(rule){
                            ++caught;
                            if(!ready){assert(strokes==attempt.bites);++clamped;}
                        }else ++shortBuffer;
                        assert(!buffer.sampleJaw(attempt,false,true,stepTime));break;
                    }
                    if(fired)break;
                }
                if(rule)assert(fired);
            }
            if(g.biting>=0&&g.biting<.036f){
                BiteBuffer quit;
                assert(!quit.sampleJaw(g,true,true,stepTime));
                assert(!quit.sampleJaw(g,false,false,stepTime)&&quit.remaining==0);
                ++interruptions;
            }
        }
        run.tick(g,held);g.cues.clear();
        assert(g.roofCatches==0);
    }
    printf("Physical clicks: %d single presses at 120 Hz, %d queued (peak %.1f ms), %d on open stroke, %d catches, %d misses, %d resets\n",total,queued,latest*1000.f/120.f,clamped,caught,total-caught,interruptions);
    printf("Same clicks with 108 ms default buffer: %d catches, vs %d with falling contact buffer\n",shortBuffer,caught);
    assert(total>40&&queued>4&&clamped>9&&interruptions>2&&caught*5>=total*4&&caught>=shortBuffer);
}
void shoulders(const Scene& s){
    // Isolate a half-metre tile from the town in a high, empty part
    // of the level. Only gravity and the one moving shell can touch it.
    int sideHits=0,roofHits=0,free=0,sleeping=0,turns=0;
    for(Body form:{Body::Workshop,Body::Coach,Body::ClipperShip}){
        for(int mode=0;mode<8;mode++)for(int sign:{-1,1}){
            Game g(s);assert(trialStart(g,RoofDash,{}));
            g.body=form;g.size=6.f;g.nearby.clear();
            g.p=v(-3,38,49);g.yaw=g.viewYaw=0;g.hasMotion=true;
            float w=g.size*(form==Body::Coach?.134f:form==Body::Workshop?.379f:.119f);
            float top=g.size*(form==Body::Workshop?.673f:form==Body::ClipperShip?.195f:
                              clamp(g.scene->rig[int(form)].height*.82f,.178f,.638f));
            auto& pool=sign>0?g.rubble:g.spall;
            auto& b=pool.emplace_back();
            b.site=s.sodaCrate;b.piece=0;b.collision=0;b.age=.24f;b.ttl=4.f;
            b.half=v(.237f,.214f,.216f);b.radius=len(b.half);b.invMass=1;
            V sq=b.half*b.half;b.invMoment=3.f/(sq.yzx+sq.zxy);
            b.center=g.p+v(sign*(w+.516f),-.80f,top*.59f);
            if(mode==0)b.speed=-X*(4.5f*sign);                     // straight in
            if(mode==1){b.center=g.p+v(.051f,-.78f,top+.73f);b.speed=-Z*4;}
            if(mode==2)b.center=g.p+v(.02f,-.56f,top*.43f);     // inside at release
            if(mode==3)b.speed=X*(6.4f*sign);                      // separating
            if(mode==4){b.center=g.p+v(0,1.64f,top*.47f);b.speed=-Y*6.1f;} // mouth
            if(mode==5)b.rest=.49f;                                // asleep
            if(mode==6){b.center.y=g.p.y-1.67f;b.center.x-=.136f*sign;}
            if(mode==7){b.center.z=g.p.z+top+.53f;b.meal=.002f;b.speed=-Z*5;}
            int eaten=g.swallowed,bites=g.bites,chain=g.chain;
            for(int k=0;k<23;k++){
                if(mode==5)g.p.x+=stepTime*sign*3.8f;
                if(mode==6)g.yaw-=stepTime*sign*2.9f;
                g.time+=stepTime;g.tickRubble(stepTime);
                assert(pool.size()==1);
                assert(std::isfinite(len2(b.speed)+len2(b.center)+len2(b.omega)));
                assert(g.swallowed==eaten&&g.bites==bites&&g.chain==chain&&g.roofCatches==0);
            }
            auto& hit=g.shellTap;
            if(mode==0||mode==5||mode==6){
                if(!hit.sides)printf("No side deflection form %d mode %d side %d delta %.3f,%.3f,%.3f spin %.2f\n",
                    int(form),mode,sign,(b.center-g.p).x,(b.center-g.p).y,(b.center-g.p).z,len(b.omega));
                assert(hit.sides>0&&b.speed.x*sign>.04f);++sideHits;
                if(mode==5){assert(b.rest<.1f);++sleeping;}
                if(mode==6)++turns;
            }else if(mode==1){
                assert(hit.roofs>0&&b.center.z>g.p.z+top+.18f);++roofHits;
            }else{
                assert(!hit.sides&&!hit.roofs);++free;
                if(mode==2)assert(len(xy(b.speed))==0);
            }
        }
    }
    printf("Vehicle: %d side deflections (%d sleeping, %d turns), %d roof contacts, %d clear paths, no duplicate bites\n",sideHits,sleeping,turns,roofHits,free);
}
void shoreAim(const Scene& s){
    // Returning to the quay, the cart is already under the boat, the
    // wall still blocks it, and the next house is outside the jaw.
    Game base(s);assert(trialStart(base,RoofDash,{}));base.roofRun=false;
    base.unlocked.set(int(Body::Launch));base.body=base.prior=Body::Launch;
    base.bonus=22.f;base.size=base.lengthGoal();
    base.p=road(bridgeX+12.f,84.46f);
    base.shore.lastBoost=base.time;
    base.neighborOrigin=v(-1370,-192);base.refreshNeighbors();
    int facade=-1,cart=-1,other=-1;
    for(int j:base.nearby)if(base.available(j)){
        V e=xy(base.nearestEdge(j,base.p)-base.p);
        if(s.sites[j].kind==K::Cart&&len(e)<.14f*base.size)cart=j;
        if(s.sites[j].kind!=K::Home||e.y>0||len(e)>.5f*base.size)continue;
        if(fabsf(e.x)<.01f*base.size)facade=j;
        else if(fabsf(e.x)>.22f*base.size)other=j;
    }
    assert(facade>=0&&cart>=0&&other>=0);
    for(float angle:{-.146f,.0f,.146f})for(bool picked:{false,true}){
        auto g=base;
        g.yaw=g.viewYaw=pi+angle;g.velocity=heading(g.yaw)*15.8f;
        g.manualGoal=picked?cart:-1;
        assert(g.eatTown(false,true));
        assert(g.focusID==(picked?cart:facade));
        assert(g.gone(facade)!=picked);
        assert(g.town[other].hp==base.town[other].hp);
    }
    printf("Shore: 3 approaches, each with jaw aim and explicit cart, neighbouring facade intact\n");
}
void maps(){
    int samples=0;
    Random stream{77915u};
    for(int i=0;i<900;i++){
        sun::Tiles area;area.reset(matrix_identity_float4x4);
        bool expected[32][32]={};
        for(int j=0;j<12;j++){
            V pos=stream.box(1.32f,1.32f,1),size=simd_abs(stream.box(.093f,.13f,.05f));
            area.add(pos,size);
            for(int k=0;k<23;k++){
                V p=pos+size*stream.box();
                if(fabsf(p.x)>=1.f||fabsf(p.y)>=1.f)continue;
                assert(area.touches(p,O));
                int x=std::min(31,int((1+p.x)*16)),y=std::min(31,int((1-p.y)*16));
                expected[y][x]=true;++samples;
            }
        }
        assert(!area.full);
        int actual=0;bool covered[32][32]={};
        area.each([&](int x,int y,int w,int h){
            assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=32&&y+h<=32);
            for(int i=y;i<y+h;i++)for(int j=x;j<x+w;j++){
                assert(!covered[i][j]);covered[i][j]=true;++actual;
            }
        });
        assert(actual==area.count);
        for(int i=0;i<32;i++)for(int j=0;j<32;j++){
            assert(!expected[i][j]||covered[i][j]);
            assert(covered[i][j]==bool(area.rows[i]&(1u<<j)));
        }
    }
    struct Item {V center,extent;const Draw* source;int mesh;unsigned mask;};
    std::vector<uint8_t> bend{0,sun::Cloth};
    std::vector<Item> boxes;
    M camera=matrix_identity_float4x4;
    sun::Layer layer;
    auto inspect=[&](){return layer.update(camera,boxes,0,0,int(boxes.size()),1,bend);};
    Draw a{0,trans(-X*.81f),{}},b{0,trans(X*.84f),{}};
    boxes.push_back({pt(a.transform),Z*.026f,&a,0,1});
    boxes.push_back({pt(b.transform),Z*.026f,&b,0,1});
    assert(!inspect());
    std::swap(boxes[0],boxes[1]);
    assert(inspect()->count==0);
    auto old=boxes[0].center;
    boxes[0].center=V{.219f,-.619f,0.f};b.transform=trans(boxes[0].center);
    auto change=inspect();
    assert(change&&change->touches(old,O)&&change->touches(boxes[0].center,O));
    assert(!change->touches(boxes[1].center,O));
    boxes.clear();change=inspect();
    assert(change&&change->touches(pt(a.transform),O)&&change->touches(pt(b.transform),O));
    camera=rz(.025f);assert(!inspect());
    assert(inspect()->count==0);
    auto& field=layer.tiles;field.reset(camera);field.add(O,V{2.f,2.f,2.f});assert(field.full);
    printf("Shadow tiles: %d points, 900 covers, separate old/new footprints, empty, reorder, erase and regrid\n",samples);
}
}
int main(int argc,char** argv){
    setbuf(stdout,nullptr);
    Scene scene;scene.build();
    auto want=[&](const char* s){return argc<2||std::string(argv[1])==s;};
    if(want("box"))geometry(scene);
    if(want("lots"))houses(scene);
    if(want("desk"))desktop(scene);
    if(want("line"))longLine(scene);
    if(want("relay"))relay(scene);
    if(want("timing"))timing(scene);
    if(want("cab"))shoulders(scene);
    if(want("shore"))shoreAim(scene);
    if(want("tiles"))maps();
    printf("Pass: split surfaces, pin, impacts, returns, paper pursuit and relay\n");
}
