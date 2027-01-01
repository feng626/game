#include "Play.hpp"
namespace alley {
namespace {
constexpr V driftRoute[]={{19,116,0},{74,126,0},{103,173,0},{34,194,0},{-26,167,0},{-73,123,0},{-119,169,0}};
constexpr const char* callouts[]={"一盏亮了，跟上游向东边的灯","两盏到手，沿着灯光拐弯","第三盏亮了，绕过大船","天上也有灯，继续往桥下走","第五盏，红拱后面还有两盏","最后一盏，在桥的另一边","七盏灯升空！按 O 拍一张夜景"};
static_assert(std::size(driftRoute)==Game::lightCount&&std::size(callouts)==Game::lightCount);
V goldV(V p,float t,float r){return p+v(sinf(2.4f*t),cosf(1.91f*t),.44f*sinf(3.3f*t))*r;}
}
void Scene::festivalArt(){
    Mat cinnabar=Mat(0xe03718,Lamp),peach=Mat(0xff8c33,Glow),
        rice=Mat(0xffca75,Lamp),dark=wood(0x6c3719),gold=brass(0xffb845),
        ink=tire(0x211520),turquoise=Mat(0x19a492,Lamp),petal=Mat(0xff6435,Lamp);
    nightLamp=model([&]{
        ball(O,v(.279,.279,.338),cinnabar,17,9);
        for(int s:{-1,1}){
            cyl(Z*(.315*s),.124,.086,dark,11);
            ring(Z*(.286*s),Z,.141,.016,gold,12,4);
        }
        for(int j=0;j<10;j++){
            V n=heading(tau*j/10);
            line({n*.123-Z*.29,n*.246-Z*.166,n*.282,n*.246+Z*.166,n*.123+Z*.29},.007,rice,4);
        }
        rod(Z*-.31,-Z*.622,.023,dark,5,.051,true);
        ball(-Z*.425,.052,peach,7,4);
        rod(Z*.358,Z*.791,.008,dark,5);
    });
    halo=model([&]{
        ring(O,Z,.954,.014,rice,42,4);
        for(int j=0;j<12;j++)ball(heading(j*tau/12)*.999,.031,peach,7,4);
    });
    // A carved paper koi. It flexes in the water while the tail swings on its own hinge.
    nightFish=model([&]{
        ball(v(0,.034,.081),v(.387,.716,.362),gold,22,11);
        ball(v(0,.286,.097),v(.423,.478,.424),cinnabar,23,13);
        for(int i=0;i<8;i++){
            float x=i/7.f;
            V p=v(0,-.624+x*.816,.057);
            float r=.144f+.26f*sinf(.11f+x*1.63f);
            ring(p,Y,r,.033,i%2?rice:petal,20,5);
        }
        ring(v(0,.739,.052),Y,.146,.044,rice,19,6);
        for(int s:{-1,1}){
            V e=v(.288*s,.57,.237);
            ball(e,.118,rice,14,7);
            ball(e+Y*.067,.083,ink,12,6);ball(e+v(.034,.131,.037),.024,peach,7,4);
            V then=v(.114*s,.713,.017);
            line({then,then+v(.207*s,.261,-.036),then+v(.377*s,.193,.159)},.018,gold,6);
            for(int n=0;n<4;n++){
                V a=v(.299*s,.111,.014);
                V b=a+v(.46*s,-.29+n*.129,-.104+n*.045);
                tri(a,b,b+v(-.072*s,.136,.022),turquoise,Z);rod(a,b,.019,rice,6);
            }
        }
        for(int i=0;i<6;i++){
            V p=v(0,.114-.115*i,.411-i*.024);
            tri(p,p+v(0,-.118,.18),p-Y*.167,cinnabar);
            rod(p,p+v(0,-.117,.17),.013,rice,5);
        }
    });
    fishTail=model([&]{
        for(int s:{-1,1})for(int i=0;i<5;i++){
            V a=v(0,-.065,0);
            V b=v(.119*s,-.391-i*.044,(.226+i*.051)*s);
            tri(a,b+Y*.121,b+Z*.12*s,petal);
            tri(a,b+Z*.12*s,v(.119*s,b.y-.116,0),cinnabar);
            rod(a,b+Z*.12*s,.016,i%2?peach:rice,5);
        }
    });
    starDust=model([&]{ball(O,1.f,Mat(0xffea8c,Glow),6,4);});
    for(int k=0;k<3;k++){
        glowTrail[k]=model([&]{
            Random g{6392u+981u*unsigned(k)};
            Mat color=k==0?rice:k==1?petal:turquoise;
            for(int i=0;i<36;i++){
                float a=i*2.39996f,z=(i+.5f)/18.f-1;
                V d=heading(a)*sqrtf(std::max(.0f,1-z*z))+Z*z;
                V top=d*g.rnd(.68,1.19);
                rod(top*.77,top,.011,color,5,.022,true);
                ball(top,.029f,color,6,4);ball(top*.674,.014f,peach,5,3);
            }
        });
    }
    // Strings run parallel to the food stalls and across the orchard gate, above vehicles.
    int begin=mark();
    part([&]{
        for(int line=0;line<6;line++){
            int side=line%2?1:-1;
            V a=line<2?road(3.61*side,1.4,3.07):line<4?road(6.53*side,26,4.937):road(-33+side*18.81,16.1,3.987);
            V b=line<2?road(4.174*side,16.3,4.16):line<4?road(6.37*side,59.1,4.78):road(-33+side*18.81,-29.31,3.91);
            int count=line<2?8:16;
            auto knot=[&](int j){
                float f=float(j)/count;
                return mix(a,b,f)-Z*(.362f*sinf(pi*f));
            };
            for(int j=0;j<count;j++)rod(knot(j),knot(j+1),.017,dark,5);
            for(int j:{0,count}){
                V q=knot(j);rod(road(q.x,q.y),q,.052,dark,7);
            }
        }
    });
    for(int line=0;line<6;line++){
        int side=line%2?1:-1;
        V a=line<2?road(3.61*side,1.4,3.07):line<4?road(6.53*side,26,4.937):road(-33+side*18.81,16.1,3.987);
        V b=line<2?road(4.174*side,16.3,4.16):line<4?road(6.37*side,59.1,4.78):road(-33+side*18.81,-29.31,3.91);
        int count=line<2?8:16;
        for(int j=0;j<count;j++){
            float f=(j+.5f)/count,s=line<2?.79f:1.17f;
            V q=mix(a,b,f)-Z*(.362f*sinf(pi*f)+.75f*s);
            still(nightLamp,trans(q)*scale(s));
        }
    }
    redLanterns.insert(redLanterns.end(),fixed.begin()+begin,fixed.end());fixed.resize(begin);
}
void Game::toggleNight(bool immediate){
    if(candleRun)return;
    docks.night=!docks.night;
    if(immediate)docks.dusk=docks.night?1.f:0.f;
    docks.opened=time;emit(Sound::Chime,.41f,docks.night?.857f:1.31f);
    notify(!docks.night?"晨光回来了":inWater()?"江桥夜渡   ·   靠近金灯鲤，按住 J":"灯笼亮了，江面上有七盏灯鲤",2.12f);
}
V Game::lampPoint(int index)const{
    int i=std::clamp(index,0,lightCount-1);
    float a=time*.313f+1.902f*i;
    return driftRoute[i]+v(5.762f*sinf(a),3.64f*cosf(a*1.27f),waterZ+1.76f+.34f*sinf(5.41f*a));
}
void Game::tendLight(const Input& pad,float dt){
    auto& f=docks;
    f.dusk=clamp(f.dusk+(f.night?dt*.691f:-dt*.887f));
    if(!f.night||f.lanterns>=lightCount||!inWater()||p.y>215||p.z>waterZ+21.9f)return;
    V target=lampPoint(f.lanterns);
    float radius=clamp(size*.541f+3.f,7.71f,18.5f);
    if(!pad.bite||len2(xy(target-p))>radius*radius||time-f.lit<.478f)return;
    f.lit=time;f.lanterns++;bump=.72f;charge=1;
    countBite();swallowed++;
    spray(target,Z,Glint,48,2.37f);
    emit(Sound::LightBell,.82f,.77f+f.lanterns*.069f);
    emit(Sound::Splash,.62f,1.052f);
    notify(callouts[f.lanterns-1],2.42f);
    if(f.lanterns==lightCount){
        f.firework=time;
        emit(Sound::Gong,.58f,.924f);emit(Sound::Bloom,.81f,1.073f);
        spray(p+Z*(size*.78f),Z,LeafBit,48,3.66f);
    }
}
void Game::drawFestivities(Shot& out)const{
    out.dusk=docks.dusk;out.lights={};
    if(out.dusk<.002f)return;
    const Scene& s=*scene;
    auto& moving=out.moving;
    // Five lights with a quadratic radius. As the camera travels a new nearby lamp
    // can take the place of a distant one without allocating a shadow map per lamp.
    std::array<float,5> weight{};
    auto illuminate=[&](V pos,float radius){
        float q=radius*radius/(.1f+len2(p-pos));
        int k=0;for(int i=1;i<5;i++)if(weight[i]<weight[k])k=i;
        if(q<=weight[k])return;
        weight[k]=q;out.lights[k]=w4(pos,radius);
    };
    if(!brokenShop()&&fabsf(p.x)<16&&p.y<14&&p.y> -25){
        for(V q:{v(-.812,-2.756,1.252),v(1.493,-.964,1.634),v(-.051,-4.461,1.817),
                 v(-1.78,-7.633,1.427),v(1.78,-7.633,1.427),v(0,-9.425,1.589)}){
            illuminate(q,q.y<backWall?3.21f:2.66f);
            moving.add(s.nightLamp,trans(q)*ry(.074f*sinf(time*1.43f+q.y))*scale(.416f));
        }
    }
    if(p.y<162&&p.y> -125&&size<39){
        int k=0;
        for(auto& d:s.redLanterns){
            if(!k++){out.scenery.push_back(d);continue;}
            V q=pt(d.transform);float sq=len2(xy(q-p));
            if(sq>14400)continue;
            if(sq<841)illuminate(q,6.36f);
            moving.add(d.mesh,d.transform*ry(.116f*sinf(time*1.921f+k*.223f)));
        }
    }
    if(size>1.f&&p.y<88.f)for(int j:nearby){
        if(gone(j))continue;
        auto k=s.sites[j].kind;
        if(k==K::Lamp)illuminate(town[j].pos+Z*3.96f,8.4f);
        if(k==K::Kiosk||k==K::News)illuminate(town[j].pos+Z*1.88f,5.2f);
    }
    float t=time;
    if(p.y>18&&p.y<328){
        for(int j=docks.lanterns;j<lightCount;j++){
            bool lead=j==docks.lanterns;
            V pos=lampPoint(j);
            float a=t*.313f+1.902f*j;
            M m=pose(pos,atan2f(1.8f*cosf(a),-1.435f*sinf(a*1.27f)))*ry(.095f*sinf(t*2.18f+j))*scale(lead?4.41f:2.93f);
            V4 tint=lead?V4{1,1,1,1}:V4{.53,.43,.42,1};
            moving.add(s.nightFish,m,tint);
            moving.add(s.fishTail,m*trans(v(0,-.55,.071))*rz(.63f*sinf(4.26f*t+j)),tint);
            if(lead){
                illuminate(pos+Z*1.271,11.737f);
                moving.add(s.halo,trans(xy(pos)+Z*(waterZ+.256f))*rz(t*.31)*scale(5.39f+.411f*sinf(t*3.56f)));
                for(int n=0;n<4;n++){
                    V q=pos+Z*(2.14f+n*1.32f);
                    moving.add(s.starDust,trans(q)*scale(.149f+.029f*n));
                }
            }
        }
        float since=time-docks.lit;
        if(since>=0&&since<1.89f&&docks.lanterns>0){
            float u=clamp(since/1.89f);V q=lampPoint(docks.lanterns-1)+Z*(17.f*u*u);
            moving.add(s.nightLamp,trans(q)*rz(t*.571)*scale(6.11f*(1-.81f*u)));
            illuminate(q,9.1f*(1.-u));
        }
        if(!gone(s.archID)){
            for(int j=-9;j<=9;j++){
                float d=j*5.37f;
                for(int side:{-1,1}){
                    // Pendulums pivot on the edge of the bridge deck. The
                    // short upper stem on nightLamp overlaps the dark cord.
                    V hook=town[s.archID].pos+v(side*5.34f,d,10.38f);
                    float drop=2.68f+.681f*cosf(d*.244f)+.236f*cosf(j*pi);
                    float gust=relaxed?0.f:.116f*sinf(d*.117f+t*1.43f)+.038f*sinf(2.13f*t-j);
                    M hinge=trans(hook)*ry(gust)*rx(.071f*side*cosf(.316f*d+(relaxed?0:t*1.691f)));
                    V q=pt(hinge,-Z*drop);
                    // The full lantern follows the duck under the deck. A
                    // silhouette cut here can leave half a glowing paper globe.
                    float depth=dotp(q-camera.eye,camera.forward);
                    float guard=1.18f+size*.159f;
                    float reveal=smooth(guard,guard+size*.223f+1.74f,depth);
                    if(reveal>.007f){
                        float bulb=1.797f*reveal;
                        float cord=drop-.716f*bulb;
                        moving.add(s.gallery.cord,hinge*trans(-Z*cord)*scale(v(5.27f*reveal,5.27f*reveal,cord)));
                        moving.add(s.nightLamp,hinge*trans(-Z*drop)*scale(bulb));
                    }
                }
            }
        }
    }
    float ending=time-docks.firework;
    if(ending>=0&&ending<9.f){
        for(int k=0;k<12;k++){
            float u=(ending-.511f*k)/2.28f;if(u<.0f||u>=1.f)continue;
            float rad=4.f+12.f*sinf(k*6.7f)*sinf(k*6.7f);
            V q=driftRoute[6]+v(31.7f*cosf(k*2.29f),34.7f*sinf(k*1.83f),waterZ+24+12*sinf(k*3.624f)+14*u-17*u*u);
            float light=1-smooth(.51f,.99f,u);
            moving.add(s.glowTrail[k%3],trans(q)*rz(k+u*.91f)*scale(std::max(.03f,rad*smooth(.0,.59,u))),
                V4{light,light,light,1});
        }
    }
    if((amongTrees()||inYard()||inWater())&&size<37.f){
        float width=inWater()?52.f:inYard()?2.47f:11.5f;
        V anchor=inWater()?v(0,0,waterZ):inYard()?v(0,-7.62,0):v(-33,-6,0);
        if(inWater())anchor=xy(p)+Z*waterZ;
        for(int k=0;k<61;k++){
            float a=k*2.39996f;
            V start=anchor+heading(a)*width*sqrtf((k+.1f)/61.f);
            start.z=ground(start.y);
            V q=goldV(start,t*.439f+k*.31435f,width*.084f)+Z*(.481f+width*.119f*(1+sinf(k*2.46f+t*.73f)));
            float r=(.0037f+.00142f*width)*(.78f+.71f*sinf(k*4.38f+t*2.44f));
            moving.add(s.starDust,trans(q)*scale(r));
        }
    }
}
}
