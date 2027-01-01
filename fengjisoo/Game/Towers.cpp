#include "Models.hpp"
namespace alley {
namespace {
const Mat lime=Mat(0xe2cba2,Plaster,2.91),stoneBase=stone(0xaf997d,2.18),rafters=wood(0x78452b,1.36),
 teal=paint(0x2d6256,1.58),vermilion=paint(0xa33620,1.77),gold=brass(0xd99644),
 tile=Mat(0x4e5854,Roof,1.97,.79),glass=window(0x194043),dark=steel(0x423d30,.51),face=Mat(0xf4dab0,Glaze);
}
void Models::buildLandmarks(){
    auto add=[&](K k,auto fn){
        objectID[int(k)]=model([&]{fn(true);});
        distantID[int(k)]=model([&]{fn(false);});
    };
    add(K::StoneLion,[&](bool detail){
        block(v(0,0,.231),v(1.332,1.52,.462),stoneBase,.046);
        block(v(0,0,.491),v(1.419,1.59,.151),stoneBase.tint(.89),.03);
        Mat stone=stoneBase.tint(.916);
        int n=detail?13:7,b=detail?8:4;
        ball(v(0,.213,1.144),v(.507,.62,.64),stone,n,b);
        ball(v(0,-.19,1.755),v(.573,.584,.507),stone,n,b);
        for(float s:{-1.f,1.f}){
            rod(v(.308*s,-.376,.641),v(.309*s,-.069,1.59),.166,stone,n,.193,true);
            ball(v(.318*s,-.488,.735),v(.201,.274,.191),stone,n,b);
            ball(v(.491*s,-.116,2.083),v(.168,.205,.201),stone,n,b);
            if(detail){
                ball(v(.206*s,-.711,1.935),v(.106,.059,.107),dark,9,6);
                ball(v(.184*s,-.739,1.726),v(.215,.193,.12),stone,9,6);
            }
        }
        if(detail)for(int j=0;j<12;j++)
            ball(v(.531*cosf(j*.524),-.278,1.92+.388*sinf(j*.524)),.147,stoneBase,11,6);
        ball(v(0,-.836,1.69),.087,dark,8,6);
        ball(v(-.087,-.625,.709),.189,gold,10,6);
    });
    add(K::Gate,[&](bool detail){
        for(float side:{-1.f,1.f}){
            for(float x:{3.66f,5.77f}){
                float span=x>4?4.14:5.57;
                V p=X*x*side;
                cyl(p+Z*.521,.473,1.069,stoneBase,9);
                rod(p+Z*.841,p+Z*span,.276,vermilion,detail?14:7,.243);
                for(int k=0;k<3;k++)cyl(p+Z*(1.11f+k*1.37f),.307,.108,gold,10);
            }
            block(v(4.688*side,0,3.849),v(2.87,.421,.659),teal);
            roof(v(4.71*side,0,4.24),3.383,2.127,.546,0x536057,detail);
        }
        block(v(0,0,4.726),v(8.221,.764,1.178),vermilion,.037*detail);
        for(int d:{-1,1}){
            block(v(0,.409*d,4.711),v(3.571,.193,1.121),teal,.015*detail);
            if(detail)letteringPanel(v(0,.513*d,4.711),X*(-d*2.957f),Z*.795,Wharf,0x29594e);
        }
        roof(v(0,0,5.45),9.347,2.615,.88,0x475752,detail);
        if(detail)for(int d:{-1,1})lantern(v(d*2.809,0,3.409),1.482,true);
    });
    add(K::Clock,[&](bool detail){
        // River customs clock, faced in limestone with oxidised copper staging.
        block(Z*.412,v(8.612,8.612,1.556),stoneBase,.052*detail);
        block(Z*3.02,v(7.541,7.541,5.419),Mat(0xb48766,Brick,2.85));
        block(Z*5.841,v(7.872,7.872,.481),lime);
        block(Z*9.74,v(5.951,5.951,7.471),lime);
        block(Z*13.42,v(6.511,6.511,.447),stoneBase);
        block(Z*15.91,v(6.017,6.017,5.093),Mat(0xd6b083,Brick,2.61));
        block(Z*18.42,v(6.716,6.716,.34),stoneBase);
        for(int j=0;j<4;j++)at(rz(pi*.5f*j),[&]{
            for(int d:{-1,1}){
                block(v(3.056*d,-3.734,3.233),v(.498,.488,4.859),lime);
                block(v(2.521*d,-2.991,9.763),v(.397,.393,7.244),stoneBase);
                block(v(2.619*d,-3.056,15.946),v(.371,.323,5.251),lime);
                if(detail)lantern(v(2.422*d,-3.971,4.059),1.43,true);
            }
            block(v(0,-3.792,2.829),v(3.92,.189,3.422),teal);
            block(v(0,-3.903,2.829),v(3.371,.136,3.109),dark);
            if(detail){
                for(int k=-3;k<=3;k++)block(v(.489*k,-3.986,2.831),v(.071,.08,3.063),gold);
                for(int k=0;k<5;k++)block(v(0,-3.998,1.559+k*.657),v(3.365,.071,.076),rafters);
            }
            for(int k=-1;k<=1;k++){
                block(v(1.348*k,-2.977,9.88),v(.931,.192,5.673),teal);
                block(v(1.348*k,-3.09,9.88),v(.717,.118,5.382),glass);
                if(detail)for(int h=0;h<9;h++)block(v(1.348*k,-3.168,7.358+h*.612),v(.79,.047,.071),teal);
            }
            at(trans(v(0,-3.136,15.929))*rx(pi/2),[&]{
                int n=detail?48:17;
                cyl(O,2.312,.438,dark,n);
                cyl(Z*.217,2.109,.137,gold,n);
                cyl(Z*.301,1.976,.081,face,n);
                if(detail){
                    ring(Z*.369,Z,1.953,.054,dark,42,6);
                    ring(Z*.366,Z,1.581,.017,gold,42,5);
                    for(int k=0;k<60;k++)at(rz(k*tau/60),[&]{
                        block(v(0,1.778,.364),v(k%5?.041:.145,k%5?.136:.317,.046),dark);
                    });
                }
                if(!detail){
                    rod(Z*.399,v(-.983,1.12,.399),.083,dark,5);
                    rod(Z*.401,v(.89,.61,.401),.118,dark,5);
                }
            });
        });
        // Both copper roofs have a soffit. Each cut through a hip has a closed rim.
        Mat copper=Mat(0x34786d,Enamel,1.48,.61,.31);
        auto hip=[&](float eavesZ,float eave,float ridgeZ,float ridge,bool lower){
            V corner[]={v(-1,-1),v(1,-1),v(1,1),v(-1,1)};
            V a[4],b[4];
            for(int i=0;i<4;i++){
                a[i]=corner[i]*eave+Z*eavesZ;
                b[i]=corner[i]*ridge+Z*ridgeZ;
            }
            quad(a[3],a[2],a[1],a[0],dark);
            quad(b[0],b[1],b[2],b[3],copper);
            for(int i=0;i<4;i++){
                int j=(i+1)%4;
                quad(a[i],a[j],b[j],b[i],copper);
                if(lower||detail){
                    float w=lower?.146f:.088f;
                    beam(a[i],b[i],w,w,gold);
                }
                if(lower&&detail)for(float t:{.3333f,.6667f})
                    beam(mix(a[i],a[j],t),mix(b[i],b[j],t),.066,.071,copper.tint(.64f));
            }
        };
        block(Z*18.556,v(7.211,7.211,.222),dark);
        block(Z*18.667,v(7.274,7.274,.109),gold);
        hip(18.671,3.568,20.105,1.014,true);
        block(Z*20.124,v(2.14,2.14,.136),dark);

        // Leave daylight on both sides of the suspended harbour bell.
        for(int x:{-1,1})for(int y:{-1,1})
            block(v(.904*x,.904*y,21.24),v(.132,.132,2.205),dark);
        block(Z*22.344,v(2.407,2.407,.158),dark);
        int n=detail?12:6;
        spin(O,{{0,20.799},{.114,20.82},{.092,21.083},{.57,21.025}},dark,n);
        if(detail)spin(O,{{.57,21.025},{.60,21.119},{.442,21.277},{.377,21.609},
            {.247,21.77},{.107,21.823},{.107,22.305},{0,22.305}},gold,n);
        else spin(O,{{.57,21.025},{.60,21.119},{.38,21.625},{.107,21.823},{.107,22.305},{0,22.305}},gold,n);
        hip(22.384,1.176,22.941,.187,false);
        spin(O,{{0,22.89},{.177,22.89},{.247,23.039},{.098,23.214},
            {.018,23.464},{0,23.464}},gold,detail?10:6);
    });
    Rig& clock=rig[int(Body::Clock)];
    clock.base=objectID[int(K::Clock)];clock.farID=distantID[int(K::Clock)];clock.length=15.98;clock.height=1.43;
    clock.extra=model([&]{
        beam(Z*.386,v(0,1.687,.386),.103,.079,dark,.014,X);
        beam(Z*.431,v(-.937,.671,.431),.174,.096,dark,.016,X);
        cyl(Z*.499,.17,.198,gold,16,.031);
    });
    add(K::Pavilion,[&](bool detail){
        // Octagonal hillside pavilion with swept eaves. Each storey tapers towards the finial.
        cyl(Z*.62,5.91,1.624,stoneBase,8);
        cyl(Z*1.507,6.51,.334,stoneBase,8);
        for(int f=0;f<3;f++){
            float R=5.14f-.457f*f,h=1.635+5.64*f;
            float span=.76534f*R;
            float reach=.924f*R;
            for(int j=0;j<8;j++)at(rz((j+.5f)*pi*.25f),[&]{
                block(v(0,-reach*.81,h+2.27),v(span*.831,.369,4.545),vermilion);
                block(v(0,-reach*.813-.195,h+2.37),v(span*.687,.219,2.737),glass);
                if(detail)for(int s=-2;s<=2;s++)block(v(span*.132*s,-reach*.82-.337,h+2.386),v(.083,.079,2.764),gold);
                rod(v(-.5*span,-reach,h),v(-.5*span,-reach,h+4.65),.212,vermilion,detail?14:7);
                block(v(0,-reach,h+.257),v(span+.614,2.01,.374),rafters);
                block(v(0,-reach-.583,h+1.227),v(span+.58,.145,.161),vermilion);
                if(detail)for(int k=-3;k<=3;k++)block(v(.158*span*k,-reach-.58,h+.858),v(.121,.119,.944),vermilion);
                block(v(0,-reach,h+4.24),v(span+.171,1.44,.664),teal);
                if(detail&&j%2==f%2)lantern(v(0,-reach-.596,h+3.31),1.34,true);
                auto eave=[&](float u,float t){
                    float r=reach+1.66f;
                    float rise=f==2?4.721f:2.66f;
                    float height=h+4.44f+.538f*powf(fabsf(u),3.f)*(1-t)+rise*t*t;
                    return v(.41421*r*u*(1-t),-r*(1-t),height);
                };
                int n=detail?8:3,m=detail?5:2;
                for(int i=0;i<n;i++){
                    float u=2.f*i/n-1.f,w=2.f*(i+1)/n-1.f;
                    for(int k=0;k<m;k++){
                        float t=float(k)/m,q=float(k+1)/m;
                        quad(eave(u,t),eave(w,t),eave(w,q),eave(u,q),tile,Z);
                        if(detail||i==0)rod(eave(u,t),eave(u,q),i==0?.124:.061,i==0?gold:tile,6);
                    }
                    rod(eave(u,0),eave(w,0),.118,teal,7);
                }
            });
        }
        spin(Z*21.741,{{.832,0},{.419,.443},{.439,.773},{.336,.898},{.27,1.073},{.001,1.691}},gold,12);
        ball(Z*22.267,.568,gold,13,9);
    });
    Rig& pagoda=rig[int(Body::Pavilion)];
    pagoda.base=objectID[int(K::Pavilion)];pagoda.farID=distantID[int(K::Pavilion)];pagoda.length=17.39f;pagoda.height=1.37;
    gear=model([&]{
        shell(v(0,0,.433),v(8.88,9.81,1.234),.551,.177,dark);
        shell(v(0,0,.866),v(9.457,10.43,.617),.461,.197,vermilion);
        shell(v(0,0,1.19),v(9.547,10.433,.168),.469,.081,gold);
        jaw(v(0,4.809,1.172),7.737,1.28,9,false,.51);
        block(v(0,-5.223,1.274),v(3.558,.161,1.476),vermilion,.065);
        streak(v(0,-5.308,1.234),X*3.04f,Z*2.33f,Mat(0xffdc76,BoltPaint));
    });
    shutterMouth=model([&]{
        block(v(0,4.436,3.658),v(8.61,1.861,.624),teal,.141);
        jaw(v(0,4.911,3.576),7.74,1.136,8,true,.508);
    });
}
}

