#include "Breach.hpp"
#include "World.hpp"
#include "RoomGoods.hpp"
#include <unordered_map>
#include <utility>
namespace alley::breach {
namespace {
constexpr int maxFaces=10400;
constexpr int maxContours=1024;
constexpr int sides=6;
V pos(const Vertex& t){return v(t.p.x,t.p.y,t.p.z);}
V norm(const Vertex& t){return v(t.n.x,t.n.y,t.n.z);}
void set(Vertex& t,V p,V n){t.p={p.x,p.y,p.z};t.n={n.x,n.y,n.z};}
Vertex between(const Vertex& a,const Vertex& b,float t){
    Vertex out=a;
    V n=unit(mix(norm(a),norm(b),t));
    set(out,mix(pos(a),pos(b),t),len2(n)>.5f?n:norm(a));
    out.uv=a.uv+(b.uv-a.uv)*t;
    if(a.color!=b.color){
        int ao=int(mix(float(a.color>>24),float(b.color>>24),t)+.5f);
        out.color=(uint32_t(ao)<<24)|uint32_t(blend(a.color&0xffffff,b.color&0xffffff,t));
    }
    return out;
}
struct Face {
    Vertex t[3+sides+1]{};
    int n=0;
    void push(const Vertex& v){t[n++]=v;}
    void append(Carving& dest,bool reverse=false)const{
        if(n<3)return;
        uint32_t start=uint32_t(dest.points.size());
        for(int j=1;j<n-1;++j){
            if(len2(crossp(pos(t[j])-pos(t[0]),pos(t[j+1])-pos(t[0])))<1.e-17f)continue;
            dest.triangles.push_back(start);
            dest.triangles.push_back(start+j+int(reverse));
            dest.triangles.push_back(start+j+int(!reverse));
        }
        if(dest.triangles.empty()||dest.triangles.back()<start)return;
        for(int j=0;j<n;j++){
            auto v=t[j];
            if(reverse)set(v,pos(v),-norm(v));
            dest.bounds.add(pos(v));dest.points.push_back(v);
        }
    }
};
struct Seam {
    struct Segment{V a,b;uint32_t paint,kind;};
    V n,u,w;
    float depth;
    std::vector<Segment> edges;
    void setPlane(V dir,V anchor){
        n=unit(dir);u=unit(crossp(fabsf(n.z)<.88f?Z:X,n));w=crossp(n,u);
        depth=dotp(anchor,n);edges.reserve(64);
    }
    float side(V p)const{return dotp(p,n)-depth;}
    // Keep the two clipped surfaces on exactly the same edge. Classify
    // endpoints in canonical order even when adjacent triangles have
    // opposite winding or different UVs at the join.
    void clip(const Face& face,Face& meal,Face* wall)const{
        if(face.n<3)return;
        for(int i=0;i<face.n;++i){
            auto& a=face.t[i];auto& b=face.t[(i+1)%face.n];
            float x=side(pos(a)),y=side(pos(b));
            if(x<=0)meal.push(a);else if(wall)wall->push(a);
            if((x<=0)==(y<=0))continue;
            auto q=x<=0?between(a,b,clamp(x/(x-y))):between(b,a,clamp(y/(y-x)));
            meal.push(q);if(wall)wall->push(q);
        }
    }
    void collect(const Face& f){
        // Use the intact triangle in *every* half-space. Clipping the edge
        // of one cap by another is handled only after closing the contours.
        uint32_t material=f.t[0].params&255u;
        if(material==HandPaint||material==Canopy||material==Leaf||material==Glow||
           material==Twinkle||material==Lamp||material==KoiPoster||material==RoomPrint)return;
        V p[3]={pos(f.t[0]),pos(f.t[1]),pos(f.t[2])};
        float d[]={side(p[0]),side(p[1]),side(p[2])};
        if((d[0]<=0)==(d[1]<=0)&&(d[0]<=0)==(d[2]<=0))return;
        V ends[2];int count=0;
        for(int i=0;i<3;i++){
            int next=(i+1)%3;
            if((d[i]<=0)==(d[next]<=0))continue;
            int a=d[i]<=0?i:next,b=a==i?next:i;
            ends[count++]=mix(p[a],p[b],clamp(d[a]/(d[a]-d[b])));
        }
        if(count==2&&len2(ends[0]-ends[1])>1.e-13f)
            edges.push_back({ends[0],ends[1],f.t[0].color&0xffffffu,material});
    }
};
Mat core(uint32_t kind,int tone){
    switch(kind){
        case Timber:case Jade:case Boards:case Peeling:case Bark:case SplitFibre:
            return Mat(blend(0xe6ad66,tone,.146f),SplitFibre,.623f,.84f);
        case Roof:case Brick:case Plaster:case Paving:case SplitBrick:
            return Mat(blend(kind==Roof||kind==Brick?0xc67553:0xe5c08f,tone,.17f),SplitBrick,.862f,.93f);
        case Glass:case Glaze:case SplitGlaze:
            return Mat(blend(0xc8e6dd,tone,.29f),SplitGlaze,.321f,.31f,.24f);
        case BrightMetal:case WornSteel:case Enamel:
            return Mat(blend(0xbbbdb5,tone,.29f),WornSteel,.36f,.391f,.57f);
        default:return Mat(blend(0xdab784,tone,.255f),SplitFibre,.43f,.85f);
    }
}
struct Cutter {
    Seam seam[sides];
    int count=0,rims=0;
    bool pencil=false;
    const Mat* lining=nullptr;
    float join=.00029f;
    Carving meal,wall;
    V tooth=O;
    void plane(V normal,V anchor){seam[count++].setPlane(normal,anchor);}
    void carve(const Face& f){
        Face piece=f;
        for(int i=0;i<count;i++){
            auto& s=seam[i];
            s.collect(f);
            if(piece.n<3)continue;
            Face part,left;
            s.clip(piece,part,&left);
            left.append(wall);piece=part;
        }
        piece.append(meal);
    }
    // Independent ear clipping avoids filling the centre of an open U or
    // a window with a fan. Both sides use the same triangles in reverse.
    void cap(int index,V a,V b,V c,const Mat& face){
        auto& s=seam[index];
        Face poly;
        for(V p:{a,b,c}){
            Vertex t{};set(t,p,s.n);
            t.params=face.packed();t.color=0xf0000000u|uint32_t(face.col);
            t.uv=uv(dotp(p-tooth,s.u),dotp(p-tooth,s.w))/face.tile;
            if(pencil){
                t.params=Mat(0xffdfa5,SplitFibre,.015f,.83f).edge(1).packed();
                t.color=0xf4ffdfa5u;t.uv=uv(p.y,p.z-.0078f)/.0074f;
            }
            poly.push(t);
        }
        for(int k=0;k<count&&poly.n>=3;k++)if(k!=index){
            Face rest;seam[k].clip(poly,rest,nullptr);
            poly=rest;
        }
        if(poly.n<3)return;
        auto before=meal.triangles.size();
        poly.append(meal);poly.append(wall,true);
        if(meal.triangles.size()>before)++rims;
    }
    void tessellate(int index,std::vector<V>& path,Mat mat){
        if(path.size()<3||path.size()>128)return;
        V normal=seam[index].n;
        auto turn=[&](V a,V b,V c){return dotp(crossp(b-a,c-a),normal);};
        // Remove UV-quad diagonals without deleting bevels or end grain.
        for(int k=0;k<int(path.size())&&path.size()>3;){
            V a=path[(k+path.size()-1)%path.size()],b=path[k],c=path[(k+1)%path.size()];
            if(fabsf(turn(a,b,c))<.19f*join*len(a-c)&&dotp(b-a,b-c)<.0000001f){
                path.erase(path.begin()+k);
                if(k)--k;
            }else ++k;
        }
        float area=0;
        for(size_t k=1;k+1<path.size();k++)area+=turn(path.front(),path[k],path[k+1]);
        if(fabsf(area)<join*join)return;
        if(area<0)std::reverse(path.begin(),path.end());
        while(path.size()>=3){
            int count=int(path.size()),pick=-1;
            for(int i=0;i<count;i++){
                int j=(i+1)%count,k=(j+1)%count;
                V a=path[i],b=path[j],c=path[k];
                if(turn(a,b,c)<1.e-10f)continue;
                bool valid=true;
                for(int l=0;l<count;l++){
                    if(l==i||l==j||l==k)continue;
                    V p=path[l];
                    if(turn(a,b,p)>-1.e-9f&&turn(b,c,p)>-1.e-9f&&turn(c,a,p)>-1.e-9f){valid=false;break;}
                }
                if(valid){pick=j;cap(index,a,b,c,mat);break;}
            }
            if(pick<0)break;
            path.erase(path.begin()+pick);
        }
    }
    void seal(int planeID){
        auto& plane=seam[planeID];
        if(plane.edges.size()<3)return;
        struct Node {V p;int to[2]={-1,-1},count=0,next=-1;bool used=false;};
        std::vector<Node> nodes;
        nodes.reserve(plane.edges.size());
        std::unordered_map<uint64_t,int> chart;
        chart.reserve(plane.edges.size());
        auto key=[](int x,int y){return (uint64_t(uint32_t(x))<<32)|uint32_t(y);};
        auto find=[&](V p){
            int x=int(floorf(dotp(p-tooth,plane.u)/join)),y=int(floorf(dotp(p-tooth,plane.w)/join));
            for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++){
                auto item=chart.find(key(x+a,y+b));
                if(item==chart.end())continue;
                for(int i=item->second;i>=0;i=nodes[i].next)
                    if(len2(nodes[i].p-p)<join*join)return i;
            }
            auto it=chart.emplace(key(x,y),-1).first;
            int k=int(nodes.size());nodes.push_back({p});
            nodes[k].next=it->second;it->second=k;
            return k;
        };
        std::vector<int> material;
        for(int s=0;s<int(plane.edges.size());s++){
            auto& line=plane.edges[s];
            int a=find(line.a),b=find(line.b);
            material.resize(nodes.size());
            if(a==b||nodes[a].count==2||nodes[b].count==2||nodes[a].to[0]==b)continue;
            nodes[a].to[nodes[a].count++]=b;
            nodes[b].to[nodes[b].count++]=a;
            material[a]=s;material[b]=s;
        }
        // Baked end caps are inset by a fraction of a millimetre. Bridge
        // that gap only between unmatched ends. Never close printed cards.
        for(int i=0;i<int(nodes.size());i++)if(nodes[i].count==1){
            int next=-1;float best=27.f*join*join;
            for(int j=i+1;j<int(nodes.size());j++){
                if(nodes[j].count!=1||nodes[i].to[0]==j)continue;
                float gap=len2(nodes[i].p-nodes[j].p);
                if(gap<best){next=j;best=gap;}
            }
            if(next>=0){
                nodes[i].to[nodes[i].count++]=next;
                nodes[next].to[nodes[next].count++]=i;
            }
        }
        std::vector<V> path;
        for(int seed=0;seed<int(nodes.size());seed++){
            if(nodes[seed].used||nodes[seed].count!=2)continue;
            path.clear();
            int i=seed,prev=-1,longest=material[seed];float length=0;
            while(!nodes[i].used&&nodes[i].count==2){
                auto& node=nodes[i];
                node.used=true;path.push_back(node.p);
                auto& edge=plane.edges[material[i]];
                float d=len2(edge.a-edge.b);
                if(d>length){length=d;longest=material[i];}
                int to=node.to[int(node.to[0]==prev)];prev=i;i=to;
            }
            if(i!=seed||path.size()<3)continue;
            auto& sample=plane.edges[longest];
            tessellate(planeID,path,lining?*lining:core(sample.kind,int(sample.paint)));
        }
    }
    Parts run(const Scene& s,const CutPattern& grid,int slot,const Carving* custom,V direction,
              const M* toRoad=nullptr){
        auto& cell=grid.fragments[slot];
        size_t amount=0;Bounds span=custom?custom->bounds:cell.bounds;
        if(custom)amount=custom->triangles.size();
        else for(int k=slot;k>=0;k=grid.fragments[k].next){
            auto& f=grid.fragments[k];auto& mesh=s.meshes[f.draw.mesh];
            if(mesh.film||mesh.cutout)return {};
            amount+=mesh.count;span.add(f.bounds.l);span.add(f.bounds.h);
        }
        if(amount>3*maxFaces||amount<12)return {};
        join=clamp(.000064f*len(span.size()),.000078f,.00066f);
        meal.points.reserve(amount/2);meal.triangles.reserve(amount/2);
        wall.points.reserve(amount);wall.triangles.reserve(amount);
        if(custom){
            for(size_t k=0;k+2<amount;k+=3){
                Face f;
                for(int j=0;j<3;j++)f.push(custom->points[custom->triangles[k+j]]);
                carve(f);
            }
        }else for(int k=slot;k>=0;k=grid.fragments[k].next){
            auto& part=grid.fragments[k].draw;auto& mesh=s.meshes[part.mesh];
            M n=simd_transpose(simd_inverse(part.transform));
            bool tint=len2(part.tint.xyz-v(1,1,1))>.000001f;
            for(unsigned k=mesh.start;k<mesh.start+mesh.count;k+=3){
                Face f;
                for(int j=0;j<3;j++){
                    auto t=s.vertices[s.indices[k+j]];
                    set(t,pt(part.transform,pos(t)),unit(vec(n,norm(t))));
                    if(tint)t.color=(t.color&0xff000000u)|rgb(color(t.color)*part.tint.xyz);
                    f.push(t);
                }
                carve(f);
            }
        }
        if(meal.triangles.size()<9||wall.triangles.size()<9)return {};
        for(int i=0;i<count;i++){
            if(seam[i].edges.size()>maxContours)return {};
            seal(i);
        }
        if(toRoad){
            // A masonry strip can end at the slab's other cut. Only the
            // free portion needs a new coordinate system: its bottom is
            // now exactly parallel to the support face of its collider.
            if(wall.points.empty()||(!rims&&!seam[0].edges.empty()))return {};
            wall.bounds={};
            for(auto& t:wall.points){
                V q=pt(*toRoad,pos(t));
                set(t,q,vec(*toRoad,norm(t)));
                wall.bounds.add(q);
            }
            return {nullptr,std::make_shared<Carving>(std::move(wall)),tooth,direction,rims};
        }
        float limit=.052f*len(span.size());
        if(!rims||len(meal.bounds.size())<limit||len(wall.bounds.size())<limit)return {};
        return {std::make_shared<Carving>(std::move(meal)),
                std::make_shared<Carving>(std::move(wall)),tooth,direction,rims};
    }
};
}
Parts grip(const Scene& scene,const CutPattern& grid,int slot,V tooth,V inward,float diameter,
           const CarvingPtr& stock,const Mat* lining){
    if(slot<0||slot>=grid.groups||diameter<.001f||len2(inward)<.5f)return {};
    Cutter c;c.tooth=tooth;c.lining=lining;
    V in=unit(inward),right=unit(crossp(in,fabsf(in.z)<.91f?Z:Y));
    V up=unit(crossp(right,in));
    const auto& bounds=stock?stock->bounds:grid.fragments[slot].bounds;
    V span=bounds.size();
    float width=std::min(diameter*.171f,.336f*len(span));
    // Six facets: incisors, asymmetric canines and a broader lower jaw.
    // Offset further into the cell as the jaw grows. Side hits keep the
    // nearest edge missing rather than mirroring about the cell centre.
    if(width<.034f)return {};
    float turn=clamp(dotp(bounds.center()-tooth,right)/width,-1.f,1.f);
    V base=tooth+right*(turn*width*.074f);
    c.plane( up+right*.117f+in*.391f,base+up*(width*.827f));
    c.plane(-up-right*.054f+in*.285f,base-up*(width*.714f));
    for(float s:{-1.f,1.f}){
        V hand=right*s;
        c.plane(hand+up*(.53f+.043f*s)+in*.522f,base+hand*(width*(1.045f-.056f*s)));
        c.plane(hand-up*(.77f-.087f*s)+in*.396f,base+hand*(width*(1.096f+.047f*s)));
    }
    return c.run(scene,grid,slot,stock.get(),in);
}
Parts cleave(const Scene& scene,const CutPattern& grid,int slot,const CarvingPtr& stock,
             V point,V axis){
    if(slot<0||slot>=grid.groups||!stock||len2(axis)<.1f)return {};
    Cutter c;c.tooth=point;c.plane(axis,point);
    return c.run(scene,grid,slot,stock.get(),unit(axis));
}
CarvingPtr foundation(const Scene& scene,const CutPattern& grid,int slot,const CarvingPtr& shape,
                      V plane,V up,M toRoad){
    if(slot<0||slot>=grid.groups||len2(up)<.5f)return {};
    Cutter c;c.tooth=plane;c.plane(up,plane);
    return c.run(scene,grid,slot,shape.get(),up,&toRoad).rest;
}
Parts snap(const Scene& scene,int mesh,V tooth,V normal,V planePoint,bool pencil){
    if(mesh<0||mesh>=int(scene.meshes.size())||len2(normal)<.1f)return {};
    Cutter c;c.tooth=tooth;c.pencil=pencil;
    c.plane(normal,planePoint);
    const auto& b=scene.meshes[mesh].bounds;
    CutPattern grid;
    grid.fragments.push_back({{mesh,matrix_identity_float4x4,{1,1,1,1}},b.center(),.5f*len(b.size()),1,-1,b});
    grid.groups=grid.full=1;
    return c.run(scene,grid,0,nullptr,unit(normal));
}
Parts impact(const Scene& scene,const CutPattern& grid,int slot,CarvingPtr shape,V corner,V axis){
    if(slot<0||slot>=grid.groups||len2(axis)<.1f)return {};
    Cutter c;c.tooth=corner;
    auto& bounds=shape?shape->bounds:grid.fragments[slot].bounds;
    V n=unit(axis);V mid=bounds.center();
    if(dotp(mid-corner,n)<0)n=-n;
    float radius=.5f*dotp(simd_abs(n),bounds.size());
    float distance=clamp(.562f*dotp(mid-corner,n),.175f*radius,.562f*radius);
    c.plane(n,mid-n*distance);
    return c.run(scene,grid,slot,shape.get(),n);
}
Fittings loosen(const Scene& scene,int house,const CutPattern& grid,int slot,
                const CarvingPtr& stock,V nearPoint,bool takePane,bool takeFixture){
    if(slot<0||slot>=grid.groups||(!takePane&&!takeFixture))return {};
    const Mesh* lining=nullptr;
    for(size_t i=0;i<scene.openHouse.size();++i)
        if(house==scene.districtHome[i][0]){lining=&scene.openHouse[i].rooms;break;}
    if(!lining||!lining->count)return {};
    // Only intact sets come loose. A seam through a cupboard must never
    // leave a floating end cap, nor create a duplicate of its far half.
    // Compare exterior area to that exact model, after any previous cuts.
    struct Group {
        float area=0,whole=0,front=0;
        V normal=O;
        Bounds box;
        size_t indices=0;
    };
    std::array<Group,roomgoods::end> group{};
    auto label=[](const Vertex& a){return int(a.params>>24);};
    size_t count=stock?stock->triangles.size():0;
    if(!stock)for(int i=slot;i>=0;i=grid.fragments[i].next){
        auto& m=scene.meshes[grid.fragments[i].draw.mesh];
        if(m.film||m.cutout)return {};
        count+=m.count;
    }
    if(count>3*maxFaces||count<36)return {};
    // A tagged object never straddles material IDs at a triangle corner.
    // On the first pass leave all the untagged masonry in the source mesh.
    auto walk=[&](bool taggedOnly,auto&& offer){
        auto read=[&](const auto& vertices,const uint32_t* indices,size_t length,const Draw* part){
            const M model=part?part->transform:matrix_identity_float4x4;
            const M normal=part?simd_transpose(simd_inverse(model)):matrix_identity_float4x4;
            const bool tint=part&&len2(part->tint.xyz-v(1,1,1))>.000001f;
            for(size_t k=0;k+2<length;k+=3){
                int tag=label(vertices[indices[k]]);
                if(tag<roomgoods::furniture||tag>=roomgoods::end||
                   (tag>=roomgoods::windowPane?!takePane:!takeFixture))tag=0;
                if(taggedOnly&&!tag)continue;
                Vertex tri[3];
                for(int j=0;j<3;++j){
                    auto& t=tri[j];t=vertices[indices[k+j]];
                    if(part){
                        set(t,pt(model,pos(t)),unit(vec(normal,norm(t))));
                        if(tint)t.color=(t.color&0xff000000u)|rgb(color(t.color)*part->tint.xyz);
                    }
                }
                offer(tag,tri);
            }
        };
        if(stock)read(stock->points,stock->triangles.data(),count,nullptr);
        else for(int i=slot;i>=0;i=grid.fragments[i].next){
            auto& draw=grid.fragments[i].draw;
            auto& mesh=scene.meshes[draw.mesh];
            read(scene.vertices,scene.indices.data()+mesh.start,mesh.count,&draw);
        }
    };
    bool any=false;
    walk(true,[&](int tag,const Vertex* tri){
        auto& g=group[tag];
        V a=pos(tri[0]),b=pos(tri[1]),c=pos(tri[2]);
        g.box.add(a);g.box.add(b);g.box.add(c);
        float area=len(crossp(b-a,c-a));
        if(area>g.front){g.front=area;g.normal=norm(tri[0]);}
        g.area+=area;g.indices+=3;any=true;
    });
    if(!any)return {};
    for(size_t i=lining->start;i+2<lining->start+lining->count;i+=3){
        auto& a=scene.vertices[scene.indices[i]];
        int tag=label(a);
        if(tag<roomgoods::furniture||tag>=roomgoods::end||!group[tag].indices)continue;
        V ab=pos(scene.vertices[scene.indices[i+1]])-pos(a);
        V ac=pos(scene.vertices[scene.indices[i+2]])-pos(a);
        group[tag].whole+=len(crossp(ab,ac));
    }
    int picked[2]={0,0};
    float best[2]={1.e10f,1.e10f};
    for(int tag=roomgoods::furniture;tag<roomgoods::end;++tag){
        auto& g=group[tag];
        if(!g.indices||g.whole<.01f||fabsf(g.area-g.whole)>g.whole*.00024f)continue;
        int pane=int(tag>=roomgoods::windowPane);
        if(pane&&g.indices!=36)continue;
        float d=len2(g.box.center()-nearPoint);
        if(d<best[pane]){picked[pane]=tag;best[pane]=d;}
    }
    if(!picked[0]&&!picked[1])return {};
    size_t remain=count-group[picked[0]].indices-group[picked[1]].indices;
    if(remain<36)return {};
    Carving body[3];
    auto reserve=[&](int i,size_t size){
        body[i].triangles.reserve(size);
        body[i].points.reserve(size);
    };
    reserve(0,remain);
    for(int i=0;i<2;++i)reserve(i+1,group[picked[i]].indices);
    walk(false,[&](int tag,const Vertex* tri){
        auto& dest=body[!tag?0:tag==picked[0]?1:tag==picked[1]?2:0];
        for(int j=0;j<3;++j){
            dest.bounds.add(pos(tri[j]));
            dest.triangles.push_back(uint32_t(dest.points.size()));
            dest.points.push_back(tri[j]);
        }
    });
    Fittings result;
    result.frame=std::make_shared<Carving>(std::move(body[0]));
    if(picked[0])result.fixture=std::make_shared<Carving>(std::move(body[1]));
    if(picked[1]){
        result.pane=std::make_shared<Carving>(std::move(body[2]));
        auto& g=group[picked[1]];
        result.normal=dotp(g.normal,g.box.center())<0?-g.normal:g.normal;
    }
    return result;
}
}
