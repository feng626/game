// Build only the door pair in memory. No original app, renderer or saved state.
#include "World.hpp"
#include <cassert>
#include <cstring>
namespace alley {
static const Mat dark=/*DARK*/;
/*BOLTS*/
struct Span{unsigned i,j,l,h;};
struct Test:Models{
    Span edit[2][4]{};
    unsigned scuff[2]{};
    void start(Span& s){s.i=indices.size();s.l=vertices.size();}
    void stop(Span& s){s.j=indices.size();s.h=vertices.size();}
    void build(bool changed){
        Mat raw=/*RAW*/;
        if(changed){/*AFTER*/}
        else{/*BEFORE*/}
    }
    const Vertex& atIndex(unsigned i)const{return vertices.at(indices.at(i));}
    V point(unsigned i)const{auto q=atIndex(i).p;return v(q.x,q.y,q.z);}
    V normal(unsigned i)const{auto q=atIndex(i).n;return v(q.x,q.y,q.z);}
};
void unchanged(const Test& a,const Test& b){
    assert(a.meshes.size()==2&&a.meshes.size()==b.meshes.size()&&a.r.state==b.r.state);
    for(int k=0;k<2;k++){
        assert(a.shutter[k]==b.shutter[k]&&a.scuff[k]==b.scuff[k]);
        auto m=a.meshes[a.shutter[k]],n=b.meshes[b.shutter[k]];
        assert(len2(m.bounds.l-n.bounds.l)==0&&len2(m.bounds.h-n.bounds.h)==0);
        assert(m.film==n.film&&m.cutout==n.cutout);
        unsigned i=m.start,j=n.start;
        for(int t=0;t<=4;t++){
            unsigned end=t<4?a.edit[k][t].i:m.start+m.count;
            while(i<end){
                assert(!memcmp(&a.atIndex(i),&b.atIndex(j),sizeof(Vertex)));
                ++i;++j;
            }
            if(t==4)assert(j==n.start+n.count);
            else {
                assert(j==b.edit[k][t].i);
                i=a.edit[k][t].j;j=b.edit[k][t].j;
            }
        }
        printf("%s door %u -> %u triangles, unchanged outside hinge plates and seams, fleck RNG %u\n",
            k?"right":"left",m.count/3,n.count/3,b.scuff[k]);
        assert(n.count<m.count);
    }
    assert(a.vertices.size()>b.vertices.size());
    printf("PASS both mesh slots + bounds + flags + RNG %u; V %zu -> %zu, T %zu -> %zu; buffer bytes saved %zu\n",
        b.r.state,a.vertices.size(),b.vertices.size(),a.indices.size()/3,b.indices.size()/3,
        (a.vertices.size()-b.vertices.size())*sizeof(Vertex)+(a.indices.size()-b.indices.size())*sizeof(uint32_t));
}
void contact(const Test& a,const Test& b){
    float original=1,embedded=1,oldGap=1,area=1;
    int count=0,steelHeads=0;
    for(int side:{-1,1}){
        int k=side>0;
        for(int level=0;level<3;level++){
            auto old=a.edit[k][level],part=b.edit[k][level];
            for(unsigned i=old.i;i<old.j;i++)original=fminf(original,len(xy(a.point(i)))-.012f);
            float z=level==0?.229f:level==1?.83f:2.318f;
            int under=0;
            std::vector<V> heads;
            for(unsigned i=part.i;i<part.j;i+=3){
                V p=b.point(i),q=b.point(i+1),r=b.point(i+2);
                V n=b.normal(i),cross=crossp(q-p,r-p);
                unsigned col=b.atIndex(i).color&0xffffff;
                area=fminf(area,.5f*len(cross));
                assert(std::isfinite(len2(p))&&fabsf(len2(n)-1)<1e-5f);
                // Builder::block uses explicit normals for the tiny screwdriver slots.
                assert(col==0x412f24||dotp(n,unit(cross))>.45f);
                for(V t:{p,q,r})if(len(xy(t))<.0115f){
                    embedded=fminf(embedded,.012f*cosf(pi/12)-len(xy(t)));
                    assert(fabsf(t.z-z)<.074f);
                    ++under;
                }
                // Each slotted head has a flat octagonal top; the fan origin
                // locates the fastening independently of its slot rotation.
                if((col!=0xc89961&&col!=0xb5a18b)||n.y>-.999f)continue;
                if(std::any_of(heads.begin(),heads.end(),[&](V x){return len2(p-x)<1.e-10f;}))continue;
                heads.push_back(p);++count;
                if(col==0xb5a18b){assert(side<0&&level==0);++steelHeads;}
                float u=-p.x*side;
                assert(fabsf(p.y+.051f)<2.e-6f);
                if(u<.0565f){
                    assert(u>.0068f&&u+.0068f<.0565f&&fabsf(p.z-z)<.018f);
                }else{
                    float rail=level?.853f:.257f;
                    assert(level<2&&u-.0068f>.036f&&u+.0068f<shutterWidth-.036f);
                    assert(fabsf(p.z-rail)+.0068f<.0145f);
                }
                // Project the fastener axis back into its own leaf.
                bool mounted=false;
                for(unsigned j=part.i;j<part.j;j+=3){
                    if((b.atIndex(j).params&255)!=WornSteel||b.normal(j).y>-.999f)continue;
                    V e=b.point(j),f=b.point(j+1),g=b.point(j+2);
                    if(fabsf(e.y+.049f)>.00001f)continue;
                    auto test=[&](V x,V y){return dotp(-Y,crossp(y-x,p-x))>=-1.e-8f;};
                    if(test(e,f)&&test(f,g)&&test(g,e))mounted=true;
                }
                assert(mounted);
            }
            assert(under>0&&heads.size()==(level<2?3u:2u));
            // The first end of the return is fully inside the twelve-sided pin.
            for(int i:{0,1,2,3}){
                auto p=b.point(part.i+i*6);
                assert(len(xy(p))<.012f*cosf(pi/12));
            }
        }
        auto old=a.edit[k][3],joint=b.edit[k][3];
        for(unsigned i=old.i;i<old.j;i++)oldGap=fminf(oldGap,-.0265f-a.point(i).y);
        for(unsigned i=joint.i;i<joint.j;i+=6){
            V p=b.point(i),q=b.point(i+1),u=b.point(i+2);
            assert(p.z<.2735f&&p.z>.2405f&&u.z>.8365f&&u.z<.8695f);
            assert(fminf(p.y,q.y)<-.0265f&&fmaxf(p.y,q.y)>-.0265f);
            assert(b.normal(i).y<-.5f);
        }
    }
    assert(count==16&&steelHeads==1&&area>1e-9f);
    printf("PASS hinge return: old pin gap >=%.2f mm, new ends embedded >=%.2f mm; %d heads over timber incl %d replacement; min area %.4f mm^2\n",
        original*1000,embedded*1000,count,steelHeads,area*1e6f);
    printf("PASS seam gap %.2f mm -> 0.20 mm penetration, all 8 joints reach upper + lower rails\n",oldGap*1000);
}
void travel(const Test& b){
    float jamb=1,clear=1,central=1,margin=1;
    for(int side:{-1,1}){
        for(auto span:b.edit[side>0])for(unsigned j=span.i;j<span.j;j++){
            V p=b.point(j),d=p+X*(side*shutterWidth*.5f);
            assert(fabsf(d.x)<.267f&&p.z>.127f&&p.z<2.76f);
            clear=fminf(clear,p.z-ledge);
            margin=fminf(margin,.061f-fabsf(p.y));
            for(int k=0;k<=120;k++){
                V q=pt(hingePose(side,k/120.f),p);
                float along=q.x*side;
                jamb=fminf(jamb,doorHalf-along);
                central=fminf(central,along);
            }
        }
    }
    printf("PASS 121 swing samples each: new vertices clear of sill by %.2f mm; inside jamb %.3f mm, camera box thickness margin %.2f mm; |world X| >= %.1f mm\n",
        clear*1e3f,jamb*1e3f,margin*1e3f,central*1e3f);
    assert(clear>.071f&&jamb>0&&margin>.009f&&central>.49f);
}
void disturbance(const Test& a,const Test& b){
    auto worldBox=[](const Test& s,int side,M pose){
        Bounds box;
        auto m=s.meshes[s.shutter[side>0]];
        for(unsigned i=m.start;i<m.start+m.count;i++)box.add(pt(pose,s.point(i)));
        return box;
    };
    float change=0;
    for(int side:{-1,1})for(int step=0;step<=12;step++)for(int loss=0;loss<=11;loss++){
        float knock=loss*.089f; // Draw.cpp drops both moving meshes at .99
        assert(knock<.99f);
        M pose=hingePose(side,step/12.f)*ry(-knock*side*.87f)*rx(-knock*.44f);
        auto old=worldBox(a,side,pose),now=worldBox(b,side,pose);
        change=fmaxf(change,simd_reduce_max(simd_max(simd_abs(old.l-now.l),simd_abs(old.h-now.h))));
    }
    printf("PASS 13 swings x 12 damage poses x 2 sides: largest transformed bounding plane change %.3f mm\n",1000*change);
    assert(change<.007f);
}

// Hand-read centres of the original lower and middle leaves (left then
// right) and the two front sill corners in the 1152x648 reference frames.
struct ShotFit{
    const char* name;V eye;float y;
    V observations[6];
    // Conservative screen rectangles read on the reference. For the
    // long, foreshortened roof in toy, distinguish the roof tip from the body.
    struct Box{float left,top,right,bottom;};
    Box car;
    Box roof{};
    float clearance(Bounds footprint)const{
        auto gap=[&](Box box){
            float dx=fmaxf(0,fmaxf(box.left-footprint.h.x,footprint.l.x-box.right));
            float dy=fmaxf(0,fmaxf(box.top-footprint.h.y,footprint.l.y-box.bottom));
            return hypotf(dx,dy);
        };
        return roof.right>0?fminf(gap(car),gap(roof)):gap(car);
    }
    float swing()const{return smooth(-1.65f,-.42f,y);}
    Camera solve()const{
        V world[6];
        int i=0;
        for(int side:{-1,1})for(float z:{.229f,.83f})
            world[i++]=pt(hingePose(side,swing()),v(-side*.041f,-.0505f,z));
        for(int side:{-1,1})world[i++]=v(side*.98f,-.0585f,ledge-.005f);
        Camera c;c.eye=eye;
        float yaw=.13f,pitch=-.05f,error=1.e9f,focal=0;
        for(float delta:{.032f,.004f,.0005f,.00006f}){
            float u=yaw,w=pitch;
            for(int a=-10;a<=10;a++)for(int b=-10;b<=10;b++){
                float az=u+a*delta,tilt=w+b*delta;
                c.angle(az,tilt);
                float num=0,den=0;
                V d[6];
                for(int j=0;j<6;j++){
                    V q=world[j]-eye;
                    d[j]=v(dotp(c.right,q),-dotp(c.up,q))/dotp(c.forward,q);
                    num+=dotp(d[j],observations[j]-v(576,324));den+=len2(d[j]);
                }
                float f=num/den,e=0;
                for(int j=0;j<6;j++)e+=len2(observations[j]-v(576,324)-f*d[j]);
                if(e<error){error=e;yaw=az;pitch=tilt;focal=f;}
            }
        }
        c.angle(yaw,pitch);c.tangent=324.f/focal;
        printf("%s swing %.4f yaw %.4f pitch %.4f tan %.4f reference fit %.2f px/coordinate RMS\n",
               name,swing(),yaw,pitch,c.tangent,sqrtf(error/12));
        assert(error<12*25);
        return c;
    }
};
// Occlusion is tested within the moving panel, not the outside scene.
bool clear(const Test& s,int k,V origin,V target){
    auto m=s.meshes[s.shutter[k]];
    V ray=target-origin;
    for(unsigned i=m.start;i<m.start+m.count;i+=3){
        V a=s.point(i),e=s.point(i+1)-a,f=s.point(i+2)-a;
        V p=crossp(ray,f),r=origin-a;
        float det=dotp(e,p);
        if(fabsf(det)<1.e-11f)continue;
        float u=dotp(r,p)/det;
        if(u<0||u>1)continue;
        V q=crossp(r,e);
        float v=dotp(ray,q)/det;
        if(v<0||u+v>1)continue;
        float t=dotp(f,q)/det;
        if(t>0&&t<.99994f)return false;
    }
    return true;
}
void shot(const Test& a,const Test& b,const ShotFit& s){
    Camera c=s.solve();
    for(int side:{-1,1}){
        auto m=hingePose(side,s.swing());
        int k=side>0;
        V local=pt(simd_inverse(m),s.eye);
        auto px=[&](V q){return c.project(pt(m,q))*v(1152,648,1);};
        Bounds old,now,shown;
        auto add=[&](const Test& obj,Bounds& box){
            auto part=obj.edit[k][0];
            for(unsigned i=part.i;i<part.j;i++)box.add(px(obj.point(i)));
        };
        add(a,old);add(b,now);
        int visible=0;
        float area=0,screenClearance=1e5f,aperture=1e5f;
        for(int level=0;level<3;level++){
            auto part=b.edit[k][level];
            for(unsigned i=part.i;i<part.j;i+=3){
                V p=b.point(i),q=b.point(i+1),r=b.point(i+2),u=(p+q+r)/3.f;
                Bounds footprint;
                for(V d:{p,q,r}){
                    V sample=px(d);
                    footprint.add(sample);
                    if(level<2){
                        V freeEdge=px(v(-side*shutterWidth,-.043f,d.z));
                        aperture=fminf(aperture,side*(sample.x-freeEdge.x));
                    }
                }
                screenClearance=fminf(screenClearance,s.clearance(footprint));
                if(level||dotp(b.normal(i),local-u)<=0||!clear(b,k,local,u))continue;
                V sample=px(u);
                if(sample.x<0||sample.x>=1152||sample.y<0||sample.y>=648)continue;
                V l=px(p),t=px(q),w=px(r);
                ++visible;shown.add(l);shown.add(t);shown.add(w);
                area+=fabsf(crossp(t-l,w-l).z)*.5f;
            }
        }
        printf("  %c low plate %.1fx%.1f -> %.1fx%.1f px, exposed samples %d (~%.0f px^2), x %.1f..%.1f, vehicle gap %.1f px, inward edge %.1f px\n",
               k?'R':'L',old.size().x,old.size().y,now.size().x,now.size().y,visible,area,shown.l.x,shown.h.x,screenClearance,aperture);
        assert(visible>0&&area>55&&screenClearance>20&&aperture>5);
        float minEdge=1e5f;
        M relative=hingePose(side,s.swing());
        for(float yaw:{-.14f,0.f,.14f})for(float pitch:{-.21f,0.f,.21f}){
            Camera angled=c;
            angled.angle(atan2f(c.forward.x,c.forward.y)+yaw,asinf(c.forward.z)+pitch);
            for(int level=0;level<2;level++){
                auto part=b.edit[k][level];
                for(unsigned i=part.i;i<part.j;i++){
                    V d=b.point(i);
                    V px=angled.project(pt(relative,d));
                    V edge=angled.project(pt(relative,v(-side*shutterWidth,-.043f,d.z)));
                    assert(px.z>0&&edge.z>0);
                    minEdge=fminf(minEdge,1152*side*(px.x-edge.x));
                }
            }
        }
        printf("    3 x 3 yaw/pitch perturbations: min projected edge gap %.1f px (including off-screen)\n",minEdge);
        assert(minEdge>8);
    }
}
void test(){
    Test a,b;a.build(false);b.build(true);
    unchanged(a,b);contact(a,b);travel(b);disturbance(a,b);
    shot(a,b,{"toy",/*toy*/,{v(411,268),v(408,156),v(749,267),v(753,156),v(400,288),v(763,287)},{544,350,736,552},{552,276,701,350}});
    shot(a,b,{"speed",/*speed*/,{v(408,326),v(404,199),v(790,325),v(795,200),v(393,350),v(806,348)},{583,361,716,520}});
    shot(a,b,{"door",/*door*/,{v(376,381),v(376,226),v(832,376),v(833,232),v(351,410),v(865,406)},{581,354,695,503}});
    shot(a,b,{"jump",/*jump*/,{v(269,507),v(281,241),v(928,465),v(918,277),v(216,581),v(991,507)},{578,338,720,511}});
}
}
int main(){setbuf(stdout,nullptr);alley::test();}
