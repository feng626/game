#pragma once
#include "World.hpp"
#include "Soda.hpp"

namespace alley::fizz {
// All of the frontage belongs to the repair shop's original masonry draw.
// The moving curtain and the three working indicator lamps live in SodaArt.
inline void doorWall(Builder& b,Mat brick){
    constexpr float face=.102f,top=3.145f;
    auto masonry=[&](float l,float r,float back,float front,float low,float high){
        b.block(v((l+r)*.5f,(back+front)*.5f,(low+high)*.5f),v(r-l,front-back,high-low),brick);
    };
    // The timber bottom rail extends 4.5 mm past each slat. It runs
    // between the two reveals, not in front of the wall above the opening.
    constexpr float track=.008f,inner=-.189f,outer=.015f;
    masonry(2.8185f,left-track,window,face,-.125f,top);
    masonry(right+track,6.3535f,window,face,-.125f,top);
    for(int s:{-1,1}){
        float a=s<0?window:outer,d=s<0?inner:face;
        masonry(left-track,left,a,d,-.125f,lintel);
        masonry(right,right+track,a,d,-.125f,lintel);
        masonry(left-track,right+track,a,d,lintel,top);
    }
    masonry(left-track,right+track,inner,outer,2.65f,top);
    // One cut stone from the inside floor to the first outdoor course.
    // It laps into both jambs and is flush with floor() at z = 0. The
    // short tongue of asphalt at y = -.023 is 1 mm below the stone.
    b.block(v(doorX,window*.5f,-.0435f),v(right-left+.024f,-window,.087f),
            stone(0xa89982,1.12f));

    const Mat green=paint(0x18665c,.72f),ochre=paint(0xe5aa32,.47f);
    const Mat brassStrip(0xb98336,WornSteel,.31f,.55f,.41f),trim=wood(0x614431,.45f);
    for(float s:{-1.f,1.f}){
        float x=s<0?left:right;
        // A continuous brass wear strip in each jamb, with a dark recess
        // between it and the shutter. All relief is outside the clear width.
        b.block(v(x+s*.058f,.153f,.709f),v(.112f,.112f,1.432f),green,.007f);
        b.block(v(x+s*.024f,.211f,.723f),v(.017f,.009f,1.223f),ochre);
        b.block(v(x+s*.021f,-.021f,.652f),v(.031f,.029f,1.304f),brassStrip);
        b.block(v(x+s*.021f,-.15f,.652f),v(.031f,.029f,1.304f),brassStrip);
        b.block(v(x+s*.061f,.157f,.079f),v(.118f,.131f,.174f),stone(0x796451,.57f),.008f);
    }
    b.block(v(doorX,.155f,lintel+.064f),v(right-left+.249f,.128f,.124f),trim,.006f);
    b.block(v(doorX,.224f,lintel+.045f),v(right-left+.235f,.015f,.017f),brassStrip);
    // Peaked glass fanlight. The inside face remains free for the pin meter.
    b.block(v(doorX,.129f,1.598f),v(1.334f,.077f,.373f),green,.009f);
    b.block(v(doorX,.171f,1.588f),v(1.221f,.026f,.283f),alley::window(0x285e63));
    for(float s:{-1.f,1.f}){
        V a=v(doorX+s*.597f,.19f,1.453f),p=v(doorX+s*.365f,.19f,1.726f);
        b.beam(a,p,.021f,.032f,brassStrip,0,Y);
        b.beam(p,v(doorX+s*.138f,.19f,1.453f),.021f,.032f,brassStrip,0,Y);
    }
    V hub=v(doorX,.196f,1.589f);
    b.rod(hub-Y*.019f,hub+Y*.016f,.145f,green,12,-1,true);
    Mat lemon=paint(0xffda47,.32f);
    V a=hub+Y*.018f;
    b.quad(a+X*.024f-Z*.012f,a-X*.024f-Z*.012f,a-X*.024f+Z*.084f,a+X*.024f+Z*.084f,lemon,Y);
    b.tri(a-X*.085f-Z*.012f,a+X*.085f-Z*.012f,a-Z*.099f,lemon,Y);
}

inline void crateDisplay(Builder& b,V centre){
    Mat old=wood(0xa86031,.49f),rail=wood(0xd4964c,.44f),green=paint(0x18665c,.33f);
    Mat cap(0xe9bd4e,WornSteel,.39f,.48f,.38f);
    Mat milk(0xf3e3b2,Glaze,.33f,.44f);
    b.at(centre,[&]{
        // The slatted return crate is held entirely on the shop sill.
        b.block(Z*.014f,v(.637f,.217f,.031f),old);
        for(int s:{-1,1}){
            b.block(X*(s*.305f)+Z*.091f,v(.03f,.211f,.18f),rail);
            for(float z:{.052f,.137f})
                b.block(Y*(s*.101f)+Z*z,v(.637f,.021f,.057f),s>0?green:old);
            b.block(v(s*.281f,.114f,.088f),v(.026f,.01f,.167f),cap);
        }
        for(int i=-1;i<=1;i++){
            float h=i==0?1.07f:i>0?.94f:.87f;
            b.at(trans(X*(i*.189f)+Z*.029f)*scale(v(1,1,h)),[&]{
                Mat bottle=alley::window(i<0?0x2c8166:i==0?0x268b90:0x8c5520);
                b.spin(O,{{0,0},{.067f,0},{.076f,.016f},{.076f,.256f},{.067f,.287f},
                          {.034f,.337f},{.031f,.411f},{.041f,.414f},{.041f,.429f},{.029f,.432f}},bottle,10);
                b.cyl(Z*.438f,.039f,.018f,i==0?paint(0xcf4425):cap,10);
                // The printed neck band and the long highlight turn with
                // the bottle. Leave the glass dark between the two glints.
                b.spin(O,{{.036f,.338f},{.034f,.374f}},i==0?milk:cap,10);
                b.spin(O,{{.077f,.155f},{.077f,.227f}},i==0?cap:milk,10);
                Mat glint(0xb1e0cc,Glaze,.31f,.24f);
                auto sheen=[](float x,float r,float z){return v(x,r*.95105652f+.0009f,z);};
                V a=sheen(.007f,.076f,.256f),d=sheen(.019f,.076f,.256f);
                V u=sheen(.009f,.067f,.287f),w=sheen(.016f,.067f,.287f);
                b.quad(sheen(.019f,.076f,.233f),sheen(.007f,.076f,.233f),a,d,glint,Y);
                b.quad(d,a,u,w,glint);
                b.tri(w,u,sheen(.007f,.034f,.337f),glint);
            });
        }
    });
}

inline void shopBoard(Builder& b){
    const Mat fir=wood(0x583927,.39f),peacock=paint(0x105b58,.62f);
    const Mat lemon=paint(0xffd449,.42f),cream=paint(0xffe8b2,.41f);
    const Mat iron(0x344b45,WornSteel,.44f,.67f,.28f);
    const Mat nut(0xbc8437,WornSteel,.32f,.53f,.33f);
    // A folded enamel fascia with a thin painted keyline. Reuse the town
    // sign painter's three characters. Read from +Y towards the shop.
    V panel=v(doorX,.184f,2.068f);
    b.at(trans(panel)*rx(-pi*.5f),[&]{
        b.shell(O,v(1.371f,.534f,.171f),.073f,.014f,fir,3);
        b.shell(Z*.089f,v(1.342f,.503f,.029f),.067f,.006f,lemon,3);
        b.shell(Z*.104f,v(1.302f,.462f,.013f),.054f,.004f,peacock,3);
        for(int s:{-1,1})for(int d:{-1,1})
            b.cyl(v(s*.594f,d*.182f,.113f),.012f,.012f,nut,6);
    });
    b.letteringPanel(panel+Y*.112f,-X*1.095f,Z*.373f,Soda,peacock.col);
    // The next house starts just beyond the jamb. Put the return pack on
    // the transom ledge so the gable cannot hide it on the walk uphill.
    V stock=v(doorX+.392f,.277f,1.45f);
    b.block(stock-v(0,.032f,.016f),v(.427f,.216f,.033f),fir,.004f);
    b.block(stock+v(0,.077f,-.014f),v(.416f,.009f,.025f),lemon);
    b.at(trans(stock)*scale(.629f),[&]{crateDisplay(b,O);});
    for(float d:{-1.f,1.f}){
        // Tapered supports meet the beam and stop short of the working door.
        b.block(v(doorX+d*.516f,.171f,2.521f),v(.091f,.145f,.393f),peacock,.004f);
        b.block(v(doorX+d*.516f,.246f,2.412f),v(.076f,.012f,.037f),lemon);
        b.block(v(doorX+d*.516f,.246f,2.567f),v(.076f,.012f,.014f),cream);
    }
    // Gooseneck cut from bent tube. The shade is dark on top and has a
    // milk-white reflector and a warm bulb visible from a low street view.
    V wall=v(doorX,.312f,2.766f),hub=v(doorX,.486f,2.538f);
    b.rod(wall,wall+Y*.034f,.074f,iron,12,-1,true);
    b.line({wall+Y*.029f,wall+Y*.131f,wall+v(0,.174f,-.046f),hub},.017f,iron,7);
    b.cyl(hub+Z*.043f,.042f,.097f,nut,10);
    b.spin(hub,{{.157f,-.068f},{.171f,-.062f},{.171f,-.048f},{.155f,-.043f},
                {.091f,.015f},{.037f,.04f}},peacock,14);
    b.spin(hub,{{0,.006f},{.071f,-.004f},{.134f,-.055f},{.157f,-.068f}},cream,14);
    b.spin(hub,{{.172f,-.058f},{.172f,-.046f}},lemon,14);
    b.ball(hub-Z*.06f,v(.05f,.05f,.075f),Mat(0xffde86,Lamp),9,5);
}

// The cut-down curb crosses two paving courses. Sample the same eased
// apron as Game::floor, including the asphalt break at y = .5. At the far
// end the kerb rises back to the dressed lip of the unaltered third stone.
inline void landing(Builder& b,int course,Mat edging,Mat foundation){
    struct Node {float x,lip;};
    constexpr Node edges[]={
        {3.205f,.001f},{3.22f,.008f},{3.233f,.131f},{3.268f,.132f},
        {3.31f,.132f},{3.341f,.132f},{3.38f,.132f},{3.429f,.132f},
        {3.443f,.119f},{3.452f,.105f},{4.16f,.105f},{right,.105f},
        {4.285f,.105f},{4.41f,.105f},{4.535f,.105f},{4.66f,.105f},{6.731f,.105f}
    };
    constexpr float rows[]={0,.102f,.445f,.50f,.56775f,.6905f,.81325f,.848f,
                            .875f,.936f,1.10f,1.39f,1.56f,1.696f};
    auto point=[&](Node edge,float y){
        float top=.00045f+.114f*smooth(3.21f,3.38f,edge.x)*apron(edge.x,y);
        return road(edge.x,y,mix(top,edge.lip,smooth(1.1f,1.696f,y)));
    };
    const int start=course?7:0,stop=course?int(std::size(rows))-1:7;
    Mat paving=stone(0xae9f91);
    for(int j=start;j<stop;++j){
        float y=rows[j],end=rows[j+1];
        for(size_t i=1;i<std::size(edges);++i){
            auto l=edges[i-1],r=edges[i];
            V a=point(l,y),d=point(r,y),u=point(l,end),w=point(r,end);
            Mat m=r.x<=3.443f&&y>=.936f?edging:paving;
            // Split the twisted corners on their shorter diagonal. Each
            // surface normal follows its own small patch of the ramp.
            if(len2(w-a)<len2(u-d)){
                b.tri(a,d,w,m);
                b.tri(a,w,u,m);
            }else{
                b.tri(a,d,u,m);
                b.tri(d,w,u,m);
            }
            if(!j)b.quad(v(a.x,0,-.103f),v(d.x,0,-.103f),d,a,foundation);
        }
        V a=point(edges[std::size(edges)-1],y),d=point(edges[std::size(edges)-1],end);
        b.quad(a,a-Z*.225f,d-Z*.225f,d,foundation);
    }
    // Keep the old brick body below even the lowest flattened paving.
    b.block(v(4.973f,course*.848f+.424f,-.212f),v(3.498f,.844f,.18f),foundation);
}
}
