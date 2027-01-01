#include "World.hpp"
#include <cassert>
namespace alley {
void Scene::fairground(){
    // Stable index order lets players from the river edition keep their whole town.
    assert(sites.size()==legacyTown);
    auto prop=[&](Body form,float x,float y,float yaw=0.f,Route movement=Route::Fixed,float alt=.0f,float k=1.f){
        return put(exhibit(form),x,y,yaw,k,movement,0,alt);
    };
    // Bric-a-brac and food carts spill out of the two side streets. The four trails loop
    // back to the main road without requiring a return to a particular corner of the map.
    Random rng{422911};
    for(int side:{-1,1})for(int j=0;j<12;j++){
        Body small=Body(int(Body::Alarm)+j),sweet=Body(int(Body::Pear)+j);
        float sx=side*(22.91f+j*9.923f);
        prop(small,sx,side>0?25.77:18.85,rng.rnd(-.52,.52)+(side>0?pi:0));
        prop(sweet,sx+side*3.21f,side>0?18.52:25.76,rng.rnd(-.47,.47)+(side<0?pi:0));
        prop(small,side*(41.7f+(j%3)*33.11f),-7.23f-(j/3)*19.2f+5.49f*(j%2),1.57*side);
        prop(sweet,side*(23.f+j*9.38f),71.33f+3.76f*(j%2),rng.rnd(-.37,.37)+pi);
    }
    for(int i=0;i<8;i++){
        int side=i%2?-1:1;Body b=Body(int(Body::Rickshaw)+i);
        prop(b,side*(26.9f+(i/2)*29.45f),i%4<2?62.2f:70.43f,1.57f*side);
        prop(b,-side*(36.1f+(i/2)*28.14f),-9.8f-(i%4)*19.8f,-1.57f*side);
        prop(b,side*(41.4f+(i/3)*33.43f),-21.12f-21.f*(i%3),.18f);
    }
    prop(Body::Sweeper,-55.85f,39.8f,-.214f);
    prop(Body::Firetruck,86.9f,22.1f,-pi*.5f);
    prop(Body::Forklift,56.49f,80.2f,.283f);
    prop(Body::Rickshaw,-37.f,77.6f,-pi*.5f,Route::Trot);

    // Through the strait, the boardwalk opens onto an amusement park built on pontoons.
    prop(Body::Duck,41.31f,260.2f,2.94f,Route::Drift);
    prop(Body::Swan,-18.8f,319.5f,-2.48f,Route::Drift);
    prop(Body::Cable,24,369,0,Route::Crossing,12.1f);
    prop(Body::Loco,-127,451,0,Route::Broadway,.762f);
    prop(Body::Carousel,132,468,-2.818f,Route::Fixed,1.18f);
    prop(Body::Ferris,0,535,pi*.57f,Route::Fixed,.14f);
    prop(Body::Paddle,-16.56f,583.88f,-pi*.39f,Route::Crossing);
    prop(Body::Jelly,-167,546,.34f,Route::Drift);
    prop(Body::Squid,266,506,-1.6f,Route::Drift);
    prop(Body::Beachball,87.3f,343.4f,-.325f,Route::Drift);
    prop(Body::Swan,235.42f,436.72f,-1.46f,Route::Drift);
    prop(Body::Crab,-304,482,1.84f,Route::Drift);
    prop(Body::Turtle,-338,626,0,Route::Broadway);
    prop(Body::Submarine,264,613,0,Route::Broadway);
    prop(Body::ClipperShip,-158,731,.641f,Route::Drift);
    prop(Body::Orca,318,744,0,Route::FastLane);
    prop(Body::Whale,-286,896,0,Route::FastLane);
    prop(Body::Seaplane,11,669,pi+.068f,Route::Drift);
    prop(Body::Chopper,305,670,2.35f,Route::Fixed,2.5f);
    prop(Body::Balloon,88,790,.219f,Route::Drift,52.f);
    prop(Body::Blimp,-7,864,0,Route::Air,45.f);
    prop(Body::Kite,409,864,pi-.7f,Route::Drift,61.6f);
    prop(Body::Pelican,-213,787,0,Route::Air,49.3f);
    prop(Body::Umbrella,-316,980,3.02f,Route::Drift,59.51f);
    prop(Body::Satellite,363,1070,2.771f,Route::Drift,87.3f);
    prop(Body::SkyTrain,110,989,0,Route::Air,62.5f);
    prop(Body::Observatory,-406,1096,-2.88f,Route::Drift,44.f);
    prop(Body::Palace,-65,1159,-3.04f,Route::Drift,52.f);
    prop(Body::SkyWhale,-237,1081,0,Route::Whale,80.f);
    // Colorful edible fleets in each inlet give the player choices for gaining weight.
    for(int j=0;j<8;j++){
        float y=242.f+j*18.17f;
        for(int side:{-1,1})put(K::Buoy,passX+side*(57.f+8.f*sinf(j*.93)),y,0,2.665f,Route::Drift,j);
    }
    for(int j=0;j<11;j++)for(int side:{-1,1}){
        float x=side*(43+j*42.f);
        for(int row=0;row<3;row++){
            float y=435.f+row*56.f+13*sin(j*.63f);
            if(y<470&&fabsf(x)>355)continue;
            put(K::Buoy,x,y,0,2.2f,Route::Drift,j);
        }
        float y=718.36f+j*41.1f;
        int n=0;
        for(float x0:{59.f,242.f,417.f}){
            float bx=x0*side+rng.rnd(-39,39);
            K id=K(int(K::Skiff)+rng.integer(6));
            put(id,bx,y+rng.rnd(-11,11),rng.rnd(-.6f,.6f)+side*pi*.5f,rng.rnd(.914f,1.34f),Route::Drift);
            put(K::Buoy,bx+side*15.772f,y+22,0,3.102f,Route::Drift,++n);
        }
    }
    for(int n=0;n<14;n++)for(int sign:{-1,1}){
        float x=sign*(153.f+23.31f*n),y=538+sin(n*.828)*38;
        prop(Body::Beachball,x,y,sign*1.17,Route::Drift,.0f,.523f+.146f*(n%4));
        prop(n%3==0?Body::Jelly:n%3==1?Body::Duck:Body::Swan,x,y+263,1.671f*n,Route::Drift,0,.76f);
    }
    for(int row=0;row<7;row++)for(int side:{-1,1})for(int k=0;k<5;k++){
        float x=(side*(32.f+103.71f*k))+rng.rnd(-18,18),y=576+row*87.42f+rng.rnd(-8,8);
        if(row>2&&k%2==0)prop(Body::Beachball,x,y,rng.rnd(-.61,1.13),Route::Drift,36.72f+row*2,.723f);
        else put(row%2?K::Tug:K::Junk,x,y,rng.rnd(-1.61,1.13),1.183f,Route::Drift);
    }
    // The fair is edible all the way down to the deck. Sites on the boardwalk share
    // its height, and use the same object / damage / save paths as their city relatives.
    for(int d:{-1,1}){
        for(int i=0;i<11;i++){
            float x=d*(48+15.41f*i);
            put(i%3==0?K::News:K::Kiosk,x,535.8,pi+.058*d,3.89,Route::Fixed,0,1.26);
            put(K::Lamp,x+d*6.88f,532.3,pi,3.89,Route::Fixed,0,1.26);
            put(K::Parasol,x,525,pi,3.79,Route::Fixed,0,1.26);
            put(i%3==0?K::Cart:K::Stand,x+d*4.14f,524.2,pi,3.17,Route::Fixed,0,1.26);
            if(i%3==1)put(K::Gate,x,547.2,pi,3.18,Route::Fixed,0,1.26);
            for(int k=0;k<3;k++)
                put(k%2?K::Barrel:K::Drum,x+(k-1)*4.02f,516.3,0,3.68,Route::Fixed,0,1.26);
        }
        put(K::Lighthouse,passX+d*77.5,311.2,0,3.2,Route::Fixed,0,1.12);
        for(int j=0;j<5;j++){
            float x=d*123+j*19*d;
            put(K::Kiosk,x,391,pi+.117*d,4.41,Route::Fixed,0,1.26);
            put(K::Lamp,x+7*d,383,pi,4.24,Route::Fixed,0,1.26);
            put(K::News,x+2*d,378,pi,2.95,Route::Fixed,0,1.26);
        }
    }
}
}
