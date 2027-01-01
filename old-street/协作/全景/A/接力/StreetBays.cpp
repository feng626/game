// CPU-only. By default construct just the 12 shared house styles.
// --scene compares the actual lots and fracture order with a prior Cells.log.
#include "World.hpp"
#include "StreetBays.hpp"
#include "RoomGoods.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string_view>
#ifdef NDEBUG
#error "StreetBays needs active assertions"
#endif
using namespace alley;
namespace {

void envelope(){
    // Local units are relative to the window-frame centre. The original
    // sill reaches y=-.2135 and the underside of the next band is z=1.2435.
    Builder b;
    for(int style=0;style<12;style++){
        int side=style<6?2:0;
        int n=style==0||style==2||style>=9?4:3;
        float pitch=((style<6?6.66f:style<9?7.13f:8.03f)-.36f)/n;
        int show=streetbays::counter(style,side,0);
        assert(show>=0&&show<n&&(side||show!=n/2));
        assert(streetbays::counter(style,side,1)==-1);
        int id=b.model([&]{streetbays::showcase(b,style,side,pitch,0,paint(),window());});
        const auto& m=b.meshes[id];
        auto box=m.bounds;
        assert(box.l.y>=-.21351f&&box.h.y<.05f);
        assert(box.l.z>-.8331f&&box.h.z<1.2435f);
        assert(std::max(-box.l.x,box.h.x)<.4445f*pitch);
        assert(m.count/3<=430);
        for(int bays:{2,3,4}){
            int far=b.model([&]{streetbays::distant(b,style,side,1,bays,6.66f,3.11f,4.624f,6.3f/bays,Mat());});
            assert(b.meshes[far].count/3<=12u*bays);
        }
    }
    int clothes=b.model([&]{streetbays::laundry(b,v(0,-.743f,.698f),6.66f,3);});
    int plants=b.model([&]{streetbays::windowBox(b,v(1.43f,-.82f,-.437f),1.f);});
    for(auto id:{clothes,plants}){
        const auto& m=b.meshes[id];
        assert(m.bounds.l.y>-.9625f&&m.bounds.h.y<0.f);
        assert(m.bounds.l.z<=-.434f&&m.bounds.h.z<.78f);
        assert(m.count/3<=204);
    }
}

// Inspect the assembled mesh as well. A stock sash painted back over a
// showcase can pass the isolated bounds tests while obscuring the goods.
void sightline(const Models& s,const Mesh& front,int style){
    int side=style<6?2:0;
    int n=style==0||style==2||style>=9?4:3;
    float facing=side?1.f:-1.f,depth=style<6?6.22f:style<9?6.73f:7.44f;
    float pitch=((style<6?6.66f:style<9?7.13f:8.03f)-.36f)/n;
    float x=(streetbays::counter(style,side,0)+.5f-.5f*n)*pitch;
    int transom=0;
    for(uint32_t i=front.start;i<front.start+front.count;i+=3){
        const auto& a=s.vertices[s.indices[i]];
        if((a.params&255)!=Jade||a.n.y*facing<.999f)continue;
        V centre=O;
        for(int k=0;k<3;k++){
            auto p=s.vertices[s.indices[i+k]].p;
            centre+=v(p.x,p.y,p.z)/3.f;
        }
        if(fabsf(-facing*centre.x-x)>.31f*pitch)continue;
        float relief=facing*centre.y-.5f*depth-.041f,z=centre.z-1.69f;
        if(fabsf(relief-.1635f)<.0002f&&z>.313f&&z<.387f)++transom;
        assert(!(relief>.08f&&relief<.14f&&z>-.64f&&z<.31f));
    }
    assert(transom==2);
}

void styleCheck(const Models& s,int style){
    const int id=s.districtHome[style][0];
    assert(id==s.districtHome[0][0]+2*style&&s.districtHome[style][1]==id+1);
    const auto& closed=s.meshes[id];
    const auto& far=s.meshes[id+1];
    const auto& cut=s.openHouse[style];
    assert(cut.detailStart==closed.start+(style<9?72u:108u));
    assert(cut.rooms.start==far.start+far.count&&cut.rooms.count>0);
    assert(closed.start+closed.count==far.start);
    sightline(s,closed,style);
    const int floors=style<6?2:style<9?3:style-4;
    int sign=0;
    for(uint32_t i=closed.start;i<far.start;i++){
        const Vertex& v=s.vertices[s.indices[i]];
        unsigned label=v.params>>24;
        assert(label<roomgoods::furniture||label>=roomgoods::end);
        if((v.params&255u)!=HandPaint||v.n.y<.999f||v.p.z<2.48f||v.p.z>2.87f)continue;
        int glyph=4*int(v.uv.y*sheetRows)+int(v.uv.x*4);
        assert(glyph==int(streetbays::trade[style%6]));
        sign++;
    }
    assert(sign==(style<6?6:0));
    std::array<int,roomgoods::end> indexed{};
    std::array<Bounds,roomgoods::end> fitted{};
    for(uint32_t i=cut.rooms.start;i<cut.rooms.start+cut.rooms.count;i+=3){
        unsigned tag=s.vertices[s.indices[i]].params>>24;
        if(tag<roomgoods::furniture||tag>=roomgoods::end)continue;
        indexed[tag]+=3;
        for(int j=0;j<3;j++){
            auto& a=s.vertices[s.indices[i+j]];
            assert((a.params>>24)==tag);
            assert(std::isfinite(a.p.x+a.p.y+a.p.z+a.n.x+a.n.y+a.n.z+a.uv.x+a.uv.y));
            fitted[tag].add(v(a.p.x,a.p.y,a.p.z));
        }
    }
    for(int level=0;level<floors;level++){
        int n=style==0||style==2||style>=9?4:3;
        if(style>=9&&level+1==floors)n=style-7;
        float floorZ=2.934f*level+.027f;
        for(int j=0;j<4;j++){
            int set=roomgoods::furniture+4*level+j;
            assert(indexed[set]>0&&indexed[set]<3*360);
            assert(fabsf(fitted[set].l.z-floorZ)<.0021f&&fitted[set].h.z<floorZ+2.69f);
            for(int k=0;k<4;k++){
                int pane=roomgoods::windowPane+16*level+4*j+k;
                assert(indexed[pane]==(k<n?36:0)); // breach::loosen needs exactly twelve triangles
            }
        }
    }
    std::printf("style %2d: %5u near, %4u far, %5u lining triangles, %d fixtures\n",
                style,closed.count/3,far.count/3,cut.rooms.count/3,4*floors);
}

void assembled(const Scene& s,const char* baseline){
    std::ifstream file(baseline);
    std::string line;
    assert(file&&std::getline(file,line));
    int total=0,market=0;
    for(int style=0;style<12;style++){
        assert(std::getline(file,line));
        auto lo=line.find('{'),hi=line.find('}');
        assert(lo!=std::string::npos&&hi!=std::string::npos&&hi>lo);
        int row=-1,id=-1,lots=-1;
        assert(std::sscanf(line.c_str(),"style %d, mesh %d,",&row,&id)==2);
        assert(row==style&&s.districtHome[style][0]==id);
        int old=0;
        assert(std::sscanf(line.c_str()+hi,"}, %d triangles, %d lots",&old,&lots)==2);
        const auto& bins=s.pieces[id];
        assert(bins.size()==(style<9?18:24));
        // The existing breach::loosen skips a cell above maxFaces. Report
        // possible pressure separately from numbering, even for old houses.
        int largest=0,faces=0,over=0;
        for(int mesh:bins){
            int cost=int(s.meshes.at(mesh).count/3);
            largest=std::max(largest,cost);
            faces+=cost;
            over+=cost>10400;
        }
        std::printf("style %2d: %5d cut triangles (%+d), peak cell %d, %d above 10400\n",
                    style,faces,faces-old,largest,over);
        std::vector<int> order;
        std::istringstream cells(line.substr(lo+1,hi-lo-1));
        for(size_t j=0;j<bins.size();j++){
            int bin=-1;
            if(j)assert(cells.get()==',');
            assert((cells>>bin)&&bin>=0&&bin<int(bins.size()));
            order.push_back(bins[bin]);
        }
        int count=0;
        for(size_t i=0;i<s.sites.size();i++){
            const auto& site=s.sites[i];
            if(site.nearID!=id)continue;
            ++count;
            assert(site.farID==id+1&&site.collision);
            const auto& grid=s.patterns[i];
            assert(grid.groups==int(order.size())&&grid.fragments.size()==order.size());
            for(size_t j=0;j<order.size();j++){
                assert(grid.fragments[j].draw.mesh==order[j]);
                assert(grid.fragments[j].bit==(1u<<j));
            }
            if(fabsf(fabsf(site.base.x)-11.32f)<.001f){
                // These are the eight houses on the sweet-orange street.
                ++market;
                int hand=site.base.x<0?-1:1;
                int n=int(std::round((site.base.y-28.54f)/7.39f));
                assert(n>=0&&n<4&&fabsf(site.base.y-(28.54f+n*7.39f))<.002f);
                assert(style==(hand+2*n+3)%6);
                assert(dotp(heading(site.yaw),-X*hand)>.999f);
                assert(len(site.half-v(3.33f,3.11f,3.55f))<.001f);
            }
        }
        assert(count==lots);
        total+=count;
    }
    assert(market==8&&total==259);
    std::printf("%d lots and %d market fronts, all saved cell numbers match\n",total,market);
}
} // namespace

int main(int argc,char** argv){
    if(argc!=1&&(argc!=3||std::string_view(argv[1])!="--scene"))return 2;
    envelope();
    auto s=std::make_unique<Scene>();
    if(argc==1)s->buildHouses();
    else s->build();
    for(int style=0;style<12;style++)styleCheck(*s,style);
    if(argc==3)assembled(*s,argv[2]);
}
