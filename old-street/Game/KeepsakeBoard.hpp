#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {
inline void keepsakeBoard(Builder& b) {
    // Local X faces the room, local Y runs to the viewer's right. Clear both roof posts.
    b.at(basis(-X,-Y,Z,v(-2.7425f,-1.463f)),[&]{
        // Set the print level with the underside of the opposite paper counter.
        constexpr float middle=.711f;
        Mat walnut=wood(0x765239,.67f),bead=wood(0x966d47,.51f);
        Mat hook(0x806745,WornSteel,.24f,.58f,.37f),wire(0x514637,Solid,1,.72f);
        Mat film(0x392e29,Solid,1,.68f),mount(0xbaa98a,Plaster,1.43f,.84f);
        b.block(v(.021,0,middle),v(.021,.782,.447),walnut,.005);
        b.block(v(.032,0,middle),v(.006,.704,.384),mount,.002);
        b.block(v(.013,0,middle+.322f),v(.026,.039,.053),hook,.003);
        for(int s:{-1,1}){
            b.block(v(.006,s*.317,middle),v(.012,.042,.359),walnut);
            b.block(v(.033,s*.372,middle),v(.018,.035,.446),bead.rotUV(),.004);
            b.block(v(.032,0,middle+s*.208),v(.017,.713,.03),bead,.003);
            b.rod(v(.017,0,middle+.331f),v(.017,s*.277,middle+.215f),.0033f,wire,6);
            b.block(v(.036,s*.304,middle),v(.004,.008,.338),film);
            // Punch through to the buff mount. There is no bright paint in the holes.
            for(float z:{.143f,.166f})
                b.block(v(.036,0,middle+s*z),v(.004,.60,.006),film);
            for(int i=0;i<=15;i++){
                float l=i==0?-.30f:(i-7.5f)*.04f-.0115f;
                float r=i==15?.30f:(i-7.5f)*.04f+.0115f;
                // The rails close the ends, and the mount closes the back.
                float z=middle+s*.1545f;
                V a=v(.038f,l,z-.0085f),d=v(.038f,r,z-.0085f),up=Z*.017f,back=X*.004f;
                b.quad(a,d,d+up,a+up,film,X);
                b.quad(a-back,a,a+up,a+up-back,film,-Y);
                b.quad(d,d-back,d+up-back,d+up,film,Y);
            }
        }

        // A single hand-tinted harbour negative. Planar print coordinates are millimetres.
        Mat river(0x587277),sky(0xaba187),ink(0x323d41),hill(0x737f73),cream(0xc1ae87),rust(0x975338);
        auto photo=[&](V2 q){
            return v(.038f,(q.x-300)*.001f,middle+(q.y-140)*.001f);
        };
        auto expose=[&](V2 q,Mat m){
            V p=photo(q);
            float side=(q.x-300)/300;
            float gain=1.068f-.135f*side*side-.087f*(q.y/280);
            return b.vertex(p,X,b.flat(p,X),m.tint(gain));
        };
        auto face=[&](V2 a,V2 c,V2 d,V2 e,Mat m){
            auto k=expose(a,m);
            expose(c,m);expose(d,m);expose(e,m);
            b.quadI(k,k+1,k+2,k+3);
        };
        // Ferry with two decks and funnels in front of the low ridge.
        auto ridge=[](int j){
            constexpr float heights[]={164,193,154,227,190,207,151,120,44};
            int k=std::min(j/3,7);
            return mix(heights[k],heights[k+1],(j-3*k)/3.f);
        };
        for(int i=0;i<24;i++){
            float x=15*i;
            V2 last=uv(0,0);
            auto band=[&](float l,float r,Mat c){
                face(uv(x,last.x),uv(x+15,last.y),uv(x+15,r),uv(x,l),c);
                last=uv(l,r);
            };
            if(i>=2 && i<22){
                auto keel=[](int k){return 22.f+std::max(0,5-k)*4+std::max(0,k-18)*6;};
                band(keel(i),keel(i+1),river);
                band(61,61,ink);
                if(i>=4 && i<20){
                    band(71,71,cream);band(91,91,i%2?cream:ink);
                    band(102,102,cream);band(109,109,ink);
                    if(i>=6 && i<17){
                        band(124,124,i%2?ink:cream);band(131,131,cream);
                        if(i==8 || i==13){band(159,159,rust);band(173,173,ink);}
                    }
                }
            }else band(40,40,river);
            band(ridge(i),ridge(i+1),hill);
            band(280,280,sky);
        }
        face(uv(360,0),uv(600,0),uv(600,30),uv(360,30),river);
        face(uv(360,30),uv(600,30),uv(600,40),uv(360,40),ink);

        // The wheel, its two splayed supports and the sky partition one square.
        V2 hub=uv(480,160),rays[48],edge[48];
        for(int i=0;i<48;i++){
            constexpr float cut[]={0,.08f,.235f,.44f,.56f,.78f};
            V2 dir=across((1-i/6-cut[i%6])*pi*.25f).xy;
            rays[i]=dir;
            V2 p=hub+dir*(120.f/std::max(fabsf(dir.x),fabsf(dir.y)));
            if(i<=12)p.x=600;
            if(i>=12 && i<=24)p.y=280;
            if(i>=24 && i<=36)p.x=360;
            if(i>=36 || !i)p.y=40;
            edge[i]=p;
        }
        for(int i=0;i<48;i++){
            int j=(i+1)%48;
            V2 u=rays[i],r=rays[j];
            bool leg=i>=36 && i%6==3;
            auto k=expose(hub,rust);
            expose(hub+u*12,rust);expose(hub+r*12,rust);
            b.triI(k,k+1,k+2);
            face(hub+u*12,hub+u*86,hub+r*86,hub+r*12,i%6==0 || leg?ink:sky);
            face(hub+u*86,hub+u*94,hub+r*94,hub+r*86,ink);
            face(hub+u*94,hub+u*109,hub+r*109,hub+r*94,leg?ink:i%6==1?rust:sky);
            face(hub+u*109,edge[i],edge[j],hub+r*109,leg?ink:sky);
        }

        // A half pot hangs above the frame, with a flat back so the passage stays clear.
        Mat clay(0x9f6847,Plaster,.62f,.83f),glaze(0x487269,Glaze,.34f,.52f),soil(0x553b29,Grit,.64f);
        V pot=v(.01f,-.221f,1.271f);
        for(float s:{-1.f,1.f}){
            V screw=pot+v(.012f,s*.089f,.152f);
            b.block(screw,v(.044,.018,.029),hook,.003);
            b.rod(screw+X*.016f,pot+v(.033f,s*.077f,-.012f),.0029f,hook,6);
        }
        b.block(pot+v(-.005,0,-.059),v(.01,.111,.086),walnut);
        auto lip=[&](int i,float width,float z){
            float a=(i-6)*pi/12;
            return pot+v(.071f*cosf(a)*width,.091f*sinf(a)*width,z);
        };
        for(int i=0;i<12;i++){
            auto side=[&](float a,float z,float c,float h,Mat m){
                b.quad(lip(i,a,z),lip(i+1,a,z),lip(i+1,c,h),lip(i,c,h),m);
            };
            side(.65f,-.12f,.95f,-.025f,clay);
            side(.95f,-.025f,1,-.021f,glaze);side(1,-.021f,1,0,glaze);
            side(1,0,.90f,0,glaze);side(.90f,0,.90f,-.012f,clay);
            b.tri(pot-Z*.012f,lip(i,.90f,-.012f),lip(i+1,.90f,-.012f),soil,Z);
            b.tri(pot-Z*.12f,lip(i+1,.65f,-.12f),lip(i,.65f,-.12f),clay,-Z);
        }
        auto back=[&](float w,float z,float r,float h){
            b.quad(lip(0,w,z),lip(0,r,h),lip(12,r,h),lip(12,w,z),clay,-X);
        };
        back(.65f,-.12f,.95f,-.025f);back(.95f,-.025f,1,-.021f);back(1,-.021f,1,0);

        // Variegated leaves bend away from the soil. The centre fold carries the pale stripe.
        Random growth{201128};
        auto blade=[&](V base,V arch,V tip,float width,int steps){
            Mat green(blend(0x415c33,0x7e8e49,growth.rnd()),Leaf,1,.78f);
            for(int j=0;j<=steps;j++){
                float t=float(j)/steps;
                V p=mix(mix(base,arch,t),mix(arch,tip,t),t);
                V path=unit(mix(arch-base,tip-arch,t)),side=unit(crossp(X,path));
                float w=width*(.21f+.79f*smooth(0,.26f,t))*(1-.91f*t*t);
                for(int s:{-1,0,1}){
                    V q=p+side*(w*s)+X*(s?0.f:.34f*w);
                    auto k=b.vertex(q,unit(X+side*(.34f*s)),uv(.5f*(s+1),t),
                                    s?green:Mat(0x9eaa67,Leaf,1,.81f));
                    if(j && s>-1)b.quadI(k-4,k-1,k,k-3);
                }
            }
        };
        for(int i=-4;i<=4;i++){
            float span=.045f*i,drop=growth.rnd(.079f,.181f),rise=growth.rnd(.182f,.238f);
            V base=pot+v(i%2?.024f:.031f,.006f*i,-.016f),arch=pot+v(.059f,span*.76f,rise);
            V tip=pot+v(growth.rnd(.024f,.067f),span,i%3==0?.082f:-drop);
            if(!i){arch=pot+v(.042,.012,.084);tip=pot+v(.036,.018,.127);}
            blade(base,arch,tip,.010f,8);
        }
        // A continuous runner shares the leaves' wind displacement all the way to the bud.
        V node=pot+v(.053f,.214f,-.135f);
        V root=pot+v(.034,.024,-.016),a=pot+v(.066,.084,.12),d=pot+v(.070,.168,.095);
        Mat stem(0x737945,Leaf,1,.82f);
        for(int i=0;i<=8;i++){
            float t=i/8.f;
            V l=mix(mix(root,a,t),mix(a,d,t),t),r=mix(mix(a,d,t),mix(d,node,t),t);
            V p=mix(l,r,t),dir=unit(r-l),u=unit(crossp(X,dir)),w=crossp(dir,u);
            auto k=b.vertex(p+u*.0027f,u,uv(.0f,t),stem);
            for(int j=1;j<5;j++){
                V n=u*cosf(tau*j/5)+w*sinf(tau*j/5);
                b.vertex(p+n*.0027f,n,uv(j/5.f,t),stem);
            }
            if(i)for(int j=0;j<5;j++)b.quadI(k-5+j,k-5+(j+1)%5,k+(j+1)%5,k+j);
            if(i==8){
                auto tip=b.vertex(node,dir,uv(.5f,1),stem);
                for(int j=0;j<5;j++)b.triI(k+j,k+(j+1)%5,tip);
            }
        }
        for(int s:{-1,1})blade(node,node+v(.009,.048*s,.074),node+v(.007,.064*s,-.035),.0056f,4);
        blade(node,node+v(.008,.012,.042),node+v(.004,.018,.078),.0056f,4);

        // One small hand-tinted family proof clipped to the nearer stile.
        // The loose edge falls towards the wall, turning the faces up the aisle.
        auto card=[](float u,float h){
            return v(.04075f-u*.000195f-h*.000010f,.389f+u*.00088f+h*.000029f,.493f+h*.001f-u*.000026f);
        };
        Mat paper(0xcab28c,Solid,1,.87f),wash(0x86a09b),hair(0x372d2a),skin(0xa46243);
        V rim[]={card(0,0),card(166,0),card(166,210),card(0,210)};
        V crop[]={card(11,24),card(155,24),card(155,200),card(11,200)};
        // Expose the centre slightly more, on a single matte sheet with no layers of raised ink.
        V n=unit(crossp(rim[1]-rim[0],rim[3]-rim[0])),centre=card(83,114),stock=-X*.001f;
        auto tone=[&](Mat dye,std::initializer_list<V> points){
            dye.rough=paper.rough;
            uint32_t k=0;
            for(V p:points){
                V q=p-centre;
                k=b.vertex(p,n,b.flat(p,n),dye.tint(1.048f-7.8f*q.y*q.y-5.9f*q.z*q.z));
            }
            if(points.size()==3)b.triI(k-2,k-1,k);
            else b.quadI(k-3,k-2,k-1,k);
        };
        for(int i=0;i<4;i++){
            int j=(i+1)%4;
            tone(paper,{rim[i],rim[j],crop[j],crop[i]});
            b.quad(rim[i]+stock,rim[j]+stock,rim[j],rim[i],paper.tint(.81f));
        }
        b.quad(rim[3]+stock,rim[2]+stock,rim[1]+stock,rim[0]+stock,paper.tint(.89f));
        // Shoulder, neck, chin, hairline, crown. The two sitters lean towards one another.
        using Contour=std::array<V,5>;
        auto sitter=[&](int left,int right,Contour l,Contour r,bool child){
            V bl=card(left,24),br=card(right,24),tl=card(left,200),tr=card(right,200);
            V collar=child?card(121,55):card(52,75);
            Mat coat=child?rust:Mat(0x2f5152);
            tone(coat,{bl,br,r[0],collar}); tone(coat,{bl,collar,l[1],l[0]});
            tone(coat,{collar,r[0],r[1]}); tone(child?cream:paper,{collar,r[1],l[1]});
            V cheek=mix(l[2],r[2],child?.35f:.60f),brow=mix(l[3],r[3],child?.22f:.76f);
            if(child){
                tone(skin,{l[1],r[1],cheek,l[2]}); tone(hair,{r[1],r[2],cheek});
            }else{
                tone(hair,{l[1],cheek,l[2]}); tone(skin,{l[1],r[1],r[2],cheek});
            }
            tone(child?skin:hair,{l[2],cheek,brow,l[3]});
            tone(child?hair:skin,{cheek,r[2],r[3],brow});
            tone(hair,{l[3],r[3],r[4],l[4]});
            tone(wash,{l[0],l[1],l[2]}); tone(wash,{l[0],l[2],l[3],tl});
            tone(wash,{tl,l[3],l[4]}); tone(wash,{l[4],r[4],tr,tl});
            tone(wash,{r[0],r[2],r[1]}); tone(wash,{r[0],tr,r[3],r[2]});
            tone(wash,{tr,r[4],r[3]});
        };
        sitter(11,89,{card(11,91),card(35,107),card(24,138),card(30,166),card(47,180)},
                     {card(89,72),card(63,108),card(78,122),card(85,147),card(71,173)},false);
        sitter(89,155,{card(89,72),card(108,78),card(94,93),card(93,114),card(103,128)},
                      {card(155,53),card(132,74),card(142,91),card(139,113),card(121,131)},true);

        // Folded brass photo corner. The open diagonal takes the print.
        // A narrow tang enters the existing wooden bead from the side.
        V fold=X*.0012f,backing=-X*.0034f;
        V low=card(-1.5f,183)+fold,high=card(-1.5f,211.5f)+fold,tip=card(27,211.5f)+fold;
        V rootLow=v(.034f,.381f,low.z),rootHigh=v(.034f,.381f,high.z);
        V press=(low+high+tip)/3.f+X*.0014f;
        b.tri(low,tip,press,hook);
        b.tri(tip,high,press,hook.tint(1.35f));
        b.tri(high,low,press,hook.tint(1.17f));
        // The dimple on the back pinches the 1 mm stock.
        V pinch=(low+high+tip)/3.f-X*.0018f;
        b.tri(high+backing,tip+backing,pinch,hook);
        b.tri(tip+backing,low+backing,pinch,hook);
        b.tri(low+backing,high+backing,pinch,hook);
        b.quad(tip+backing,high+backing,high,tip,hook);
        b.quad(rootLow,low,high,rootHigh,hook);
        b.quad(rootHigh+backing,high+backing,low+backing,rootLow+backing,hook);
        b.quad(rootLow+backing,low+backing,low,rootLow,hook);
        b.quad(high+backing,rootHigh+backing,rootHigh,high,hook);
    });
}
}
