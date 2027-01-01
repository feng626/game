// check.py injects the geometry loops and the actual two candidate expressions.
// Sample points in the material, not rendered pixels.
#include "Day.hpp"
#include "Town.hpp"
struct In {V local; unsigned params;};
struct UV {V2 mark;bool active;};
UV select(In in,V c,V2 t){
    /*SELECT*/
    return {markUV,mandarin};
}
struct Response {V c;float ao,rough;};
Response coat(bool candidate,In in,V c,V ng,float wear,float footprint) {
    float rough=float((in.params>>8)&255)/255.f,ao=1.f;
    using std::max;
    if(candidate){
        /*MATERIAL*/
    }else c*=.84f+.69f*wear;
    return {c,ao,rough};
}
/*BRANCH*/
struct Fruit:Builder{
    Mat orange{0xff8515,Skin,.21};
    void build(bool high,bool tree){
        bool detail=high;
        begin();
        if(!high) xf=scale(propSize(tree?Body::OrangeTree:Body::Mandarin));
        if(!tree){
            /*BASE*/
        }else for(int i=0;i<9;i++){
            V a=tangerine(i);
            /*TREE*/
        }
        finish();
    }
};
V position(Vertex t){return v(t.p.x,t.p.y,t.p.z);}
V metric(Vertex t){return v(t.p.x,t.p.y,.32f*t.uv.y);}
float linear(Vertex p){return .26f-p.p.z-.176f*p.uv.y;}
float minimum(Vertex va,Vertex vb,Vertex vc){
    V a=metric(va),b=metric(vb),c=metric(vc);
    float h=linear(va),k=linear(vb),l=linear(vc);
    auto edge=[](V p,V q,float c0,float c1){
        V u=q-p;
        float t=clamp(-(dotp(u,p)+.5f*(c1-c0))/std::max(1.e-15f,len2(u)));
        return len2(p+t*u)+mix(c0,c1,t);
    };
    float best=std::min({edge(a,b,h,k),edge(a,c,h,l),edge(b,c,k,l)});
    V u=b-a,w=c-a;
    float d=len2(crossp(u,w));
    if(d>1.e-13f){
        float s=-dotp(u,a)-.5f*(k-h),t=-dotp(w,a)-.5f*(l-h),b0=dotp(u,w);
        float x=(s*len2(w)-t*b0)/d,y=(t*len2(u)-s*b0)/d;
        if(x>0&&y>0&&x+y<1)best=std::min(best,len2(a+x*u+y*w)+h+x*(k-h)+y*(l-h));
    }
    return best;
}
float nearest2(V a,V b,V c){
    auto segment=[](V a,V b){
        V d=b-a;
        return len2(a-d*clamp(dotp(a,d)/std::max(1.e-18f,len2(d))));
    };
    float d=std::min({segment(a,b),segment(b,c),segment(c,a)});
    V u=b-a,w=c-a,n=crossp(u,w);float nn=len2(n);
    if(nn<1.e-15f)return d;
    V p=n*(dotp(n,a)/nn);
    float k=dotp(n,crossp(p-a,w))/nn,l=dotp(n,crossp(u,p-a))/nn;
    return (k>=0&&l>=0&&k+l<=1)?len2(p):d;
}
void testMarker(){
    for(bool high:{false,true})for(bool tree:{false,true}){
        Fruit f;f.build(high,tree);
        size_t visible=high?27*14*6:9*6*6;
        Range r,ball;int hidden=0;
        for(size_t i=0;i<f.indices.size();i+=3){
            const auto& a=f.vertices[f.indices[i]];const auto& b=f.vertices[f.indices[i+1]];const auto& c=f.vertices[f.indices[i+2]];
            assert(a.params==0x9e13u && a.params==b.params && a.params==c.params);
            assert((a.color&255)<.088*255);
            if(tree||i<visible){
                for(auto p:{a,b,c}){
                    bool activated=select({position(p),p.params},color(p.color),p.uv).active;
                    assert(activated==!tree);
                    r.add(len2(metric(p))+linear(p));
                }
                r.add(minimum(a,b,c));
                auto sphere=[](Vertex p){return (position(p)-Z*.433f)/v(.474,.481,.431);};
                ball.add(nearest2(sphere(a),sphere(b),sphere(c)));
            }else{
                for(auto p:{a,b,c}){
                    float z=p.p.z-.43f;
                    assert(z*p.uv.y<=.00001f && fabsf(z)<=.21f*fabsf(p.uv.y)+.00001f);
                    assert(fabsf(z)+.00001f>=.21f*(2/pi)*fabsf(p.uv.y));
                }
                assert(std::min({a.uv.y,b.uv.y,c.uv.y})>=-.0001f || std::max({a.uv.y,b.uv.y,c.uv.y})<=.0001f);
                // The secondary lobes are separate ellipsoids. Test actual points.
                for(int j=0;j<=8;j++)for(int k=0;j+k<=8;k++){
                    float u=j/8.f,t=k/8.f;
                    V p=position(a)*(1-u-t)+position(b)*u+position(c)*t;
                    V2 uv0=a.uv*(1-u-t)+b.uv*u+c.uv*t;
                    if(select({p,a.params},color(a.color),uv0).active)continue;
                    float rad=len2((p-Z*.433f)/v(.474,.481,.431));
                    assert(rad<ball.lo);hidden++;
                }
            }
        }
        printf("mask %s %s: %.6f..%.6f\n",tree?"branch":"whole",high?"near":"far",r.lo,r.hi);
        if(high&&!tree){
            // Given |deltaZ|<=.21|t.y| and deltaZ opposes t.y with at
            // least the endpoint slope (2/pi), all excluded lobe points
            // are bounded by A+B|t.y|-C*t.y² in the unit sphere.
            float A=.17f/(.474f*.474f)+.003f*.003f/(.431f*.431f);
            float B=(.176f-.21f*2/pi)/(.474f*.474f)+.006f*.21f/(.431f*.431f);
            float C=.32f*.32f/(.474f*.474f)-.21f*.21f/(.431f*.431f);
            float bound=A+B*B/(4.f*C);
            printf("lobe bound %.6f < main hull %.6f; %d samples inside\n",bound,ball.lo,hidden);
            assert(bound<ball.lo);
        }
        if(tree)assert(r.hi<0);else assert(r.lo>0);
        if(high&&!tree)assert(ball.lo>.86f);
    }
    // Same packed material controls plus distinct rind and active player.
    for(auto m:{Mat(0xff8719,Skin),Mat(0xe9a438,Skin),Mat(0xb88127,Skin),Mat(0xcb8a1d,Skin),
                Mat(0xef9c24,Skin),Mat(0xf2dda3,Skin),Mat(0xb4ce63,Skin),Mat(0x255e20,Skin),
                Mat(0xf88413,Skin,.751f,.437f),Mat(0xff8519,Skin,.131f,.47f),
                Mat(0xffa22e,Skin,.234,.68),Mat(0xFFD209,Skin,.117,.52),
                Mat(0xcf420d,Skin,1,.557f),Mat(0xffa321,Skin,1,.557f),Mat(0xffb335,Glaze,.617,.265),
                Mat(0x000000,Rubber),Mat(0x330000,Enamel)}){
        auto a=select({v(2,1,0),m.packed()},color(m.col),uv(1,3));
        assert(!a.active && a.mark.x==1.f&&a.mark.y==3.f);
    }
}
struct Channel {
    static constexpr int n=1024,w=n+1;
    std::vector<uint32_t> prefix;
    Channel(int grain,Channel* extra=nullptr):prefix(w*w){
        if(grain<0)return;
        unsigned char row[3*n];
        for(int y=0;y<n;y++) {
            assert(fread(row,1,sizeof(row),stdin)==sizeof(row));
            uint32_t sum=0,red=0;
            for(int x=0;x<n;x++){
                const unsigned char* p=row+3*x;
                sum+=grain==1?(30*p[0]+58*p[1]+12*p[2]+50)/100:grain==2?p[0]:p[1];
                prefix[(y+1)*w+x+1]=prefix[y*w+x+1]+sum;
                if(extra){red+=p[0];extra->prefix[(y+1)*w+x+1]=extra->prefix[y*w+x+1]+red;}
            }
        }
    }
    double at(double x,double y) const{
        int i=std::min(int(x),n-1),j=std::min(int(y),n-1);
        double u=x-i,v=y-j;
        auto p=&prefix[w*j+i];
        return (1-v)*((1-u)*p[0]+u*p[1])+v*((1-u)*p[w]+u*p[w+1]);
    }
    double raw(double cx,double cy,double dx,double dy)const{
        dx=std::max(1.,dx);dy=std::max(1.,dy);
        double x=cx-.5*dx,y=cy-.5*dy;
        x-=n*floor(x/n);y-=n*floor(y/n);
        double endX=std::min(double(n),x+dx),endY=std::min(double(n),y+dy);
        auto area=[&](double l,double b,double r,double t){return at(r,t)-at(l,t)-at(r,b)+at(l,b);};
        double sum=area(x,y,endX,endY);
        if(x+dx>n)sum+=area(0,y,x+dx-n,endY);
        if(y+dy>n)sum+=area(x,0,endX,y+dy-n);
        if(x+dx>n&&y+dy>n)sum+=at(x+dx-n,y+dy-n);
        return sum/(dx*dy*255.);
    }
    float lookup(V2 st,V2 d1,V2 d2)const{
        V2 extent=simd_abs(d1)+simd_abs(d2);
        float minWidth=simd_reduce_max(extent)*.25f; // 4x aniso
        extent=simd_max(extent,uv(minWidth,minWidth))*n;
        // At a pole the old longitude can span multiple repeats in one
        // pixel. The coarsest mip on that axis is the full tile mean.
        extent=simd_min(extent,uv(n,n));
        return raw(st.x*n,st.y*n,extent.x,extent.y);
    }
};

// Track a small patch on the primary ellipsoid. Screen displacement and
// local roll are independent. The texture footprint is the rectangular
// bound of the true derivatives. Include the unmodified 08N convention.
struct Atlas { Channel stain{1},red{-1},green{3,&red}; };
struct Point {
    V pos,normal,local;
    V2 tex,mark;
};
struct Pose {
    V viewer,right,up;
    M spin,unspin;
    float diameter;
    Pose(float pixels,float azimuth,float tilt,float yaw,float roll):diameter(pixels){
        viewer=unit(v(sinf(azimuth),cosf(azimuth),tilt));
        right=unit(crossp(Z,viewer));up=unit(crossp(viewer,right));
        spin=rz(yaw)*rx(roll);unspin=simd_transpose(spin);
    }
    Point at(float x,float y)const{
        V n=viewer*sqrtf(1-x*x-y*y)+right*x+up*y;
        V a=vec(unspin,n);
        V axes=v(.474f,.481f,.431f),p=axes*a+Z*.433f;
        float theta=atan2f(a.y,a.x);
        if(theta<0)theta+=tau;
        V2 uv0=uv(theta*.474f,-asinf(clamp(a.z,-1,1))*.431f)/.21f;
        UV tile=select({p,0x9e13u},color(0xff8515),uv0);
        assert(tile.active);
        return {vec(spin,axes*a),unit(vec(spin,a/axes)),p,uv0,tile.mark};
    }
};
struct PeelSample { V rgb,albedo;float wear,glint; };
struct Pair{PeelSample state[2];};
Pair evaluate(const Atlas& tex,const Pose& pose,float x,float y,float shadow,float vignette=.95f){
    float step=2.f/pose.diameter;
    Point p=pose.at(x,y),u=pose.at(x+step,y),v1=pose.at(x,y+step);
    auto delta=[&](V2 st){
        V2 d=st-p.tex;
        d.x=remainderf(d.x,tau*.474f/.21f);
        return d;
    };
    V2 d1=delta(u.tex),d2=delta(v1.tex);
    V2 e1=u.mark-p.mark,e2=v1.mark-p.mark;
    float old=tex.stain.lookup(p.tex,d1,d2),now=tex.stain.lookup(p.mark,e1,e2);
    float gx=tex.red.lookup(p.tex,d1,d2)*2-1,gy=tex.green.lookup(p.tex,d1,d2)*2-1;
    V g1=crossp(v1.pos-p.pos,p.normal),g2=crossp(p.normal,u.pos-p.pos);
    V t=g1*d1.x+g2*d2.x,b=g1*d1.y+g2*d2.y;
    float m=.5f/sqrtf(std::max({1.e-14f,len2(t),len2(b)}));
    V N=unit(p.normal+(t*gx-b*gy)*m);
    Pair out;
    for(int s=0;s<2;s++){
        float wear=s?now:old;
        auto surface=coat(s,{p.local,0x9e13u},color(0xff8515),p.normal,wear,simd_reduce_max(simd_abs(d1)+simd_abs(d2)));
        auto light=lighting(surface.c,N,pose.viewer,sun,shadow,surface.ao,surface.rough);
        bool mandarin=s;
        V direct=light.direct,diff=light.albedo,key=v(3.68,3.04,2.19);
        float nl=clamp(dotp(N,sun));
        /*DIRECT*/
        out.state[s]={displayed(light.hdr-light.direct+direct,vignette),surface.c*255.f,wear,light.gloss};
    }
    return out;
}
struct Stats {
    Range r,g,b,y,upper,lower,d1,d4,redClip,highlight,roll,pore,grain,veryBright;
    void add(const PeelSample& a,const PeelSample& x1,const PeelSample& x4,const PeelSample& rolled,float row){
        r.add(a.rgb.x);g.add(a.rgb.y);b.add(a.rgb.z);
        float lum=y8(a.rgb);
        y.add(lum);
        if(row>.4f)upper.add(lum);
        if(row<-.4f)lower.add(lum);
        d1.add(fabsf(y8(x1.rgb)-lum));d4.add(fabsf(y8(x4.rgb)-lum));
        redClip.add(a.rgb.x>=254.5f);
        veryBright.add(a.rgb.y>=224.f);
        highlight.add(a.glint);
        roll.add(fabsf(y8(rolled.rgb)-lum));
        pore.add(a.wear);
        grain.add(fabsf(y8(x4.albedo)-y8(a.albedo)));
    }
};
void study(const Atlas& tex,float d,float shadow,float phi=0,float tilt=.30f){
    Stats r[2];
    for(int i=0;i<9;i++)for(int k=0;k<5;k++){
        // Uniform spin from Grove.cpp, random placement yaw, actual view and sun.
        float yaw=.17f+tau*i/9.f,roll=k*.52f-1.04f;
        Pose pose(d,phi,tilt,yaw,roll),next(d,phi,tilt,yaw,roll+.011f);
        for(int row=-5;row<=5;++row)for(int col=-4;col<=4;++col){
            float x=col*.1167f,y=row*.1181f;
            if(powf(x+8.f/d,2)+y*y>.924f)continue;
            auto a=evaluate(tex,pose,x,y,shadow),x1=evaluate(tex,pose,x+2.f/d,y,shadow);
            auto x4=evaluate(tex,pose,x+8.f/d,y,shadow),rolled=evaluate(tex,next,x,y,shadow);
            for(int j=0;j<2;j++)r[j].add(a.state[j],x1.state[j],x4.state[j],rolled.state[j],y);
        }
    }
    auto& a=r[0];auto& b=r[1];
    assert(b.y.avg()>a.y.avg()-12 && b.y.avg()<a.y.avg()+4);
    assert(b.roll.avg()<1.55 && b.d1.avg()<2.9);
    if(phi==0){
        assert(b.upper.avg()-b.lower.avg()>a.upper.avg()-a.lower.avg()+5);
        assert(b.grain.avg()>a.grain.avg()+.5);
        if(shadow==1.f)assert(b.redClip.avg()<.25f && b.veryBright.avg()<.25f);
    }
    printf("D=%3.0f sun=%.2f view=%+.2f,%.2f N=%d avgRGB %5.1f %5.1f %5.1f -> %5.1f %5.1f %5.1f  Y %.1f -> %.1f  top-bottom %.2f -> %.2f\n",
       d,shadow,phi,tilt,b.y.n,a.r.avg(),a.g.avg(),a.b.avg(),b.r.avg(),b.g.avg(),b.b.avg(),a.y.avg(),b.y.avg(),
       a.upper.avg()-a.lower.avg(),b.upper.avg()-b.lower.avg());
    printf("   wear spread %.4f -> %.4f   material d4 %.3f -> %.3f   screen d1 %.2f -> %.2f  d4 %.2f -> %.2f   roll .011 rad %.3f -> %.3f\n",
       a.pore.sd(),b.pore.sd(),a.grain.avg(),b.grain.avg(),a.d1.avg(),b.d1.avg(),a.d4.avg(),b.d4.avg(),a.roll.avg(),b.roll.avg());
    printf("   R clip %.2f%% -> %.2f%%  G>=224 %.2f%% -> %.2f%%  peak gloss %.4f -> %.4f\n",
       100*a.redClip.avg(),100*b.redClip.avg(),100*a.veryBright.avg(),100*b.veryBright.avg(),a.highlight.hi,b.highlight.hi);
}
void monotone(){
    float prev=0;Range slope;
    for(int i=0;i<=2000;i++){
        float beam=i/2000.f;
        float reflected=beam-beam*beam/(.42f+beam);
        if(i>0){assert(reflected>prev);slope.add(2000*(reflected-prev));}
        prev=reflected;
    }
    printf("Daylight pigment derivative %.4f..%.4f, peak red fraction %.4f\n",slope.lo,slope.hi,prev);
}
int main(){
    monotone();
    Atlas t;
    testMarker();
    for(float d:{38.f,82.f,137.f,223.f})for(float s:{0.f,1.f})study(t,d,s);
    for(float s:{0.f,.5f,1.f}){
        study(t,82,s,-.66f,.35f);
        study(t,128,s,1.454f,.55f);
        study(t,137,s,2.70f,.28f);
    }
}
