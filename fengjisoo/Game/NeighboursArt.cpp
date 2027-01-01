#include "NeighboursPaths.hpp"

namespace alley::neighbours {
namespace {
const Mat straw(0xd59a4e,Straw,.49f,.79f),rush(0xf0c477,Weave,.54f,.83f);
const Mat milk(0xffebc6,Chalk,.6f,.82f),ink(0x282029,Solid,1,.79f);
const Mat skin(0xe4a16d,Chalk,.71f,.79f),indigo(0x263d4d,Denim,.62f,.80f);
const Mat red(0xb93827,Denim,.72f,.81f),jade(0x216660,Denim,.68f,.78f);

void people(Builder& b,Art& art){
    // A foot, trouser and cuff pivot at the same hip. The sole is a flat
    // datum so the walking pose can plant either foot on the steep grade.
    art.trouser=b.model([&]{
        b.rod(Z*.04f,v(0,.012f,-.322f),.107f,indigo,8,.084f);
        b.rod(v(0,.012f,-.316f),v(0,-.012f,-.52f),.085f,indigo,8,.076f);
        b.cyl(v(0,-.012f,-.515f),.081f,.05f,indigo.tint(1.52f),8);
        b.rod(v(0,-.012f,-.507f),v(0,-.012f,-.598f),.062f,milk,7);
        b.ball(v(0,.035f,-.588f),v(.081f,.142f,.054f),ink,8,4);
        b.block(v(0,.036f,.014f-hip),v(.137f,.218f,.028f),Mat(0x794131),.009f);
    });
    art.bag=b.model([&]{
        // A split-cane handle from the hand to the two rims.
        for(float d:{-1.f,1.f})
            b.line({O,v(0,.135f*d,-.035f),v(0,.185f*d,-.122f)},.015f,straw,5);
        b.at(scale(v(.76f,1,1)),[&]{
            b.spin(O,{{0,-.331f},{.137f,-.331f},{.198f,-.14f},{.183f,-.123f},{0,-.162f}},rush,10);
            for(float h:{-.143f,-.30f})b.cyl(Z*h,h<-.2f?.156f:.204f,.03f,wood(0xa05931),10);
            // Bent willow uprights and two layers of binding around the rim.
            for(int i=0;i<10;i++){
                V d=heading(tau*i/10.f);
                b.rod(d*.146f-Z*.304f,d*.199f-Z*.143f,.008f,straw,4);
            }
            b.ring(-.157f*Z,Z,.202f,.007f,straw,10,4);
            b.ring(-.129f*Z,Z,.202f,.006f,milk,10,4);
        });
        for(int i=0;i<3;i++){
            V q=v(i==1?.061f:-.042f,(i-1)*.087f,i==1?-.109f:-.119f);
            b.ball(q,.064f,Mat(i==2?0xffb62e:0xed721b,Glaze),7,4);
            b.tri(q+Z*.055f,q+v(.073f,.011f,.091f),q+v(.037f,.023f,.057f),jade,Z);
        }
    });
    for(int k=0;k<2;k++){
        auto& a=art.shopper[k];
        const Mat cloth=k?red:jade,trim=k?straw:milk;
        auto cap=[&](int n){
            if(!k){
                // Wide, shallow rice hat and its reddish binding.
                // A raised brim reveals the expression even on the uphill view.
                b.at(rx(.098f),[&]{
                    b.spin(O,{{.135f,.266f},{.361f,.212f}},wood(0x985434),n);
                    b.spin(O,{{.367f,.220f},{.115f,.369f},{0,.388f}},rush,n);
                    b.spin(O,{{.355f,.208f},{.371f,.214f},{.369f,.224f},{.344f,.234f}},red,n);
                    b.spin(O,{{.173f,.338f},{.118f,.373f},{.079f,.377f}},jade,n);
                    if(n>9){
                        b.ring(Z*.231f,Z,.354f,.005f,straw,n,5);
                        b.ring(Z*.301f,Z,.231f,.005f,straw,n,5);
                        for(int j=0;j<n;j+=2){
                            V d=heading(tau*j/n);
                            b.rod(d*.148f+Z*.354f,d*.359f+Z*.227f,.0048f,straw,4);
                        }
                        b.spin(O,{{.052f,.382f},{.038f,.399f},{0,.407f}},red,10);
                    }
                });
            }else{
                b.spin(O,{{.176f,.198f},{.239f,.236f},{.202f,.315f},{0,.342f}},jade,n);
                b.ball(v(0,.161f,.199f),v(.202f,.129f,.022f),indigo,n,3);
                b.block(v(0,.222f,.259f),v(.073f,.021f,.055f),straw);
                if(n>9){
                    b.ring(Z*.233f,Z,.239f,.006f,milk,n,5);
                    b.ball(v(0,.238f,.259f),v(.017f,.006f,.017f),red,8,4);
                    b.ball(Z*.344f,v(.031f,.031f,.014f),straw,8,4);
                }
            }
        };
        a.head=b.model([&]{
            b.ball(v(0,.012f,.118f),v(.193f,.18f,.184f),skin,16,10);
            b.ball(v(0,-.045f,.167f),v(.213f,.159f,.165f),ink,12,7);
            if(!k){
                b.ball(v(0,-.155f,.051f),.089f,ink,9,5);
                b.ring(v(0,-.159f,.086f),Z,.082f,.012f,red,10,5);
            }
            b.ball(v(0,.18f,.102f),v(.034f,.031f,.025f),skin.tint(1.08f),9,5);
            b.line({v(-.043f,.178f,.066f),v(0,.178f,.05f),v(.043f,.178f,.066f)},.006f,Mat(0x883d30),6);
            for(float s:{-1.f,1.f}){
                b.ball(v(.18f*s,.009f,.086f),v(.041f,.046f,.061f),skin,6,4);
                b.ball(v(.175f*s,.062f,.171f),v(.027f,.036f,.051f),ink,7,4);
                V eye=v(.083f*s,.174f,.135f);
                b.ball(eye,v(.022f,.017f,.029f),Mat(0x21151b,Glaze,.14f,.37f),8,5);
                b.ball(eye+v(.006f,.015f,.012f),.0075f,milk,6,4);
                b.rod(v(.068f*s,.169f,.185f),v(.114f*s,.149f,.178f),.009f,ink,5,.006f);
                b.at(trans(v(.124f*s,.142f,.098f))*rz(-.69f*s),[&]{
                    b.ball(O,v(.036f,.007f,.017f),Mat(0xde7654,Chalk),8,4);
                });
                if(!k)b.ball(v(.201f*s,.03f,.045f),.017f,brass(0xffc258),7,4);
            }
            cap(20);
        });
        a.torso=b.model([&]{
            b.at(scale(v(1,.751f,1)),[&]{
                b.spin(O,{{0,-.04f},{.237f,-.04f},{.218f,.201f},{.25f,.489f},{.152f,.556f},{0,.556f}},cloth,10);
                b.spin(O,{{.237f,-.015f},{.241f,.03f}},cloth.tint(.68f),10);
                b.spin(O,{{.164f,.537f},{.15f,.59f}},trim,10);
            });
            b.cyl(Z*.585f,.099f,.111f,skin,7);
            if(k){
                // The messenger's cross strap continues over the far shoulder.
                for(float s:{-1.f,1.f})
                    b.beam(v(-.175f,s*.138f,.516f),v(.20f,s*.144f,.166f),.057f,.043f,wood(0x653925),0,X);
                b.block(v(.176f,.058f,.128f),v(.171f,.31f,.244f),Mat(0x834525),.026f);
                b.block(v(.245f,.058f,.169f),v(.054f,.31f,.106f),straw);
                b.block(v(.274f,.058f,.116f),v(.012f,.058f,.103f),wood(0x74391e),.004f);
                b.ball(v(.281f,.057f,.091f),v(.008f,.019f,.019f),brass(),8,4);
            }else{
                b.block(v(0,.147f,.189f),v(.318f,.064f,.409f),indigo,.015f);
                b.block(v(0,.18f,.272f),v(.187f,.02f,.103f),indigo.tint(1.53f));
                b.block(v(0,.192f,.317f),v(.186f,.004f,.009f),straw);
                // A tangerine stitched to the fruit seller's apron.
                b.ball(v(0,.192f,.267f),v(.036f,.007f,.031f),Mat(0xe47823,Denim),9,4);
                b.tri(v(-.041f,.195f,.312f),v(0,.196f,.296f),v(-.021f,.195f,.284f),Mat(0x8cbd64),Y);
                for(float s:{-1.f,1.f}){
                    b.beam(v(.108f*s,.166f,.344f),v(.125f*s,.132f,.519f),.033f,.034f,milk);
                    b.ball(v(.108f*s,.18f,.359f),v(.016f,.011f,.016f),brass(),8,4);
                    b.block(v(.135f*s,.182f,.184f),v(.006f,.004f,.344f),indigo.tint(1.96f));
                }
            }
        });
        a.arm=b.model([&]{
            b.ball(O,.093f,cloth,7,4);
            b.rod(O,v(0,0,-.221f),.093f,cloth,7,.071f);
            b.cyl(v(0,0,-.215f),.079f,.046f,trim,7);
            b.rod(v(0,0,-.226f),v(0,.074f,-.424f),.061f,skin,7,.049f);
            b.ball(v(0,.074f,-.433f),v(.061f,.062f,.078f),skin,7,4);
        });
        a.far=b.model([&]{
            for(float s:{-1.f,1.f}){
                V foot=v(.106f*s,s*.057f,0);
                b.rod(foot+Z*.06f,v(.105f*s,0,hip),.07f,indigo,5,.11f);
                b.block(foot+v(0,.04f,.05f),v(.14f,.226f,.1f),ink);
                b.rod(v(s*.278f,0,.748f),v(s*.20f,0,1.139f),.057f,cloth,5,.109f);
            }
            b.rod(Z*.619f,Z*1.177f,.218f,cloth,7,.22f,true);
            b.ball(Z*1.352f,v(.191f,.177f,.226f),skin,7,4);
            b.at(Z*1.23f,[&]{cap(8);});
            if(!k){
                b.rod(v(.278f,0,.772f),v(.357f,.064f,.549f),.032f,straw,4);
                b.rod(v(.358f,.069f,.364f),v(.358f,.069f,.576f),.11f,rush,6,.169f,true);
            }
        });
    }
}

void animals(Builder& b,Art& art){
    for(int k=0;k<2;k++){
        auto& a=art.pet[k];
        Mat coat(k?0xbb6b34:0xe48a3b,Chalk,.594f,.87f);
        Mat mark(k?0x613524:0x9e4227,Chalk,.54f,.87f);
        auto ears=[&](bool close){
            for(float d:{-1.f,1.f}){
                if(k){
                    b.rod(v(d*.094f,.035f,.101f),v(d*.16f,.076f,.009f),.063f,mark,6,.041f,true);
                }else{
                    V top=v(.113f*d,.055f,.191f),l=v(.021f*d,.113f,.08f);
                    V r=v(.136f*d,.098f,.055f),base=v(.078f*d,-.019f,.055f);
                    b.tri(top,l,r,coat,unit(Y+.24f*Z));
                    b.tri(top,l,base,coat,unit(-X*d-Y));
                    b.tri(top,base,r,coat,unit(X*d-Y));
                    if(close)b.tri(mix(top,l,.167f)+Y*.003f,mix(l,r,.19f)+Y*.003f,
                        mix(r,l,.16f)+Y*.003f,Mat(0xde7256),Y);
                }
            }
        };
        auto tailShape=[&](int n){
            V tip=v(.038f,-.193f,k?.12f:.273f);
            if(k){
                b.rod(O,v(.036f,-.128f,.07f),.039f,coat,n,.059f);
                b.rod(v(.036f,-.128f,.07f),tip,.059f,coat,n,.042f);
                b.rod(tip,tip+v(0,-.081f,.067f),.042f,milk,n,.015f,true);
            }else{
                V bend=v(.013f,-.134f,.055f),mid=mix(bend,tip,.48f);
                b.rod(O,bend,.029f,coat,n,.033f);
                b.rod(bend,mid,.033f,mark,n,.029f);
                b.rod(mid,tip,.029f,coat,n,.024f);
                b.rod(tip,tip+v(.047f,.041f,.042f),.024f,milk,n,.017f,true);
            }
        };
        a.coat=b.model([&]{
            b.ball(v(0,0,.256f),v(.112f,.234f,.124f),coat,9,5);
            b.ball(v(0,.142f,.24f),v(.096f,.084f,.118f),milk,7,4);
            b.ball(v(0,.157f,.329f),v(.123f,.091f,.036f),k?jade:red,9,4);
            if(k)b.ball(v(0,.221f,.294f),.028f,brass(0xffbd4e),6,3);
            else for(int i=0;i<3;i++){
                V p=v(0,-.119f+.079f*i,i?.38f:.361f);
                for(float d:{-1.f,1.f})
                    b.rod(p,p+v(d*(i?.088f:.069f),-.015f,-.056f),.016f,mark,5,.009f);
            }
        });
        a.face=b.model([&]{
            b.ball(v(0,.058f,.052f),v(.137f,.123f,.126f),coat,12,8);
            ears(true);
            float y=k?.168f:.147f;
            b.ball(v(0,y,.016f),v(.082f,k?.081f:.046f,.062f),milk,8,4);
            b.ball(v(0,k?.249f:.192f,.038f),v(.025f,.016f,.014f),ink,6,3);
            if(k)b.ball(v(0,.215f,-.036f),v(.039f,.023f,.039f),red,6,3);
            for(float d:{-1.f,1.f}){
                V eye=v(.066f*d,.164f,.075f);
                b.ball(eye,v(.019f,.014f,.023f),ink,8,5);
                b.ball(eye+v(.006f,.013f,.01f),.006f,milk,6,3);
                if(!k){
                    for(int j=0;j<2;++j)
                        b.rod(v(.054f*d,.178f,.025f-.013f*j),v(.157f*d,.154f,.029f-.037f*j),
                              .0027f,milk,4,.0011f);
                    b.rod(v(.017f*d,.112f,.158f),v(.026f*d,.158f,.115f),.012f,mark,5,.004f);
                }else b.ball(eye+Z*.034f-Y*.008f,v(.016f,.008f,.008f),milk,6,3);
                if(!k)b.rod(v(.083f*d,.127f,.056f),v(.124f*d,.097f,.053f),.012f,mark,5,.004f);
            }
        });
        a.tail=b.model([&]{tailShape(6);});
        a.leg=b.model([&]{
            b.rod(O,v(0,0,-.184f),.046f,coat,6,.031f);
            b.ball(v(0,.016f,.034f-paw),v(.041f,.057f,.034f),milk,6,4);
        });
        a.far=b.model([&]{
            b.ball(v(0,0,.262f),v(.119f,.236f,.126f),coat,6,4);
            b.at(muzzle,[&]{
                b.ball(v(0,.058f,.052f),v(.139f,.134f,.126f),coat,6,4);
                b.ball(v(0,.164f,.022f),.069f,milk,5,3);
                ears(false);
            });
            b.at(tail,[&]{tailShape(4);});
            for(float x:{-.073f,.073f})for(float y:{-.142f,.142f})
                b.rod(v(x,y,0),v(x,y,paw),.034f,coat,4,.042f);
        });
    }
}

void pigeons(Builder& b,Art& a){
    const Mat pearl(0xbac3c7,Chalk,.34f,.84f),neck(0x306063,Chalk,.63f,.52f);
    const Mat tips(0x384155,Chalk,.54f,.73f),coral(0xc96138);
    auto core=[&](bool walking){
        b.ball(v(0,-.007f,.141f),v(.076f,.128f,.083f),pearl,7,4);
        b.rod(v(0,.064f,.153f),v(0,.092f,.223f),.063f,neck,7,.048f);
        b.ball(v(0,.094f,.229f),.055f,tips,7,4);
        b.rod(v(0,.136f,.229f),v(0,.192f,.214f),.021f,straw,5,.002f);
        V tip=v(0,-.211f,walking?.131f:.137f);
        for(float side:{-1.f,1.f}){
            b.tri(v(side*.052f,-.073f,.181f),tip+X*(.065f*side),v(0,-.079f,.145f),tips,Z);
            b.tri(tip,v(0,-.079f,.145f),tip+X*(.065f*side),tips,Z);
            if(walking){
                V foot=v(side*.028f,.014f,0);
                b.rod(foot,foot+v(0,-.021f,.088f),.007f,coral,4);
                b.rod(foot,foot+Y*.04f,.007f,coral,4);
                b.ball(v(.049f*side,-.04f,.152f),v(.031f,.116f,.06f),milk,6,4);
                b.rod(v(.073f*side,-.039f,.19f),v(.068f*side,-.081f,.121f),.013f,tips,5);
                b.ball(v(.039f*side,.129f,.241f),.008f,straw,5,3);
            }
        }
    };
    a.rest=b.model([&]{core(true);});
    a.dove=b.model([&]{core(false);});
    auto wing=[&](float side,bool fine){
        V front=v(0,.069f),back=v(0,-.107f),elbow=v(.147f*side,.041f,.034f);
        V wrist=v(.179f*side,-.068f,-.004f),tip=v(.308f*side,-.14f,.003f);
        auto panel=[&](V p,V q,V r,Mat mat){
            V n=unit(crossp(q-p,r-p));if(n.z<0)n=-n;
            b.tri(p,q,r,mat,n);
            if(fine)b.tri(r-n*.004f,q-n*.004f,p-n*.004f,mat.tint(.83f),-n);
        };
        panel(front,elbow,back,milk);
        panel(elbow,wrist,back,pearl);
        panel(wrist,elbow,tip,tips);
        panel(back,wrist,mix(tip,back,.22f),tips);
        if(fine){
            for(int j=0;j<3;j++){
                V feather=mix(wrist,elbow,j*.22f);
                panel(feather,tip-Y*(.018f*j)-Z*.005f,feather-Y*.048f,pearl.tint(.71f-.13f*j));
            }
        }
    };
    for(int j=0;j<2;j++)a.wing[j]=b.model([&]{wing(j?1.f:-1.f,true);});
    a.glide=b.model([&]{
        b.rod(v(0,-.204f,.129f),v(0,.119f,.20f),.046f,pearl,5,.069f,true);
        for(float s:{-1.f,1.f})b.at(wingRoot(s),[&]{wing(s,false);});
    });
}

void tea(Builder& b,Art& a){
    // Blind depth runs from zero at the lintel to -1 at the weight.
    // Narrow folded slats catch alternate bands of light as it descends.
    a.blind=b.model([&]{
        constexpr float w=1.17f;
        const Mat binding(0x753f23,Straw,.36f,.82f);
        for(int i=0;i<12;i++){
            V p=Z*(-i/12.f),q=p-v(0,.012f,.063f),r=Z*(-(i+1)/12.f);
            Mat blade=i==1||i==10?jade:i==9?red:(i%2?rush:straw);
            b.quad(p-X*w,p+X*w,q+X*w,q-X*w,blade,unit(-Y+Z*.217f));
            b.quad(q-X*w,q+X*w,r+X*w,r-X*w,blade.tint(.72f),unit(-Y-Z*.53f));
        }
        for(float x:{-.94f,-.882f,.882f,.94f})
            b.block(v(x,-.016f,-.5f),v(.032f,.012f,1),binding);
        b.block(v(0,.008f,-.014f),v(2.372f,.071f,.069f),wood(0x704228));
    });
    a.rail=b.model([&]{
        b.rod(-1.193f*X,1.193f*X,.036f,wood(0x7d4125),8,-1,true);
        for(float x:{-.91f,.91f})
            b.rod(X*(x-.077f),X*(x+.077f),.043f,brass(0xc99b61),7);
        b.block(v(0,-.011f,-.027f),v(.231f,.067f,.067f),paint(0x2b4945));
    });
    // A small amber glass lamp on a brass bracket, separate from the
    // large red lantern already hanging on the front corner of the stall.
    a.lamp=b.model([&]{
        b.rod(O,-Z*.122f,.018f,brass(),6);
        b.spin(O,{{0,-.162f},{.14f,-.162f},{.048f,-.084f},{0,-.084f}},paint(0x23514d),9);
        b.spin(O,{{.056f,-.364f},{.094f,-.328f},{.101f,-.168f},{.061f,-.146f}},
               Mat(0xffb852,Lamp,.53f,.49f),9);
        for(int j=0;j<4;j++){
            V d=heading(j*pi*.5f);
            b.rod(d*.094f-Z*.35f,d*.108f-Z*.16f,.008f,brass(0x75442b),4);
        }
        b.cyl(-Z*.351f,.088f,.045f,brass(0x935337),8);
    });
}
}
}

namespace alley {
void Scene::neighboursArt(){
    auto& a=neighbourArt;
    neighbours::people(*this,a);
    neighbours::animals(*this,a);
    neighbours::pigeons(*this,a);
    neighbours::tea(*this,a);
    // Bind by position and type only. No new lots, group IDs, fragments or
    // RNG draws. A changed storefront simply won't acquire an orphan blind.
    constexpr V stops[]={{-5.86f,51.41f,0},{5.86f,51.41f,0},
        {-18.24f,17.96f,0},{18.24f,17.96f,0},{-12.41f,59.68f,0},{15.01f,59.68f,0}};
    static_assert(std::size(stops)==neighbours::shutters);
    for(int j=0;j<int(sites.size());j++){
        const auto& s=sites[j];
        if(s.kind!=K::Kiosk||s.group>=0||s.moving())continue;
        for(int i=0;i<neighbours::shutters;i++)if(len2(xy(s.base)-stops[i])<.001f){
            a.front[i].site=j;
            a.front[i].side=copysignf(1.f,i<2?s.yaw:s.base.x);
        }
    }
}
}
