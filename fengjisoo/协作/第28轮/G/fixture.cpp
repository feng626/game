// Only build the house library and cut the brick house, never start a Game.
#include "slicer.inc"
#include <cstdio>
#include <cstring>
#include <algorithm>
namespace alley {
#include "roof.inc"
#include "lantern.inc"
#include "palette.inc"
// The nearby props give a conservative line-of-sight check, independent
// of camera rasterisation. Only use vertices from the original sources.
struct Occluders:Builder{
    void trunk(float h,int seed){
        const V p=O;
        constexpr bool detail=true;
        #include "trunk.inc"
    }
    void umbrella(bool detail){
        #include "parasol.inc"
    }
    void emit(){
        model([&]{trunk(9.f,86);});
        model([&]{umbrella(true);});
        model([&]{trunk(5.71f,81);});
        for(int id=0;id<3;id++){
            const auto &m=meshes[id];
            for(unsigned i=m.start;i<m.start+m.count;i+=3){
                printf("-2 %d",id);
                for(int j=0;j<3;j++){
                    V p=position(vertices[indices[i+j]]);
                    printf(" %.9g %.9g %.9g",p.x,p.y,p.z);
                }
                putchar('\n');
            }
        }
    }
};
struct Fixture:Scene{
    unsigned starts[4]{},ends[4]{};
    void original(){
        #include "original.inc"
    }
    void edited(){
        #include "edited.inc"
    }
};
constexpr const char* expected=
#include "centres.inc"
;
struct Report{
    Bounds bounds[18];
    float radius[18];
    int order[18];
    char centres[1024]={};
};
void show(V p){fprintf(stderr,"(%+.6f,%+.6f,%+.6f)",p.x,p.y,p.z);}
Report cut(Fixture& s,int id,bool verbose){
    const auto nv=s.vertices.size(),ni=s.indices.size(),nm=s.meshes.size();
    auto &m=s.meshes[id];
    Partition plan{s,{},{3,2,3},{},{}};
    if(verbose){
        fprintf(stderr,"grid mesh %d, %u triangles, bounds ",id,m.count/3);show(m.bounds.l);show(m.bounds.h);fputc('\n',stderr);
    }
    plan.make(id);
    assert(s.pieces[id].size()==18);
    if(verbose){
        fprintf(stderr,"cut vertices %zu, triangles %zu, additional bytes %zu\n",s.vertices.size()-nv,(s.indices.size()-ni)/3,(s.vertices.size()-nv)*40+(s.indices.size()-ni)*4);
        for(int k=0;k<3;k++){
            V n=plan.normals[k];
            printf("-1 %d %.9g %.9g %.9g %.9g %.9g\n",k,n.x,n.y,n.z,plan.levels[k][0],plan.levels[k][1]);
            fprintf(stderr,"cut axis %d ",k);show(plan.normals[k]);
            for(int i=0;i<plan.cuts[k]-1;i++)fprintf(stderr," %+.6f",plan.levels[k][i]);
            fputc('\n',stderr);
        }
    }
    Report r;
    for(int i=0;i<18;i++){
        auto &b=s.meshes[s.pieces[id][i]].bounds;
        r.order[i]=i;r.bounds[i]=b;
        if(verbose&&(i==10||i==3)){
            auto &piece=s.meshes[s.pieces[id][i]];
            for(unsigned j=piece.start;j<piece.start+piece.count;j++){
                auto &t=s.vertices[s.indices[j]];
                if((i==10&&t.p.x==b.l.x)||(i==3&&t.p.z==b.h.z)){
                    fprintf(stderr,"  local cell %d extreme %06x  ",i,t.color&0xffffff);show(position(t));fputc('\n',stderr);break;
                }
            }
        }
        V h=b.size();r.radius[i]=(h.x+h.y+h.z)*.16667f;
    }
    std::stable_sort(r.order,r.order+18,[&](int i,int j){return r.radius[i]>r.radius[j];});
    int used=0;
    for(int i:r.order){
        V p=r.bounds[i].center();
        used+=snprintf(r.centres+used,sizeof(r.centres)-used,"%+.2f/%+.2f/%+.2f ",p.x,p.y,p.z);
    }
    if(verbose){
        fprintf(stderr,"centres %s\n",r.centres);
        for(int i:r.order){
            fprintf(stderr,"  cell %2d radius %.7f ",i,r.radius[i]);show(r.bounds[i].l);show(r.bounds[i].h);fputc('\n',stderr);
        }
    }
    s.pieces[id].clear();s.meshes.resize(nm);s.vertices.resize(nv);s.indices.resize(ni);
    return r;
}
void search(){
    Fixture s{};
    s.original();
    assert(s.meshes.size()==24);
    auto m=s.meshes[s.districtHome[4][0]];
    s.meshes.resize(1001);s.pieces.resize(1001);
    int found=0,best=0,err=1000;
    fprintf(stderr,"reference %s\n",expected);
    for(int id=98;id<=1000;id++){
        s.meshes[id]=m;
        auto r=cut(s,id,false);
        int e=0;for(size_t k=0;k<strlen(expected);k++)e+=expected[k]!=r.centres[k];
        if(e<err){best=id;err=e;}
        if(strcmp(r.centres,expected)==0){
            fprintf(stderr,"exact match against lot 145: %d\n",id);
            cut(s,id,true);found++;
        }
    }
    fprintf(stderr,"matching mesh IDs 98..1000 = %d, closest %d diff %d\n",found,best,err);
    assert(found==1&&best==216&&err==0);
}
float diff(Bounds a,Bounds b){
    return std::max(simd_reduce_max(simd_abs(a.l-b.l)),simd_reduce_max(simd_abs(a.h-b.h)));
}
#include "sample.inc"
void check(){
    constexpr int id=216;
    Fixture a{},b{};
    for(auto s:{&a,&b}){
        s->meshes.resize(id-8);
        if(s==&a)s->original();else s->edited();
        assert(s->meshes.size()==id+16&&s->districtHome[4][0]==id&&s->districtHome[4][1]==id+1);
        assert(s->r.state==120038);
        s->pieces.resize(s->meshes.size());
        for(int j=0;j<4;j++){
            auto offset=s->meshes[id+(j>=2)].start;
            unsigned lo=s->starts[j],hi=s->ends[j];
            assert(hi>lo);
            fprintf(stderr,"side %d %s %s, triangles %d..%d (%d)\n",2+j%2,j>=2?"far":"near",s==&a?"old":"new",(lo-offset)/3,(hi-offset)/3,(hi-lo)/3);
            for(unsigned i=lo;i<hi;i+=3){
                auto &v=s->vertices[s->indices[i]];
                printf("%d %d %d %u %u",s!=&a,j,(i-lo)/3,v.params&255,v.color&0xffffff);
                for(int k=0;k<3;k++){
                    V p=position(s->vertices[s->indices[i+k]]);
                    printf(" %.9g %.9g %.9g",p.x,p.y,p.z);
                }
                putchar('\n');
            }
        }
    }
    for(int i=id-8;i<id+16;i++){
        auto &aa=a.meshes[i],&bb=b.meshes[i];
        assert(aa.film==bb.film&&aa.cutout==bb.cutout&&diff(aa.bounds,bb.bounds)==0);
        auto count=[](Fixture& s,const Mesh& m){
            auto ix=s.indices.begin()+m.start;
            auto [lo,hi]=std::minmax_element(ix,ix+m.count);
            return *hi+1-*lo;
        };
        if(i==id||i==id+1){
            fprintf(stderr,"%d triangles %d -> %d, vertices %d -> %d, extra bytes %d\n",i,aa.count/3,bb.count/3,count(a,aa),count(b,bb),
                    int(count(b,bb)-count(a,aa))*40+int(bb.count-aa.count)*4);
            continue;
        }
        assert(aa.count==bb.count);
        for(unsigned j=0;j<aa.count;j++)
            assert(!memcmp(&a.vertices[a.indices[aa.start+j]],&b.vertices[b.indices[bb.start+j]],sizeof(Vertex)));
    }
    fprintf(stderr,"22 untouched near/far streams byte-identical, all 24 AABBs exact, random %u\n",b.r.state);
    for(int lod=0;lod<2;lod++)for(int n=0;n<3;n++){
        auto start=[&](const Fixture& s){return n?s.ends[lod*2+n-1]:s.meshes[id+lod].start;};
        auto end=[&](const Fixture& s){return n==2?s.meshes[id+lod].start+s.meshes[id+lod].count:s.starts[lod*2+n];};
        assert(end(a)-start(a)==end(b)-start(b));
        for(unsigned k=0;k<end(a)-start(a);++k)
            assert(!memcmp(&a.vertices[a.indices[start(a)+k]],&b.vertices[b.indices[start(b)+k]],sizeof(Vertex)));
    }
    fprintf(stderr,"All other near + far house faces byte-identical\n");
    Occluders{}.emit();
    auto x=cut(a,id,true),y=cut(b,id,true);
    assert(!strcmp(x.centres,expected)&&!strcmp(y.centres,expected));
    impacts(a,b,x,y,id);
    for(int j=0;j<18;j++){

        assert(x.order[j]==y.order[j]&&x.radius[j]==y.radius[j]&&diff(x.bounds[j],y.bounds[j])==0);
        fprintf(stderr,"slot %2d -> bins %2d / %2d  bounds diff %.9g m  radius diff %.9g m\n",
            j,x.order[j],y.order[j],diff(x.bounds[x.order[j]],y.bounds[x.order[j]]),y.radius[x.order[j]]-x.radius[x.order[j]]);
    }
}
}
int main(int argc,char**){
    if(argc>1)alley::search();else alley::check();
}
