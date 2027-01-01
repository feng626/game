// The old seven flecks at each large landing now live in one bounded
// pool. They carry no damage or rewards, even after a tyre kicks them.
static void spill(Game& g,const Block& b){
    if(g.relaxed||b.energy<2.03f||b.wet>=0||b.age>b.ttl-.66f||
       b.stock==Stock::Pane||b.stock==Stock::Shard||b.stock==Stock::Tyre||b.impactPoint.y>=quay)return;
    auto& field=g.wreckage;
    if(field.loose==int(field.chips.size())||len2(b.center-g.p)>25.f*g.size*g.size)return;
    bool timber=b.stock==Stock::Fixture||goods(g.scene->sites[b.site].kind).material==Break::Timber;
    float size=clamp(b.radius,.51f,3.09f),strength=clamp(b.energy*.161f,.38f,1.f);
    Random stream{uint32_t(41191u+71273u*b.piece+1799u*b.site)};
    V outward=xy(b.impactPoint-g.town[b.site].pos);
    float turn=atan2f(outward.x,outward.y);
    int count=b.stock==Stock::Frame?7:3;
    for(auto& c:field.chips){
        if(c.age<c.life)continue;
        c={};
        c.timber=timber;c.life=stream.rnd(1.13f,1.85f);
        c.scale=stream.rnd(.24f,.49f)*size*strength;
        c.yaw=turn+stream.rnd(-1.66f,1.66f);
        c.at=b.impactPoint+heading(c.yaw)*(.109f*c.scale);
        c.at.z=fracture::bed(c.at)+c.scale*.063f;
        float up=stream.rnd(.43f,2.14f)*sqrtf(size)*strength;
        c.speed=heading(c.yaw)*(stream.rnd(.76f,2.63f)*sqrtf(size)*strength)+Z*up;
        c.spin=stream.rnd(-16.f,17.f)/(1.f+.27f*size);
        ++field.loose;
        if(!--count)break;
    }
}
static void tickChips(Game& g,const Cabin& cab,float dt){
    if(!g.wreckage.loose)return;
    for(auto& c:g.wreckage.chips){
        if(c.age>=c.life)continue;
        c.age+=dt;
        if(c.age>=c.life){--g.wreckage.loose;continue;}
        float radius=c.scale*(c.timber?.121f:.081f);
        V previous=c.at;
        c.speed.z-=9.81f*dt;
        c.at+=c.speed*dt;
        c.roll=wrap(c.roll+c.spin*dt);
        float foot=c.scale*(c.timber?.019f:.025f)+radius*fabsf(sinf(c.roll));
        if(c.at.y>=quay&&c.at.z<waterZ+foot){
            if(c.timber){
                c.at.z=waterZ+.31f*foot;
                c.roll*=.87f;c.spin*=.71f;
                c.speed=mix(c.speed,v(.36f,.155f),.24f);
                c.speed.z=0;
            }else{
                c.speed*=expf(-3.57f*dt);
                if(c.at.z<waterZ-radius)c.life=std::min(c.life,c.age+.025f);
            }
            continue;
        }
        auto reflect=[&](V normal,V drift){
            V speed=c.speed-drift;
            float into=-dotp(speed,normal);
            if(into<=0)return;
            V slip=speed+normal*into;
            float bounce=c.timber?.291f:.18f;
            float friction=c.timber?.46f:.64f;
            float drag=clamp(friction*into/std::max(.001f,len(slip)));
            c.speed=bounded(drift+slip*(1-drag)+normal*(into>.51f?bounce*into:0),8.26f);
            if(into>.84f)c.spin=-.44f*c.spin;
            else{
                c.spin*=.56f;
                c.roll=approach(c.roll,copysignf(fabsf(c.roll)>pi*.5f?pi:.0f,c.roll),19.f,dt);
            }
            if(normal.z>.43f)c.normal=normal;
        };
        if(c.age>.043f){
            Crossing hit;
            for(const auto* pool:{&g.rubble,&g.spall})for(const auto& b:*pool){
                if(b.hanging()||b.meal>=0||b.age>b.ttl-.66f||b.wet>=0||
                   b.stock==Stock::Pane||b.stock==Stock::Shard)continue;
                float range=b.radius+radius+.21f;
                if(len2(c.at-b.center)>range*range)continue;
                crossSurface(b,previous,c.at,dt,foot,hit);
            }
            if(hit.depth>0){
                c.at+=hit.normal*(hit.depth+.00007f);
                reflect(hit.normal,hit.velocity);
            }
        }
        float floor=fracture::bed(c.at)+foot;
        if(c.at.y<quay&&c.at.z<floor){
            c.at.z=floor;
            float a=descent(c.at.y);
            reflect(v(0,-sinf(a),cosf(a)),O);
        }
        V n=O,tread=O;
        if(c.age-c.lastWheel>.154f&&cab.rollOver(c.at,radius,n,tread)){
            float drive=dotp(tread-c.speed,n);
            if(drive>.32f){
                c.speed=bounded(c.speed+n*(drive*1.17f),8.81f);
                c.spin=clamp(drive*4.59f,-17.f,17.f);c.lastWheel=c.age;
                ++g.wreckage.wheelHits;
            }
        }
    }
}
static void drawChips(const Game& g,Shot& out){
    if(g.relaxed||!g.wreckage.loose)return;
    for(const auto& c:g.wreckage.chips){
        if(c.age>=c.life||len2(c.at-g.p)>g.camera.farZ*g.camera.farZ)continue;
        float size=c.scale*(1-smooth(c.life-.42f,c.life,c.age));
        if(size<.013f||c.at.z<waterZ-.127f)continue;
        V side=unit(crossp(c.normal,heading(c.yaw)));
        M axes=basis(crossp(side,c.normal),side,c.normal,c.at);
        out.moving.add(c.timber?g.scene->plankEnd:g.scene->roofChip,axes*ry(c.roll)*scale(size));
    }
}

// Fibres span the last few centimetres of the seam. One end stays on
// the support while the other rotates with the hanging lintel.
static void drawJoint(const Game& g,Shot& out,const Block& b){
    if(!b.hanging()||g.relaxed||b.age<b.pin->delay||len2(b.center-g.p)>g.size*g.size*9.f)return;
    const auto& h=*b.pin;
    float t=clamp((b.age-h.delay)/(h.release-h.delay));
    float reach=dotp(simd_abs(b.localDir(h.axis)),b.half);
    V across=unit(xy(h.arm));
    if(len2(across)<.5f)return;
    float breadth=clamp(b.radius*.219f,.21f,1.f);
    bool wood=b.stock==Stock::Fixture||goods(g.scene->sites[b.site].kind).material==Break::Timber;
    for(int i=0;i<3;++i){
        float fade=1-smooth(.58f+.121f*i,.717f+.129f*i,t);
        if(fade<.024f)continue;
        V offset=h.axis*(reach*(.79f*i-.73f))+across*(len(xy(h.arm))*(.47f+.41f*i));
        V old=h.pivot+offset,now=h.pivot+vec(b.axes,vec(simd_transpose(h.axes),offset));
        float extent=len(now-old);
        if(extent<.017f)continue;
        V x=unit(now-old),y=unit(crossp(h.axis,x));
        if(len2(y)<.5f)continue;
        M root=basis(x,y,crossp(x,y),mix(old,now,.5f));
        out.moving.add(g.scene->plankEnd,root*scale(v(extent/.251f,.81f*breadth*fade,breadth*fade)),
                       wood?V4{1.14f,.93f,.71f,1.f}:V4{.63f,.62f,.59f,1.f});
    }
}
