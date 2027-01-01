#include "Play.hpp"
#include "Breach.hpp"

namespace alley::venture {
namespace {
using P=Part;
using S=Substance;
Mat inside(P part){
    auto& t=type(part);
    switch(t.surface){
        case S::Wood:return Mat(blend(0xe8b573,t.colour,.143f),SplitFibre,.37f,.86f);
        case S::Rope:return Mat(0xcb9658,Weave,.13f,.92f);
        case S::Paper:return Mat(0xf3dab2,Chalk,.27f,.83f);
        case S::Glass:case S::Water:return Mat(0xb1e6dc,SplitGlaze,.21f,.27f,.23f);
        case S::Porcelain:return Mat(0xf4dfb9,SplitGlaze,.23f,.39f,.06f);
        case S::Steel:return Mat(0xb8b4a7,WornSteel,.36f,.324f,.59f);
        case S::Rubber:return Mat(0x4c4d4e,Rubber,.24f,.74f);
        case S::Fruit:return Mat(part==P::Melon?0xe55240:0xffbf68,Skin,.271f,96.f/255.f);
        case S::Rock:return Mat(0xc9986b,SplitBrick,.42f,.81f);
        case S::Crumb:return Mat(0xfbd292,Straw,.11f,.77f);
        default:return Mat(0xe6cb99,Weave,.24f,.92f);
    }
}
// Use the textured mesh in furniture, shells and moving props. The
// serving is a complementary region of exactly the same triangles: no
// second uncut item is submitted. Coordinates remain in the body's frame.
CarvingPtr nibble(const Game& g,Prop& b,V point,V direction){
    auto& marks=b.relief;
    if(marks.count>=Woodwork::capacity)return {};
    const Scene& scene=*g.scene;
    int model=scene.circuit.item[int(b.part)];
    const auto& m=scene.meshes[model];
    if(!m.count||m.count>31200)return {};
    Bounds box;
    box.add(m.bounds.l*b.norm);box.add(m.bounds.h*b.norm);
    CutPattern grid;
    grid.groups=grid.full=1;
    grid.fragments.push_back({{model,scale(b.norm),{1,1,1,1}},box.center(),len(b.span),1,-1,box});
    V p=b.inverse(point),inward=unit(vec(simd_transpose(b.axes),direction));
    if(len2(inward)<.5f)inward=Y;
    float size=g.size;
    if(marks.count){
        const auto& prev=marks.stroke[marks.count-1];
        if(len2(p-prev.center)<.043f*g.size*g.size)size=std::max(size,prev.extent.x*1.17f);
    }
    const Mat section=inside(b.part);
    auto result=breach::grip(scene,grid,0,p,inward,size,marks.piece,&section);
    if(!result)return {};
    auto& cut=marks.stroke[marks.count++];
    cut.center=p;cut.extent=v(size,size,size);cut.direction=atan2f(inward.x,inward.y);
    marks.piece=std::move(result.rest);marks.plate=false;
    return result.serving;
}
// The bevelled beams use tooth profiles and a grain-aligned core.
CarvingPtr engrave(Prop& b,V hit,V direction,float size,bool quiet){
    auto& notches=b.relief;
    if(notches.count>=Woodwork::capacity)return {};
    V local=b.inverse(hit);
    V facing=vec(simd_transpose(b.axes),direction);
    const auto& t=type(b.part);
    bool rock=t.surface==Substance::Rock;
    bool end=b.span.z>b.span.x;
    auto face=Mat(t.colour,rock?Grit:Timber,rock?.73f:.44f).rotUV(end).edge(.41f);
    auto lit=Mat(rock?0xd0b696:0xebbc80,rock?SplitBrick:SplitFibre,.38f).rotUV(end);
    float bite=clamp(size*.201f,.033f,.332f);
    auto& notch=notches.stroke[notches.count];
    float depth=clamp(.068f*size+.37f*bite,.041f,.211f);
    // Limit depth in the direction the mouth enters, never across the grain.
    depth=std::min(depth,.87f*b.support(direction)+.006f);
    notch.center=simd_clamp(local,-b.span,b.span);
    notch.direction=atan2f(facing.x,facing.y);
    notch.extent=v(bite,depth,bite*.639f);
    if(notches.count){
        auto& before=notches.stroke[notches.count-1];
        if(len2(before.center-notch.center)<bite*bite*.287f){
            notch.extent=simd_max(notch.extent,before.extent*1.219f);
            notch.center+=facing*.114f*bite;
        }
    }
    std::vector<joint::Solid> holes;
    holes.reserve(notches.count+1);
    for(int j=0;j<=notches.count;j++){
        auto& n=notches.stroke[j];
        int seed=(b.stamp*5+j)%167;
        holes.push_back(joint::scoop(n.center,n.extent,n.direction,seed,lit));
    }
    float bevel=std::min(rock?.037f:.011f,simd_reduce_min(b.span)*.17f);
    auto pair=joint::cut(joint::timber(O,b.span,bevel,face),holes,!quiet);
    if(!pair.piece||pair.piece->triangles.empty()||pair.piece->points.size()>5200)return {};
    ++notches.count;
    notches.piece=std::move(pair.piece);
    return pair.sliver;
}
}
// A following bite can be metres from the first. A detached cut has its
// own orientation and velocity even when the shelf carrying it topples.
void State::shave(Game& g,int index,V hit,V direction){
    auto& b=props[index];
    CarvingPtr split;
    switch(b.part){
        case P::Strut:case P::Pillar:case P::Leg:case P::Top:case P::Plank:
        case P::Tie:case P::Ruler:case P::Stone:case P::Bridge:
            split=engrave(b,hit,direction,g.size,g.relaxed);break;
        case P::Belt:case P::Balloon:return;
        default:split=nibble(g,b,hit,direction);
    }
    if(!split||split->triangles.empty())return;
    auto& rem=*std::min_element(splinters.begin(),splinters.end(),
        [](const auto& a,const auto& b){return a.born<b.born;});
    rem.patch=std::move(split);rem.born=g.time;
    rem.local=rem.patch->bounds.center();rem.p=b.toWorld(rem.local);
    rem.attitude=b.axes;
    rem.axis=unit(crossp(direction,Z)+random.box(.13f,.13f,.34f));
    rem.rate=random.rnd(5.6f,17.41f);
    rem.velocity=unit(-direction+random.box(.96f,.89f,.32f)+Z*.83f)*random.rnd(1.14f,2.55f);
    rem.length=.41f*simd_reduce_min(rem.patch->bounds.size());
    if(type(b.part).surface==Substance::Steel){rem.rate*=.67f;rem.velocity*=.78f;}
    if(g.relaxed){rem.rate*=.29f;rem.velocity*=.45f;}
}
}

