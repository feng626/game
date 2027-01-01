// Moving boats use their own breakage clock. A severed section and the
// mouthful are disjoint meshes, even if only one damage cell came off.
static void castOff(Game& g,int j,V target,uint32_t previous){
    const auto& lot=g.scene->sites[j];
    if(lot.base.y<=quay||lot.kind<K::Dock||lot.kind>K::Liner||
       lot.need()<.248f*g.size||g.rubble.size()>=limit||
       len2(target-g.p)>16.f*g.size*g.size)return;
    auto& grid=g.cutPattern(j);
    uint32_t newly=g.town[j].removed&~previous;
    if(grid.groups<2||!newly)return;
    // Prefer the end that clears the mouth first. The old mouth motion
    // must keep the part actually bitten even on a glancing hit.
    int best=-1,available=0;
    float gain=0;
    for(size_t k=0;k<g.chips.size();++k){
        auto& c=g.chips[k];
        if(c.site!=j||c.age>=0||c.serving)continue;
        const auto& f=grid.fragments[c.fragment];
        if(!(newly&f.bit))continue;
        ++available;
        if(c.hull||f.radius*lot.scale>g.size*.723f)continue;
        float score=std::min(f.radius*lot.scale,4.4f)*
            (.16f+len(c.origin-target)+.64f*std::max(.0f,c.origin.z-waterZ));
        if(score>gain){gain=score;best=int(k);}
    }
    if(best<0)return;
    auto& chip=g.chips[best];
    breach::Parts split;
    if(available==1){
        const auto& box=grid.fragments[chip.fragment].bounds;
        const M inv=simd_inverse(chip.initial);
        V point=simd_clamp(pt(inv,target),box.l,box.h);
        V in=unit(xy(box.center()-point));
        if(len2(in)<.01f)in=unit(vec(inv,heading(g.yaw)));
        split=breach::grip(*g.scene,grid,chip.fragment,point,in,g.size/lot.scale);
        if(!split)split=breach::impact(*g.scene,grid,chip.fragment,{},point,in);
        // A paper-thin seam cannot supply a buoyant remainder. In this
        // case the entire bite stays between the teeth.
        if(!split)return;
    }
    auto b=release(g,j,chip.fragment,chip.initial,target,0,true,split.rest);
    if(b.radius>.97f*g.size||b.radius<.121f)return;
    b.issued=b.claimed=b.collateral=true;
    b.speed+=Z*clamp(.66f+.21f*b.radius,.67f,2.43f);
    b.ttl=std::min(b.ttl,4.86f);
    g.rubble.push_back(std::move(b));
    if(split){
        chip.serving=std::move(split.serving);
        chip.origin=chip.pivot=pt(chip.initial,chip.serving->bounds.center());
        chip.pad=clamp(chip.serving->bounds.size().z*.22f*lot.scale,.003f,g.size*.24f);
        chip.speed*=.86f;
    }else g.chips.erase(g.chips.begin()+best);
}

// Sample displaced volume in eight octants. An off-centre immersion has
// a righting moment. Steel and glass retain weight below the surface.
static void river(Game& g,Block& b,float dt){
    if(b.center.y<quay){
        if(b.wet>=0){b.wet=-1;b.floating=false;}
        return;
    }
    float height=dotp(b.half,simd_abs(b.localDir(Z)));
    float depth=waterZ+height-b.center.z;
    if(depth<0)return;
    float submerged=clamp(.5f*depth/std::max(height,.01f));
    if(b.wet<0){
        auto material=goods(g.scene->sites[b.site].kind).material;
        b.floating=b.stock==Stock::Fixture||
            (material==Break::Timber&&b.stock!=Stock::Pane&&b.stock!=Stock::Shard);
        b.wet=b.age;
        auto& state=g.wreckage;
        ++state.entries;
        if(g.time-state.lastRipple>.105f&&b.radius>.155f){
            V hit=b.center+b.furthest(-Z)*.69f;
            hit.z=waterZ+.016f;hit.y=std::max(hit.y,quay+.1f);
            float entry=clamp(.41f-.11f*b.speed.z+.046f*len(b.speed),.42f,1.49f);
            float size=clamp(sqrtf(b.radius)*entry,.22f,3.37f);
            auto old=std::min_element(state.wakes.begin(),state.wakes.end(),
                                      [](const auto& a,const auto& b){return a.stamp<b.stamp;});
            *old={hit,bounded(xy(b.speed)*.23f,1.89f),g.time,size};
            state.lastRipple=g.time;
            if(len2(hit-g.p)<10.f*g.size*g.size)
                g.emit(Sound::Splash,clamp(.12f*size,.091f,.34f),
                       clamp(1.33f-.205f*size,.66f,1.22f),g.earPan(hit));
        }
    }
    if(b.floating){
        float wet=0;
        V buoyancy=O;
        for(int i=0;i<8;++i){
            V r=vec(b.axes,b.half*v(i&1?.57f:-.57f,i&2?.57f:-.57f,i&4?.57f:-.57f));
            float h=waterZ-b.center.z-r.z;
            float volume=clamp(.5f+h/std::max(.039f,1.37f*height));
            wet+=volume;buoyancy+=r*volume;
        }
        if(wet>.001f){
            float lift=wet*(9.81f*dt/(8.f*.451f));
            b.kick(buoyancy/wet,Z*(lift/b.invMass));
        }
    }else{
        b.speed.z+=submerged*dt*4.57f;
        if(b.center.z+height<waterZ-.17f){
            b.ttl=std::min(b.ttl,b.age+.082f);
            if(b.hook)clearGrip(g,&b);
        }
    }
    float resistance=dt*submerged;
    V stream=v(.319f+.105f*cosf(g.time+.19f*b.center.y),.194f);
    b.speed=stream+(b.speed-stream)*expf(-1.89f*resistance);
    b.speed.z*=expf(-2.87f*resistance);
    b.omega*=expf(-3.91f*resistance);
}

static void drawWakes(const Game& g,Shot& out){
    for(const auto& mark:g.wreckage.wakes){
        float t=g.time-mark.stamp;
        if(t<0||t>=.944f||len2(mark.at-g.p)>g.camera.farZ*g.camera.farZ)continue;
        float u=t/.944f;
        float r=mark.length*(.257f+1.47f*u*(2.f-u));
        float height=mark.length*(1.f-smooth(.08f,.93f,u));
        V origin=mark.at+mark.flow*(t*(1-.68f*u));
        origin.z=waterZ+.013f-.077f*smooth(.43f,1.f,u);
        if(origin.y-r>quay&&height>.006f)
            out.moving.add(g.scene->sprayArc,trans(origin)*scale(v(r,r,1.18f*height)));
        if(g.relaxed)continue;
        for(int k=0;k<6;++k){
            float speed=sqrtf(mark.length)*(.94f+.31f*(k%4));
            V q=origin+heading(k*2.4f)*(.42f*r+t*(.55f+.115f*k));
            q.z+=t*(speed-4.905f*t);
            if(q.y<quay||q.z<waterZ)continue;
            out.moving.add(g.scene->foam,trans(q)*scale(.173f*height));
        }
    }
}
