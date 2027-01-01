#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {
inline void banyanWell(Builder& b) {
    const V tree=v(-4.64f,-3.60f);
    constexpr float bed=-.007f;
    Random weather{190717};
    // A single continuous wet bed. Share the four exact edges with StudioFloor.
    constexpr int n=12;
    for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
        V p=v(mix(-5.26f,-4.02f,float(i)/n),mix(-4.22f,-2.98f,float(j)/n));
        float r=len(p-tree),bank=1-smooth(.17f,.38f,r);
        p.z=bed+.013f*bank;
        float moist=clamp(.73f-.46f*r+weather.rnd(-.18f,.18f));
        Mat dirt(blend(0x704f34,0x443427,moist),Grit,1.29f,.83f-.36f*moist);
        auto k=b.vertex(p,Z,b.flat(p,Z),dirt,.96f-.28f*bank);
        if(i && j)b.quadI(k-n-2,k-n-1,k,k-1);
    }

    // Grey fired bricks with individually broken corners and a worn sloping arris.
    auto brick=[&](V out,float a,float d,float h){
        V along=crossp(Z,out),center=tree+out*.569f+along*((a+d)*.5f);
        float l=.522f,r=.616f;
        float u=weather.rnd(.008f,.024f),w=weather.rnd(.006f,.017f);
        V2 edge[]={{l+u,a},{r-.008f,a},{r,a+w},{r,d-u},{r-w,d},{l+.009f,d},{l,d-.007f},{l,a+u}};
        Mat clay=stone(0x687977,1.08f).tint(weather.rnd(.88f,1.07f));
        V foot[8],lip[8],top[8];
        for(int i=0;i<8;i++){
            V p=tree+out*edge[i].x+along*edge[i].y;
            foot[i]=p-Z*.012f;
            lip[i]=p+Z*(h-weather.rnd(.004f,.009f));
            top[i]=mix(p,center,.104f)+Z*h;
        }
        for(int i=0;i<8;i++){
            int j=(i+1)%8;
            b.quad(foot[i],foot[j],lip[j],lip[i],clay.tint(.83f));
            b.quad(lip[i],lip[j],top[j],top[i],clay.tint(1.08f));
            b.tri(center+Z*h,top[i],top[j],clay,Z);
        }
    };
    // The six existing buttresses cross the square obliquely. Leave their exits open.
    for(float s:{-1.f,1.f}){
        brick(X*s,-.513f,-.282f,.052f);
        brick(X*s,-.061f,.139f,.058f);
        brick(X*s,.146f,.365f,.054f);
        brick(Y*s,-.364f,-.153f,.051f);
        brick(Y*s,-.146f,.045f,.062f);
        brick(Y*s,.286f,.429f,.055f);
        brick(Y*s,.436f,.616f,.049f);
    }

    // The old tree's six buttresses extend beyond the square well. The joiner
    // has cut three pairs of shoes to the actual floor sections. Let damp soil
    // run up to each foot, then turn a low, worn iron lip down into the boards.
    auto shoe=[&](V out,V2 hub,std::initializer_list<V2> rim){
        V along=crossp(Z,out);
        auto place=[&](V2 p,float z){return tree+out*p.x+along*p.y+Z*z;};
        Mat loam(0x543b29,Grit,.81f,.96f),iron(0x41504c,WornSteel,.58f,.84f,.18f);
        Mat wear(0x9c7951,WornSteel,.48f,.68f,.32f);
        V soil=place(hub,.009f),a[4]{},next[4]{},first=O;
        int i=0;
        for(V2 q:rim){
            bool end=i==0||i+1==int(rim.size());
            V2 dir=(q-hub)*((i<3||i+2>=int(rim.size()))?.23f:1.f);
            next[0]=place(q,end?-.008f:.0043f);
            next[1]=place(q+dir*.023f,end?-.008f:.0066f);
            next[2]=place(q+dir*.123f,end?-.008f:.0078f);
            next[3]=place(q+dir*.165f,-.009f);
            if(!i)first=next[0];
            else{
                b.tri(soil,a[0],next[0],loam);
                b.quad(a[0],a[1],next[1],next[0],iron.tint(.72f));
                b.quad(a[1],a[2],next[2],next[1],iron.tint(i%3==1?.92f:1.03f));
                b.quad(a[2],a[3],next[3],next[2],wear);
            }
            for(int j=0;j<4;j++)a[j]=next[j];
            ++i;
        }
        b.tri(soil,a[0],first,loam);
    };
    for(float s:{-1.f,1.f}){
        shoe(X*s,uv(.731f,-.193f),{
            uv(.549f,-.252f),uv(.594f,-.264f),uv(.624f,-.275f),
            uv(.651f,-.292f),uv(.757f,-.321f),uv(.847f,-.284f),
            uv(.873f,-.252f),uv(.868f,-.156f),uv(.817f,-.116f),uv(.739f,-.078f),
            uv(.656f,-.082f),uv(.596f,-.084f),uv(.546f,-.097f)});
        shoe(Y*s,uv(.739f,.187f),{
            uv(.548f,.088f),uv(.595f,.076f),uv(.662f,.064f),uv(.736f,.072f),uv(.826f,.103f),
            uv(.886f,.191f),uv(.874f,.233f),uv(.807f,.299f),uv(.706f,.309f),
            uv(.65f,.278f),uv(.595f,.265f),uv(.541f,.249f)});
        shoe(X*s,uv(.547f,.544f),{
            uv(.535f,.392f),uv(.579f,.403f),uv(.657f,.493f),uv(.667f,.614f),
            uv(.638f,.649f),uv(.565f,.671f),uv(.445f,.614f),uv(.393f,.547f)});
    }

    // The rootlets emerge from and return to earth, even after the main tree is gone.
    auto root=[&](V a,V curl,V tip,float radius){
        V side=unit(crossp(Z,tip-a));
        Mat bark(0x6c4c31,Bark,.59f,.79f);
        for(int j=0;j<=6;j++){
            float t=j/6.f,r=radius*(1-.78f*t);
            V p=tree+mix(mix(a,curl,t),mix(curl,tip,t),t)-Z*.012f;
            for(int i=0;i<=4;i++){
                float u=(i-2)*pi*.25f;
                V q=p+side*(sinf(u)*r)+Z*(cosf(u)*sinf(t*pi)*1.31f*r);
                auto k=b.vertex(q,unit(side*sinf(u)+Z*cosf(u)),uv(t*.37f,u*radius),bark);
                if(i && j)b.quadI(k-6,k-1,k,k-5);
            }
        }
    };
    root(v(.338,-.14),v(.503,-.252),v(.464,-.474),.039f);
    root(v(.438,-.306),v(.369,-.326),v(.314,-.499),.022f);
    root(v(.291,.146),v(.428,.242),v(.508,.159),.028f);
    root(v(-.221,.295),v(-.419,.508),v(-.485,.331),.036f);
    root(v(-.264,-.228),v(-.359,-.222),v(-.516,-.136),.032f);

    auto moss=[&](V p,V u,V w){
        V normal=unit(crossp(u,w)),ring[10];
        Mat green(0x58663c,Plaster,.37f,.98f);
        for(int i=0;i<10;i++){
            V2 d=across(-i*tau/10).xy;
            ring[i]=tree+p+(u*d.x+w*d.y)*weather.rnd(.73f,1.06f)-normal*.0012f;
        }
        for(int i=0;i<10;i++)
            b.tri(tree+p+normal*.0036f,ring[i],ring[(i+1)%10],green.tint(weather.rnd(.91f,1.07f)));
    };
    moss(v(.553,.191,.054),X*.021f,Y*.034f);
    moss(v(.566,.164,.054),X*.015f,Y*.012f);
    moss(v(.616,-.334,.012),Y*.038f,Z*.015f);
    moss(v(.222,.558,.051),X*.038f,Y*.019f);
    moss(v(-.572,.413,.052),X*.03f,Y*.057f);
    moss(v(-.352,.365,bed),X*.071f,Y*.038f);
    moss(v(.358,-.409,bed),X*.039f,Y*.061f);

    // A folded blade, tip and midrib in the existing leaf material's UV convention.
    auto leaf=[&](V p,float angle,float span,int tint){
        V d=heading(angle)*span,w=crossp(d,Z)*.227f;
        Mat dry(tint,Leaf,1,.89f);
        V o=tree+p;
        auto k=b.vertex(o-d*.5f+Z*.002f,Z,uv(.5f,0),dry);
        b.vertex(o-Z*.0003f,Z,uv(.5f,.5f),dry);
        b.vertex(o+d*.5f+Z*.005f,Z,uv(.5f,1),dry);
        for(int s:{-1,1}){
            V n=unit(Z-w*(9.f*s));
            auto q=b.vertex(o-d*.193f+w*s+Z*.004f,n,uv(s>0,.32f),dry);
            b.vertex(o+d*.18f+w*(.82f*s)+Z*.003f,n,uv(s>0,.68f),dry);
            if(s>0){ b.triI(k,q,k+1);b.quadI(k+1,q,q+1,k+2); }
            else { b.triI(k,k+1,q);b.quadI(k+1,k+2,q+1,q); }
        }
    };
    leaf(v(.569,.286,.054),.24f,.109f,0xa67d38);
    leaf(v(-.013,-.569,.062),1.83f,.089f,0x8b8437);
    leaf(v(.398,.295,bed),1.27f,.094f,0x9a722f);
    leaf(v(-.41,.464,bed),2.19f,.091f,0x887331);
}
}
