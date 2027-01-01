#include "Play.hpp"
#include "BitePath.hpp"
#include "BiteSkin.hpp"
#include "ChipHull.hpp"
namespace alley {
// A single closest-triangle query at impact gives the teeth an exact contact
// even on thin metal, shafts, a lantern shade or a wall with a window cut in it.
V Game::skinContact(int j,V start)const{
    const auto& lot=scene->sites[j];
    const auto& cut=cutPattern(j);
    M root=lotRoot(j);V best=start;
    start=biteskin::aim(*this,start);
    float err=1e24f;
    auto surface=[&](int id,M model){
        if(id<0)return;
        const auto& mesh=scene->meshes[id];
        auto h=mesh.bounds.size()*.5f;
        V d=start-pt(model,mesh.bounds.center());
        V half=simd_abs(vec(model,X*h.x))+simd_abs(vec(model,Y*h.y))+simd_abs(vec(model,Z*h.z));
        if(len2(d-simd_clamp(d,-half,half))>=err)return;
        auto get=[&](uint32_t i){
            auto& u=scene->vertices[scene->indices[i]].p;
            return pt(model,v(u.x,u.y,u.z));
        };
        for(uint32_t k=mesh.start;k+2<mesh.start+mesh.count;k+=3){
            V a=get(k),b=get(k+1),c=get(k+2);
            V lo=simd_min(a,simd_min(b,c)),hi=simd_max(a,simd_max(b,c));
            if(len2(start-simd_clamp(start,lo,hi))>=err)continue;
            V hit=biteskin::onTriangle(start,a,b,c);
            float d=len2(hit-start);if(d>=err)continue;
            best=hit;err=d;
        }
    };
    if(town[j].removed&&cut.full){
        for(const auto& f:cut.fragments)if(!(town[j].removed&f.bit))surface(f.draw.mesh,root*f.draw.transform);
    }else if(lot.group>=0){
        for(const auto& d:scene->groups[lot.group])surface(d.mesh,d.transform);
    }else if(goods(lot.kind).form!=Body::Case&&lot.kind!=K::Arch){
        Draws parts;
        scene->drawRig(parts,goods(lot.kind).form,root,0,0,lot.moving()?time*9.33f:0.f,time,false);
        for(const auto& d:parts)surface(d.mesh,d.transform);
    }else surface(lot.nearID,root);
    return best;
}
void Game::leaveMark(int j,int f,bool unwind){
    if(j<0&&f<0)return;
    Toothprint* chosen=&marks.front();
    for(auto& m:marks){
        if(m.lot==j&&m.loose==f){
            if(!unwind&&time-m.bitten<.93f)return;
            chosen=&m;break;
        }
        if(m.bitten<chosen->bitten)chosen=&m;
    }
    V hit=mouth();float radius=clamp(size*.176f,.029f,8.f);
    if(j>=0){
        auto& s=scene->sites[j];
        if(s.kind==K::Arch||s.kind==K::Workshop)return;
        V edge=nearestEdge(j,p);
        edge.z=clamp(hit.z,town[j].pos.z+.033f,town[j].pos.z+s.half.z*1.73f);
        hit=skinContact(j,mix(edge,hit,.18f));
        if(len(hit-mouth())>size*1.64f+.151f||!bitepath::open(*this,hit))return;
        *chosen={j,-1,pt(simd_inverse(lotRoot(j)),hit),radius,time,-40};
    }else{
        auto& item=food[f];
        V n=unit(xy(p-item.p));
        V d=n*(item.kind==CableDrum?.163f:.181f);
        if(unwind){
            d=n*.148f;
            d.z=winding::tornHeight(winding::pulled(item.roll));
            radius=std::min(radius,.037f);
        }else d.z=clamp(mouth().z-item.p.z,.024f,item.kind==CableDrum?.325f:.126f);
        hit=item.p+d;*chosen={-1,f,d,radius,time,-40};
    }
    V towards=xy(hit-p);
    if(len2(towards)>.0001f){lockAngle=atan2f(towards.x,towards.y);safeTurn=.128f;}
    if(unwind){
        int k=winding::pulled(food[f].roll);
        emit(Sound::Ratchet,.46f,.84f+.145f*k,earPan(hit));
        emit(Sound::Spring,.24f,1.04f+.099f*k,earPan(hit));
    }else emit(Sound::Dent,.368f,1.084f,clamp(dotp(unit(towards),across(viewYaw)),-.77f,.77f));
    spray(hit,unit(p-hit),Glint,6,.641f);
    auto grain=j>=0?BiteFeel::from(goods(scene->sites[j].kind).material):BiteFeel::Grain::Tin;
    feeling.contact(hit,time,body,grain,unwind?.74f:1.f,dotp(hit-p,across(yaw))/(.24f*size),true,false);
    lastBite=hit;impact=.243f;
}
void Game::ripen(){
    for(auto& m:marks){
        if(!m.valid())continue;
        if(m.lot>=0?gone(m.lot):food[m.loose].eaten>=0){m={};continue;}
        if(m.ready>=0||time-recalled<4.31f||time-morphed<1.78f||time-streetTime<1.96f)continue;
        if(m.lot>=0?!available(m.lot):!canEat(food[m.loose]))continue;
        m.ready=recalled=time;
        emit(Sound::Ding,.417f,1.114f);
        break;
    }
}
const Game::Toothprint* Game::reminder()const{
    if(time-recalled>4.27f||recalled<0)return nullptr;
    for(const auto& m:marks)if(m.valid()&&m.ready==recalled)return &m;
    return nullptr;
}
namespace {
// Partition shares indices across the lip of an opening. The two closed rigs
// below keep both painted panels in lot space. Only their wheels have a
// separate transform. Look up the shared rim once per visible impact.
V4 tornEdge(const Scene& scene,int j,uint32_t removed,uint32_t fresh,V bite){
    const auto& lot=scene.sites[j];
    const auto& rig=scene.rig[int(goods(lot.kind).form)];
    const auto& pieces=scene.patterns[j].fragments;
    uint32_t last=0;
    for(int id:{rig.base,rig.lid}){
        if(id<0)continue;
        const auto& mesh=scene.meshes[id];
        if(!mesh.count)continue;
        auto first=scene.indices.data()+mesh.start;
        last=std::max(last,*std::max_element(first,first+mesh.count));
    }
    // A hatch can have an inner and outer skin only a few centimetres apart.
    // Bias the choice half a toothprint outward while keeping the original
    // contact for the reach limit and the projection along each edge.
    float radius=lot.need()*.144f,reach=lot.need()*.70f/lot.scale;
    float lip=radius*.5f/lot.scale;
    V front=bite+unit(xy(bite)/lot.half)*lip;
    float best=(reach+lip)*(reach+lip);
    auto panels=[&](uint32_t mask,auto visit){
        for(const auto& f:pieces){
            if(!(f.bit&mask)||f.draw.mesh==scene.wheel)continue;
            const auto& b=f.bounds;
            if(len2(front-simd_clamp(front,b.l,b.h))>=best)continue;
            const auto& mesh=scene.meshes[f.draw.mesh];
            auto begin=scene.indices.data()+mesh.start;
            visit(begin,begin+mesh.count);
        }
    };
    uint32_t lo=UINT32_MAX,hi=0;
    panels(fresh,[&](auto i,auto end){
        for(;i!=end;++i)if(*i>last){lo=std::min(lo,*i);hi=std::max(hi,*i);}
    });
    if(lo>hi||hi-lo>65533u)return {};
    // Bound scratch space to 128 KiB. Each new tip gets a flag (1) or the
    // next split index on its outgoing triangle, relative to lo (2 and up).
    std::vector<uint16_t> peer(hi-lo+1);
    panels(fresh,[&](auto i,auto end){
        for(;i!=end;i+=3){
            if(std::max({i[0],i[1],i[2]})<=last)continue;
            for(int k=0;k<3;k++){
                uint32_t a=i[k],b=i[k==2?0:k+1];
                if(a<=last)continue;
                auto& p=peer[a-lo];
                if(b>last)p=uint16_t(2+b-lo);
                else if(!p)p=1;
            }
        }
    });
    auto pos=[&](uint32_t k){auto p=scene.vertices[k].p;return v(p.x,p.y,p.z);};
    V4 point{};
    panels(~removed,[&](auto i,auto end){
        for(;i!=end;i+=3){
            if(std::max({i[0],i[1],i[2]})<lo)continue;
            for(int k=0;k<3;k++){
                uint32_t a=i[k];
                if(a<lo||a>hi||!peer[a-lo])continue;
                unsigned material=scene.vertices[a].params&255u;
                if(material!=Enamel&&material!=BrightMetal&&material!=Glass)continue;
                V edge=pos(a);
                // The matching triangle on the remaining panel walks this
                // edge backwards. A lone shared tip is also a valid contact.
                uint32_t b=i[k?k-1:2];
                if(b>=lo&&b<=hi&&peer[a-lo]==2+b-lo){
                    V ab=pos(b)-edge;
                    edge+=ab*clamp(dotp(bite-edge,ab)/std::max(1.e-12f,len2(ab)));
                }
                if(len2(edge-bite)>=reach*reach)continue;
                float d=len2(edge-front);
                if(d<best){best=d;point=w4(edge,radius);}
            }
        }
    });
    return point;
}

// Use an actual common edge. Two identical instances of a slat share
// indices, so their transforms must agree as well. There is no mark on a
// neighbouring part merely because its bounding box reaches the opening.
V4 splitLip(const Scene& scene,const Site& lot,const CutPattern& cut,
            uint32_t removed,int panel,V bite,V normal){
    if(panel<0||panel>=int(cut.fragments.size()))return {};
    const auto& original=cut.fragments[panel].draw;
    const auto& mesh=scene.meshes[original.mesh];
    if(!mesh.count||mesh.count>3072)return {};
    float scale=lot.need()/lot.scale;
    float best=scale*scale*.164f;
    auto candidate=[&](const CutPiece& f){
        if((removed&f.bit)||len2(bite-simd_clamp(bite,f.bounds.l,f.bounds.h))>=best)return false;
        for(int k=0;k<4;k++)if(simd_any(f.draw.transform.columns[k]!=original.transform.columns[k]))return false;
        return true;
    };
    unsigned cost=0;
    for(const auto& f:cut.fragments)if(candidate(f)){
        cost+=scene.meshes[f.draw.mesh].count;
        if(cost>12288)return {};
    }
    if(!cost)return {};
    auto edges=[&](const Mesh& m,auto offer){
        for(uint32_t i=m.start;i+2<m.start+m.count;i+=3){
            for(int k=0;k<3;k++){
                uint32_t a=scene.indices[i+k],b=scene.indices[i+(k==2?0:k+1)];
                if(a==b)continue;
                uint64_t key=(uint64_t(std::min(a,b))<<32)|std::max(a,b);
                offer(key,a,b);
            }
        }
    };
    std::vector<uint64_t> seam;
    seam.reserve(mesh.count);
    edges(mesh,[&](uint64_t key,uint32_t,uint32_t){seam.push_back(key);});
    std::sort(seam.begin(),seam.end());
    V4 point{};
    auto vertex=[&](uint32_t i){
        auto p=scene.vertices[i].p;
        return pt(original.transform,v(p.x,p.y,p.z));
    };
    for(const auto& f:cut.fragments)if(candidate(f)){
        edges(scene.meshes[f.draw.mesh],[&](uint64_t key,uint32_t a,uint32_t b){
            if(!std::binary_search(seam.begin(),seam.end(),key))return;
            V p=vertex(a),line=vertex(b)-p;
            float length=len2(line);
            if(length<1.e-11f)return;
            V hit=p+line*clamp(dotp(bite-p,line)/length);
            float depth=dotp(hit-bite,normal);
            if(depth<-.126f*scale)return;
            float d=len2(hit-bite)+depth*depth;
            if(d>=best)return;
            best=d;point=w4(hit,.127f*lot.need());
        });
    }
    return point;
}
}
V4 Game::scar(int j,int n)const{
    for(const auto& m:marks)if(m.valid()&&m.lot==j&&m.loose==n){
        V world=j>=0?pt(lotRoot(j),m.at):food[n].p+m.at;
        return w4(world,m.ready>=0?-m.radius:m.radius);
    }
    if(j<0||j!=focusID||n>=0)return {};
    const auto& a=town[j];
    const auto& s=scene->sites[j];
    float clock=hitAt(j),age=time-clock;
    if(!a.removed||a.hp<=0||age<0||age>=1.18f)return {};
    bool rig=s.group<0&&(s.kind==K::Ice||s.kind==K::Bus);
    auto material=goods(s.kind).material;
    if(!rig&&(s.need()>5.34f||(material!=Break::Timber&&material!=Break::Steel&&material!=Break::Stone)))return {};
    // A display-only trace of the last cut. Leave all four persistent slots
    // available for blocked bites. An unrelated fruit or loose board can
    // change lastBite while this edge is still on screen.
    struct Edge {
        const Game* game=nullptr;
        const CutPiece* pieces=nullptr;
        uint32_t removed=0;
        float hit=-1;
        V4 point{};
    };
    static thread_local Edge edge;
    const auto& cut=cutPattern(j);
    const auto& pieces=cut.fragments;
    if(edge.game!=this||edge.pieces!=pieces.data()||edge.removed!=a.removed||edge.hit!=clock){
        edge={this,pieces.data(),a.removed,clock,{}};
        uint32_t fresh=0;
        V local=O,normal=O;
        int panel=-1;
        // Non-final fragments start at -1 ms. Allow a few simulation steps
        // but keep earlier pieces still in flight out of this impression.
        for(const auto& c:chips){
            if(c.site!=j||fabsf(c.age-age)>=.035f||c.fragment<0||c.fragment>=int(pieces.size()))continue;
            if(!fresh&&rig)local=pt(simd_inverse(c.initial),lastBite);
            if(c.hull&&panel<0){
                M inverse=simd_inverse(c.initial);
                local=pt(inverse,c.hull->hit);
                normal=unit(vec(inverse,c.hull->outward));
                panel=c.hull->struck;
            }
            fresh|=pieces[c.fragment].bit;
        }
        if(fresh&&rig)edge.point=tornEdge(*scene,j,a.removed,fresh,local);
        else if(panel>=0)edge.point=splitLip(*scene,s,cut,a.removed,panel,local,normal);
    }
    float r=edge.point.w*smooth(.043f,.137f,age)*(1-smooth(.84f,1.18f,age));
    if(r<.014f)return {};
    V world=pt(lotRoot(j),edge.point.xyz);
    // Match the short jolt applied to the intact remainder by drawDistricts.
    float recent=clamp(1-age*3.78f);
    if(recent>0){
        float shake=recent*sinf(recent*11.59f);
        world=a.pos+vec(ry(shake*.057f),world-a.pos)+v(.015f*shake,-.021f*shake,.012f*recent)*s.need();
    }
    return w4(world,r);
}
}
