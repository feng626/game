static void giveMass(Block& b,float inv){
    b.invMoment*=inv/b.invMass;
    b.invMass=inv;
}

// A cupboard rides its floor during the hanging phase. When the floor
// lets go, conserve the old pose and angular velocity at each new centre.
// The room and the furniture never own the same triangle in a frame.
static bool emptyRoom(Game& g,Block& b){
    if(b.issued||b.piece<0||b.hook||b.meal>=0||b.hanging()||b.age<.089f||
       b.age>.98f||b.ttl-b.age<1.34f||b.stock!=Stock::Frame)return false;
    auto& house=g.scene->sites[b.site];
    if(house.kind!=K::Home&&house.kind!=K::Manor&&house.kind!=K::Tower)return false;
    if(len2(b.center-g.p)>g.size*g.size*17.f||g.spall.size()>flakeLimit-3)return false;
    b.issued=true;
    auto& field=g.wreckage;
    field.lastLoose=g.time;
    int panes=0,fittings=0;
    for(const auto& f:g.spall){
        panes+=f.stock==Stock::Pane;
        fittings+=f.stock==Stock::Fixture;
    }
    V local=b.local+b.localDir(g.p-b.center)/b.scale;
    auto set=breach::loosen(*g.scene,house.nearID,g.cutPattern(b.site),b.piece,
                            b.shape,local,panes<2,fittings<4);
    if(!set.frame)return true;
    M frame=blockFrame(b);
    V before=b.center,momentum=b.speed;
    float mass=b.invMass,remaining=1.f;
    auto cast=[&](CarvingPtr shape,bool pane){
        if(!shape)return;
        Block part;
        part.site=b.site;part.piece=b.piece;part.scale=b.scale;
        part.stock=pane?Stock::Pane:Stock::Fixture;
        part.split=part.claimed=part.issued=part.collateral=true;
        part.shape=std::move(shape);
        fit(part,part.shape->bounds,frame,.008f);
        part.ttl=std::min(b.ttl-b.age,pane?2.84f:3.76f+.186f*part.radius);
        float share=clamp(mass/part.invMass*(pane?.91f:.49f),.002f,pane?.058f:.169f);
        giveMass(part,mass/share);
        V arm=part.center-before;
        V direction=unit(xy(g.p-b.center));
        if(pane){
            // Interior glazing falls *inwards*, leaving the painted sash
            // and street-facing panes in the outer wall.
            direction=-unit(vec(b.axes,set.normal));++field.panes;
        }else{
            direction=unit(direction*.73f+unit(xy(arm))*.45f);
            ++field.fixtures;
        }
        float loose=clamp(sqrtf(b.radius),.7f,2.3f);
        V throwAt=direction*(loose*(pane?1.33f:.84f))+Z*(pane?.32f:.16f);
        part.speed=bounded(b.velocityAt(arm)+throwAt,16.f);
        part.omega=bounded(b.omega+crossp(Z,direction)*(pane?3.79f:1.46f)+
                               Z*(dotp(X,arm)>.0f?.74f:-.74f),10.8f);
        momentum-=share*part.speed;remaining-=share;
        V tap=O;
        land(part,tap,false,true);
        g.spall.push_back(std::move(part));
    };
    cast(std::move(set.fixture),false);
    cast(std::move(set.pane),true);
    b.shape=std::move(set.frame);
    fit(b,b.shape->bounds,frame);
    giveMass(b,mass/remaining);
    b.speed=bounded(momentum/remaining,34.f);
    b.neighbourCount=-1;b.rest=0;
    return true;
}

// Two hairlines through the impacted pane yield two or three actual
// glazed prisms. The new edges use SplitGlaze and keep the old pane UVs.
static bool shatter(Game& g,size_t slot){
    const Block& src=g.spall[slot];
    if(src.stock!=Stock::Pane||src.impact<0||src.energy<1.31f||src.wet>=0||
       !src.shape||src.age-src.impact>.057f||src.ttl-src.age<.66f||
       g.spall.size()>=flakeLimit)return false;
    Block sheet=src; // push_back below may reallocate the pool
    const auto& grid=g.cutPattern(sheet.site);
    M frame=blockFrame(sheet);
    int thin=0;
    for(int i=1;i<3;++i)if(sheet.half[i]<sheet.half[thin])thin=i;
    V a=O,c=O;
    a[(thin+1)%3]=1;c[(thin+2)%3]=1;
    V hit=sheet.localDir(sheet.impactPoint-sheet.center);
    float sign=dotp(hit,a)*dotp(hit,c)>0?-1.f:1.f;
    V point=sheet.local+hit*(.124f/sheet.scale);
    auto first=breach::cleave(*g.scene,grid,sheet.piece,sheet.shape,point,unit(a+c*(.633f*sign)));
    if(!first)return false;
    std::array<CarvingPtr,3> pieces={first.serving,first.rest,{}};
    int n=2;
    if(g.spall.size()+2<=flakeLimit){
        auto more=breach::cleave(*g.scene,grid,sheet.piece,first.rest,
                                 mix(point,first.rest->bounds.center(),.37f),unit(c-a*(.418f*sign)));
        if(more){pieces[1]=more.serving;pieces[2]=more.rest;n=3;}
    }
    std::array<Block,3> parts;
    std::array<float,3> area{};
    float total=0;
    V momentum=O;
    for(int j=0;j<n;++j){
        auto& f=parts[j];
        f=sheet;f.stock=Stock::Shard;f.shape=std::move(pieces[j]);
        f.neighbourCount=-1;f.rest=0;f.impact=-1;f.energy=0;
        f.ttl=std::min(sheet.ttl,sheet.age+1.37f+.18f*j);
        fit(f,f.shape->bounds,frame,.008f);
        const auto& shape=*f.shape;
        auto vertex=[&](size_t i){
            auto p=shape.points[shape.triangles[i]].p;
            return v(p.x,p.y,p.z);
        };
        // Project each face onto the ORIGINAL pane to measure the mass
        // share. A slender diagonal shard may have a very wide bounds box.
        for(size_t i=0;i+2<shape.triangles.size();i+=3){
            V x=vertex(i),y=vertex(i+1),z=vertex(i+2);
            V normal=crossp(y-x,z-x);
            area[j]+=fabsf(normal[thin]);
        }
        if(area[j]<.001f)return false;
        V dir=unit(xy(f.center-sheet.center)+heading(j*2.32f)*.276f);
        f.speed=sheet.velocityAt(f.center-sheet.center)+
                dir*clamp(.43f*sheet.energy,.64f,3.31f);
        f.omega=bounded(sheet.omega+crossp(Z,dir)*(3.67f+.61f*j),12.7f);
        total+=area[j];momentum+=f.speed*area[j];
    }
    for(int j=0;j<n;++j){
        auto& f=parts[j];
        giveMass(f,sheet.invMass*total/area[j]);
        f.speed=bounded(f.speed+sheet.speed-momentum/total,20.f);
        V tap=O;land(f,tap,j&1,true);
        if(j)g.spall.push_back(std::move(f));
        else g.spall[slot]=std::move(f);
    }
    ++g.wreckage.glassBreaks;
    if(g.time-g.wreckage.lastGlass>.153f&&len2(sheet.center-g.p)<12.f*g.size*g.size){
        g.emit(Sound::China,clamp(.056f*sheet.energy,.131f,.391f),1.19f,g.earPan(sheet.impactPoint));
        g.wreckage.lastGlass=g.time;
    }
    return true;
}
