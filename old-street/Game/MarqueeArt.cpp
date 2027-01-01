#include "Play.hpp"

namespace alley {
namespace mq=marquee;
void Scene::buildMarquee(){
    auto& a=marqueeArt;
    Mat red=paint(0xa93e2d,.667f).edge(.19f),teal=paint(0x30645f,.723f);
    Mat dark=steel(0x514744),iron=steel(0x927969,.46f),gold=brass(0xe5b057);
    Mat oak=wood(0x916446),honey=wood(0xecbb7b,.531f);
    Mat amber=Mat(0xffb637,Lamp),bulb=Mat(0xffce71,Glow);
    Mat silk(0xfcdeac,KoiPoster,.4f,.69f);
    float top=mq::lintel,bottom=mq::sill;
    a.casework=model([&]{
        V window=mq::opening;
        for(int s:{-1,1}){
            float x=mq::x+s*(mq::half+.031f);
            block(v(x,0,window.z),v(.066,.093,top-bottom+.091f),teal,.0051f);
            for(int j=0;j<=8;j++){
                V cap=v(x,-.063f,bottom+.047f+j*.129f);
                block(cap,v(.043,.031,.071),oak,.004);
                ball(cap-Y*.021f,.0146f,amber,8,5);
                bolts(cap+Y*.123f,.0083f,gold);
            }
            for(float z:{bottom,top}){
                V center=v(mq::x,.021f*s,z);
                block(center,v(1.046,.074,.048),oak,.004);
                block(center+Y*.038f*s,v(1.031,.009,.007),gold,.001);
            }
            for(int k=0;k<4;k++){
                V p=v(mq::x+s*(.102f+.122f*k),.0f,top+.061f);
                rod(p-Y*.054f,p+Y*.054f,.008f,iron,6);
                ball(p-Y*.062f,.022f,bulb,9,5);
                ball(p+Y*.062f,.022f,bulb,9,5);
            }
            V post=mq::hinge+X*s*.507f;
            block(post-Z*.092f,v(.114,.159,.186),teal,.006);
            block(post+Z*.125f,v(.053,.051,.336),red,.005);
            ring(post+Z*.278f,Z,.039,.011,gold,12,6);
            ball(post+Z*.311f,.031f,bulb,11,6);
            V carrier=v(x,-.124f,cinema::deck-.073f);
            block(carrier,v(.107,.273,.161),teal,.009);
            for(float y:{-.166f,-.061f})bolts(v(x,y,cinema::deck+.009f),.011,dark);
        }
        // A brass bicycle transmission cranks the old delivery hatch.
        V p=mq::hinge-X*.558f+Z*.128f;
        rod(p-X*.053f,p+X*.036f,.029,iron,13,-1,true);
        for(int s:{-1,1})rod(p+Y*.104f*s,p+Z*1.329f+Y*.104f*s,.0067f,dark,7);
        block(p+Z*1.279f,v(.163,.311,.162),teal,.007);
        V label=v(mq::x,-.072f,mq::lintel+.172f);
        block(label,v(.874,.029,.171),red,.004);
        letteringPanel(label-Y*.017f,X*.823f,Z*.141f,FilmClub,0xf9ce82);
        for(int k:{-1,1})bolts(label+X*.408f*k-Y*.021f,.009,gold);
    });
    a.pulley=model([&]{
        ring(O,X,.114f,.016f,gold,22,7);
        ring(O,X,.097f,.0074f,dark,22,6);
        rod(-X*.022f,X*.023f,.029f,gold,14,-1,true);
        for(int j=0;j<12;j++){
            V d=v(0,cosf(j*pi/6),sinf(j*pi/6));
            rod(d*.021f,d*.111f,.0064f,iron,6);
            block(d*.123f,v(.018,.018,.018),j%3?gold:red);
        }
    });
    float run=mq::throat-cinema::front;
    a.tray=model([&]{
        for(int i=0;i<7;i++){
            float x=(i-3)*.128f;
            block(v(x,run*.5f,-.049f),v(.126,run,.057),i%2?honey:oak,.002);
        }
        for(int s:{-1,1}){
            V a=v(s*.448f,0,-.021f),b=a+Y*run;
            rod(a,b,.028f,gold,11,-1,true);
            rod(a+Z*.097f,b+Z*.097f,.0115f,red,8,-1,true);
            for(int k=0;k<7;k++){
                V p=mix(a,b,(k+.16f)/6.3f);
                rod(p,p+Z*.105f,.0088f,dark,7);
                ball(p+Z*.108f,.013f,gold,8,4);
            }
        }
        for(int k=0;k<16;k++){
            V ax=v(.0f,(k+.5f)*run/16.f,-.019f);
            rod(ax-X*.429f,ax+X*.429f,.023f,iron,9,-1,true);
            for(int s:{-1,1})ring(ax+X*.397f*s,X,.023f,.0038f,gold,10,5);
        }
    });
    a.track=model([&]{
        for(int side:{-1,1})rod(v(.128f*side,-.053f,.011f),v(0,.039f,.011f),.011f,bulb,7,-1,true);
    });
    a.hook=model([&]{
        block(O,v(.936,.047,.098),red,.01f);
        for(int i=-6;i<=6;i++){
            V p=X*.068f*i-Y*.024f;
            quad(p+v(-.031f,0,-.048f),p+v(-.001f,0,-.048f),p+v(.037f,0,.048f),p+v(.008f,0,.048f),honey,-Y);
        }
        for(int j:{-1,1})bolts(X*j*.437f-Y*.024f,.008,gold);
    });
    Random tears{2711943};
    V perforation[mq::sheets+1][mq::tiers+1];
    for(int x=0;x<=mq::sheets;x++)for(int k=0;k<=mq::tiers;k++){
        float sx=mq::x-mq::half+mq::sheet*x,sz=bottom+k*mq::strip;
        bool border=x==0||x==mq::sheets||k==0||k==mq::tiers;
        perforation[x][k]=v(sx,0,sz)+(border?O:tears.box(.043f,.02f,.087f));
    }
    // Adjacent scraps use the same crinkled edges, so the unbroken poster
    // displays one continuous woodcut from both sides of the building.
    for(int i=0;i<mq::pieces;i++)a.part[i]=model([&]{
        int x=i%mq::sheets,z=i/mq::sheets;
        V p=perforation[x][z],u=perforation[x+1][z],t=perforation[x+1][z+1],q=perforation[x][z+1];
        V center=(p+u+t+q)*.25f+Y*tears.rnd(-.011f,.014f);
        for(auto edge:{std::pair{p,u},std::pair{u,t},std::pair{t,q},std::pair{q,p}}){
            V b=edge.first,d=edge.second;
            V mid=(b+d)*.5f;
            mid.x+=.014f*sinf((b.z+d.z)*73.f);
            mid.z+=.021f*sinf((b.x+d.x)*39.4f);
            if(fabsf(b.x-d.x)<.0001f)mid.x=b.x;
            if(fabsf(b.z-d.z)<.0001f)mid.z=b.z;
            tri(b,mid,center,silk);tri(mid,d,center,silk);
        }
    });
    a.print=joined(a.part[0],a.part[mq::pieces-1]);
    // Sew the panels and the piping into a single continuous surface.
    Mat hem(0xffcd78,CanopyLinen,.161f,.713f);
    for(int i=0;i<mq::ribs;i++)a.rib[i]=model([&]{
        Mat cloth(i%2?0xbe4431:0xffe599,CanopyLinen,.233f,.832f);
        float begin=-1.f+2.f*i/mq::ribs,end=begin+2.f/mq::ribs;
        auto pin=[&](float u,float t){
            return v(u*mq::breadth,t*mq::reach,mq::height(u,t)-mq::canvas.z);
        };
        for(int k=0;k<11;k++){
            float y=-1.f+2.f*k/11,y2=y+2.f/11;
            V b=pin(begin-.001f,y),d=pin(begin-.001f,y2);
            V c=pin(end+.001f,y),e=pin(end+.001f,y2);
            quad(b,c,e,d,cloth);quad(b,d,e,c,cloth.tint(.76f),-Z);
            rod(b,d,.0029f,hem,5);
        }
        for(int j=0;j<9;j++){
            auto tip=[&](int k){
                float u=mix(begin,end,k/9.f);
                return pin(u,1)-Z*(.048f+.052f*sinf(pi*k/9.f));
            };
            V b=tip(j),d=tip(j+1);
            quad(pin(mix(begin,end,j/9.f),1),pin(mix(begin,end,(j+1)/9.f),1),d,b,cloth,Y);
            rod(b,d,.0034f,hem,6);
        }
    });
    a.cover=joined(a.rib[0],a.rib[mq::ribs-1]);
    a.lip=model([&]{rod(-X*.844f,X*.844f,.017f,iron,9,-1,true);});
}
}
