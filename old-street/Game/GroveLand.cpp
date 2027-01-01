#include "Play.hpp"
#include "Grove.hpp"
namespace alley {
using namespace grove;
namespace {
constexpr float laneWidth=3.48f;
constexpr int reaches=16;
V centerline(int i,float u){
    static constexpr float split[]={-.81f,-.18f,.34f};
    float t=std::max(0.f,u)+split[i];
    if(i==0)return v(-32.94f+1.05f*sinf(t*.47f),16.88f-u);
    if(i==1)return v(-52.88f+u,-6.38f+1.1f*sinf(t*.32f));
    return v(-33.05f+1.49f*sinf(t*.28f),-5.62f-u);
}
V stoneSide(int i,float t,float k){
    V q=centerline(i,t),n=unit(crossp(centerline(i,t+.005f)-q,Z));
    return q+n*(k*laneWidth*.5f);
}
}
void Scene::groveLand(){
    Mat plank=wood(0xbb7e46,.91f),cane=wood(0xdeae5d,.481),red=paint(0xc84725,.79),jade=paint(0x23735b,.573),
        white=Mat(0xffe5a7,Plaster,.64,.78),gold=brass(0xffb84f),trim=paint(0x304b4a,.762f),brick=Mat(0xae7147,Brick,.93),
        lemon=Mat(0xffcd32,Glaze,.81,.42),leaf=Mat(0x46833d,Leaf),shine=Mat(0xffd557,Lamp),clay=stone(0xf2c880,1.04f),
        earth=Mat(0x92663d,Grit,1.25),
        // Fully rough Grit with a full edge byte marks just the lawn in paintTown.
        grass=Mat(0x4b7b48,Grit,2.17f,1.f).edge(1.f);
    Random r{724991};
    // Soft planting, an S-curved walk, sawn stone edges and alternating courses of brick.
    int first=mark();
    part([&]{
        float stops[]={-31.8f,-26,-22,-17,-12,-7,-3,.005f,.5f,1.1f,6.f,11.f,16.77f};
        for(int i=0;i<int(std::size(stops))-1;i++){
            float y=stops[i],end=stops[i+1];
            V q=road(-54.82f,y,.015f),w=road(-54.82f,end,.015f);
            size_t beginLawn=vertices.size();
            grid(q,X*42.61,w-q,26,std::max(1,int(end-y)),grass,unit(crossp(X,w-q)));
            // Broad cool and sun-dried patches cross the existing strips.
            // Worn grass follows the three walks even when the hedges break.
            for(size_t j=beginLawn;j<vertices.size();++j){
                auto& corner=vertices[j];
                float gx=corner.p.x,gy=corner.p.y;
                float meadow=.5f+.27f*sinf(.72f*gx+.39f*gy)
                                 +.23f*sinf(.77f*gy-.26f*gx+.83f*sinf(.41f*gx));
                bool north=gy>hub.y;
                float alongWalk=north?16.88f-gy:-5.62f-gy;
                float lane=fabsf(gx-centerline(north?0:2,alongWalk).x)-laneWidth*.5f*(north?1.f:.742f);
                lane=std::min(lane,fabsf(gy-centerline(1,gx+52.88f).y)-laneWidth*.5f);
                float wear=(1.f-smooth(-.42f,1.67f,lane))*(.24f+.1f*meadow);
                int tint=blend(0x4b7b48,0x678d40,meadow);
                corner.color=(corner.color&0xff000000u)|uint32_t(blend(tint,0x898b4b,wear));
            }
        }
        for(int j=0;j<3;j++){
            const int pieces=j==0?53:j==1?91:57;
            float width=j==2?.742f:1.f;
            for(int i=0;i<pieces;i++){
                V p[4];
                for(int z=0;z<4;z++){
                    V a=stoneSide(j,(i+(z>1))*.454f,(z&1?-1:1)*width);
                    p[z]=road(a.x,a.y,.046f+.002*j);
                }
                V normal=unit(crossp(p[2]-p[0],p[1]-p[0]));
                if(normal.z<0)normal=-normal;
                quad(p[0],p[1],p[3],p[2],clay.tint(r.rnd(.933,1.014)),normal);
                for(int k:{0,1}){
                    V d=unit(p[1-k]-p[k]),step=p[k+2]-p[k];
                    quad(p[k]+d*.148+Z*.004,p[k]+step+d*.148+Z*.004,p[k]+step+Z*.004,p[k]+Z*.004,
                         i%4==0?jade:brick,normal);
                }
                if(i%2==1){
                    V d=(p[1]-p[0])*.5;
                    beam(p[0]+d*.11,p[0]+d*1.93,.017,.005,earth);
                }
            }
        }
        for(int i=0;i<56;i++){
            V a=heading(tau*i/56),b=heading(tau*(i+1)/56);
            for(float radius:{3.57f,3.87f,5.54f,5.77f}){
                float width=radius<3.6?.303:radius<4?1.67:radius<5.6?.23:.176;
                V core=hub+Z*.067;
                quad(core+a*radius,core+b*radius,core+b*(radius+width),core+a*(radius+width),radius<3.6?jade:radius<4?clay.tint(r.rnd(.88,1.04)):i%2?brick:white,Z);
            }
        }
        cyl(hub+Z*.058,3.58,.121,stone(0x947459),52);
        ring(hub+Z*.129,Z,3.5,.083,cane,54,6);
        // A sloped soil collar tucks under each exposed root. These belong
        // to the fixed lawn, so a strip of turned soil still surrounds the
        // little cut stump after the fruit and tree have gone.
        Random bed{834616};
        for(const auto& tree:sites)if(tree.kind==K::OrangeTree){
            V centre=tree.base;
            const float r=tree.scale;
            constexpr int sectors=21;
            V bearing[sectors];
            for(int i=0;i<sectors;++i){
                float a=tree.yaw+i*tau/sectors;
                bearing[i]=heading(a)*(1.f+bed.rnd(-.08f,.092f)+.048f*sinf(5*a));
            }
            auto seat=[&](V local,float z){
                V q=centre+local*r;
                return road(q.x,q.y,.015f+r*z);
            };
            auto point=[&](int i,int j){
                constexpr float radius[]={.349f,.556f,.708f,.807f};
                constexpr float lifts[]={.112f,.080f,.039f,-.008f};
                i%=sectors;
                return seat(bearing[i]*radius[j],lifts[j]+.006f*sinf(2.62f*i));
            };
            const Mat loam=Mat(0x76512c,Grit,.52f,.85f);
            for(int i=0;i<sectors;++i){
                V a=point(i,0),b=point(i+1,0),root=seat(O,.123f);
                tri(root,b,a,loam.tint(.67f),unit(crossp(b-root,a-root)));
                for(int j=1;j<4;++j){
                    V p=point(i,j),q=point(i+1,j);
                    const Mat base=j==3?Mat(0x757433,Grit,.43f,.87f):loam;
                    quad(a,b,q,p,base.tint(bed.rnd(.894f,1.092f)),unit(crossp(b-a,p-a)));
                    a=p;b=q;
                }
                // Fallen leaves gather in pockets rather than a regular
                // necklace. Interpolate on a real face to follow the slope.
                int n=i%7<3?0:1+(i%3==2);
                for(int j=0;j<n;++j){
                    int ring=j?2:1;
                    float u=bed.rnd(.13f,.82f);
                    V begin=mix(point(i,ring),point(i+1,ring),u);
                    V inner=mix(point(i,ring-1),point(i+1,ring-1),u);
                    V p=mix(begin,inner,bed.rnd(.03f,.51f))+Z*.006f;
                    V stem=unit(point(i+1,ring)-point(i,ring))*r;
                    V tip=p+stem*bed.rnd(.086f,.157f)+Z*.007f;
                    V mid=mix(p,tip,.54f)+Z*.014f;
                    V width=unit(crossp(stem,Z))*(r*bed.rnd(.026f,.048f));
                    Mat blade=Mat(blend(0x70812c,0xde9c33,bed.rnd()),Solid,.12f,.69f);
                    tri(p,tip,mid+width,blade,Z);
                    tri(p,mid-width,tip,blade.tint(.78f),Z);
                    if(i%2==0){
                        V q=mix(inner,begin,.29f)+Z*.007f;
                        rod(q,q+stem*.186f+Z*.008f,.012f*r,wood(0xb67c36,.223f),4,.006f*r);
                    }
                }
            }
        }
    });
    // Keep the path opaque when the low camera crosses a bamboo leat.
    // Only the trough and its flowing water should yield to the player.
    part([&]{
        for(int j=0;j<3;j++){
            for(int k=0;k<reaches;k++){
                V a=grove::channel(j,k/float(reaches)),b=grove::channel(j,(k+1.f)/reaches);
                V side=unit(crossp(b-a,Z));
                beam(a-Z*.078,b-Z*.078,.613,.081,plank,.007);
                for(int d:{-1,1})
                    rod(a+side*(.269f*d),b+side*(.269f*d),.047,cane,7);
                if(k%3==0){
                    for(int d:{-1,1}){
                        V head=a+side*(.246*d);
                        rod(road(head.x,head.y,.01),head+Z*.043,.053,plank,7,-1,true);
                        rod(head-Z*.077,head-Z*.036,.063,jade,9);
                    }
                }
            }
        }
    });
    fixed.back().tint.w=2.25f;
    // Garden beds keep their original 16 batches. Spend the old round flower
    // centres on curved leaves, with open pockets between patches of growth.
    for(int y=0;y<4;y++)for(int x=0;x<4;x++)part([&]{
        for(int n=0;n<222;n++){
            V q=road(-54.64+(x+r.rnd())*10.42,-31.22+(y+r.rnd())*11.81,.017);
            float ax=q.x-hub.x,ay=q.y-hub.y;
            if(fabsf(ax)<2.72f||fabsf(ay)<2.61f||len2(xy(q-hub))<36)continue;
            // Consume exactly the old sequence before deciding what grows here.
            float t=r.rnd(0,tau);
            struct Shoot {float reach,rise,width;};
            Shoot seed[3];
            for(auto& s:seed)s={r.rnd(.042,.177),r.rnd(.089,.206),r.rnd(.013,.073)};
            float bloom=n%7==0?r.rnd(.18,.42):0.f;
            // Taller gold coreopsis mark the far lip of the entrance hedge.
            // Their centres line up with the opening left by the third bite.
            if(bloom>0.f&&std::abs(q.y-12.88f)<.34f&&std::abs(q.x-hub.x)<13.f){
                V head=q+Z*bloom;
                V root=road(q.x,q.y,.008f),elbow=mix(root,head,.46f)+heading(t)*.022f;
                auto green=Mat(0x54813a,Solid,.71f,.8f);
                rod(root,elbow,.009f,green,4,.0075f);
                rod(elbow,head,.0075f,green,4,.005f);
                for(float s:{-1.f,1.f}){
                    V along=heading(t)*s,side=across(t)*.039f;
                    V tip=elbow+along*.164f+Z*(.062f+s*.019f);
                    V mid=mix(elbow,tip,.44f)+Z*.028f;
                    tri(elbow,mid+side,tip,green.tint(1.19f),Z);
                    tri(elbow,tip,mid-side,green,Z);
                }
                for(int k=0;k<6;k++){
                    float a=t*.14f+k*tau/6;
                    V d=heading(a),w=across(a);
                    V m=head+d*(.087f+.004f*sinf(t+k*1.7f))+Z*(.034f+.008f*cosf(t+k));
                    V left=m-w*.037f,right=m+w*.037f;
                    tri(head,right,left,Mat(0xffae3d,Glaze,.13f,.51f),unit(Z-d*.34f));
                    V crest=m+d*.023f+Z*.011f;
                    quad(right,right*.27f+crest*.73f,left*.27f+crest*.73f,left,Mat(0xffce56,Solid),unit(Z-d*.51f));
                }
                ball(head+Z*.021f,v(.036f,.036f,.024f),Mat(0xd97913,Solid),7,4);
                continue;
            }

            // Leave room for splayed tips beside the walks and the outer brick ring.
            bool north=ay>0;
            float u=north?16.88f-q.y:-5.62f-q.y;
            float edge=fabsf(q.x-centerline(north?0:2,u).x)-laneWidth*.5f*(north?1.f:.742f);
            edge=std::min(edge,fabsf(q.y-centerline(1,q.x+52.88f).y)-laneWidth*.5f);
            edge=std::min(edge,len(xy(q-hub))-5.946f);
            float curl=sinf(.79f*q.x+.52f*q.y);
            float growth=smooth(.133f,.866f,.5f+.285f*sinf(1.13f*q.x+.564f*q.y)
                                            +.215f*cosf(1.41f*q.y-.49f*q.x+.87f*curl));
            float scatter=(seed[0].width-.013f)/.06f,spread=(seed[1].width-.013f)/.06f;
            if(edge<.42f||scatter>.42f+.75f*growth)continue;
            float thick=.69f*growth+.31f*spread;
            int count=2+(thick>.43f)+(thick>.74f);
            V breeze=heading(.89f+.38f*curl);
            Mat shadeLeaf(0x3e713f,Leaf,1,.88f);
            Mat blade(blend(0x408240,0x74a43d,.62f*spread+.38f*scatter),Leaf,1,.88f);
            Mat tip(blend(0x72a94b,0x99bf59,scatter),Leaf,1,.88f);
            for(int k=0;k<count;++k){
                const auto& s=seed[k%3];
                float a=t+k*(count==2?2.27f:tau/count)+3.4f*(s.reach-.11f);
                V d=heading(a),side=across(a);
                V base=q+d*(.009f+.016f*spread);
                V root=road(base.x,base.y,.009f); // 6 mm into the sloped turf
                float size=(.68f+.42f*thick)*(k==3?.71f:1.f);
                float h=size*s.rise,w=(.006f+.17f*s.width)*(.83f+.17f*size)*(k<2?1.f:.84f);
                V lean=d*(.66f*s.reach*size)+breeze*(.18f*h);
                V bend=root+lean*.29f+Z*(.59f*h);
                V twist=unit(side+d*(4.1f*(s.rise-.15f))+Z*(.23f*curl))*w;
                V low=Z-.31f*d,high=unit(Z-.16f*d);
                // Local UVs run up each blade and keep the midrib broad.
                // Only the two mature leaves need a full-width foot.
                uint32_t baseIndex;
                if(k<2){
                    V foot=side*(.62f*w);
                    baseIndex=vertex(road(root.x-foot.x,root.y-foot.y,.009f),low,uv(.43f,.06f),shadeLeaf,.79f);
                    vertex(road(root.x+foot.x,root.y+foot.y,.009f),low,uv(.57f,.06f),shadeLeaf,.79f);
                }else baseIndex=vertex(root,low,uv(.5f,.06f),shadeLeaf,.79f);
                uint32_t mid=vertex(bend-twist,high-side*.12f,uv(.41f,.57f),blade,.96f);
                vertex(bend+twist,high+side*.12f,uv(.59f,.57f),blade,.96f);
                vertex(root+lean+Z*h,high,uv(.5f,.94f),tip);
                if(k<2)quadI(baseIndex,baseIndex+1,mid+1,mid);
                else triI(baseIndex,mid+1,mid);
                triI(mid,mid+1,mid+2);
            }
            if(bloom==0||edge<.49f||growth<.14f)continue;

            // Loose sweeps of colour cross tile boundaries. A smaller side
            // bloom shares the stem base in lush clumps.
            float band=sinf(.47f*q.x+.64f*q.y)+.63f*cosf(.71f*q.x-.24f*q.y)+.17f*scatter;
            Mat petal(band>.74f?0xf0a077:band<-.46f?0xd1828b:0xffefc9,Solid,1,.8f);
            int heads=1+(thick>.72f&&spread>.37f);
            V stem=road(q.x,q.y,.008f),axis=heading(t),branch=stem;
            for(int j=0;j<heads;j++){
                float h=(.032f+.76f*bloom)*(j?.66f:1.f);
                float radius=(.056f+.032f*spread)*(j?.71f:1.f);
                V head=stem+Z*h+breeze*(.135f*h)+axis*(j?-.092f:.029f);
                V crown=head+Z*(.16f*radius);
                rod(branch,crown,j?.005f:.008f,Mat(0x4f8341,Solid,1,.88f),3,.004f);
                branch=mix(stem,crown,.31f);
                int petals=j?4:5;
                float open=j?.74f:1.f;
                V rim[5];
                for(int k=0;k<petals;k++){
                    V d=heading(t+j*.71f+k*tau/petals);
                    d.z=.34f*dotp(d,breeze)-.22f*dotp(d,axis);
                    rim[k]=d*radius;
                }
                for(int k=0;k<petals;k++){
                    V d=rim[k],e=rim[(k+1)%petals];
                    V a=head+d*.31f,b=head+e*.31f;
                    V cup=head+Z*(radius*((j?.56f:.19f)+.067f*(k%3)));
                    tri(crown,b,a,Mat(0xe19938,Solid,1,.76f));
                    quad(a,b,cup+(e*.81f+d*.23f)*open,cup+(e*.26f+d*.75f)*open,petal);
                }
            }
        }
    });
    // The market sign is a physical doorway. Both faces can be read after turning around.
    canopySign=mark();
    V entry=road(-32.94f,16.44f);
    part([&]{
        for(int s:{-1,1}){
            V foot=entry+X*(s*3.481f);
            block(foot+Z*.314,v(.736,.743,.653),stone(0xab8962),.033);
            rod(foot+Z*.583,foot+Z*5.61,.204,red,14,-1,true);
            for(float h:{.651f,.793f,3.683f,4.894f})cyl(foot+Z*h,.266,.118,h>1?gold:jade,12);
            beam(foot+Z*3.579,foot+Z*4.765-X*(s*1.2),.236,.279,jade,.026);
            for(int j=0;j<4;j++){
                block(foot+Z*(4.718+j*.184),v(.861+j*.493,.877+j*.211,.19),j%2?trim:red,.022);
            }
            V q=foot-X*(s*.756)+Z*3.965;
            line({q,q+Z*.466,q+Z*.723},.017,jade);
            ball(q,v(.477,.477,.436),Mat(0xff8719,Skin),17,9);
            for(int k:{-1,1})at(trans(q+Z*.43)*ry(k*.38),[&]{ball(v(k*.176,0,.11),v(.241,.085,.05),leaf,11,6);});
            for(int k:{-1,1}){
                ball(q+v(.149*k,.438,.035),.052,trim,10,5);
                ball(q+v(.149*k+.02,.476,.059),.015,white,8,4);
            }
        }
        block(entry+Z*4.85,v(8.64,.641,.398),jade,.021);
        block(entry+Z*5.271,v(9.01,1.03,.469),red,.036);
        block(entry+Z*5.39,v(9.68,1.41,.247),trim,.024);
        for(int j=-22;j<=22;j++){
            float a=4.16f*j/22,h=5.602f+.317f*powf(j/22.f,4);
            V d=entry+v(a,0,h);
            rod(d-Y*.807,d+Y*.77,.113,trim,9,-1,true);
            ball(d+Y*.768,.091,jade,9,5);
            ball(d+Y*.848,.038,gold,8,4);
        }
        for(int k:{-1,1}){
            V q=entry+v(0,k*.592,5.115);
            block(q,v(4.247,.236,1.351),gold,.038);
            block(q+Y*.084*k,v(4.093,.21,1.216),jade,.021);
            letteringPanel(q+Y*.196*k,-X*3.76*k,Z*1.092,SweetOrange,0x24543c);
        }
        // Long garlands suggest the side trip from the last orange cart.
        for(int i=0;i<2;i++){
            V a=entry+v(3.38+i*.05,.56,4.64),b=road(-8.53,18.21+i*3.32,3.858);
            rod(road(b.x,b.y),b,.067,plank,8);
            auto lineAt=[&](int m){float u=m/24.f;return mix(a,b,u)-Z*(.937f*sinf(pi*u));};
            for(int m=0;m<24;m++){
                V p=lineAt(m),q=lineAt(m+1);
                rod(p,q,.016,trim,5);
                tri(p,q,mix(p,q,.49)+v(-.129,.068,-.661),m%3==0?red:m%3==1?lemon:jade);
                if(m%2==0)ball(p-Z*.11,.076,shine,7,4);
            }
        }
    });
    canopySign=link(K::Gate,entry,v(9.11,1.73,5.96),canopySign);
    sites[canopySign].collision=false; // Clear passage between the uprights.
    hedgerows.insert(hedgerows.end(),fixed.begin()+first,fixed.end());fixed.resize(first);
    waterStrip=model([&]{
        block(O,v(.472,1.027,.043),Mat(0x40cbcb,Glaze,.421,.157),.004);
        for(float k:{-.142f,.102f})block(v(k,0,.026),v(.017,.891,.006),Mat(0xaaf6eb,Glaze),.001);
    });
    spillway=model([&]{
        cyl(Z*.072,3.349,.115,Mat(0x32b8ae,Glaze,.756,.184),56);
        for(float r:{.847f,1.725f,2.278f,2.971f})ring(Z*.139,Z,r,.018,Mat(0xb1eed8,Glaze),48,4);
    });
    leaves=model([&]{
        for(int n=0;n<5;n++){
            V q=heading(n*tau/5)*.111;
            ball(q,v(.067,.065,.034),Mat(0xffcb46,Glaze),6,3);
        }
        ball(Z*.032,.067,Mat(0xaa5231,Chalk),7,4);
    });
    flowerBud=model([&]{
        ball(O,v(.063,.071,.139),Mat(0xb6eae6,Glaze,.334,.144),7,4);
    });
    blossoms=model([&]{
        for(int j=0;j<12;j++){
            V p=v(r.rnd(-.92,.91),r.rnd(-.93,.94),0);
            V a=p+Z*r.rnd(.27,.641);
            rod(p,a,.018,leaf,5);
            for(int k=0;k<7;k++){
                V d=heading(k*tau/7);
                ball(a+d*.102,v(.07,.071,.052),j%2?lemon:Mat(0xffaf9a,Glaze),6,4);
            }
            ball(a+Z*.047,.066,Mat(0xa45222,Straw),7,4);
        }
    });
}
void Game::drawGarden(Shot& out)const{
    const auto& s=*scene;
    float distance=len(xy(camera.eye-hub));
    if(distance>213&&len(xy(p-hub))>186)return;
    out.scenery.insert(out.scenery.end(),s.hedgerows.begin(),s.hedgerows.end());
    if(distance>94.f&&len2(xy(p-hub))>9300)return;
    auto& live=out.moving;
    float fill=0;
    for(int i=0;i<3;i++){
        int j=s.sluices[i];
        if(!gone(j)){
            if(amongTrees()||orchardRun){
                V q=town[j].pos+Z*(2.31+.146*sinf(time*3.362+i));
                live.add(s.fx[Glint],trans(q)*scale(5.97f));
            }
            continue;
        }
        float age=time-town[j].eaten;
        fill+=smooth(.99f,1.76f,age)/3.f;
        float progress=clamp(age/1.62f)*reaches;
        for(int k=0;k<reaches&&k<progress;k++){
            V a=channel(i,k/float(reaches)),b=channel(i,std::min(k+1.f,progress)/reaches);
            V d=b-a;
            if(len2(d)<.0001)continue;
            V u=unit(crossp(d,Z));
            float swell=.034f+.014f*sinf(time*5.14f-.616f*k+i);
            live.add(s.waterStrip,basis(u,d,unit(crossp(u,d)),mix(a,b,.5f)+Z*swell),{1,1,1,2.25f});
            if(k%3==0){
                V q=channel(i,(k+.53f)/reaches);
                float f=smooth(.0,.81,age-k*.101f);
                for(int n:{-1,1}){
                    V side=q+u*n*1.21f;
                    if(f>.023f)live.add(s.blossoms,trans(road(side.x,side.y,.028))*rz(i+2.1*k+.213*sinf(time*2.44f+k))*scale(v(.911,.82,.984*f)));
                }
            }
        }
        for(int k=0;k<18;k++){
            float u=fmodf(time*.674f+k/18.f,1.f);
            if(u*reaches>progress)continue;
            V q=channel(i,u)+Z*.116+v(.117*cosf(78*u),.105*sinf(47*u),.027*sinf(128*u));
            live.add(s.flowerBud,trans(q)*rx(u*57.3f)*scale(.34f+.21f*sinf(k*1.51f)),{1,1,1,2.25f});
        }
    }
    if(fill>.015){
        live.add(s.spillway,trans(hub)*rz(time*.246f)*scale(v(.92f,.92f,.68f+.69f*fill)));
        for(int k=0;k<32*fill;k++){
            float u=fmodf(time*(.944f+.149f*(k%3))+k*.6177f,1.f);
            V q=hub+heading(k*2.39996f+time*.41f)*(1.19f+1.56f*u)+Z*(.16f+4.f*u*(1-u)*(.521f+.94f*fill));
            live.add(s.flowerBud,trans(q)*ry(u*2.26f)*scale(.573f+.44f*fill));
        }
    }
    if(irrigation()==3&&has(Body::Peafowl)&&distance<65){
        float mark=time-town[s.rideID[int(Body::Peafowl)]].eaten;
        if(mark<8)for(int k=0;k<69;k++){
            float u=fmodf(k*.63471f+time*.33f,1.f);
            V q=hub+heading(k*2.399f+u*1.21f)*(1.48f+u*8.27f)+Z*(.34f+6.49f*sinf(pi*u));
            live.add(s.leaves,trans(q)*ry(k+time*4.18f)*rz(k)*scale(.71f+.479f*sinf(k*8.9f)));
        }
    }
}
}
