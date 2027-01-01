#include "Play.hpp"
#include "BiteSkin.hpp"
#include "CrashLife.hpp"
#include "ChipMotion.hpp"
#include "ChipRelief.hpp"
#include "ChipReturn.hpp"
#include <bit>
#include <optional>
#include <unordered_map>
#include <cassert>
namespace alley {
namespace {
V position(const Vertex& t){return v(t.p.x,t.p.y,t.p.z);}
V normal(const Vertex& t){return v(t.n.x,t.n.y,t.n.z);}
void compact(Vertex::Compact& a,V b){a={b.x,b.y,b.z};}
// Split a mesh by a small grid of planes. Interior vertices keep exactly their original
// indices, while intersections interpolate UVs, normals and vertex ambient occlusion.
struct Partition {
    struct Polygon{uint32_t ix[16];int count=0;};
    Scene& world;
    Bounds b;
    int cuts[3];
    std::vector<std::vector<uint32_t>> bins;
    V normals[3];
    float levels[3][12]={};
    bool residence=false;
    static float projection(const Vertex& t,V n){return t.p.x*n.x+t.p.y*n.y+t.p.z*n.z;}
    uint32_t insert(uint32_t x,uint32_t y,float t){
        auto l=world.vertices[x],r=world.vertices[y];
        compact(l.p,mix(position(l),position(r),t));
        compact(l.n,unit(mix(normal(l),normal(r),t)));
        l.uv=l.uv*(1-t)+r.uv*t;
        unsigned a=uint32_t(mix(l.color>>24,r.color>>24,t));
        l.color=(l.color&0xffffffu)|(a<<24);
        world.vertices.push_back(l);
        return uint32_t(world.vertices.size()-1);
    }
    // At the first bite the moving blades jam. Clip a parked copy with the
    // guard's actual planes, leaving its collision and bite surfaces intact.
    void stoppedBlades(){
        bins.resize(world.pieces[world.fanBody].size());
        const auto& rotor=world.meshes[world.fan];
        auto i=world.indices.begin()+rotor.start;
        auto [lo,hi]=std::minmax_element(i,i+rotor.count);
        uint32_t offset=uint32_t(world.vertices.size())-*lo;
        M axle=trans(v(0,-.108,.405))*rx(pi/2)*rz(-pi/6);
        for(uint32_t k=*lo;k<=*hi;k++){
            auto t=world.vertices[k];
            V p=position(t);
            // Crimp the tips into the .248 m ring. Roll the enamel normals
            // with the bend so its highlight dies away towards the motor.
            V n=normal(t);
            float tip=std::max(fabsf(p.x),fabsf(p.y));
            if(tip>.135f){
                float r=len(xy(p)),rim=.042f-.85f*std::max(0.f,r-.248f);
                float u=clamp((tip-.135f)/.108f),fold=u*u*(3-2*u);
                V along=fabsf(p.x)>fabsf(p.y)?X*copysignf(1,p.x):Y*copysignf(1,p.y);
                V end=Z+(r>.248f?xy(p)*(.85f/r):O);
                n=unit(mix(n,end,fold)-along*(6*u*(1-u)*(rim-p.z)/.108f));
                p.z=mix(p.z,rim,fold);
            }
            compact(t.p,pt(axle,p));
            compact(t.n,vec(axle,n));
            world.vertices.push_back(t);
        }
        for(uint32_t k=0;k<rotor.count;k+=3)
            split({{offset+i[k],offset+i[k+1],offset+i[k+2]},3},0,0);
    }
    void split(Polygon p,int axis,int index){
        if(p.count<3)return;
        if(axis==3){
            auto& bin=bins[index];
            for(int i=1;i+1<p.count;i++)bin.insert(bin.end(),{p.ix[0],p.ix[i],p.ix[i+1]});
            return;
        }
        V n=normals[axis];
        for(int k=0;k<cuts[axis]-1;k++){
            float plane=levels[axis][k];
            Polygon lower{},upper{};
            for(int i=0;i<p.count;i++){
                uint32_t a=p.ix[i],b=p.ix[(i+1)%p.count];
                float x=projection(world.vertices[a],n)-plane,y=projection(world.vertices[b],n)-plane;
                if(x<0)lower.ix[lower.count++]=a;
                else upper.ix[upper.count++]=a;
                if((x<0)!=(y<0)){
                    auto z=insert(a,b,clamp(x/(x-y)));
                    lower.ix[lower.count++]=z;upper.ix[upper.count++]=z;
                }
            }
            if(lower.count>=3)split(lower,axis+1,index*cuts[axis]+k);
            if(upper.count<3)return;
            p=upper;
        }
        split(p,axis+1,index*cuts[axis]+cuts[axis]-1);
    }
#include "Section.inc"
    // TeaRow starts with one convex, bevelled hedge, followed by loose sprays
    // and flowers. The hedge itself uses Leaf too, so seal() skips its core.
    void teaSection(const Mesh& mesh,int axis,int cut){
        const auto skin=world.vertices[world.indices[mesh.start]];
        if((skin.params&255)!=Leaf)return;
        V n=normals[axis];
        std::vector<V> rim;
        for(uint32_t i=mesh.start;i<mesh.start+mesh.count;i+=3){
            const auto& v=world.vertices[world.indices[i]];
            if(v.params!=skin.params||((v.color^skin.color)&0xffffffu))break;
            for(int e=0;e<3;e++){
                const auto& a=world.vertices[world.indices[i+e]];
                const auto& b=world.vertices[world.indices[i+(e+1)%3]];
                float x=projection(a,n)-levels[axis][cut],y=projection(b,n)-levels[axis][cut];
                if((x<0)==(y<0))continue;
                V p=mix(position(a),position(b),clamp(x/(x-y)));
                if(std::none_of(rim.begin(),rim.end(),[&](V q){return len2(p-q)<1.e-12f;}))
                    rim.push_back(p);
            }
        }
        if(rim.size()<3)return;
        V center=O;
        for(V p:rim)center+=p;
        center/=float(rim.size());
        n=unit(n);
        V u=unit(crossp(n,axis==0?Y:X)),w=crossp(n,u);
        auto angle=[&](V p){return atan2f(dotp(p-center,w),dotp(p-center,u));};
        std::sort(rim.begin(),rim.end(),[&](V a,V b){return angle(a)<angle(b);});
        // Omit points on the diagonals of planar quads. Keep the bevels.
        std::vector<V> corners;
        for(size_t i=0;i<rim.size();i++){
            V p=rim[(i+rim.size()-1)%rim.size()],d=rim[(i+1)%rim.size()]-p;
            if(len2(crossp(rim[i]-p,d))>1.e-12f*len2(d))corners.push_back(rim[i]);
        }
        if(corners.size()<3)return;
        const Mat core=wood(0xc99559,.43f).rotUV(),rind=wood(0x899c38,.32f);
        for(int side:{-1,1}){
            V out=n*float(side);
            auto add=[&](V p,Mat mat,float ao){
                return world.vertex(p-out*.000009f,out,world.flat(p,out),mat,ao);
            };
            auto edge=[&](V p){
                V q=mix(p,center,.11f);
                return std::array<uint32_t,3>{add(p,rind,.79f),add(q,rind,.96f),add(q,core,.83f)};
            };
            auto face=[&](uint32_t a,uint32_t b,uint32_t c){
                if(side<0)std::swap(b,c);
                split({{a,b,c},3},0,0);
            };
            auto hub=add(center,core,.99f);
            auto first=edge(corners.back()),a=first;
            for(size_t i=0;i<corners.size();i++){
                auto b=i+1==corners.size()?first:edge(corners[i]);
                face(a[0],b[0],b[1]);face(a[0],b[1],a[1]);face(hub,a[2],b[2]);
                a=b;
            }
        }
    }
    // The closed, lobed shoulders in OrangeCrown have a worn edge. The flat
    // leaves, fruit and stems do not belong to the same section.
    struct Crown {
        int id=-1;
        uint32_t start=0,count=0;
        CarvingPtr shape;
    };
    using Tops=std::array<Crown,8>;
    Tops lineTops(int source)const{
        Tops result{};
        const auto& parts=world.pieces[source];
        if(parts.size()!=16||cuts[0]!=2||cuts[1]!=2||cuts[2]!=4)return result;
        // In the oblique grid, the eight crown cells meet at one point.
        // Work in that basis so the faces of a cell share their radial edges.
        V level=v(levels[0][0],levels[1][0],levels[2][2]);
        float det=dotp(normals[0],crossp(normals[1],normals[2]));
        if(fabsf(det)<.1f)return result;
        V axis[3],origin=O;
        for(int a=0;a<3;a++){
            axis[a]=crossp(normals[(a+1)%3],normals[(a+2)%3])/det;
            origin+=axis[a]*level[a];
        }
        auto project=[&](V p){return v(dotp(p,normals[0]),dotp(p,normals[1]),dotp(p,normals[2]))-level;};
        const auto& tree=world.meshes[source];
        struct Segment{V x,y;};
        std::vector<Segment> section[3];
        for(uint32_t i=tree.start;i<tree.start+tree.count;i+=3){
            auto& first=world.vertices[world.indices[i]];
            if((first.params&255)!=Leaf||!(first.params>>24))continue;
            V tri[3];
            for(int k=0;k<3;k++)tri[k]=project(position(world.vertices[world.indices[i+k]]));
            for(int a=0;a<3;a++){
                V start=O;bool have=false;
                for(int k=0;k<3;k++){
                    V p=tri[k],q=tri[(k+1)%3];
                    if((p[a]<0)==(q[a]<0))continue;
                    V hit=mix(p,q,clamp(p[a]/(p[a]-q[a])));
                    if(have){section[a].push_back({start,hit});break;}
                    start=hit;have=true;
                }
            }
        }
        if(section[0].empty()||section[1].empty()||section[2].empty())return result;
        constexpr int steps=12;
        for(int j=0;j<8;j++){
            V sign=v(j&4?1.f:-1.f,j&2?1.f:-1.f,j&1?1.f:-1.f);
            V centre=origin+(axis[0]*sign.x+axis[1]*sign.y+axis[2]*sign.z)*.00004f;
            Builder face;
            for(int a=0;a<3;a++){
                int u=(a+1)%3,w=(a+2)%3;
                V rim[steps+1]={};
                for(int h=0;h<=steps;h++){
                    // Take the outermost crossing once, even where several
                    // lobes interleave. Open sprays never produce a second lid.
                    float t=float(h)/steps;
                    auto side=[&](V p){return mix(p[w]*sign[w],-p[u]*sign[u],t);};
                    float r=0;
                    for(auto& e:section[a]){
                        float x=side(e.x),y=side(e.y);
                        if((x<0)==(y<0))continue;
                        V hit=mix(e.x,e.y,clamp(x/(x-y)));
                        r=std::max(r,hit[u]*sign[u]+hit[w]*sign[w]);
                    }
                    V p=axis[u]*(sign[u]*(1-t)*r)+axis[w]*(sign[w]*t*r);
                    if(!(j&1)){
                        float z=-dotp(p,normals[2]),limit=level.z-levels[2][1];
                        if(z>limit)p*=limit/z;
                    }
                    rim[h]=p*.984f;
                }
                if(std::any_of(std::begin(rim),std::end(rim),[](V r){return len2(r)<.0004f;}))continue;
                V n=-sign[a]*unit(normals[a]);
                auto vertex=[&](V p,Mat m,float ao){return face.vertex(p,n,face.flat(p,n),m,ao);};
                uint32_t root=vertex(centre,wood(0xeeb961,.32f).rotUV(),.96f);
                for(int h=0;h<=steps;h++){
                    V edge=rim[h];
                    float lift=h==0||h==steps?0.f:.009f;
                    V joint=centre+edge*clamp((h&1?.092f:.104f)/len(edge),.21f,.46f)+axis[a]*(lift*sign[a]);
                    vertex(joint,wood(0xbf8445,.32f).rotUV(),.85f);
                    vertex(joint,Mat(0x7d893b,Leaf,.16f,.81f),.83f);
                    vertex(centre+edge,Mat(0x3d612c,Leaf,.16f,.81f),.91f);
                    if(!h)continue;
                    uint32_t k=root+3*h-2;
                    if(dotp(n,crossp(rim[h-1],edge))<0){
                        face.triI(root,k+3,k);face.quadI(k+1,k+4,k+5,k+2);
                    }else{
                        face.triI(root,k,k+3);face.quadI(k+1,k+2,k+5,k+4);
                    }
                }
            }
            if(face.indices.empty())continue;
            // One cached drawing replaces one flying mesh. Reuse the original
            // vertices verbatim. Nothing is added to the contact triangle list.
            // Grid cell, independent of the saved damage-slot permutation.
            int id=parts[(j/2)*4+2+j%2];
            auto& mesh=world.meshes[id];
            auto part=std::make_shared<Carving>();
            part->bounds=mesh.bounds;
            part->bounds.add(face.pending.bounds.l);part->bounds.add(face.pending.bounds.h);
            part->points=std::move(face.vertices);part->triangles=std::move(face.indices);
            part->triangles.reserve(part->triangles.size()+mesh.count);
            std::unordered_map<uint32_t,uint32_t> remap;
            remap.reserve(mesh.count/2);
            for(uint32_t i=mesh.start;i<mesh.start+mesh.count;i++){
                auto k=world.indices[i];
                auto [it,fresh]=remap.emplace(k,uint32_t(part->points.size()));
                if(fresh)part->points.push_back(world.vertices[k]);
                part->triangles.push_back(it->second);
            }
            result[j]={id,mesh.start,mesh.count,std::move(part)};
        }
        return result;
    }
    static const Tops& crownTops(const Partition* build=nullptr,int source=-1){
        // Every site uses the same compiled art. Keep no Scene pointers.
        static const Tops tops=build?build->lineTops(source):Tops{};
        return tops;
    }
    void make(int original){
        auto mesh=world.meshes[original];
        b=mesh.bounds;
        // The lowest two planes pass through the roots. A changed leaf tip
        // must not move them through a root in an existing orchard save.
        if(original==world.rig[int(Body::OrangeTree)].base){
            b.l=v(-.459640f,-.499128f,-.011102f);
            b.h=v(.520445f,.521000f,1.002000f);
        }
        Random r{uint32_t(92038+original*197)};
        for(int a=0;a<3;a++){
            V n=r.box(.178,.178,.178);n[a]=1;
            normals[a]=n;
            float center=dotp(b.center(),n),side=b.size()[a];
            for(int k=0;k<cuts[a]-1;k++)levels[a][k]=center+side*((k+1+r.rnd(-.132,.132))/cuts[a]-.5f);
        }
        bins.resize(cuts[0]*cuts[1]*cuts[2]);
        auto feed=[&](Mesh skin){
            for(uint32_t n=skin.start;n<skin.start+skin.count;n+=3)
                split({{world.indices[n],world.indices[n+1],world.indices[n+2]},3},0,0);
            world.begin();
            for(int axis=0;axis<3;axis++)for(int k=0;k<cuts[axis]-1;k++)seal(skin,axis,k);
        };
        for(int i=0;i<int(world.openHouse.size());i++)if(original==world.districtHome[i][0]){
            const auto& interior=world.openHouse[i];
            mesh.count-=interior.detailStart-mesh.start;
            mesh.start=interior.detailStart;
            residence=true;
            feed(interior.rooms);
            break;
        }
        feed(mesh);
        // Keep the interior separate. skinContact also reads triangle lists
        // after a bite, so even an unchanged bounding box is not enough.
        std::vector<std::vector<uint32_t>> lining;
        if(original==world.rig[int(Body::TeaRow)].base){
            lining.resize(bins.size());
            bins.swap(lining);
            for(int a=0;a<3;a++)for(int k=0;k<cuts[a]-1;k++)teaSection(mesh,a,k);
            bins.swap(lining);
        }
        for(size_t cell=0;cell<bins.size();cell++){
            auto& bin=bins[cell];
            if(bin.empty())continue;
            // Clips precisely on a corner can leave only a two-vertex degenerate triangle.
            bool area=false;
            for(size_t i=0;!area&&i+2<bin.size();i+=3){
                V a=position(world.vertices[bin[i]]);
                V b=position(world.vertices[bin[i+1]]);
                V c=position(world.vertices[bin[i+2]]);
                area=len2(crossp(b-a,c-a))>1.e-16f;
            }
            if(!area)continue;
            world.begin();
            for(auto ix:bin)world.pending.bounds.add(position(world.vertices[ix]));
            world.indices.insert(world.indices.end(),bin.begin(),bin.end());
            int id=world.finish();
            world.pieces[original].push_back(id);
            if(!lining.empty()&&!lining[cell].empty()){
                // Two views of one contiguous range. The first is the original
                // contact surface. Its neighbour adds the interior in flight.
                Mesh full=world.meshes[id];
                world.indices.insert(world.indices.end(),lining[cell].begin(),lining[cell].end());
                full.count+=uint32_t(lining[cell].size());
                world.meshes.push_back(full);
            }
        }
        if(original==world.rig[int(Body::OrangeTree)].base)crownTops(this,original);
    }
};
}
void Scene::prepareBreakage(){
    pieces.resize(meshes.size());
    patterns.resize(sites.size());
    std::optional<Partition> blades;
    auto split=[&](int mesh,int x,int y,int z){
        if(mesh<0||mesh>=int(pieces.size())||!pieces[mesh].empty()||meshes[mesh].count<36||meshes[mesh].cutout)return;
        if(x*y*z==1)return;
        Partition plan{*this,{},{x,y,z},{},{}};
        plan.make(mesh);
        if(fanID>=0&&mesh==fanBody&&meshes[fan].count&&pieces[mesh].size()==plan.bins.size()){
            plan.bins.clear(); // retain just the shared planes
            blades.emplace(std::move(plan));
        }
    };
    for(int j=0;j<int(sites.size());j++){
        auto& s=sites[j];auto kind=s.kind;
        auto& loot=goods(kind);
        if(loot.hp<=1||windup(kind))continue;
        // Collect every original component including wheels, awnings and the hands on the clock.
        // Fracture planes are shared between copies of the same artwork.
        Draws parts;
        bool tree=kind==K::Tree||kind==K::Banyan;
        if(s.group>=0){
            M inverse=simd_inverse(pose(s.base,s.yaw)*scale(s.scale));
            for(auto d:groups[s.group])parts.add(d.mesh,inverse*d.transform,d.tint);
        }else if(loot.form!=Body::Case&&kind!=K::Arch){
            drawRig(parts,loot.form,matrix_identity_float4x4,0,0,0,0,false);
        }else{
            parts.add(s.nearID);
            if(tree)for(int t=0;t<6;t++)if(s.nearID==orchard[t][0]){parts.add(crowns[t]);break;}
        }
        auto& layout=patterns[j];
        auto add=[&](int i,M m,V4 color){
            auto& b=meshes[i].bounds;
            V c=pt(m,b.center()),span=b.size();
            float extent=len(vec(m,X*span.x))+len(vec(m,Y*span.y))+len(vec(m,Z*span.z));
            Bounds box;
            for(int mask=0;mask<8;mask++){
                V corner=v(mask&1?b.h.x:b.l.x,mask&2?b.h.y:b.l.y,mask&4?b.h.z:b.l.z);
                box.add(pt(m,corner));
            }
            layout.fragments.push_back({{i,m,color},c,extent*.16667f,0,-1,box});
        };
        for(auto& d:parts){
            int id=d.mesh;
            if(kind==K::Cart&&id==rig[int(Body::Cart)].base)id=openCart;
            if(kind==K::Stand&&id==s.nearID)id=openStand;
            if(id<0||id>=int(pieces.size()))continue;
            V h=meshes[id].bounds.size();
            if(tree&&s.group>=0&&std::find(std::begin(bough),std::end(bough),id)!=std::end(bough)){
                // A whole spray of leaves follows the branch at its base.
            }else if(s.group>=0){
                float r=tree?1.62f:s.large()?1.78f:.39f;
                if(len(h)>r*1.16f&&meshes[id].count>36)
                    split(id,h.x>r?2:1,h.y>r*1.33?2:1,h.z>r?2:1);
            }else if(s.large())split(id,3,2,kind==K::Tower?4:3);
            else if(kind==K::Pavilion||kind==K::Clock){if(id==rig[int(loot.form)].base)split(id,2,2,5);}
            else if(s.trophy()&&!garden(kind)){
                // Preserve moving assemblies as single units. Slice the dominant
                // rigid shell once and share the same cuts across identical models.
                if(id==rig[int(loot.form)].base&&meshes[id].count>108)
                    split(id,2,h.y>1.63f*h.x?3:2,h.z>1.42f*h.y?3:2);
            }
            else if(kind==K::TeaRow)split(id,3,2,2);
            else if(kind==K::OrangeTree)split(id,2,2,4);
            else if(kind==K::Arch)split(id,1,10,3);
            else if(kind==K::Liner)split(id,2,5,2);
            else if(id==wheel||id==woodWheel||id==fan){} // shed the whole wheel
            else if(tree||kind==K::Lamp||kind==K::Pole||kind==K::Sign)split(id,1,1,5);
            else if(kind==K::Crane||kind==K::Lighthouse||kind==K::Kiosk||kind==K::News||kind==K::Gate)
                split(id,2,2,3);
            else if(len(h)>.263f){
                int x=h.x>h.y*2.1?3:2;
                split(id,x,h.y>h.x*2.5?3:2,h.z>std::max(h.x,h.y)*.29?2:1);
            }
            auto& shards=pieces[id];
            if(shards.empty())add(id,d.transform,d.tint);
            else for(int cell:shards)add(cell,d.transform,d.tint);
        }
        // Small trim travels with the nearest structural member. Limit persistent state
        // to one word per lot, even when a store was authored in hundreds of separate parts.
        auto& f=layout.fragments;
        // Single grids are generated in XYZ bin order. Freeze their original
        // damage slots once: small changes to an awning, bottle or tyre must
        // never turn yesterday's missing pane into a hole in another wall.
        // SavedCuts.cpp reads the old slot order from the outgoing build.
        auto assignSlots=[&]<size_t N>(const std::array<int,N>& bins){
            if(f.size()!=N)return false;
            std::array<CutPiece,N> ordered;
            for(size_t i=0;i<N;i++)ordered[i]=f[bins[i]];
            std::copy(ordered.begin(),ordered.end(),f.begin());
            return true;
        };
        bool savedOrder=false;
        // Keep wheels, cart lid and clock hands in their own original slots.
        // The two arrays include moving parts, in drawRig order (RigOrder.cpp).
        if(kind==K::Cart)savedOrder=assignSlots(std::array{5,4,0,1,7,2,14,15,3,6,12,9,11,13,10,8});
        if(kind==K::Clock)savedOrder=assignSlots(std::array{10,0,12,15,5,2,17,7,1,13,11,6,18,3,14,8,16,4,9,19,20,21,22,23});
        // Preserve the original 2 x 2 x 4 grid as the canopy grows new shoots.
        // Values are slot -> local cut cell, read from all 26 established trees.
        if(kind==K::OrangeTree)savedOrder=assignSlots(std::array{10,9,6,2,14,13,1,3,5,11,7,15,8,0,12,4});
        if(kind==K::Kiosk)savedOrder=assignSlots(std::array{1,8,2,7,0,4,10,11,9,6,3,5});
        if(kind==K::News)savedOrder=assignSlots(std::array{11,10,1,5,9,7,4,2,8,0,3,6});
        if(kind==K::Liner)savedOrder=assignSlots(std::array{12,9,14,10,15,4,2,5,19,7,17,13,18,16,0,6,8,3,11,1});
        // Slot order exported before opening the floors with Cells.cpp.
        // A cupboard cannot move a missing window in an older journey.
        if(kind==K::Home||kind==K::Manor){
            if(s.nearID==districtHome[0][0])savedOrder=assignSlots(std::array{7,1,10,16,13,4,8,2,9,15,14,11,17,6,3,5,0,12});
            if(s.nearID==districtHome[1][0])savedOrder=assignSlots(std::array{6,0,12,1,7,15,2,16,10,17,5,11,13,9,8,4,14,3});
            if(s.nearID==districtHome[2][0])savedOrder=assignSlots(std::array{10,9,16,7,17,3,1,15,11,4,13,14,8,5,2,0,6,12});
            if(s.nearID==districtHome[3][0])savedOrder=assignSlots(std::array{7,1,10,2,13,8,4,16,5,11,9,15,6,14,12,17,3,0});
            if(s.nearID==districtHome[4][0])savedOrder=assignSlots(std::array{10,7,9,4,15,5,12,16,6,11,13,8,1,2,3,14,17,0});
            if(s.nearID==districtHome[5][0])savedOrder=assignSlots(std::array{7,11,10,8,17,1,13,9,16,14,5,4,2,6,12,3,15,0});
            if(s.nearID==districtHome[6][0])savedOrder=assignSlots(std::array{9,8,6,2,7,14,0,15,16,1,13,12,10,3,17,11,4,5});
            if(s.nearID==districtHome[7][0])savedOrder=assignSlots(std::array{5,12,6,10,11,4,16,7,0,17,13,1,9,15,2,8,14,3});
            if(s.nearID==districtHome[8][0])savedOrder=assignSlots(std::array{7,8,13,6,14,10,11,4,5,12,1,9,2,0,3,16,17,15});
        }
        // The three heights keep different fracture planes. Keep the bit
        // order of each original facade even when its roofline changes.
        if(kind==K::Tower){
            if(s.nearID==districtHome[9][0])savedOrder=assignSlots(std::array{16,0,8,6,1,17,2,9,14,22,18,10,5,21,7,20,13,12,4,3,15,11,19,23});
            if(s.nearID==districtHome[10][0])savedOrder=assignSlots(std::array{5,4,13,21,1,0,12,22,9,14,17,18,6,10,15,2,23,8,20,19,16,11,3,7});
            if(s.nearID==districtHome[11][0])savedOrder=assignSlots(std::array{12,20,7,16,8,13,14,6,21,4,22,5,10,15,0,2,9,17,18,11,1,3,19,23});
        }
        if(!savedOrder)std::stable_sort(f.begin(),f.end(),[](const auto& a,const auto& b){return a.radius>b.radius;});
        layout.groups=std::min(int(f.size()),tree?16:32);
        if(layout.groups<2){layout={};continue;}
        for(int n=0;n<int(f.size());n++){
            int group=n;
            if(group>=layout.groups){
                float dist=1.e25;
                for(int k=0;k<layout.groups;k++){
                    float d=len2(f[k].pivot-f[n].pivot);
                    if(d<dist){dist=d;group=k;}
                }
            }
            f[n].bit=1u<<group;layout.full|=f[n].bit;
            if(n!=group){f[n].next=f[group].next;f[group].next=n;}
        }
    }
    // Keep every gameplay cut and slot in the original order. Only now add
    // the four parked views, indexed like the sorted guard fragments.
    if(blades){
        blades->stoppedBlades();
        auto& guard=pieces[fanBody];
        for(auto& piece:patterns[fanID].fragments){
            auto it=std::find(guard.begin(),guard.end(),piece.draw.mesh);
            int id=-1;
            if(it!=guard.end()){
                auto& bin=blades->bins[it-guard.begin()];
                if(!bin.empty()){
                    begin();
                    for(auto ix:bin)pending.bounds.add(position(vertices[ix]));
                    indices.insert(indices.end(),bin.begin(),bin.end());
                    id=finish();
                }
            }
            pieces[fan].push_back(id);
        }
    }
}
namespace {
M leanMatrix(V a){
    float angle=len(xy(a));
    if(angle<.0001f)return trans(Z*a.z);
    V axis=unit(v(-a.y,a.x,0));
    return basis(rot(X,axis,angle),rot(Y,axis,angle),rot(Z,axis,angle),Z*a.z);
}
}
V Game::loadBearing(int j)const{
    const auto& state=town[j];auto& layout=cutPattern(j);
    if(!state.removed||state.removed==layout.full)return O;
    // Estimate the mass from the surviving cells, then find a supporting footprint at the lowest
    // surviving story. Long projecting signs and leaves must not shift the entire building.
    float foot=1.e7f,floor=foot,total=0;V mass=O;
    auto& s=scene->sites[j];
    float scale=s.need()/std::max(.01f,s.scale);
    for(auto& f:layout.fragments){
        auto& box=f.bounds;
        floor=std::min(floor,box.l.z);
        if(state.removed&f.bit)continue;
        float weight=clamp(f.radius/scale,.013f,.83f);
        mass+=f.pivot*weight*weight;total+=weight*weight;
        foot=std::min(foot,box.l.z);
    }
    if(total<1.e-8||foot>1.e6f)return O;
    mass/=total;
    float height=0;V supports=O;float sum=0;
    Bounds bb;
    for(auto& f:layout.fragments){
        if(state.removed&f.bit)continue;
        auto& b=f.bounds;height=std::max(height,b.h.z-foot);
        if(b.l.z>foot+.064f*scale)continue;
        auto span=b.size();float area=std::max(.00003f,span.x*span.y);
        supports+=b.center()*area;sum+=area;
        bb.add(b.l);bb.add(b.h);
    }
    if(sum<=0)return O;
    V offset=xy(mass-supports/sum),overhang=xy(mass-simd_clamp(mass,bb.l,bb.h));
    V dip=offset*(.56f/scale)+overhang*(1.41f/scale);
    float amount=clamp(1.f-float(state.hp)/goods(s.kind).hp);
    float limit=s.kind==K::Workshop?.19f:s.kind==K::Arch?.052f:.22f+.488f*amount;
    if(len(dip)>limit)dip=unit(dip)*limit;
    // Slender poles and the last walls start leaning once most of the base has gone.
    if(height>scale*1.14f&&amount>.42f)dip+=v(j%2?.14f:-.14f,.074f)*amount;
    M turn=leanMatrix(dip);
    float bottom=1.e7f;
    for(auto& f:layout.fragments)if(!(state.removed&f.bit)){
        auto& b=f.bounds;
        V low=v(dip.x>0?b.h.x:b.l.x,dip.y>0?b.h.y:b.l.y,b.l.z);
        bottom=std::min(bottom,pt(turn,low).z);
    }
    dip.z=floor-bottom;
    return dip;
}
V Game::shiftAt(int j)const{
    const auto& a=town[j];
    if(!a.removed)return O;
    if(a.settle<=0)return a.rest;
    float t=std::max(0.f,(time-hitAt(j))/a.settle);
    if(t>=1.54f)return a.rest;
    float u=t<1?t*t:1-.081f*fabsf(sinf(11.636f*(t-1)))*expf(-5.93f*(t-1));
    return mix(a.was,a.rest,u);
}
M Game::lotRoot(int j)const{
    const auto& lot=scene->sites[j];auto& a=town[j];K k=lot.kind;
    bool level=lot.large()||k==K::Tree||k==K::Banyan||k==K::Lamp||k==K::Clock||
        k==K::OrangeTree||k==K::Pinwheel||k==K::Pavilion||k==K::Gate||k==K::Arch||k==K::Kiosk||lot.group>=0;
    M local=trans(a.pos)*rx(level?0.f:descent(a.pos.y))*rz(-a.yaw)*scale(lot.scale);
    if(lot.base.y>quay&&k!=K::Arch&&k!=K::Loco&&k!=K::Cable)
        local=local*rx(.014f*cosf(time*1.49f+j))*ry(.023f*sinf(time*1.64f+j));
    if(a.removed)local=local*leanMatrix(shiftAt(j));
    return local;
}
static bool looseTimber(const FlyingPiece& c,float need){
    // Small items at street level only. Distant buildings and boats keep their scale cues.
    return c.surface==Break::Timber&&!c.water&&need<2.f;
}
void Game::cutAt(int j,V target,bool quiet){
    const auto& s=scene->sites[j];auto& state=town[j];
    const auto& spec=goods(s.kind);auto& cut=cutPattern(j);
    if(!cut.full)return;
    float q=s.need();
    bool finish=state.hp==0;
    if(finish&&size>4.17f*q&&!state.removed&&s.kind!=K::Workshop)return;
    M base=lotRoot(j);
    if(!state.removed&&(s.kind==K::Cart||s.kind==K::Stand)&&size<6.2f*q)spillMarket(j,base);
    uint32_t detached=cut.full&~state.removed;
    const bool direct=!quiet&&q>.32f*size&&s.kind!=K::Workshop&&s.kind!=K::Arch;
    const bool rigid=spec.material==Break::Timber||spec.material==Break::Steel;
    const bool local=direct&&q<=5.34f&&s.base.y<=quay&&
        (rigid||spec.material==Break::Stone||spec.material==Break::Clay);
    const bool wall=direct&&s.base.y<=quay&&s.large()&&rubble.size()<masonry::limit;
    V localPoint=finish&&!local&&!wall?O:pt(simd_inverse(base),target);
    biteskin::Contact face;
    uint32_t tooth=0;
    if(local||wall||(!finish&&direct&&rigid)){
        tooth=biteskin::touched(*scene,cut,state.removed,localPoint,(local||wall)?&face:nullptr);
        if(face.part>=0&&dotp(vec(base,face.normal),p-target)<0)face.normal=-face.normal;
    }
    if(!finish){
        // The bite can start on any side, including above. At equal range prefer the
        // nearest supporting member. Later bites advance into the remnant rather than resetting it.
        int before=std::popcount(state.removed);
        int requested=int(ceilf(.724f*cut.groups*(1.f-float(state.hp)/spec.hp)));
        int n=std::min(cut.groups-1,std::max(before+1,requested));
        // Keep the damage budget. A direct hit starts on the actual face,
        // then travels through the adjacent stock rather than the whole box.
        biteskin::SplitOrder order;
        if(before<n&&tooth){
            state.removed|=tooth;
            ++before;
            if(before<n&&local)order.measure(*scene,cut,state.removed,face,
                q/std::max(.001f,s.scale),spec.material==Break::Timber);
        }
        while(before<n){
            float best=1.e28f;uint32_t bit=0;
            for(int i=0;i<cut.groups;i++){
                auto& cell=cut.fragments[i];if(cell.bit&state.removed)continue;
                if(order.active){
                    float score=order.cost[i];
                    if(score<best){best=score;bit=cell.bit;}
                    continue;
                }
                V delta=pt(base,cell.pivot)-target;
                V nearest=simd_clamp(localPoint,cell.bounds.l,cell.bounds.h);
                float onSurface=len(localPoint-nearest)*s.scale;
                float score=onSurface+.144f*len(delta)-.047f*cell.radius*s.scale+std::max(.0f,delta.z)*.051f;
                if(score<best){best=score;bit=cell.bit;}
            }
            if(!bit)break;
            ++before;state.removed|=bit;
        }
        detached&=state.removed;
        if(!detached)return;
        ++damageRevision;
        state.rest=loadBearing(j);
        float drop=std::max(.0f,state.was.z-state.rest.z)*s.scale;
        state.settle=clamp(sqrtf(.43f*drop/(1.f+q*.137f))+.127f,.18f,.763f);
    }
    float total=s.kind==K::Arch?1.49f:s.kind==K::Workshop?1.22f:finish?.57f+.43f*smooth(1.9f,13,q):.39f+.28f*smooth(.53f,6,q);
    V towards=unit(xy(mouth()-target));
    if(finish)state.removed=cut.full;
    uint32_t physical=local&&chips.size()<128&&s.kind!=K::Pinwheel&&s.kind!=K::Fan?
        fracture::tracked(*scene,cut,detached,face):0;
    // The frame and roof need to remain available to undermine() on the
    // last bite. Only keep the skin that was actually between the teeth.
    if(finish&&(s.kind==K::Stand||s.kind==K::News||s.kind==K::Kiosk||
       s.kind==K::Home||s.kind==K::Roof||s.kind==K::Manor||s.kind==K::Tower))physical&=face.bit;
    fracture::Keeper keeper;
    int sequence=0;
    for(int i=0;i<cut.groups;i++){
        auto& cell=cut.fragments[i];
        if(!(cell.bit&detached))continue;
        V root=pt(base,cell.pivot),rel=root-state.pos;
        Random r{uint32_t(859261u*(j+1u)+(++sequence)*9913u+239u*state.hp)};
        if(chips.size()>623||(quiet&&chips.size()>243))break;
        // A cut cell has a single owner. The clipped mouthful and the
        // remaining skin share one rigid-body entry, never a second chip.
        if(wall&&tooth==cell.bit&&face.part>=0&&cutCorner(j,i,base,face.point,-face.normal))continue;
        auto& chip=chips.emplace_back();
        chip.initial=base;chip.site=j;chip.fragment=i;
        chip.origin=chip.pivot=root;chip.axis=unit(r.box()+v(.33,-.12,.09));
        chip.surface=spec.material;
        chip.pad=clamp(scene->meshes[cell.draw.mesh].bounds.size().z*.22f*s.scale,.001f,q*.33f);
        chip.weight=clamp(cell.radius*s.scale/q,.054,1)*(quiet?.3f:1);
        chip.duration=total*r.rnd(.76f,1.f);chip.angle=0;
        chip.age=finish?-r.rnd(.001,.071)-.098f*clamp(rel.z/q):-.001;
        chip.spin=r.rnd(.72f,2.67f)/chip.duration;
        chip.water=s.base.y>quay;
        chip.gravity=9.81f*(1+.103f*q);
        chip.speed=(unit(xy(rel))*(finish?.254f:.14f)+towards*(finish?.14f:.36f)+
            Z*r.rnd(.192f,.47f)+r.box(.18f,.18f,.15f))*q;
        if(!finish)chip.speed.z+=.37f;
        if(physical&cell.bit){
            auto h=std::make_shared<ChipHull>();
            h->struck=face.part;h->skin=face.material;
            bool first=face.bit==cell.bit;
            if(first)fracture::crease(*h,*scene,cut,face,chip.surface,q/std::max(.001f,s.scale));
            FlyingPiece body=chip;
            fracture::release(*this,body,*h,target,unit(vec(base,face.normal)),
                              unit(vec(base,face.grain)),q,first,finish);
            if(fracture::trace(*h,body,*scene,cut)){
                fracture::timeFlight(body,*h,first,relaxed);
                fracture::collectStops(*this,body,*h);
                keeper.consider(*this,body,h,first);
                chip=body;
                chip.hull=std::move(h);
            }
        }
        if(!chip.hull&&!quiet&&looseTimber(chip,q)){
            // Split left/right about the actual tooth mark, keeping the original throw.
            V side=unit(crossp(Z,p-target));
            if(len2(side)<.5f)side=across(yaw);
            float arm=clamp(dotp(root-target,side)/(.23f*q),-1.f,1.f);
            chip.speed+=side*(arm*q*(relaxed?.18f:.47f));
            chip.speed.z*=.74f;
            if(!relaxed)chip.spin*=1.54f;
        }
    }
    keeper.retain(*this);
    if(direct&&detached)crashlife::handoff(*this,j,detached,target,face.bit);
    if(finish&&s.kind==K::Pinwheel){
        // A bite and the bus horn can break the same gate in one step.
        // Every fresh cut starts at a negative age. A partial cut starts
        // only 1 ms early, so it is positive after one simulation step.
        uint32_t fresh=0;
        for(const auto& c:chips)if(c.site==j&&c.age<0)
            fresh|=cut.fragments[c.fragment].bit;
        if(fresh!=cut.full)return; // previously jammed in its saved pose

        // The fracture grid was baked with the wheel at zero phase. Carry
        // only the paper sails over to the live pose, about their own pivots.
        Draws live;
        live.reserve(2);
        scene->drawRig(live,spec.form,base,0,0,0,time,false);
        for(const auto& d:live)if(d.mesh==scene->rig[int(spec.form)].extra){
            const auto& blades=scene->pieces[d.mesh];
            for(auto& c:chips)if(c.site==j&&c.age<0){
                const auto& cell=cut.fragments[c.fragment];
                if(std::find(blades.begin(),blades.end(),cell.draw.mesh)==blades.end())continue;
                c.initial=d.transform*simd_inverse(cell.draw.transform);
                c.origin=c.pivot=pt(c.initial,cell.pivot);
            }
        }
    }
}
void Game::tickChips(float dt){
    for(auto& c:chips){
        c.age+=dt;if(c.age<0)continue;
        if(c.hull){
            if(c.hull->taken>=0)continue;
            if(c.bounced&&c.spin==0&&len2(c.speed)==0&&
               (!c.hull->obstacles||fracture::restingPoint(*this,c,fracture::turn(c.axis,c.angle)).lift>=-.0006f))continue;
        }
        V previous=c.pivot;
        float angle=c.angle;
        c.angle+=dt*c.spin;
        c.speed.z-=dt*c.gravity;
        c.pivot+=c.speed*dt;
        float impactSpeed=0;
        if(c.hull){
            impactSpeed=fracture::stopAtSides(*this,c,*c.hull,previous,angle);
            impactSpeed=std::max(impactSpeed,fracture::land(c,*c.hull));
            if(impactSpeed<=0)continue;
        }else{
            float z=ground(c.pivot.y)+c.pad;
            if(c.pivot.z>=z||c.speed.z>=0)continue;
            c.pivot.z=z;
            c.spin*=.69f;c.speed.z*=-.284f;c.speed.xy*=.748f;
        }
        if(!c.bounced&&c.weight>.122f&&c.age<c.duration*.646f&&len(xy(c.pivot-p))<size*2.1f+4){
            float pan=clamp(dotp(xy(c.pivot-p),camera.right)/std::max(size,.3f),-.86,.86);
            Sound sound=c.water?Sound::Splash:c.surface==Break::Timber?Sound::Clack:
                c.surface==Break::Steel?Sound::Metal:c.surface==Break::Stone?Sound::Crate:
                c.hull&&c.surface==Break::Clay?Sound::China:Sound::SnapDry;
            float energy=c.hull?smooth(.16f,1.61f,impactSpeed):1.f;
            if(energy>.015f)emit(sound,energy*(.09f+.25f*c.weight),clamp(1.33f-c.pad*.57f,.69f,1.51f),pan);
        }
        c.bounced=true;
    }
    std::erase_if(chips,[](const FlyingPiece& c){return c.age>c.duration;});
}
bool Game::biteChip(float reach,V& contact){
    if(chips.empty()||reach<=0)return false;
    V lips=mouth(),hit=O,goal=O;
    float best=(.58f*size+.063f)*(.58f*size+.063f);
    FlyingPiece* chosen=nullptr;
    for(auto& c:chips){
        if(!fracture::ready(c,size))continue;
        const auto& h=*c.hull;
        float range=h.radius+reach;
        if(len2(xy(c.pivot-p))>range*range||fabsf(c.pivot.z-lips.z)>h.radius+.48f*size+.025f)continue;
        auto surface=fracture::restingPoint(*this,c,fracture::turn(c.axis,c.angle));
        if(fabsf(surface.lift)>.0018f)continue;
        fracture::Targets candidates(size,best);
        fracture::contactFaces(*this,c,reach,lips,candidates);
        int budget=24576;
        for(int i=0;i<candidates.count;i++){
            auto next=candidates.list[i];
            V end=O;
            if(!fracture::clearReturn(*this,c.site,lips,next.tip,end,budget))continue;
            best=next.score;chosen=&c;hit=next.tip;goal=end;
            break;
        }
    }
    if(!chosen)return false;
    // Copies of Game may share the original support and carving. Taking
    // this one must not change a paused view, a retry or any other piece.
    auto h=std::make_shared<ChipHull>(*chosen->hull);
    h->taken=chosen->age;h->caught=hit;h->goal=goal;
    h->fixedGoal=len2(goal-lips)>.000001f;
    chosen->spin=0;chosen->speed=O;
    chosen->duration=chosen->age+.212f;
    chosen->hull=std::move(h);
    contact=hit;
    return true;
}

V Game::workshopIntake(V lips)const{
    const Game& g=*this;
    // Only the acquisition beat holds the open 07 in front of the shop.
    // The gameplay mouth switches at once. Follow the visible one here.
    if(g.body!=Body::Workshop||g.prior!=Body::Coach||g.morphed<0||!g.brokenShop()||
       g.town[g.scene->shopID].eaten!=g.morphed)return lips;
    float f=(g.time-g.morphed-.353f)/.77f;
    if(f>=1.f)return lips;
    // Forward and up in body lengths. Start at the open bonnet, then
    // meet halfway between the two compressed jaws as the axles align.
    constexpr float swap=.39f;
    float fold=smooth(.045f,swap,f);
    V at=g.p+g.size*(heading(g.yaw)*mix(.448f,.358f,fold)+Z*mix(.214f,.114f,fold));
    V goal=mix(at,lips,smooth(swap,.83f,f));
    if(!g.relaxed&&f>.55f)
        goal+=(lips-g.p)*v(.051f,.051f,.069f)*sinf(pi*smooth(.55f,1.f,f));
    return goal;
}
void Game::drawChips(Shot& shot)const{
    if(chips.empty())return;
    V lips=mouth(),shopLips=workshopIntake(lips);
    int linedTree=-1,contacts=0;
    for(auto& c:chips){
        float t=clamp(c.age/c.duration);
        bool wood=looseTimber(c,scene->sites[c.site].need());
        bool taken=c.hull&&c.hull->taken>=0;
        bool held=c.hull&&c.hull->offered&&!taken;
        float take=c.hull?c.hull->pullAt/c.duration:c.water?.14f:wood?.55f:.238f;
        float u=taken?clamp((c.age-c.hull->taken)/(c.duration-c.hull->taken)):t;
        bool guarded=taken&&(c.hull->fixedGoal||c.hull->obstacles>0);
        float shrink=guarded?1-smooth(0,.932f,u):1-smooth(taken?.154f:c.hull?take:.136f,.994f,u);
        if(shrink<.014f)continue;
        if(wood&&!c.hull)shrink*=2-shrink;
        float amount=held?0.f:smooth(guarded?.113f:taken?.022f:take,.996f,u);
        M rotation=fracture::turn(c.axis,c.angle);
        V point;
        if(taken){
            const auto& h=*c.hull;
            // Lift the corner under the teeth first. The back edge follows
            // it a moment later. Never retarget a piece across a doorway.
            V arm=h.caught-c.pivot,dir=h.goal-h.caught;
            V axis=unit(crossp(arm,dir));
            float arc=sinf(pi*amount);
            // Against a wall, contract before translating. Every vertex
            // stays between itself, the contact and the clear endpoint.
            M lift=!guarded&&len2(axis)>.5f?fracture::turn(axis,(relaxed?.097f:.318f)*arc):matrix_identity_float4x4;
            rotation=lift*rotation;
            V goal=h.goal;
            if(!guarded){
                V follow=lips-goal;
                goal+=follow*(amount*std::min(1.f,.216f*size/std::max(.001f,len(follow))));
            }
            point=mix(h.caught,goal,amount)-vec(lift,arm)*shrink;
            if(!guarded)point.z+=std::min(size*.083f,h.radius*.47f)*arc;
        }else{
            V start=c.pivot;
            if(c.hull&&shrink<1.f){
                // If the player has already left, retire on the pavement.
                if(!held){
                    float range=std::max(.38f,size)+c.hull->radius*.51f;
                    amount*=1-smooth(1.06f,1.83f,len(lips-c.pivot)/range);
                    if(fracture::blocksIntake(*this,*c.hull,c.pivot,lips))amount=0;
                }
                if(c.bounced){
                    auto contact=fracture::restingPoint(*this,c,rotation);
                    start+=contact.arm*(1.f-shrink);
                }
            }
            point=mix(start,c.site==scene->shopID?shopLips:lips,amount);
            point.z+=std::min(size,23.f)*.116f*sinf(amount*pi);
        }
        const auto& pattern=cutPattern(c.site).fragments;
        const bool rail=scene->sites[c.site].kind==K::Fence;
        if(c.hull&&shrink<1.f){
            // Keep the turned edge on the grade even when the player has
            // already left and the intact part contracts at its landing.
            point.z+=std::max(0.f,fracture::lowest(*c.hull,point,rotation,shrink).lift);
        }
        if((rail||(!c.hull&&wood))&&t>0){
            const auto& piece=pattern[c.fragment];
            V normal=v(0,-tanf(descent(point.y)),1);
            // Project the lowest corner of the turned fragment onto the road.
            V up=vec(simd_transpose(rotation*c.initial),normal);
            float depth=.5f*dotp(simd_abs(up),piece.bounds.size())-dotp(up,piece.bounds.center()-piece.pivot);
            const float roadZ=ground(point.y);
            float lift=roadZ+depth*shrink-point.z;
            bool shaped=rail&&c.hull&&c.hull->panel==c.fragment&&c.hull->relief;
            if(shaped&&point.z<roadZ+1.14f*shrink*c.hull->radius){
                float low=1.e8f;
                for(const auto& t:c.hull->relief->points)
                    low=std::min(low,dotp(position(t),up));
                lift=roadZ+(dotp(up,piece.pivot)-low)*shrink-point.z;
            }else if(shaped)lift=0;
            else if(rail&&lift>0){
                // The low corner of a diagonal cut can be empty space between
                // posts. Only test a rail's vertices after the box reaches grade.
                const auto& draw=piece.draw;
                const auto& mesh=scene->meshes[draw.mesh];
                V local=vec(simd_transpose(draw.transform),up);
                float low=1.e8f;
                for(uint32_t i=mesh.start;i<mesh.start+mesh.count;i++)
                    low=std::min(low,dotp(position(scene->vertices[scene->indices[i]]),local));
                depth=dotp(up,piece.pivot-pt(draw.transform))-low;
                lift=roadZ+depth*shrink-point.z;
            }
            // Leave the embedded plinth alone during the release delay.
            // Its first positive age already includes a full rotation step.
            point.z+=std::max(0.f,lift)*(rail?1.f:smooth(0,.12f,t));
        }
        if(held&&contacts<2&&c.bounced&&shot.shadows.size()<Shot::maxContacts&&
           len2(point-p)<16.f*size*size&&dotp(camera.forward,point-camera.eye)>0.f){
            auto touch=fracture::lowest(*c.hull,point,rotation,shrink);
            V foot=point+touch.arm;
            float near=1-smooth(.01f,.12f,-touch.lift);
            float r=.57f*c.hull->radius*shrink*near;
            if(r>.022f){
                foot.z=fracture::bed(foot);
                shot.contact(foot,r);++contacts;
            }
        }
        M matrix=trans(point)*rotation*scale(shrink)*trans(-c.origin)*c.initial;
        if(c.serving){
            shot.carvings.push_back({c.serving,matrix,{1,1,1,2.f}});
            continue;
        }
        for(int k=c.fragment;k>=0;k=pattern[k].next){
            auto& d=pattern[k].draw;
            K kind=scene->sites[c.site].kind;
            int mesh=d.mesh;
            if(kind==K::TeaRow&&mesh+1<int(scene->meshes.size())){
                auto& skin=scene->meshes[mesh];auto& full=scene->meshes[mesh+1];
                if(full.start==skin.start&&full.count>skin.count)++mesh;
            }
            // Keep a burst of simultaneous breaks to one extra lining set.
            if(kind==K::OrangeTree&&(linedTree<0||linedTree==c.site)){
                const auto& tops=Partition::crownTops();
                auto part=std::find_if(tops.begin(),tops.end(),[&](const auto& cap){return cap.id==mesh;});
                const auto& skin=scene->meshes[mesh];
                if(part!=tops.end()&&part->start==skin.start&&part->count==skin.count){
                    linedTree=c.site;
                    shot.carvings.push_back({part->shape,matrix*d.transform,d.tint});
                    continue;
                }
            }
            V4 tint=d.tint;
            // Detached crowns, wires and roof sections can pass through the
            // lens during a turn. Keep the portions ahead of the player's jaw.
            // Keep the arch's aperture when a span detaches. Its origin is
            // still at midstream even if its outer end sweeps across the eye.
            if(kind==K::Tree||kind==K::Banyan||kind==K::Pole||kind==K::Workshop||kind==K::Arch)
                tint.w=2.25f;
            else if(kind==K::TeaRow||kind==K::OrangeTree)tint.w=2.03125f;
            else if(!c.water&&(scene->sites[c.site].large()||kind==K::Stand||kind==K::Kiosk||kind==K::News))
                tint.w=2.09375f;
            // A loose roof or stop plate can cross the lens as 07 folds.
            // Match the street cutaway, leaving the mouth end and sides solid.
            else if(!c.water&&(kind==K::Bus||kind==K::Sign||kind==K::Car||kind==K::Post||kind==K::Ice))
                tint.w=2.f;
            // The reshaped panel is already in lot space. Keep the original
            // complete face until release, and never draw both at once.
            if(c.hull&&c.hull->panel==k&&c.hull->relief&&c.age>=0)
                shot.carvings.push_back({c.hull->relief,matrix,tint});
            else shot.moving.add(mesh,matrix*d.transform,tint);
            if(c.site==scene->fanID&&size_t(k)<scene->pieces[scene->fan].size())
                shot.moving.add(scene->pieces[scene->fan][k],matrix*d.transform,d.tint);
        }
        if(c.bounced&&t<.61&&c.pad>.04f&&shot.shadows.size()<27)shot.contact(point,c.pad*1.13f*shrink);
    }
}
}
