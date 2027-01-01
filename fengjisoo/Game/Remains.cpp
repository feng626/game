#include "Play.hpp"
#include "Potsherds.hpp"
#include "Pottery.inc"
namespace alley {
void Scene::groundArt(){
    shoreArt();
    // These loose pickups never enter the town fracture pass. Keep one
    // shared offcut with each source mesh, after the lot layouts are final.
    auto offcut=[&](ItemType kind,auto build){
        int id=pickups[kind];
        if(id>=0&&id<int(pieces.size())&&pieces[id].empty())
            pieces[id].push_back(model(build));
    };
    auto rim=[&](bool nut){
        Mat outside=nut?Mat(0xa48f79,WornSteel,.049f,.59f,.43f):Mat(0xdf3621,Glaze,.24f,.33f,.12f);
        Mat edge=nut?steel(0xbba98e,.38f):outside.tint(1.18f);
        Mat inside=nut?steel(0x756355,.63f):Mat(0xeea080,Glaze,.16f,.64f);
        Mat split=nut?steel(0xd1cabc,.47f):Mat(0xffb899,Glaze,.19f,.69f);
        int count=nut?4:8;
        auto section=[&](int i){
            V n=heading((2.f*i/count-1)*pi/3.f);
            float r=nut?(i%2?.018f:.01558846f):.020f;
            float hole=nut?.0087f:(i==1||i==7?.0085f:.0056f+.0007f*(i%2));
            return std::array<V,6>{n*hole,n*(nut?.0148f:.017f),
                n*r+Z*(nut?.0023f:.0015f),n*r+Z*(nut?.0119f:.005f),
                n*(nut?.0144f:.0165f)+Z*(nut?.014f:.007f),
                n*hole+Z*(nut?.0124f:.0043f)};
        };
        const Mat faces[]={outside.tint(.73f),edge,outside,edge,outside,inside};
        auto a=section(0);
        for(int i=1;i<=count;++i){
            auto b=section(i);
            for(int k=0;k<6;k++){
                int j=(k+1)%6;
                quad(a[k],a[j],b[j],b[k],faces[k]);
            }
            for(int k=1;k<5;k++){
                if(i==1)tri(a[0],a[k+1],a[k],split);
                if(i==count)tri(b[0],b[k],b[k+1],split);
            }
            a=b;
        }
    };
    offcut(Button,[&]{rim(false);});
    offcut(Nut,[&]{rim(true);});
    offcut(Pencil,[&]{
        Mat paint(0xf9b028,Glaze,.24f,.39f,.11f),cedar(0xffe1a6,Solid,1,.78f);
        V axis=Z*.0074f;
        V butt[6],coat[6],lead[6];
        for(int j=0;j<6;j++){
            V d=v(0,sinf(j*pi/3),-cosf(j*pi/3));
            butt[j]=axis+d*.0074f+X*(.006f+.0018f*((j*5)%3));
            coat[j]=axis+d*.0074f+X*(.034f+.0013f*((j*7)%4));
            lead[j]=axis+d*.0018f+X*.042f;
        }
        for(int j=0;j<6;j++){
            int k=(j+1)%6;
            quad(butt[j],butt[k],coat[k],coat[j],paint);
            tri(butt[k],butt[j],axis+X*.008f,cedar);
            quad(coat[j],coat[k],lead[k],lead[j],cedar.tint(j%2?.84f:1.f));
            tri(lead[j],lead[k],axis+X*.047f,Mat(0x464447,Solid,1,.46f,.45f));
        }
    });
    offcut(Screw,[&]{
        at(trans(v(.026f,0,.0083f))*ry(pi/2),[&]{
            spin(O,{{0,-.021},{.0035,-.021},{.0035,-.005},{.0083,0},
                    {.0083,.004},{0,.004}},steel(0xbac2ca,.38f),12);
            for(int i=0;i<3;i++){
                float z=-.018f+i*.0036f;
                spin(O,{{.0034f,z-.0007f},{.0042f,z},{.0034f,z+.0007f}},steel(0x9a8264,.52f),8);
            }
            block(Z*.0041f,v(.012,.002,.0003),tire());
        });
    });
    Random plant{527334};
    Mat pit(0x503322,Grit,.813),dirt(0x885234,Grit,.654),mud(0x654629,Grit,.544),
        root(0x875028,Bark,.765),heart=wood(0xefbd72,.459f),pith(0xffdb80,Glaze,.642,.41),
        rind(0xfc8b1d,Glaze,.215,.442),pulp(0xf6a22d,Enamel,.338,.317),
        green(0x689638,Leaf,.442f),lemon(0xb0b940,Leaf,.577f);
    // Ragged rings give the hole a lumpy raised lip. Roots are broken off at
    // different lengths and expose a much lighter cut than the surrounding soil.
    for(int variant:{0,1}){
        uprooted[variant]=model([&]{
            constexpr int n=21;
            V mask[n];
            for(int i=0;i<n;i++)mask[i]=heading(i*tau/n)*plant.rnd(.828f,1.098f);
            float radii[]={.135f,.39f,.553f,.664f,.779f};
            float z[]={.003f,.007f,.073f,.039f,-.022f};
            Mat colors[]={pit,mud,dirt,dirt.tint(.82f)};
            for(int i=0;i<n;i++){
                auto edge=[&](int j,int k){
                    j%=n;
                    return mask[j]*radii[k]+Z*(z[k]+.007f*sinf(j*3.77f));
                };
                tri(O,edge(i,0),edge(i+1,0),pit,Z);
                for(int k=0;k<4;k++){
                    V a=edge(i,k),b=edge(i+1,k),c=edge(i+1,k+1),d=edge(i,k+1);
                    quad(a,b,c,d,colors[k].tint(plant.rnd(.91,1.07)),unit(crossp(b-a,d-a)));
                }
            }
            for(int i=0;i<(variant?8:6);i++){
                V q=heading(i*2.398f+.15f*variant);
                V a=q*.086f+Z*.059f,b=q*plant.rnd(.34,.49)+Z*.082f;
                V c=q*plant.rnd(.552f,.897f)+plant.box(.106,.106,.022)+Z*.033f;
                rod(a,b,.066f,root,7,.037f);rod(b,c,.039f,root,6,.014f,true);
                rod(b,b+unit(q+Z)*.079f,.036f,heart,6,.009f,true);
            }
            V trunk=v(variant?.159f:-.064f,.014f,.122f);
            rod(O,trunk,.197f,root,12,.169f,true);
            cyl(trunk,.158f,.026f,heart,12);
            for(int j=0;j<3;j++)ring(trunk+Z*.014f,Z,.041f+.038f*j,.005f,dirt,12,3);
            for(int i=0;i<22;i++){
                V q=heading(plant.rnd(-pi,pi)),c=q*plant.rnd(.47,.97)+Z*.029f;
                if(i%4==0)ball(c,v(.068,.046,.037),dirt,6,3);
                else if(i%3==0)beam(c,c+q*.094f,.047f,.034f,heart);
                else blade(c,q*plant.rnd(.094,.18)+Z*.019f,.055f,plant.rnd(.043f,.148f),i%2?green:lemon);
            }
        });
        trimmed[variant]=model([&]{
            for(int i=-1;i<=1;i++){
                V a=v(i*.438f,plant.rnd(-.093f,.096f),.0);
                ball(a,v(.343,.344,.034),mud,9,4);
                V q=a+plant.box(.079,.047,.013)+Z*(.089f+variant*.024f);
                rod(a,q,.077f,root,7,.061f,true);
                rod(q,q+Z*.009f,.052f,heart,7,-1,true);
                for(int j=0;j<7;j++){
                    V b=heading(plant.rnd(-pi,pi));
                    V c=a+b*plant.rnd(.113f,.317f)+Z*.03f;
                    if(j==0)rod(c,c+b*.23f,.026f,root,5,.009f);
                    else blade(c,b*plant.rnd(.116,.279)+Z*plant.rnd(-.01f,.088f),.087f,plant.rnd(-.15,.15),j%2?green:lemon);
                }
            }
        });
    }
    Mat paver=stone(0x8c6a56,.941f),wall(0xc29d72,Plaster,.853),brick(0x99432a,Brick,.732f),
        slate(0x585e62,Roof,.76f),oxide=steel(0x773d29,.536f);
    for(int style=0;style<3;style++){
        brickfall[style]=model([&]{
            // A broken stretch of footings. The long axis is local X.
            block(v(0,0,-.019),v(1.017,.126,.066),paver);
            for(int i=-4;i<=4;i++){
                float stack=plant.rnd(.0f,1.f);
                if(stack<.28)continue;
                V a=v(.113f*i,plant.rnd(-.019,.019),.032);
                Mat stone=(i+style)%2?wall:brick;
                at(trans(a)*rz(plant.rnd(-.212,.212)),[&]{
                    block(O,v(.109,.069,.041),stone,.003f);
                    if(stack>.701f)block(Z*.041f,v(.097,.066,.038),brick.tint(.831f));
                });
                if(i%3==1){
                    V tip=a+Z*plant.rnd(.124f,.221f);
                    rod(a,tip,.0064f,oxide,5);
                    rod(tip,tip+plant.box(.034,.028,0)-Z*.017f,.0061f,oxide,5);
                }
            }
            for(int i=0;i<17;i++){
                V a=plant.box(.53,.217,0)+Z*.018f;
                at(trans(a)*rz(plant.rnd(-pi,pi))*rx(plant.rnd(-.41,.376)),[&]{
                    if(i%4==0)block(O,v(.142,.024,.021),root);
                    else if(i%3==0)block(O,v(.037,.042,.028),brick);
                    else block(O,v(.091,.054,.012),style==0?slate:style==1?brick:wall);
                });
            }
        });
    }
    skid=model([&]{
        for(int d:{-1,1}){
            for(int i=0;i<9;i++){
                float t=i/9.f;
                V x=v(d*(.397f-.211f*t*t),t-.617,.003);
                at(trans(x)*rz(.376f*t*d),[&]{
                    block(O,v(.107,.088,.008),tire(i%2?0x4e4136:0x51483d));
                    block(X*.079f,v(.019,.071,.005),tire(0x6a5a4e));
                });
            }
        }
        for(int j=0;j<9;j++){
            V p=plant.box(.437,.24,0)+v(0,.27,.017);
            cyl(p,.023f,.037f,j%2?brass():steel(),6);
        }
    });
    for(int fruit=0;fruit<2;fruit++)peel[fruit]=model([&]{
        if(fruit){
            // A bitten rind lying on its cut face. Keep the oval and stripes
            // of the market fruit, with four scallops opening towards local -Y.
            constexpr int sections=20;
            const Mat flesh(0xd7352a,Glaze,.617f,.51f),pale(0xe6eda9,Glaze,.47f,.63f);
            const Mat seed=tire(0x372421);
            // Same twelve draws from the local art stream as the old peel.
            float variation[12];
            for(float& v:variation)v=plant.rnd(-1,1);
            auto section=[&](int i){
                float t=float(i)/sections;
                V radial=heading((2*t-1)*1.23f)*v(1,.225f/.191f,0);
                int tooth=std::min(3,i/5);
                float u=i/5.f-tooth;
                float arc=sqrtf(std::max(0.f,4.f*u*(1-u)));
                float cut=.37f+.131f*fabsf(2*t-1)+arc*(.258f+.053f*variation[tooth]);
                float h=.115f+.062f*sinf(t*pi)+.009f*variation[i%12];
                // Both the stand and street fruit use 1.72 radii per unit.
                auto edge=[&](float r,float z){return (radial*r-Y*.624f+Z*z)/1.72f;};
                return std::array<V,7>{edge(cut,0),edge(.902f,0),edge(.963f,.061f),
                    edge(.944f,h),edge(.884f,h+.014f),edge(.782f,h+.012f),edge(cut,h-.009f)};
            };
            auto a=section(0);
            for(int i=1;i<=sections;i++){
                auto b=section(i);
                float stripe=.47f+.43f*cosf(i*1.372f)+.09f*variation[i%12];
                Mat skin(blend(0x205331,0x90b44b,clamp(stripe)),Skin,.73f,.51f);
                Mat face[]={flesh.tint(.63f),skin.tint(.81f),skin,skin.tint(1.07f),pale,
                            flesh.tint(1+.046f*variation[(i+5)%12]),flesh.tint(.79f)};
                for(int j=0;j<7;j++){
                    int k=(j+1)%7;
                    quad(a[j],a[k],b[k],b[j],face[j]);
                }
                for(int j=1;j<6;j++){
                    if(i==1)tri(a[0],a[j+1],a[j],j<4?pale:flesh);
                    if(i==sections)tri(b[0],b[j],b[j+1],j<4?pale:flesh);
                }
                if(i==1||i%5==0){
                    // Keep each seed in the thicker flesh between scallops.
                    float depth=.48f+.11f*variation[i%12];
                    V p=mix(mix(a[5],a[6],depth),mix(b[5],b[6],depth),i==1?.38f:.62f);
                    at(trans(p)*rz(.92f-1.83f*i/sections),[&]{
                        ball(O,v(.014,.027,.009),seed,7,3);
                    });
                }
                a=b;
            }
            return;
        }
        Mat outer=rind,juice=pulp,seed=pith;
        ball(Z*.003f,v(.723,.536,.027),juice.tint(.746f),12,4);
        for(int i=0;i<9;i++){
            V q=heading(i*2.389f),a=q*plant.rnd(.218,.817)+Z*.039f;
            if(i%3==0){
                at(trans(a)*rz(i*1.217f)*ry(plant.rnd(-.314,.521)),[&]{
                    auto tip=[](float t){return v((t-.5f)*.463f,.117f*sinf(t*pi*1.51f),.178f*sinf(t*pi));};
                    for(int k=0;k<5;k++){
                        V p=tip(k*.2f),q=tip((k+1)*.2f);
                        beam(p,q,.153f,.039f,outer);
                        beam(p-Z*.027f,q-Z*.027f,.145f,.023f,pith);
                    }
                });
            }else{
                ball(a,v(.051,.081,.027),seed,6,3);
                ball(a+q*.121f,v(.109,.068,.023),juice,7,4);
            }
        }
    });
    slurry=model([&]{
        for(int i=0;i<19;i++){
            V a=plant.box(.984,.167,.012)+Z*.012f;
            ball(a,v(.093,.118,.034),i%2?mud:dirt,6,3);
            if(i%4==0)beam(a,a+X*.319f,.045f,.051f,root);
        }
    });
    plankEnd=model([&]{
        block(O,v(.249,.061,.033),heart,.003f);
        block(X*.035f+Y*.026f,v(.26,.012,.021),root);
    });
    roofChip=model([&]{
        block(O,v(.157,.103,.021),slate,.004f);
        rod(v(.04,-.052,.0),v(.04,.052,.0),.023,brick,6,-1,true);
    });
    leafSwirl=model([&]{
        blade(-X*.122f,X*.249f+Z*.054f,.142f,.14f,green);
        rod(-X*.173f,X*.088f+Z*.034f,.009,lemon,5,.002);
    });
    citrusSlice=model([&]{
        // The cross section stays legible even from an overhead camera.
        cyl(O,.143f,.062,rind,15);
        for(int d:{-1,1}){
            V q=Z*(d*.032f);
            cyl(q,.129f,.004f,pith,15);
            for(int i=0;i<10;i++){
                V a=q+Z*(d*.0033f);
                V x=heading(i*tau/10+.068f),y=heading((i+1)*tau/10-.068f);
                quad(a+x*.02f,a+x*.119f,a+y*.119f,a+y*.02f,pulp.tint(i%2?1.043f:.956f),Z*d);
            }
        }
    });
}
namespace {
// Resolve this one slice against the market paving in Land.cpp. The full
// footprint is used even during the fade so the mark never crawls sideways.
M restRind(V q,float angle,float radius,const Bounds& b){
    M turn=rz(-angle);
    auto atHeight=[&](float z){
        // Stay on one face at the crossing. A blended tangent balances
        // the rind above the crease in the road.
        float dy=q.y-24.5f;
        float sample=fabsf(dy)<.13f?24.5f+copysignf(.13f,dy):q.y;
        return trans(road(q.x,q.y,z))*rx(descent(sample))*turn;
    };
    constexpr float curb=3.99f,paint=.0032f;
    float side=fabsf(q.x)-curb;
    if(q.y<=24.85f||q.y>=60.48f||fabsf(side)>=.55f)return atHeight(paint);
    if(fabsf(side)<.084f)return atHeight(.062f); // top of a 178 mm wide stone
    V axis=vec(simd_transpose(turn),X)*copysignf(radius,q.x*side);
    float bound=.56f*radius; // radial envelope of the curved slice
    float reach=std::min(bound,.5f*dotp(simd_abs(axis),b.size())-dotp(axis,b.center()));
    float edge=.091f,pad=paint;
    // An iron grate occupies the inner 21 cm at every fourth stone.
    // Rest on its bars or just clear the nearest edge.
    if(side<0&&q.y<57.52f){
        float along=remainderf(q.y-25.34f,3.96f);
        if(fabsf(along)<.25f+bound){
            if(side<-.295f)edge=.297f;
            else if(fabsf(along)<.24f+bound*.5f){
                pad=.046f;
                q.y+=clamp(along,-.23f,.23f)-along;
            }else q.y+=copysignf(.25f+bound,along)-along;
        }
    }
    float gap=std::max(fabsf(side),edge+reach);
    q.x=copysignf(curb+copysignf(gap,side),q.x);
    if(side>0&&gap-reach<.181f)pad=.0084f; // raised asphalt strip
    return atHeight(pad);
}
M onRoad(V q,float yaw,V dim,float offset){
    // Tangent to the road, even where the street drops sharply to the quay.
    // Starting at each corner independently keeps a large plinth over a change of grade.
    return trans(road(q.x,q.y,offset))*rx(descent(q.y))*rz(-yaw)*scale(dim);
}
// A small remnant rocks on its own edge, then stays where the item was
// eaten. Its pose only depends on the saved pickup and elapsed time.
void deskOffcut(const Scene& s,Shot& shot,const Food& f,bool relaxed){
    int id=s.pickups[f.kind];
    if(id<0||id>=int(s.pieces.size())||s.pieces[id].size()!=1)return;
    float amount=smooth(.009f,.047f,f.eaten)*(1-smooth(3.85f,4.83f,f.eaten));
    if(amount<.01f)return;
    int mesh=s.pieces[id].front();
    const auto& part=s.meshes[mesh];
    V center=xy(part.bounds.center());
    float t=clamp((f.eaten-.017f)/.214f);
    M rot=matrix_identity_float4x4;
    float support=-part.bounds.l.z;
    if(!relaxed&&t>0&&t<1){
        // Rock into the missing side. The outer rim is still against the
        // original footprint even when the pickup lay next to a support.
        float rock=.51f*fabsf(sinf(t*tau))*(1-t)*(1-t);
        rot=f.kind==Pencil||f.kind==Screw?ry(-rock):rx(rock);
        V up=vec(simd_transpose(rot),Z);
        float lowest=1.f;
        for(uint32_t i=part.start;i<part.start+part.count;i++){
            auto& p=s.vertices[s.indices[i]].p;
            lowest=std::min(lowest,dotp(up,v(p.x,p.y,p.z)-center));
        }
        support=-lowest;
    }
    M root=pose(xy(f.p)+Z*.00032f,f.angle)*scale(f.size);
    shot.moving.add(mesh,root*trans(center+Z*(amount*support))*rot*scale(amount)*trans(-center));
}
}
void Game::drawRemains(Shot& shot)const{
    auto& m=*scene;
    auto visible=[&](V q,float radius){
        V d=q-camera.eye;
        float reach=std::min(295.f,3.72f+radius*47.f);
        if(len2(d)>reach*reach)return false;
        float depth=dotp(d,camera.forward);
        if(depth< -radius)return false;
        float h=camera.tangent*std::max(.001f,depth);
        return fabsf(dotp(d,camera.right))<h*camera.aspect+radius*1.5f&&fabsf(dotp(d,camera.up))<h+radius*1.5f;
    };
    auto fruitMark=[&](V q,bool melon,float radius,float angle,float age){
        if(age<.118f||age>28.f||q.y>quay||!visible(q,radius*1.53f))return;
        float f=smooth(.11f,.27f,age)*(1.f-smooth(17.f,28.f,age));
        if(f<.013f)return;
        float u=radius*f;
        if(melon)shot.moving.add(m.peel[1],restRind(q,angle,radius,m.meshes[m.peel[1]].bounds)*scale(u));
        else shot.moving.add(m.peel[0],onRoad(q,angle,v(u,u,u),q.x< -12&&q.y<17?.059f:.028f));
    };
    // Eaten fixed lots are already saved. A scar's variant never depends on frame order.
    for(int j:destroyed){
        const Site& s=m.sites[j];auto& a=town[j];V q=a.pos;
        float age=time-a.eaten;
        if(age<.071f||q.y>quay+.96f)continue;
        K k=s.kind;
        float f=smooth(.066f,.32f,age);
        Draws& line=age>.32f?shot.scenery:shot.moving;
        bool orchard=q.x< -12.f&&q.x> -55.f&&q.y<17.f&&q.y> -32.f;
        if(k==K::TeaRow||k==K::OrangeTree||k==K::Tree||k==K::Banyan||k==K::Pine){
            float radius=s.scale*(k==K::TeaRow?.922f:k==K::OrangeTree?.739f:k==K::Banyan?1.68f:1.f);
            if(!visible(q,radius*1.31f))continue;
            float r=radius*f;
            float z=orchard?.059f:.044f;
            bool hedge=k==K::TeaRow;
            int mesh=hedge?m.trimmed[j%2]:m.uprooted[j%2];
            line.add(mesh,onRoad(q,a.yaw+(hedge?0.f:j*1.13f),v(r,r,r),z));
        }else if(s.large()||k==K::Clock||k==K::Pavilion||k==K::Kiosk||k==K::News){
            V half=s.half;
            if(!visible(q,len(xy(half))*1.29f))continue;
            for(int i=0;i<4;i++){
                float w=(i&1)?half.y:half.x,h=(i&1)?half.x:half.y;
                float yaw=a.yaw+i*(pi*.5f);
                V c=q+heading(yaw)*h*.803f;
                float l=std::min(7.f,w*1.71f);
                if(!visible(c,l*1.156f))continue;
                line.add(m.brickfall[(i+3*j+j/4)%3],onRoad(c,yaw,v(l,l*.87f,l*f),.044f));
            }
        }else if(k==K::Mandarin||k==K::Melon){
            fruitMark(q,k==K::Melon,s.scale*(k==K::Mandarin?.614f:foodR[FallenMelon]*1.72f),a.yaw,age);
        }else if((k==K::Bus||k==K::Car||k==K::Tram||k==K::Scooter)&&age<16.f){
            float w=std::max(.71f,2.f*s.half.x);
            if(!visible(q,w))continue;
            float r=w*f*(1-smooth(12.f,16.f,age));
            if(r>.043f)shot.moving.add(m.skid,onRoad(q,a.yaw,v(r,r*1.68f,r),.039f));
        }
    }
    if(size<7.23f)for(auto& item:food){
        if(item.eaten<0||item.p.y< -31.f||item.p.z-ground(item.p.y)>.411f)continue;
        if(item.kind==Tangerine||item.kind==BigOrange||item.kind==CartOrange||item.kind==FallenMelon)
            fruitMark(item.p,item.kind==FallenMelon,item.size*foodR[item.kind]*1.72f,item.angle,item.eaten);
        // Both sides of the speaker share the workshop floor. Stay clear of
        // the hanging grille, cabinet walls, airborne parts and the ramp.
        else if((item.kind==Button||item.kind==Pencil||item.kind==Nut||item.kind==Screw)&&
                item.eaten<4.83f&&item.p.z>=0&&item.p.z<=.003f&&item.p.y<-.46f&&
                (item.p.y>radio::y+.073f||(item.p.y<radio::y-.052f&&item.p.y>radio::back+.049f&&
                 fabsf(item.p.x-radio::x)<radio::half-.092f))&&
                fabsf(item.p.x)<1.18f&&!brokenShop()&&visible(item.p,(foodR[item.kind]+.007f)*item.size))
            deskOffcut(m,shot,item,relaxed);
    }
}
}
