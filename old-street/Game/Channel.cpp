#include "World.hpp"
#include "Craft.hpp"
namespace alley {
void Scene::channel(){
    // Keep the near edge vertex-for-vertex aligned with the original river mesh.
    secondShore=model([&]{
        Mat m(0x3b8aa3,Water,7.4,.18,.175);
        grid(v(-552,295.45,waterZ-.035),X*1104,Y*1118,343,144,m,Z);
        grid(v(-552,1413.45,waterZ-.035),X*1104,Y*1322,343,22,m,Z);
        for(int side:{-1,1}){
            grid(v(552*side,89.45,waterZ-.035),X*(1756*side),Y*206,33,103,m,Z);
            grid(v(552*side,295.45,waterZ-.035),X*(1756*side),Y*1118,33,144,m,Z);
            grid(v(552*side,1413.45,waterZ-.035),X*(1756*side),Y*1322,33,22,m,Z);
        }
        grid(v(-2078,-1851,waterZ-1.23),X*4156,Y*1941,15,16,m,Z);
    });
    karst();
    pier();
    routeArt();
}
void Scene::karst(){
    Random rng{3747619};
    // Terraced limestone islands. Every cliff is assembled once and reused in several
    // orientations. Heights are independent of widths to break up the distant skyline.
    int stacks[7];
    for(int j=0;j<7;j++){
        stacks[j]=model([&]{
            float lean=rng.rnd(-.31,.31),delta=rng.rnd(0,tau);
            int n=25+j*2;
            // Preserve every shoreline vertex and the random stream used by
            // island() below. Only the seven shared upland profiles change.
            constexpr float radii[]={1.07f,.984f,.921f,.853f};
            constexpr float levels[]={-.164f,.008f,.018f,.053f,.159f,.294f,.459f,.615f,.752f,.868f,.932f};
            // Broad headlands, stepped shoulders and narrower limestone teeth.
            constexpr float profile[7][7]={
                {.774f,.705f,.630f,.569f,.489f,.411f,.293f},
                {.679f,.522f,.409f,.359f,.291f,.214f,.118f},
                {.778f,.691f,.601f,.466f,.431f,.367f,.247f},
                {.720f,.655f,.487f,.361f,.324f,.287f,.201f},
                {.709f,.567f,.528f,.486f,.441f,.326f,.193f},
                {.780f,.732f,.651f,.469f,.310f,.176f,.110f},
                {.714f,.604f,.478f,.429f,.403f,.335f,.245f}
            };
            V layer[12][39],norm[12][39];
            int tone[12][39];
            int turn=(j*5+2)%n;
            V crest=heading(tau*turn/n)*(profile[j][6]*.62f);
            for(int i=0;i<n;i++){
                float a=tau*i/n,stretch=1+.119*sinf(5*a+delta)+.083*sinf(8*a+delta*2)+.099*cosf(a*3+delta);
                float flank=1+.113f*cosf(2*a+delta)+.066f*sinf(3*a-delta)+.042f*sinf(5*a+delta);
                float lift=.116f*cosf(a+delta)+.035f*sinf(2*a+delta)+.032f*cosf(3*a+delta*.82f);
                float previous=0;
                for(int k=0;k<11;k++){
                    float z=levels[k],grain=rng.rnd(.92,1.04),radius,rise;
                    if(k<4){
                        radius=radii[k]*stretch*grain;
                        rise=(.052*cosf(a*3+delta)+.028*sinf(9*a))*sinf(pi*z);
                    }else{
                        float slope=mix(stretch,flank,.41f+.59f*smooth(.053f,.62f,z));
                        // Runnels run down the wall, breaking at each shelf.
                        float flute=.045f*sinf(9*a+1.51f*z+delta)+.034f*cosf(13*a-.85f*z);
                        slope+=.042f*cosf(3*a+delta+z*2.54f)+.41f*(grain-.98f)+flute;
                        radius=std::min(previous-.009f,profile[j][k-4]*slope);
                        rise=lift*2.85f*(z-.053f)*(1.f-z);
                    }
                    previous=radius;
                    V base=heading(a)*radius+X*(z*lean)+Y*(.057*sinf(z*7.25));
                    layer[k][i]=base+Z*(z+rise);
                }
                // Fold opposite sides onto the same short ridgeline. One
                // original radius draw remains at the old zero-radius tip.
                rng.rnd(.92,1.04);
                int d=(i+n-turn)%n;
                float u=cosf(tau*std::min(d,n-d)/n);
                layer[11][i]=v(lean,.057f*sinf(7.25f),1.f-.005f*(1.f-u))+crest*u;
                norm[11][i]=Z;
                tone[11][i]=blend(0x4c713b,0x8a9651,.48f+.24f*u);
            }
            for(int k=0;k<11;k++)for(int i=0;i<n;i++){
                int v2=(i+1)%n;
                V a=layer[k][i],b=layer[k][v2],c=layer[k+1][v2],d=layer[k+1][i];
                float chip=rng.rnd(.26,.997),seed=rng.rnd(.0,.57);
                if(k<3){
                    V normal=unit(crossp(d-a,b-a));
                    if(dotp(normal,heading((i+.5)*tau/n))<0)normal=-normal;
                    int green=blend(0x144b47,0x829547,clamp(seed+normal.z*.28+k*.022));
                    Mat surface=k==1?Mat(0xdcecd9,Wake):k==2?Mat(0xdcc08a,Grit,.113):Mat(green,Landscape,.23);
                    quad(a,b,c,d,surface,normal);
                    continue;
                }
                // Share the light and colour across cell edges. The lower
                // shelves and shallow ledges carry moss, the steep faces show rock.
                V normal=unit(crossp(d-layer[k-1][i],b-layer[k][(i+n-1)%n]));
                float angle=tau*i/n;
                if(dotp(normal,heading(angle))<0)normal=-normal;
                norm[k][i]=normal;
                float fold=.48f+.24f*cosf(3*angle+delta+.95f*a.z)+.16f*sinf(2*angle-delta);
                float moss=clamp(.79f*smooth(.46f,.86f,normal.z)+.78f*smooth(.78f,.944f,a.z)
                                 +.69f*(1-smooth(.109f,.344f,a.z))+.24f*(fold-.32f));
                int rock=blend(0x475967,0xb5ad99,clamp(.086f+.76f*fold+.105f*chip));
                int green=blend(0x245747,0x91a350,clamp(.085f+.51f*fold+.26f*a.z+.12f*seed));
                tone[k][i]=blend(rock,green,moss);
            }
            auto point=[&](int k,int i){
                V p=layer[k][i];
                return vertex(p,norm[k][i],uv(4.6f*p.x+1.7f*p.z,-4.6f*p.y-3.9f*p.z),
                              Mat(tone[k][i],Landscape,1.f,204.f/255.f).edge(1.f));
            };
            for(int k=3;k<11;k++)for(int i=0;i<n;i++){
                int next=(i+1)%n;
                uint32_t base=point(k,i);
                point(k,next);point(k+1,next);point(k+1,i);
                quadI(base,base+1,base+2,base+3);
            }
            // Broad crowns at the breaks in the ridge. They stay part of a
            // single island draw. The lower skirt enters the actual slope.
            Random cluster{uint32_t(89661+j*149)};
            for(int group=0;group<6;++group){
                int level=group==0?10:group<3?9:group==3?7:4;
                int root=(turn+group*n/6)%n;
                for(int nudge:{-1,0,1}){
                    int i=(root+n+nudge)%n;
                    V a=layer[level][i];
                    float wide=cluster.rnd(.048f,.119f),lift=cluster.rnd(.026f,.067f);
                    if(nudge){wide*=.71f;lift*=.78f;}
                    V top=a+Z*lift;
                    int tone=blend(0x26513a,0x7e9e48,cluster.rnd(.12f,.97f));
                    Mat leaf=Mat(tone,Landscape,1.f,205.f/255.f).edge(1.f);
                    V vtx[5];
                    for(int t=0;t<5;++t)
                        vtx[t]=a+heading(t*tau/5+delta)*wide*cluster.rnd(.68f,1.09f)+Z*lift*cluster.rnd(-.22f,.38f);
                    uint32_t first=vertex(top,Z,top.xy,leaf);
                    vertex(a-Z*(lift*.92f),-Z,a.xy,leaf.tint(.52f));
                    for(int t=0;t<5;++t){
                        auto p=vtx[t]; V nrm=unit(p-a+Z*.02f);
                        vertex(p,nrm,p.xy,leaf.tint(.75f));
                    }
                    for(int t=0;t<5;++t){
                        uint32_t a=first+2+t,b=first+2+(t+1)%5;
                        triI(first,b,a);triI(first+1,a,b);
                    }
                }
            }
        });
    }
    auto island=[&](V pos,float r,float h,bool spire=false){
        int type=rng.integer(7);
        float yaw=rng.rnd(0,tau);
        M at=pose(pos,yaw)*scale(v(r,r*rng.rnd(.73,1.14),h));
        Draws& list=spire?spires:archipelago;
        list.add(stacks[type],at);
        if(spire||h<17.f)return;
        for(int i=0;i<6;i++){
            float a=i*tau/6+rng.rnd(-.179,.178);
            V t=pos+heading(a)*rng.rnd(.473,.677)*r;
            float factor=rng.rnd(.17,.51);
            list.add(stacks[(type+i)%7],pose(t,a)*scale(v(r*factor,r*factor,h*factor*rng.rnd(.41,.97))));
        }
        for(int j=0;j<5;j++){
            V q=pos+heading(j*2.23)*r*.571;
            list.add(woodland[rng.integer(5)],pose(q+Z*h*.017,j*1.21)*scale(rng.rnd(.587,1.14)*std::min(5.f,r*.051f)));
        }
    };
    for(int side:{-1,1}){
        for(int j=0;j<15;j++){
            float y=413+j*64.3f;
            float r=rng.rnd(22,93);
            island(road(side*(587+r*1.16+rng.rnd(-12,74)),y),r,rng.rnd(39,171));
        }
        for(int j=0;j<24;j++){
            float y=204+j*71.23f;
            island(road(side*rng.rnd(831,1198),y),rng.rnd(146,252),rng.rnd(91,271),true);
        }
        for(int j=0;j<12;j++){
            float x=side*(181+j*36.33);
            island(road(x,268+rng.rnd(-25,6)),rng.rnd(22,49),rng.rnd(28,91));
        }
    }
    for(int j=-11;j<=11;j++){
        float r=rng.rnd(23,88);
        V pos=road(j*58,1297+r*1.5+rng.rnd(0,37));
        island(pos,r,rng.rnd(55,149));
    }
    for(int j=-11;j<=11;j++){
        island(road(j*112,rng.rnd(1574,1938)),rng.rnd(153,292),rng.rnd(121,326),true);
    }
    // Wide openings for every boat in the narrows, including the moving bridge.
    for(int side:{-1,1})for(int j=0;j<12;j++){
        float y=256+j*11.6f;
        float t=smooth(279,452,y);
        float x=passX*(1-t)+side*(mix(78,554,t)+52);
        island(road(x,y),rng.rnd(11,24),rng.rnd(19,41));
    }
}
}
