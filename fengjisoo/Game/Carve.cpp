#include "Carve.hpp"

namespace alley::joint {
namespace {
using Polygon=std::vector<V>;
constexpr float fuzz=.0000021f;

// All geometry remains in object space. In particular, clipping a painted face
// only adds vertices on its existing UV plane. The exposed cross grain belongs
// to a different plane, on the inside of a tooth.
Polygon clip(const Polygon& src,const Plane& h,bool keepInside=true){
    Polygon dst;
    if(src.size()<3)return dst;
    dst.reserve(src.size()+1);
    auto signedDistance=[&](V q){
        float d=h.side(q);
        return fabsf(d)<fuzz?0.f:keepInside?d:-d;
    };
    float da=signedDistance(src.back());
    V a=src.back();
    for(V b:src){
        float db=signedDistance(b);
        if((da>0&&db<0)||(da<0&&db>0))dst.push_back(mix(a,b,da/(da-db)));
        if(db<=0)dst.push_back(b);
        da=db;a=b;
    }
    if(dst.size()<3)dst.clear();
    return dst;
}
Polygon planePolygon(const Solid& s,const Plane& h){
    V center=h.normal*h.distance;
    V u=unit(crossp(h.normal,fabsf(h.normal.z)<.83f?Z:X))*8.f;
    V v=crossp(h.normal,u);
    Polygon face{center-u-v,center+u-v,center+u+v,center-u+v};
    for(auto& other:s.planes){
        if(&other==&h)continue;
        face=clip(face,other);
        if(face.empty())break;
    }
    return face;
}
void exclude(Polygon part,const Solid& cutter,std::vector<Polygon>& result){
    // Reject a completely separated polygon before constructing any new edges.
    for(auto& p:cutter.planes){
        bool outside=true;
        for(V q:part)if(p.side(q)<-fuzz){outside=false;break;}
        if(outside){result.push_back(std::move(part));return;}
    }
    // Peel an outside strip from each plane. Only the inside remainder must
    // pass through subsequent planes. The strips never overlap each other.
    for(auto& p:cutter.planes){
        bool outside=false;
        for(V q:part)if(p.side(q)>fuzz){outside=true;break;}
        if(!outside)continue;
        Polygon strip=clip(part,p,false);
        if(!strip.empty())result.push_back(std::move(strip));
        part=clip(part,p);
        if(part.empty())break;
    }
}
// Subdivide only the already exposed wood. The bite volume and clipping
// against older strokes stay untouched. Opposite faces of the loose chip
// carry the very same coordinates as the stock it came out of.
void toothFace(Builder& mesh,const Plane& face,V normal,Polygon& part,float ambient,int& budget){
    constexpr float teeth[]={-1.957f,-.956f,.0f,.991f,1.934f};
    const V direction=face.press.xyz;
    auto sample=[&](V p){return dotp(p,direction)-face.press.w;};
    const bool scored=len2(direction)>.01f&&fabsf(normal.z)>.233f;
    const V tangent=scored?unit(direction-normal*dotp(direction,normal))*dotp(normal,face.normal):O;
    auto fan=[&](const Polygon& poly,bool relief){
        uint32_t first=uint32_t(mesh.vertices.size());
        for(V p:poly){
            V n=normal;
            Mat m=face.material;
            float ao=ambient;
            if(relief){
                float x=sample(p);
                float d=6.f;
                for(float tooth:teeth)if(fabsf(x-tooth)<fabsf(d))d=x-tooth;
                float pinch=clamp(1.f-fabsf(d)/.136f);
                float lip=clamp(1.f-fabsf(d-.119f)/.098f);
                m=m.tint(1.f-.316f*pinch+.16f*lip);
                ao*=1.f-.23f*pinch;
                n=unit(normal+tangent*(.244f*lip-.182f*pinch));
            }
            // Keep the same UV plane through both sides of each impression.
            mesh.vertex(p,n,mesh.flat(p,normal),m,ao);
        }
        for(uint32_t j=1;j+1<poly.size();j++){
            V area=crossp(poly[j]-poly[0],poly[j+1]-poly[0]);
            if(len2(area)>2e-18f)mesh.triI(first,first+j,first+j+1);
        }
    };
    if(!scored||!budget){fan(part,false);return;}
    float low=1.e7f,high=-low;
    for(V p:part){
        float x=sample(p);low=std::min(low,x);high=std::max(high,x);
    }
    if(low>2.16f||high<-2.1f){fan(part,false);return;}
    float width=1.f/len(direction);
    // All imprint bands are in tooth pitches. Taper to untouched grain on
    // either side so neighbouring cuts do not acquire a painted outline.
    constexpr float steps[]={-.136f,0.f,.119f,.217f};
    float levels[std::size(teeth)*std::size(steps)];
    int count=0;
    for(float tooth:teeth)for(float step:steps){
        float x=tooth+step;
        if(x>low+fuzz/width&&x<high-fuzz/width)levels[count++]=x;
    }
    if(count>budget){fan(part,false);return;}
    // Split one convex polygon in a single walk. Reuse the two buffers and
    // the very same intersection vertex for both neighbouring faces.
    if(!count){fan(part,true);return;}
    Polygon left,right;
    left.reserve(part.size()+2);right.reserve(part.size()+2);
    for(int k=0;k<count;++k){
        left.clear();right.clear();
        auto distance=[&](V p){
            float d=(sample(p)-levels[k])*width;
            return fabsf(d)<fuzz?0.f:d;
        };
        V p=part.back();float dp=distance(p);
        for(V q:part){
            float dq=distance(q);
            if((dp<0&&dq>0)||(dp>0&&dq<0)){
                V cut=mix(p,q,dp/(dp-dq));
                left.push_back(cut);right.push_back(cut);
            }
            if(dq<=0)left.push_back(q);
            if(dq>=0)right.push_back(q);
            p=q;dp=dq;
        }
        if(left.size()<3||right.size()<3)continue;
        fan(left,true);
        part.swap(right);
        --budget;
    }
    fan(part,true);
}
CarvingPtr surface(const Solid& stock,const std::vector<Solid>& holes,int count){
    Builder mesh;
    mesh.begin();
    int budget=48;
    Bounds original;
    auto wall=[&](const Plane& plane,Polygon poly,int owner){
        if(poly.empty())return;
        if(owner>=0)for(auto& outer:stock.planes){
            poly=clip(poly,outer);
            if(poly.empty())return;
        }
        std::vector<Polygon> a,b;
        a.push_back(std::move(poly));
        for(int i=0;i<count;i++){
            if(i==owner)continue;
            b.clear();
            for(auto& part:a)exclude(std::move(part),holes[i],b);
            a.swap(b);
            if(a.empty())return;
        }
        V normal=owner>=0?-plane.normal:plane.normal;
        for(auto& part:a){
            if(part.size()<3)continue;
            if(owner>=0)std::reverse(part.begin(),part.end());
            for(V v:part)original.add(v);
            toothFace(mesh,plane,normal,part,owner<0?1.f:.88f,budget);
        }
    };
    for(auto& h:stock.planes)wall(h,planePolygon(stock,h),-1);
    for(int i=0;i<count;i++){
        budget=48;
        for(auto& h:holes[i].planes)wall(h,planePolygon(holes[i],h),i);
    }
    if(mesh.indices.empty())return {};
    auto output=std::make_shared<Carving>();
    output->bounds=original; // same pivot for the matching loose chip
    output->points=std::move(mesh.vertices);output->triangles=std::move(mesh.indices);
    return output;
}
}
Solid timber(V center,V half,float bevel,Mat face){
    Solid block;
    const V axes[]={X,Y,Z};
    for(int i=0;i<3;i++){
        int j=(i+1)%3;
        for(float a:{-1.f,1.f}){
            V n=axes[i]*a;
            block.face(n,center+n*half[i],face);
            if(bevel<=0)continue;
            for(float b:{-1.f,1.f}){
                V other=axes[j]*b;
                block.face(n+other,center+n*(half[i]-bevel)+other*half[j],face.tint(1.072f));
            }
        }
    }
    return block;
}
Solid scoop(V center,V half,float angle,int seed,Mat m){
    Solid mouth;
    V u=across(angle),v=heading(angle);
    // Slightly stagger the opposing rows along Z. Skew with the attack
    // direction in post/threshold space, so the marks travel with the wood.
    float pitch=clamp(.432f*half.x,.008f,.074f);
    V press=u/pitch+v*(.087f/half.y)+Z*(.149f/half.z);
    V4 stamp=w4(press,dotp(center,press)+.027f*(seed%5-2));
    Random variation{uint32_t(seed*31711+99318)};
    auto side=[&](V q,float reach){
        q=unit(q);
        V n=u*(q.x/half.x)+v*(q.y/half.y)+Z*(q.z/half.z);
        V corner=center+u*(q.x*half.x*reach)+v*(q.y*half.y*reach)+Z*(q.z*half.z*reach);
        float warmth=variation.rnd(.857f,1.083f);
        mouth.face(n,corner,m.tint(warmth));
        mouth.planes.back().press=stamp;
    };
    // A shallow curved cutting edge with alternating long and short facets.
    // Small offsets in both bands keep the split from looking lathed.
    for(int j=0;j<10;j++){
        float a=tau*j/10.f;
        V n=heading(a);
        side(n+Z*variation.rnd(-.121f,.121f),variation.rnd(.942f,1.f));
        if(j%2==0)for(int dir:{-1,1}){
            V tilted=heading(a+.238f*dir);
            side(tilted+Z*(dir*1.116f),variation.rnd(.886f,.99f));
        }
    }
    for(int dir:{-1,1})side(Z*dir+u*variation.rnd(-.144f,.144f),.925f);
    return mouth;
}
Result cut(const Solid& block,const std::vector<Solid>& cuts,bool keepLast){
    Result result;
    int n=int(cuts.size());
    result.piece=surface(block,cuts,n);
    if(n&&keepLast){
        // The flying piece has the exact same boundary as the new opening.
        auto slice=block;
        auto& last=cuts.back().planes;
        slice.planes.insert(slice.planes.end(),last.begin(),last.end());
        result.sliver=surface(slice,cuts,n-1);
    }
    return result;
}
}

