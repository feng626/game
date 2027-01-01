#include "World.hpp"
namespace alley {
namespace {
V dimensions(K k){
    if(k>=K::Alarm)return propSize(goods(k).form);
    switch(k){
        case K::Box:return v(.68,.53,.389);
        case K::Bike:return v(1.76,.41,1.07);
        case K::Pot:return v(.39,.39,.97);
        case K::Pail:return v(.391,.391,.49);
        case K::Tree:return v(.403,.45,5.71);
        case K::Banyan:return v(.831,.811,9);
        case K::Flask:return v(.18,.18,.46);
        case K::Can:return v(.194,.194,.29);
        case K::Pineapple:return v(.296,.296,.58);
        case K::Melon:return v(.377,.45,.379);
        case K::Parcel:return v(.51,.41,.32);
        case K::Stool:return v(.49,.39,.49);
        case K::Chair:return v(.54,.53,.97);
        case K::Hydrant:return v(.39,.39,1);
        case K::Marker:return v(.399,.399,.678);
        case K::Scale:return v(.53,.69,1.26);
        case K::Wheel:return v(.69,.69,.277);
        case K::Cart:return v(1.071,1.56,1.27);
        case K::Stand:return v(2.18,1.076,1.17);
        case K::Scooter:return v(.64,1.738,1.13);
        case K::Post:return v(1.42,2.82,1.76);
        case K::Ice:return v(1.67,3.4,2.41);
        case K::Car:return v(1.77,3.735,1.61);
        case K::Bus:return v(2.18,6.61,2.67);
        case K::Lamp:return v(.28,.26,4.27);
        case K::Parasol:return v(.43,.42,2.451);
        case K::Drum:return v(.71,.71,.99);
        case K::Barrel:return v(.65,.65,.99);
        case K::BoatCrate:return v(1.36,.857,.673);
        case K::StoneLion:return v(1.34,1.51,2.41);
        case K::News:return v(2.68,2.2,3.41);
        case K::Kiosk:return v(3.25,2.54,3.07);
        case K::Gate:return v(9.24,1.27,6.4);
        case K::Tram:return v(2.34,9.35,3.64);
        case K::Home:return v(6.66,6.22,7.1);
        case K::Manor:return v(7.13,6.73,10.25);
        case K::Tower:return v(8.03,7.44,18.75);
        case K::Clock:return v(7.63,7.63,20.81);
        case K::Pavilion:return v(10.27,10.3,21.64);
        case K::Dock:return v(7.41,10.4,2.31);
        case K::Crane:return v(7.5,6.35,18.61);
        case K::Lighthouse:return v(5.29,5.29,16.67);
        case K::Buoy:return v(1.418,1.418,2.54);
        case K::Skiff:return v(1.83,5.46,1.92);
        case K::Junk:return v(3.5,10.65,11.12);
        case K::Tug:return v(4.08,12.1,5.18);
        case K::Launch:return v(5.34,17.52,8.14);
        case K::Dragon:return v(2.24,19.77,5.29);
        case K::Cargo:return v(8.65,27.63,7.21);
        case K::Liner:return v(11.83,44,16.88);
        case K::Arch:return v(12.21,110.0,31.28);
        default:return v(.74,.81,1);
    }
}
}
int Scene::put(K k,float x,float y,float ang,float z,Route route,int var,float lift){
    Site s;
    s.kind=k;s.yaw=ang;s.scale=z;s.route=route;s.base=road(x,y,lift);
    s.half=dimensions(k)*(.5f*z);
    s.nearID=objectID[int(k)];s.farID=distantID[int(k)];
    if(k==K::Home||k==K::Manor||k==K::Tower){
        int style=(k==K::Home?0:k==K::Manor?6:9)+var%(k==K::Home?6:3);
        s.nearID=districtHome[style][0];s.farID=districtHome[style][1];
    }
    if(k==K::Tree||k==K::Banyan){
        int style=(k==K::Tree?0:3)+var%3;
        s.nearID=orchard[style][0];s.farID=orchard[style][1];
    }
    s.collision=s.need()>.67f&&k!=K::Arch;
    if(s.trophy()){
        if(s.base.y>quay||s.need()<1.1f)s.collision=false;
        if(rideID[int(goods(k).form)]==0)rideID[int(goods(k).form)]=int(sites.size());
    }
    if(s.farID<0)s.farID=s.nearID;
    sites.push_back(s);return int(sites.size()-1);
}
void Scene::districts(){
    terrain();
    stalls();
    outdoors();
    outerTown();
    harbor();
    // Keep the old ID and variety. The trunk is now in the open court
    // behind the bottle washer, clear of the track and the red bottle.
    put(K::Banyan,4.84,-7.78,-.21f,1.266f,Route::Fixed,1);
    put(K::Banyan,-4.64,-3.6,.79f,.953f,Route::Fixed,2);
    backdrop();
}
void Scene::stalls(){
    Random g{729371};
    // A T-junction, the first real bus and the two sides of a steep morning market.
    busID=put(K::Bus,0,22.18f,0,1,Route::Bus);
    for(int side:{-1,1}){
        float face=side*pi*.5f;
        put(K::Lamp,side*5.04,19.88,-face);
        put(K::Tree,side*10.61,19.09,.2,1.18,Route::Fixed,1);
        put(K::Banyan,side*6.83,26.16,.19,1,Route::Fixed,side+1);
        put(K::Cart,side*3.72,25.98,face*.43f);
        put(K::Scale,side*4.72,25.23,-face);
        put(K::Bike,side*7.56,19.93,.18*side);
        // Park lengthwise in the gap between the first stall and the
        // house. The old diagonal pose had its front inside the building.
        put(K::Scooter,side*7.30f,28.06f,.094f*side);
        put(K::Parasol,side*5.27,27.69,.22f*side);
        put(K::Stand,side*5.84,29.32,-face);
        for(int j=0;j<8;j++){
            K k=std::array<K,8>{K::Marker,K::Box,K::Can,K::Stool,K::Parcel,K::Pole,K::Pail,K::Can}[j];
            float x=side*(.75f+j*.58f);
            put(k==K::Pole?K::Chair:k,x,18.42+g.rnd(-.41,.46),g.rnd(-.53,.45));
        }
        for(int j=0;j<6;j++){
            K k=j%2?K::Pineapple:K::Melon;
            put(k,side*(.98+j*.66f),24.59f+g.rnd(-.37,.35),g.rnd(-.52,.58));
        }
        for(int n=0;n<4;n++){
            float y=28.54+n*7.39;
            put(K::Home,side*11.32,y,-face,1,Route::Fixed,(side+2*n+3)%6);
            put(n%2?K::Tree:K::Parasol,side*7.15,y+2.887,face,1,Route::Fixed,n);
            if(n==0)continue;
            put(n==3?K::Kiosk:K::Stand,side*5.86,y+.70,-face);
            put(n==1?K::Chair:K::Stool,side*4.74,y-1.34,face+.23);
            put(n==2?K::Cart:K::Scooter,side*3.88,y-.72,side*.27);
            put(K::Box,side*6.26,y-1.59,-face);
            for(int i=0;i<7;i++){
                float x=side*g.rnd(.84f,4.67f);
                float py=y+g.rnd(1.78f,3.61f);
                put(i%3?K::Melon:K::Flask,x,py,g.rnd(-pi,pi),g.rnd(.84,1.16));
            }
        }
        put(K::Hydrant,side*3.31,33.46);
        put(K::Pail,side*2.82,27.53,.27);
        put(K::Lamp,side*7.15,55.93,-face);
        put(K::Drum,side*4.101,56.31);
        put(K::StoneLion,side*5.67,57.97);
    }
    postID=put(K::Post,-2.39,30.74,-.138);
    put(K::Ice,2.04,35.94,pi-.28);
    put(K::Car,-1.94,42.93,.24);
    put(K::Post,2.114,46.61,pi-.14);
    put(K::Ice,-1.977,52.34,-.31);
    put(K::Car,1.79,54.27,.34);
    put(K::Gate,0,59.22,0,1);
    put(K::Post,-49,22.21,0,1,Route::Post);
    put(K::Car,62,22.21,0,1,Route::Car);
    put(K::Car,-97,22.21,0,1,Route::Car);
    put(K::Car,109,22.21,0,1,Route::Car);
    put(K::Tram,0,65.08,0,1,Route::Tram);
    // Street vendors near the stop are another viable growth route.
    for(int s:{-1,1})for(int j=0;j<10;j++){
        float x=s*(13.82f+j*12.86f);
        put(j%3==0?K::Ice:j%3==1?K::Post:K::Car,x,18.22,s*1.35f);
        put(j%3==2?K::News:K::Kiosk,x+4.42*s,17.96,pi);
        put(K::Lamp,x-2.87*s,19.59,pi);
        put(K::Scooter,x+2.141*s,19.17,.694*s);
        put(K::Tree,x+7.58*s,19.08,0,g.rnd(.92,1.29),Route::Fixed,j);
        for(int m=0;m<4;m++)put(m==0?K::Chair:m==1?K::Pail:m==2?K::Parcel:K::Can,x+s*(4.98f+m*.8),19.78,g.rnd());
    }
}
void Scene::outdoors(){
    Random g{619849};
    clockID=put(K::Clock,signalX,signalY,0);
    pavilionID=put(K::Pavilion,-64,-11,pi);
    for(int j=0;j<12;j++){
        V dir=heading(j*tau/12);
        float x=signalX+dir.x*11.62f,y=signalY+dir.y*10.17f;
        if(j%3==0)continue;
        put(K::Tree,x,y,0,1.076f,Route::Fixed,j);
        put(j%2?K::Pot:K::Stool,x-dir.x*2.21f,y-dir.y*2.21f,pi-j*tau/12,1.56f);
        put(K::Lamp,x+dir.y*1.857f,y-dir.x*1.857f,pi-j*tau/12);
    }
    for(int i=0;i<2;i++)for(int s:{-1,1}){
        put(K::StoneLion,signalX+3.73*s,signalY+(i==0?-1:1)*6.5,pi*i);
        put(K::StoneLion,-64+4.778*s,-11+(i==0?-1:1)*7.69,pi*i);
    }
    // Fit the six front gardens between the two existing rows. The old
    // easternmost villa occupied the corner shop and swallowed its parked car.
    for(int i=0;i<6;i++){
        float x=-51.83f+i*6.75f;
        put(K::Manor,x,30.52,0,.91,Route::Fixed,i%3);
        put(K::Tree,x-2.94,26.26,0,1,Route::Fixed,i);
        // Back into the second bay to leave the hot-pot cart accessible.
        if(i==1)put(K::Car,x+2.35f,25.35f,-.14f);
        else put(i%2?K::Car:K::Scooter,x+.65f,25.62,i%2?-pi*.5:.37);
    }
    for(int s:{-1,1}){
        for(int j=0;j<15;j++){
            float x=s*(6.32f+j*9.41f);
            if(fabsf(x-bridgeX)<10.1f)continue;
            put(j%3?K::Tree:K::Banyan,x,69.82f,0,g.rnd(.77,1.22),Route::Fixed,j);
            put(j%2?K::Lamp:K::Hydrant,x+1.96f*s,69.26);
            if(j>0)put(j%4?K::Home:K::Manor,x,74.64f,0,1,Route::Fixed,j);
            put(j%2?K::Post:K::Car,x+4.72f*s,73.43f,g.rnd(-.67f,.67f));
            put(j%3?K::Parasol:K::News,x+1.10f*s,79.68f,pi);
            for(int t=0;t<4;t++)put(t==0?K::Bike:t==1?K::Barrel:t==2?K::Cart:K::Wheel,x+(-1.55+t*1.23)*s,81.29f,.52*s);
        }
    }
    for(int s:{-1,1}){
        for(int j=0;j<10;j++){
            float x=s*(13.71f+j*13.2f);
            if(fabsf(x-bridgeX)<10||fabsf(x-signalX)<14)continue;
            put(K::Tree,x-1.93f,60.87f,0,1.09f,Route::Fixed,j);
            put(K::Kiosk,x+1.3f,59.68f,pi);
            put(K::Scooter,x+4.05f,60.58f,-1.87f);
            put(K::Cart,x+6.74f,60.28f,1.18f);
            put(K::Pot,x-3.14f,60.67f);
        }
    }
}

void Scene::outerTown(){
    Random g{519918};
    // Leave through-streets between groups of three and two. Avoid every handmade block.
    for(int side:{-1,1})for(int col=0;col<13;col++)for(int row=0;row<12;row++){
        float x=side*(16.54f+9.18f*col+5.56f*(col/3));
        float y=row<8?11.83f-row*10.13f-(row/2)*5.02f:29.21f+(row-8)*9.49f;
        if(row==11)y=54.16f;
        if(row==10)y=46.36f;
        if(x<0&&row==8&&x>-55)continue;
        if(fabsf(x-signalX)<17.3f&&fabsf(y-signalY)<18.f)continue;
        if(fabsf(x+64)<14.23f&&fabsf(y+11)<14.61f)continue;
        if(fabsf(x-bridgeX)<9.2f&&y>23)continue;
        if(fabsf(x)>145||y<-79)continue;
        if(col==0&&row>=8)x+=side*1.74f; // leave a passage behind the market houses
        float rnd=g.rnd();
        bool tall=(fabsf(x)>71||y<-37)&&rnd>.52;
        bool park=rnd<.16;
        if(park){
            put(K::Banyan,x,y,g.rnd(0,tau),g.rnd(.97,1.55),Route::Fixed,g.integer(3));
            put(g.integer(2)?K::Chair:K::Stool,x-1.61,y+1.97,-.89f,1.25f);
            put(g.integer(2)?K::Chair:K::Stool,x+1.61,y+1.97,.89f,1.25f);
        }else{
            K building=tall?K::Tower:rnd<.52?K::Home:K::Manor;
            put(building,x,y,row<8?pi:0,g.rnd(.84f,row>=10?.917f:1.f),Route::Fixed,g.integer(9));
        }
        if(row>7){
            if(row==8)put(K::Tree,x+3.11f,25.96f,.64f,1.07,Route::Fixed,col);
            if(col%3==2)put(g.integer(2)?K::Car:K::Post,x+5.44f*side,y,.32f);
            continue;
        }
        if(col%3==2){
            put(K::Tree,x+5.23f*side,y+3.29f,g.rnd(),g.rnd(.95,1.27),Route::Fixed,g.integer(3));
            put(g.integer(3)?K::Barrel:K::Cart,x+5.37f*side,y+1.63f,.13f);
            if(row%2)put(K::Car,x+5.96f*side,y-2.45f,.03f);
        }
        if(row%2==0&&row>0){
            put(K::Tree,x-3.754f,y+4.72f,g.rnd(),1.11,Route::Fixed,g.integer(3));
            put(K::Lamp,x+3.44f,y+4.272f,pi);
            put(row==4?K::Post:K::Car,x+.47f,y+5.77f,-pi/2);
            for(int m=0;m<3;m++)put(m==1?K::Chair:K::Box,x+m-1,y+4.023f,g.rnd());
        }
    }
    // Garden behind the workshop with a loop back up the side of the old road.
    for(int side:{-1,1}){
        for(int j=0;j<7;j++){
            float y=-13.31-j*10.12;
            put(j%3==0?K::Tree:K::Home,side*6.88f,y,side*pi*.5f,1,Route::Fixed,j);
            put(j%2==0?K::Lamp:K::Pot,side*2.93f,y+.278f);
            put(K::Box,side*2.37,y-3.45f,g.rnd(-.34f,.56f));
        }
        put(K::Kiosk,side*7.53f,-4.56f,pi);
        put(K::Tree,side*10.74,-5.37,.73f);
    }
}
void Scene::harbor(){
    Random g{182335};
    for(int j=-9;j<=9;j++){
        float x=j*14.87f;
        if(fabsf(x-bridgeX)<10||j==0)continue;
        if(j==2||j==-3||abs(j)==8)put(K::Crane,x,85.85f,0);
        else if(j%3==1||j%3==-1)put(K::Dock,x,91.14f,0);
        else if(abs(j)==6)put(K::Lighthouse,x,86.23f);
        for(int i=0;i<5;i++){
            float a=x+6.1f-g.rnd(0,1.55);
            float y=83.01f+i*1.035f;
            put(i%2?K::Barrel:K::BoatCrate,a,y,.073f*i);
        }
        put(j%2?K::Skiff:K::Junk,x,99.48f,g.rnd(1.12f,1.98f),g.rnd(.79,1.16),Route::Drift);
        put(K::Buoy,x+2.22f,104.7f,0,1,Route::Drift);
    }
    put(K::Launch,6.7f,112.43f,0,1,Route::Steam);
    put(K::Launch,-112,114.35f,0,1,Route::Steam);
    put(K::Launch,103,113.6f,0,1,Route::Steam);
    put(K::Dragon,25.f,129.f,0,1,Route::Dragon);
    put(K::Dragon,-107,131.8f,1.46f,.89f,Route::Drift);
    put(K::Tug,-47.84f,111.79f,.52f,.92f,Route::Drift);
    put(K::Tug,60.6f,111.15f,-.777f,.92f,Route::Drift);
    for(int row:{0,1})for(int j=-9;j<=9;j++){
        float x=j*15.46f;
        if(fabsf(x-bridgeX)<11)continue;
        put(K::Buoy,x,row==0?119.844f:139.f,0,1.027f,Route::Drift);
    }
    for(int j=0;j<7;j++){
        float x=j*40.76f-115.39f;
        if(fabsf(x-bridgeX)<14)continue;
        put(j%4==0?K::Junk:K::Cargo,x,147.71f,pi*.5f+g.rnd(-.062,.082),g.rnd(.926,1.058),Route::Drift);
        put(j%3==0?K::Cargo:K::Tug,x,201.28f,1.571f+g.rnd(-.09,.09),.852f,Route::Drift);
    }
    put(K::Cargo,-110,162.78f,1.28f,1.37f,Route::Drift);
    put(K::Junk,-95,178.16f,.61f,1.23f,Route::Drift);
    put(K::Cargo,125,182.64f,-1.32f,1.07f,Route::Drift);
    shipID=put(K::Liner,30,173.5f,0,1,Route::Ship);
    archID=put(K::Arch,bridgeX,149.56f);
}
}

