#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {
inline void storyShelf(Builder& b) {
    Random age{18046};
    Mat oak=wood(0x916143,.61f),edge=wood(0xa77448,.72f),dark=wood(0x534032,.74f);
    Mat bronze(0x846844,WornSteel,.30f,.59f,.34f),cord(0x644631,Solid,1,.91f);
    auto matte=[](int c){return Mat(c,Solid,1,.85f);};
    b.at(v(-5.813f,-1.46f),[&]{
        // A recessed kick, broad ledges and a sliding panel with a flush finger cup.
        b.block(v(.172,0,.045),v(.318,1.728,.09),dark,.004);
        b.block(v(.186,0,.114),v(.366,1.842,.052),oak.rotUV(),.006);
        b.block(v(.192,0,.742),v(.384,1.884,.062),edge.rotUV(),.009);
        b.block(v(.014,0,.425),v(.024,1.743,.578),dark);
        for(float y:{-.89f,0.f,.89f})
            b.block(v(.188,y,.425),v(.344,.046,.579),oak.rotUV(),.005);
        b.block(v(.323,.445,.425),v(.031,.839,.552),paint(0x41635a,1.65f),.004);
        for(float y:{.058f,.832f})
            b.block(v(.342,y,.425),v(.033,.063,.551),oak.rotUV(),.004);
        for(float z:{.179f,.671f})
            b.block(v(.34,.445,z),v(.031,.714,.061),edge,.004);
        V cup=v(.34,.167,.425);
        auto oval=[](int j){float a=tau*(j%16)/16;return v(0,.026f*cosf(a),.077f*sinf(a));};
        for(int i=0;i<16;i++){
            V u=oval(i),d=oval(i+1),lip=cup+X*.006f;
            V a=u*v(0,.68,.86),c=d*v(0,.68,.86);
            b.quad(cup+u-X*.003f,cup+d-X*.003f,lip+d,lip+u,bronze);
            b.quad(lip+u,lip+d,lip+c,lip+a,bronze,X);
            b.quad(lip+a,lip+c,cup+c,cup+a,bronze.tint(.71f));
            b.tri(cup,cup+a,cup+c,matte(0x382e29),X);
        }

        // Three shallow bays. The middle box has its lid underneath the paper.
        for(float z:{.316f,.504f})
            b.block(v(.187,-.445,z),v(.329,.85,.024),oak.rotUV(),.003);
        for(int i=0;i<3;i++){
            float z=.14f+i*.188f,w=i==1?.634f:.572f;
            Mat box(i==0?0x574035:i==1?0x884f3a:0x385856,Straw,.174f,.88f);
            b.at(trans(v(i==1?.208f:.181f,-.455f+i*.024f,z))*rz(age.rnd(-.045f,.045f)),[&]{
                b.block(v(0,0,.045),v(.238,w,.09),box,.004);
                b.block(v(0,0,i==1?.015f:.099f),v(.251,w+.016,.03),box.tint(1.23f),.004);
                if(i==1){
                    // A contact strip tucked under the last sheet, beginning to curl over the lip.
                    Mat stock(0xcdaf84,Straw,.13f,.91f),film=matte(0x392d28);
                    b.block(v(0,0,.100),v(.225,w-.025,.020),stock.tint(.83f),.002);
                    b.block(v(-.002,-.004,.1165),v(.219,w-.031,.013),stock);
                    b.block(v(.012,.006,.126),v(.226,w-.031,.006),stock.tint(1.04f));
                    auto proof=[&](float u,float h){
                        return v(.140f-h*.0001f,-.198f+u*.001f+h*.00004f,.040f+h*.001f-u*.000015f);
                    };
                    V a=proof(0,72),d=proof(288,72),fold=v(-.005,0,.009),tail=fold-X*.023f;
                    V lip[]={proof(0,0),a,a+fold,a+tail};
                    V back[]={-X*.0015f,-X*.0015f,-Z*.0015f,-Z*.0015f};
                    for(int k=0;k<3;k++){
                        V u=lip[k],t=lip[k+1],across=d-a;
                        V p=u+back[k],q=t+back[k+1];
                        if(k)b.quad(u,u+across,t+across,t,film);
                        b.quad(p,q,q+across,p+across,film.tint(.78f));
                        b.quad(u,t,q,p,film);
                        b.quad(p+across,q+across,t+across,u+across,film);
                        if(!k)b.quad(p,p+across,u+across,u,film);
                    }
                    // Three successive exposures of the boat drying directly above it.
                    for(int j=0;j<3;j++){
                        auto p=[&](float u,float h){return proof(j*96+u,h);};
                        auto band=[&](float l,float r,float low,float high,Mat m){
                            b.quad(p(l,low),p(r,low),p(r,high),p(l,high),m);
                        };
                        Mat sea=matte(0x736f60),ink=matte(0x4a362b),sky=matte(0xbda77e).tint(.91f+j*.05f);
                        for(int h:{0,62})band(0,96,h,h+10,film);
                        band(0,5,10,62,film);band(91,96,10,62,film);
                        float l=12+j*8,r=l+53,m=l+29;
                        band(5,91,10,19,sea);
                        b.quad(p(5,19),p(l+6,19),p(l,27),p(5,27),sea);
                        b.quad(p(l+6,19),p(r-7,19),p(r,27),p(l,27),ink);
                        b.quad(p(r-7,19),p(91,19),p(91,27),p(r,27),sea);
                        band(5,91,27,31,sky);band(5,l+3,31,56,sky);
                        b.tri(p(l+3,31),p(m,31),p(m,56),ink);
                        b.tri(p(l+3,31),p(m,56),p(l+3,56),sky);
                        band(m,m+4,31,56,sky);
                        b.tri(p(m+4,31),p(r,31),p(m+4,49),ink);
                        b.quad(p(m+4,49),p(r,31),p(r,56),p(m+4,56),sky);
                        band(r,91,31,56,sky);band(5,91,56,62,sky);
                    }
                }else if(i==2){
                    // Waxed cord crosses behind a pair of brass-bound pasteboard buttons.
                    Mat tag(0xc4aa80,Straw,.18f,.89f),ink=matte(0x584134);
                    // The same pencilled 07 as the filter can in the radio.
                    b.at(trans(v(.119,-.102,.044))*rx(-.046f),[&]{
                        b.block(O,v(.006,.158,.054),tag,.001f);
                        auto mark=[](float y,float h){return v(.004f,y+.2f*h,h);};
                        for(int j=0;j<12;j++){
                            auto loop=[&](int i,float r){
                                float t=tau*(i%12)/12;
                                return mark(-.023f+.015f*r*cosf(t),.018f*r*sinf(t));
                            };
                            b.quad(loop(j,1),loop(j+1,1),loop(j+1,.61f),loop(j,.61f),ink,X);
                        }
                        b.quad(mark(.006,.012),mark(.037,.012),mark(.037,.018),mark(.007,.018),ink,X);
                        b.quad(mark(.010,-.017),mark(.017,-.017),mark(.037,.012),mark(.029,.012),ink,X);
                    });
                    for(float h:{.043f,.098f}){
                        V c=v(.137f,.123f,h);
                        b.rod(c-X*.019f,c,.008f,bronze,10);
                        auto rim=[&](int k){float t=tau*(k%10)/10;return Y*cosf(t)+Z*sinf(t);};
                        for(int k=0;k<10;k++){
                            V l=rim(k),r=rim(k+1),tip=c+X*.004f;
                            b.quad(c+l*.008f,c+r*.008f,c+r*.018f,c+l*.018f,bronze,-X);
                            b.quad(c+l*.018f,c+r*.018f,tip+r*.016f,tip+l*.016f,bronze);
                            b.quad(tip+l*.016f,tip+r*.016f,tip+r*.006f,tip+l*.006f,tag,X);
                            b.tri(tip+X*.002f,tip+l*.006f,tip+r*.006f,bronze.tint(.73f));
                        }
                    }
                    for(float s:{-1.f,1.f}){
                        float x=.131f+s*.00255f;
                        b.line({v(x,.123f-s*.005f,.043f),v(x,.123f-s*.0105f,.052f),
                                v(x,.123f+s*.0105f,.089f),v(x,.123f+s*.005f,.098f)},.00245f,tag,6);
                    }
                }else{
                    Mat band(0x99784f,Straw,.12f,.88f);
                    b.block(v(.119,-.095,.044),v(.004,.069,.081),band);
                    b.block(v(.125,-.095,.099),v(.005,.069,.030),band.tint(1.11f));
                    b.block(v(0,-.095,.114),v(.254,.069,.003),band);
                }
            });
        }

        // A continuous linen line seated in the two posts. Each peg straddles
        // the very point at which its print loads the line.
        auto hitch=[](int i){
            float y=abs(i)==2?.86f*(i/2):.551f*i;
            return v(.108f,y,1.368f+.17f*y*y+.013f*y);
        };
        for(int s:{-2,2}){
            V a=hitch(s);
            b.block(v(.099,a.y,1.163),v(.046,.048,.79),oak.rotUV(),.005);
            b.block(v(.099,a.y,.801),v(.063,.063,.059),bronze,.004);
            b.block(a-X*.009f,v(.055,.057,.043),bronze,.003);
        }
        for(int i=-2;i<2;i++)b.rod(hitch(i),hitch(i+1),.0046f,cord,7);

        // Three prints of the same waterfront. The frame and every strip of
        // emulsion tessellate the actual front face, with no raised ink layers.
        auto print=[&](int scene,float width,float height){
            for(int s:{-1,1})
                b.beam(v(s*.00595f-.0013f,0,-.037f),v(s*.021f,0,.049f),.021f,.011f,edge,.0015f,X);
            b.block(v(0,0,.004),v(.034,.025,.013),bronze,.002);
            Mat rim=matte(0xbfae90).tint(age.rnd(.95f,1.03f));
            Mat sky=matte(scene==0?0x829d9e:0x9e896e),ink=matte(scene==0?0x253f46:0x493426);
            Mat water=matte(scene==0?0x658389:0x82674e),wash=matte(scene==0?0x506a70:0x714736);
            Mat lime=matte(0xb89774);
            float w=width*.5f;
            auto image=[&](float u,float h){return v(0,(u-.5f)*(width-.035f),-.039f+(h-1)*(height-.075f));};
            V paper[]={v(0,-w,-height),v(0,w,-height),v(0,w,-.015),v(0,-w,-.015)};
            V inset[]={image(0,0),image(1,0),image(1,1),image(0,1)};
            V back=-X*.0026f;
            b.quad(paper[3]+back,paper[2]+back,paper[1]+back,paper[0]+back,rim,-X);
            for(int i=0;i<4;i++){
                int j=(i+1)%4;
                b.quad(paper[i],paper[j],inset[j],inset[i],rim,X);
                b.quad(paper[i]+back,paper[j]+back,paper[j],paper[i],rim.tint(.81f));
            }
            for(int i=0;i<36;i++){
                float u=i/36.f,t=(i+1)/36.f;
                V2 from=uv(0,0);
                auto band=[&](float l,float r,Mat dye){
                    // A broad falloff towards the edges of the negative, baked at build time.
                    auto expose=[&](float x,float y){
                        V p=image(x,y);
                        float gain=1.068f-.52f*(x-.46f)*(x-.46f)-.072f*y;
                        return b.vertex(p,X,b.flat(p,X),dye.tint(gain));
                    };
                    auto a=expose(u,from.x),c=expose(t,from.y);
                    auto d=expose(t,r),e=expose(u,l);
                    b.quadI(a,c,d,e);
                    from=uv(l,r);
                };
                if(scene<0){ // two sails and a shallow hull
                    if(i>=4 && i<32){
                        auto keel=[](int j){return .29f-.132f*clamp(std::min(j-3,33-j)*.24f);};
                        band(keel(i),keel(i+1),water);
                        band(.31,.31,ink);
                    }else band(.31,.31,water);
                    if(i==18)band(.91,.91,ink);
                    else if(i>=6 && i<17){
                        band(.35,.35,sky);
                        band(.39f+.043f*(i-6),.39f+.043f*(i-5),wash);
                    }else if(i>=20 && i<30){
                        band(.35,.35,sky);
                        band(.73f-.033f*(i-20),.73f-.033f*(i-19),ink);
                    }
                }else if(scene==0){ // three arches echo the workshop television
                    auto arch=[](int k){float x=(k-6)*.194f;return .19f+.284f*sqrtf(clamp(1-x*x));};
                    band(arch(i%12),arch(i%12+1),water);
                    band(.53,.53,ink);
                    band(.56,.56,rim);
                    auto hill=[](float x){return .69f+.083f*sinf(8*x+.7f)+.035f*sinf(17*x);};
                    band(hill(u),hill(t),wash);
                }else{ // the old shopfronts on the quay
                    int k=i%12;
                    float h=i/12==1?.676f:.54f;
                    band(.20,.20,water);
                    band(.26,.26,ink);
                    if(k==2 || k==3 || k==8 || k==9){
                        band(.32,.32,lime);
                        band(h-.065f,h-.065f,ink);
                    }
                    auto roof=[&](int j){return h+.114f-.019f*abs(j-6);};
                    band(roof(k),roof(k+1),lime);
                    band(roof(k)+.061f,roof(k+1)+.061f,wash);
                }
                band(1,1,sky);
            }
        };
        for(int i=-1;i<=1;i++){
            V a=hitch(i);
            b.at(trans(a)*rx(.25f*a.y+.012f)*rz(.051f*i)*ry(.067f),[&]{
                print(i,i==0?.471f:i<0?.382f:.337f,i==0?.355f:i<0?.327f:.399f);
            });
        }
    });
}
}
