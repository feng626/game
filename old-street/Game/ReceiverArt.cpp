#include "Play.hpp"

namespace alley {
namespace {
using Polygon=std::vector<V>;
// Clip a patch against the bisector of a pair of threads. The two sides use the same
// coordinates. Adjacency follows the actual cut, including the slightly diagonal seams.
Polygon clip(const Polygon& sheet,V seed,V neighbor){
    Polygon result;
    V normal=neighbor-seed;
    float offset=dotp(normal,(seed+neighbor)*.5f);
    for(size_t i=0;i<sheet.size();i++){
        V a=sheet[i],b=sheet[(i+1)%sheet.size()];
        float da=dotp(normal,a)-offset,db=dotp(normal,b)-offset;
        if(da<=0)result.push_back(a);
        if((da<0)!=(db<0))result.push_back(mix(a,b,clamp(da/(da-db))));
    }
    return result;
}
// Sweep one continuous cotton jacket, including the two bends at the socket.
// A dark ply turns slowly through the red yarn. Floor contacts stay on the
// bottom of a ring instead of stepping up with the twist.
void clothLead(Builder& b,std::initializer_list<V> guide,Mat yarn){
    float run=0.f;
    // Ten crossing pairs per turn, just over five mm per repeat along the
    // wire. Close the jacket with the same point at a *different* U so
    // the last eighth never winds backwards. No extra triangles.
    yarn=yarn.edge(1.f);
    constexpr uint32_t sides=8, stride=sides+1;
    for(auto p=guide.begin();p!=guide.end();++p){
        V from=p==guide.begin()?O:*p-p[-1],to=p+1==guide.end()?O:p[1]-*p;
        V axis=unit(unit(from)+unit(to)),right=unit(crossp(Z,axis)),up=crossp(axis,right);
        run+=len(from);
        auto first=uint32_t(b.vertices.size());
        for(uint32_t j=0;j<=sides;j++){
            float a=tau*(j%sides)/sides;
            V n=right*cosf(a)+up*sinf(a);
            float dye=.96f+.104f*cosf(a-29.f*run);
            V2 winding=uv(10.f*j/sides,run*193.f)*yarn.tile;
            b.vertex(*p+n*.007f,n,winding,yarn.tint(dye),.69f+.31f*smooth(-1.f,-.18f,n.z));
        }
        if(p!=guide.begin())for(uint32_t j=0;j<sides;j++){
            auto l=first+j,r=l+1;
            b.quadI(l-stride,r-stride,r,l);
        }
        if(p+1==guide.end())b.at(basis(right,up,axis,*p),[&]{
            b.spin(O,{{.007f,0},{.0031f,.0005f}},yarn.tint(.71f).edge(0.f),8);
            b.spin(O,{{.0031f,.0005f},{0,.00056f}},steel(0xa66443,.69f),8);
        });
    }
}
}
void Scene::receiverArt(){
    constexpr float width=radio::half,height=radio::top;
    Mat amber(0xffb84e,Lamp),ivory=paint(0xffe4b1,.31f),type(0x653e24),
        wine=paint(0x982c1d,.284),rim=brass(0xbf8540),gold=brass(0xffce72),
        nut=steel(0xc5b191,.52),resin=lacquer(0x3a2018),wire=tire(0x331a13),
        walnut=wood(0x88411d,.447f),teak=wood(0xc97c39,.396),trim=paint(0x286255,.312),
        cloth(0xe6b465,Weave,.011f,.674f),fibre(0xffdc98,Straw,.043,.92f);
    receiverKnob=model([&]{
        rod(-Y*.042,Y*.019,.079f,trim,28,-1,true);
        ring(Y*.021,Y,.071,.009,gold,28,6);
        rod(Y*.022,Y*.055,.055f,resin,23,-1,true);
        ring(Y*.055,Y,.044,.005,rim,24,5);
        rod(Y*.057,Y*.057+Z*.041,.004,ivory,7);
        ball(Y*.059f+Z*.045f,.006f,amber,8,5);
    });
    Random rng{739932u};
    std::array<V,radio::patches> seeds;
    for(int j=0;j<radio::rows;j++)for(int i=0;i<radio::cols;i++){
        float x=-width+2*width*(i+rng.rnd(.183,.817))/radio::cols;
        float z=height*(j+rng.rnd(.195,.805))/radio::rows;
        seeds[j*radio::cols+i]=v(x,0,z);
    }
    // The cotton over the oval driver has faded. Dye the margins on the
    // existing vertices so the weave and the colour agree across every cut.
    auto fabricFace=[&](V a,V b,V c,V normal){
        uint32_t first=uint32_t(vertices.size());
        for(V q:{a,b,c}){
            Mat dyed=cloth;
            float r=len(v(.66f*q.x,0,q.z-.231f));
            // Sun-bleached outer face, honey coloured backing and a cool
            // shadow where the grille is pinched into the cabinet. All values
            // come from the unbroken fabric, so the tone travels with the scrap.
            float rimFade=smooth(.179f,.277f,r);
            int inside=blend(0xd6984d,cloth.col,smooth(.021f,.161f,q.z));
            dyed.col=normal.y<0?blend(inside,0x435f56,rimFade):blend(0xcaa979,0x516b60,rimFade);
            vertex(q,normal,flat(q,normal),dyed,1.f-.139f*rimFade);
        }
        triI(first,first+1,first+2);
    };
    // Lacing sits on the dark woven band in Street.metal. Only keep
    // stitches whose two needle holes belong to the same convex scrap.
    auto scrap=[&](V p){
        int id=0;
        for(int i=1;i<radio::patches;i++)if(len2(seeds[i]-p)<len2(seeds[id]-p))id=i;
        return id;
    };
    std::array<std::vector<std::pair<V,V>>,radio::patches> lacing;
    for(int i=0;i<11;i++)for(float step:{-.019f,.019f}){
        float a=(i+.6f)*tau/11.f+step;
        V center=v(.213f/.66f*cosf(a),0,.231f+.213f*sinf(a));
        V outward=unit(v(.66f*cosf(a),0,sinf(a)));
        V half=outward*(.008f+.001f*sinf(7.f*a))+crossp(-Y,outward)*.002f;
        V start=center-half,end=center+half;
        int id=scrap(start);
        if(id==scrap(end))lacing[id].emplace_back(start,end);
    }
    const int mend=scrap(v(0,0,.103f));
    // A pulled bundle leaves a single tooth and the matching hollow. Store
    // its three points for the other face, not a second approximation.
    struct Snag{int mate;V first,tip,last;};
    std::array<std::vector<Snag>,radio::patches> snags;
    auto cutBundle=[&](int n,int other,V a,V b){
        if(other<=n||n==mend||other==mend||!lacing[n].empty()||!lacing[other].empty())return;
        V mid=(a+b)*.5f,d=b-a;
        if(fabsf(mid.x)>.263f||mid.z>.299f||len2(d)<.031f*.031f)return;
        // Stay in the original XZ extents, between the moving cotton roots
        // at 32% and 64% of the seam in either direction.
        float depth=std::min({.0048f,.083f*len(d),.22f*fabsf(d.x),.22f*fabsf(d.z)});
        if(depth<.00135f)return;
        V l=mix(a,b,.384f),r=mix(a,b,.616f);
        V tip=mid+unit(crossp(Y,d))*((n+other*3)%5<2?depth:-depth);
        // An obtuse corner can put the seed well to one side of the cut.
        // Require both triangle fans to remain front facing.
        auto clear=[&](V p,V q){
            return crossp(p-seeds[n],q-seeds[n]).y<-.000008f &&
                   crossp(p-seeds[other],q-seeds[other]).y>.000008f;
        };
        if(!clear(l,tip)||!clear(tip,r))return;
        snags[n].push_back({other,l,tip,r});
        snags[other].push_back({n,r,tip,l});
    };
    for(int n=0;n<radio::patches;n++){
        Polygon sheet={v(-width,0,0),v(width,0,0),v(width,0,height),v(-width,0,height)};
        V seed=seeds[n];
        for(int j=0;j<radio::patches;j++)if(j!=n&&len2(seeds[j]-seed)<.149f)
            sheet=clip(sheet,seed,seeds[j]);
        auto& cut=grille[n];
        cut.center=seed;
        cut.mesh=model([&]{
            const V gap=Y*.0031f;
            for(size_t k=0;k<sheet.size();k++){
                V a=sheet[k],b=sheet[(k+1)%sheet.size()];
                cut.bounds.add(a);
                if(len2(b-a)<.000000006f)continue;
                V mid=(a+b)*.5f;
                int other=-1;
                if(fabsf(mid.x)>width-.0001f||mid.z>height-.0001f)cut.edge=true;
                else{
                    float nearest=.000003f;
                    for(int j=0;j<radio::patches;j++)if(j!=n){
                        float d=fabsf(len2(mid-seeds[j])-len2(mid-seed));
                        if(d<nearest){other=j;nearest=d;}
                    }
                    if(other>=0){
                        cut.adjacent.push_back(other);
                        cut.seams.emplace_back(a,b);
                    }
                }
                auto span=[&](V l,V r,bool exposed){
                    fabricFace(seed-gap,l-gap,r-gap,-Y);
                    fabricFace(seed+gap,r+gap,l+gap,Y);
                    V out=unit(crossp(Y,r-l));
                    Mat edge=fibre,core=fibre;
                    edge.col=blend(0x7e4328,0xb0713f,fabsf(out.x));
                    if(exposed){
                        edge.col=blend(edge.col,0xd29d61,.68f);
                        core.col=0xffeaba;
                    }
                    uint32_t first=vertex(l-gap,out,flat(l-gap,out),edge);
                    vertex(l+gap,out,flat(l+gap,out),core);
                    vertex(r+gap,out,flat(r+gap,out),core);
                    vertex(r-gap,out,flat(r-gap,out),edge);
                    quadI(first,first+1,first+2,first+3);
                };
                cutBundle(n,other,a,b);
                V start=a;
                for(const auto& s:snags[n])if(s.mate==other){
                    span(a,s.first,false);
                    span(s.first,s.tip,true);
                    span(s.tip,s.last,true);
                    start=s.last;
                    break;
                }
                span(start,b,false);
                // The sewn upper edge turns around a row of brass knuckles.
                // Each one belongs to its own scrap, including on a high bite.
                if(a.z>height-.0001f&&b.z>height-.0001f&&fabsf(a.x-b.x)>.006f){
                    V pin=Z*.008f;
                    float h=.5f*len(b-a)-.00025f,shoulder=h-.0016f;
                    at(along(a-pin,b-pin),[&]{
                        // Rolled ends expose the darker pin only at a break.
                        spin(O,{{.0064f,-h},{.0102f,-shoulder},{.0102f,shoulder},{.0064f,h}},
                             n%3?rim:nut,8);
                        for(float s:{-1.f,1.f}){
                            V p=Z*(s*h);
                            for(int j=0;j<8;j++)
                                tri(p,p+across(-s*tau*j/8)*.0064f,
                                    p+across(-s*tau*(j+1)/8)*.0064f,wire,Z*s);
                        }
                    });
                }
            }
            for(const auto& [a,b]:lacing[n])
                line({a-Y*.002f,(a+b)*.5f-Y*.006f,b-Y*.002f},.0022f,fibre,5);
            if(n==mend){
                // Clip the needle holes to the same convex scrap as the fold.
                V home=mix(v(0,0,.103f),seed,.4f);
                V up=unit(v(.25f,0,1)),across=crossp(Y,up);
                auto needle=[&](V d){
                    float t=1.f;
                    for(size_t k=0;k<sheet.size();k++){
                        V a=sheet[k],out=crossp(Y,sheet[(k+1)%sheet.size()]-a);
                        float q=dotp(out,d);
                        if(q>1.e-9f)t=std::min(t,.9f*dotp(a-home,out)/q);
                    }
                    return home+d*clamp(t)-Y*.0022f;
                };
                V lo=needle(-up*.031f),hi=needle(up*.035f);
                V l=needle(-across*.025f),r=needle(across*.023f);
                V left=mix(l,home,.56f)-Y*.0065f,right=mix(r,home,.69f)-Y*.006f;
                Mat fold(0x64361e,Straw,.046f,.92f),yarn(0xa12a17,Straw,.028f,.88f);
                tri(l,lo,left,fibre);tri(l,left,hi,fibre);
                tri(left,lo,right,fold);tri(left,right,hi,fold);
                tri(right,lo,r,fibre.tint(.74f));tri(right,r,hi,fibre.tint(.74f));
                // Two uneven cross stitches with one strand over the other.
                // Keep both loose ends on the knot, clear of the fold.
                auto stitch=[&](V a,V b,bool over){
                    V knot=mix(a,b,.5f)-Y*(over?.0121f:.0069f);
                    line({a,knot,b},.00255f,over?yarn.tint(1.14f):yarn,5);
                    return knot;
                };
                stitch(mix(l,lo,.57f),r,false);
                stitch(l,mix(r,lo,.48f),true);
                stitch(l,mix(r,hi,.44f),false);
                V knot=stitch(mix(l,hi,.59f),r,true);
                line({knot,knot+v(-.006f,-.003f,.008f),knot+v(-.013f,-.006f,.007f),
                      knot+v(-.018f,-.006f,-.005f)},.0024f,yarn,5);
                rod(knot,knot+v(.011f,-.003f,.012f),.0019f,fibre,4,.00096f);
            }
        });
    }
    grilleWhole=joined(grille.front().mesh,grille.back().mesh);
    for(int k=0;k<2;k++)cotton[k]=model([&]{
        // Both halves are stretched independently between the bite and the
        // cloth. Keep round ends centred at +/- .5 and tease out one ply.
        Mat yarn=k?fibre:Mat(0x995333,Straw,.048f,.921f);
        V loop[3][5];
        uint32_t first=uint32_t(vertices.size());
        for(int h=0;h<3;h++){
            float twist=(k?1.f:-1.f)*(.27f*h+.14f);
            for(int j=0;j<5;j++){
                float t=tau*j/5+twist;
                V n=v(cosf(t),sinf(t));
                float r=h==1?(j==0?.00183f:.00126f):.00096f;
                Mat ply=yarn;
                if(!j)ply.col=k?0xffeac4:0xe1a462;
                loop[h][j]=n*r+Z*(.5f*h-.5f);
                vertex(loop[h][j],n,uv(.0014f*j,.009f*h),ply);
            }
            if(h)for(int j=0;j<5;j++){
                uint32_t a=first+5*h+j,b=first+5*h+(j+1)%5;
                quadI(a-5,b-5,b,a);
            }
        }
        for(int j=1;j<=3;j++){
            tri(loop[0][0],loop[0][j+1],loop[0][j],yarn,-Z);
            tri(loop[2][0],loop[2][j],loop[2][j+1],yarn,Z);
        }
    });
    // The back has been removed for repair. Capacitors and tuning valves frame the
    // opening but leave a second way out along the red cloth wire.
    for(int side:{-1,1})receiverSide[side>0]=model([&]{
        float s=float(side);
        float x=(width+.019f)*s;
        block(v(x,-.387,.314),v(.043,.811,.622),walnut.rotUV(),.013);
        // The green replacement can grounds to the folded shield through
        // its short black jumper. Keep the original wood former on the left.
        Mat liner=side>0?Mat(0x607775,WornSteel,.46f,.64f,.21f):teak.tint(.918f);
        block(v(x-.024*s,-.381,.284),v(.009,.729,.437),liner,.004f);
        if(side>0){
            for(float z:{.075f,.493f})
                block(v(.502f,-.397f,z),v(.009f,.684f,.008f),liner.tint(.83f),.002f);
        }
        // The wheel rotates about Y in Receiver.cpp. Fix its bearing to the
        // side that is actually being removed, behind the moving teeth.
        V shaft=v(.427f*s,-.203f,.482f);
        block(shaft+v(.035f*s,.044f,0),v(.093f,.013f,.034f),liner.tint(.82f),.002f);
        rod(shaft+Y*.011f,shaft+Y*.042f,.0107f,wire,10);
        at(trans(shaft)*rx(-pi*.5f),[&]{
            spin(O,{{.0107f,.021f},{.019f,.024f},{.019f,.038f}},nut,10);
        });
        for(float y:{-.762f,-.033f}){
            block(v(x-.033*s,y,.313),v(.033,.048,.592),trim,.006);
            for(float z:{.066f,.512f}){
                if(y>-.1f&&z<.1f)continue; // Enclosed by the lower cheek below.
                V q=v(x-.055*s,y,z);
                rod(q+X*.014*s,q-X*.002*s,.014,rim,14,-1,true);
                block(q-X*.002*s,v(.002,.004,.02),wire,.001);
            }
        }
        // Recessed walnut cheeks clamp the speaker cloth to the green
        // case uprights. Keep the entire assembly outside the .411 m lane.
        block(v(.458f*s,-.028f,.255f),v(.092f,.048f,.506f),walnut.rotUV().pan(.21f*s,0),.006f);
        block(v(.42f*s,-.051f,.255f),v(.015f,.011f,.505f),teak.rotUV(),.003f);
        block(v(.429f*s,-.053f,.255f),v(.003f,.004f,.498f),rim);
        for(float z:{.103f,.329f}){
            V q=v(.454f*s,-.052f,z);
            at(trans(q)*rx(.5f*pi)*rz(2.41f*s+z*7.f),[&]{
                cyl(Z*.002f,.025f,.006f,wire,16);
                spin(O,{{.023f,.005f},{.021f,.009f},{.014f,.009f}},rim,16);
                // Two raised halves leave a recessed slot over the dark washer.
                for(float angle:{0.f,pi})at(rz(angle),[&]{
                    V foot=v(0,.002f,.005f),cap=foot+Z*.009f;
                    auto edge=[](float t){return v(cosf(t),.88f*sinf(t));};
                    for(int i=0;i<8;i++){
                        V a=edge(i*pi/8),b=edge((i+1)*pi/8);
                        quad(foot+a*.016f,foot+b*.016f,cap+b*.012f,cap+a*.012f,nut);
                        tri(cap,cap+a*.012f,cap+b*.012f,nut,Z);
                    }
                    quad(foot-X*.016f,foot+X*.016f,cap+X*.012f,cap-X*.012f,rim.tint(.57f));
                });
            });
        }
        // A cloth-insulated lead runs from each upper lug into the first
        // valve socket. The ferrule seats under the screw head.
        V lug=v(.449f*s,-.058f,.317f),end=v(.437f*s,-.066f,.287f);
        beam(lug,end,.013f,.002f,rim,0,Y);
        rod(end+v(.003f*s,.001f,.009f),end-Z*.009f,.009f,nut,9,.008f,true);
        line({end,v(.426f*s,-.075f,.25f),v(.422f*s,-.083f,.211f),
              v(.426f*s,-.095f,.166f),v(.435f*s,-.112f,.126f),v(.446f*s,-.132f,.097f)},
             .0064f,Mat(side<0?0xb33822:0x354341,Straw,.058f,.81f),8);
        Mat foot=side>0?lacquer(0x263833,.452f):lacquer(0x40231c,.43f);
        block(v(x-.062*s,-.36,.034),v(.139,.547,.065),foot.edge(.32f),.005);
        constexpr float shortValve=.207f;
        for(int i=0;i<3;i++){
            V a=v(x-.074*s,-.169-i*.199,.065);
            float t=.259f+(i==1?.064f:side>0?.001f:-.023f);
            if(side>0&&i==0)t=shortValve;
            cyl(a+Z*.021,.061,.043,resin,18,.005f);
            for(int k=0;k<7;k++){
                V d=heading(k*tau/7);
                rod(a+Z*.006+d*.053,a+Z*.059+d*.055,.0038,nut,6);
            }
            ring(a+Z*.043,Z,.052,.0035,gold,25,6);
            if(side>0&&i==1){
                // The right bank has been serviced. A squat filter can sits in
                // the old socket, its jumper soldered to the shorter valve.
                spin(a,{{.04f,.042f},{.045f,.053f},{.045f,.187f},{.042f,.198f},{0,.198f}},
                     lacquer(0x2b675e,.49f).edge(.24f),24);
                for(float z:{.058f,.188f})ring(a+Z*z,Z,.044f,.0036f,nut,24,5);
                cyl(a+Z*.199f,.036f,.009f,resin,18,.002f);
                V post=a+v(-.018f,.007f,.205f),earth=a+v(.019f,-.008f,.205f);
                for(V q:{post,earth})cyl(q,.008f,.022f,nut,10,.001f);
                line({post+Z*.008f,a+v(-.023f,.014f,.246f),a+v(-.029f,.043f,.269f),
                      a+v(-.027f,.087f,.279f),a+v(-.017f,.147f,.274f),a+v(-.006f,.186f,.252f),
                      a+v(0,.199f,shortValve+.012f)},.0057f,Mat(0xad4226,Straw,.06f,.82f),8);
                line({earth+Z*.008f,a+v(.023f,-.021f,.232f),a+v(.037f,-.045f,.232f),
                      a+v(.047f,-.051f,.223f)},.0047f,wire,7);
                rod(a+v(.039f,-.051f,.223f),a+v(.05f,-.051f,.223f),.011f,rim,9,-1,true);

                // A skewed paper band and pencilled 07 follow the cylinder.
                // The lower corner has torn off. Leave the central grille clear.
                Mat paper(0xdfb879,Straw,.13f,.87f),ink(0x633227,Solid,.18f,.84f);
                auto label=[&](float u,float z,float r=.047f){
                    float phi=u-1.06f;
                    return a+v(r*sinf(phi),-r*cosf(phi),.124f+.005f*u+z);
                };
                for(int j=-8;j<8;j++){
                    float l=j*.15f,h=l+.15f;
                    quad(label(l,-.033f,.046f),label(h,j==7?-.016f:-.033f,.046f),
                         label(h,.033f,.046f),label(l,.033f,.046f),paper);
                }
                auto oval=[&](int j,float radius){
                    float t=tau*j/12;
                    return label(-.335f+radius*.262f*cosf(t)+.041f*sinf(t),radius*.018f*sinf(t));
                };
                for(int j=0;j<12;j++)quad(oval(j,1),oval(j+1,1),oval(j+1,.65f),oval(j,.65f),ink);
                for(int j=0;j<3;j++){
                    float u=.073f+.184f*j;
                    quad(label(u,.012f),label(u+.184f,.012f),label(u+.184f,.018f),label(u,.018f),ink);
                    float r=.276f+.116f*j,z=-.018f+.01f*j;
                    quad(label(r-.131f,z),label(r,z),label(r+.116f,z+.01f),label(r-.015f,z+.01f),ink);
                }
            }else if(i==1){
                // Seat the coil inside the old end caps, clear of the lining and lead.
                // Carry the wire between the two packs on the back of the paper sleeve.
                constexpr int steps=22,around=6;
                constexpr float radius=.0405f,pitch=.0096f,gap=.022f,span=.4f;
                rod(a+Z*.067f,a+Z*.265f,.037f,Mat(0x603723,Solid,1,.84f),steps);
                spin(a,{{.0365f,.186f},{.039f,.188f},{.039f,.205f},{.0365f,.207f}},
                     Mat(0xb28b59,Straw,.144f,.88f),steps);
                for(int j=0;j<=18*steps;j++){
                    float turn=float(j)/steps,theta=.5f*pi+tau*(j%steps)/steps;
                    float u=clamp((turn-11.8f)/span),rise=u*u*(3-2*u);
                    V radial=v(cosf(theta),sinf(theta)),tangent=crossp(Z,radial);
                    float slope=pitch+6*gap/span*u*(1-u);
                    V up=unit(Z*(radius*tau)-tangent*slope);
                    V p=a+radial*radius+Z*(.0695f+pitch*turn+gap*rise);
                    Mat copper(blend(0xbf6030,0x9e4526,rise),Solid,1,.48f,.53f);
                    uint32_t base=uint32_t(vertices.size());
                    for(int k=0;k<around;k++){
                        float t=tau*k/around;
                        V n=radial*cosf(t)+up*sinf(t);
                        vertex(p+n*.00445f,n,uv(turn,float(k)/around),copper,.86f+.14f*cosf(t));
                    }
                    if(j)for(int k=0;k<around;k++){
                        auto l=base+k,r=base+(k+1)%around;
                        quadI(l-around,l,r,r-around);
                    }
                }
                // Fold a saddle around the lead and seat both feet in the former.
                V high=a+v(.046f,0,.29f),low=a+v(.056f,-.048f,.14f);
                V seat=mix(high,low,.091f/.15f),axis=unit(high-low);
                V across=unit(crossp(axis,xy(seat-a)));
                at(basis(crossp(across,axis),across,axis,seat),[&]{
                    Mat strap(0x987249,WornSteel,.17f,.58f,.35f);
                    auto bend=[](int k,float r){
                        float t=pi*(clamp(k/6.f)-.5f);
                        return v(r*cosf(t)-(k<0||k>6?.0265f:0),r*sinf(t));
                    };
                    V h=Z*.0052f;
                    for(int k=-1;k<=6;k++){
                        V l=bend(k,.0058f),r=bend(k+1,.0058f),p=bend(k,.0031f),q=bend(k+1,.0031f);
                        quad(l-h,r-h,r+h,l+h,strap);quad(q-h,p-h,p+h,q+h,strap);
                        quad(l+h,r+h,q+h,p+h,strap);quad(p-h,q-h,r-h,l-h,strap);
                    }
                });
                for(float z:{.064f,.27f})cyl(a+Z*z,.058,.022,trim,18,.004);
                line({a+Z*.274,a+Z*.29-X*s*.046,a+v(-.056*s,-.048,.14),a+v(-.02*s,-.146,.061)},.0036,brass(0xe7762d),6);
            }else{
                // Smoked valve glass. The full edge byte plus this finish
                // selects the cabinet reflection only (0xff3d5110).
                const float low=.083f,high=float(t-.066);
                size_t beginGlass=vertices.size();
                Mat glass=Mat(0x733b19,Glass,1,.32f,.24f).edge(1.f);
                spin(a,{{.039,.043},{.05,.061},{.052,.073},{.052,t-.059f},
                        {.049f,t-.042f},{.042,t-.025f},{.024,t-.009f},{.007,t},{0,t+.006f}},glass,32);
                for(size_t j=beginGlass;j<vertices.size();++j){
                    auto& g=vertices[j];
                    V d=v(g.p.x,g.p.y,g.p.z)-a;
                    float radius=len(xy(d));
                    // Rounded shoulder and a small return towards the socket.
                    float nz=.97f*smooth(t-.064f,t+.015f,d.z)-.57f*(1.f-smooth(.041f,.083f,d.z));
                    V N=radius>.001f?xy(d)*(sqrtf(1.f-nz*nz)/radius)+Z*nz:Z;
                    g.n={N.x,N.y,N.z};
                    // At the glass surface, convert a depth of one radius
                    // into heater units. The serviced tube is shorter.
                    g.uv=uv(.052f/(high-low),(d.z-low)/(high-low));
                }
                // Two thin bands clamp the mica cage. The winding is
                // seen through the glass and runs behind these clips.
                auto patina=brass(0xb88149);
                for(float z:{low-.005f,high+.001f}){
                    spin(a,{{.051f,z-.003f},{.0533f,z-.002f},{.0533f,z+.002f},{.051f,z+.003f}},patina,28);
                }
                for(int k=0;k<3;k++){
                    V h=heading(k*tau/3+.21f*s);
                    V q=a+h*.05225f;
                    rod(q+Z*(low-.005f),q+Z*high,.00156f,patina,5);
                    rod(q+Z*(low-.002f),q+Z*(low+.005f),.0033f,nut,7,-1,true);
                }
                ring(a+Z*(t-.058),Z,.052,.0031,nut,28,5);
                cyl(a+Z*(t+.006),.014,.022,resin,16,.004);
                spin(a,{{.014f,t+.004f},{.015f,t+.005f},{.015f,t+.009f},{.014f,t+.01f}},gold,16);
                if(side>0&&i==0)continue; // Wired to the replacement can above.
                line({a+Z*t,a+v(.016*s,.014,t+.059),a+v(.057*s,.023,t+.078),a+v(.072*s,.045,.418)},.0064,wire,7);
            }
        }
        for(int j=0;j<4;j++){
            // Axial resistors. Enamel and colour bands share one surface.
            // Bend the tinned ends back into tabs on the wooden lining.
            V p=v(x-.048f*s,-.12f-.151f*j,.422f);
            at(trans(p)*rx(.5f*pi),[&]{
                Mat body=paint(j%2?0x99724a:0x547365,.55f);
                constexpr float cut[]={.011f,.023f,.033f,.042f,.052f,.061f,.071f,.091f,.1f,.107f};
                Mat band[]={body,resin,body,j%2?wire:wine,body,j%2?wine:resin,body,rim,body};
                for(int k=0;k<9;k++)spin(O,{{.016f,cut[k]},{.016f,cut[k+1]}},band[k],8);
                spin(O,{{.0026f,0},{.012f,.003f},{.016f,.011f}},nut,8);
                spin(O,{{.016f,.107f},{.012f,.115f},{.0026f,.118f}},nut,8);
                for(float sign:{-1.f,1.f}){
                    V a=Z*(sign<0?0.f:.118f),bend=a+Z*(sign*.009f);
                    line({a-Z*(sign*.001f),bend+X*(s*.003f),bend+X*(s*.023f)},.0027f,nut,5);
                    block(bend+X*(s*.021f),v(.009f,.016f,.014f),rim);
                }
            });
        }
        // The red lead exits the socket skirt below the glass. The green
        // return enters a grommet in the plinth. Both leave with their side.
        V plug=side<0?v(-.402f,-.182f,.086f):v(.402f,-.176f,.037f);
        at(trans(plug)*ry(-s*pi*.5f),[&]{
            spin(O,{{.013f,-.004f},{.013f,.001f},{.0116f,.004f},{.0087f,.004f}},rim,10);
            spin(O,{{.0087f,.004f},{.0087f,.009f},{.0068f,.011f}},wire,8);
        });
        if(side>0){
            V lo=v(.386f,-.343f,.01f),hi=v(.386f,-.397f,.01f);
            clothLead(*this,{plug,v(.388f,-.176f,.037f),v(.379f,-.181f,.033f),
                      v(.375f,-.198f,.021f),v(.377f,-.219f,.011f),v(.383f,-.26f,.0071f),
                      v(.385f,-.287f,.0071f),v(.386f,-.321f,.0071f),lo,hi,
                      v(.386f,-.42f,.0071f),v(.389f,-.551f,.0071f),v(.382f,-.693f,.0071f),
                      v(.36f,-.823f,.0071f),v(.361f,-.958f,.0071f)},Mat(0x304d44,Straw,.059f,.81f));
            at(along(lo,hi),[&]{
                Mat tape(0xc39a67,Straw,.029f,.85f);
                spin(O,{{.0068f,-.027f},{.0093f,-.024f},{.0093f,.006f}},tape,8);
                spin(O,{{.0093f,.006f},{.0099f,.007f},{.0099f,.024f},{.0068f,.027f}},tape.tint(.83f),8);
            });
        }else{
            clothLead(*this,{plug,v(-.386f,-.182f,.086f),v(-.374f,-.188f,.081f),
                      v(-.366f,-.203f,.064f),v(-.363f,-.231f,.037f),v(-.366f,-.263f,.018f),
                      v(-.371f,-.308f,.0071f),v(-.36f,-.389f,.0071f),v(-.35f,-.464f,.0071f),
                      v(-.356f,-.527f,.0071f),v(-.378f,-.603f,.0071f),v(-.402f,-.69f,.0071f),
                      v(-.414f,-.768f,.0071f),v(-.404f,-.856f,.0071f),v(-.36f,-.958f,.0071f)},
                      Mat(0xc94d2c,Straw,.059f,.81f));
        }
    });
    dial=model([&]{
        block(v(0,-.376,.627),v(1.126,.84,.063),walnut,.014);
        for(float side:{-1.f,1.f}){
            block(v(0,.023*side,.56),v(1.099,.047,.119),trim,.008);
            block(v(0,.052*side,.562),v(.766,.022,.067),rim,.006);
            // Shade the recessed dial under its brass hood. The enamel marks
            // sit on the glass instead of being separate blocks casting shadows.
            size_t windowStart=vertices.size();
            block(v(0,.066*side,.562),v(.742,.008,.055),Mat(0x847451,Lamp),.003);
            for(size_t i=windowStart;i<vertices.size();i++){
                auto& face=vertices[i];
                int shade=blend(0x827651,0x746344,smooth(.54f,.588f,face.p.z));
                face.color=(face.color&0xff000000u)|uint32_t(shade);
            }
            auto print=[&](float x,float z,float w,float h,Mat m){
                V at=v(x,.07052f*side,z),u=-X*(w*.5f*side),t=Z*(h*.5f);
                quad(at-u-t,at+u-t,at+u+t,at-u+t,m,Y*side);
            };
            Mat band(0x30554b),oxide(0xa53623);
            for(int k=-28;k<=28;k++){
                float x=k*.0127f;
                bool longMark=k%7==0;
                float length=longMark?.024f:k%2?.011f:.016f;
                print(x,.583f-length*.5f,longMark?.0031f:.002f,length,longMark?band:type);
                if(longMark)print(x,.553f,.012f,.0035f,k==-14||k==7?oxide:band);
            }
            print(0,.545f,.721f,.002f,type);
            block(v(0,.071f*side,.588f),v(.726f,.0038f,.004f),rim);
            for(float k:{-.436f,.436f}){
                V a=v(k,0,.56);
                rod(a,a+Y*.073f*side,.052,wire,24,-1,true);
                ring(a+Y*.073*side,Y,.048,.004,rim,25,6);
                for(int i=0;i<29;i++){
                    float t=tau*i/29;
                    V q=a+v(.05*cosf(t),.048*side,.05*sinf(t));
                    rod(q,q+Y*.022f*side,.003,resin,5);
                }
                beam(a+Y*.077*side,a+v(-.016,.077*side,.031),.006,.004,ivory);
            }
            for(float z:{.497f,.616f})block(v(0,side*.053,z),v(1.054,.009,.01),gold,.002);
        }
        // Three cloth leads return into the timber. Fold keeper straps
        // under the runs, leaving the tuning scale unobstructed below.
        for(int j=-1;j<=1;j++){
            float y=-.367f+j*.204f;
            Mat braid(j?0x3c2921:0x793021,Straw,.042f,.79f);
            line({v(-.465f,y,.601f),v(-.44f,y,.589f),v(.44f,y,.589f),v(.465f,y,.601f)},.0037f,braid,7);
            for(int s:{-1,1}){
                V a=v(s*(.244f+.025f*j),y,.5844f),edge=Y*.0053f;
                V leg=Y*.019f,h=Z*.0125f;
                Mat keeper(0x88643d,WornSteel,.16f,.58f,.38f);
                beam(a-leg+h,a-edge,.0025f,.014f,keeper,0,X);
                beam(a-edge,a+edge,.0025f,.014f,keeper,0,X);
                beam(a+edge,a+leg+h,.0025f,.014f,keeper,0,X);
            }
        }
    });
    tuner=model([&]{
        for(int side:{-1,1}){
            V q=Y*(.074f*side);
            block(q+Z*.026f,v(.021f,.006f,.009f),rim,.0015f);
            block(q-Z*.0015f,v(.0068f,.0034f,.049f),lacquer(0xbd351c,.53f));
            V p=q+Y*(side*.0033f)+Z*.026f,u=-X*(side*.0064f),h=Z*.0011f;
            quad(p-u-h,p+u-h,p+u+h,p-u+h,wire,Y*side);
        }
    });
    spindle=model([&]{
        at(rx(pi*.5f),[&]{
            // A continuous ten-tooth stamping. The front edge is filed bright,
            // with one shorter tooth where a burr has been ground off.
            spin(O,{{0,-.016f},{.039f,-.016f},{.039f,.024f},{.036f,.027f},
                    {.029f,.027f},{.026f,.024f},{.014f,.024f}},rim,20);
            spin(O,{{.014f,.024f},{.014f,.033f},{.011f,.036f},{0,.036f}},resin,16);
            Mat stock(0x9e6034,WornSteel,.16f,.53f,.48f);
            auto outline=[](int k){
                constexpr float phase[]={-.26f,-.145f,.145f,.26f};
                float a=(k/4+phase[k%4])*tau/10;
                V d=v(cosf(a),sinf(a));
                float r=k%4==1||k%4==2?(k/4==3?.057f:.06f):.042f;
                return std::array<V,5>{d*.037f+Z*.022f,d*(r-.0018f)+Z*.022f,
                                        d*r+Z*.020f,d*r-Z*.011f,d*.037f-Z*.011f};
            };
            auto a=outline(0);
            for(int j=0;j<40;j++){
                auto b=outline((j+1)%40);
                quad(a[0],a[1],b[1],b[0],stock,Z);
                quad(a[1],a[2],b[2],b[1],j%4==1?gold:rim);
                quad(a[2],a[3],b[3],b[2],j%4==1?rim:stock.tint(.78f));
                quad(a[3],a[4],b[4],b[3],stock,-Z);
                a=b;
            }
            V p=Z*.0364f,u=X*.0077f,t=Y*.0015f;
            quad(p-u-t,p+u-t,p+u+t,p-u+t,nut,Z);
        });
    });
}
}
