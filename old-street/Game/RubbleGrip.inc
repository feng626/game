// In alley::masonry. Never retain addresses into the two growable pools.
static M blockFrame(const Block& b){
    return trans(b.center)*b.axes*scale(b.scale)*trans(-b.local);
}
static Block* heldBlock(Game& g){
    auto id=g.wreckage.grip.hook;
    if(id)for(auto* pool:{&g.rubble,&g.spall})for(auto& b:*pool)
        if(b.hook==id)return &b;
    return nullptr;
}
static void clearGrip(Game& g,Block* b){
    if(b)b->hook=0;
    g.wreckage.grip={};
}
bool gripping(const Game& g){return g.wreckage.grip.hook!=0;}
V tugPoint(const Game& g){
    const auto& grip=g.wreckage.grip;
    if(grip.hook)for(const auto* pool:{&g.rubble,&g.spall})for(const auto& b:*pool)
        if(b.hook==grip.hook)return b.center+vec(b.axes,grip.local);
    return O;
}

// Test triangles once, when the teeth first close. Using the bounding
// box as the grip point would let the player grab an empty window.
static Block* catchCorner(Game& g,V lip,V& point){
    float best=clamp(.274f*g.size,.121f,5.6f);
    Block* winner=nullptr;
    int budget=21120,cover=20480;
    for(auto* pool:{&g.rubble,&g.spall})for(auto& b:*pool){
        if(budget<=0||cover<0)return winner;
        if(b.piece<0||b.meal>=0||b.age>b.ttl-.68f||b.radius>1.16f*g.size||
           b.stock==Stock::Shard||b.stock==Stock::Pane||
           len2(b.closest(lip)-lip)>best*best||b.scale<=.0001f)continue;
        V from=b.local+b.localDir(lip-b.center)/b.scale;
        float distance=best;
        V out=O;
        auto face=[&](V a,V c,V d){
            if(len2(crossp(c-a,d-a))<1.e-17f)return;
            V candidate=biteskin::onTriangle(from,a,c,d);
            float gap=len(candidate-from)*b.scale;
            if(gap>=distance)return;
            V at=b.center+vec(b.axes,(candidate-b.local)*b.scale);
            if(dotp(xy(at-g.p),heading(g.yaw))<.28f*len(xy(at-g.p)))return;
            distance=gap;out=at;
        };
        if(b.shape){
            auto vertex=[&](size_t i){
                auto p=b.shape->points[b.shape->triangles[i]].p;
                return v(p.x,p.y,p.z);
            };
            for(size_t i=0;i+2<b.shape->triangles.size()&&budget>0;i+=3,--budget)
                face(vertex(i),vertex(i+1),vertex(i+2));
        }else{
            const auto& cut=g.cutPattern(b.site);
            for(int i=b.piece;i>=0&&budget>0;i=cut.fragments[i].next){
                const auto& d=cut.fragments[i].draw;
                const auto& mesh=g.scene->meshes[d.mesh];
                if(mesh.cutout||mesh.film)continue;
                auto vertex=[&](uint32_t i){return biteskin::at(*g.scene,d,i);};
                for(uint32_t k=mesh.start;k+2<mesh.start+mesh.count&&budget>0;k+=3,--budget)
                    face(vertex(k),vertex(k+1),vertex(k+2));
            }
        }
        V end=O;
        if(distance<best&&fracture::clearReturn(g,b.site,lip,out,end,cover)){
            best=distance;winner=&b;point=out;
        }
    }
    return winner;
}
bool tug(Game& g,V lip,V velocity,float dt,bool release){
    auto& grip=g.wreckage.grip;
    Block* b=heldBlock(g);
    if(release||dt<=0||dt>.084f||(grip.hook&&(!b||g.time-grip.last>.126f))){
        bool owned=b!=nullptr;
        if(release&&b&&len2(velocity)>.0004f&&b->meal<0&&b->age<b->ttl-.66f){
            V arm=vec(b->axes,grip.local);
            if(b->hanging()){
                V lever=b->center+arm-b->pin->pivot;
                float torque=fabsf(dotp(b->pin->axis,crossp(lever,velocity)));
                if(torque>b->radius*.69f*sqrtf(g.size))unhook(g,*b);
            }
            if(!b->hanging()){
                // The hand-off velocity includes the lip's current sweep.
                // Add only what the held point has not acquired already.
                V n=unit(velocity);
                float boost=clamp(len(velocity)-dotp(b->velocityAt(arm),n),0.f,8.24f);
                b->kick(arm,n*(boost/std::max(.0001f,b->weightAt(arm,n))));
                b->speed=bounded(b->speed,28.f);b->omega=bounded(b->omega,10.f);
            }
        }
        clearGrip(g,b);
        return owned&&release;
    }
    if(!b){
        V hit=O;
        b=catchCorner(g,lip,hit);
        if(!b)return false;
        if(!++g.wreckage.serial)++g.wreckage.serial;
        grip.hook=b->hook=g.wreckage.serial;
        grip.local=b->localDir(hit-b->center);
    }
    grip.last=g.time;
    V arm=vec(b->axes,grip.local);
    V delta=lip-b->center-arm;
    float reach=clamp(.58f*g.size,.32f,10.8f);
    if(len2(delta)>reach*reach||b->meal>=0||b->age>=b->ttl-.66f||
       (b->wet>=0&&!b->floating&&b->center.z<waterZ-.26f*b->radius)){
        clearGrip(g,b);return false;
    }
    // The lever arm at the hinge determines whether the latch breaks
    // before its normal release. Pulling at the pivot has little effect.
    if(b->hanging()){
        const auto& pin=*b->pin;
        V lever=b->center+arm-pin.pivot;
        float turn=fabsf(dotp(pin.axis,crossp(lever,delta)));
        grip.load+=dt*(1.8f+35.f*clamp(turn/(reach*b->radius+.001f)));
        if(grip.load<1)return true;
        unhook(g,*b);
    }
    // A damped point constraint with rotational effective mass. Clamp the
    // impulse, never the position, so obstacles can arrest the held end.
    float massRatio=clamp(1.21f-b->radius/std::max(.1f,g.size),.36f,1.f);
    float drive=clamp(sqrtf(g.size)*14.8f,8.6f,54.f)*massRatio;
    V target=bounded(velocity,17.f)*.94f+delta*11.8f;
    V change=target-b->velocityAt(arm);
    if(len2(change)>.000001f){
        V axis=unit(change);
        float force=std::min(len(change)*(1.f-expf(-19.f*dt)),drive*dt);
        b->kick(arm,axis*(force/std::max(.0001f,b->weightAt(arm,axis))));
        b->speed=bounded(b->speed,28.f);b->omega=bounded(b->omega,10.f);
    }
    return true;
}

static bool smallerBite(Game& g,Block& b,V contact,V aim){
    // The active shell is always the *last remainder*. A second bite must
    // not regenerate the roof that disappeared on the preceding stroke.
    if(b.jaw||b.bites>=2||b.ttl-b.age<.89f||b.radius<.217f*g.size||
       b.radius<.28f||b.stock!=Stock::Frame||b.piece<0)return false;
    const auto& grid=g.cutPattern(b.site);
    M frame=blockFrame(b);
    V tooth=b.local+b.localDir(contact-b.center)/b.scale;
    V centre=unit(b.local-tooth);
    V approach=unit(b.localDir(contact-g.p));
    V axis=unit(centre*.63f+approach*.37f);
    if(len2(axis)<.5f)return false;
    float diameter=std::min(.87f*g.size,b.radius*2.74f)/b.scale;
    auto part=breach::grip(*g.scene,grid,b.piece,tooth,axis,diameter,b.shape);
    if(!part){
        // A thin plank can miss all six jaw facets. Open a single new
        // transverse cut through the contacted end in that case.
        part=breach::impact(*g.scene,grid,b.piece,b.shape,tooth,axis);
        if(!part)return false;
    }
    float chunk=.5f*len(part.serving->bounds.size())*b.scale;
    if(chunk<.128f*b.radius||.5f*len(part.rest->bounds.size())*b.scale<.146f*b.radius)return false;
    auto jaw=std::make_shared<Jaw>();
    jaw->frame=frame;jaw->piece=std::move(part.serving);
    jaw->point=contact;jaw->goal=aim;jaw->start=b.age;
    jaw->duration=clamp(.184f+.029f*sqrtf(g.size),.22f,.337f);
    jaw->fixedGoal=len2(aim-g.mouth())>.000001f;
    V side=unit(crossp(Z,contact-g.p));
    jaw->axis=len2(side)>.5f?side:across(g.yaw);
    b.jaw=std::move(jaw);b.shape=std::move(part.rest);
    V before=b.center;
    fit(b,b.shape->bounds,frame);
    b.speed+=crossp(b.omega,b.center-before);
    V toward=unit(aim-contact);
    V arm=contact-b.center;
    if(len2(toward)>.5f)
        b.kick(arm,toward*(clamp(chunk*.87f,.36f,1.81f)/b.weightAt(arm,toward)));
    b.neighbourCount=-1;b.rest=0;b.claimed=true;++b.bites;
    g.wreckage.lastCut=g.time;++g.wreckage.recuts;
    return true;
}
