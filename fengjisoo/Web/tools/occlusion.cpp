// Run the original baker against the exact index topology produced by Wasm.
// Native libm and WebAssembly can differ in their final floating-point bits.
#define main makeNativeOcclusion
#include "../../Tools/Crevices.cpp"
#undef main
int main(){
    std::ifstream f(".work/weblab/world.dat",std::ios::binary);
    uint32_t n[3]{};
    if(!f.read((char*)n,sizeof(n))||n[0]>6000000||n[1]>25000000||n[2]>5000)return 1;
    auto s=std::make_unique<Scene>();
    s->vertices.resize(n[0]);s->indices.resize(n[1]);s->meshes.resize(n[2]);
    f.read((char*)s->vertices.data(),sizeof(Vertex)*n[0]);
    f.read((char*)s->indices.data(),sizeof(uint32_t)*n[1]);
    for(auto& mesh:s->meshes){
        uint32_t m[3]={};
        if(!f.read((char*)m,sizeof(m))||uint64_t(m[0])+m[1]>n[1])return 2;
        mesh.start=m[0];mesh.count=m[1];mesh.cutout=m[2];
        for(uint32_t k=m[0];k<m[0]+m[1];k++){
            const uint32_t j=s->indices[k];
            if(j>=n[0])return 3;
            mesh.bounds.add(unpack(s->vertices[j].p));
        }
    }
    f.close();
    Baker baker(*s);baker.run();
    auto header=crevices::describe(*s,baker.map);
    std::ofstream file(".work/weblab/shading.r8",std::ios::binary|std::ios::trunc);
    file.write((char*)&header,sizeof(header));
    file.write((char*)baker.map.data(),baker.map.size());
    printf("%zu assemblies, %zu rays, %zu receivers\n",baker.meshes,baker.rays,baker.receivers);
    return file&&baker.receivers?0:4;
}
