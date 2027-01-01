// Export the slot to cell translation from a given scene revision.
// The same source runs against both revisions. No renderer or player state.
#include "World.hpp"
#include <cstdio>
using namespace alley;
int main(){
    auto world=std::make_unique<Scene>(); Scene& s=*world; s.build();
    printf("vertices %zu, indices %zu, meshes %zu\n",s.vertices.size(),s.indices.size(),s.meshes.size());
    for(int style=0;style<12;++style){
        int model=s.districtHome[style][0],no=0;
        for(int j=0;j<int(s.sites.size());++j){
            if(s.sites[j].nearID!=model)continue;
            if(no++>0)continue;
            printf("style %2d, mesh %4d, bins {",style,model);
            const auto& list=s.pieces[model];int count=0;
            for(auto& f:s.patterns[j].fragments){
                printf("%s%ld",count?",":"",long(std::find(list.begin(),list.end(),f.draw.mesh)-list.begin()));
                count+=s.meshes[f.draw.mesh].count;
            }
            printf("}, %d triangles",count/3);
        }
        printf(", %d lots\n",no);
    }
}
