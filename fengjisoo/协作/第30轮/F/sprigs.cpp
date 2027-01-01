// CPU samples of material expressions only. check.py copies the actual model
// loops, the hash, both sprigs, both colour and light blocks into this TU.
#include "Day.hpp"
#include "Town.hpp"
using std::min;
using std::max;
using std::abs;
using std::sin;
using std::cos;
float fract(float a){return a-floorf(a);}
V2 abs(V2 p){return simd_abs(p);}
V2 simd_floor(V2 p){return uv(floorf(p.x),floorf(p.y));}
V simd_floor(V p){return v(floorf(p.x),floorf(p.y),floorf(p.z));}
V2 fract(V2 a){return a-simd_floor(a);}
V fract(V a){return a-simd_floor(a);}
float length(V a){return len(a);}
float rsqrt(float x){return 1.f/sqrtf(x);}
using std::sqrt;
constexpr unsigned cage=0xed00ce11u,tip=0xb700c611u;
struct In {V4 local; V2 uv; unsigned params;};
struct Tone {V c;float rough;};
/*NOISE*/
/*OLD_FIELD*/
/*NEW_FIELD*/
Tone stain(bool fix,In in,V c,float step,V2 width=uv(0,0)) {
    float rough=float((in.params>>8)&255)/255.f;
    unsigned kind=in.params&255u;
    V dp1=X*step,dp2=Z*step;
    V2 d1=uv(width.x,0.f),d2=uv(0.f,width.y);

    if (fix){
        /*NEW_STAIN*/
    }else{
        /*OLD_STAIN*/
    }
    return {c,rough};
}
V leafLight(bool fix,In in,V N,V L,float shadow,Light beam) {
    V key=v(3.68,3.04,2.19),albedo=beam.albedo,hdr=beam.hdr;
    unsigned kind=in.params&255u;
    if(fix){
        /*NEW_LIGHT*/
    }else{
        /*OLD_LIGHT*/
    }
    return hdr;
}
struct Shrub:Builder{
    void build(bool high){
        begin();
        if(!high)xf=scale(propSize(Body::TeaRow));
        Mat yellow=Mat(0xffc02a,Glaze,.26,.32),white=Mat(0xfff0c7,Glaze);
        /*LEAF*/
        switch(Body::TeaRow){
        /*GROVE*/
        default:assert(false);
        }
        finish();
    }
};
V xyz(Vertex a){return v(a.p.x,a.p.y,a.p.z);}
V normal(Vertex a){return v(a.n.x,a.n.y,a.n.z);}
In surface(V p,unsigned bits,V2 t=uv(.31f,.84f)){
    return {w4(p,(bits>>24)/255.f),t,bits};
}
constexpr float spacing=.0049f;
constexpr V dim=propSize(Body::TeaRow);
struct Sample{V rgb;float y,rough,trans,glint;};
Sample spot(bool fix,In in,V c,V N,V eye,float shadow=1.f,float step=spacing,V l=sun,V2 width=uv(0,0),float vignette=.98f) {
    auto [pigment,rough]=stain(fix,in,c,step,width);
    assert(simd_reduce_min(pigment)>0 && rough>0 && rough<=1);
    auto beam=lighting(pigment,N,eye,l,shadow,1.f,rough);
    V hdr=leafLight(fix,in,N,l,shadow,beam);
    V out=displayed(hdr,vignette);
    assert(std::isfinite(y8(out)));
    float trans=y8(hdr-.86f*beam.hdr);
    return {out,y8(out),rough,trans,y8(beam.reflection)};
}
struct Stats{
    Range r,g,b,y,yellow,rough,trans,glint;
    std::vector<float> values;
    void add(Sample a){
        r.add(a.rgb.x);g.add(a.rgb.y);b.add(a.rgb.z);y.add(a.y);
        yellow.add(a.rgb.x>=180 && a.rgb.y>=190);rough.add(a.rough);glint.add(a.glint);trans.add(a.trans);
        values.push_back(a.y);
    }
    void print(const char *name,bool fix){
        std::sort(values.begin(),values.end());
        auto p=[&](float a){return values[size_t((values.size()-1)*a)];};
        printf("lit %-12s %s n %5d RGB %5.1f/%5.1f/%5.1f Y %6.2f sd %5.2f p10..90 %6.2f..%6.2f yellow %5.1f%% rough %.3f..%.3f trans %.4f env %.4f\n",
            name,fix?"new":"old",y.n,r.avg(),g.avg(),b.avg(),y.avg(),y.sd(),p(.1),p(.9),100*yellow.avg(),rough.lo,rough.hi,trans.avg(),glint.avg());
    }
};
void marker(){
    printf("dim %.3f %.3f %.3f\n",dim.x,dim.y,dim.z);
    for(bool high:{true,false}){
        Shrub h;h.build(high);
        int count[4]={};
        for(size_t i=0;i<h.indices.size();i+=3){
            auto a=h.vertices[h.indices[i]];
            auto pp=a.params;
            auto kind=pp&255u;
            assert(h.vertices[h.indices[i+1]].params==pp && h.vertices[h.indices[i+2]].params==pp);
            bool marked=kind==Leaf && (pp>>24)>0;
            assert(marked==(pp==cage||pp==tip));
            count[pp==cage?0:pp==tip?1:kind==Leaf?2:3]++;
            if(marked)continue;
            In in=surface(xyz(a),pp,a.uv);
            V c=color(a.color);
            for(float d:{.002f,.008f,.016f,.035f}){
                for(float shadow:{0.f,.6f,1.f}){
                    auto a0=spot(false,in,c,Z,unit(Y+Z),shadow,d);
                    auto a1=spot(true,in,c,Z,unit(Y+Z),shadow,d);
                    assert(len2(a0.rgb-a1.rgb)==0 && a0.rough==a1.rough);
                }
            }
        }
        printf("mask %-4s triangles  wall %d tufts %d loose %d flower %d\n",high?"near":"far",count[0],count[1],count[2],count[3]);
        assert(count[0]==44 && count[1]==(high?56*6*4*2:0));
    }
    for (Mat m:{lacquer(0x2b675e,.49f).edge(.24f),wood(0xc99559,.43f).rotUV(),wood(0x899c38,.32f),Mat(0x87ae44,Leaf),Mat(0xff8515,Skin,.21),Mat(0x669955,Canopy)}){
        In in=surface(v(.093,.192,.536),m.packed());
        V c=color(m.col);
        for(int j=1;j<65;j++){
            V n=unit(v(.43f,.5f,j*.01f-.35f));
            auto a=spot(false,in,c,n,Y,j/64.f,.0006f*j);
            auto b=spot(true,in,c,n,Y,j/64.f,.0006f*j);
            assert(len2(a.rgb-b.rgb)==0 && a.rough==b.rough);
        }
    }
}
void sprigTest(bool fix){
    auto field=fix?teaNEW:teaOLD;
    for(float blur:{fix?.031f+8.25f*spacing:.021f+8.25f*spacing*.73f,.042f,.091f,.174f,.207f}){
        Range wrap,leaf;
        double fill=0,negative=0;Range cells[16][16];
        for(int iy=-9;iy<9;iy++)for(int ix=-9;ix<9;ix++){
            const V2 origin=uv(ix,iy);
            for(int j=0;j<16;j++){
                float s=(j+.5f)/16.f;
                for(V2 e:{uv(.000002f,0),uv(0,.000002f)}){
                    V2 p=origin+e.yx*(s/.000002f);
                    float d=abs(field(p+e,blur)-field(p-e,blur));wrap.add(d);
                }
                for(int i=0;i<16;i++){
                    float a=field(origin+uv((i+.5f)/16.f,s),blur);
                    leaf.add(a);cells[i][j].add(a);
                    float contrast=a-(fix?.847f:.81f);
                    fill+=abs(contrast)>.018f;
                    negative+=contrast<-.018f;
                }
            }
        }
        // Variation of the mean profile at a common fractional phase captures
        // the part that stays in phase when a different seed fills each cell.
        Range phase;
        for(auto &row:cells)for(auto &x:row)phase.add(x.avg());
        printf("sprig %s blur %.3f field %.4f sd %.4f phase %.5f repeat %.2f%% above-or-below %.2f%% recessed %.2f%% seam mean %.7f max %.7f\n",
               fix?"new":"old",blur,leaf.avg(),leaf.sd(),phase.sd(),100*phase.sd()*phase.sd()/(leaf.sd()*leaf.sd()),100*fill/leaf.n,100*negative/leaf.n,wrap.avg(),wrap.hi);
        if(fix){
            assert(wrap.hi<.00005 && phase.sd()*phase.sd()<.30*leaf.sd()*leaf.sd());
            assert(negative/leaf.n>.07 && fill/leaf.n>.20);
        }
    }
}

void panels(bool fix){
    const V base=color(0x335e29);
    const V eye=unit(v(-.35,2.8,.95));
    Stats wall,crown,root,shade,fore,gold,back;
    Range h,d4,slide;
    // Fixed face sample. -local Y is world +Y on the western first row.
    auto at=[&](float x,float z){return spot(fix,surface(v(x,-.488f,z),cage),base,Y,eye);};
    for(int j=0;j<96;j++)for(int i=0;i<128;i++){
        const float x=-.368f+.72f*i/128,z=.14f+.66f*j/96;
        auto q=at(x,z);
        wall.add(q);
        if(z<.32f)root.add(q);
        if(z>.62f)crown.add(q);
        const float dx=spacing/dim.x,dz=spacing/dim.z;
        d4.add(abs(q.y-at(x+4*dx,z).y));
        h.add(abs(q.y-.25f*(at(x+dx,z).y+at(x-dx,z).y+at(x,z+dz).y+at(x,z-dz).y)));
        slide.add(abs(q.y-at(x+.35f*dx,z+.20f*dz).y));
        shade.add(spot(fix,surface(v(x,-.488f,z),cage),base,Y,eye,0.f));
        fore.add(spot(fix,surface(v(x,z-.47f,.9265f),cage),base,Z,eye));
        back.add(spot(fix,surface(v(x,.488f,z),cage),base,-Y,-eye,1.f));
        gold.add(spot(fix,surface(v(x,-.488f,z),cage),base,Y,eye,1.f,spacing,unit(v(.8f,.315f,.18f))));
    }
    wall.print("sun",fix);shade.print("shade",fix);crown.print("upper",fix);root.print("lower",fix);
    fore.print("top",fix);back.print("back-open",fix);gold.print("side-low",fix);
    if(fix)assert(h.avg()<.80 && d4.avg()>3.5 && crown.y.avg()-root.y.avg()>8);
    printf("wall %s vertical %.3f d4 %.3f H %.3f subpixel mean %.3f peak %.3f\n",fix?"new":"old",crown.y.avg()-root.y.avg(),d4.avg(),h.avg(),slide.avg(),slide.hi);
}
void tips(bool fix){
    Shrub h;h.build(true);
    V veye=unit(v(-.35,2.8,.95));
    Stats sunlit,shaded,cap,core,underside;
    for(size_t i=0;i<h.indices.size();i+=3){
        auto a=h.vertices[h.indices[i]],b=h.vertices[h.indices[i+1]],c=h.vertices[h.indices[i+2]];
        if(a.params!=tip)continue;
        if(len2(crossp(xyz(a)-xyz(b),xyz(a)-xyz(c)))<1.e-14f)continue;
        for(V w:{v(.6,.2,.2),v(.2,.6,.2),v(.2,.2,.6),white/3.f}){
            V p=w.x*xyz(a)+w.y*xyz(b)+w.z*xyz(c);
            V N=(w.x*normal(a)+w.y*normal(b)+w.z*normal(c))/dim;
            N=unit(v(-N.x,-N.y,N.z));
            if(dotp(N,veye)<.05f)continue;
            V pigment=color(a.color);
            In in=surface(p,a.params);
            auto lit=spot(fix,in,pigment,N,veye);
            auto shade=spot(fix,in,pigment,N,veye,0);
            sunlit.add(lit);
            shaded.add(shade);
            if(p.z>.56f && dotp(N,sun)>.65f)cap.add(lit);
            if(p.z<.48f)core.add(shade);
            if(N.z<-.15f)underside.add(shade);
        }
    }
    if(fix)assert(cap.yellow.avg()<.25 && cap.y.avg()>175 && core.y.avg()>42);
    sunlit.print("all-tips",fix);shaded.print("shadow-tips",fix);
    cap.print("sun-caps",fix);core.print("dark-tips",fix);underside.print("under-tips",fix);
}
void lod(bool fix){
    V base=color(0x335e29);
    for(float texel:{.026f,.056f,.091f,.142f,.212f,.248f,.253f,.41f}){
        Range mean,diff,h;
        const float step=texel/8.25f,dx=step/dim.x;
        auto read=[&](float x,float z){return spot(fix,surface(v(x,-.488f,z),cage),base,Y,unit(Y+Z*.4f),1.f,step).y;};
        for(int i=0;i<64;i++)for(int j=0;j<48;j++){
            const float x=-.336f+i*.672f/64,z=.13f+.668f*j/48;
            float y=read(x,z);mean.add(y);
            diff.add(abs(y-read(x+.37f*dx,z)));
            h.add(abs(y-.5f*(read(x-dx,z)+read(x+dx,z))));
        }
        printf("lod %s tex %.3f Y %.3f sd %.3f subpixel %.3f high %.3f\n",fix?"new":"old",texel,mean.avg(),mean.sd(),diff.avg(),h.avg());
        if(texel>=.25f)assert(diff.hi==0 && mean.hi==mean.lo);
    }
}

// Normal, light and view sweep around an exposed side, plus a turn about
// the long axis of a clipping. Shadow is fixed per trial, not re-rendered.
void motion(bool fix){
    const V base=color(0x335e29);
    Range adj,shade,lit,low,lowShade,push;
    for(int i=0;i<192;i++){
        V p=v(-.362f+.72f*(i%16)/15.f,-.488f,.148f+.639f*(i/16)/11.f);
        auto in=surface(p,cage);
        for(int k=0;k<36;k++)for(int j=0;j<2;j++){
            M rot0=rx(-atanf(.145f))*rz(k*tau/36.f)*rx(j*1.173f);
            M rot1=rx(-atanf(.145f))*rz(k*tau/36.f+.012f)*rx(j*1.173f);
            auto read=[&](M rot,float s,V l){
                V n=vec(rot,Y),eye=vec(rot,unit(v(-.35,2.8,.95)));
                return spot(fix,in,base,n,eye,s,spacing,l).y;
            };
            float a=read(rot0,1.f,sun),b=read(rot1,1.f,sun);
            float sh=read(rot0,0.f,sun);
            V lowSun=unit(v(1.f,.61f,.24f));
            float side=read(rot0,1.f,lowSun),dark=read(rot0,0.f,lowSun);
            adj.add(abs(a-b));lit.add(a);shade.add(sh);
            low.add(side);lowShade.add(dark);
            assert(a>=sh-1.e-4f && side>=dark-1.e-4f);
            push.add(abs(read(rot0,.6f,sun)-read(rot0,.4f,sun)));
        }
    }
    printf("orbit %s n %d .012rad avg %.3f max %.3f lit %.2f shade %.2f lowSun %.2f lowShade %.2f sh.4-.6 %.2f\n",fix?"new":"old",adj.n,adj.avg(),adj.hi,lit.avg(),shade.avg(),low.avg(),lowShade.avg(),push.avg());
}
void shrink(bool fix){
    const V base=color(0x335e29),eye=unit(v(-.35,2.8,.95));
    for(float scale:{1.45f,1.f,.72f,.5f,.33f,.2f,.12f,.08f,.04f}){
        Range y,h,sl,rough;
        float dx=spacing/(scale*dim.x),dz=spacing/(scale*dim.z);
        // Surface UV from the flat wall. One-pixel shifts measured with
        // the changing world-to-model ratio in a turning clipping.
        V2 width=uv(dx,dz)/.194f;
        float footprint=max(width.x,width.y);
        auto at=[&](float x,float z){
            return spot(fix,surface(v(x,-.488f,z),cage),base,Y,eye,1.f,spacing,sun,width);
        };
        for (int i=0;i<48;i++)for(int j=0;j<36;j++){
            float x=-.28f+.54f*i/48.f,z=.239f+.482f*j/36.f;
            auto p=at(x,z);y.add(p.y);rough.add(p.rough);
            sl.add(abs(p.y-at(x+.35f*dx,z+.2f*dz).y));
            h.add(abs(p.y-.25f*(at(x-dx,z).y+at(x+dx,z).y+at(x,z-dz).y+at(x,z+dz).y)));
        }
        if(fix && scale<=.12f)assert(h.avg()<1.05 && sl.avg()<.9);
        printf("bite %s scale %.2f uv %.4f mean %.2f sd %.2f subpixel %.3f max %.3f H %.3f rough %.3f\n",fix?"new":"old",scale,footprint,y.avg(),y.sd(),sl.avg(),sl.hi,h.avg(),rough.avg());
    }
}

float rate(bool fix,V2 d1,V2 d2){
    V dp1=X*spacing,dp2=Z*spacing;

    if(fix){
        /*NEW_RATE*/
        return texel;
    }
    /*OLD_RATE*/
    return texel;
}
// Jacobian on each triangle in a face-on tangent frame. A fixed bevel UV
// seam must not force all face detail to fade while the piece is full size.
void axes(){
    Shrub h;h.build(true);
    for(float size:{1.f,.2f,.12f}){
        Range tex[3],plain[3],masked[3],naive[3],turn;
        for(size_t i=0;i<h.indices.size();i+=3){
            auto a=h.vertices[h.indices[i]],b=h.vertices[h.indices[i+1]],c=h.vertices[h.indices[i+2]];
            if(a.params!=cage && a.params!=tip) continue;
            V dir=(xyz(b)-xyz(a))*dim,aux=(xyz(c)-xyz(a))*dim;
            if(len2(crossp(dir,aux))<1.e-14f)continue;
            V u=unit(dir);float e=dotp(u,aux);
            V2 dx=(b.uv-a.uv)/len(dir),dy=(c.uv-a.uv-dx*e)/len(aux-u*e);
            int group=a.params==tip?2:(simd_reduce_max(simd_abs(normal(a)))>.9999f?0:1);
            Range orbit;
            for(int k=0;k<8;k++){
                float angle=k*pi/16.f;
                V2 d1=(dx*cosf(angle)+dy*sinf(angle))*(spacing/size);
                V2 d2=(dy*cosf(angle)-dx*sinf(angle))*(spacing/size);
                float t=rate(true,d1,d2);
                V2 width=abs(d1)+abs(d2);
                orbit.add(t);tex[group].add(t);
                plain[group].add(t<=rate(false,d1,d2)+.000001f);
                masked[group].add(t>=.25f);
                naive[group].add(1.49f*max(width.x,width.y)>=.25f);
            }
            turn.add(orbit.hi-orbit.lo);
        }
        printf("screen rotation %.2fx maximum spread %.8f\n",size,turn.hi);
        assert(turn.hi<.00001);
        if(size==1.f)assert(!masked[0].hi && !masked[1].hi && !masked[2].hi);
        for(int i=0;i<3;i++)
            printf("axis %.2fx %-6s samples %5d tex %.4f..%.4f same %.1f%% above_cut %.1f%% width-only %.1f%%\n",size,i==2?"tufts":i==1?"bevel":"flat",tex[i].n,tex[i].lo,tex[i].hi,100*plain[i].avg(),100*masked[i].avg(),100*naive[i].avg());
    }
}

// First row west of the opening. The cutaway is the first site. Its
// intact neighbour supplies the well-lit face on screen right in route 11.
// These are point estimates, not a projection, raster or full frame.
void orchard(bool fix) {
    const V hub=/*HUB*/;
    Random lots{927341};
    V from=hub+v(-3.7,20.1),to=hub+v(-17.21,20.1);
    V d=(to-from)/9.f,q=from+d*1.5f;
    (void)lots.rnd(.978f,1.027f);
    float factor=lots.rnd(.978f,1.027f)*len(d)/1.50f;
    q.z=-.025f-.145f*(q.y-1.1f);
    M rot=rx(-atanf(.145f))*rz(-atan2f(-d.y,d.x));
    V n=unit(vec(rot,-Y)),c=color(0x335e29);
    if(!fix)printf("row model origin (%.3f,%.3f,%.3f), size %.5f, N=(%.3f,%.3f,%.3f)\n",q.x,q.y,q.z,factor,n.x,n.y,n.z);
    struct View{const char *name;V eye;float vignette;};
    for(View shot:{/*VIEWS*/}){
        Stats wall,cap,low;
        for(int j=0;j<56;j++)for(int i=0;i<84;i++){
            V p=v(-.36f+.72f*(i+.5f)/84,-.488f,.137f+.668f*(j+.5f)/56);
            V g=q+vec(rot,p*dim*factor);
            V eye=unit(shot.eye-g);
            V2 widths=uv(spacing/dim.x,spacing/dim.z)/(.194f*factor);
            auto sample=spot(fix,surface(p,cage),c,n,eye,1.f,spacing,sun,widths,shot.vignette);
            wall.add(sample);
            if(p.z>.62f)cap.add(sample);
            if(p.z<.32f)low.add(sample);
        }
        wall.print(shot.name,fix);
        if(fix)assert(cap.y.avg()-low.y.avg()>8.f && wall.y.avg()>127.f && wall.y.avg()<148.f);
        printf("row %s %s upper %.3f lower %.3f separation %.3f\n",shot.name,fix?"new":"old",cap.y.avg(),low.y.avg(),cap.y.avg()-low.y.avg());
    }
}

// The clipping animation uses Breakage.cpp, not the intact swallowed lot.
// Keep view and pose fixed and follow the same material points as it shrinks.
void release(bool fix){
    V base=color(0x335e29),eye=unit(v(-.35,2.8,.95));
    Range means,swing,spikes;
    float before=0,smallest=1;
    const int count=24*18;
    float old[count]={};
    for(int tick=0;tick<=64;tick++){
        float t=tick/64.f;
        /*RELEASE*/
        smallest=shrink;
        V2 widths=uv(spacing/dim.x,spacing/dim.z)/(.194f*shrink);
        Range current;
        for(int k=0;k<count;k++){
            V p=v(-.36f+.72f*((k%24)+.5f)/24,-.488f,.143f+.643f*((k/24)+.5f)/18);
            float a=spot(fix,surface(p,cage),base,Y,eye,1.f,spacing,sun,widths).y;
            if(tick)spikes.add(abs(a-old[k]));
            old[k]=a;current.add(a);
        }
        means.add(current.avg());
        if(tick)swing.add(abs(current.avg()-before));
        before=current.avg();
    }
    if(fix)assert(means.hi-means.lo<1.3 && swing.hi<.55);
    printf("release %s ticks %d last %.4fx avg Y %.3f..%.3f largest step %.3f max point %.3f\n",fix?"new":"old",means.n,smallest,means.lo,means.hi,swing.hi,spikes.hi);
}
int main(){
    marker();
    axes();
    for(bool fix:{false,true}){
        sprigTest(fix);
        panels(fix);
        orchard(fix);
        tips(fix);
        lod(fix);
        motion(fix);
        shrink(fix);
        release(fix);
    }
    puts("PASS CPU material points and cell boundaries. No Metal, GPU or image generation.");
}
