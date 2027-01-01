#pragma once
#include "../Game/Passport.hpp"

// Tiny orthographic studies printed in the collection book. Use the physical
// models (including their hinges and wheels) without allocating a second
// Metal renderer or touching the live scene, player, RNG or saved progress.
namespace alley::specimen {
struct Pixel {uint8_t r=0,g=0,b=0,a=0;};
static_assert(sizeof(Pixel)==4);
using Print=std::vector<Pixel>;
inline Draws parts(const Scene& s,int key){
    Draws d;
    if(key<0||key>=passes::entries)return d;
    if(key<ItemTotal)d.add(s.pickups[key]);
    else if(key>=passes::shops){
        int i=key-passes::shops;
        d.add(s.circuit.item[i]);
        d.add(s.circuit.panel[i]);
    }else{
        int i=key-ItemTotal;
        K k=K(i);
        auto b=goods(k).form;
        if(b!=Body::Case&&k!=K::Workshop&&k!=K::Fan&&k!=K::Arch)
            s.drawRig(d,b,rz(pi),0,0,0,0,false);
        if(d.empty())for(auto& site:s.sites)if(site.kind==k){
            if(site.group>=0)d=s.groups[site.group];
            else{
                d.add(site.nearID>=0?site.nearID:site.farID);
                if(k==K::Tree||k==K::Banyan)for(int t=0;t<6;t++)
                    if(site.nearID==s.orchard[t][0]){d.add(s.crowns[t]);break;}
            }
            if(!d.empty())break;
        }
        if(d.empty())d.add(s.objectID[i]>=0?s.objectID[i]:s.distantID[i]);
    }
    return d;
}

struct Dot {V pos,shade;};
inline uint8_t channel(float x){return uint8_t(clamp(x+.5f,0,255));}
inline Print study(const Scene& s,int key,int n,bool silhouette=false){
    if(n<16||n>256)return {};
    Draws layers=parts(s,key);
    if(layers.empty())return {};
    bool flat=key==Nut||key==Key||key==Button||key==Pencil||
        key==passes::shops+int(venture::Part::Coin)||key==passes::shops+int(venture::Part::SwiftPin);
    V eye=unit(v(flat?-.65f:.59f,-1,flat?1.43f:.66f)),right=unit(crossp(Z,eye)),up=crossp(eye,right);
    V sun=unit(eye*.54f+up*.72f-right*.51f),gloss=unit(sun+eye);
    V lo=v(1e20f,1e20f,1e20f),hi=-lo;
    // Range indices are local to each submesh. Split facades can reuse a
    // subset of a much larger buffer, so don't materialize unused vertices.
    std::vector<Dot> verts;
    std::vector<uint32_t> ids,remap;
    for(auto& layer:layers){
        const auto& mesh=s.meshes[layer.mesh];
        if(mesh.count<3)continue;
        auto begin=s.indices.data()+mesh.start;
        auto [a,b]=std::minmax_element(begin,begin+mesh.count);
        auto first=*a,span=*b-first+1;
        bool dense=span<=mesh.count*2;
        if(dense)remap.assign(span,UINT32_MAX);
        auto& transform=layer.transform;
        V ax=transform.columns[0].xyz,ay=transform.columns[1].xyz,az=transform.columns[2].xyz;
        V ix=ax/std::max(1e-10f,len2(ax)),iy=ay/std::max(1e-10f,len2(ay)),iz=az/std::max(1e-10f,len2(az));
        for(uint32_t k=0;k<mesh.count;k++){
            auto index=begin[k];
            if(dense&&remap[index-first]!=UINT32_MAX){ids.push_back(remap[index-first]);continue;}
            auto& u=s.vertices[index];
            V p=pt(transform,v(u.p.x,u.p.y,u.p.z));
            V q=v(dotp(p,right),-dotp(p,up),dotp(p,eye));
            lo=simd_min(lo,q);hi=simd_max(hi,q);
            V rgb=v(101,139,127);
            if(!silhouette){
                auto c=u.color;
                V raw=v((c>>16)&255,(c>>8)&255,c&255)*layer.tint.xyz;
                V face=unit(ix*u.n.x+iy*u.n.y+iz*u.n.z);
                float ao=.43f+.57f*float(c>>24)/255.f;
                float diffuse=clamp(dotp(face,sun)),rim=1.f-fabsf(dotp(face,eye));
                float glint=clamp(dotp(face,gloss)),rough=float((u.params>>8)&255)/255.f;
                glint*=glint;glint*=glint;glint*=glint;glint*=glint;
                float reflect=(1.f-rough)*glint*98.f;
                V warmth=v(1.05f,1,.93f);
                rgb=ao*(raw*(v(.63f,.68f,.72f)+warmth*(.48f*diffuse))+
                    warmth*reflect+v(13,19,21)*rim*rim);
            }
            if(dense)remap[index-first]=uint32_t(verts.size());
            ids.push_back(uint32_t(verts.size()));
            verts.push_back({q,rgb});
        }
    }
    float reach=std::max(hi.x-lo.x,hi.y-lo.y);
    if(reach<=1e-7f)return {};
    float fit=(n-5.f)/reach;
    V center=(hi+lo)*.5f;
    for(auto& u:verts)u.pos=(u.pos-center)*fit+v(.5f*(n-1),.5f*(n-1));
    Print result(n*n);
    std::vector<float> depth(n*n,-1e20f);
    for(size_t t=2;t<ids.size();t+=3){
        auto &a=verts[ids[t-2]],&b=verts[ids[t-1]],&c=verts[ids[t]];
        V p=a.pos,ab=b.pos-p,ac=c.pos-p;
        float det=ab.x*ac.y-ab.y*ac.x;
        if(fabsf(det)<.0001f)continue;
        V low=simd_min(p,simd_min(b.pos,c.pos)),high=simd_max(p,simd_max(b.pos,c.pos));
        int x0=std::max(0,int(ceilf(low.x))),x1=std::min(n-1,int(floorf(high.x)));
        int y0=std::max(0,int(ceilf(low.y))),y1=std::min(n-1,int(floorf(high.y)));
        float inv=1.f/det;
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
            float u=((x-p.x)*ac.y-(y-p.y)*ac.x)*inv;
            float w=((y-p.y)*ab.x-(x-p.x)*ab.y)*inv;
            if(u<-.00001f||w<-.00001f||u+w>1.00001f)continue;
            float z=p.z+ab.z*u+ac.z*w;
            int i=y*n+x;
            if(z<depth[i])continue;
            depth[i]=z;
            V light=a.shade*(1.f-u-w)+b.shade*u+c.shade*w;
            result[i]={channel(light.x),channel(light.y),channel(light.z),255};
        }
    }
    // A hairline of dark ink keeps ivory objects legible on cream paper.
    if(!silhouette)for(int y=1;y<n-1;y++)for(int x=1;x<n-1;x++){
        int i=y*n+x;
        if(result[i].a==0&&(result[i+1].a==255||result[i-1].a==255||
                            result[i+n].a==255||result[i-n].a==255))
            result[i]={24,44,40,135};
    }
    return result;
}
}

