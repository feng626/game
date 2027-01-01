#include "Models.hpp"
namespace alley {
void iceVanCounter(Models&,float,float,float,float);
namespace {
const Mat gold=brass(0xd0994d),buff=wood(0xa57341,.913),walnut=wood(0x835030,.612),
  tin=steel(0xc8b89d,.37),red=lacquer(0x932614,.46),cream=lacquer(0xecd1a1,.38),
  ink=tire(0x392a23),ray=Mat(0xffd374,BoltPaint),leaf=paint(0x49887a,.84f);
}
void Models::wagonWheels(float axle,float separation,float rad,Mat hub,bool ornate){
    for(int s:{-1,1})for(int t:{-1,1}){
        V c=v(axle*s,t*separation,rad);
        rod(c-X*s*.18f,c+X*s*.06f,rad,tire(),ornate?20:8,-1,true);
        rod(c+X*s*.055f,c+X*s*.082f,rad*.61f,hub,ornate?18:7,-1,true);
        if(ornate)ring(c+X*s*.069f,X,rad*.79f,rad*.033f,ink,20,5);
    }
}
void Models::lantern(V p,float f,bool detail){
    at(trans(p)*scale(f),[&]{
        spin(O,{{.103,-.278},{.203,-.216},{.254,-.114},{.266,0},{.254,.114},{.203,.216},{.103,.278}},Mat(0xc9370e,Straw,1.21,.49),detail?18:9);
        for(int s:{-1,1}){
            cyl(v(0,0,s*.278),.124,.062,gold,detail?16:8);
            rod(O,v(0,0,s*.479),.009,ink,6);
        }
        if(detail){
            for(int j=0;j<10;j++){
                V d=heading(j*.62832);
                line({d*.107f-Z*.269f,d*.222f-Z*.19f,d*.273f,d*.222f+Z*.19f,d*.107f+Z*.269f},.009,gold,5);
            }
            ball(v(0,0,-.372),.043,gold,9,6);
            rod(v(0,0,-.421),v(0,0,-.599),.027,red,8,.069,true);
        }
    });
}
void Models::buildCart(){
    Rig& b=rig[int(Body::Cart)];b.length=1.826;b.height=.682;
    b.pivot=v(0,.506,.761);
    woodWheel=model([&]{
        ring(O,Z,.373,.027,walnut,42,8);
        ring(O,Z,.393,.014,tire(),42,7);
        ring(O,Z,.351,.009,steel(),42,6);
        cyl(O,.076,.13,walnut,19,.007);
        cyl(Z*.071,.041,.035,gold,17,.006);
        for(int j=0;j<15;j++){
            V a=heading(tau*j/15);
            rod(a*.057f,a*.369f,.014,buff,7,.011);
        }
    });
    auto cart=[&](bool detail,bool loose=false){
        block(v(0,0,.425),v(.955,1.488,.089),walnut,.008*detail);
        for(int s:{-1,1}){
            rod(v(.346*s,.24,.379),v(.378*s,.946,.418),.041,buff,8,.039,true);
            rod(v(.378*s,.837,.41),v(.378*s,.991,.418),.047,walnut,8,-1,true);
            for(float y:{-.646f,-.17f,.46f}){
                block(v(.443*s,y,.624),v(.061,.064,.437),walnut,.003*detail);
                if(detail)for(int k=0;k<2;k++){
                    V q=v(.481*s,y,.602+k*.148);
                    // The inner end of each through-bolt is buried in the post.
                    at(trans(q)*ry(s*pi*.5f),[&]{
                        spin(O,{{.018f,-.029f},{.018f,.029f},{0,.029f}},ink,6);
                    });
                }
            }
            for(int j=0;j<2;j++)block(v(.433*s,-.138,.566+j*.145),v(.073,1.26,.117),buff,.007*detail);
        }
        block(v(0,-.728,.629),v(.972,.086,.416),leaf,.011*detail);
        if(detail)letteringPanel(v(0,-.775,.64),X*.53f,Z*.241f,FruitLogo,0x28523f);
        block(v(0,.562,.504),v(.961,.337,.118),walnut,.011*detail);
        for(int j=0;j<2;j++)block(v(0,.453,.609+j*.082),v(.857,.069,.064),buff);
        Random g{734907};
        for(int n=0;n<(detail&&!loose?3:2);n++)for(int y=0;y<6-n;y++)for(int x=0;x<4-n;x++){
            V a=v((x-1.5f+n*.5f)*.197f,(y-2.5f+n*.5f)*.177f-.146f,.606+.17*n)+g.box(.019,.019,.017);
            if(n==2)fruitTop[y*2+x]=a;
            ball(a,g.rnd(.10,.124),Mat(blend(0xd85809,0xffbe23,g.rnd()),Skin,.117,.52),detail?10:5,detail?7:3);
            if(detail&&g.integer(4)==1)blade(a+Z*.102f,g.box(.174,.169,.011)+Y*.059f,.038,.26,Mat(0x5d832c,Leaf));
        }
        if(detail){
            // Seat the lower teeth beyond the bed. A dark backboard keeps
            // their silhouette distinct from the fruit as the lid lifts.
            block(v(0,.500,.631),v(.839,.042,.138),ink);
            block(v(0,.765,.511),v(.746,.174,.072),red,.008);
            jaw(v(0,.784,.546),.731,.072,6,false);
            rod(b.pivot-X*.490f,b.pivot+X*.490f,.027,gold,12,-1,true);
            block(v(0,-.782,.896),v(.24,.045,.139),red,.01);
            streak(v(0,-.806,.89),X*.192f,Z*.246f,ray);
            for(int s:{-1,1})rod(v(.448*s,-.615,.09),v(.403*s,-.515,.402),.027,walnut,9);
        }else wagonWheels(.507,.041,.387,walnut,false);
    };
    b.base=model([&]{cart(true);});
    b.farID=model([&]{cart(false);});
    openCart=model([&]{cart(true,true);});
    b.lid=model([&]{
        // The red leading edge travels with the upper teeth. Keep the back
        // of the plank clear of both uprights throughout its .703 rad stroke.
        block(v(0,.615,.752),v(.94,.192,.074),buff,.008);
        block(v(0,.764,.754),v(.924,.158,.082),red,.008);
        // Tilt the cream lip so its face rises into view over the oranges.
        at(trans(v(0,.844,.841))*rx(.75f),[&]{
            block(O,v(.906,.160,.030),cream,.006);
        });
        jaw(v(0,.767,.714),.719,.071,5,true);
    });
    objectID[int(K::Cart)]=b.base;distantID[int(K::Cart)]=b.farID;
}
void Models::buildScooter(){
    auto& b=rig[int(Body::Scoot)];
    b.length=1.738;b.height=.713;b.pivot=v(0,.51,.433);
    const Mat green=lacquer(0x4ba99b,.35),rubber=tire();
    b.base=model([&]{
        shell(v(0,-.076,.213),v(.488,1.293,.10),.147,.036,green,8);
        shell(v(0,-.013,.26),v(.401,.682,.041),.078,.018,rubber);
        for(int i=-3;i<=3;i++)block(v(.051*i,.045,.285),v(.021,.521,.013),ink,.005);
        ball(v(0,-.444,.382),v(.304,.458,.281),green,26,16);
        shell(v(0,-.42,.551),v(.451,.791,.231),.207,.105,green,9);
        shell(v(0,-.391,.693),v(.424,.871,.179),.172,.083,Mat(0x65402b,Straw,.13,.71),9);
        shell(v(0,-.393,.661),v(.428,.874,.032),.174,.014,cream);
        rod(v(0,-.818,.429),v(0,-.897,.432),.103,tin,24,-1,true);
        ball(v(0,-.899,.432),v(.077,.037,.073),Mat(0xd3210c,Lamp));
        block(v(0,-.842,.281),v(.259,.043,.117),cream,.009);
        letteringPanel(v(0,-.865,.279),X*.238f,Z*.11f,Bridge,0x256355);
        for(int d:{-1,1}){
            line({v(.16*d,-.692,.566),v(.224*d,-.731,.781),v(.181*d,-.861,.773)},.017,tin,8);
            ball(v(.169*d,-.803,.441),v(.047,.072,.047),Mat(0xea7c21,Lamp));
            for(int i=0;i<4;i++)block(v(.289*d,-.533+i*.049,.391),v(.021,.022,.106),tin,.009);
            rod(v(.172*d,.579,.191),v(.125*d,.384,.66),.034,tin,9);
            rod(v(.213*d,-.137,.204),v(.214*d,-.745,.209),.049,ink,15,-1,true);
        }
        jaw(v(0,.638,.312),.412,.068,6,false);
    });
    b.lid=model([&]{
        at(trans(v(0,.418,.598))*rx(.195),[&]{
            shell(O,v(.543,.184,.655),.083,.048,green,8);
            shell(v(0,.089,-.031),v(.156,.083,.581),.041,.03,cream);
            for(int i=0;i<5;i++)block(v(0,.129,-.217+i*.044),v(.117,.022,.014),ink,.004);
        });
        rod(v(0,.407,.699),v(0,.316,1.031),.079,green,16);
        rod(v(-.386,.327,.968),v(.386,.327,.968),.051,tin,19,-1,true);
        for(int d:{-1,1}){
            rod(v(.248*d,.339,.968),v(.397*d,.303,.968),.052,rubber,12,-1,true);
            rod(v(.224*d,.333,1),v(.32*d,.32,1.205),.011,tin,8);
            ball(v(.337*d,.32,1.223),v(.077,.026,.069),tin);
            ball(v(.337*d,.307,1.223),v(.069,.026,.06),window());
        }
        rod(v(0,.256,1.012),v(0,.485,1.012),.112,green,26,.139,true);
        ring(v(0,.489,1.012),Y,.111,.019,tin);
        ball(v(0,.49,1.012),v(.107,.044,.107),Mat(0xffe1a2,Lamp));
        jaw(v(0,.572,.498),.438,.09,5,true);
        streak(v(0,.253,1.011),X*.174f,Z*.23f,ray);
    });
    b.farID=model([&]{
        block(v(0,-.03,.337),v(.51,1.33,.225),green);
        block(v(0,-.43,.526),v(.523,.73,.207),green);
        block(v(0,-.44,.674),v(.429,.695,.114),ink);
        block(v(0,.417,.632),v(.458,.157,.76),green);
        rod(v(-.38,.327,1),v(.38,.327,1),.037,tin,6);
        for(int s:{-1,1})rod(v(-.06,.581*s,.204),v(.06,.581*s,.204),.204,rubber,10,-1,true);
    });
    objectID[int(K::Scooter)]=b.base;distantID[int(K::Scooter)]=b.farID;
}

void Models::lorry(V p,float w,float l,float h,int hue,bool ornate,int style){
    // Green mail van, blue ice cream truck or a small family saloon.
    float half=l*.5f,wide=w*.5f;
    Mat body=lacquer(hue,.39);
    float apron=h*.37f;
    float cab=style==0?.0f:l*.319f;
    float end=style==0?half*.71f:half-.079f;
    float start=style==0?-half*.77f:l*.162f;
    float cabin=end-start;
    auto panel=[&](V pos,V extent,Mat mat,float r=.02f){
        if(ornate)shell(pos,extent,r,r*.41f,mat,4);else block(pos,extent,mat);
    };
    at(p,[&]{
        panel(v(0,0,apron*.84f),v(w,l,apron*1.04f),body,.128);
        panel(v(0,0,apron*.89f),v(w+.019f,l+.021f,apron*.09f),style==0?tin:cream,.114f);
        panel(v(0,(start+end)*.5f,h*.725),v(w*.947f,cabin,h*.429),window(0x28404b),.093);
        panel(v(0,(start+end)*.5f,h*.929),v(w*.971f,cabin+.027,h*.09),style==0?body:cream,.086);
        for(int d:{-1,1}){
            for(float y:{start+.047f,end-.043f}){
                block(v(d*wide*.901,y,h*.736),v(.09,.11,h*.402),body,.016f*ornate);
            }
            if(style==0)block(v(d*wide*.921,-.11,h*.714),v(.079,.122,h*.407),body,.012*ornate);
            panel(v(0,d*half,apron*.54),v(w+.077,.146,.159),tin,.045);
            for(int i:{-1,1}){
                V q=v(i*wide*.758,d*(half+.005),apron*1.098f);
                block(q,v(.195,.083,.139),Mat(d>0?0xffe698:0xea3a1a,Lamp),.023*ornate);
            }
            if(ornate){
                rod(v(wide*d,half-.29,h*.677),v((wide+.113)*d,half-.234,h*.713),.018,tin,7);
                block(v((wide+.139)*d,half-.219,h*.72),v(.13,.079,.156),body,.025);
                for(int i:{-1,1}){
                    V hub=v(d*wide,.297f*l*i,l*.081f);
                    rod(hub,hub+X*d*.04,l*.094f,ink,24,-1,true);
                    ring(hub+X*d*.043,X,l*.087,.016,tin,26,6);
                }
                block(v(wide*d,style?.187*l:-.315,h*.512),v(.051,.18,.048),tin,.006);
            }
        }
        if(style!=0){
            float box=half+cab*.453f;
            float cy=-half+box*.5f;
            panel(v(0,cy,h*.768f),v(w*1.017,box,h*.579),style==2?cream:body,.074);
            panel(v(0,cy,h*1.057),v(w*1.053,box+.03,.086),style==2?body:cream,.067);
            block(v(0,-half-.026,h*.784),v(w*.89,.067,h*.471),style==2?body:body.tint(.894),.018*ornate);
            if(ornate){
                for(int s:{-1,1}){
                    block(v(s*w*.427,-half-.065,h*.781),v(.042,.04,h*.473),tin,.006);
                    for(int j:{-1,1})block(v(s*w*.422,-half-.08,h*(.78+j*.113)),v(.125,.047,.062),tin,.007);
                    V atSide=v(wide*s*1.027,cy,h*.79);
                    if(style==1){
                        block(atSide,v(.029,box*.68,.429),leaf,.011);
                        letteringPanel(atSide+X*.018f*s,Y*box*.559f*s,Z*.345,Mail,0x225840);
                    }
                }
                letteringPanel(v(0,-half-.066,h*.851),X*w*.649f,Z*h*.158f,style==2?SodaCart:Mail,style==2?0x276996:0x306348);
                streak(v(0,-half-.066,h*.659),X*.517f,Z*.528f,ray);
                if(style==2)iceVanCounter(*this,w,h,cy,box);
            }
        }
        if(ornate){
            if(!style)wagonWheels(wide*.947f,l*.297f,l*.081f,tin,true);
            block(v(0,half+.034f,apron*1.057),v(w*.528,.089,.224),tire(),.019);
            for(int i=0;i<3;i++)block(v(0,half+.087f,apron*1.043f+(i-1)*.056),v(w*.461f,.021,.019),tin);
        }else wagonWheels(wide*.944f,l*.297f,l*.081f,tin,false);
    });
}
void Models::buildVans(){
    for(int j=0;j<3;j++){
        int hue=j==0?0x9b4230:j==1?0x227152:0x488aa6;
        float w=j==0?1.77f:j==1?1.42f:1.67f,l=j==0?3.735f:j==1?2.82f:3.4f,h=j==0?1.61f:j==1?1.76f:2.02f;
        K k=j==0?K::Car:j==1?K::Post:K::Ice;
        int a=objectID[int(k)]=model([&]{lorry(O,w,l,h,hue,true,j);});
        int d=distantID[int(k)]=model([&]{lorry(O,w,l,h,hue,false,j);});
        if(!j)continue;
        Rig& b=rig[int(j==1?Body::Post:Body::Popsicle)];
        b.length=l;b.height=h/l;b.base=a;b.farID=d;
        b.pivot=v(0,l*.394f,h*.31f);
        b.lid=model([&]{
            shell(v(0,l*.494f,h*.27),v(w*.652,.319,.099),.083,.038,tin);
            jaw(v(0,l*.531f,h*.292f),w*.514f,.122f,6,false,.04f);
        });
    }
}
void Models::buildRigs(){
    buildCoach();buildWorkshopRig();buildCart();buildScooter();buildVans();
    Rig& f=rig[int(Body::Fan)];
    f.length=.727f;f.height=.913f;
    f.base=model([&]{
        shell(v(0,0,.069),v(.423,.625,.106),.117,.043,leaf);
        jaw(v(0,.278,.114),.352,.054,6,false);
    });
    f.pivot=v(0,.082,.129);
    f.lid=model([&]{
        shell(v(0,.187,.156),v(.384,.313,.054),.099,.021,cream);
        jaw(v(0,.299,.127),.361,.051,7,true);
    });
}
}
