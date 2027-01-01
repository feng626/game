#include "World.hpp"
#include "FinishArt.hpp"
#include "StreetBeds.hpp"
#include "SodaFront.hpp"
namespace alley {
// Individual paired leaves folded along a central spine, with a small bend towards the tip.
void Models::blade(V root,V d,float width,float twist,Mat surface){
    V axis=unit(d);
    V l=rot(unit(crossp(axis,fabsf(axis.z)>.98?X:Z)),axis,twist);
    V normal=unit(crossp(l,axis));
    if(normal.z<0)normal=-normal;
    V spine=root+d*.46f+normal*width*.45f;
    V a=root+d*.288f,b=root+d*.676f,c=root+d-Z*width*.29f;
    Mat basal=surface,young=surface;
    basal.col=blend(surface.col,0x24493a,.203f);
    young.col=blend(surface.col,0xc6ae52,.103f);
    uint32_t id=vertex(root,normal,{.5,0},basal,.49);
    for(int j:{-1,1}){
        V n=unit(normal+l*float(j)*.38);
        float u=j<0?0.f:1.f;
        vertex(a+l*width*.87*j,n,uv(u,.28),basal,.83);
        vertex(b+l*width*.74*j-Z*width*.087,n,uv(u,.68),surface);
    }
    vertex(spine,normal,uv(.5,.46),surface);
    vertex(c,normal,uv(.5,1),young,1);
    triI(id,id+1,id+5);triI(id+1,id+2,id+5);triI(id+5,id+2,id+6);
    triI(id,id+3,id+5);triI(id+3,id+4,id+5);triI(id+5,id+4,id+6);
}
void Models::leaves(){
    Random saved=r;r.state=785801;
    for(int j=0;j<5;j++){
        bough[j]=model([&]{
            int hue=blend(0x315127,0x93a933,.14+j*.156);
            for(int k=0;k<6;k++){
                V d=unit(v(r.rnd(-.64,.64),r.rnd(.35,1),r.rnd(-.35,.67)));
                float span=r.rnd(.34,.645);
                V tip=d*span;
                V bend=tip*.53+Z*.048;
                rod(O,bend,.0059,wood(0x51421e),5,.004);
                rod(bend,tip,.004,wood(0x65502f),5,.0014);
                for(int leaf=0;leaf<10;leaf++){
                    float u=.18f+.074f*leaf;
                    V a=u<.53?mix(O,bend,u/.53f):mix(bend,tip,(u-.53)/.47f);
                    V vector=rot(d,Z,(leaf%2?-1:1)*r.rnd(.63,1.48));
                    vector.z+=r.rnd(-.42,.33);
                    float z=r.rnd(.117,.235);
                    blade(a,unit(vector)*z,z*r.rnd(.18,.31),r.rnd(-.89,.99),Mat(shade(hue,r.rnd(.68,1.18)),Leaf));
                }
                blade(tip,d*.118f,.029,r.rnd(-.52,.52),Mat(0x92ab41,Leaf));
            }
        });
    }
    r=saved;
}
void Scene::tree(V base,float h,int quality){
    // Use a shared set of branching terminal shoots. They stay attached as the camera orbits.
    int levels=quality==2?3:2;
    Random g{(unsigned)(8129+int(base.y*812)+int(h*711))};
    Mat bark=Mat(0x735942,Bark,1.14f,.95f);
    std::function<void(V,V,float,int)> twig=[&](V a,V b,float radius,int level){
        V d=b-a;float span=len(d);
        V u=a+.51f*d+g.box(.061,.067,.057)*span;
        rod(a,u,radius,bark,level?11:6,radius*.79);
        rod(u,b,radius*.83f,bark,level?10:6,radius*.56);
        if(level>0){
            int count=level==levels?5:3;
            float phase=g.rnd(-pi,pi);
            for(int j=0;j<count;j++){
                V dir=heading(phase+tau*j/count);float t=g.rnd(.04,1);
                V o=mix(u,b,t);
                V offset=unit(d)*.23f+dir*g.rnd(.34,.67)+Z*g.rnd(.18,.55);
                if(j==0&&level==levels)offset=Z*.74+dir*.13;
                V dest=o+span*offset;
                if(level==levels&&j==1&&base.x<0&&base.y<2)
                    dest=o+v(1.14,-.18,1.364);
                if(dest.z-base.z<1.95)dest.z=base.z+1.99;
                if(base.y>5&&fabsf(dest.x)<1.98)dest.x=base.x<0?-1.98:1.98;
                twig(o,dest,radius*g.rnd(.36,.63),level-1);
            }
        }else{
            int n=quality>0?7:4;
            for(int j=0;j<n;j++){
                float az=j*2.4f+g.rnd(-.3,.3);
                V tip=b+heading(az)*g.rnd(.06,.37)+Z*g.rnd(-.14,.25);
                rod(b,tip,.009,bark,5,.004);
                float size=g.rnd(.66,1.26)*(quality>1?.98f:1.23f);
                int k=std::clamp(int(2+(tip.z-base.z-.7*h)*1.14+g.rnd(-1.38,1.16)),0,4);
                still(bough[k],pose(tip,az)*rx(g.rnd(-.18,.59))*ry(g.rnd(-.73,.73))*scale(size));
            }
        }
    };
    part([&]{
        V top=base+h*v(g.rnd(-.071,.071),g.rnd(-.078,.068),.497);
        twig(base-Z*.333f,top,h*.041,levels);
        for(int i=0;i<6;i++){
            size_t foot=vertices.size();
            V d=heading(i*1.048f);rod(base+d*.43-Z*.114f,base+Z*.577,.099,bark,8,.138);
            // Dark soil at the heel, a worn ridge on the dry face. Preserve
            // every original root vertex and its position in the cut grid.
            for(size_t k=foot;k<vertices.size();k++){
                auto& a=vertices[k];
                float ridge=clamp(d.x*a.n.x+d.y*a.n.y);
                float high=smooth(.023f,.48f,a.p.z-base.z);
                int tone=blend(0x453221,0x725541,high);
                a.color=(a.color&0xff000000u)|uint32_t(shade(tone,.87f+.32f*ridge+.07f*sinf(3.1f*i+base.y)));
            }
        }
    });
}

void Scene::homes(float s,float y,float span,int style){
    float sign=-s;
    float z=ground(y), front=s*(4.36f+r.rnd(0,.58));
    int floors=style%3==1?2:(style==2?1:3);
    float top=floors*2.81+.3;
    int palettes[]={0xe7d2af,0xf3d9ac,0xd5c8b6,0xd4b894,0xf5e5c7,0xc7ccbc};
    const int frames[]={0x994830,0x407779,0x8f4234,0x376759,0x874a32,0x465e67};
    Mat plaster=finishart::wall(Mat(palettes[style%6],Plaster,3.3,.79),13+style), darkWood=wood(0x6e4930,.97),painted=paint(frames[style%6],1.41);
    const Mat brick=finishart::wall(Mat(0xb59576,Brick,1.95,.93),22),concrete=stone(0xab9781),pipe=steel(0x887965,.77f);
    int start=mark();
    M origin=trans(v(front,y,z))*rz(sign*pi/2);
    size_t facadeStart=vertices.size();
    part([&]{
        at(origin,[&]{
            block(v(0,2.63,(top-.83)*.5),v(span-.04,5.27,top+.83),plaster,.016);
            if(style==5&&s>0){
                // Old citrus boat mural on the garage's downhill gable. Keep the
                // wall's local coordinates so the plaster grain crosses the paint.
                const V face=v(.02f-span*.5f,2.13f,top-2.24f);
                auto dab=[&](float u,float h,int coat){return face-Y*u+Z*h-X*(.004f*coat);};
                auto dye=[&](int c){Mat m=plaster;m.col=c;return m;};
                struct Stroke{float u,low,high;};
                auto wash=[&](int c,int coat,std::initializer_list<Stroke> path){
                    for(size_t i=1;i<path.size();i++){
                        Stroke a=path.begin()[i-1],b=path.begin()[i];
                        quad(dab(a.u,a.low,coat),dab(b.u,b.low,coat),
                             dab(b.u,b.high,coat),dab(a.u,a.high,coat),dye(c),-X);
                    }
                };
                // Broad, broken washes. The pale wake curls back towards the lane.
                wash(0x89aaa0,1,{{-1.48f,-.19f,.13f},{-1.33f,-.21f,.16f},{-1.29f,-.49f,.52f},
                    {-.86f,-.61f,.61f},{-.79f,-.58f,.71f},{.48f,-.56f,.64f},{.91f,-.39f,.53f},
                    {.97f,-.36f,.26f},{1.27f,-.24f,.19f},{1.34f,-.09f,.07f}});
                wash(0x477e80,2,{{-1.47f,-.63f,-.56f},{-1.16f,-.73f,-.38f},{-.78f,-.79f,-.34f},
                    {-.23f,-.86f,-.43f},{.26f,-.83f,-.33f},{.83f,-.62f,-.06f},
                    {1.19f,-.47f,.02f},{1.59f,-.32f,-.23f}});
                wash(0xe5d8b8,3,{{-1.32f,-.56f,-.54f},{-1.03f,-.55f,-.48f},{-.67f,-.66f,-.57f},
                    {-.28f,-.74f,-.65f},{.14f,-.70f,-.61f},{.51f,-.55f,-.43f},
                    {.98f,-.29f,-.19f},{1.23f,-.22f,-.16f},{1.69f,-.28f,-.26f}});
                wash(0x72a19b,1,{{.39f,-.93f,-.90f},{.82f,-.80f,-.72f},{1.24f,-.57f,-.55f}});

                // Three orange segments, a continuous rind and two leaves for sails.
                const V hub=dab(-.22f,.35f,3),p=dab(-.22f,.35f,4);
                auto spoke=[](float a){return Y*cosf(a+.16f)-Z*sinf(a+.16f);};
                const int pulp[]={0xd77c34,0xe3983d,0xd16d32};
                for(int i=0;i<15;i++){
                    V a=spoke(pi*i/15),b=spoke(pi*(i+1)/15);
                    tri(hub,hub+a*.8f,hub+b*.8f,dye(0xedd5a3),-X);
                    quad(hub+a*.8f,hub+a*.9f,hub+b*.9f,hub+b*.8f,dye(0xb85830),-X);
                    int k=i/5,j=i%5;
                    auto edge=[&](int n){
                        return p+spoke(k*pi/3+.057f+(pi/3-.114f)*n/5)*((n==0||n==5)?.674f:.735f);
                    };
                    tri(p+spoke((k+.5f)*pi/3)*.085f,edge(j),edge(j+1),dye(pulp[k]),-X);
                }
                V tip=dab(.34f,1.19f,3);
                quad(hub,dab(.11f,.50f,3),dab(.30f,.76f,3),tip,dye(0x36665b),-X);
                quad(hub,tip,dab(-.04f,1.06f,3),dab(-.23f,.78f,3),dye(0x598158),-X);
                quad(hub,dab(-.51f,.73f,3),dab(-.97f,.84f,3),dab(-.75f,.49f,3),dye(0x426f54),-X);
            }
            block(v(0,.0,-.01),v(span,.104,1.21),brick,.012);
            block(v(0,-.034,.61),v(span,.148,.089),concrete,.009);
            block(v(0,2.5,top-.015),v(span+.36,6.15,.176),darkWood);
            for(float x=-span*.5;x<span*.5+.15f;x+=.406){
                block(v(x,0,top-.18),v(.095,1.35,.109),darkWood);
            }
            const Mat slate=Mat(style%2?0x796756:0x696158,Roof,1.84,.88);
            for(float side:{-1.f,1.f}){
                at(trans(v(0,2.53+side*1.58,top+.51))*rx(-side*.246f),[&]{
                    block(O,v(span+.49,3.31,.118),slate);
                    for(float x=-span*.5-.16;x<span*.5+.22f;x+=.157){
                        rod(v(x,side*1.727,.045),v(x,side*1.37,.045),.065,slate.tint(r.rnd(.85,1.25)),7,.073,true);
                    }
                });
            }
            rod(v(-span*.5-.21,2.47,top+.95),v(span*.5+.21,2.47,top+.95),.125,slate,10);
            int count=std::max(2,(int)(span/1.8f));
            for(int k=0;k<floors;k++)for(int j=0;j<count;j++){
                float x=span*((j+.5)/count-.5),c=1.67f+2.81f*k;
                float h=1.39,w=span/count*.67;
                if(!k&&j==count/2){
                    block(v(x,-.052,1.16),v(w+.22,.106,2.40),darkWood);
                    for(int i:{-1,1}){
                        block(v(x+i*w*.251,-.115,1.12),v(w*.487,.043,2.223),painted,.009);
                        finishart::sash(*this,v(x+i*w*.251,-.142,1.71),v(w*.394,.021,.85),window(),style+2*i+3);
                        rod(v(x+i*.06,-.141,1.17),v(x+i*.06,-.18,1.17),.026,brass(),10,-1,true);
                    }
                    for(int i=0;i<3;i++)block(v(x,-.127-.119*i,.027-.114*i),v(w+.25,.30+.239*i,.178),concrete,.009);
                    continue;
                }
                if(style==3&&s>0&&k==0&&j==0){
                    // The downhill serving hatch of the tea shop. Its open shutter
                    // faces the repair shop, just clear of the pole on the way down.
                    finishart::sash(*this,v(x,-.039f,c),v(w,.126f,h),window(0x20393d),style+1);
                    float jamb=w*.5f+.035f;
                    for(int d:{-1,1})block(v(x+d*jamb,-.098f,c),v(.088f,.186f,h+.153f),painted);
                    block(v(x,-.112f,c),v(.061f,.084f,h+.029f),painted);
                    block(v(x,-.09f,c+.73f),v(w+.18f,.16f,.086f),painted);
                    block(v(x,-.117f,c+.282f),v(w+.09f,.127f,.086f),painted);
                    block(v(x,-.128f,c-.771f),v(w+.357f,.32f,.083f),concrete);
                    block(v(x,-.214f,c-.705f),v(w+.278f,.468f,.064f),wood(0xa37146));

                    // The bowl, saucer and curl of steam share the shutter's face.
                    // No decal above the wood or separate pieces after a bite.
                    constexpr float half=.31f,thick=.024f;
                    V pin=v(x+jamb,-.212f,c-.215f);
                    at(trans(pin)*rz(pi*.5f+.285f)*trans(-X*half),[&]{
                        Mat red=paint(0x913f30),cream=paint(0xf5dfaf);
                        struct Row {float z,mid,r;bool lightAbove;};
                        constexpr Row rows[]={
                            {-.44f,0,.158f,false},{-.282f,0,.158f,true},{-.242f,0,.219f,false},
                            {-.219f,0,.079f,true},{-.188f,0,.092f,true},{-.155f,0,.154f,true},
                            {-.062f,0,.213f,true},{-.034f,0,.238f,false},{-.008f,0,.205f,true},
                            {.046f,0,.104f,true},{.056f,0,.034f,true},{.096f,0,.054f,false},
                            {.127f,.019f,.007f,true},{.181f,-.04f,.022f,true},{.229f,-.023f,.021f,true},
                            {.269f,.027f,.013f,true},{.314f,-.012f,.004f,false},{.44f,0,.004f,false}
                        };
                        // Close each colour strip onto the back corners. Even an
                        // oblique cut through the paint has a matching edge.
                        auto edge=[&](V a,V b,V c,int d){
                            if(d<0)std::swap(b,c);
                            tri(a,b,c,darkWood);
                        };
                        V u=X*half,t=Y*thick,g=Z*.44f;
                        for(size_t i=1;i<std::size(rows);i++){
                            Row a=rows[i-1],b=rows[i];
                            float lo[]={-half,a.mid-a.r,a.mid+a.r,half};
                            float hi[]={-half,b.mid-b.r,b.mid+b.r,half};
                            for(int m=0;m<3;m++){
                                quad(v(lo[m],-thick,a.z),v(lo[m+1],-thick,a.z),
                                     v(hi[m+1],-thick,b.z),v(hi[m],-thick,b.z),m==1&&a.lightAbove?cream:red);
                                if(i==1)edge(-u+t-g,v(lo[m],-thick,a.z),v(lo[m+1],-thick,a.z),-1);
                                if(i+1==std::size(rows))edge(-u+t+g,v(hi[m],-thick,b.z),v(hi[m+1],-thick,b.z),1);
                            }
                            for(int d:{-1,1})edge(u*d+t-g,u*d-t+Z*b.z,u*d-t+Z*a.z,d);
                        }
                        quad(u+t-g,-u+t-g,-u+t+g,u+t+g,red);
                        for(int d:{-1,1}){
                            V a=u*d,b=g*d;
                            edge(a+t-g,a+t+g,a-t+g,d);
                            edge(-u+t+b,u-t+b,u+t+b,d);
                            block(v(.252f,-.007f,d*.359f),v(.21f,.071f,.054f),brass(0xb18a55));
                        }
                    });
                    continue;
                }
                block(v(x,-.036,c),v(w+.18,.12,h+.152),painted,.012);
                const Mat pane=window(style%2?0x28404a:0x323a37);
                const size_t firstLight=vertices.size();
                const bool sideLight=!k&&(style==1||style==2);
                if(sideLight)block(v(x,-.118,c),v(w,.048,h),pane);
                else finishart::sash(*this,v(x,-.118,c),v(w,.048,h),pane,style+2*k+3*j);
                // The soda shop and barbers by the street entrance kept their
                // coloured side lights. Only the street face of the ground
                // floor sash. The reveal, back and cut edges stay clear.
                if(sideLight){
                    for(size_t i=firstLight;i<vertices.size();++i){
                        auto& glass=vertices[i];
                        if(s*glass.n.x>-.99f)continue;
                        glass.uv=uv((glass.uv.x-x)/w,glass.uv.y+c+.281f);
                        glass.params=pane.edge(.5f).packed();
                    }
                }
                block(v(x,-.128,c-.771),v(w+.357,.32,.083),concrete,.011);
                for(int i=-1;i<=1;i++)block(v(x+i*w*.251,-.169,c),v(.036,.049,h+.034),painted,.002);
                block(v(x,-.165,c+.281),v(w,.061,.057),painted.rotUV(false),.003);
                if(k==0&&j==0&&(style==4||(style==2&&s>0))){
                    // Leave the pane nearest the projecting enamel sign open.
                    int courses=style==2?7:s>0?12:5;
                    float width=w*.732f;
                    V rail=v(x+w*.125f,-.227f,2.342f),u=X*(width*.5f);
                    V step=v(0,-.006f,-.065f);
                    Mat cane=wood(0xc4975c,.82f);
                    block(rail+Y*.052f,v(width+.074f,.142f,.068f),darkWood);
                    for(int i=0;i<courses;i++){
                        V a=rail+step*i,b=a+step;
                        quad(a-u,b-u,b+u,a+u,cane.tint(i%3==0?.87f:.99f));
                    }
                    V roll=rail+step*courses;
                    rod(roll-u,roll+u,.063f,cane,9,-1,true);
                    for(int d:{-1,1}){
                        V t=u*(d*.709f);
                        beam(rail+t-Y*.007f,roll+t-Y*.007f,.008f,.026f,darkWood,0,X);
                        rod(roll+t-X*.016f,roll+t+X*.016f,.066f,darkWood,9);
                    }
                }
                if(k==0&&j==0&&style==4&&s>0){
                    // Heavy old stock on the locksmith's sill, below the blind.
                    // The empty pane above the brass blank stays open to the sky.
                    Mat face(0xd3a857,WornSteel,.4f,.57f,.37f),strap=steel(0x896039,.63f);
                    Mat slot(0x372c23,Solid,.24f,.89f);
                    block(v(x+.058f,-.231f,.952f),v(.934f,.110f,.031f),darkWood);
                    block(v(x+.058f,-.289f,.953f),v(.921f,.009f,.016f),face);
                    auto lock=[&](float u,float f,bool enamel){
                        at(trans(v(x+u,-.237f,.966f))*scale(f),[&]{
                            Mat cover=enamel?paint(0x32736a,.51f):face;
                            block(Z*.103f,v(.276f,.085f,.206f),cover,.019f);
                            V arch=Z*.287f;
                            ring(arch,Y,.081f,.017f,face,8,5,pi);
                            for(int d:{-1,1}){
                                V end=arch+X*(d*.081f);
                                rod(end,end-Z*.099f,.017f,face,5);
                                block(Z*.097f+Z*(d*.078f),v(.276f,.091f,.021f),strap);
                            }
                            V eye=v(.0f,-.044f,.105f);
                            ring(eye,Y,.031f,.006f,strap,9,4);
                            V key=eye-Y*.003f+Z*.012f;
                            rod(key,key+Y*.01f,.013f,slot,8,-1,true);
                            quad(key-X*.007f,key-X*.012f-Z*.032f,
                                 key+X*.012f-Z*.032f,key+X*.007f,slot,-Y);
                        });
                    };
                    lock(-.193f,1.08f,false);
                    lock(.18f,.772f,true);
                }
                if(k>0&&(j+style)%2==1){
                    block(v(x,-.29,c-.83),v(w+.39,.68,.121),concrete,.006);
                    for(float t=-w*.49;t<w*.53f;t+=.135)rod(v(x+t,-.604,c-.782),v(x+t,-.604,c+.04),.014,pipe,6);
                    rod(v(x-w*.605,-.604,c+.04),v(x+w*.605,-.604,c+.04),.032,pipe,8);
                }
            }
            if(style==2&&s<0){
                // An old barber's pole hangs in the pier between door and window.
                // Clip the diagonal paint at the two brass collars.
                V foot=v(-span/6,-.34f,1.372f);
                const int bands[]={0xb43e2d,0xf3dfbb,0x37627a,0xf3dfbb};
                auto side=[](int i){float a=tau*(i%12)/12;return v(cosf(a),sinf(a));};
                auto height=[](int i,int j){return .11f*clamp(j+i/3.f,0,8);};
                for(int i=0;i<12;i++){
                    V a=side(i),b=side(i+1),n=unit(a+b);
                    V p=foot+a*.111f,q=foot+b*.111f;
                    for(int j=-4;j<8;j++){
                        float lo=height(i,j),nextLo=height(i+1,j);
                        float hi=height(i,j+1),nextHi=height(i+1,j+1);
                        if(lo==hi&&nextLo==nextHi)continue;
                        Mat enamel=lacquer(bands[(j+4)%4],.51f);
                        if(lo==hi)tri(p+Z*lo,q+Z*nextLo,q+Z*nextHi,enamel,n);
                        else if(nextLo==nextHi)tri(p+Z*lo,q+Z*nextLo,p+Z*hi,enamel,n);
                        else quad(p+Z*lo,q+Z*nextLo,q+Z*nextHi,p+Z*hi,enamel,n);
                    }
                }
                for(float z:{-.041f,.921f}){
                    V end=foot+Z*z;
                    block(end+Y*.171f,v(.065f,.346f,.058f),pipe);
                    cyl(end,.132f,.091f,brass(0xb48a52),12);
                }
            }
            if(style!=4){
                Label sign=style==1?Soda:style==2?Barber:style==3?Tea:Garage;
                float width=style==3?.58f:1.24f;
                int tint=style==1?0x224746:style%2?0x93342b:0xf0d7a1;
                V p=v(0,-.155,style==2?2.63:2.612);
                block(p,v(width+.106,.088,.454),darkWood,.012);
                letteringPanel(p-Y*.045f,X*width,Z*.377,sign,tint);
                if(style==3&&s>0){
                    // Keep the lintel board on its original wall. From uphill
                    // the awning hides it, so the pier also carries a
                    // two-sided shop blade cut to the outline of a lidded bowl.
                    block(p+Y*.10f,v(.416f,.124f,.204f),darkWood);
                    block(v(1.11f,-.032f,1.78f),v(.109f,.072f,.51f),darkWood);
                    Mat bronze=brass(0xb58c58),ivory=paint(0xf5dfaf);
                    block(v(1.127f,-.193f,1.953f),v(.036f,.294f,.028f),bronze);
                    block(v(1.092f,-.234f,1.605f),v(.036f,.376f,.032f),bronze);

                    V axis=unit(v(1,2));
                    at(basis(axis,crossp(Z,axis),Z,v(.967f,-.647f,1.756f)),[&]{
                        // All faces share their edges, including the painted
                        // field. No floating print or extra decal at a cut.
                        struct Row {float h,w;enum Face {Bowl,Rim,Name} face=Bowl;};
                        constexpr Row rows[]={
                            {-.346f,.154f},{-.318f,.268f},{-.293f,.303f},{-.276f,.278f},
                            {-.270f,.113f,Row::Rim},{-.241f,.111f,Row::Rim},{-.18f,.271f},{.177f,.334f,Row::Name},
                            {.181f,.366f},{.216f,.366f,Row::Rim},{.22f,.316f},{.262f,.224f},
                            {.285f,.053f},{.312f,.063f,Row::Rim},{.337f,.05f,Row::Rim}
                        };
                        V t=Y*.034f;
                        for(int side:{-1,1}){
                            V f=t*(-side);
                            auto face=[&](V a,V b,V c,V d,Mat m){
                                if(side<0)std::swap(b,d);
                                quad(a,b,c,d,m);
                            };
                            for(size_t i=1;i<std::size(rows);i++){
                                Row a=rows[i-1],b=rows[i];
                                V low=X*(side*a.w)+Z*a.h,high=X*(side*b.w)+Z*b.h;
                                face(low-t,low+t,high+t,high-t,darkWood);
                                V u=X*a.w,w=X*b.w,l=f+Z*a.h,h=f+Z*b.h;
                                if(b.face==Row::Name){
                                    V m=X*.255f,q=Z*.165f;
                                    letteringPanel(f,m*(2*side),q*2,Tea,tint);
                                    face(l-u,l+u,f+m-q,f-m-q,ivory);
                                    face(f-m+q,f+m+q,h+w,h-w,ivory);
                                    face(l-u,f-m-q,f-m+q,h-w,ivory);
                                    face(f+m-q,l+u,h+w,f+m+q,ivory);
                                }else{
                                    face(l-u,l+u,h+w,h-w,b.face==Row::Rim?bronze:ivory);
                                }
                            }
                            Row end=side<0?rows[0]:rows[std::size(rows)-1];
                            V c=Z*end.h,e=X*end.w;
                            face(c-e-t,c+e-t,c+e+t,c-e+t,darkWood);
                        }
                    });
                }
            }
            if(style==2||style==4){
                V p=v(-span*.43,-.38,2.041);
                block(p,v(.71,.122,.429),paint(0x587473),.009);
                letteringPanel(p-Y*.062,X*.654,Z*.351,style==2?RoadName:Keys,0x266766);
                if(style==4&&s>0){
                    // A cut brass blank hangs from the back lip of the east
                    // locksmith's enamel board. Turn the hole towards the hill.
                    V u=unit(v(.613f,.79f));
                    at(basis(u,crossp(Z,u),Z,p+v(.024f,.056f,-.409f)),[&]{
                        Mat brassFace(0xc89956,WornSteel,.42f,.59f,.46f);
                        Mat edge=steel(0x775538,.71f);
                        block(Z*.164f,v(.063f,.055f,.106f),pipe);
                        V t=Y*.017f;
                        auto ray=[](int i){
                            float a=(i%12)*tau/12;
                            return X*cosf(a)+Z*sinf(a);
                        };
                        for(int i=0;i<12;i++){
                            V a=ray(i),b=ray(i+1);
                            V l=a*.132f,r=b*.132f,h=a*.071f,k=b*.071f;
                            quad(l-t,r-t,k-t,h-t,brassFace,-Y);
                            quad(l+t,h+t,k+t,r+t,brassFace,Y);
                            quad(l-t,l+t,r+t,r-t,edge);
                            quad(h-t,k-t,k+t,h+t,edge);
                        }
                        block(-Z*.272f,v(.063f,.032f,.318f),brassFace);
                        block(-Z*.157f,v(.104f,.042f,.035f),edge);
                        block(v(.048f,0,-.322f),v(.052f,.03f,.032f),brassFace);
                        block(v(.065f,0,-.401f),v(.091f,.03f,.051f),brassFace);
                    });
                }
                rod(p+v(.25,.038,.174),p+v(.25,.376,.23),.017,pipe);
                rod(p+v(-.25,.038,.174),p+v(-.25,.376,.23),.017,pipe);
            }
            float x=-span*.5+.05;
            line({v(x,-.105,-.11),v(x,-.105,top-.275),v(x,-.62,top-.003)},.057,pipe,10);
            for(float h=.44;h<top-.29;h+=.95)rod(v(x,-.105,h),v(x,-.105,h+.058),.068,pipe,10);
            for(int i=0;i<7;i++){
                float h=r.rnd(.6,2.71),x=r.rnd(-span*.47,span*.47);
                float w=r.rnd(.083,.55);
                quad(v(x-w,-.009,h),v(x+.1,-.009,h-.236),v(x+w,-.009,h+.241),v(x,-.009,h+.176),brick,-Y);
            }
            if((style%2==1||style==0)&&floors>1){
                // Anchor the folding arms in masonry, clear of the door glass.
                // Keep the outer half of each arm on its original line.
                bool garage=style==5,soda=style==1,plain=style==3&&s<0;
                float half=span*(soda?.382f:plain?.356f:.366f);
                float height=soda?3.061f:plain?2.974f:3.014f;
                // At the tea hatch, stop two stripes short of the fork. The
                // two lengths of the front rail meet behind the utility pole.
                bool tea=style==3&&s>0;
                int panels=soda?11:plain?9:13;
                float pitch=2*half/panels;
                float end=tea?half-2*pitch:half,fold=4*pitch-half;
                auto lip=[&](float x){
                    float t=x<fold?(x+half)/(fold+half):(end-x)/(end-fold);
                    // The old arm defined the fracture bounds, 1.132 + .022 * sin(incline).
                    return v(x,-1.1407243f+.082f*t,2.4f);
                };
                auto rail=[&](float x){return lip(x)+v(0,.030f,-.0083f);};
                block(v((end-half)*.5f,-.057f,height),v(end+half+.045f,.128f,.076f),darkWood);
                for(int d:{-1,1}){
                    V shoe=v((span*.5f-.17f)*d,-.021f,1.977f);
                    V tip=v(span*.35*d,-1.132,2.4);
                    if(tea)tip=rail(tip.x-(d>0?2*pitch:0.f));
                    V elbow=mix(v(tip.x,0,1.911),tip,.5f);
                    block(shoe,v(.071f,.042f,.164f),pipe);
                    block(shoe-Y*.095f,v(.052f,.196f,.059f),pipe);
                    rod(shoe-Y*.185f,elbow,.023f,pipe);
                    rod(elbow,tip,.022f,pipe);
                    rod(elbow-X*.039f,elbow+X*.039f,.036f,brass(0xac8854),6,-1,true);
                }
                if(garage){
                    V a=v(0,-.084f,height),b=v(0,-1.116f,2.405f);
                    Mat zinc(0x647975,WornSteel,1.47f,.71f,.25f);
                    beam(a,b,.041f,2*half,zinc,0,X);
                    for(int j=-4;j<=4;j++){
                        V d=v(j*half*.246f,0,.031f);
                        beam(a+d,b+d,.025f,.032f,zinc.tint(1.23f),0,X);
                    }
                    block(v(0,-1.117f,2.341f),v(2*half,.042f,.138f),zinc.tint(.76f));
                    block(v(0,-1.113f,2.278f),v(2*half+.024f,.048f,.023f),pipe);
                }else{
                    Mat cloth(soda?0x49847b:plain?0x4f715b:0xd89b50,Chalk,1,.87f);
                    Mat linen(0xf1d8a9,Chalk,1,.87f);
                    if(tea){
                        panels-=2;
                        line({rail(-half),rail(fold),rail(end)},.022f,pipe,8);
                        block(rail(fold)+v(0,.006f,-.011f),v(.062f,.048f,.046f),pipe);
                    }else rod(v(-half,-1.107f,2.398f),v(half,-1.107f,2.398f),.022f,pipe,7);
                    for(int i=0;i<panels;i++){
                        Mat m=(plain?i==1||i==panels-2:i%2==1)?linen:cloth;
                        V a=v(i*pitch-half,-.095f,height),b=v(a.x,-1.14f,2.4f);
                        V u=X*pitch;
                        if(tea){b=lip(a.x);u=lip(a.x+pitch)-b;}
                        V mid=(a+b)*.5f-Z*(soda?.057f:.034f);
                        V next=mid+v(pitch,u.y*.5f,0);
                        // Unroll the same seam over the sloping top and
                        // down the front of the cloth, including the hems.
                        auto sheet=[&](V l,V d,V r,V h,Mat dye,float top,float bottom,float taper=0.f){
                            auto base=vertices.size();
                            quad(l,d,r,h,dye.edge(1));
                            vertices[base].uv=uv(0,top);
                            vertices[base+1].uv=uv(taper,bottom);
                            vertices[base+2].uv=uv(1.f-taper,bottom);
                            vertices[base+3].uv=uv(1,bottom);
                        };
                        sheet(a,mid,next,a+X*pitch,m,0,.428f);
                        sheet(mid,b,b+u,next,m,.428f,.848f);
                        V c=b+v(0,.016f,plain?-.091f:soda?-.149f:-.117f);
                        sheet(b,c,c+u,b+u,m,.848f,.945f);
                        V hem=c+v(0,.009f,plain?-.031f:soda?-.049f:-.082f);
                        float taper=plain?0.f:soda?.18f:.31f;
                        V inset=u*taper;
                        sheet(c,hem+inset,hem+u-inset,c+u,plain?linen:m,.945f,1,taper);
                    }
                }
            }
            if(floors>1){
                bool keys=style==4,washing=keys||style==1||(style==3&&s>0);
                constexpr float barY=-.562f,barZ=3.516f;
                if(washing){
                    rod(v(-1.942f,barY,barZ),v(1.942f,barY,barZ),.015f,pipe,7);
                    for(int d:{-1,1})rod(v(d*1.835f,0,barZ),v(d*1.835f,barY,barZ),.024f,pipe,6);
                }
                const int dye[]={0xebe0c7,0x954f40,0xb5c6bc,0x42636a,0xd8ac6b};
                for(int j=-2;j<=2;j++){
                    // All six upstairs frontages must advance the town seed by five.
                    float length=r.rnd(.43,.9);
                    bool shirt=j==(keys?-s:s);
                    if(!washing||(!keys&&!shirt&&j!=2&&j!=-2))continue;
                    float x=j*.58;
                    Mat fabric(dye[(style+j+2+(s>0?1:0))%5],Chalk,1,.91f);
                    auto shoulder=[&](int i){
                        float dip=shirt&&(i==2||i==3)?.064f:0.f;
                        return v(x-.24+i*.092,barY,barZ-dip);
                    };
                    // Keep the old hems on bare fronts. Shorter towels clear the canopies.
                    auto hem=[&](int i){
                        float a=x-.24+i*.092;
                        return v(a+.014,-.536f-.147+.013*cos(i),keys?3.612f-length:barZ-.105f-length*.68f);
                    };
                    for(int i=0;i<5;i++)
                        quad(shoulder(i),hem(i),hem(i+1),shoulder(i+1),fabric.tint(i%2?.95f:1.f));
                    for(int d:{-1,1}){
                        int i=d<0?0:5;
                        V a=shoulder(i);
                        block(a,v(.022f,.044f,.071f),darkWood);
                        if(shirt){
                            V b=mix(a,hem(i),.39f);
                            quad(a,a+v(.099f*d,-.019f,-.076f),b+v(.067f*d,0,.018f),b,fabric,-Y);
                        }
                    }
                }
            }
        });
    });
    finishart::finishWalls(*this,facadeStart);
    still(ac,origin*trans(v(.371*span,-.227,2.508))*scale(.823f));
    link(K::Roof,road(front+2.63*s,y),v(5.26,span-.04,top+.78),start);
    for(float side:{-1.f,1.f}){
        start=mark();
        float py=y+side*span*.319;
        // Keep a straight exit from the bottle shop with room on both
        // sides for the widest toy. The base follows this exact pose.
        float px=front-.6f*s;
        if(s>0&&py<1.1f)px=4.284f;
        // Leave the bicycle's rear wheel and the brick tree beds clear.
        // Keep the original item order so old damage masks still apply.
        if(s>0&&py>3.7f&&py<3.8f)py=3.997f;
        if(s>0&&py>5.6f&&py<5.7f)py=6.452f;
        if(s<0&&py>3.7f&&py<3.8f)px=-4.283f;
        locate(treePot,road(px,py,.134),r.rnd(),r.rnd(.8,1.5));
        link(K::Pot,road(px,py,.125),v(.39,.39,.73),start);
    }
}
void Scene::street(){
    Mat groundMat(0x9f8c7b,Paving,2.14,.8),asphalt(0x786e68,Tarmac,4.1,.78),
        curb=stone(0xc4ad93,1.4),wall=Mat(0xbdab94,Brick,1.8,.8),rail=stone(0xa79882,1.21);
    int start=mark();
    part([&]{
        for(float side:{-1.f,1.f}){
            if(side>0)fizz::doorWall(*this,wall);
            else{
                // Leave space for the two leaves, the rebate and the narrow
                // glass transom. Keep the upper storey and the two far windows.
                block(v(-5.19675f,-.083f,1.51f),v(2.3135f,.37f,3.27f),wall,.012f);
                block(v(-2.91925f,-.083f,1.51f),v(.2015f,.37f,3.27f),wall,.012f);
                block(v(-3.53f,-.083f,2.185f),v(1.02f,.37f,1.92f),wall);
                Mat trim=paint(0x34685b);
                block(v(-3.53f,.131f,2.053f),v(1.032f,.073f,.918f),trim,.009f);
                block(v(-3.53f,.169f,2.053f),v(.915f,.023f,.793f),window());
                for(float u:{-.309f,0.f,.309f})block(v(-3.53f+u,.189f,2.053f),v(.031f,.048f,.803f),trim,.004f);
                for(float z:{1.629f,2.212f,2.468f})block(v(-3.53f,.2f,z),v(1.f,.048f,.037f),trim,.004f);
            }
            for(int j=1;j<3;j++){
                float x=side*(3.87+.87*j)+(side>0?.074f:0.f);
                block(v(x,.116,1.81),v(.773,.065,1.43),paint(0x516566),.009);
                Mat jade=paint(side>0?0x21695e:0x34685b);
                block(v(x,.155,1.86),v(.637,.025,1.13),window());
                for(int k=-1;k<=1;k++)block(v(x+k*.304,.192,1.86),v(.035,.053,1.168),jade,.005);
                for(float h:{1.32f,2.071f,2.401f})block(v(x,.201,h),v(.658,.047,.045),jade,.005);
                if(side<0){
                    for(float h:{1.09f,2.502f})block(v(x,.19,h),v(.898,.197,.079),wood(0x8d6141),.008);
                }else if(j==1){
                    // A deep, continuous shelf. Keep all pots and
                    // projecting brackets to the right of the door stone.
                    block(v(x+.435f,.287f,1.092f),v(1.756f,.38f,.083f),wood(0x906440),.008f);
                    block(v(x+.435f,.188f,2.502f),v(1.756f,.192f,.079f),wood(0x805536),.008f);
                    for(float u:{-.314f,.435f,1.184f}){
                        V shoe=v(x+u,.093f,.779f),tip=v(x+u,.42f,1.062f);
                        beam(shoe,tip,.044f,.043f,wood(0x785039),0,X);
                    }
                    continue;
                }
                for(int i:{-1,1}){
                    V a=v(x+i*.251,side>0?.341f:.304f,side>0?1.228f:1.308f);
                    block(a,v(.256,.229,.193),Mat(0xa25532,Brick,1.52),.013);
                    for(int t=0;t<7;t++){
                        float th=t*2.397f+float(j);
                        blade(a+Z*.069f,heading(th)*.167f+Z*(.168f+.121f*cosf(t*1.41f)),.083,.62,Mat(0x82923f,Leaf));
                    }
                }
            }
            float x=4.75f*side;
            Mat timber=wood(0x705039),aged=paint(0x235452);
            block(v(x,.209,2.778),v(3.43,.217,.215),timber,.017);
            float skirt=side<0?2.305f:2.091f;
            block(v(x+side*.5f*(3.41f-skirt),.187,.31),v(skirt,.231,.582),Mat(0x88765e,Brick,1.522));
            for(int j=side<0?-7:-1;j<=(side<0?2:6);j++)
                block(v(x+j*.21,.324,.336),v(.194,.066,.479),aged,.007);
            if(side>0)block(v(5.27f,.332f,.561f),v(1.725f,.063f,.027f),paint(0xd29738));
            for(float end:{-1.f,1.f}){
                float u=side<0?(end>0?-4.205f:x+end*1.47f):(end<0?4.416f:6.22f);
                block(v(u,.239,1.535),v(.119,.121,3.13),timber,.017);
            }
            for(int j=-10;j<=10;j++){
                float u=x+j*.17f;
                rod(v(u,.014,3.289),v(u,.667,3.006),.095,Mat(0x625347,Roof,1.64),8,-1,true);
            }
            V sign=v(x,.353,2.745);
            if(side>0)fizz::shopBoard(*this);
            else{
                block(sign,v(1.227,.057,.413),timber,.021);
                letteringPanel(sign+Y*.037f,-X*1.143f,Z*.359f,RoadName,0x225350);
                for(float t:{-1.f,1.f})lantern(sign+v(t*.911,.164,-.133),.486,true);
            }
            Random sprig{uint32_t(364571+side)};
            for(int j=0;j<14;j++){
                V a=sign+v((sprig.rnd(.682,1.63))*(j%2?1:-1),.091,.27);
                V b=a-Z*sprig.rnd(.11,.81);
                bool visible=side<0||a.x>5.42f;
                if(visible)rod(a,b,.007,wood(0x6c7743),6);
                for(int n=0;n<8;n++){
                    V d=unit(sprig.box(.56,.73,.27)-Z*.32f);
                    float length=sprig.rnd(.11,.26);
                    if(visible)blade(mix(a,b,n/7.f),d*length,.067,.33,Mat(n%2?0x627e38:0x849746,Leaf));
                }
            }
            for(auto k:{-1,1}){
                if(side>0||k>0)continue;
                V hub=v(x+k*.794f,.388,.481);
                ring(hub,Y,.372,.069,tire(),24,8);
                ring(hub,Y,.321,.024,steel(0x8c7969,.71),24,6);
                for(int t=0;t<14;t++)rod(hub,hub+v(.32*cosf(t*tau/14),0,.32*sinf(t*tau/14)),.0067,steel(),5);
            }
        }
    });
    link(K::Workshop,O,O,start,-1,shopID);
    alley::street::PotSeats potSeats;
    const size_t firstShop=sites.size();
    // The last trunk sits between the key shop and the stone rail.
    const V trunks[]={road(-2.459,1.57),road(4.04,5.56),road(-3.66,7.44),road(3.92,12.48),road(-3.79,16.38)};
    part([&]{
        // The lip, aprons, gutter stones, patched road and sloped sidewalks
        float split[]={-.023f,0,.5f,1.10f,20.10f,23.f,24.5f};
        for(int k=0;k<6;k++){
            float a=split[k],b=split[k+1];
            V u=road(-3.34,a,-.001),d=road(-3.34,b,-.001);
            grid(u,X*6.68,d-u,16,1+(int)((b-a)*3),k<3?groundMat:asphalt);
            if(k==4){
                block(road(0,22.30,-.096),v(30,4.39,.174),asphalt);
            }
        }
        for(int s:{-1,1}){
            V normal=unit(v(0,.145,1));
            for(int j=0;j<23;j++){
                float a=j*.848f,b=a+.848f;
                V p=road(s*3.331,a,.105),q=road(s*3.331,b,.105);
                if(s>0&&j<2){
                    // Preserve the single curb tint sample in each course.
                    fizz::landing(*this,j,curb.tint(r.rnd(.86,1.025)),wall);
                    continue;
                }
                if(s<0&&j==0){
                    // A dropped kerb. The first 47 cm stay flat under the
                    // swing of both doors, followed by a short stone ramp.
                    auto surface=[](float x,float y){
                        return road(x,y,.105f*darkroom::apron(x,y));
                    };
                    constexpr float edges[]={-6.731f,-4.49f,-4.36f,-4.23f,-4.1f,-3.331f};
                    constexpr float cuts[]={0.f,.47f,.5645f,.659f,.7535f,.848f};
                    for(int a=0;a<5;a++)for(int i=0;i<5;i++){
                        float x0=edges[i],x1=edges[i+1],y0=cuts[a],y1=cuts[a+1];
                        V u=surface(x0,y0),v1=surface(x1,y0),w=surface(x1,y1),t=surface(x0,y1);
                        quad(u,v1,w,t,stone(0xae9f91),unit(crossp(v1-u,t-u)));
                    }
                    for(int a=0;a<5;a++){
                        float y0=cuts[a],y1=cuts[a+1];
                        V u=surface(-3.331f,y0),w=surface(-3.331f,y1);
                        V v1=road(-3.205f,y0,.001f),t=road(-3.205f,y1,.001f);
                        quad(u,v1,t,w,curb,unit(crossp(v1-u,w-u)));
                    }
                    auto edge=curb.tint(r.rnd(.86,1.025));
                    block(v(-5.603f,.424f,-.089f),v(2.204f,.836f,.195f),edge,.005f);
                    block(v(-4.961f,.423f,-.188f),v(3.41f,.836f,.247f),wall);
                    continue;
                }
                quad(p,q,q+X*s*3.4,p+X*s*3.4,stone(0xae9f91),normal);
                V c=mix(p,q,.5f);
                at(trans(c)*rx(descent(c.y)),[&]{
                    block(v(0,0,-.071),v(.221,.845,.196),curb.tint(r.rnd(.86,1.025)),.012);
                    block(v(s*1.837,0,-.179),v(3.6,.846,.25),wall);
                    if(j%4!=3){
                        block(v(-s*.218,0,-.137),v(.223,.836,.081),stone(0x827160),.005);
                        return;
                    }
                    // The two cut stones tuck under the casting by 2 mm. Keep
                    // the original drain centre, crest and the full gutter width.
                    constexpr float half=.1865f,rim=.080f;
                    V seat=v(-s*.224f,-.044f,-.09f);
                    Mat iron(0x696257,WornSteel,.68f,.74f,.23f),well(0x242423,Solid,1,.96f);
                    for(int d:{-1,1}){
                        float end=d*.418f,cut=seat.y+d*(half-.002f);
                        block(v(-s*.218f,(cut+end)*.5f,-.137f),v(.223f,fabsf(end-cut),.081f),stone(0x827160),.005f);
                        float outer=.1115f+d*s*.006f;
                        block(seat+v(d*(outer+rim)*.5f,0,-.009f),v(outer-rim,2*half,.018f),iron);
                    }
                    block(seat-Z*.009f,v(.018f,2*half,.018f),iron);

                    // One continuous folded surface between the rails. The
                    // recessed bed clears the sloped road even inside the slots.
                    V reach=X*(rim+.001f),last=seat-v(0,half,.018f);
                    auto fold=[&](float y,float z,Mat m){
                        V next=seat+v(0,y,z);
                        quad(last-reach,last+reach,next+reach,next-reach,m);
                        last=next;
                    };
                    // Six crossbars like the ones further down the street.
                    Mat edge=iron.tint(.54f);
                    constexpr float pitch=.069f,bar=.028f,lip=-.004f,bed=-.0095f;
                    fold(-half,lip,edge);
                    for(int m=0;m<6;m++){
                        float y=-half+m*pitch;
                        fold(y+bar,lip,iron);
                        if(m==5)break;
                        fold(y+bar+.002f,bed,edge);
                        fold(y+pitch-.002f,bed,well);
                        fold(y+pitch,lip,edge);
                    }
                    fold(half,-.018f,edge);
                });
            }
            // Keep both verges on the shared random stream, even at empty joints.
            constexpr int joints[2][7]={{1,2,5,9,12,16,19},{3,4,7,10,14,15,18}};
            for(int j=0;j<108;j++){
                float y=r.rnd(.1,17.6),x=r.rnd(2.93,3.18);
                for(int k=0;k<3;k++){
                    V a=r.box(.047,.031,0);
                    float height=r.rnd(.018,.116),tone=r.rnd();
                    bool small=j%2;
                    if(j/2>=int(std::size(joints[0]))||(small&&k==2&&x<3.05f))continue;
                    int seam=joints[s>0][j/2];
                    float along=seam*.848f+a.y*.35f;
                    if(small){
                        float gap=.055f+.37f*fabsf(x-3.055f);
                        along+=(seam%4==3||y<8.85f)?-gap:gap; // Leave the drain grates clear.
                    }
                    float edge=small&&seam%3==1?2.998f:3.197f;
                    V root=road(s*edge+a.x*.21f,along,-.002f);
                    V d=unit(v(-s*(.056f+a.x*.62f),.061f*(k-1)+a.y*1.36f)),side=crossp(Z,d);
                    float h=(.044f+.91f*height)*(small?.66f:1.f);
                    float reach=(.036f+.43f*height+.74f*fabsf(a.x))*(small?.78f:1.f);
                    float droop=.12f+.26f*tone,width=.006f+.003f*(y/17.6f);
                    Mat grass(blend(0x31583d,0x719546,.13f+.76f*tone),Leaf,1,.88f);
                    // Curved ribbons lean out of the stone joint, with a darker root.
                    uint32_t first=uint32_t(vertices.size());
                    for(int n=0;n<4;n++){
                        float t=n==3?1.f:n*.36f;
                        V p=root+d*(reach*t*t)+Z*(h*t*(2.f-(1.f+droop)*t));
                        V normal=unit(Z*(reach*t)-d*(h*(1.f-(1.f+droop)*t)));
                        if(n==3){vertex(p,normal,uv(.5f,1),grass);break;}
                        V wing=(side+normal*(a.y*11.f*t))*(width*(n==1?1.f:.64f));
                        vertex(p-wing,normal,uv(0,t),grass,.42f+.57f*t);
                        vertex(p+wing,normal,uv(1,t),grass,.42f+.57f*t);
                    }
                    quadI(first,first+2,first+3,first+1);
                    quadI(first+2,first+4,first+5,first+3);
                    triI(first+4,first+6,first+5);

                    if(!small&&k==1&&seam==(s<0?2:15)){
                        V bud=root+d*.037f+Z*(.109f+.18f*height);
                        V stem=X*.0019f;
                        quad(root-stem,root+stem,bud+stem,bud-stem,grass);
                        for(int t=0;t<5;t++){
                            V petal=heading(t*tau/5.f+y)*.018f,wing=crossp(Z,petal)*.32f;
                            petal.z=.005f+petal.x*.29f-petal.y*.34f;
                            quad(bud,bud+petal*.56f-wing,bud+petal,bud+petal*.56f+wing,Mat(0xded4b2,Solid,1,.9f));
                        }
                        tri(bud+v(-.005,-.003,.002),bud+v(.005,-.003,.002),bud+v(0,.005,.002),Mat(0xa78038));
                    }
                }
            }
        }
        for(int j=0;j<7;j++){
            float y=3.82+j*2.17;
            V a=road(.032,y,.0002),d=road(.032,y+.92,.0002);
            quad(a-X*.035,a+X*.035,d+X*.035,d-X*.035,stone(0xead3a4));
        }
        potSeats.lay(*this);
        for(int j=0;j<int(std::size(trunks));j++)alley::street::bed(*this,trunks[j],j);
        alley::street::boarding(*this);
        // A few curled leaves collect below the canopies and beside the doorstep.
        constexpr float drifts[2][3]={{1.57f,7.44f,16.38f},{.94f,5.56f,12.48f}};
        for(int i=0;i<380;i++){
            float y=r.rnd(.06,17.43),s=r.integer(2)?1:-1;
            float x=s*r.rnd(i%3==0?.10:2.43,3.21);
            float angle=r.rnd(-pi,pi),a=r.rnd(.015,.066),tone=r.rnd();
            // Draw only after all six samples so the following houses keep their seeds.
            if(i%7>1)continue;
            if(i%7==1){
                // Low, matte chips against the asphalt seam.
                x=s*(2.74f+fabsf(x)*.071f);
                at(trans(road(x,y,-.001f))*rx(descent(y))*rz(angle),[&]{
                    float w=a*.33f;
                    V rim[]={X*w,Y*w*.74f,-X*w*.81f,-Y*w*.56f};
                    Mat grit(blend(0x66564b,0x918577,tone),Solid,1,.94f);
                    for(int n=0;n<4;n++)tri(rim[n],rim[(n+1)%4],v(.17f,-.04f,.39f)*w,grit);
                });
                continue;
            }
            if(i%3){
                y=drifts[s>0][(i/21)%3]+.086f*(y-8.745f);
                x=s*(2.48f+.55f*(fabsf(x)-2.43f));
            }else{
                x=s*(.61f+.69f*fabsf(x));
                y=std::max(.15f,y);
            }
            float size=.023f+.64f*a,wide=.31f+.16f*fabsf(sinf(angle));
            float roll=(i/7)%2?1.f:-1.f;
            V axis=across(angle),side=heading(angle),up=unit(v(0,-tanf(descent(y)),1));
            // Follow the slope at each vertex. The midrib touches down and one edge curls up.
            auto atLeaf=[&](float u,float w,float lift){
                V q=(axis*u+side*w)*size;
                return road(x+q.x,y+q.y,.0006f+lift*size);
            };
            int hue=blend(i%4?0x765038:0x59633b,0xae813c,tone);
            Mat leaf(hue,Leaf,1,.91f);
            uint32_t base=vertex(atLeaf(-.85f,0,.025f),up,uv(.5f,0),leaf,.68f);
            for(int row:{0,1})for(int k=-1;k<=1;k++){
                float u=row?.27f:-.49f,w=k*wide*(row?1.f:.79f);
                float curl=k==0?0.f:(k==roll?.13f+.14f*tone:.052f);
                V p=atLeaf(u,w+roll*.042f,(row?.024f:0.f)+curl*(row?1.f:.59f));
                V normal=unit(up-side*(curl*k*2.2f)-axis*(row?.14f:-.05f));
                vertex(p,normal,uv(.5f+.5f*k,row?.67f:.27f),leaf,row?.96f:.82f);
            }
            vertex(atLeaf(1,-.17f*roll,.082f+.22f*tone),unit(up-axis*.34f),uv(.5,1),leaf);
            for(uint32_t n=base+1;n<=base+2;n++){
                triI(base,n,n+1);
                quadI(n,n+3,n+4,n+1);
                triI(n+3,base+7,n+4);
            }
            tri(atLeaf(-1.19f,-.06f*roll,.01f),atLeaf(-.78f,-.045f,.024f),
                atLeaf(-.78f,.045f,.024f),Mat(0x725338,Solid,1,.9f));
        }
    });
    for(int s:{-1,1}){
        float y=.053;
        for(int j=0;j<4;j++){
            float w=(j==0?4.52:(j==1?5.74:4.53));
            homes(s,y+w*.5,w,j+(s==1?2:1));y+=w;
        }
    }
    Models::leaves();
    for(int s:{-1,1}){
        int start=mark();
        part([&]{
            for(int i=0;i<6;i++){
                V p=road(s*(.92+i*.55),16.92,.0);
                block(p+Z*.292,v(.095,.125,.584),rail,.008);
                block(p+Z*.592,v(.142,.155,.06),curb,.007);
                if(i<5)for(int k=0;k<2;k++)block(p+v(s*.274,0,.215+k*.225),v(.564,.079,.078),rail,.006);
            }

        });
        link(K::Fence,road(s*2.296,16.92),v(2.842,.125,.61),start);
    }
    float height[]={6.32,6.62,6.11,5.66,5.2};
    for(int j=0;j<5;j++){
        int from=mark();
        tree(trunks[j],height[j],j<2?2:1);
        treeID[j]=link(K::Tree,trunks[j],v(.56,.56,height[j]),from);
    }
    // Lower, overhanging branches frame the sky and cast dappled shade on the pavement.
    Random g{173942};
    for(int side:{-1,1}){
        start=mark();
        part([&]{
            Mat bark=Mat(0x62472f,Bark,.94,.94f);
            V a=side<0?v(-2.402,1.593,1.53):v(3.948,5.577,1.281);
            V b=side<0?v(-2.012,2.698,2.143):v(3.092,5.782,1.948);
            V c=side<0?v(-.784,3.947,2.617):v(1.256,5.537,2.353);
            // The eastern bough used to finish behind the awning. Continue
            // its own twelve-sided rim back into the trunk, in the same draw.
            if(side>0){
                V root=v(3.925f,5.082f,1.3f),axis=unit(b-a);
                V w=unit(crossp(Y,axis)),u=crossp(axis,w),rear=crossp(Y,w);
                M frame=along(a,b);
                float half=len(b-a)*.5f,back=half+len(a-root);
                for(int i=0;i<=12;i++){
                    float angle=tau*i/12;
                    V spoke=v(cosf(angle),sinf(angle)),n=vec(frame,spoke);
                    float x=dotp(n,w),z=dotp(n,u);
                    V p=root+w*(.112f*x)+rear*(.052f*z);
                    V q=pt(frame,spoke*.102f-Z*half);
                    uint32_t j=vertex(p,unit(w*(.052f*x)+rear*(.112f*z)),uv(angle*.102f,back),bark);
                    vertex(q,n,uv(angle*.102f,half),bark);
                    if(i)quadI(j-2,j,j+1,j-1);
                }
            }
            rod(a,b,.102,bark,12,.074);rod(b,c,.077,bark,11,.027);
            ball(b,.081,bark,9,6);
            for(int j=0;j<17;j++){
                V start=mix(b,c,(j+1)/17.f);
                V tip=start+g.box(.46,.6,.28)+Z*g.rnd(-.123,.42);
                if(fabs(tip.x)<.58)tip.x=side*.595;
                rod(start,tip,.023,bark,7,.009);
                for(int k=0;k<4;k++){
                    float angle=g.rnd(-pi,pi);
                    V centre=tip+heading(angle)*g.rnd(.03,.23);
                    rod(tip,centre,.008,bark,5,.004);
                    still(bough[g.integer(5)],pose(centre,angle)*rx(g.rnd(-.4,.46))*scale(g.rnd(.5,.883)));
                }
            }
        });
        link(K::Tree,O,O,start,-1,treeID[side>0]);
    }
    // Cables sag between wooden utility poles, secondary lines hung just below
    {
        Mat wire=Mat(0x332b26,Rubber),pole=wood(0x775a40,.68),ceramic=lacquer(0xc1d1be);
        V prev=road(3.254,-5.0,6.92);
        start=mark();
        part([&]{
            // The service mast was planted through the old empty bay.
            // Support its original axis on the projecting roof beam, above
            // the soda shop's 3.10 m ceiling. Keep both wire anchors fixed.
            constexpr float foot=3.184f/6.92f;
            V shoe=mix(v(3.271,-5.0,0),prev,foot);
            block(v(3.053f,-5.f,3.201f),v(.678f,.214f,.169f),pole);
            rod(shoe,prev,mix(.093f,.067f,foot),pole,12,.067);
            cyl(shoe+Z*.122f,.093f,.077f,steel(0x575349,.57f),10);
            for(float h:{.0f,.51f})block(prev-Z*h,v(1.55,.127,.081),pole,.01);
        });
        link(K::Workshop,O,O,start,-1,shopID);
        for(int j=0;j<3;j++){
            V a=road(j?3.525f:3.196f,j*6.97+1.26,.063);
            start=mark();part([&]{
            V b=a+v(-.108,.084,6.791);
            rod(a,b,.096,pole,12,.071,true);
            for(int k:{0,1}){
                block(b-Z*(.51*k),v(1.55,.127,.081),pole,.007);
                for(int i=-1;i<=1;i++){
                    V p=b+v(.662*i,0,.17-.51*k),q=prev+v(.662*i,0,.17-.51*k);
                    cyl(p-Z*.089f,.063,.15,ceramic,10);
                    V A=q;for(int n=1;n<=10;n++){
                        float t=n*.1f;
                        V C=mix(q,p,t)-Z*((1.82f+i*.39f)*t*(1-t));rod(A,C,.0125,wire,5);A=C;
                    }
                }
            }
            prev=b;
            });
            link(K::Pole,a,v(.212,.212,7.14),start);
        }
    }
    for(int j:{0,1}){
        start=mark();
        V b=j?road(-3.751,9.312,.106):road(3.69,2.78,.106);
        // Pitch the whole assembly in the street frame. The tyre centres
        // must be one radius above the slope even on the opposite verge.
        still(bike,trans(b)*rx(descent(b.y))*pose(O,j?-1.51:1.46)*scale(j?.97:1.01));
        link(K::Bike,b,v(.45,1.71,1.07),start);
    }
    for(int j=0;j<2;j++){
        start=mark();V b=road(-3.792,2.92,.11+j*.448);
        locate(crate,b,.172*j,1.18);
        link(K::Box,b,v(.84,.68,.449),start);
    }
    for(int i=0;i<3;i++){
        start=mark();V b=road(-3.72,3.61+.622*i,.14);
        locate(treePot,b,.244*i,r.rnd(.73,1.59));link(K::Pot,b,v(.485,.485,.89),start);
    }
    potSeats.settle(*this,firstShop);
    lowerStreet();
}
}
