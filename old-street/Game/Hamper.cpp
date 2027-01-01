#include "Play.hpp"
#include "BitePath.hpp"
#include "LooseBoard.hpp"
namespace alley {
// A loose slat is a second physical bite, never a second crate reward.
// Use the nearest point on the actual face, including bites at either end.
bool Game::biteBoard(bool pound,V& hit){
    if(!isBus()||size>3.25f||debris.empty())return false;
    V lip=mouth(),front=heading(yaw),side=across(yaw);
    // A stomp is radial about the landing point, even for a slat behind the bumper.
    const V origin=pound?p:lip;
    float reach=size*(pound?.74f:.456f)+.084f;
    float best=1.e5f;
    Broken* piece=nullptr;
    for(auto& d:debris){
        if(!d.board||d.stopped<0||d.taken>=0||d.age<d.stopped+.117f||
           d.mesh<0||boardSize(d)<.36f||len2(xy(d.p-origin))>(reach+.77f)*(reach+.77f))continue;
        const Bounds& b=scene->meshes[d.mesh].bounds;
        M face=boardPose(*this,d,lip);
        V probe=pt(simd_inverse(face),origin);
        V edge=pt(face,simd_clamp(probe,b.l,b.h));
        V arm=xy(edge-p);
        if(fabsf(edge.z-p.z)>.224f*size+.137f||
           (!pound&&(dotp(arm,front)<.049f*size||fabsf(dotp(arm,side))>.289f*size+.071f)))continue;
        float cost=len2(xy(edge-origin));
        if(cost>=best||cost>reach*reach||!bitepath::open(*this,edge))continue;
        hit=edge;best=cost;piece=&d;
    }
    if(!piece)return false;
    piece->size=boardSize(*piece);
    piece->taken=piece->age;
    piece->ttl=piece->age+.147f/jawTempo();
    return true;
}
void Scene::hamperArt(){
    Mat timber=wood(0xe3ae6c,.565f),beam=wood(0xb37742,.427f),tacks=steel(0xbd874b,.63f);
    Mat paper(0xffedb5),ink(0x176058),straw(0xf5c770),rind(0xb83711),pulp(0xff7509);
    hamper=model([&]{
        for(int s:{-1,1})for(int d:{-1,1}){
            block(v(s*.281,d*.187,.183),v(.026,.041,.366),beam.rotUV(),.0033);
            block(v(s*.281,d*.187,.364),v(.022,.037,.013),timber.tint(1.12f),.002f);
        }
        for(int i=-1;i<=1;i++)block(v(0,i*.135,.021),v(.609,.128,.032),timber,.0014);
        // Losing the front slats opens a clear view into the box. The remaining
        // oranges sit on a raised rack between the four corner stiles.
        for(int d:{-1,1})
            block(v(0,d*.166f,.255f),v(.574f,.040f,.024f),beam.tint(.79f));
        const Mat mat(0xc9924a,Straw,.127f,.89f);
        Basket packing;
        const M inv=simd_inverse(packing.poseOnStreet());
        for(int i=0;i<15;i++){
            V source=packing.centerOfFruit(i),cell=pt(inv,source);
            if(i<5)block(v(cell.x,0,.274f),v(.091f,.342f,.014f),timber.rotUV().tint(.86f));
            // Fit each woven pad to the peel once at build time. Slots have
            // different heights and the fruit stands upright on a sloped road.
            M fruit=inv*pose(source,1.04*i);
            const auto& mesh=meshes[pickups[i%3==1?Tangerine:BigOrange]];
            float top=cell.z;
            for(uint32_t k=mesh.start;k<mesh.start+mesh.count;k++){
                const auto& p=vertices[indices[k]].p;
                top=std::min(top,pt(fruit,v(p.x,p.y,p.z)).z);
            }
            // Leave 0.15 mm for the mirrored crate's matrix rounding.
            const float h=top-.2811f;
            block(v(cell.x,cell.y,.281f+h*.5f),v(.086f,.104f,h),
                  mat.tint(.89f+.055f*(i%3)).pan(i*.127f,i*.231f));
        }
    });
    for(int k=0;k<2;k++)hoop[k]=model([&]{
        float w=k?.416f:.622f;
        // The opening left by a lost slat looks into the shaded back of the
        // next one. The split lip and exposed end grain travel with each board.
        const Mat sawn=wood(0xf0bc79,.499f),inside=wood(0x81502d,.53f);
        const float cut=k?-.078f:.175f;
        const V2 edge[]={{-w*.5f,.0525f},{cut-.045f,.0525f},{cut-.016f,.046f},
            {cut-.008f,.0485f},{cut+.011f,.034f},{cut+.042f,.0525f},{w*.5f,.0525f}};
        auto section=[](V2 p){
            return std::array<V,6>{v(p.x,-.0135f,-.0525f),v(p.x,.01f,-.0525f),
                v(p.x,.0135f,-.049f),v(p.x,.0135f,p.y-.0035f),
                v(p.x,.01f,p.y),v(p.x,-.0135f,p.y)};
        };
        auto a=section(edge[0]);
        quad(a[0],a[3],a[2],a[1],beam);
        quad(a[0],a[5],a[4],a[3],beam);
        for(size_t i=1;i<std::size(edge);i++){
            auto b=section(edge[i]);
            const Mat finish[]={beam,beam.tint(1.18f),k?beam:timber,sawn,
                i>1&&i+1<std::size(edge)?sawn:timber,inside};
            for(int n=0;n<6;n++){
                int j=(n+1)%6;
                quad(a[n],a[j],b[j],b[n],finish[n]);
            }
            a=b;
        }
        quad(a[0],a[1],a[2],a[3],beam);
        quad(a[0],a[3],a[4],a[5],beam);
        V split=v(cut+.011f,.014f,.0305f);
        tri(split,split+v(.047f,0,-.014f),split+v(.013f,0,-.012f),inside,Y);
        tri(split+v(.013f,0,-.012f),split+v(.047f,0,-.014f),split+v(.022f,0,-.016f),sawn,Y);
        // Paint each slat separately. The matching straps come apart with
        // their own brass tacks as the crate splinters.
        for(int d:{-1,1}){
            float x=d*(w*.5f-.037f);
            auto stripe=[&](float mid,float halfWidth,Mat dye){
                V c=v(mid,.0144f,0),h=Z*.049f,u=X*halfWidth;
                quad(c-u-h,c-u+h,c+u+h,c+u-h,dye,Y);
            };
            float band=k?.021f:.0245f;
            stripe(x+d*(.018f-band),band,ink);
            stripe(x+d*.021f,.003f,straw);
            stripe(x+d*.0275f,.0035f,ink);
            for(float h:{-.029f,.029f}){
                // A rolled head with no hidden back cap. The shaft is in the slat.
                V q=v(x,.018f,h);
                auto hub=vertex(q,Y,uv(0,0),tacks);
                for(int j=0;j<6;j++){
                    V r=v(cosf(j*tau/6),0,-sinf(j*tau/6));
                    vertex(q+r*.0094f-Y*.0046f,unit(r+Y*.54f),uv(r.x,r.z)*.0094f,tacks,.68f);
                    vertex(q+r*.0067f,unit(Y+r*.28f),uv(r.x,r.z)*.0067f,tacks);
                }
                for(int j=0;j<6;j++){
                    auto lo=hub+1+2*j,hi=hub+1+2*((j+1)%6);
                    quadI(lo,hi,hi+1,lo+1);
                    triI(hub,lo+1,hi+1);
                }
                V e=q+Y*.0003f;
                quad(e+v(-.004,0,-.001),e+v(-.004,0,.001),
                     e+v(.004,0,.001),e+v(.004,0,-.001),ink,Y);
            }
        }
    });
    basketLabel=model([&]{
        // A single orange cut across the middle, like the shop gate. Flat ink
        // uses the paper palette directly, without sampling the sign atlas.
        at(trans(v(0,.0166f,.001f))*ry(.032f),[&]{
            block(O,v(.286,.005,.168),paper);
            for(int d:{-1,1}){
                V c=v(d*.117,.003f,0);
                quad(c+v(-.011,0,-.081),c+v(-.011,0,.081),
                     c+v(.011,0,.081),c+v(.011,0,-.081),ink,Y);
                V eye=v(d*.089f,.003f,-.004f);
                tri(eye+Z*d*.022f,eye-Z*d*.022f,eye-X*d*.015f,rind,Y);
            }
            V center=v(0,0,-.01f);
            auto disc=[&](float radius,float lift,Mat dye){
                V c=center+Y*lift;
                auto hub=vertex(c,Y,uv(0,0),dye);
                for(int i=0;i<18;i++){
                    float a=tau*i/18;
                    vertex(c+v(cosf(a),0,sinf(a))*radius,Y,uv(0,0),dye);
                }
                for(int i=0;i<18;i++)triI(hub,hub+1+(i+1)%18,hub+1+i);
            };
            disc(.067f,.0032f,rind);
            disc(.054f,.0041f,paper);
            for(int i=0;i<6;i++){
                auto tip=[&](float offset){
                    float a=tau*i/6.f+.14f+offset;
                    return v(cosf(a),0,sinf(a));
                };
                V c=center+Y*.0051f;
                quad(c+tip(.52f)*.008f,c+tip(.959f)*.049f,c+tip(.52f)*.051f,c+tip(.086f)*.049f,pulp,Y);
            }
            for(int d:{-1,1}){
                V c=v(0,.006f,.05f);
                V a=c+v(d*.021,0,.026),b=c+v(d*.032,0,.003);
                quad(c,d>0?a:b,c+v(d*.059,0,.027),d>0?b:a,ink,Y);
            }
        });
    });
}
void Game::hitBasket(Basket& box,int damage,bool jaw,const V* localHit){
    if(box.hp<=0||damage<=0)return;
    V a=box.base(),point=localHit?*localHit:mouth();
    M base=box.poseOnStreet(),inv=simd_inverse(base);
    int hp=box.hp;
    box.hp=std::max(0,hp-damage);
    box.shake=.231f;impact=.51f;
    // The lips may already be inside. Trace back to the entry face.
    V aim=pt(inv,point),entry=aim;
    if(fabsf(entry.x)<.309f&&fabsf(entry.y)<.221f)entry=pt(inv,p);
    int side=fabsf(entry.x)-.309f>fabsf(entry.y)-.221f?
             (entry.x>0?1:3):(entry.y>0?0:2);
    V spill=box.face(side);
    if(grounded&&!localHit)aim.z=std::max(.194f,aim.z);
    Random stream{uint32_t(78119+107*hp+179*side+73*box.side)};
    int remove=box.hp==0?12:box.hp==2?1:2;
    for(int n=0;n<remove;n++){
        float nearest=1.e6f;int pick=-1;
        for(int i=0;i<12;i++){
            if(box.removed(i))continue;
            V at=box.slat(i);
            float cost=1.f-dotp(spill,box.face(i/3))+.91f*fabsf(aim.z-at.z)+.22f*len(xy(aim-at));
            if(cost<nearest){nearest=cost;pick=i;}
        }
        if(pick<0)break;
        box.missing|=1<<pick;
        V start=pt(base,box.slat(pick));
        if(n==0){
            V lip=box.slat(pick);
            if((pick/3)&1)lip.y=clamp(aim.y,-.208f,.208f);
            else lip.x=clamp(aim.x,-.311f,.311f);
            lip.z=clamp(aim.z,lip.z-.0525f,lip.z+.0525f);
            lastBite=pt(base,lip+heading((pick/3)*pi*.5f)*.0135f);
            spray(lastBite,box.face(pick/3)*.586f+Z*.28f,Chip,box.hp?8:16,1.03f);
        }
        if(debris.size()>=230)continue;
        Broken slat;
        slat.mesh=scene->hoop[(pick/3)&1];slat.size=1.54f;
        slat.board=true;slat.p=start;slat.gravity=9.81f;slat.rest=.031f;
        slat.azimuth=-box.side*.15f-pi*.5f*(pick/3);
        slat.speed=box.face(pick/3)*stream.rnd(.73,1.71)+Z*stream.rnd(1.08,2.44)+stream.box(.52,.52,.31);
        slat.spin=stream.box(5,6,7)+X*7.14f;
        if(n==0){
            // Pulling at opposite ends of a board gives opposite yaw.
            V arm=lastBite-start,pull=box.face(pick/3);
            slat.spin.z=slat.spin.z*.12f+14.f*(arm.x*pull.y-arm.y*pull.x);
        }
        slat.ttl=stream.rnd(4.85f,6.14f);
        debris.push_back(slat);
    }
    int release=box.hp==0?15:box.hp==2?3:4;
    bool falling=box.hp==0&&hp==1&&damage==1;
    V along=heading(yaw),lateral=across(yaw);
    float direct=dotp(spill,along);
    bool glancing=box.hp==1&&damage==1&&fabsf(direct)<.45f;
    V thru=unit(along+Y*.35f+spill*(.41f*std::min(0.f,direct)));
    V sweep=lateral*clamp(dotp(velocity,lateral),-.78f,.78f);
    for(int n=0;n<release;n++){
        float cost=1.e5f;int i=-1;
        for(int k=0;k<15;k++){
            if(box.removed(k+12))continue;
            V location=box.centerOfFruit(k);
            V delta=xy(location-a),gap=xy(location-point);
            float t=-dotp(spill,delta)+.162f*len(gap);
            if(falling&&n<4)t+=.73f*fabsf(dotp(gap,lateral));
            if(t<cost){cost=t;i=k;}
        }
        if(i<0||food.size()>=544)break;
        box.missing|=1<<(i+12);
        V pos=box.centerOfFruit(i);
        float radius=stream.rnd(.92f,1.15f);
        Food f{pos,i%3==1?Tangerine:BigOrange,wrap(1.04f*i+stream.rnd(-.09f,.09f)),radius};
        // In both meshes the core is .92 radii above the origin. Preserve it
        // when a dislodged orange acquires its individual scale.
        f.p.z+=.92f*foodR[f.kind]*(1.f-f.size);
        if(glancing){
            // Along the side, the moving bumper brushes fruit out of the
            // gap in the direction of travel instead of directly into a wall.
            f.velocity=spill*(.50f-.06f*n)+along*(.26f+.39f*n)+Y*.36f+Z*(.31f+.24f*n);
        }else if(falling&&n<4){
            // Some fruit drops through the bottom on the final cut. The rest
            // still scatters. No tracking after the impulse or free pickups.
            f.velocity=thru*(.21f+.64f*n)+Z*(.14f+.32f*n)+lateral*((n&1)?.12f:-.12f)+sweep*.83f;
            if(n==3){
                // On a cross-slope cut the last loose orange slips downhill.
                V downhill=Y*1.97f+X*clamp(point.x-a.x,-.57f,.57f)+Z*.62f;
                f.velocity=mix(f.velocity,downhill,smooth(.42f,.86f,fabsf(along.x)));
            }
        }else{
            V kick=box.hp?spill:unit(xy(pos-a)-X*box.side*.264f);
            f.velocity=kick*stream.rnd(1.14f,2.43f)+Y*stream.rnd(.08f,1.23f)+Z*stream.rnd(1.41,3.11)+stream.box(.517,.379,.146);
        }
        if(box.hp){
            // A partly opened crate still blocks the car. Plan just the first
            // bounce with tickObjects' downhill gravity step and kerb rebound.
            constexpr float gravity=9.31f;
            float slope=ground(a.y+.5f)-ground(a.y-.5f);
            float height=f.p.z-ground(f.p.y)-.002f;
            float up=f.velocity.z-slope*f.velocity.y-.5f*gravity*stepTime;
            float ticks=(up+sqrtf(up*up+2*gravity*height))/(gravity*stepTime);
            float flight=ceilf(ticks)*stepTime;
            V land=xy(f.p+f.velocity*flight-a),half=v(.495f,.376f);
            float x=land.x+a.x;
            V contact=land;
            if(fabsf(x)>3.f)contact.x=copysignf(3.f-.59f*(fabsf(x)-3.f),x)-a.x;
            V gap=simd_max(simd_abs(contact)-half,O);
            float r=foodR[f.kind]*f.size;
            if(len2(gap)<r*r){
                // Keep the tangential sweep and time aloft. Change only the
                // launch along the bitten face, never steer an orange in flight.
                int axis=(side&1)?0:1;
                float rim=copysignf(half[axis]+r+.035f,spill[axis]);
                V kick=spill*((rim-land[axis])/(spill[axis]*flight));
                f.velocity+=kick+Z*(slope*kick.y);
            }
        }
        f.rolling=f.thrown=true;food.push_back(f);
    }
    float pan=earPan(lastBite);
    if(jaw)breakSurface(lastBite,Break::Timber,box.hp?.49f:.82f);
    Cue fruit{Sound::Fruit,box.hp?.387f:.69f,1.03f+.096f*box.hp,pan};
    if(jaw)prepareCrunch(fruit,false);
    else cues.push_back(fruit);
    if(box.hp){emit(Sound::Wood,.81f,.91f+.047f*box.hp,pan);return;}
    emit(Sound::Collapse,.91f,1.065f,pan);
    const char* message=burstCount()==1?"橘子滚走啦，追上去！":"两筐都打开了，快追橘子！";
    if(burstCount()==2&&!afterBarrier()&&available(scene->gateID))message="两筐都打开了，可以咬开石栏了";
    notify(message,2.18f);
    spray(a+Z*.137f,-X*box.side+Z,Plank,5,1.78f);
}
void Game::drawBaskets(Shot& s)const{
    for(const auto& b:baskets){
        V a=b.base();
        if(len2(a-camera.eye)>1849.f)continue;
        if(!b.hp){
            s.scenery.add(scene->slurry,trans(a+Z*.043f)*rx(descent(a.y))*rz(-b.side*.891f)*scale(.654f));
            continue;
        }
        float age=.231f-b.shake;
        float swing=b.shake*.242f*sinf(b.shake*37.f)*smooth(0,.023f,age);
        M home=b.poseOnStreet();
        M base=home*ry(swing)*rz(-swing);
        // A single short hop, then keep the fruit in its seat until released.
        M shake=b.shake>0?base*simd_inverse(home):matrix_identity_float4x4;
        float hop=std::max(0.f,age*(.84f-4.905f*age));
        s.moving.add(scene->hamper,base);
        for(int i=0;i<12;i++){
            if(b.removed(i))continue;
            auto frame=base*b.panel(i);
            s.moving.add(scene->hoop[(i/3)&1],frame);
            if(i%3==1)s.moving.add(scene->basketLabel,frame);
        }
        for(int i=0;i<15;i++){
            if(b.removed(i+12))continue;
            M item=pose(b.centerOfFruit(i),1.04*i);
            if(b.shake>0){
                item=shake*item;
                item.columns[3].z+=hop*(.70f+.30f*sinf(i+.792f));
            }
            s.moving.add(scene->pickups[i%3==1?Tangerine:BigOrange],item);
        }
        if(len2(a-p)<16.f)for(int k=-1;k<=1;k++)s.contact(pt(base,X*(k*.197f)),.401f);
    }
}
}
