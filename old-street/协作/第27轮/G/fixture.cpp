// Compile the exact original and edited builder bodies, then call only the
// original mesh cutter. Do not construct a Game or an entire scene.
#include "slicer.inc"
#include <cstdio>
#include <cstring>
#include <algorithm>
namespace alley {
#include "bolts.inc"
struct Fixture:Scene{
    void original(){
        #include "original.inc"
    }
    void edited(){
        #include "edited.inc"
    }
};
struct Result{
    Bounds bounds[4];
    int order[4]={0,1,2,3};
    float radius[4];
};
void show(V p){fprintf(stderr,"(%+.7f,%+.7f,%+.7f)",p.x,p.y,p.z);}
#include "sample.inc"
Result test(bool candidate){
    Fixture s{};
    constexpr int id=97;
    s.meshes.resize(id-1);
    s.sites.resize(50);
    if(candidate)s.edited();else s.original();
    auto& site=s.sites[51];
    auto &group=s.groups[site.group];
    assert(site.kind==K::Sign&&group.size()==1&&group[0].mesh==id);
    assert(s.sites.size()==53&&s.meshes.size()==99&&s.r.state==120038);
    auto& a=s.meshes[id];V base=site.base;
    auto first=s.indices[a.start],last=s.indices[s.meshes[id+1].start];
    fprintf(stderr,"%s sign site 51 mesh %d, %u verts %u triangles, random %u\n",candidate?"candidate":"reference",id,last-first,a.count/3,s.r.state);
    fprintf(stderr,"  intact bounds ");show(a.bounds.l-base);show(a.bounds.h-base);fputc('\n',stderr);
    auto asFloat=[](float f){return double(f);};
    for(unsigned i=a.start;i<a.start+a.count;i+=3){
        const auto &t=s.vertices[s.indices[i]];
        printf("%d %d %u %u",int(candidate),int((i-a.start)/3),t.params&255,t.color&0xffffff);
        for(int j=0;j<3;++j){
            V p=position(s.vertices[s.indices[i+j]])-base;
            printf(" %.9g %.9g %.9g",asFloat(p.x),asFloat(p.y),asFloat(p.z));
        }
        puts("");
    }
    s.pieces.resize(s.meshes.size());
    auto h=a.bounds.size();
    assert(h.x>.39f&&h.y<.39f*1.33f&&h.z>.39f);
    Partition cut{s,{},{2,1,2},{},{}};
    const auto nv=s.vertices.size(),ni=s.indices.size();
    cut.make(id);
    fprintf(stderr,"  cut storage +%zu vertices +%zu indices (%zu bytes)\n",s.vertices.size()-nv,s.indices.size()-ni,
            (s.vertices.size()-nv)*sizeof(Vertex)+(s.indices.size()-ni)*sizeof(uint32_t));
    assert(s.pieces[id].size()==4);
    if(!candidate)for(int j:{0,2}){
        fprintf(stderr,"  cut %d normal ",j);show(cut.normals[j]);
        fprintf(stderr," location %.8f\n",cut.levels[j][0]-dotp(cut.normals[j],base));
    }
    Result r;
    for(int i=0;i<4;i++){
        auto &piece=s.meshes[s.pieces[id][i]];
        if(candidate){
            // For each clipped painted face, test that its centroid still has
            // its own backing in this slot if all the other slots are gone.
            auto at=[&](unsigned n)->const Vertex&{return s.vertices[s.indices[n]];};
            int painted=0,backed=0;
            for(unsigned t=piece.start;t<piece.start+piece.count;t+=3){
                unsigned rgb=at(t).color&0xffffff;
                if(rgb!=0xffefb7&&rgb!=0x17433d)continue;
                auto p=(position(at(t))+position(at(t+1))+position(at(t+2)))/3.f;
                ++painted;
                for(unsigned u=piece.start;u<piece.start+piece.count;u+=3){
                    if((at(u).color&0xffffff)!=(rgb==0xffefb7?0x982e1eu:0xe1c997u))continue;
                    V a=position(at(u))-p,b=position(at(u+1))-p,c=position(at(u+2))-p;
                    if(a.y<.0004f||a.y>.003f||fabsf(a.y-b.y)+fabsf(a.y-c.y)>.00004f)continue;
                    auto det=[](V v,V w){return v.x*w.z-w.x*v.z;};
                    if(det(b-a,c-a)<0)std::swap(b,c);
                    if(det(b-a,c-a)>1e-9f&&std::min({det(a,b),det(b,c),det(c,a)})>=-1.e-8f){
                        ++backed;break;
                    }
                }
            }
            fprintf(stderr,"  backed print centroids in cell %d: %d/%d\n",i,backed,painted);
            assert(painted==backed&&painted>0);
        }
        auto &b=piece.bounds;
        r.bounds[i]=b;
        V size=b.size();
        r.radius[i]=(size.x+size.y+size.z)*.16667f;
        fprintf(stderr,"  bin %d, %d faces, radius %.9f ",i,piece.count/3,r.radius[i]);
        show(b.l-base);show(b.h-base);fputc('\n',stderr);
    }
    std::stable_sort(r.order,r.order+4,[&](int i,int j){return r.radius[i]>r.radius[j];});
    fputs("  sorted local cells:",stderr);
    for(int i:r.order)fprintf(stderr," %d",i);
    fputs("\n  centres:",stderr);
    for(int i:r.order){V p=r.bounds[i].center()-base;fprintf(stderr," %+.2f/%+.2f/%+.2f",p.x,p.y,p.z); }
    fputc('\n',stderr);
    inspect(s,r,base,id,candidate);
    return r;
}
}
int main(){
    using namespace alley;
    auto a=test(false),b=test(true);
    for(int i=0;i<4;i++){
        auto x=a.bounds[i],y=b.bounds[i];
        assert(a.order[i]==b.order[i]&&a.radius[i]==b.radius[i]);
        assert(simd_reduce_max(simd_abs(x.l-y.l))==0&&simd_reduce_max(simd_abs(x.h-y.h))==0);
        fprintf(stderr,"slot %d old/new cell %d/%d, bin %d max change %.9g m\n",i,a.order[i],b.order[i],i,
            std::max(simd_reduce_max(simd_abs(x.l-y.l)),simd_reduce_max(simd_abs(x.h-y.h))));
    }
}
