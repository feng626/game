#include "World.hpp"
namespace alley {
namespace {
Mat asphalt(0x898078,Tarmac,4.12f,.84f),stoneSt(0xc5b99c,Paving,2.53f,.78f),
 cobbles(0xb39f87,Brick,2.46f,.91f),earth(0x877353,Grit,3.66f,.95f),
 turf(0x909247,Grit,4.35f,.92f),linePaint(0xe3ce9b,Paving,2.42f,.91f);
}
void Scene::terrain(){
    Random g{82545};
    auto edge=[&](float x0,float y0,float x1,float y1,float z,Mat finish){
        V a=road(x0,y0,z),d=road(x1,y0,z),u=road(x0,y1,z),b=road(x1,y1,z);
        V n=unit(crossp(d-a,u-a));if(n.z<0)n=-n;
        quad(a,d,b,u,finish,n);
    };
    part([&]{
        // Unbroken paving under the moving buildings. Changes of slope are mesh edges.
        float cut[]={-122,-79,-.023f,.005f,.5f,1.1f,20.1f,24.5f,77,86,90};
        for(int i=0;i<10;i++){
            float y=cut[i],end=cut[i+1];
            V a=road(-189,y,-.031),b=road(-189,end,-.031);
            grid(a,X*378,b-a,62,std::max(2,int(end-y)/3),i>=8?stoneSt:asphalt);
            for(float d:{-1.f,1.f}){
                float x0=std::min(d*151,d*200),x1=std::max(d*151,d*200);
                edge(x0,y,x1,end,-.025f,earth);
                if(i<8)edge(x0,y,x1,end,-.018f,turf);
            }
        }
        edge(-170,-118,170,townSouth,-.016,turf);
        for(int i=0;i<7;i++){
            float x[]={-151,-120,-86,-54,-23,12,47,89};
            edge(x[i],townSouth-1,x[i+1]-.27,townSouth+1,-.012,stoneSt);
        }
        // Stone aprons to either side of the downhill shops.
        for(int side:{-1,1}){
            float x0=side*3.99f,x1=side*14.f;
            edge(x0,25.f,x1,60.72f,.002,stoneSt);
            edge(side*4.11f,25.04f,side*4.17f,60.69f,.008,asphalt);
            for(int i=0;i<36;i++){
                V a=road(x0,25.34+i*.99,.018);
                at(trans(a)*rx(descent(a.y)),[&]{
                    block(O,v(.178,1.002,.084),stoneSt.tint(g.rnd(.79,1.16)),.006);
                    if(i%4==0){
                        block(v(-side*.19,0,-.009),v(.21,.49,.034),tire(0x443636));
                        for(int j=0;j<6;j++)block(v(-side*.19,-.19+j*.073,.018),v(.21,.041,.018),steel(0x726456,.74));
                    }
                });
            }
            for(int j=0;j<25;j++){
                float x=(6.21f+5.74f*j)*side;
                edge(x,16.05,x+side*5.71,19.69,.006,stoneSt);
                if(j>1)edge(x,24.78,x+side*5.71,25.98,.006,stoneSt);
                edge(x,69.44,x+side*5.71,78,.001,stoneSt);
            }
            for(int j=0;j<31;j++){
                float x=side*(6.45f+4.69f*j);
                edge(x,21.97,x+side*2.14f,22.05,-.0005f,linePaint);
            }
        }
        // Continue Street's wearing course beyond the bus crossing. The
        // broad subgrade is 31 mm below the wheels and the loose produce.
        edge(-4.94f,24.50f,4.94f,25.f,-.001f,asphalt);
        edge(-4.f,25.f,4.f,60.72f,-.001f,asphalt);
        for(int side:{-1,1})
            edge(side*3.34f,23.f,side*4.94f,24.5f,-.001f,asphalt);
        // Follow the change of grade exactly. The road wearing course under
        // these bars is at -1 mm. End the first row clear of the raised kerbs.
        constexpr float ink=.0011f;
        const Mat crossing=stone(0xdccfae);
        for(int j=-7;j<=7;j++){
            float x=j*.447f+.011f,l=x-.152f,r=x+.152f;
            // The downhill lane runs across the near row at 20.765.
            // Tyre polish is confined to the paint under the curbside tread.
            float tread=20.765f-1.026f;
            float a=tread-.094f-(j%3)*.007f,b=tread+.096f+(j%4)*.005f;
            bool stop=abs(j)==5;
            Mat worn=crossing.tint(stop?.71f:.855f+(j%3)*.02f);
            edge(l,19.536f,r,a,ink,crossing);
            if(stop||j==1){
                // A chipped edge in the stripe, open to the road beneath.
                float e=j<0?l:r,u=j<0?r:l;
                float mid=mix(a,b,.57f),nick=mix(e,u,stop?.38f:.21f);
                V n=unit(v(0,.145f,1)),c=road(nick,mid,ink);
                V p=road(u,a,ink),q=road(u,b,ink);
                tri(p,road(e,a,ink),c,worn,n);
                tri(p,c,q,worn,n);
                tri(q,c,road(e,b,ink),worn,n);
            }else edge(l,a,r,b,ink,worn);
            edge(l,b,r,20.10f,ink,crossing);
            edge(l,20.10f,r,20.23f,ink,crossing);
            edge(l,24.f,r,24.48f,ink,crossing);
        }
        // The two short returns sit on Street's lower transverse paving
        // (-9 mm). Leave the centre of the junction clear for rolling food.
        Mat ochre(0xc79a4e,Paving,1.47f,.92f);
        for(float s:{-1.f,1.f}){
            auto stripe=[&](float x0,float x1,float y0,float y1){
                edge(s*x0,y0,s*x1,y1,-.0067f,ochre);
            };
            stripe(3.83f,3.94f,20.24f,20.92f);
            stripe(3.83f,3.94f,21.15f,21.98f);
            stripe(3.45f,3.83f,21.87f,21.98f);
        }
        for(int j=0;j<12;j++){
            float first=26.2+j*2.78;
            edge(-.052f,first,.052f,first+1.16f,.0028f,linePaint);
        }
        // Tramway. The two pairs of rails follow the actual tracks of the passing tram.
        for(int sign:{-1,1}){
            float y=65.08f+1.65f*sign;
            edge(-113.7,y-1.05f,113.7,y+1.05f,-.0165f,cobbles);
            for(float side:{-1.f,1.f}){
                float yc=y+.65f*side;
                edge(-113.7,yc-.127f,113.7,yc+.127f,.0007f,steel(0x5d5145,.56));
                edge(-113.7,yc-.06f,113.7,yc+.06f,.013,steel(0xb9b5af,.23));
            }
            for(int j=0;j<14;j++){
                float x=j*15.72f-108.4f;
                edge(x-.03,y-1,x+.03,y+1,.001,Mat(0x6e5241,Timber));
            }
        }
        // Broad clock square. Alternating radial pieces, stone inlays and a brass meridian.
        for(int i=0;i<64;++i){
            V a=v(signalX,signalY),n=heading(i*tau/64),m=heading((i+1)*tau/64);
            auto atRadius=[&](V d,float r){V q=a+d*r;return road(q.x,q.y,.021f);};
            Mat c=stoneSt.tint(g.rnd(.83,1.04));
            tri(atRadius(n,0),atRadius(m,5),atRadius(n,5),c);
            float radii[]={5,5.26,8.46,8.67,11.93,12.33,13.46};
            for(int j=0;j<6;j++){
                float u=radii[j],w=radii[j+1];
                quad(atRadius(n,u),atRadius(n,w),atRadius(m,w),atRadius(m,u),
                     j%2==0?stone(0x745a48):c.tint(g.rnd(.88,1.07)),unit(v(0,.25,1)));
            }
        }
        // Highland side streets, squares and small gardens.
        for(int s:{-1,1})for(int col=0;col<13;col++)for(int row=0;row<12;row++){
            float x=s*(16.54f+9.18f*col+5.56f*(col/3));
            float y=row<8?11.83f-row*10.13f-(row/2)*5.02f:29.21f+(row-8)*9.49f;
            if(row==11)y=54.16f;
            if(row==10)y=46.36f;
            if(fabsf(x-signalX)<17.3f&&fabsf(y-signalY)<18.f)continue;
            if(y>22&&fabsf(x-bridgeX)<9.2f)continue;
            if(s<0&&col<4&&row<4){
                float lane=-135.f+(4*col+row)*18.f;
                edge(lane-7.4f,-96.48f,lane+7.4f,-85.8f,-.005f,cobbles);
                continue;
            }
            if(row==1||row==0){
                for(int n=1;n<6;n++){
                    float split[]={-4.221f,.005,.5f,1.1f,5.71f,6.18f};
                    float left=row==1?split[n-1]:7.03f,right=row==1?split[n]:16.12f;
                    if(row==0&&n!=1)continue;
                    edge(x-4.52f,left,x+4.52f,right,-.003f,cobbles);
                }
            }else edge(x-4.55f,y-4.27f,x+4.55f,y+(row>=10?3.42f:4.28f),-.008f,((row+col)%6==0?turf:stoneSt).tint(g.rnd(.87,1.01)));
        }
        for(auto& s:sites)if(s.kind==K::Tree&&s.base.y<17){
            V q=s.base;
            // The tree outside the studio stands in the road. Start its
            // bed at the grade break, 1.5 mm above Street's wearing course.
            if(treeID[0]>=0 && &s==&sites[treeID[0]])
                edge(q.x-.43f,1.1f,q.x+.45f,q.y+.491f,.0005f,earth);
            else edge(q.x-.43f,q.y-.49f,q.x+.45f,q.y+.491f,.118f,earth);
        }
        edge(-14,-5.89,14,-.005,-.019f,cobbles);
        for(float side:{-1.f,1.f}){
            // Narrow riverside footpaths continue under the approach spans.
            edge(side*150,69.f,side*156.f,77,-.003f,stoneSt);
        }
        // Paving slabs at the water's edge.
        for(int j=-39;j<=39;j++){
            float x=j*4.08f;
            edge(x,78.06f,x+4.06f,85.99,-.008f,stoneSt.tint(g.rnd(.86,1.04)));
            edge(x,85.84f,x+4.066,85.99,.002f,linePaint);
            edge(x,86.02f,x+4.06,90,-.008,cobbles.tint(g.rnd(.8,1.02)));
            for(int k=0;k<4;k++){
                V p=road(x+.508f+1.02*k,86.13f);
                at(trans(p)*rx(descent(p.y)),[&]{
                    block(O,v(1.005,.258,.096),stoneSt.tint(.79),.008);
                });
            }
        }
    });
    // A lower water plane reaches past the playable area in every direction.
    waterMesh=model([&]{
        grid(v(-552,89.45,waterZ-.035f),X*1104.f,Y*206.f,343,103,Mat(0x3b8aa3,Water,7.4,.18,.175),Z);
    });
    still(waterMesh);
}

void Scene::backdrop(){
    Random g{114739};
    // On the far bank east of the bridge landing. The channel runs along +Y.
    const V quayHead=v(bridgeX+10.f,244.f,waterZ+11.2f);
    // The opposite bank is real geometry so parallax is retained from the deck of a ship.
    part([&]{
        for(int j=-64;j<64;j++){
            float x0=j*6.f,x1=x0+6;
            if(fabsf(x0+3-passX)<87)continue;
            auto bank=[&](float x,float lift,float y){
                float offset=4.1f*sinf(x*.065f)+1.06f*sinf(x*.51f);
                return v(x,218+offset+y,waterZ+lift);
            };
            quad(bank(x0,-1,0),bank(x1,-1,0),bank(x1,3.4,2.85),bank(x0,3.4,2.85),cobbles);
            quad(bank(x0,3.4,2.85),bank(x1,3.4,2.85),bank(x1,4.95,21),bank(x0,4.95,21),turf);
        }
        // A shipyard derrick on the permanent bank. It is separate from all
        // edible shore cranes, the red arch and the two navigable light towers.
        Mat rails(0xa62f20,WornSteel,3.48f,.64f,.23f),iron(0x32494c,WornSteel,3.1f,.72f,.18f),
            signal(0xf4d79a,Plaster,4.2f),pier=stone(0x857a67,5.4f);
        block(quayHead-Z*8.4f,v(21.8,17.8,16.8),pier);
        block(quayHead-Z*.49f,v(22.4,18.4,1.02),stone(0xd0b898,4.2f));
        for(int i=-2;i<=2;i++){
            block(quayHead+v(4.71*i,-8.94,-5.63),v(1.27,.95,11.5),iron);
            block(quayHead+v(10.92,3.61*i,-5.63),v(.93,1.16,11.5),iron);
        }
        at(trans(quayHead)*rz(.31f),[&]{
            // Broad trestle and rotating house. Light and dark planes stay
            // readable across the river without relying on fine wire detail.
            for(int s:{-1,1}){
                for(int k:{-1,1}){
                    V foot=v(k*6.94,s*5.48),top=v(k*3.21,s*3.08,20.1);
                    beam(foot,top,2.11f,1.82f,iron);
                    beam(foot+Z*1.1f,top-X*(6.42f*k),.74f,.82f,rails);
                }
            }
            block(Z*20.34f,v(10.43,9.95,2.1),rails);
            cyl(Z*22.06f,4.13f,1.56f,iron,12);
            block(v(-5.2,0,23.52),v(20.4,6.96,1.54),rails);
            block(v(-10.1,0,26.38),v(9.86,6.15,4.36),iron);
            block(v(-10.1,0,28.74),v(10.34,6.58,.48),signal);
            block(v(1,-3.54,26.74),v(5.63,3.16,5.08),signal);
            block(v(1,-3.56,27.38),v(5.75,3.26,1.98),iron);
            block(v(1,-3.54,29.49),v(6.32,3.75,.52),rails);
            // The jib stops west of the channel centre. Stow the tackle at
            // the nose so no post or cable descends into the water.
            V root=Z*24.11f,tip=v(56.4,0,36.55);
            for(int s:{-1,1}){
                V y=Y*(s*2.06f),mast=v(-4.38,s*2.06,43.26);
                beam(root+y,mast,1.11f,1.08f,rails);
                beam(mast,v(-14,s*2.06,28.52),.82f,.8f,iron);
                rod(mast,tip+y+Z*2.65f,.195f,iron,5);
                rod(mast,mix(root,tip,.54f)+y+Z*3.29f,.181f,iron,5);
                V a=root+y,b=tip+y,c=a+Z*4.32f,d=b+Z*2.65f;
                beam(a,b,.87f,1.06f,rails);
                beam(c,d,.88f,.81f,rails);
                beam(a,c,.78f,.72f,rails);
                for(int j=0;j<10;j++){
                    float l=.1f*j,h=.1f*(j+1);
                    beam(mix(j%2?c:a,j%2?d:b,l),mix(j%2?a:c,j%2?b:d,h),.47f,.48f,
                         j==8?signal:rails);
                }
            }
            for(int j=0;j<=5;j++)block(mix(root,tip,.2f*j),v(.82,4.16,.82),iron);
            beam(v(-4.38,-2.06,43.26),v(-4.38,2.06,43.26),.93f,.91f,rails);
            block(tip+Z*1.19f,v(3.07,5.06,3.71),signal);
            for(int s:{-1,1})rod(tip+Y*s,tip+Y*s-Z*3.8f,.19f,iron,5);
            block(tip-Z*4.01f,v(2.44,3.33,1.79),rails);
        });
    });
    // Terraces retreat from the playable bank. Elevations vary continuously around the river,
    // avoiding a bright seam between neighboring mountain strips when the lens is high.
    for(int edge=0;edge<4;edge++){
        const int sign=edge%2?1:-1;
        auto hill=[&](float x,float depth){
            float a=x+67.927f*edge+.23f*depth;
            float ridge=.47f+.19f*sinf(a*.044f)+.25f*cosf(a*.027f+edge)+.04f*sinf(a*.281f);
            float relief=3.77f*sinf(a*.073f+depth*.122f)+1.86f*cosf(a*.212f-depth*.122f)+
                .97f*sinf(a*.133f+depth*.337f)+.31f*cosf(a*.777f+depth*.32f);
            float base=edge<2?(sign<0?townSouth-2.f:224.f):152.f*sign;
            float y=base+sign*depth;
            float up=smooth(-6,112,depth);
            float z=edge==1?-14.f:edge==0?.0:ground(x);
            if(edge>=2&&x>190)z=mix(z,-14.f,smooth(190,230,x));
            float bank=edge>=2?(1.f-smooth(80,118,x))+smooth(189,237,x):1.f;
            float rise=up*(24+58*ridge)+relief*smooth(.1,34,depth);
            float taper=smooth(109,192,depth);
            z+=rise*(.16f+.84f*bank)*(1.-taper)-7*taper-2.3f;
            if(edge>=2)z-=smooth(80,94,x)*(1-smooth(195,219,x))*11.f*(1-smooth(28,147,depth));
            if(edge>=2&&depth>83){
                float seal=smooth(83,168,depth);
                z+=seal*(19.0f+4.1f*sinf(x*.057)+1.33f*cosf(x*.193));
            }
            V q=edge<2?v(x,y,z):v(y,x,z);
            if(q.y>=216){
                float a=smooth(286,456,q.y);
                float coast=fabsf(q.x-passX*(1-a))-mix(82.f,558.f,a);
                q.z=mix(waterZ-7.57f,q.z,smooth(-1.05f,21.f,coast));
            }
            return q;
        };
        part([&]{
            // The mouth flares faster than 4 m per metre north. Measure roughly
            // perpendicular to the bank, or a whole hillside fits in one grid row.
            auto inset=[](V p){
                float f=clamp((p.y-286.f)/170.f),a=f*f*(3-2*f);
                float coast=fabsf(p.x-passX*(1-a))-mix(82.f,558.f,a);
                float rate=(476.f+(p.x<0?passX:-passX))*(6.f/170.f)*f*(1-f);
                return coast/sqrtf(1+rate*rate);
            };
            // Render only. The planted hillside and its random stream still use hill().
            // Keep the final planted rows, with one saddle between the two groves.
            auto bluff=[&](float u,float f){
                V p=hill(u,f);
                if(p.y<=319.2f||p.z<=waterZ)return p;
                float open=smooth(324.25f,330.55f,p.y)*smooth(165,177,fabsf(p.x-20.f));
                float notch=smooth(126,134,-p.x)*(1-smooth(135,143,-p.x))*smooth(319.2f,324.1f,p.y);
                float amount=std::max(open,.74f*notch);
                if(amount<=0)return p;
                float d=std::max(0.f,inset(p));
                if(d>=25)return p;
                float roll=sinf(.081f*p.x+.053f*p.y)+.46f*sinf(.171f*p.x-.067f*p.y);
                float shelf=3.4f+1.4f*roll;
                float cap=waterZ+1+d*(1.91f+.37f*roll+1.25f*smooth(8,18,d))+7.9f*smooth(shelf,shelf+4.6f,d);
                p.z-=amount*std::max(0.f,p.z-cap);
                return p;
            };
            int n=39;
            for(int j=-121;j<121;j++)for(int m=0;m<n;m++){
                float t=m*5.01f,x=j*3.218f;
                int hue=blend(0x355137,0x71843b,.42+.21*sinf(x*.116)+.19*sinf(x*.028f+t*.124f));
                auto corner=[&](float u,float f){
                    V p=bluff(u,f);
                    V r=bluff(u+2,f)-bluff(u-2,f),w=bluff(u,f+2)-bluff(u,f-2);
                    V norm=unit(crossp(r,w));if(norm.z<0)norm=-norm;
                    V2 map=flat(p,Z);
                    int tint=hue;
                    if(p.y>279){
                        float d=inset(p),h=p.z-waterZ;
                        // Unroll the steep face into V. Shared corners keep the same
                        // coordinates all the way from the wet toe to the green ridge.
                        map.y+=.86f*smooth(279,307,p.y)*(1-smooth(9,32,d))*std::min(0.f,h-67.f);
                        if(d>-6&&d<25){
                            float seam=sinf(.109f*p.x+.054f*p.y+.13f*h);
                            int rock=blend(0x645847,0x8a795e,.51f+.31f*seam+.16f*sinf(.45f*h+.061f*p.x));
                            rock=blend(0x42443e,rock,smooth(.8f,13,h));
                            float moss=smooth(5,17,d+2.3f*seam)*(.54f+.46f*smooth(.17f,.64f,norm.z));
                            rock=blend(rock,0x55663c,moss);
                            tint=blend(hue,rock,smooth(283,305,p.y)*(1-smooth(8,25,d)));
                        }
                    }
                    return vertex(p,norm,map,Mat(tint,Landscape,6.59f,.97f));
                };
                uint32_t k=corner(x,t);
                corner(x+3.218f,t);
                corner(x+3.218f,t+5.01f);
                corner(x,t+5.01f);
                quadI(k,k+1,k+2,k+3);
            }
            if(edge>=2){
                // Fishing village outside the manoeuvring basin. The first
                // three terraces match the shallows in Street.metal. Keep
                // the original terrain mesh and random sequence untouched.
                Random bay{unsigned(18209+edge)};
                auto lip=[&](float y){
                    return 191.f+6.8f*sinf(.087f*y+sign)+3.4f*cosf(.167f*y-.79f*sign);
                };
                auto beach=[&](float y,int i){
                    constexpr float depth[]={-4.5f,0.f,3.8f,9.6f,21.f,36.f,61.f,89.f};
                    constexpr float rise[]={-3.f,.03f,.72f,1.85f,4.1f,7.4f,10.8f,-6.4f};
                    float a=smooth(0,23,depth[i]);
                    float wave=1.62f*sinf(y*.227f+depth[i]*.117f)+.89f*cosf(y*.371f+sign);
                    float z=rise[i]+a*wave+(.084f+.045f*i)*sinf(y*.627f+sign+i);
                    return v(sign*(lip(y)+depth[i]+wave*a),y,waterZ+z);
                };
                Mat wet(0xbe9972,Grit,3.9f,.87f),sand(0xe5c691,Grit,4.8f,.9f);
                Mat moss(0x788746,Landscape,6.1f,.84f),slate(0x82684f,Paving,5.7f,.84f);
                for(int j=0;j<52;j++)for(int i=0;i<7;i++){
                    float y=85.f+2.72f*j;
                    V a=beach(y,i),b=beach(y,i+1),c=beach(y+2.72f,i+1),d=beach(y+2.72f,i);
                    Mat layer=i<2?wet:i<4?sand:moss;
                    layer=layer.tint(.954f+.064f*sinf(.62f*j+.24f*i));
                    if(sign<0)std::swap(d,b);
                    quad(a,b,c,d,layer);
                }
                // Broken granite at the headlands. The dark band at the foot
                // is wet. A flat, sunlit top catches the eye above the water.
                for(int j=0;j<48;j++){
                    float y=bay.rnd(95,214),h=bay.rnd(.53f,3.37f);
                    if(y>121&&y<185)continue;
                    float r=bay.rnd(1.63f,4.78f);
                    V foot=v(sign*(lip(y)+bay.rnd(-4.f,15.f)),y,waterZ-.7f);
                    float phase=bay.rnd(.0f,tau);
                    V a[7],b[7],tip=foot+v(bay.rnd(-.7f,.7f),bay.rnd(-.7f,.7f),h*1.3f);
                    Mat tint=slate.tint(bay.rnd(.79f,1.28f));
                    for(int k=0;k<7;k++){
                        V dir=heading(phase-tau*k/7)*r*bay.rnd(.78f,1.24f);
                        a[k]=foot+dir-Z*.84f;
                        b[k]=tip+dir*.76f-Z*(h*bay.rnd(.02f,.41f));
                    }
                    for(int k=0;k<7;k++){
                        int n=(k+1)%7;
                        quad(a[k],a[n],b[n],b[k],tint);
                        tri(b[k],b[n],tip,tint.tint(1.31f));
                    }
                }
                // Three timber landings, tiled lofts and a drying rack. The
                // roofs have different ridge heights on the two banks.
                Mat pile=wood(0x623a26,2.7f),joist=wood(0xb56532,2.9f),white(0xffe4b6,Plaster,3.9f);
                Mat port=window(0x19454a),seal(0xcb4826,Plaster,4.7f),blue(0x246863,Jade,3.f);
                for(int j=-1;j<=1;j++){
                    float y=151.f+17.13f*j+sign*4.8f;
                    float far=lip(y)+(j==0?-4.5f:j==sign?6.85f:2.4f);
                    float level=3.42f+.42f*j*sign;
                    at(basis(-Y*sign,X*sign,Z,v(sign*far,y,waterZ+level))*rz(j*.189f+.079f*sign),[&]{
                        block(v(0,.6,-.25),v(13.4f,13.55f,.5f),joist);
                        for(int side:{-1,1}){
                            for(int k=-1;k<2;k++)block(v(side*5.89,k*5.46,-2.94),v(.51,.51,6.4),pile);
                            beam(v(side*5.89,-5.46,-3.04),v(side*2.19,-5.46,-.27),.42f,.42f,pile);
                        }
                        block(v(0,-5.49,-2.87),v(.52,.52,6.2),pile);
                        if(!j){
                            block(v(0,11.7,-.48),v(4.6,11.8,.83),pile);
                            for(int side:{-1,1})block(v(1.94*side,13,-2.4),v(.43,.43,4.45),pile);
                        }
                        float h=j==sign?10.2f:j==0?6.81f:5.64f;
                        Mat wall=j==sign?Mat(0xf9db9d,Plaster,2.8f):j==0?Mat(0xc75b30,Jade,4.23f):blue;
                        Mat tile(j==sign?0x22596a:j==0?0x463c37:0x9e4430,Roof,2.93f,.72f);
                        block(v(0,1.3,h*.5),v(10.5,9.1,h),wall);
                        for(int i=0;i<(j==sign?2:1);i++)for(int k=-1;k<=1;k++){
                            if(!k&&i==(j==sign?1:0))continue;
                            V c=v(k*3.24,-3.33,h-2.25-i*4.51);
                            block(c,v(2.24,.28,2.47),white);
                            block(c-Y*.175f,v(1.84,.15,2.03),port);
                            block(c-Y*.277f,v(.199,.15,2.11),joist);
                        }
                        // The front door opens onto a verandah. At water
                        // height it must read separately from the six panes.
                        Mat trim=j==sign?blue:white;
                        block(v(0,-3.46,1.86),v(2.53,.44,3.72),pile);
                        block(v(0,-3.71,1.77),v(2.18,.18,3.51),j==0?blue:joist);
                        for(int door:{-1,1})block(v(.528*door,-3.84,2.29),v(.84,.093,1.36),port);
                        block(v(0,-3.84,.45),v(2.06,.111,.21),trim);
                        block(v(0,-3.85,1.317),v(2.06,.111,.148),trim);
                        block(v(0,-4.01,3.84),v(2.84,1.78,.36),tile);
                        for(int side:{-1,1}){
                            block(v(side*5.18,-3.25,h*.5f),v(.47,.36,h),pile);
                            block(v(side*4.07,-5.91,1.43),v(4.8,.21,.26),trim);
                            block(v(side*4.07,-5.91,.68),v(4.8,.19,.19),pile);
                            for(int k=0;k<4;k++)
                                block(v(side*(1.84+k*1.49),-5.91,.79),v(.19,.19,1.59),pile);
                            V hook=v(side*4.65,-4.11,h-.68f);
                            rod(hook+Z*.96f,hook,.083f,pile,5);
                            ball(hook-Z*.38f,v(.452,.452,.623),Mat(0xed5425,HandPaint,1.64),7,5);
                            rod(hook-Z*.84f,hook-Z*1.44f,.143f,joist,6);
                            for(int w=0;w<2;w++){
                                V base=v(side*5.326,-1.24+w*4.65,h-2.24f);
                                block(base,v(.221,2.68,2.29),trim);
                                block(base+X*(side*.157f),v(.17,2.31,1.96),port);
                            }
                        }
                        // Staggered steps, a floating tire and mooring posts.
                        if(!j||j==-sign){
                            for(int k=0;k<6;k++)
                                block(v(0,-6.64-.68*k,-.27-.422*k),v(3.53,.87,.43),joist);
                            for(int d:{-1,1}){
                                V post=v(d*1.82,-9.92,-level-.91);
                                block(post+Z*1.95f,v(.413,.413,4.48),pile);
                                block(post+Z*4.28f,v(.477,.477,.3),white);
                            }
                            ring(v(-4.32,-6.31,-.994),Y,.967f,.229f,tire(),11,5);
                            rod(v(-4.31,-6.4,-.29),v(-4.31,-5.89,1.35),.086f,pile,5);
                        }
                        if(j==sign){
                            block(v(0,-3.9,5.37),v(11.98,2.1,.394),tile);
                            block(v(0,-4.93,5.21),v(12.05,.241,.297),trim);
                            for(int d:{-1,1}){
                                V post=v(d*4.91,-4.51,0);
                                block(post+Z*2.65f,v(.32,.32,5.3),pile);
                                beam(post+Z*4.27f,post+Z*5.23f-X*d*1.3f,.21f,.23f,joist);
                            }
                        }
                        block(v(0,-3.296,h+.39),v(11.4,.224,.274),pile);
                        block(v(0,-3.42,h+1.32),v(1.09,.4,1.1),trim);
                        block(v(0,-3.666,h+1.32),v(.79,.2,.81),port);
                        V crown=v(0,1.31,h+2.85f);
                        for(int side:{-1,1}){
                            V sideTop=crown+v(6.24*side,0,-2.84);
                            quad(crown-Y*5.79f,sideTop-Y*5.79f,sideTop+Y*5.79f,crown+Y*5.79f,tile,
                                 unit(v(.46*side,0,1)));
                            beam(sideTop-Y*5.86f,sideTop+Y*5.84f,.32f,.32f,pile);
                            tri(crown-Y*4.56f,v(0,-3.25,h-.03),sideTop-Y*4.56f,wall,-Y);
                            tri(crown+Y*4.54f,sideTop+Y*4.54f,v(0,5.85,h-.03),wall,Y);
                            beam(crown-Y*5.79f,sideTop-Y*5.79f,.31f,.38f,white);
                        }
                        beam(crown-Y*6,crown+Y*6,.41,.48,tile);
                        if(j==0){
                            for(int side:{-1,1})block(v(5.52*side,-5.93,3.5),v(.24,.24,7),pile);
                            rod(v(-5.52,-5.93,6.35),v(5.52,-5.93,6.35),.117f,pile,5);
                            for(int k=-2;k<=2;k++){
                                V a=v(k*2.18,-5.97,6.34f);
                                V b=a+v(sign*.38f,-.29f,-(k%2?2.31f:3.14f));
                                quad(a-X*.84f,b-X*.84f,b+X*.84f,a+X*.84f,k==0?blue:k%2?white:seal);
                            }
                        }
                    });
                }
            }
            if(edge==1){
                // On the north bank a tall bend in hill() can sit well above
                // the two actual triangles. Read this mesh's own diagonal.
                auto groundZ=[&](V p){
                    float u=p.x/3.218f,t=(p.y-224.f)/5.01f;
                    int j=int(floorf(u)),m=int(floorf(t));
                    u-=j;t-=m;
                    const auto* q=vertices.data()+beginIndex+4*((j+121)*n+m);
                    float a=q[0].p.z,b=q[1].p.z,c=q[2].p.z,d=q[3].p.z;
                    return u>=t?a+(b-a)*u+(c-b)*t:a+(d-a)*t+(c-d)*u;
                };
                Mat moss(0x687641,Landscape,5.1f,.96f),stone(0x897456,Landscape,5.7f,.97f);
                Mat wet(0x484941,Landscape,4.8f,.94f),bark(0x50392c,Bark,2.8f,.93f);
                // A slanted cap, warmer broken face and dark foot. Upper spurs
                // turn back into the bank. The lower ones spread below water.
                auto shelf=[&](V p,V side,V out,float w,float reach,float drop,bool low,bool rooted){
                    const V2 cut[]={uv(-.96f,-.31f),uv(.24f,-1),uv(.97f,-.15f),uv(.56f,.84f),uv(-.49f,.96f)};
                    V a[5],b[5],c[5];
                    for(int i=0;i<5;i++){
                        float u=cut[i].x,f=cut[i].y,s=sinf(.123f*p.x+2.21f*i);
                        auto point=[&](float x,float y,float z){return p+side*(w*x)+out*y-Z*z;};
                        a[i]=point(.79f*u+.053f*s,reach*.73f*f,.29f+.18f*s+.37f*std::max(0.f,f));
                        b[i]=point(.92f*u-.07f*s,reach*.91f*f,(.36f+.092f*s)*drop);
                        c[i]=point(low?1.02f*u+.056f*s:.64f*u,low?1.06f*reach*f:.22f*reach*f-2.4f,drop);
                    }
                    for(int i=0;i<5;i++){
                        int k=(i+1)%5;
                        float tone=.97f+.09f*sinf(.73f*p.y+2.64f*i);
                        tri(a[i],a[k],p+Z*.09f,(rooted?moss:stone).tint(1.07f*tone));
                        quad(b[i],b[k],a[k],a[i],stone.tint(tone));
                        quad(c[i],c[k],b[k],b[i],(low?wet:stone).tint((low?1.f:.81f)*tone));
                    }
                };
                // Preview the existing 445 samples without advancing g or
                // changing any instance. The yard relocation is south of here.
                Random survey=g;
                for(int i=0;i<445;i++){
                    float x=survey.rnd(-262,293),depth=survey.rnd(1,101);
                    V p=hill(x,depth);
                    if(p.z<waterZ+.078)continue;
                    survey.get();survey.get(); // species and heading
                    float size=survey.rnd(1.29f,2.77f);
                    if(p.y<290)continue;
                    float gap=p.z-groundZ(p);
                    bool low=p.z<waterZ+14.f,west=low&&p.x<0;
                    if(!low&&gap<=1.75f)continue;
                    float f=clamp((p.y-286.f)/170.f),flank=p.x<0?1.f:-1.f;
                    V out=unit(v(flank,(476.f+passX*flank)*(6.f/170.f)*f*(1-f)));
                    V side=crossp(out,Z);
                    float w=low?(west?8.8f:2.44f):2.8f+1.39f*size+.051f*gap;
                    float reach=low?(west?4.86f:std::min(2.53f,.46f*(p.z-waterZ)+.73f)):1.6f+.39f*size;
                    // Expose a short trunk between the western crown and its tidal ledge.
                    V seat=p-Z*(west?.35f*(p.z-waterZ):0.f);
                    shelf(seat,side,out,w,reach,low?seat.z-waterZ+1.75f:gap+8.6f,low,true);
                    V root=seat+out*(.41f*reach)-Z*1.18f;
                    V fork=p+(Z*1.1f+out*(west?1.16f:.54f)+side*(.35f*sinf(p.x)))*size;
                    rod(root,fork+Z*(.12f*size),.37f*size,bark,5,.24f*size);
                    rod(fork-Z*(.12f*size),p+Z*(3.13f*size),.25f*size,bark,4,.134f*size);
                    if(west){
                        rod(fork,p+(Z*2.37f-side*1.65f)*size,.175f*size,bark,4,.081f*size);
                        // Fallen slabs step down into the existing waterline.
                        auto slab=[&](float offset,float width,float span,float high){
                            V q=p+side*offset;
                            float a=-6,b=9;
                            for(int k=0;k<7;k++){
                                float m=(a+b)*.5f;
                                if(groundZ(q+out*m)>waterZ)a=m;else b=m;
                            }
                            q+=out*(a-.31f);q.z=waterZ+high;
                            shelf(q,side,out,width,span,high+1.71f,true,false);
                        };
                        slab(13.8f,4.7f,2.2f,3.33f);
                        slab(-26.5f,8.3f,4.16f,6.74f);
                        slab(-40.6f,4.53f,2.11f,2.7f);
                    }
                }
            }
        });
        if(edge>=2){
            Random marsh{unsigned(72917+edge)};
            for(int j=0;j<25;j++){
                float y=marsh.rnd(88,109),depth=marsh.rnd(47,135);
                V trunk=hill(y,depth)-Z*1.89f;
                if(trunk.z<waterZ+1.6f)continue;
                int species=marsh.integer(5);
                float turn=marsh.rnd(0,tau);
                locate(woodland[species],trunk,turn,marsh.rnd(1.22f,2.1f));
            }
            for(int i=0;i<36;i++){
                float y=100.3f+i*3.08f+marsh.rnd(-1.4f,1.4f);
                float deep=marsh.rnd(18.f,38.f);
                float bank=191.f+6.8f*sinf(.087f*y+sign)+3.4f*cosf(.167f*y-.79f*sign);
                float z=(deep-18.f)*.165f+1.17f;
                V trunk=v(sign*(bank+deep),y,waterZ+z);
                int species=marsh.integer(5);
                float turn=marsh.rnd(0,tau);
                locate(woodland[species],trunk,turn,marsh.rnd(1.04f,2.18f));
            }
        }
        // The north terrace spans the entire mouth of the harbour. A long
        // chase arm can enter this bank while the toy is still afloat.
        // Open the same depth-limited aperture as on the bridge. The far
        // bank, the skyline, collision and all shadow passes stay intact.
        if(edge==1)fixed.back().tint.w=2.25f;
        // Keep the same hillside vegetation and house counts. Move only the
        // old riverbank footprint uphill after testing the original waterline.
        auto clearYard=[&](V q){
            if(edge==1&&fabsf(q.x-quayHead.x)<13.f&&fabsf(q.y-quayHead.y)<11.f)
                return hill(q.x-11.f,q.y-224.f+31.f);
            return q;
        };
        for(int j=0;j<445;j++){
            float lateral=g.rnd(-262,293),depth=g.rnd(1,101);
            if(edge>=2&&lateral>91&&lateral<209)continue;
            V q=hill(lateral,depth);
            if(q.z<waterZ+.078)continue;
            q=clearYard(q);
            locate(woodland[g.integer(5)],q,g.rnd(0,tau),g.rnd(1.29f,2.77f));
        }
        if(edge>=2)for(int j=0;j<56;j++){
            V q=hill(g.rnd(80,218),g.rnd(117,170));
            locate(woodland[g.integer(5)],q-Z*1.28f,g.rnd(0,tau),g.rnd(1.52,2.26));
        }
        for(int j=0;j<68;j++){
            V q=hill(g.rnd(-176,198),g.rnd(9,68));
            if((edge>=2&&q.y>85&&q.y<219)||q.z<waterZ+.31)continue;
            q=clearYard(q);
            locate(districtHome[g.integer(9)][1],q-Z*.26f,(edge==1?.0f:edge==0?pi:sign*-.5f*pi)+g.rnd(-.39,.39),g.rnd(.81f,1.18f));
        }
    }
    // A strand of terracotta roofs and pale concrete towers behind the playable shore.
    for(int face=0;face<4;face++){
        part([&]{
            int count=face<2?65:42;
            for(int i=0;i<count;i++){
                float a=g.rnd(-235,244),depth=g.rnd(1,47);
                if(face>1&&a>87&&a<227)continue;
                if(face==0&&fabsf(a-passX)<103)continue;
                if((face==1||face==0)&&a>-46&&a<39)continue;
                V p=face==0?v(a,225+depth,waterZ+3.f):face==1?v(a,townSouth-9-depth,-.49):
                    v((face==2?1:-1)*(161+depth),a,a<0?-.49:-6.06);
                p.z+=depth*.136f;
                float w=g.rnd(4.8,12),h=g.rnd(4.23,11.51)+depth*g.rnd(.0,.27);
                // The far row is seeded separately. Allow for its eaves as
                // well as its centre so the stone apron stays continuous.
                if(face==0&&p.x<quayHead.x&&fabsf(p.y-quayHead.y)<10.f+w*.5f)
                    p.x=std::min(p.x,quayHead.x-12.5f-w*.5f);
                int tone=blend(0x9c927b,0xe7d7bb,g.rnd());
                block(p+Z*(h*.5-9.f),v(w,w,h+18),Mat(tone,Plaster,4.76f));
                block(p+Z*(h+.14f),v(w+.81f,w+.78f,.28f),Mat(0x625848,Roof,3.43));
                int n=std::min(9,int(h/3));
                for(int k=0;k<n;k++){
                    float z=h-1.73f-2.68f*k;
                    float sign=(face==0||face==2)?-1.f:1.f;
                    V d=face<2?Y:X;
                    block(p+Z*z+d*sign*w*.5,face<2?v(w*.78f,.046f,1.27f):v(.046,w*.78f,1.27),Mat(0x555651));
                    for(int m=-2;m<=2;m++)
                        block(p+Z*z+d*sign*(w*.5+.035)+(face<2?X:Y)*(m*w*.155f),v(.167,.167,1.33),Mat(tone,Plaster,4.6));
                }
                if(g.integer(3))block(p+v(.24*w,0,h+.617),v(w*.3,w*.48,1.504),Mat(tone,Plaster,3.4));
            }
        });
    }
}
}
