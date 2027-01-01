// Bake short, cosine-weighted visibility rays per rigid assembly. Long range
// shadows and surfaces meeting after the player bites are handled in Metal.
// Build with 'make crevices'. No Metal device, player profile or display.
#include "../Game/World.hpp"
#include "../MacPlayer/Crevices.hpp"
#include <chrono>
#include <fstream>
#include <numeric>
#include <memory>
using namespace alley;
namespace {
constexpr int count=96;
using Clock=std::chrono::steady_clock;
V unpack(Vertex::Compact p){return v(p.x,p.y,p.z);}
bool absorb(uint32_t kind){
    switch(kind&255u){
        case Leaf:case Lamp:case Twinkle:case Glow:case Water:case Wake:case Kinescope:
        case Canopy:case Landscape:case CanopyLinen:case Glass:case Stencil:case ScreenPrint:
            return false;
        default:return true;
    }
}
bool receive(uint32_t kind){
    // The alpha on these surfaces describes a seam, tooth or pulp layer.
    if(!absorb(kind)||kind==0xba04u||kind==0xaa04u||kind==0xa96705u)return false;
    switch(kind&255u){
        case Skin:case Boards:case SplitBrick:case SplitGlaze:case SplitFibre:
        case Glaze:case HandPaint:case KoiPoster:case RoomPrint:case Weave:return false;
        default:return true;
    }
}
struct Face {
    V a,u,v,centre;
    Face(V p,V q,V r):a(p),u(q-p),v(r-p),centre((p+q+r)/3){}
    void hit(V origin,V dir,float bias,float& limit)const{
        V e=crossp(dir,v);
        float det=dotp(e,u);
        if(fabsf(det)<1.e-13f)return;
        float inv=1.f/det;
        V from=origin-a;
        float l=dotp(from,e)*inv;
        if(l<0||l>1)return;
        V h=crossp(from,u);
        float w=dotp(dir,h)*inv;
        if(w<0||w+l>1)return;
        float z=dotp(v,h)*inv;
        if(z>bias&&z<limit)limit=z;
    }
};
struct Tree {
    struct Node {
        Bounds box;
        int right=0,start=0,n=0,axis=0;
    };
    std::vector<Face> faces;
    std::vector<Node> nodes;
    int build(int first,int last){
        int here=int(nodes.size());
        nodes.emplace_back();
        Bounds centres;
        for(int j=first;j<last;j++){
            const auto& t=faces[j];centres.add(t.centre);
            auto& b=nodes[here].box;b.add(t.a);b.add(t.a+t.u);b.add(t.a+t.v);
        }
        if(last-first<=6){
            nodes[here].start=first;nodes[here].n=last-first;
        }else{
            V size=centres.size();int axis=size.x>size.y?0:1;if(size.z>size[axis])axis=2;
            auto less=[axis](const Face& a,const Face& b){return a.centre[axis]<b.centre[axis];};
            int mid=(first+last)/2;
            std::nth_element(faces.begin()+first,faces.begin()+mid,faces.begin()+last,less);
            nodes[here].axis=axis;
            build(first,mid);int next=build(mid,last);nodes[here].right=next;
        }
        return here;
    }
    float nearest(V o,V d,float bias,float bound)const{
        V inv;
        for(int j=0;j<3;j++)inv[j]=fabsf(d[j])<1.e-10f?copysignf(1.e10f,d[j]):1.f/d[j];
        int stack[48]={},n=1;
        while(n>0){
            int i=stack[--n];
            const auto& b=nodes[i];
            V low=(b.box.l-o)*inv,high=(b.box.h-o)*inv;
            float enter=simd_reduce_max(simd_min(low,high));
            float leave=simd_reduce_min(simd_max(low,high));
            if(leave<=bias||enter>=bound||leave<enter)continue;
            if(b.n){
                for(int j=b.start;j<b.start+b.n;j++)faces[j].hit(o,d,bias,bound);
            }else{
                // Median split caps depth at 32 for the 32-bit index format.
                bool forward=d[b.axis]>0.f;
                stack[n++]=forward?b.right:i+1;
                stack[n++]=forward?i+1:b.right;
            }
        }
        return bound;
    }
};
struct Baker {
    const Scene& s;
    std::vector<uint8_t> map,visited;
    std::vector<float> longest;
    std::vector<uint32_t> indices;
    std::array<V,count> samples;
    Tree tree;
    size_t rays=0,meshes=0,receivers=0;
    explicit Baker(const Scene& scene):s(scene),map(s.vertices.size(),255),
        visited(map.size()),longest(map.size()){
        for(int i=0;i<count;i++){
            float a=2.39996323f*i,r2=(i+.5f)/count;
            samples[i]=v(sqrtf(r2)*cosf(a),sqrtf(r2)*sinf(a),sqrtf(1.f-r2));
        }
    }
    void bake(const Mesh& m){
        if(m.cutout||m.count<96)return;
        float span=simd_reduce_max(m.bounds.size());
        if(span>53.f||span<.016f)return;
        auto& faces=tree.faces;
        indices.clear();faces.clear();tree.nodes.clear();
        for(unsigned k=m.start;k<m.start+m.count;k+=3){
            uint32_t a=s.indices[k],b=s.indices[k+1],c=s.indices[k+2];
            auto kind=s.vertices[a].params;
            if(!absorb(kind))continue;
            V p=unpack(s.vertices[a].p),q=unpack(s.vertices[b].p),r=unpack(s.vertices[c].p);
            if(len2(crossp(q-p,r-p))<1.e-21f)continue;
            faces.emplace_back(p,q,r);
            if(!receive(kind))continue;
            float big=std::max(len2(q-p),std::max(len2(r-p),len2(q-r)));
            for(uint32_t i:{a,b,c}){
                if(visited[i]==2)continue;
                if(!visited[i]){
                    indices.push_back(i);
                    visited[i]=1;
                }
                longest[i]=std::max(longest[i],big);
            }
        }
        if(indices.empty())return;
        tree.build(0,int(faces.size()));
        meshes++;
        // Avoid pulling an entire broad wall down to the value in its
        // corners. Large panels already have separate per-pixel shading.
        float reach=std::min(.61f,span*(span<.7f?.128f:.091f));
        float bias=std::max(.000027f,reach*.00465f);
        for(uint32_t i:indices){
            visited[i]=2;
            float edge=sqrtf(longest[i])/reach;
            float affect=1.f-smooth(.7f,4.f,edge);
            if(affect<.007f)continue;
            auto& a=s.vertices[i];
            V N=unit(unpack(a.n));if(len2(N)<.8f)continue;
            V origin=unpack(a.p)+N*bias;
            V T=unit(crossp(fabsf(N.z)>.93f?X:Z,N)),B=crossp(N,T);
            float cover=0.f;
            for(auto sample:samples){
                V dir=T*sample.x+B*sample.y+N*sample.z;
                float t=tree.nearest(origin,dir,bias*.36f,reach);
                float contact=clamp(1.f-t/reach);
                cover+=contact*(.52f+.48f*contact);
            }
            rays+=count;receivers++;
            float dark=clamp((cover/count-.016f)*.868f,0.f,.642f);
            // Existing painted contact stays visible in deep shade.
            float painted=mix(.41f,1.f,smooth(.49f,.991f,float(a.color>>24)/255.f));
            map[i]=uint8_t(255.f*(1.f-dark*painted*affect)+.5f);
        }
    }
    void run(){
        std::vector<int> order(s.meshes.size());std::iota(order.begin(),order.end(),0);
        std::stable_sort(order.begin(),order.end(),[&](int a,int b){
            return s.meshes[a].count>s.meshes[b].count;
        });
        // For shared index ranges, trace from the intact assembly once.
        size_t next=150000;auto start=Clock::now();
        for(int i:order){
            bake(s.meshes[i]);
            if(receivers>next){
                printf("%zu vertices in %.2f s\n",receivers,std::chrono::duration<double>(Clock::now()-start).count());
                fflush(stdout);next=receivers+300000;
            }
        }
    }
};
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    auto s=std::make_unique<Scene>();s->build();
    Baker b(*s);b.run();
    auto header=crevices::describe(*s,b.map);
    std::ofstream file(argv[1],std::ios::binary|std::ios::trunc);
    file.write(reinterpret_cast<const char*>(&header),sizeof(header));
    file.write(reinterpret_cast<const char*>(b.map.data()),b.map.size());
    file.close();
    const size_t touched=std::count_if(b.map.begin(),b.map.end(),[](uint8_t x){return x<255;});
    printf("%zu assemblies, %zu rays, %zu receivers, %zu shaded\n",b.meshes,b.rays,b.receivers,touched);
    return file&&touched>0?0:1;
}

