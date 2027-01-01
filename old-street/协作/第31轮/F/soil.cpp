// check.py includes the frozen Street tree, Land earth, and original road knots.
// Geometry only. Do not construct Scene or step the game.
#include "World.hpp"
#include <cassert>
#include <cstring>
using namespace alley;
struct Fixture:Builder{
    std::vector<Site> sites=std::vector<Site>(7);
    int treeID[5]{},bough[5]{};
    void still(int,M){}
    template<class F> void part(F f){f();}
    void tree(V base,float h,int quality);
    V base=O;
    float trunkH=0;
    Fixture(){
        /*TRUNKS*/
        for(int j=0;j<5;j++){
            Site slot;slot.kind=K::Tree;slot.base=trunks[j];
            treeID[j]=int(sites.size());sites.push_back(slot);
        }
        base=trunks[0];trunkH=height[0];
    }
    void soil(bool fix){
        begin();
        /*EARTH*/
        /*EDGE*/
        if(fix){
            /*AFTER*/
        }else{
            /*BEFORE*/
        }
        finish();
    }
    void paving(){
        begin();
        /*ROAD*/
        finish();
    }
};
/*TREE*/
V pos(const Vertex& a){return v(a.p.x,a.p.y,a.p.z);}
float gap(V p){return p.z-ground(p.y)+.001f;}
struct Line {V a,b;};
using Segments=std::vector<Line>;
struct Profile {
    Segments trunk,roots;
    explicit Profile(const Fixture &h) {
        float r2=0;int hit=0;
        for(size_t i=0;i<h.indices.size();i+=3){
            V t[3],q[3];int count=0;
            for(int j=0;j<3;j++)t[j]=pos(h.vertices[h.indices[i+j]]);
            for(int j=0;j<3;j++){
                V a=t[j],b=t[(j+1)%3];
                if(i<22*3)trunk.push_back({a,b});
                if((gap(a)>0)!=(gap(b)>0)){
                    float lo=0,hi=1;
                    for(int k=0;k<24;k++){
                        float m=(lo+hi)*.5f;
                        if((gap(a)>0)==(gap(mix(a,b,m))>0))lo=m;else hi=m;
                    }
                    V cut=mix(a,b,(lo+hi)*.5f);assert(fabsf(gap(cut))<.00001f);
                    r2=std::max(r2,len2(xy(cut-h.base)));
                    q[count++]=cut;
                }
            }
            if(count==2){
                roots.push_back({q[0],q[1]});
                auto remain=h.indices.size()-i;
                if(remain<=6*48)hit|=1<<((remain-1)/48);
            }
        }
        printf("tree centre %.4f %.4f %.4f, root contacts %02x, intersections %zu, radius %.5f\n",
            h.base.x,h.base.y,h.base.z,hit,roots.size(),sqrtf(r2));
        assert(hit==63 && roots.size()>=6*8);
    }
};
struct Survey{
    const char *name;
    V eye;
    float yaw;
    int flank;  // -1 for left, 1 for right
    std::vector<V2> foot,body; // actual screen x,y pairs
    V2 test;  // independently read x,y on the soil edge
};
const Survey views[]={/*VIEWS*/};
struct CameraFit{
    Camera cam;float f,pitch,rms;
};
struct Screen {
    M view;
    explicit Screen(Camera cam):view(cam.view()){}
    V2 at(V p)const{
        V4 t=view*w4(p,1);
        return uv((1+t.x/t.w)*576.f,(1-t.y/t.w)*324.f);
    }
    // Find the lowest projected root at each observed column, or the
    // projected outline of the main stem in a given row.
    float edge(const Segments& lines,int side,const V2& point) const {
        float best=-1.e4f;
        for(auto line:lines){
            V2 a=at(line.a),b=at(line.b);
            if(side){a=a.yx;b=b.yx;}
            float u=side?point.y:point.x;
            if((u<a.x)==(u<b.x)||fabsf(a.x-b.x)<1.e-6f)continue;
            float y=mix(a.y,b.y,(u-a.x)/(b.x-a.x));
            best=std::max(best,side<0?-y:y);
        }
        return side<0?-best:best;
    }
};
CameraFit fit(const Survey&r,const Profile&h) {
    CameraFit best{};best.rms=1.e6f;
    auto trial=[&](float f,float pitch){
        Camera c;c.eye=r.eye;c.tangent=324.f/f;c.angle(r.yaw,pitch);
        Screen frame(c);
        float sum=0;
        for(auto pt:r.foot){
            float e=frame.edge(h.roots,0,pt)-pt.y;
            sum+=std::min(e*e,1600.f);
        }
        for(auto pt:r.body){
            float e=frame.edge(h.trunk,r.flank,pt)-pt.x;
            sum+=std::min(e*e,1600.f);
        }
        float err=sqrtf(sum/(r.foot.size()+r.body.size()));
        if(err<best.rms)best={c,f,pitch,err};
    };
    for(float f=482;f<=663;f+=8)for(float t=-.31f;t<.031f;t+=.01f)trial(f,t);
    for(int i=0;i<4;i++){
        auto anchor=best;float step=powf(.2f,i);
        for(int x=-8;x<=8;x++)for(int y=-8;y<=8;y++)
            trial(anchor.f+x*step,anchor.pitch+.0015f*y*step);
    }
    return best;
}

float first(const Builder& b,V origin,V direction,int limit=0){
    float hit=1e5f;
    int end=limit?limit:int(b.indices.size());
    for(int i=0;i<end;i+=3){
        V a=pos(b.vertices[b.indices[i]]),u=pos(b.vertices[b.indices[i+1]])-a,w=pos(b.vertices[b.indices[i+2]])-a;
        V h=crossp(direction,w),g=origin-a;
        float d=dotp(u,h);if(fabsf(d)<1.e-10f)continue;
        float s=dotp(g,h)/d;if(s<-.00001f||s>1.00001f)continue;
        V q=crossp(g,u);float t=dotp(direction,q)/d;
        if(t<-.00001f||s+t>1.00001f)continue;
        float depth=dotp(w,q)/d;
        if(depth>.000001f)hit=std::min(hit,depth);
    }
    return hit;
}
V through(const Camera& cam,float u,float y) {
    return unit(cam.forward+cam.tangent*(cam.aspect*cam.right*(u/576.f-1)+cam.up*(1-y/324.f)));
}
void occlusion(const Survey& r,const CameraFit& fit,const Fixture&h,const Fixture& road,
               const Fixture& low,const Fixture& high) {
    V dir=through(fit.cam,r.test.x,r.test.y-4);
    float before=first(low,r.eye,dir,6),after=first(high,r.eye,dir,6);
    float bark=first(h,r.eye,dir),asphalt=first(road,r.eye,dir);
    printf(" ray x%.0f y%.0f old %.4f bark %.4f new %.4f asphalt %.4f\n",
        r.test.x,r.test.y-4,before,bark,after,asphalt);
    assert(before<bark && before<asphalt);
    assert(bark<after && bark<asphalt);
}
void profileCheck(const Fixture&old,const Fixture&bed,const Fixture&road){
    assert(old.vertices.size()==20 && old.indices.size()==30);
    assert(old.vertices.size()==bed.vertices.size() && old.indices==bed.indices);
    for(int i=0;i<20;i++){
        const Vertex &a=old.vertices[i],&b=bed.vertices[i];
        assert(a.params==b.params && a.color==b.color && (a.params&255u)==Grit);
        if(i>=4)assert(!memcmp(&a,&b,sizeof a));
    }
    for(auto b:{&old,&bed}){
        V l=pos(b->vertices[0]),d=pos(b->vertices[1])-l,u=pos(b->vertices[3])-l;
        float lo=1,hi=0,reach=0,below=1;int count=0;
        for(int i=0;i<=50;i++)for(int k=0;k<=20;k++){
            V q=l+u*(i/50.f)+d*(k/20.f);
            float gap=first(road,q,-Z);
            assert(gap<1.f && q.x>=-3.34f && q.x<=3.34f);
            lo=std::min(lo,gap);hi=std::max(hi,gap);
            V towardGround=unit(v(-.1596f,-1.f,-.564f));
            float t=first(road,q,towardGround);
            assert(t<1);
            reach=std::max(reach,t*len(xy(towardGround)));
            below=std::min(below,q.z-ground(q.y));
            count++;
        }
        printf("bed %s %d hits clearance %.4f..%.4f mm low vs nominal %.4f mm max light displacement %.3f mm\n",
            b==&old?"old":"new",count,lo*1.e3f,hi*1.e3f,below*1.e3f,1.e3f*reach);
        if(b==&bed)assert(lo>.001499f && hi<.001501f && reach<.003f);
        else assert(hi>.1189f && lo>.115f && reach>.21f);
    }
    puts("PASS same 20 vertices and 10 triangles. Four sidewalk beds, indices and surface IDs identical.");
}
void postCheck() {
    Fixture post;
    const V eye=/*BLOCKED*/;
    const float yaw=/*BEARING*/;
    float s=-1.f;
    Mat aged=Mat(0xe9cca5,Plaster,2.46,.87);
    post.begin();
    /*POST*/
    post.finish();
    auto a=post.meshes[0].bounds;
    V left=eye-a.l,right=a.h-eye;
    assert(simd_reduce_min(left)>.0f && simd_reduce_min(right)>.0f);
    printf("slide2835 eye %.3f %.3f %.3f, jamb x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f\n",
        eye.x,eye.y,eye.z,a.l.x,a.h.x,a.l.y,a.h.y,a.l.z,a.h.z);
    for(float pitch:{-.26f,-.185f,-.11f}){
        Camera c;c.eye=eye;c.angle(yaw,pitch);c.tangent=.59f;
        float t=first(post,eye,through(c,576,324));
        int n=0;
        for(int y=30;y<648;y+=54)for(int x=24;x<1152;x+=48){
            float d=first(post,eye,through(c,x,y));
            if(d>.0065f && d<.2f)n++;
        }
        printf(" jamb pitch %.3f centre at %.1f mm, %d/288 rays cross plaster within .2m\n",pitch,t*1000,n);
        assert(n==288 && t>.063f && t<.073f);
    }
}

void checkView(const Survey&r,const Profile&h,const Fixture&low,const Fixture&high,const Fixture&tree,const Fixture&road){
    CameraFit a=fit(r,h);
    Screen f(a.cam);
    assert(a.rms<1.f);
    printf("%s f %.3f pitch %.6f anchor rms %.3f\n",r.name,a.f,a.pitch,a.rms);
    for(auto pt:r.foot)printf(" foot@%.0f seen %.1f projected %.2f\n",pt.x,pt.y,f.edge(h.roots,0,pt));
    for(auto pt:r.body)printf(" stem@%.0f seen %.1f projected %.2f\n",pt.y,pt.x,f.edge(h.trunk,r.flank,pt));
    for(auto obj:{&low,&high}){
        auto front=f.at(pos(obj->vertices[0])),right=f.at(pos(obj->vertices[1]));
        auto back=f.at(pos(obj->vertices[2])),left=f.at(pos(obj->vertices[3]));
        auto yy=mix(front.y,right.y,(r.test.x-front.x)/(right.x-front.x));
        if(obj==&low)assert(fabsf(yy-r.test.y)<1.25f);
        printf(" %s four corners %.2f,%.2f %.2f,%.2f %.2f,%.2f %.2f,%.2f edge at %.0f seen %.1f projected %.2f error %.2f\n",
            obj==&low?"old":"new",front.x,front.y,right.x,right.y,back.x,back.y,left.x,left.y,r.test.x,r.test.y,yy,yy-r.test.y);
    }
    occlusion(r,a,tree,road,low,high);
}
int main(){
    Fixture low,high,h,road;low.soil(false);high.soil(true);road.paving();
    h.begin();h.tree(h.base,h.trunkH,2);h.finish();
    Profile profile(h);
    profileCheck(low,high,road);
    for(auto &r:views)checkView(r,profile,low,high,h,road);
    postCheck();
    puts("PASS source triangles, four projected edge positions, five beds and plaster overlap.");
    return 0;
}
