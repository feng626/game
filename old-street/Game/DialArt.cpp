#include "Play.hpp"

namespace alley {
namespace {
using namespace dial;
constexpr int slices=14,bandsOfWood=10;
// The two sides of a joint use identical grain lines, in dial space. A
// broken section exposes the darker glue and the pale fibres underneath it.
float split(int edge,int row){
    float n=float((edge+petals)%petals);
    float k=float(row);
    return sinf(k*2.27f+n*21.88f)*.031f+cosf(k*3.52f+n*1.89f)*.017f;
}
float spoke(int i,int j,int k){
    float t=j/float(slices);
    return angle(i)+(t-.5f)*tau/petals+
           split(i,k)*powf(1-t,2)+split(i+1,k)*t*t;
}
constexpr float rims[bandsOfWood+1]={.032f,.038f,.043f,.051f,.064f,.077f,.088f,.098f,.110f,.117f,radius};
constexpr float crown[bandsOfWood+1]={.017f,.023f,.024f,.020f,.021f,.023f,.022f,.023f,.024f,.021f,.014f};
V chipEdge(int i,int j,int k,int side,bool broken){
    float a=spoke(i,j,k);
    float mouth=std::max(0.f,1.f-fabsf(j-8.f)/6.f);
    float deep=.003f+.011f*mouth+.003f*sinf(2.31f*j+i*2.48f)*sinf(j*.9f);
    float inner=.001f+(.034f+deep)*mouth;
    float skew=(side>0?.56f:1.f)*smooth(.36f,.92f,k/float(bandsOfWood));
    float r=rims[k]-(broken?inner*skew:0);
    float inset=side>0?.79f:1.f;
    // At the seams a narrow bevel catches the rim light, leaving the
    // actual shared boundary exposed when a segment bends away.
    float roll=(j==0||j==slices)?.0042f:(j==1||j==slices-1)?.00036f:0.f;
    float y=side*inset*(crown[k]-roll);
    if(side<0&&broken)y+=deep*smooth(.32f,.95f,k/float(bandsOfWood))*.55f;
    return radial(a)*r+Y*y;
}
void makePetal(Builder& b,int i,bool cut){
    Mat jade=lacquer(i%3==0?0x18968a:0x116760,.345f).edge(.12f);
    Mat vermilion=lacquer(i%2==0?0xde4822:0xeb6634,.33f).edge(.12f);
    Mat colorCoat=(i==1||i==3||i==5)?jade:vermilion;
    Mat cream(0xffedad,Glaze,.32f,.48f,.14f),gold=brass(0xffcd77);
    Mat rim=lacquer(0x194941,.357f).edge(.19f);
    Mat oak=wood(0xc5844b,.17f),heart(0xf2c183,SplitFibre,.174f,.73f);
    auto point=[&](int j,int k,int side){return chipEdge(i,j,k,side,cut)-origin(i);};
    for(int j=0;j<slices;j++){
        for(int k=0;k<bandsOfWood;k++){
            Mat color=k<2?gold:k==2?cream:k==3?rim:k<8?colorCoat:k==8?gold:jade;
            if(j==0||j==slices-1)color=color.tint(.81f);
            if(k>=4&&k<8&&(j==1||j==slices-2))color=colorCoat.edge(.38f);
            if(cut&&j>=3&&j<13&&k>=7)color=k==7?oak:heart.tint(1+.14f*sinf(5.26f*j+k));
            b.quad(point(j,k,-1),point(j+1,k,-1),point(j+1,k+1,-1),point(j,k+1,-1),color);
            b.quad(point(j,k,1),point(j,k+1,1),point(j+1,k+1,1),point(j+1,k,1),k==9?jade:oak);
        }
        b.quad(point(j,0,-1),point(j,0,1),point(j+1,0,1),point(j+1,0,-1),oak);
        b.quad(point(j,bandsOfWood,-1),point(j+1,bandsOfWood,-1),point(j+1,bandsOfWood,1),point(j,bandsOfWood,1),
            cut?heart.tint(.83f+.14f*sinf(j*9.1f)):jade);
    }
    for(int k=0;k<bandsOfWood;k++){
        auto edge=[&](int j,int side,float t){
            V a=point(j,k,-1),c=point(j,k,1);
            V p=mix(a,c,t);
            return p+radial(spoke(i,j,k)+pi*.5f)*sinf(pi*t)*(.0038f*sinf(k*3.3f+side*.2f));
        };
        for(int side:{0,1}){
            int j=side*slices;
            for(int stripe=0;stripe<3;stripe++){
                float a=stripe/3.f,c=(stripe+1)/3.f;
                auto seg=[&](int row,float u){
                    if(row==k)return edge(j,side,u);
                    V p=mix(point(j,row,-1),point(j,row,1),u);
                    return p+radial(spoke(i,j,row)+pi*.5f)*sinf(pi*u)*(.0038f*sinf(row*3.3f+side*.2f));
                };
                Mat fiber=(stripe?heart:oak).tint(.89f+.135f*cosf(3.14f*k+stripe*.94f));
                if(side)b.quad(seg(k,a),seg(k,c),seg(k+1,c),seg(k+1,a),fiber);
                else b.quad(seg(k,a),seg(k+1,a),seg(k+1,c),seg(k,c),fiber);
            }
        }
    }
    // Raised enamel scale and a little brass seed inlaid in each leaf.
    auto relief=[&](float a,float along,float depth){
        return radial(angle(i)+a)*along-Y*depth-origin(i);
    };
    for(int j=-2;j<=2;j++){
        if(cut&&abs(j)<2)continue;
        V start=relief(.141f*j,.050f,.0217f);
        V end=relief(.141f*j,j==0?.062f:.0565f,.0227f);
        b.rod(start,end,j==0?.0015f:.00094f,gold,5,-1,true);
    }
    if(!cut){
        V knob=relief(0,.074f,.0241f);
        b.ring(knob,-Y,.0074f,.00147f,gold,15,5);
        b.ball(knob-Y*.0006f,v(.0064f,.0025f,.0064f),cream,12,6);
        // Inlaid nib and a short curving flourish lead from each detent
        // to the little bird. A scar removes the flourish with the paint.
        for(int k=0;k<6;++k){
            float at=(k-3)*.099f,after=at+.099f;
            auto p=[&](float a,float d){
                return relief(a,.1014f+d-.0038f*sinf(a*5.3f)*sinf(a*5.3f),.02438f);
            };
            b.quad(p(at,0),p(after,0),p(after,.00233f),p(at,.00233f),cream);
        }
        for(float side:{-1.f,1.f}){
            V a=relief(side*.241f,.067f,.0226f),c=relief(side*.167f,.082f,.0242f);
            b.rod(a,c,.00113f,cream,5,.00258f);
            b.rod(c,relief(side*.024f,.096f,.0243f),.00258f,cream,5,.00083f);
        }
    }else{
        for(int j:{4,7,10,11}){
            V a=point(j,bandsOfWood,-1);
            b.tri(a,a+radial(spoke(i,j,bandsOfWood))*(.004f+.007f*(j%3))+Y*.011f,
                a+Y*.016f+X*.001f,heart);
        }
    }
}
}
void Scene::dialArt(){
    using namespace dial;
    Mat bronze=brass(0xb17135),bright=brass(0xfbc667),leaf=lacquer(0x206457,.282f);
    Mat ebon=wood(0x583322,.22f),ink=tire(0x37251f),cream=paint(0xf0dfa0,.21f);
    sun.stand=model([&]{
        block(v(0,.056,-.114f),v(.139,.076,.014),ebon,.005f);
        block(v(0,.053,-.106f),v(.083,.048,.0065f),bronze,.0012f);
        beam(v(0,.057f,-.104f),v(0,.051f,.019f),.028f,.017f,bronze,.002f);
        rod(Y*.018f,Y*.061f,.016f,ebon,17,-1,true);
        for(float s:{-1.f,1.f}){
            rod(v(s*.033,.048,-.101),v(s*.033,.048,-.098),.005f,bright,10,-1,true);
            line({v(.008f*s,.042,-.067f),v(.029f*s,.04f,-.037f),v(.011f*s,.042f,.006f)},.0026f,bronze,6);
        }
    });
    for(int i=0;i<petals;i++){
        sun.solid[i]=model([&]{makePetal(*this,i,false);});
        sun.lace[i]=model([&]{makePetal(*this,i,true);});
        sun.chip[i]=model([&]{
            Mat core(0xe2b973,SplitFibre,.19f,.68f);
            for(int j=3;j<=11;j++){
                auto rim=[&](int u,bool inner,int s){
                    return chipEdge(i,u,bandsOfWood,s,inner)-origin(i);
                };
                V a=rim(j,false,-1),b=rim(j+1,false,-1),c=rim(j+1,true,-1),d=rim(j,true,-1);
                quad(a,d,c,b,lacquer(0xd65723,.37f));
                quad(rim(j,true,1),rim(j,false,1),rim(j+1,false,1),rim(j+1,true,1),ebon);
                quad(a,b,rim(j+1,false,1),rim(j,false,1),leaf);
                quad(d,rim(j,true,1),rim(j+1,true,1),c,core);
            }
        });
        auto& hull=sun.hull[i];
        int cursor=0;
        for(int sign:{-1,1}){
            for(int j:{0,7,14})hull[cursor++]=chipEdge(i,j,10,sign,false)-origin(i);
            for(int j:{1,13})hull[cursor++]=chipEdge(i,j,1,sign,false)-origin(i);
        }
    }
    // The central spindle is a removable bird whistle. Its beak, drilled
    // stop and neck ring also read in profile after it falls onto the floor.
    sun.whistle=model([&]{
        rod(Y*.019f,-Y*.025f,.0324f,bronze,24,.033f,true);
        ring(-Y*.025f,-Y,.0296f,.0027f,bright,27,6);
        rod(-Y*.025f,-Y*.03f,.0256f,leaf,22,-1,true);
        ball(v(-.002,-.033,.0),v(.0175,.011,.012),bright,20,10);
        ball(v(.009,-.034,.011),.0092f,cream,16,8);
        for(int k:{-1,1})ball(v(.012,-.034+.0079f*k,.012f),.00196f,ink,8,5);
        rod(v(.015,-.034,.009),v(.026,-.031,.007),.0042f,bronze,7,.0002f,true);
        rod(v(-.011,-.035,-.006),v(-.025,-.034,.009),.0057f,bright,10,.0036f,true);
        ring(v(-.004,-.043,-.002),-Y,.0048f,.0011f,bronze,12,5);
        rod(v(-.004,-.043,-.002),v(-.004,-.044,-.002),.0038f,ink,12,-1,true);
    });
    for(int k=0;k<10;k++)sun.hull[hub][k]=radial(k*pi*.4f)*.031f+Y*(k<5?-.03f:.018f);
}
}
