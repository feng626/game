#include "World.hpp"
namespace alley {
void Scene::hatch(){
    // Adjacent sections sample precisely the same fracture curve and timber UVs.
    // The end grain only shows when the matching section has actually broken away.
    Random grain{51949};
    constexpr int cuts=11;
    for(int j=0;j<bars;j++){
        float z[4][cuts+1];
        for(int i=0;i<=cuts;i++){
            z[0][i]=.004;
            z[1][i]=.218f+grain.rnd(-.079,.071);
            z[2][i]=.489f+grain.rnd(-.119,.098);
            z[3][i]=.752f+grain.rnd(-.006,.006);
        }
        Mat end=wood(0xedb979,.316f).pan(j*.31,.1f),raw=wood(0xa46a3b,.351f).rotUV(),
            face=paint(j%3==1?0xbd4830:0x37816e,.472f).pan(j*.17,.151*j).edge(.34f);
        for(int k=0;k<splinters;k++)woodChip[plankID(j,k)]=model([&]{
            auto edge=[&](int i,int h,int side){return v((float(i)/cuts-.5f)*.132f,side*.018f,z[h][i]);};
            for(int i=0;i<cuts;i++){
                for(int s:{-1,1})quad(edge(i,k,s),edge(i+1,k,s),edge(i+1,k+1,s),edge(i,k+1,s),s>0?face:raw,Y*s);
                for(int h:{k,k+1})quad(edge(i,h,-1),edge(i,h,1),edge(i+1,h,1),edge(i+1,h,-1),end,
                                        unit(crossp(edge(i+1,h,-1)-edge(i,h,-1),Y))*(h==k?-1:1));
            }
            for(int i:{0,cuts})quad(edge(i,k,-1),edge(i,k+1,-1),edge(i,k+1,1),edge(i,k,1),raw,X*(i==0?-1:1));
            float mid=k==0?.063f:k==1?.325f:.674f;
            // Ground bites take the bottom piece first. The cable ferrules
            // and the shop's stamped brass shoe come away with that wood.
            if(k==0&&std::abs(j-bars/2)<=1){
                bool centre=j==bars/2;
                Mat trim=centre?brass(0xc6843a):steel(0x876044,.58f);
                V p=v(0,.0184f,mid);
                block(p,v(.108f,.0015f,centre?.052f:.021f),trim,.0006f);
                if(centre){
                    block(p+Y*.001f,v(.056f,.001f,.039f),lacquer(0x63372b,.48f),.0004f);
                    streak(p+Y*.0017f,-X*.047f,Z*.067f,brass(0xffdb91));
                }
                // Rubbed finish from repeated knocks, below the fracture line.
                for(int side:{-1,1}){
                    V heel=v(.0659f*side,.0184f,.025f);
                    tri(heel,heel-X*side*.013f,heel+Z*(side<0?.073f:.046f),raw,Y);
                }
            }
            for(int d:{-1,1}){
                V p=v(.036*d,.019,mid);
                rod(p,p+Y*.004,.006,brass(0xdaae70),8,-1,true);
            }
            if(k==1){
                V pos=v(0,.021,.339f);
                bool centre=j==bars/2;
                ring(pos,Y,.037,.006,centre?brass(0xe5b264):steel(0x84664d,.63f),17,6);
                if(centre)rod(pos,pos+Y*.01,.027,brass(0xbd7a39),11,-1,true);
            }
        });
    }
}
void Scene::yard(){
    hatch();
    // The four shop toys feed into the clockwork court. Retain every previous room/lot index.
    auto toy=[&](K k,float x,float y,float angle=0){
        put(k,x,y,angle,1,Route::Windup);
    };
    toy(K::WindMouse,.28,-2.816,-2.23);
    toy(K::Hopper,-.389,-4.516,1);
    toy(K::TapeSnail,-1.372,-1.605,.96);
    toy(K::TinBug,1.139,-1.227,-1.51);
    toy(K::HatCat,1.675,-6.837,-.99);
    toy(K::SailCart,-1.597,-8.044,1.36);
    toy(K::Cuckoo,1.884,-9.538,-.66);
    toy(K::TinTiger,-1.816,-6.503,.68);
    toy(K::Skates,.765,-6.448,-1.7);
    toy(K::Drummer,-1.801,-9.217,.646);
    toy(K::ParaBird,.228,-7.265,.16);
    toy(K::LionTrain,0,-9.329,0);
    Mat oak=wood(0xa46029,.72),jade=paint(0x338475,.93),red=paint(0xc33224,.51),
        cream=paint(0xffe6ae,.34),gold=brass(0xefbc64),blue=paint(0x296571,.81),bulb(0xffca61,Lamp),
        brick(0xad7061,Brick,1.18,.78),wall(0xf5d499,Plaster,2.13,.81);
    constexpr int palette[]={0xce3926,0xe59b14,0x309182,0x255876,0xf3e4c4};
    for(int k=0;k<5;k++)domino[k]=model([&]{
        Mat col=paint(palette[k],.343f).edge(.26f);
        Mat ink=k==1||k==4?lacquer(0x173e48,.48f):cream;
        block(v(0,0,.189),v(.179,.047,.378),col,.011);
        for(int s:{-1,1}){
            // Pips read from either approach. A flush slotted head lets the
            // end tiles lie on the paving without a lamp buried in the ground.
            V n=Y*s;
            block(v(0,.024*s,.189),v(.135,.004,.006),ink);
            auto pip=[&](float x,float z){
                V q=v(x*s,.023f*s,.278f+z);
                rod(q,q+n*.004f,.015f,ink,10,-1,true);
            };
            if(!(k&1))pip(0,0);
            if(k>=1)for(int d:{-1,1})pip(.04f*d,.042f*d);
            if(k>=3)for(int d:{-1,1})pip(.04f*d,-.042f*d);
            V hub=v(0,.023f*s,.102f);
            rod(hub,hub+n*.002f,.043f,steel(0x563b2d,.51f),16,-1,true);
            rod(hub+n*.002f,hub+n*.004f,.034f,gold,14,-1,true);
            block(hub+n*.0045f,v(.038f,.0015f,.006f),lacquer(0x503524));
        }
    });
    // The top of the two lowering cords stays at this height under the
    // original curtain transform. Their inner tangents wind in opposite senses.
    constexpr float spindle=.397f,reel=.079f,anchor=.972f/.95f,cord=spindle-reel;
    int first=mark();
    // Warm stone, hand-cut blue bands and miniature railway set into the paving.
    part([&]{
        Random noise{344280};
        grid(v(-2.68,yardEnd,-.007),X*5.36,Y*4.705,23,18,stone(0x705447,.98),Z);
        for(int k=0;k<11;k++)for(int x=0;x<12;x++){
            V p=v((x-5.5)*.439,yardEnd+.208+.427*k,-.022);
            bool edge=k==0||k==10||x==0||x==11;
            block(p,v(.436,.424,.042),stone(edge?0x628d89:0xe2b480,.714).pan(x*.17,k*.37).tint(noise.rnd(.86,1.08)),.004);
            if(edge)at(trans(p+Z*.0215)*rz(pi*.25),[&]{block(O,v(.136,.136,.002),cream);block(Z*.001,v(.092,.092,.003),red);});
        }
        for(float k:{.819f,.857f})ring(v(0,-7.21,.002),Z,k,.005,gold,64,6);
        for(int j=0;j<27;j++){
            V q=heading(tau*j/27);
            at(trans(v(0,-7.21,.001)+q*.734f)*rz(-tau*j/27),[&]{
                tri(v(-.036,.044,0),v(.036,.044,0),v(0,-.063,0),red,Z);
            });
        }
        auto route=[&](float t){return v(1.747f*sinf(t),-7.857f-1.535f*cosf(t),.005);};
        for(int j=0;j<96;j++){
            float a=j*tau/96,b=(j+1)*tau/96;
            V q=route(a),r=route(b),n=unit(crossp(r-q,Z));
            if(j%2==0)beam(q-n*.092-Z*.004,q+n*.092-Z*.004,.031,.005,oak,0,Z);
            for(int s:{-1,1})rod(q+n*(.053*s),r+n*(.053*s),.006,steel(0xceac7a),5);
        }
    });
    part([&]{
        // A small enclosed theatre. Painted shutters punctuate the warm plaster.
        for(int side:{-1,1}){
            block(v(2.678*side,-7.859,1.06),v(.137,4.879,2.12),wall);
            block(v(2.601*side,-7.859,.284),v(.052,4.889,.568),brick);
            block(v(2.577*side,-7.859,.579),v(.095,4.889,.046),jade,.008);
            for(int n=0;n<5;n++){
                float y=-6.04-n*.907;
                block(v(2.584*side,y+.461,1.08),v(.099,.113,2.14),red,.009);
                block(v(2.564*side,y,1.33),v(.076,.774,1.12),blue,.005);
                for(int i=0;i<2;i++){
                    V p=v(2.535*side,y+.187*(i?1:-1),1.339);
                    block(p,v(.034,.329,.949),window(0x38707f));
                    for(int j=-3;j<=3;j++)block(p+v(-.041*side,0,.147*j),v(.027,.346,.026),cream);
                    block(p-X*.048*side,v(.017,.021,.935),cream);
                }
                block(v(2.49*side,y,.754),v(.224,.821,.064),red,.009);
                block(v(2.49*side,y,1.918),v(.333,.878,.074),jade,.012);
            }
            for(int i=0;i<34;i++){
                float y=-5.54-.139*i;
                rod(v(2.79*side,y,2.196),v(2.339*side,y,2.016),.082,tire(0x344f56),9,-1,true);
                rod(v(2.347*side,y,2.024),v(2.328*side,y,2.012),.049,jade,10,-1,true);
            }
        }
        block(v(0,yardEnd-.056,1.54),v(5.43,.143,3.08),brick);
        for(int s:{-1,1}){
            float x=1.624*s;
            block(v(x,yardEnd+.018,.87),v(1.58,.11,1.74),blue,.011);
            block(v(x,yardEnd+.05,.92),v(1.347,.097,1.269),window(0x365969),.021);
            for(int n=-4;n<=4;n++)block(v(x+n*.168,yardEnd+.099,.94),v(.028,.03,1.3),cream,.004);
            for(int n=-2;n<=2;n++)block(v(x,yardEnd+.104,.928+.284*n),v(1.377,.031,.033),cream,.007);
            for(int k=-4;k<5;k++)at(trans(v(x+k*.18,yardEnd+.361,1.736))*rx(-.265f),[&]{
                block(O,v(.181,.75,.047),k%2?red:cream,.008);
                rod(v(-.09,.358,-.034),v(.09,.358,-.034),.073,k%2?red:cream,12,-1,true);
            });
        }
    });
    part([&]{
        // Pavilion with an arch, four lanterns, a pair of striped poles and a raised clock.
        V c=v(0,-9.827,0);
        for(int s:{-1,1}){
            V foot=c+X*s*.569;
            rod(foot,foot+Z*1.213,.072,red,16,-1,true);
            for(float z:{.108f,.464f,1.073f}){
                cyl(foot+Z*z,.082,.044,gold,16);
                cyl(foot+Z*(z+.047),.078,.021,jade,16);
            }
            for(float k:{.79f,1.071f})lantern(c+v(s*k,.261,k==.79f?1.382:1.412),.44,true);
            for(int t=0;t<5;t++)block(foot+v(s*(.037*t),0,1.084+.048*t),v(.164+.147*t,.311+.043*t,.05),t%2?red:blue,.01);
        }
        rod(v(-.522f,-9.841f,anchor),v(.522f,-9.841f,anchor),.066f,red.tint(.65f),16,-1,true);
        block(c+Z*1.193,v(1.973,.513,.163),red,.021);
        block(c+Z*1.331,v(2.286,.627,.121),jade,.016);
        at(trans(c+v(0,.34,1.247)),[&]{
            block(O,v(1.38,.081,.391),gold,.012);
            block(Y*.033,v(1.329,.062,.335),blue,.014);
            letteringPanel(Y*.069,-X*1.22,Z*.315,ClockworkCourt,0x28564d);
        });
        for(int i=-11;i<=11;i++){
            float h=1.41+.254*powf(i/11.f,4);
            rod(c+v(.105*i,-.248,h+.15),c+v(.105*i,.399,h),.061,tire(0x345659),10);
            ball(c+v(.105*i,.397,h),.061,jade,10,5);
            ball(c+v(.105*i,.452,h),.023,bulb,8,5);
        }
        V clock=c+v(0,.11,2.066);
        rod(clock-Y*.189,clock+Y*.11,.492,red,32,-1,true);
        ring(clock+Y*.14,Y,.447,.042,gold,33,7);
        rod(clock+Y*.104,clock+Y*.173,.403,cream,33,-1,true);
        for(int i=0;i<12;i++)at(trans(clock+Y*.18)*ry(tau*i/12),[&]{block(Z*.329,v(.03,.019,.092),blue,.003);});
        rod(clock+Y*.231,clock+v(-.22,.231,.091),.021,blue);
        rod(clock+Y*.231,clock+v(.125,.231,.257),.016,blue);
        ball(clock+Y*.24,.043,gold);
    });
    part([&]{
        // Fixed brass pivots. Leave the two tiles at either railway crossing
        // free of floor fittings, out of the path of the train's wheels.
        for(int i=2;i<dominoCount-2;i++)at(pose(tileBase(i),tileYaw(i)),[&]{
            for(int s:{-1,1})block(v(s*.1f,0,.011f),v(.018f,.052f,.024f),blue);
            rod(v(-.111f,0,.022f),v(.111f,0,.022f),.011f,gold,8,-1,true);
        });
        // Stagger the feet so the near post clears the curved railway.
        V gong=courtGong();
        at(pose(gong,tileYaw(dominoCount-1)),[&]{
            for(int s:{-1,1}){
                V foot=v(.192f*s,.152f+.199f*s,.016f);
                block(foot,v(.078f,.145f,.032f),red,.006f);
                beam(foot,v(.192f*s,.152f,.448f),.037f,.036f,oak,.005f,X);
                V peg=v(.081f*s,.152f,.414f);
                for(int d:{-1,1})block(peg+v(.017f*d,0,.017f),v(.007f,.035f,.041f),jade);
                rod(peg-X*.028f,peg+X*.028f,.012f,gold,9,-1,true);
            }
            block(v(0,.152f,.448f),v(.462f,.065f,.048f),red,.009f);
        });
    });
    part([&]{
        // A canopy of flags, warm bulbs and foliage falling over the parapet.
        for(int row=0;row<3;row++){
            float y=-6.14-row*1.43;
            auto path=[&](int j){
                float x=j*.189;
                return v(x,y+x*(row%2?-.091:.12),1.895f+.089f*x*x+.082f*row);
            };
            for(int j=-14;j<14;j++){
                V a=path(j),b=path(j+1);
                rod(a,b,.006,oak,5);
                tri(a,b,mix(a,b,.5)+v(.038,.056,-.237),Mat(palette[(16+j+row)%5],Straw,.26));
                if((j&1)==0)ball(a-Z*.023,.027,bulb,9,5);
            }
        }
        for(int side:{-1,1}){
            foliage(v(3.116*side,-7.851,0),3.47,0x708d29,41+side,false);
            Random seed{uint32_t(29312+side)};
            for(int j=0;j<11;j++){
                float y=-5.934-j*.392f+seed.rnd(-.041,.040);
                if(j==6||j==2-(side>0)){
                    // A little raised planter with trailing foliage between the ceramic pots.
                    V a=v(side*2.413f,y,.119);
                    block(a-Z*.04,v(.213,.292,.151),oak,.006);
                    for(int k:{-1,1})block(a+Y*.121*k,v(.233,.021,.203),jade,.004);
                    for(int k=0;k<11;k++){
                        V d=heading(k*2.4f)*.168+Z*seed.rnd(.021,.243);
                        blade(a+Z*.026+Y*seed.rnd(-.06,.06),d,.042,.381,Mat(k%2?0x6d842d:0x608b47,Leaf));
                    }
                    continue;
                }
                float h=seed.rnd(.78,1.23);
                V foot=v(side*(2.413f+seed.rnd(-.073,.037)),y,.136*h);
                at(trans(foot)*scale(h),[&]{
                    spin(O,{{.062,-.132},{.099,-.01},{.112,.003},{.119,.052},{.096,.06}},Mat(j%4?0xb2522f:0x387b75,Glaze,.52,.63),16);
                    ring(Z*.044,Z,.113,.011,j%4?Mat(0xd87b40,Glaze):cream,17,5);
                    ring(Z*.008,Z,.108,.004,cream,17,5);
                    cyl(Z*.037,.096,.01,oak,13);
                    for(int i=0;i<12;i++){
                        float th=(j*11+i)*2.391f+side*.54f;
                        V d=heading(th)*seed.rnd(.087,.201)+Z*(.122+.101f*cos(th)+.064f*seed.rnd());
                        blade(Z*.037,d,seed.rnd(.027,.056),.55,Mat(i%2?0x408650:0x8dab34,Leaf));
                        if(i%4==1){
                            V top=d+Z*.119;
                            rod(Z*.041,top,.004,jade,5);
                            float a=seed.rnd(-.75,.75)-side*1.06;
                            flower(top,across(a),Z,heading(a),seed.rnd(.039,.067),j%3==1?0xee5c32:j%3?0xffdb5a:0xffeeab);
                        }
                    }
                });
            }
        }
    });
    festival.insert(festival.end(),fixed.begin()+first,fixed.end());fixed.resize(first);
    windVane=model([&]{
        ring(O,Y,reel-.008f,.008f,gold,20,5);
        for(int i=0;i<3;i++)at(ry(i*tau/3),[&]{
            block(Z*.04f,v(.019f,.013f,.057f),i?jade:cream);
        });
        rod(-Y*.042f,Y*.017f,.021f,gold,12,-1,true);
        rod(Y*.017f,Y*.022f,.012f,red,9,-1,true);
    });
    curtain=model([&]{
        // Sew the scalloped braid into the folds, with no floating overlay.
        Mat cloth(0xc83928,Straw,.39f,.84f),braid(0xffc463,Straw,.24f,.67f);
        auto fold=[](int i){return v(i*.0495f,i%2?.018f:-.014f);};
        auto scallop=[](int i){return .791f-.14f*sinf(fabsf(float(i))*pi*.1f);};
        for(int i=-10;i<10;i++){
            V a=fold(i),b=fold(i+1);
            float h=scallop(i),k=scallop(i+1);
            quad(a+Z*.1055f,a+Z*h,b+Z*k,b+Z*.1055f,cloth);
            quad(a+Z*h,a+Z*(h+.038f),b+Z*(k+.038f),b+Z*k,braid);
            quad(a+Z*(h+.038f),a+Z*.9965f,b+Z*.9965f,b+Z*(k+.038f),cloth.tint(.72f));
        }
        for(int s:{-1,1})rod(v(cord*s,.093f,.1055f),v(cord*s,.093f,anchor),.005f,braid,6);
    });
    festivalDrum=model([&]{
        // Model origin is the suspension pin. The brass tongue meets the
        // bevel of the last tile at full travel, clear of the disk itself.
        V c=-Z*.203f;
        for(int s:{-1,1})block(v(.081f*s,0,-.037f),v(.021f,.015f,.084f),red,.003f);
        rod(c-Y*.016f,c+Y*.016f,.16f,gold,32,-1,true);
        // Both faces are seen, from the hatch and then from the tile arc.
        for(int s:{-1,1}){
            ring(c+Y*(.016f*s),Y*s,.153f,.009f,red,26,5);
            ring(c+Y*(.016f*s),Y*s,.108f,.006f,blue,22,5);
        }
        ball(c,v(.061f,.071f,.061f),brass(0xf4be59),16,8);
        block(c-v(0,.046f,.159f),v(.082f,.062f,.031f),brass(0xcc8539),.005f);
    });
    turnKey=model([&]{
        // The weighted hem and the bow rise together without being squashed.
        block(v(0,.035f,.016f),v(.981f,.042f,.045f),blue,.006f);
        for(int s:{-1,1}){
            block(v(s*cord,.071f,.015f),v(.039f,.069f,.036f),gold,.004f);
            rod(v(s*cord,.093f,-.011f),v(s*cord,.093f,.048f),.012f,gold,9,-1,true);
            ring(v(.071f*s,.079f,.021f),Y,.069f,.013f,gold,16,5);
        }
        rod(v(0,.045f,.021f),v(0,.092f,.021f),.022f,gold,10,-1,true);
        rod(v(0,.079f,.021f),v(0,.079f,-.066f),.012f,gold,9);
        ball(v(0,.079f,-.066f),.019f,red,9,5);
    });
}
}
