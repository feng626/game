#pragma once
#include "ChipHull.hpp"
#include "BiteSkin.hpp"

namespace alley::fracture {
// Contact-frame geometry for the one panel the tooth actually touched.
// Work in the lot's coordinates so that a tilted crate, its grain and
// the contact all use one frame. No new Scene meshes or damage bits.
struct Crease {
    const Scene& scene;
    const CutPiece& piece;
    const biteskin::Contact& hit;
    const Mesh& mesh;
    M normals;
    V run,acrossCut;
    struct Polygon { Vertex p[8]; int n=0; };
    struct Segment { V a,b;bool used=false; };
    std::array<Segment,96> sections;
    int sectionCount=0;
    Carving result;

    Crease(const Scene& scene,const CutPiece& part,const biteskin::Contact& face)
        :scene(scene),piece(part),hit(face),mesh(scene.meshes[part.draw.mesh]),
         normals(simd_transpose(simd_inverse(part.draw.transform))),run(face.grain),
         acrossCut(unit(crossp(face.normal,run))){}
    static V pos(const Vertex& t){return v(t.p.x,t.p.y,t.p.z);}
    static V nrm(const Vertex& t){return v(t.n.x,t.n.y,t.n.z);}
    static void place(Vertex& t,V p,V n){
        t.p={p.x,p.y,p.z};t.n={n.x,n.y,n.z};
    }
    Polygon triangle(uint32_t j)const{
        Polygon a;
        for(int i=0;i<3;i++){
            Vertex t=scene.vertices[scene.indices[j+i]];
            place(t,pt(piece.draw.transform,pos(t)),unit(vec(normals,nrm(t))));
            a.p[a.n++]=t;
        }
        return a;
    }
    static Vertex join(const Vertex& a,const Vertex& b,float u){
        Vertex out=a;
        V n=unit(mix(nrm(a),nrm(b),u));
        place(out,mix(pos(a),pos(b),u),len2(n)>.5f?n:nrm(a));
        out.uv=a.uv+(b.uv-a.uv)*u;
        uint32_t occlusion=uint32_t(mix(float(a.color>>24),float(b.color>>24),u)+.5f);
        out.color=(occlusion<<24)|uint32_t(blend(a.color&0xffffff,b.color&0xffffff,u));
        return out;
    }
    // Split with one interpolation shared by the two sides. Parallel folds
    // add at most three clipping planes to a triangle.
    void clip(const Polygon& p,float level,Polygon& low,Polygon& high,bool collect=false){
        V line[2];
        int count=0;
        for(int i=0;i<p.n;i++){
            const auto& a=p.p[i];
            const auto& b=p.p[(i+1)%p.n];
            float x=dotp(pos(a)-hit.point,acrossCut)-level;
            float y=dotp(pos(b)-hit.point,acrossCut)-level;
            if(x<0)low.p[low.n++]=a;
            else high.p[high.n++]=a;
            if((x<0)==(y<0))continue;
            Vertex cut=join(a,b,clamp(x/(x-y)));
            low.p[low.n++]=cut;high.p[high.n++]=cut;
            if(count<2)line[count++]=pos(cut);
        }
        if(!collect||count!=2||len2(line[1]-line[0])<1.e-12f)return;
        const auto kind=Surface(p.p[0].params&255);
        if(kind==HandPaint||kind==Leaf||kind==Lamp||kind==Glow||kind==Canopy)return;
        if(sectionCount<int(sections.size()))sections[sectionCount]={line[0],line[1]};
        ++sectionCount;
    }
    void append(const Polygon& face){
        if(face.n<3)return;
        uint32_t start=uint32_t(result.points.size());
        for(int i=0;i<face.n;i++){
            result.points.push_back(face.p[i]);
            result.bounds.add(pos(face.p[i]));
        }
        for(int i=1;i+1<face.n;i++){
            V a=pos(face.p[0]),b=pos(face.p[i]),c=pos(face.p[i+1]);
            if(len2(crossp(b-a,c-a))<=1.e-17f)continue;
            result.triangles.push_back(start);
            result.triangles.push_back(start+i);
            result.triangles.push_back(start+i+1);
        }
    }
    // Three parallel creases. Faces meet exactly even on the long,
    // barely tessellated flank of a van. A piecewise shear folds the
    // original paint, lettering and normals without opening the metal.
    bool dent(float size){
        V side=hit.point-piece.pivot;
        side-=hit.normal*dotp(side,hit.normal);
        if(len2(side)>.000064f)acrossCut=unit(side);
        float span=dotp(simd_abs(acrossCut),piece.bounds.size());
        float width=std::min(span*.31f,size*.154f);
        if(width<.012f)return false;
        float slope=.313f;
        auto folded=[&](Polygon& p,float sign){
            for(int i=0;i<p.n;i++){
                auto& t=p.p[i];
                V q=pos(t),n=nrm(t);
                float d=dotp(q-hit.point,acrossCut);
                q-=hit.normal*(slope*std::max(0.f,width-fabsf(d)));
                n=unit(n-sign*slope*acrossCut*dotp(n,hit.normal));
                place(t,q,n);
            }
            append(p);
        };
        for(uint32_t j=mesh.start;j+2<mesh.start+mesh.count;j+=3){
            Polygon left,rest,down,more,up,right;
            clip(triangle(j),-width,left,rest);
            clip(rest,0,down,more);
            clip(more,width,up,right);
            append(left);
            folded(down,-1.f);folded(up,1.f);
            append(right);
            if(result.points.size()>4608)return false;
        }
        return true;
    }
    // Reclose each individual board, rib or stone crossed by the new split.
    // An open strip of lettering is not a solid. If a loop cannot be
    // reconstructed, keep the original closed fragment instead of a hole.
    bool seal(V hinge,const M& a,const M& b,Break type,float size){
        if(!sectionCount||sectionCount>int(sections.size()))return false;
        const float tolerance=std::max(.000032f,size*.000024f);
        const float eps=tolerance*tolerance;
        const Mat core=type==Break::Timber?wood(0xeac081,.29f):
            type==Break::Clay?Mat(0xffdeb1,Chalk,.18f,.75f):stone(0xcfba98,.37f);
        bool sealed=false;
        for(int first=0;first<sectionCount;first++){
            if(sections[first].used)continue;
            V rim[98];
            rim[0]=sections[first].a;rim[1]=sections[first].b;
            sections[first].used=true;
            int count=2;
            while(len2(rim[count-1]-rim[0])>eps){
                int next=-1;float distance=eps;V other=O;
                for(int j=first+1;j<sectionCount;j++){
                    auto& edge=sections[j];if(edge.used)continue;
                    float da=len2(edge.a-rim[count-1]),db=len2(edge.b-rim[count-1]);
                    if(std::min(da,db)>distance)continue;
                    distance=std::min(da,db);next=j;other=da<db?edge.b:edge.a;
                }
                if(next<0)return false;
                sections[next].used=true;
                rim[count++]=other;
            }
            if(--count<3)continue;
            V center=O;
            for(int i=0;i<count;i++)center+=rim[i];
            center/=float(count);
            // A centre fan cannot close a re-entrant notch if the centre
            // lies behind one of its edges. Don't bridge the original void.
            float windingSign=0;
            for(int i=0;i<count;i++){
                float area=dotp(crossp(rim[i]-center,rim[(i+1)%count]-center),acrossCut);
                if(fabsf(area)<1.e-10f)continue;
                if(windingSign*area<0)return false;
                windingSign=area;
            }
            if(windingSign==0)return false;
            // The caps share the same raw-grain coordinates on both sides.
            for(int sign:{-1,1}){
                M turn=sign<0?a:b;
                V n=vec(turn,-acrossCut*sign);
                auto fill=[&](V p,float ao){
                    Vertex vtx{};
                    place(vtx,hinge+vec(turn,p-hinge),n);
                    vtx.uv=uv(dotp(p,run),dotp(p,hit.normal))/core.tile;
                    vtx.color=uint32_t(core.col)|(uint32_t(ao*255)<<24);
                    vtx.params=core.packed();
                    return vtx;
                };
                for(int i=0;i<count;i++){
                    V x=rim[i],y=rim[(i+1)%count];
                    float winding=dotp(crossp(x-center,y-center),acrossCut);
                    if(fabsf(winding)<1.e-10f)continue;
                    if(winding*sign>0)std::swap(x,y);
                    Polygon p;
                    p.p[0]=fill(center,.981f);
                    p.p[1]=fill(x,.731f);p.p[2]=fill(y,.731f);p.n=3;
                    append(p);sealed=true;
                }
            }
        }
        return sealed;
    }
    bool separate(Break type,float size){
        bool wood=type==Break::Timber;
        if(!wood){
            // Fired material chips on an oblique cleavage, independent of
            // the printed pattern. A board follows its long fibres.
            run=unit(run+acrossCut*(dotp(hit.point-piece.pivot,acrossCut)<0?-.71f:.71f));
        }
        if(dotp(run,hit.point-piece.pivot)<0)run=-run;
        acrossCut=unit(crossp(hit.normal,run));
        float low=1.e12f,high=-low,end=low,tip=-low;
        for(uint32_t j=mesh.start;j<mesh.start+mesh.count;j++){
            V p=biteskin::at(scene,piece.draw,j)-hit.point;
            float x=dotp(p,acrossCut),y=dotp(p,run);
            low=std::min(low,x);high=std::max(high,x);
            end=std::min(end,y);tip=std::max(tip,y);
        }
        float width=high-low,length=tip-end;
        if(width<size*.046f||length<size*.068f)return false;
        float line=clamp(.00031f*size,low+width*.155f,high-width*.155f);
        V hinge=hit.point+acrossCut*line+run*end;
        float ratio=clamp((line-low)/width,.16f,.84f);
        float aperture=std::min(wood?.155f:.247f,width*(wood?.21f:.293f)/length);
        M a=turn(hit.normal,-aperture*(1-ratio)),b=turn(hit.normal,aperture*ratio);
        auto half=[&](Polygon& p,const M& pose){
            for(int i=0;i<p.n;i++){
                auto& t=p.p[i];
                place(t,hinge+vec(pose,pos(t)-hinge),vec(pose,nrm(t)));
            }
            append(p);
        };
        for(uint32_t j=mesh.start;j+2<mesh.start+mesh.count;j+=3){
            Polygon left,right;
            clip(triangle(j),line,left,right,true);
            half(left,a);half(right,b);
            if(sectionCount>int(sections.size()))return false;
        }
        return seal(hinge,a,b,type,size);
    }
};

inline void crease(ChipHull& h,const Scene& scene,const CutPattern& cut,
                   const biteskin::Contact& face,Break type,float size){
    if(face.part<0||len2(face.grain)<.5f)return;
    const auto& piece=cut.fragments[face.part];
    const auto& mesh=scene.meshes[piece.draw.mesh];
    bool metal=type==Break::Steel;
    if(mesh.cutout||mesh.film||mesh.count<18||mesh.count>(metal?3072u:1536u))return;
    if(piece.draw.mesh==scene.wheel||piece.draw.mesh==scene.woodWheel)return;
    if(metal&&face.material!=Enamel&&face.material!=WornSteel&&face.material!=BrightMetal)return;
    if(type==Break::Stone&&face.material!=Grit&&face.material!=Brick&&face.material!=Plaster&&
       face.material!=Paving&&face.material!=Chalk)return;
    if(type==Break::Clay&&face.material!=Glaze&&face.material!=Chalk&&face.material!=Grit)return;
    if(type==Break::Timber&&face.material!=Timber&&face.material!=Jade&&
       face.material!=Peeling&&face.material!=Boards&&face.material!=Bark)return;
    if(len2(crossp(face.normal,face.grain))<.25f)return;
    if(fabsf(simd_determinant(piece.draw.transform))<1.e-10f)return;
    Crease fold(scene,piece,face);
    fold.result.points.reserve(mesh.count+256);
    fold.result.triangles.reserve(mesh.count+384);
    if(!(metal?fold.dent(size):fold.separate(type,size)))return;
    if(fold.result.triangles.empty()||fold.result.points.size()>4608)return;
    h.panel=face.part;
    h.relief=std::make_shared<Carving>(std::move(fold.result));
}
}
