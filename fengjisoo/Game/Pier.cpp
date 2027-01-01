#include "World.hpp"
#include "Craft.hpp"
namespace alley {
namespace {
struct Funfair{
    Scene& m;
    Mat salt=paint(0xf4dda2),lantern=Mat(0xffc879,Glow),green=paint(0x26847b),
        denim=lacquer(0x284f64),wooden=wood(0x995437,4),red=paint(0xb82b21),cream=paint(0xffedc6),
        sky=Mat(0x38c6ef,Glow),rose=Mat(0xff5b30,Lamp),gold=brass(),iron=steel(0x4e4846,.55);
    void tube(V a,V b,float r,Mat mat,int n=8){m.rod(a,b,r,mat,n,-1,true);}
    void span(V a,V b,float sag,int count){
        V dir=b-a;
        for(int j=0;j<count;j++){
            float u=float(j)/count,w=float(j+1)/count;
            V p=mix(a,b,u)-Z*sinf(u*pi)*sag,q=mix(a,b,w)-Z*sinf(w*pi)*sag;
            m.rod(p,q,.087,iron,5);
            V low=mix(p,q,.5f)-Z*len(dir)/count*.84f;
            m.tri(p,q-dir*.011,low,j%4==0?red:j%4==1?green:j%4==2?cream:Mat(0xe79a1d,Straw));
            m.ball(p,.293,j%2?lantern:rose,6,4);
        }
    }
    void welcome(V p,float w,Label text,Mat paint,float halfSpan=0,float setback=0){
        float h=w*.209;
        if(setback>0)p.z+=2.f;
        for(int d:{-1,1}){
            if(setback==0){
                // The wheel has its own low pontoon and short through-posts.
                tube(p+X*w*.39f*d,p+X*w*.39f*d-Z*(h+6.5),w*.019,denim);
                continue;
            }
            // Kiosks and gates can be eaten. Support the sign independently
            // from the rear planks, with both arms above the tile ridges.
            constexpr float deckTop=1.07f+.108f+.167f*.5f;
            V foot=v(p.x+d*halfSpan,p.y+setback,waterZ+deckTop);
            // The return trip sees the back at a shallow angle. Carry
            // the lower rail from underneath, clear of both painted faces.
            V mount=p+v(d*w*.425f,0,-h*.5f-.16f);
            V knee=v(foot.x,foot.y,mount.z);
            m.block(foot+Z*.29f,v(1.42,1.18,.64),iron);
            m.block((foot+knee)*.5f,v(.91,.96,knee.z-foot.z),denim);
            m.beam(knee,mount,.74f,.66f,denim);
            m.beam(knee-Z*1.48f,mix(knee,mount,.43f),.47f,.42f,salt);
        }
        m.shell(p,v(w,1.61,h),.63,.174,gold);
        m.shell(p,v(w-.88,1.76,h-.72),.69,.172,paint);
        for(int d:{-1,1}){
            m.letteringPanel(p+Y*.905*d,-X*d*w*.86,Z*h*.734,text,0x8c190d);
            for(int j=0;j<15;j++)m.ball(p+Z*(h*.497*d)+X*w*(j-7)*.067,.215,lantern,8,4);
        }
    }
    // A paper carp painted on the western fairground pier. Keep the plank
    // gaps and grain by cutting the colours directly into the top faces.
    void carpPlank(int i,V center,V h,Mat board){
        for(int side:{-1,1}){
            V q=center+X*h.x*side,u=Y*h.y,t=Z*h.z;
            m.quad(q-u-t,q+u-t,q+u+t,q-u+t,board,X*side);
        }
        V a=center-X*h.x+Z*h.z,b=center+X*h.x+Z*h.z;
        V2 edge=uv(-h.y,-h.y);
        auto band=[&](V2 next,Mat pigment){
            m.quad(a+Y*edge.x,b+Y*edge.y,b+Y*next.y,a+Y*next.x,pigment,Z);
            edge=next;
        };
        const Mat rice=wood(0xffebbb,4),ink=wood(0x123f54,4),redLead=wood(0xb22e23,4);
        float gap=.04f/(2*h.x+.08f);
        // A stroke along either edge, visible even with the stalls in place.
        auto wake=[&](bool foam){
            V2 t=(uv(i+1-gap,i+gap)-(foam?2.f:13.f))/(foam?10.f:9.f);
            V2 arc=t*(1.f-t)*4.f;
            V2 y=foam?11.85f+3.16f*arc+2.5f*t:-16.49f-3.68f*arc+1.45f*t;
            band(y,board);
            band(y+.22f+arc*(foam?2.f+2.68f*t:4.82f-2.7f*t),foam?rice:ink);
        };
        if(i>=13&&i<22)wake(false);
        // Section ordinates (belly, stripe, back) every two boards.
        if(i<20){
            constexpr V line[]={
                {-1.6,-.7,.2},{-9.6,3.3,6.7},{-12.7,4.7,9.3},{-13.4,4.4,10.6},
                {-12.3,3.1,10.2},{-9.9,2.1,8.4},{-3.65,.6,3.51},{-5.8,1.3,7.2},
                {-10.1,2.7,13.1},{-12.1,4.4,15.3}
            };
            int j=i-2,k=j/2;
            V2 t=uv(j+1-gap,j+gap); // The harbour entrance is at the +X end.
            V left=mix(line[k],line[k+1],t.x*.5f-k),right=mix(line[k],line[k+1],t.y*.5f-k);
            V2 belly=uv(left.x,right.x),stripe=uv(left.y,right.y),back=uv(left.z,right.z);
            band(belly,board);
            if(j==2||j==3){
                V2 eye=1.23f+1.41f*(1.f-simd_abs(t-3.f));
                band(.42f-eye,rice);
                band(.42f+eye,ink);
            }
            if(j>=5&&j<11){
                V2 u=(t-5.f)/6.f;
                V2 fin=-1.1f-4.17f*u;
                V2 span=.21f+12.8f*u*(1.f-u)*(1.f-.41f*u);
                band(fin-span,rice);
                band(fin+span,redLead);
            }
            if(j<13){
                band(stripe,rice);
                if(j>=5&&j<12){
                    V2 u=(t-5.f)/7.f;
                    band(stripe+(back-stripe)*(.04f+2.78f*u*(1.f-u)),redLead);
                }
                band(back,j<4?redLead:ink);
            }else{
                V2 u=(t-13.f)*.2f,split=.051f+.875f*u*u*(2.f-u);
                band(stripe+(belly-stripe)*split,rice);
                band(stripe+(back-stripe)*split,board);
                band(back,ink);
            }
        }
        if(i<12)wake(true);
        band(uv(h.y,h.y),board);
    }
    void deck(V p,float w,float l,bool carp=false){
        m.shell(p-Z*1.36,v(w,l,2.69),2.83,.35,green,4);
        m.shell(p-Z*.19,v(w+.2,l+.63,.45),2.69,.118,wooden,3);
        int n=ceilf(w/2.62f);
        for(int i=0;i<n;i++){
            float x=w*((i+.5f)/n-.5f);
            V center=p+X*x+Z*.108,size=v(w/n-.08,l-1.17,.167);
            Mat board=wooden.tint(1.2+.117*sin(i*3.207));
            // These 40 boards have buried bottoms and both ends inside the rails.
            // Reuse 120 hidden quads for the 82 carp and 38 wave cuts.
            int fromMouth=n-1-i;
            if(carp&&n==72&&l==45&&fromMouth>=2&&fromMouth<42)carpPlank(fromMouth,center,size*.5f,board);
            else m.block(center,size,board);
        }
        for(int side:{-1,1}){
            m.block(p+Y*(l*.5-.294)*side,v(w,.767,.63),salt);
            for(int j=1;j<n/2;j++){
                float x=w*(float(j*2)/n-.5);
                V foot=p+X*x+Y*side*(l*.5f-.03f);
                tube(foot-Z*1.54,foot+Z*.776,.379,iron);
                tube(foot+Z*.419,foot+Z*.828,.419,j%2?red:cream);
                if(j%4==0)m.ring(foot-Z*.311,Y,.991,.23,tire(),12,5);
                if(j%3==0)m.ball(foot+Z*.995,.384,lantern,7,4);
            }
        }
    }
    void route(V p,float length,float radius,float height,bool cable){
        p.z+=height;
        auto tie=[&](V a,V c,int j){
            V dir=unit(c-a),n=crossp(dir,Z);
            if(cable){
                for(int d:{-1,1})tube(a+Z*d*.446,c+Z*d*.446,.136,iron,6);
                return;
            }
            for(int d:{-1,1}){
                tube(a+n*3.07*d,c+n*3.07*d,.286,iron);
                tube(a+n*3.05*d+Z*.217,c+n*3.05*d+Z*.217,.159,gold,7);
            }
            m.beam(a,c,10.67,.728,red,0,Z);
            m.block((a+c)*.5-Z*.544,v(6.41,6.36,1.052),green);
            m.beam(a+n*4.28-Z*.031,a-n*4.28-Z*.031,1.157,.22,wooden,0,Z);
            if(j%3==0)m.ball(a+n*4.796+Z*.315,.417,j%2?lantern:rose,7,4);
        };
        for(int d:{-1,1}){
            int n=cable?2:58;
            for(int j=0;j<n;j++){
                V a=p+v(d*length*(1-2.f*j/n),-radius*d);
                tie(a,a-X*length*2.f*d/n,j);
            }
            int steps=19;
            for(int j=0;j<steps;j++){
                V c=p-X*d*length;
                auto pos=[&](int k){return c+v(-radius*sinf(k*pi/steps)*d,-radius*cosf(k*pi/steps)*d);};
                tie(pos(j),pos(j+1),j);
            }
        }
    }
};
}
void Scene::pier(){
    Funfair f{*this};
    pierMesh[0]=model([&]{
        for(int side:{-1,1}){
            V p=road(passX+side*77.5,311.2);
            cyl(p,12.33,1.9,f.green,22);
            cyl(p+Z*.9,11.11,.56,f.salt,22);
            ring(p+Z*1.19,Z,10.12,.316,f.gold,27);
            for(int j=0;j<12;j++)ball(p+heading(j*tau/12)*10.14f+Z*1.45f,.481,f.sky,7,4);
        }
    });
    pierMesh[1]=model([&]{
        for(int d:{-1,1}){
            f.deck(road(123*d+38*d,385,1.07),98,31);
            f.deck(road(d*123,534,1.07),187,45,d<0);
            f.welcome(road(93.7*d,545,28),37,d==1?Festival:FairQuay,f.red,14.43f,9.5f);
            for(int i=0;i<4;i++){
                V p=road((30.4+i*60.2)*d,513.4,1.26);
                float h=19.6f+5.62f*(i%2);
                f.tube(p,p+Z*h,.378,f.red);
                ball(p+Z*h,.806,f.lantern,9,5);
                if(i==3)continue;
                f.span(p+Z*h,p+v(d*60.2,0,i%2?19.6:25.22),6,14);
                for(int j=0;j<4;j++){
                    float u=.135f+.241*j;
                    float z=mix(h,i%2?19.6f:25.22f,u)-6*sinf(pi*u);
                    V start=p+v(u*60.2*d,0,z);
                    f.tube(start,start-Z*1.9,.079,f.gold);
                    lantern(start-Z*2.7,3.41,false);
                }
            }
            for(int j=0;j<3;j++){
                V t=road(d*(117+44*j),374,1.26);
                f.tube(t,t+Z*19.27,.396,f.denim);
                ball(t+Z*19.27,.73,f.lantern,9,5);
                if(j<2)f.span(t+Z*19.26,t+X*d*44+Z*19.26,3.81,13);
            }
        }
        // Half the 19 m kiosk pitch leaves both feet in the gaps behind the row.
        f.welcome(road(-161,391,25),34,RailPark,f.green,9.5f,8.f);
        f.welcome(road(161,391,26),33,HighCar,f.red,9.5f,8.f);
    });
    track=model([&]{
        f.route(road(-127,451),97,13.7,.432,false);
        for(int d:{-1,1}){
            f.deck(road(-127+d*65.1,451,1.08),51.1,11.07);
            for(int j=0;j<6;j++){
                V t=road(-127+d*(41.94+j*8.927),451,1.21);
                Craft temp{*this,Body::Carousel,false};
                at(trans(t)*scale(7.89f),[&]{temp.canopy(Z*.79,10,.515,.331,j%2?f.denim:f.red,f.cream);});
                f.tube(t,t+Z*6.831,.247,f.wooden);
            }
        }
    });
    cableLoop=model([&]{
        f.route(road(24,369),59,9.3,32.03,true);
        for(int side:{-1,1}){
            V a=road(24+side*59,369);
            f.tube(a-Z*.7,a+Z*36.8,1.03,f.denim);
            for(int j:{-1,1}){
                f.tube(a+Z*25,a+v(0,j*10.3,33.07),.677,f.red);
                f.tube(a+Z*33.97,a+v(0,j*11.47,33.97),.62,f.salt);
            }
            cyl(a+Z*36.92,3.684,1.612,f.green);
            ball(a+Z*38.46,1.956,f.lantern);
        }
    });
    turntable=model([&]{
        V pivot=road(132,468,.622);
        cyl(pivot,25.11,1.1,f.denim,46);ring(pivot+Z*.57,Z,24.64,.476,f.gold,46);
        for(int i=0;i<24;i++)ball(pivot+Z*.72+heading(i*tau/24)*23.82,.624,i%2?f.lantern:f.rose,9,4);
    });
    pierMesh[2]=model([&]{
        V base=road(0,535);
        shell(base-Z*.916,v(64,34.5,2.12),4,.53,f.denim);
        for(int j=0;j<14;j++){
            V t=base+v(j*4.35-28.2,-16.71,.626);
            ball(t,.818,j%2?f.rose:f.lantern,9,5);
        }
        f.welcome(base+v(0,-14.8,10.14),34.7,FairWheel,f.green);
    });
    pierMesh[3]=model([&]{
        V base=road(305,670,.771);
        cyl(base,40.52,3.431,f.green,46);
        cyl(base+Z*1.57,38.26,.294,f.denim,46);
        ring(base+Z*1.78,Z,28.35,.744,f.cream,46);
        for(int j=0;j<28;j++){
            V q=base+heading(tau*j/28)*36.82;
            ball(q+Z*1.953,.613,j%2?f.lantern:f.sky,7,5);
        }
        for(int side:{-1,1})block(base+v(7.56*side,0,1.811),v(3.84,27,.19),f.salt);
        block(base+Z*1.808,v(14.7,3.88,.19),f.cream);
    });
}
}
