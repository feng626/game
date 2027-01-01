#include "World.hpp"
namespace alley::venture {
namespace {
#include "VentureGarden.inc"
}
void Art::build(Scene& m){
    goods(m);
    buildings(m);
    const Mat plain(0xffffff,Chalk,.35f,.71f), warm(0xffcf5b,Lamp),pin(0xbd763f,WornSteel,.44f,.34f,.67f);
    const Mat oak(0x986137,Timber,.71f), enamel(0x2e696b,BoltPaint,.52f,.39f,.31f);
    const Mat slip(0xe44629,Enamel,.31f,.34f), suede(0xe0a866,Weave,.24f);
    auto shard=[&](Mat face,Mat edge){
        V a=v(-.47f,-.26f,-.33f),b=v(.15f,-.43f,.49f),c=v(.42f,.23f,-.287f),d=v(.11f,.36f,.32f);
        m.tri(a,c,b,face);m.tri(b,c,d,edge);m.tri(a,b,d,face);m.tri(a,d,c,edge);
    };
    auto curlStrip=[&](Mat face){
        for(int i=0;i<5;i++){
            auto f=[](int n,float x){return v(x,.37f*sinf(n*1.163f)+.1f*x,n*.19f-.463f);};
            m.quad(f(i,-.39f),f(i,.39f),f(i+1,.41f),f(i+1,-.41f),face);
        }
    };
    glass=m.model([&]{shard(Mat(0xbfe2ef,Glass,.18f,.14f,.29f),Mat(0xe7fcff,BrightMetal,.3f,.17f,.43f));});
    curl=m.model([&]{curlStrip(Mat(0xffedd2,SplitFibre,.26f,.7f));});
    thread=m.model([&]{curlStrip(Mat(0xfff8ea,Weave,.17f));});
    foil=m.model([&]{curlStrip(Mat(0xc9cfce,BrightMetal,.27f,.41f,.43f));});
    grain=m.model([&]{shard(Mat(0xfff1e4,SplitFibre,.23f),Mat(0xf8d9ad,Timber,.18f));});
    chip=m.model([&]{shard(plain,plain.tint(.83f));});
    flake=m.model([&]{m.tri(v(.44f,0,.38f),v(.023f,.05f,-.43f),v(-.43f,.3f,-.291f),plain);
        m.tri(v(.44f,0,.38f),v(-.43f,.3f,-.291f),v(-.131f,-.084f,.49f),plain.tint(.92f));});
    powder=m.model([&]{m.ball(O,.46f,plain,5,3);});
    peel=m.model([&]{curlStrip(Mat(0xffffff,Skin,.32f));});
    spark=m.model([&]{shard(Mat(0xffd24b,Glow),Mat(0xfff1ad,Lamp));});
    drop=m.model([&]{m.ball(O,.463f,Mat(0xffffff,Glaze,.32f,.17f,.21f),6,4);});
    for(int i=0;i<8;i++){
        constexpr int colours[]={0xf9a839,0xffcd6d,0x48b081,0xfc6344,0xd9412d,0x48adc9,0xc8f0ed,0xe48e4f};
        confetti[i]=m.model([&]{curlStrip(Mat(colours[i],i==0?Twinkle:Enamel));});
    }
    seal=m.model([&]{m.ring(O,Z,.479f,.021f,Mat(0xf6b957,Enamel),22,5);});
    tick=m.model([&]{m.block(O,v(1,1,1),plain);});
    shine=m.model([&]{m.rod(-Z*.5f,Z*.5f,.42f,warm,7,.42f,true);});
    bolt=m.model([&]{m.cyl(O,.5f,1,steel(0xcba563),7,.14f);});
    wink=m.model([&]{m.ball(O,.5f,Mat(0xffedbe,Twinkle),6,4);});
    dust=m.model([&]{m.ball(O,.442f,Mat(0xffcf87,Enamel),6,3);});
    rim=m.model([&]{m.ring(O,Z,.496f,.009f,Mat(0xe3fffc,Enamel,.26f,.34f),26,4);});
    rope=m.model([&]{
        m.rod(-Z*.5f,Z*.5f,.38f,Mat(0xb6733b,Weave,.31f),7);
        for(int i=0;i<3;i++)m.cyl(v(0,0,-.411f+.405f*i),.419f,.047f,pin,7);
    });
    band=m.model([&]{m.block(O,v(1,1,1),Mat(0x9caaa7,Rubber,.4f));});
    bubble=m.model([&]{
        m.ring(O,Y,.47f,.021f,Mat(0x81d1d9,Glass,.17f,.23f,.18f),13,4);
        m.ball(v(-.234f,0,.319f),.079f,Mat(0xe5feff,Lamp),5,3);
    });
    flow=m.model([&]{
        for(int i=0;i<9;i++){
            float t=.116f*i;
            m.beam(v(-.38f+.114f*i,t*.5f,-.029f),v(-.337f+.114f*i,.55f+.201f*cosf(7.3f*i),.011f),.034f,.022f,
                  Mat(i%2?0x80c3cc:0xdffcf7,Glaze,.7f,.16f));
        }
    });
    jet=m.model([&]{m.rod(-Z*.5f,Z*.5f,.23f,Mat(0xc5edf0,Glaze,.56f,.2f),8,.458f);});
    pool=m.model([&]{m.cyl(O,.5f,1,Mat(0x509299,Glass,.92f,.12f,.35f),16);});
    arrow=m.model([&]{
        for(int i:{1,-1}){
            m.beam(-Z*.378f,v(i*.327f,0,.159f),.11f,.093f,warm,.024f);
            m.beam(-Z*.181f,v(i*.247f,0,.233f),.061f,.076f,pin,.021f);
        }
    });
    crack=m.model([&]{
        const Mat chip(0x39281d,SplitFibre,.36f,.72f);
        for(int i=0;i<5;i++)m.at(rz(i*1.953f),[&]{
            float l=.18f+.117f*(i%3);
            m.tri(v(.04f,0,0),v(-.023f,0,0),v(.044f,l*.84f,.002f),chip);
            m.tri(v(.011f,l*.7f,.001f),v(.038f,l*.71f,.001f),v(-.022f,l+.072f,.004f),chip);
        });
    });
    crown=m.model([&]{m.ring(O,Z,.461f,.021f,warm,16,4);});
    // The sliding grille has gaps in it. Keep the destination visible
    // while closed, and leave the floor free of threshold collisions.
    gate=m.model([&]{
        Mat post=paint(0x356557),rim=wood(0xf2bb71,.67f);
        for(int j=-6;j<=6;j++)
            m.block(v(j*.297f,0,1.28f),v(.082f,.073f,2.54f),post,.012f);
        for(float z:{.087f,1.33f,2.507f}){
            m.block(v(0,0,z),v(3.87f,.133f,.136f),post,.014f);
            for(float x:{-1.74f,-.77f,.77f,1.74f})
                m.rod(v(x,-.06f,z),v(x,-.083f,z),.035f,pin,7,.031f,true);
        }
        m.cyl(v(0,0,.015f),.011f,.019f,post,6);
        for(float x:{-1.f,1.f}){
            m.beam(v(0,-.076f,.15f),v(x*1.85f,-.076f,1.282f),.062f,.063f,rim);
            m.beam(v(0,-.076f,2.49f),v(x*1.85f,-.076f,1.323f),.062f,.063f,rim);
        }
        m.rod(v(0,-.072f,1.33f),v(0,-.143f,1.33f),.361f,slip,16,.34f,true);
        m.ring(v(0,-.142f,1.33f),Y,.302f,.022f,pin,17,5);
        m.at(trans(v(0,-.17f,1.33f))*scale(.49f),[&]{
            for(int i=0;i<10;i++){
                auto tip=[](int n){return v(sinf(tau*n/10),0,cosf(tau*n/10))*(n%2?.237f:.497f);};
                m.tri(tip(i),O,tip(i+1),Mat(0xf9c762,Enamel));
            }
        });
    });
    perch=m.model([&]{
        m.ball(O,v(.171f,.069f,.083f),Mat(0xe3842d,Glaze),10,6);
        m.ball(v(-.031f,0,.021f),v(.029f,.073f,.077f),Mat(0xffdf83,Skin),9,5);
        for(int s:{-1,1}){
            m.ball(v(.114f,s*.05f,.019f),.022f,plain,7,4);
            m.ball(v(.121f,s*.063f,.02f),.012f,Mat(0x263743,Glaze),7,4);
            m.ball(v(.125f,s*.074f,.024f),.004f,plain,5,3);
            V a=v(.047f,s*.058f,-.016f),b=v(-.017f,s*.126f,-.052f);
            m.tri(a,b,v(-.039f,s*.057f,-.002f),slip);
        }
        m.tri(v(-.066f,0,.033f),v(.055f,0,.056f),v(-.063f,0,.127f),slip);
        m.ball(v(.061f,0,0),v(.014f,.068f,.081f),plain,9,5);
        m.ball(v(-.097f,0,0),v(.013f,.059f,.072f),plain,9,5);
    });
    fin=m.model([&]{
        for(int s:{1,-1}){
            V tip=v(-.126f,0,s*.095f),mid=v(-.087f,.013f,0);
            m.tri(O,tip,mid,slip);m.tri(O,mid,tip,slip.tint(.85f));
            m.rod(tip,mid,.003f,plain,5);
            m.rod(O,tip,.006f,pin,5,.003f);
        }
    });
    bird=m.model([&]{m.ball(O,v(.158f,.066f,.086f),Mat(0xc3d1c7,Weave),8,5);
        m.ball(v(.1f,0,.059f),.071f,enamel,8,4);m.rod(v(.139f,0,.055f),v(.222f,0,.039f),.024f,pin,6,.006f,true);});
    wing=m.model([&]{
        m.tri(v(-.076f,0,0),v(.061f,0,0),v(-.039f,.277f,.028f),Mat(0xb9b9b0,Weave));
        m.tri(v(-.076f,0,0),v(-.039f,.277f,.028f),v(-.175f,.361f,-.027f),enamel);
    });
    petal=m.model([&]{
        m.tri(O,v(.14f,-.073f,.037f),v(.349f,0,.063f),Mat(0x679e40,Leaf));
        m.tri(O,v(.349f,0,.063f),v(.163f,.082f,-.011f),Mat(0x457b3c,Leaf));
    });
    propeller=m.model([&]{
        for(int j=0;j<6;j++)m.at(ry(tau*j/6),[&]{
            m.tri(O,v(.177f,.039f,.31f),v(-.141f,0,.384f),j%2?slip:suede);
            m.tri(O,v(-.141f,0,.384f),v(-.171f,-.094f,.18f),j%2?pin:enamel);
        });
        m.rod(Y*.036f,-Y*.072f,.081f,pin,10,.047f,true);
    });
    wheel=m.model([&]{
        for(float s:{-1.f,1.f})m.ring(v(0,s*.121f,0),Y,.719f,.051f,oak,20,5);
        m.rod(-Y*.631f,Y*.279f,.096f,pin,9,.105f,true);
        for(int j=0;j<10;j++)m.at(ry(tau*j/10),[&]{
            m.block(v(0,0,.765f),v(.171f,.32f,.084f),suede,.019f);
            if(j%2)m.block(v(0,0,.354f),v(.073f,.091f,.696f),oak);
        });
    });
    cloth=m.model([&]{
        // Six fabric panels taper into a frayed pennant. Origin on the
        // mast, so the entire strip follows the hinge when it comes down.
        const Mat cinnabar(0xc63d2b,Weave,.41f,.63f);
        auto edge=[](int index,int k){
            float u=index/7.f;
            float tip=(index==7&&k==1)?.133f:0.f;
            return v(.881f*u-tip,.061f*sinf(u*9.f)-.029f*u,
                     -.074f*u-.166f*k*(1-.383f*u)+.047f*cosf(u*6.74f));
        };
        for(int i=0;i<7;i++)for(int p=0;p<2;p++){
            Mat thread=i==2||i==0?Mat(0xffc661,Weave,.27f):cinnabar;
            auto a=edge(i,p),b=edge(i,p+1),c=edge(i+1,p+1),d=edge(i+1,p);
            m.quad(a,b,c,d,thread);m.quad(d,c,b,a,thread);
            if(!p)m.rod(a,d,.007f,plain,5);
        }
    });
    clock=m.model([&]{m.block(v(0,-.02f,.167f),v(.041f,.021f,.391f),Mat(0x2a4245,Enamel));});
    reed=m.model([&]{ribbons(m,9,1.561f);});
}
}
