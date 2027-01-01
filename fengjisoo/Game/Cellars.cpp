#include "Play.hpp"

namespace alley::venture {
namespace {
// The first stops open onto the market, the last two overlook the boats.
// Pick distinct buildings by position, never by an index in a save file.
constexpr V corners[]={{11.32f,28.54f,0},{-11.32f,28.54f,0},{11.32f,43.32f,0},
    {-45.08f,30.52f,0},{-94,46,0},{-83,-21,0},{-20,-39,0},
    {51,-13,0},{86,54,0},{34.55f,74.64f,0}};
static_assert(std::size(corners)==stations);
constexpr int paint[]={0xc84232,0x288678,0xdf5836,0x2a7b64,0x3e6976,0xd98528,
    0x325362,0x9b4330,0x2e7874,0x275879};
const Mat iron(0x403e36,WornSteel,1.12f,.59f,.35f),brass(0xdfa151,BrightMetal,.88f,.31f,.55f),
    yellow(0xffb044,Lamp),bark(0x7d4630,Timber,.63f),shade(0x1c2926,Chalk);
M base(const Site& site){
    return trans(site.base+Z*.062f)*rx(descent(site.base.y))*rz(site.yaw)*scale(site.scale);
}
bool exposed(const Game& g,int j){
    auto& a=g.town[j];
    if(a.gone())return true;
    if(!a.removed)return false;
    const auto& pattern=g.cutPattern(j);
    auto left=pattern.full&~a.removed;
    if(!left)return true;
    // Both cheeks of the low entrance have to be clear to lift the cover.
    // The loss of a distant chimney alone cannot open a stairway.
    if(3*std::popcount(left)>2*std::popcount(pattern.full))return false;
    for(auto& part:pattern.fragments){
        if(!(part.bit&left))continue;
        const auto& b=part.bounds;
        if(b.l.z<1.69f&&b.h.z>.18f&&b.l.x<.82f&&b.h.x>-.82f&&b.h.y>-.83f&&b.l.y<1.14f)return false;
    }
    return true;
}
}
void Art::cellars(Scene& m){
    std::vector<uint8_t> used(m.sites.size());
    for(int tier=0;tier<3;tier++)for(int i=0;i<stations;i++){
        int site=-1;float best=1e8f;
        for(int j=0;j<int(m.sites.size());j++){
            auto& s=m.sites[j];K k=s.kind;
            if(used[j]||(k!=K::Home&&k!=K::Manor&&k!=K::Tower))continue;
            if(s.base.y>77.6f||s.scale<.78f)continue;
            float d=len2(xy(s.base-corners[i]));
            if(d<best){site=j;best=d;}
        }
        alternates[i][tier]=site;
        if(!tier)addresses[i]=site;
        if(site>=0)used[site]=1;
    }
    stairs=m.model([&]{
        // Enamel threshold laid over the grade. The deeper stair treads
        // recede into a dark well, like the cellars under the quay.
        m.shell(v(0,0,.092f),v(2.69f,2.81f,.214f),.22f,.051f,iron);
        m.shell(v(0,0,.203f),v(2.42f,2.54f,.035f),.113f,.011f,shade);
        for(float d:{-1.f,1.f}){
            m.block(v(d*1.123f,0,.267f),v(.096f,2.29f,.14f),brass,.022f);
            m.block(v(0,d*1.173f,.267f),v(2.31f,.096f,.14f),brass,.019f);
            m.block(v(d*1.081f,-.827f,.483f),v(.138f,.135f,.557f),iron,.024f);
            m.rod(v(d*.66f,1.176f,.354f),v(d*.96f,1.176f,.354f),.112f,brass,10,-1,true);
            for(int n=0;n<5;n++)
                m.ball(v(d*1.253f,n*.542f-1.084f,.211f),.041f,brass,6,3);
        }
        for(int n=0;n<6;n++){
            float w=1.918f-n*.198f,z=.353f-.021f*n;
            m.block(v(0,-1.112f+n*.239f,z),v(w,.237f,.047f),bark.tint(1.15f-n*.15f),.011f);
            m.block(v(0,-1.013f+n*.239f,z+.027f),v(w,.029f,.018f),brass.tint(1.15f-n*.19f));
        }
    });
    cover=m.model([&]{
        m.shell(v(0,-1.162f,.096f),v(2.362f,2.371f,.158f),.071f,.043f,iron);
        for(int n=0;n<7;n++){
            float x=(n-3)*.291f;
            m.block(v(x,-1.16f,.076f),v(.28f,2.162f,.269f),bark.tint(.87f+.093f*(n%4)),.018f);
        }
        for(float d:{-1.f,1.f}){
            m.block(v(0,-1.151f+.871f*d,.13f),v(2.21f,.114f,.231f),brass,.02f);
            m.block(v(d*.821f,-1.157f,-.074f),v(.079f,2.229f,.071f),brass,.016f);
        }
        m.ring(v(0,-1.924f,.277f),Z,.157f,.033f,brass,16,5);
        m.ring(v(0,-1.18f,-.082f),Z,.612f,.041f,brass,28,5);
    });
    post=m.model([&]{
        m.rod(O,Z*2.862f,.078f,bark,9,-1,true);
        for(float z:{.28f,2.662f})m.rod(Z*z,Z*(z+.132f),.108f,brass,10,-1,true);
        m.rod(v(0,0,2.74f),v(.87f,0,2.74f),.049f,iron,8);
        m.rod(Z*2.27f,v(.47f,0,2.72f),.036f,iron,7);
        m.rod(v(.651f,0,2.76f),v(.651f,0,2.58f),.015f,brass,5);
    });
    lantern=m.model([&]{
        m.ball(v(0,0,-.38f),v(.291f,.291f,.382f),Mat(0xff772d,Glow),12,7);
        for(int i=0;i<8;i++){
            V d=heading(i*tau/8);
            m.line({d*.121f-Z*.06f,d*.247f-Z*.201f,d*.298f-Z*.38f,
                d*.247f-Z*.559f,d*.121f-Z*.7f},.013f,brass,5);
        }
        for(float z:{-.084f,-.681f})m.rod(Z*z,Z*(z+.082f),.158f,iron,12,-1,true);
        m.rod(-Z*.74f,-Z*1.07f,.066f,Mat(0xda3d19,Enamel),7,.095f,true);
        m.ring(-Z*.379f,Z,.286f,.019f,yellow,16,5);
    });
    for(int i=0;i<stations;i++)plaques[i]=m.model([&]{
        m.shell(O,v(2.35f,.105f,.704f),.07f,.018f,Mat(paint[i],Enamel,.46f,.39f,.21f));
        for(float z:{-.29f,.29f})m.block(v(0,-.069f,z),v(2.191f,.022f,.042f),brass);
        m.letteringPanel(v(0,-.086f,0),X*1.942f,Z*.434f,Label(KitchenSign+i),0xffedbd);
    });
}
int State::house(const Game& g,int i)const{
    if(i<0||i>=stations)return -1;
    return outdoors()?blocks[i]:g.scene->circuit.addresses[i];
}
void State::doorways(Game& g,float dt){
    entrance=-1;
    if(g.inBay())return;
    float near=std::min(14.f,std::max(2.26f,g.size*.773f));
    float best=near*near;
    for(int i=0;i<stations;i++){
        int j=house(g,i);
        if(j<0)continue;
        auto& o=g.town[j];float& door=shutters[i];
        if(!door&&!exposed(g,j))continue;
        if(door<=0){
            if(o.gone()&&g.time-o.eaten>.87f)door=1;
            if(len2(xy(g.p-o.pos))<53.f*53.f&&door<1.f){
                g.emit(Sound::Ratchet,.33f,.81f,g.earPan(o.pos));
                g.emit(Sound::LightBell,.27f,1.07f+(i%3)*.096f,g.earPan(o.pos));
            }
        }
        door=std::min(1.f,door+dt*1.49f);
        if(outdoors()||door<.67f||g.sky()||g.p.z-g.floor(g.p)>g.size*.34f)continue;
        float d=len2(xy(g.p-o.pos));
        if(d>best)continue;
        best=d;entrance=i;
    }
    if(entrance>=0&&entrance!=offered){offered=entrance;nextChime=g.time;}
    if(entrance<0)offered=-1;
}
void State::drawDoors(const Game& g,Shot& out)const{
    if(g.inBay())return;
    const auto& kit=g.scene->circuit;
    for(int i=0;i<stations;i++){
        int j=house(g,i);
        if(j<0)continue;
        const auto& s=g.scene->sites[j];
        const auto& o=g.town[j];
        float d=len2(xy(g.p-o.pos));
        if(d>85*85)continue;
        M t=base(s);
        if(shutters[i]>0||o.gone()){
            float u=smooth(.0f,1.f,shutters[i]>0?shutters[i]:1.f);
            out.moving.add(kit.stairs,t);
            out.moving.add(kit.cover,t*trans(v(0,1.17f,.34f))*rx(-u*1.89f));
            if(d<47*47){
                out.moving.add(kit.post,t*trans(v(-1.09f,1.172f,.12f)));
                float sway=.109f*sinf(g.time*2.48f+i)+.211f*sinf(u*pi*3.f)*(1-u);
                out.moving.add(kit.lantern,t*trans(v(-.439f,1.172f,2.70f))*ry(sway));
                if(u>.56f)out.moving.add(kit.plaques[i],t*trans(v(0,1.063f,1.26f))*scale(.773f));
            }
            if(entrance==i||d<26*26){
                float phase=g.time*1.087f+i;
                for(float k:{0.f,.333f,.667f}){
                    float x=phase+k-floorf(phase+k);
                    out.moving.add(g.scene->fx[Glint],t*trans(heading(phase+k*tau)*.71f+
                        Z*(.35f+1.58f*x))*rz(x*tau)*scale(3.6f*sinf(pi*x)));
                }
            }
        }else if(outdoors()&&!o.removed&&d<64*64){
            V axis=s.base+Z*(s.half.z*2.f+.51f);
            M root=pose(axis,g.viewYaw);
            out.moving.add(kit.post,root);
            out.moving.add(kit.lantern,root*trans(v(.651f,0,2.58f))*ry(.153f*sinf(g.time*2.7f+i)));
            out.moving.add(kit.plaques[i],root*trans(Z*1.25f)*scale(1.24f));
        }
    }
}
}
