#include "Play.hpp"

namespace alley {
// The key is a separate sacrificial piece between a shoe and the rail.
// The detached half rotates from its own torn edge, not the world origin.
void Scene::buildTrays(){
    auto& m=chimeArt;
    Mat jade=paint(0x15736a,.387f),green=paint(0x155046,.279f),honey=wood(0xe4a54f,.245f),
        dawn=wood(0xffda93,.173f),walnut=wood(0x7d3a1c,.235f),red=paint(0xc5371e,.227f),
        gold=brass(0xf5ba5a),brz=brass(0x8d542e),cream=Mat(0xffebbb,Glaze,.15f,.41f);
    m.base=model([&]{
        block(v(0,0,.014f),v(.213f,.105f,.026f),walnut,.004f);
        block(v(0,0,.03f),v(.153f,.098f,.014f),jade,.002f);
        for(int d:{-1,1}){
            cyl(v(d*.089f,0,.028f),.008,.005,brz,9);
            block(v(d*.089f,0,.031f),v(.009,.001,.001),walnut);
        }
    });
    for(int state=0;state<3;state++)m.post[state]=model([&]{
        constexpr float width=.073f;
        block(v(0,0,.066f),v(.096f,width,.06f),jade.rotUV(),.004f);
        block(v(0,0,.083f),v(.098f,width+.002f,.01f),gold,.0012f);
        if(!state){
            block(v(0,0,.132f),v(.081f,width,.073f),red,.003f);
            for(int d:{-1,1}){
                at(trans(v(.041f*d,0,.131f))*rx(pi*.25f),[&]{
                    block(O,v(.002f,.036f,.036f),cream);
                    block(O+X*(.0013f*d),v(.002f,.021f,.021f),red);
                });
            }
        }else{
            // Unequal lengths carry a readable two-step notch all the
            // way through to the other side of the red paint.
            for(int j=0;j<6;j++){
                V p=Y*((j-2.5f)*width/6);
                float length=.007f+.014f*(.5f+.5f*sinf(j*2.51f));
                block(p+Z*(.0943f+length*.5f),v(.082f,width/6,length),j%2?dawn:honey);
                if(state==1){
                    float w=.011f+.006f*(j%3);
                    block(p+Z*(.166f-w*.5f),v(.082f,width/6,w),dawn);
                }
            }
            if(state==1)block(v(.028f,0,.131f),v(.024f,width,.07f),walnut);
        }
        if(state!=2){
            block(v(0,0,.218f),v(.079f,width,.11f),jade,.003f);
            block(v(0,0,.247f),v(.085f,width+.003f,.013f),green,.002f);
            block(v(0,0,.274f),v(.154f,.093f,.029f),honey,.004f);
            for(int d:{-1,1})
                rod(v(.04f*d,0,.198),v(.043f*d,0,.198),.009f,gold,9,-1,true);
        }
    });
    m.splinter=model([&]{
        block(v(0,0,.064f),v(.079f,.073f,.12f),jade,.003f);
        block(v(0,0,.109f),v(.086f,.078f,.013f),green,.002f);
        block(v(0,0,.136f),v(.154f,.093f,.029f),honey,.004f);
        for(int j=0;j<4;j++){
            float h=.011f+.0045f*j;
            block(v(0,(j-1.5f)*.017f,.004f-.5f*h),v(.077f,.017f,h),j%2?honey:dawn);
        }
    });
    m.rail=model([&]{
        block(O,v(.216f,.992f,.046f),honey,.004f);
        block(Z*.024f,v(.13f,.989f,.004f),Mat(0x153932,Straw,.17f,.87f));
        for(int side:{-1,1}){
            block(v(.079f*side,0,.036f),v(.028f,.998f,.038f),jade,.003f);
            block(v(.094f*side,0,.054f),v(.009f,.997f,.008f),gold,.0014f);
            block(v(.109f*side,0,.004f),v(.008f,.987f,.036f),green,.0018f);
            for(int j=-7;j<=7;j++){
                float y=.0625f*j;
                block(v(.114f*side,y,.006f),v(.003f,.004f,j%2?.012f:.022f),cream);
            }
            for(int d:{-1,1}){
                V q=v(.104f*d,.367f*side,-.004f);
                rod(q,q+X*(.014f*d),.015f,gold,12,-1,true);
                rod(q+X*(.014f*d),q+X*(.016f*d),.006f,brz,8,-1,true);
            }
            block(Y*(side*.463f),v(.226f,.042f,.051f),red,.002f);
            for(int d:{-1,1})block(v(.114f*d,side*.462f,0),v(.003f,.009,.034),cream);
        }
    });
    // The hinged brass paddle physically leaves the path after the first
    // ball flips it. Give the clapper its own clock for subsequent hits.
    m.bell=model([&]{
        rod(v(.088,0,.042),v(.104,0,.154),.006f,brz,7);
        rod(v(.104,0,.154),v(.022,0,.154),.006f,gold,7);
        rod(v(.101,0,.115),v(.106,0,.115),.013f,cream,9,-1,true);
        ball(v(.025,0,.155),v(.023,.022,.032),gold,10,7);
        cyl(v(.025,0,.139),.024,.005,brz,10);
    });
    m.mallet=model([&]{
        block(v(0,0,-.032),v(.033,.009,.063),red,.002f);
        ball(v(0,0,-.064),.014,gold,9,6);
        for(int s:{-1,1})block(v(0,s*.005,-.027),v(.024,.002,.009),cream);
    });
}
void Game::drawTrays(Shot& shot)const{
    auto& art=scene->chimeArt;
    auto& list=shot.moving;
    for(int n=0;n<chime::stations;++n){
        if((!n&&brokenShop())||size>6.2f||len2(p-road(chime::x(n),chime::y(n)))>17.f*17.f)continue;
        auto& t=trays[n];
        float spent=t.spent()?time-std::max(t.cut[0],t.cut[1]):-1.f;
        if(spent>=5.54f)continue;
        M local=chime::base(n);
        float fade=1.f-smooth(4.62f,5.54f,spent);
        M table=local*t.frame()*scale(fade);
        V4 tint={1,1,1,1};
        // Keep the player visible if the camera slides through a loose foot.
        if(len2(camera.eye-pt(table))<.74f*chime::unit(n)*chime::unit(n))tint.w=2.f;
        list.add(art.rail,table,tint);
        for(int i=0;i<2;i++){
            int side=chime::sign(i);
            M base=local*trans(Y*(side*chime::foot));
            list.add(art.base,base*scale(fade),tint);
            float since=t.hit[i]<0?4.f:time-t.hit[i];
            float kick=relaxed?0.f:.076f*sinf(42*since)*expf(-11*since);
            list.add(art.post[t.bites[i]],base*ry((n?1:-1)*kick)*scale(fade),tint);
            if(t.down(i)){
                float dt=time-t.cut[i];
                float tip=smooth(.012f,.29f,dt);
                int hand=n?1:-1;
                // Rotate onto a wide face. Rebound about that face after contact.
                float bounce=.019f*sinf(pi*smooth(.276f,.419f,dt));
                M piece=base*trans(v(hand*.147f*tip,.029f*side*tip,mix(.138f,.074f,tip)+bounce))*
                    rz(-.33f*side*tip)*ry(tip*hand*1.523f);
                list.add(art.splinter,piece*scale(fade),tint);
            }
            M pivot=table*trans(Y*(side*.466f));
            float age=t.clang[i]<0?4.f:time-t.clang[i];
            float open=t.knocks[i]?1.099f:0.f;
            float knock=(relaxed?.335f:.971f)*sinf(32*age)*expf(-4.44f*age);
            list.add(art.bell,pivot,tint);
            list.add(art.mallet,pivot*trans(v(0,0,.153f))*rx(side*(open+knock)),tint);
        }
        auto kind=n?BigOrange:Marble;
        for(int i=0;i<chime::load;i++){
            auto& bead=t.beads[i];if(bead.food>=0)continue;
            float rad=chime::ball;
            M centre=table*trans(v(0,bead.s,chime::lip+rad));
            M ball=centre*rx(bead.spin)*rz(1.79f*i)*trans(-Z*(rad*(n?.92f:1.f)))*scale(rad/foodR[kind]);
            list.add(scene->pickups[kind],ball,tint);
        }
    }
}
}
