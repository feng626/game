#include "Models.hpp"
#include "FinishArt.hpp"
namespace alley {
namespace{
// The full edge byte reserves the salt-water finish for these pier
// stones, piles and the steelwork over the channel. No extra geometry.
const Mat red=Mat(0xb33722,WornSteel,2.34,.56,.32).edge(1),iron=steel(0x514940,.61),cream=Mat(0xf4e3bc,Plaster,3.04),
 chrome=steel(0xc9c3b2,.43),copper=brass(0xb98548),glass=window(0x2a4550),casing=paint(0xd4ad3a,2.13),
 rock=stone(0xa09277,3.11f).edge(1),beamWood=wood(0x775139,1.98f).edge(1),painted=paint(0x365c61,2.18f);
}
void Models::buildFleet(){
    auto pair=[&](K k,auto fn){
        objectID[int(k)]=model([&]{fn(true);});
        distantID[int(k)]=model([&]{fn(false);});
    };
    pair(K::Arch,[&](bool detail){
        const Mat deck=Mat(0x777570,Tarmac,6.55f,.97);
        float level=10.75f;
        // Opal caps on the bridge circuit. The covered lights stay attached
        // to the actual truss, including when it becomes the moving rig.
        const Mat opal=Mat(0xffd894,Chalk,1,171.f/255.f).edge(1);
        const Mat band=Mat(0xe5924e,Chalk,1,172.f/255.f).edge(1);
        block(v(0,0,level-.52),v(10.89,120,1.108),rock);
        block(v(0,0,level+.03),v(10.35,120,.184),deck);
        auto knot=[&](int side,float t,float lift){
            return v(side*5.191f,(t-.5f)*112.f,level+lift+(1.f-(2*t-1)*(2*t-1))*19.51f);
        };
        for(int side:{-1,1}){
            for(int j=0;j<28;j++){
                float a=j/28.f,b=(j+1)/28.f;
                V q=knot(side,a,0),u=knot(side,b,0);
                V c=q+Z*2.09f,d=u+Z*2.09f;
                beam(q,u,.559,.529,red,0,X);
                beam(c,d,.722,.688,red,.046f*detail,X);
                V edge=X*(side*.375f)+Z*.144f;
                beam(c+edge,d+edge,.085f,.093f,band,0,X);
                if(detail){
                    V n=X*side;
                    for(int i=0;i<3;++i){
                        V socket=mix(c,d,(i+.5f)/3.f)+edge;
                        rod(socket-n*.061f,socket+n*.134f,.151f,iron,7,.119f);
                        ball(socket+n*.161f,v(.108f,.141f,.141f),opal,7,4);
                    }
                    if(j%2==0){
                        V foot=q+n*.366f;
                        rod(foot-X*(.052f*side),foot+X*(.112f*side),.216f,copper,8,.172f);
                        ball(foot+n*.127f,v(.115f,.176f,.176f),opal,8,4);
                    }
                }
                beam(j%2?q:c,j%2?d:u,.214,.236,red,0,X);
                beam(c,q,.227,.195,red,0,X);
                if(j>0)rod(q,v(q.x,q.y,level+.413),.082,iron,6);
                if(j%2==0&&j>=4&&j<=24&&side==1){
                    beam(c,knot(-1,a,2.09f),.349,.371,red);
                    if(detail)beam(c,knot(-1,b,2.09f),.211,.23,red);
                }
                if(detail){
                    for(int n:{0,1})rod(q+X*.224*side+Z*n*2.09f,q+X*.352*side+Z*n*2.09f,.249,red,8,-1,true);
                    for(int n=0;n<3;n++)block(v(q.x-.29*side,q.y+n*1.333,level+.625),v(.137,.126,1.11),cream);
                }
            }
            for(int j=0;j<30;j++){
                float y=-57.88f+4*j;
                block(v(4.99*side,y,level-.291),v(.513,4.05,.92),red);
                block(v(4.89*side,y,level+1.18),v(.147,4.08,.151),red);
                if(detail)block(v(5.456f*side,y,level-.703f),v(.062f,3.89f,.093f),band);
                if(detail&&j%3==0){
                    rod(v(4.67*side,y,level),v(4.67*side,y,level+3.68),.094,iron,8);
                    rod(v(4.67*side,y,level+3.68),v(3.71*side,y,level+4.03),.083,iron,7);
                    ball(v(3.572*side,y,level+4.04),v(.441,.196,.173),cream.edge(1),8,5);
                    lantern(v(4.571*side,y,level+2.833),1.364,false);
                }
            }
            block(v(0,54.51*side,3.982),v(12.8,4.23,11.995),rock,.08*detail);
            block(v(0,54.51*side,7.314),v(13.427,5.818,.763),cream,.06*detail);
            block(v(0,54.51*side,.729),v(14.316,6.069,1.699),rock,.11*detail);
            for(int k:{-1,1}){
                V c=v(k*5.243,54.51*side,level+2.95);
                block(c,v(1.713,1.99,6.229),cream,.039*detail);
                block(c+Z*2.97,v(2.14,2.537,.481),red);
                ball(c+Z*3.78,.716,copper,detail?16:7,detail?9:4);
            }
            // Approach viaducts remain part of the same consumable bridge.
            float start=side*59.9f,end=side<0?-103.54f:91.f;
            V a=v(0,start,level-.642f),b=v(0,end,side<0?8.02f:4.08f);
            beam(a,b,1.108,10.89,rock,0,X);
            for(int k:{-1,1})beam(a+X*5.12f*k+Z*.886f,b+X*5.12f*k+Z*.886f,.687,.241,red,0,X);
            for(int m=1;m<=3;m++){
                V c=mix(a,b,m*.281f);
                block(c-Z*6.55,v(7.88,2.08,12.91),rock);
            }
        }
        for(int j=-14;j<=14;j++)block(v(0,j*4.07,level+.142),v(.169,1.73,.037),cream);
        if(detail){
            for(int j=0;j<6;j++){
                V a=v(j%2?2.09:-2.09,-43.5+17.69*j,level+.166);
                lorry(a,1.77,3.72,1.63,(j%3==0)?0xb1372f:(j%3==1)?0xf7d6a1:0x517a69,false,0);
            }
            for(int j:{-1,1}){
                block(v(5.848*j,0,level+20.5),v(.259,7.31,2.691),red);
                letteringPanel(v(5.984*j,0,level+20.6),Y*6.641f*j,Z*2.357f,Bridge,0x902716);
            }
        }
    });
    Rig& arch=rig[int(Body::Arch)];
    arch.length=132;arch.height=.279;arch.base=objectID[int(K::Arch)];arch.farID=distantID[int(K::Arch)];
    archWagon=model([&]{
        block(Z*3.127,v(15.021,110,5.87),red,.81);
        block(Z*5.938,v(15.27,110,.54),copper,.146);
        for(int i=-3;i<=3;i++){
            block(v(0,i*13.16f,7.86),v(15.64,8.764,2.991),cream,.21);
            for(int j=-2;j<=2;j++)
                finishart::field(*this,v(0,i*13.16f+1.5f*j,7.834),v(15.93,1.27,2.274),
                                 glass.edge(1),16+i*3+j,false,.067f,true);
        }
        jaw(v(0,55.13,4.467),13.811,3.61,8,false);
    });
    pair(K::Dock,[&](bool detail){
        for(int j=0;j<10;j++)block(v(0,j*1.036-4.671,.434),v(7.421,1.02,.241),
                                   beamWood.tint(.76+.028*j).pan(.163f*j,.231f*j));
        for(int s:{-1,1}){
            block(v(2.891*s,0,.131),v(.398,10.627,.394),beamWood);
            for(int j=-2;j<=2;j++){
                V p=v(3.391*s,2.44*j,.32);
                cyl(p,.22,1.975,beamWood,detail?12:6);
                if(detail){
                    ring(p+Z*.687,Z,.221,.053,iron,12,6);
                    ring(p+X*.223*s,X,.492,.158,tire(),17,6);
                }
            }
        }
        for(int s:{-1,1})for(int j:{-1,1})block(v(2.776*s,-1.99+1.948*j,2.033),v(.181,.176,3),painted);
        roof(v(0,-1.98,3.563),7.19,5.133,.943,0x5a5a4e,detail);
        for(int s:{-1,1}){
            block(v(0,-1.969+s*2,3.146),v(4.931,.24,.777),painted);
            if(detail)letteringPanel(v(0,-1.969+s*2.127,3.146),X*-4.021f*s,Z*.691f,Wharf,0x2c5e51);
        }
    });
    pair(K::Lighthouse,[&](bool detail){
        int n=detail?24:12;
        for(int j=0;j<5;j++)
            rod(Z*(j*2.473f),Z*((j+1)*2.473f),2.69f-j*.233f,j%2?red:cream,n,2.69f-(j+1)*.233f,true);
        cyl(Z*12.44,2.097,.562,rock,n);
        cyl(Z*13.744,1.241,2.474,glass,n);
        cyl(Z*13.789,1.264,.953,Mat(0xffca63,Lamp),n);
        rod(Z*14.93,Z*16.063,1.886,red,n,.137,true);
        if(detail){
            for(int i=0;i<12;i++){
                V q=heading(i*tau/12);
                rod(q*1.28+Z*12.58f,q*1.28+Z*14.98f,.083,iron,7);
                rod(q*1.959+Z*12.62f,q*1.959+Z*13.52f,.049,iron,6);
            }
            ring(Z*13.49,Z,1.971,.075,iron,26,6);
            for(int i=0;i<4;i++)finishart::field(*this,v(0,-2.469+.204*i,1.986+2.47*i),
                                   v(.671,.338,1.066),glass.edge(1),i,false,.091f);
        }
        rod(Z*15.93,Z*17.56,.069,copper,7);
    });
    pair(K::Crane,[&](bool detail){
        Mat paint=Mat(0xca8628,WornSteel,3.841,.56,.28).edge(1);
        for(int d:{-1,1})for(int e:{-1,1}){
            V a=v(3.54*d,2.91*e,.298),b=v(1.74*d,1.58*e,6.728);
            beam(a,b,.742,.69,paint);
            block(a,v(1.033,1.809,.647),iron,.047*detail);
        }
        block(Z*6.59,v(5.171,4.864,1.411),paint);
        cyl(Z*7.56,1.981,.87,iron,detail?22:8);
        block(v(0,-1.91,9.13),v(4.716,5.31,2.711),casing);
        block(v(-1.337,1.81,9.344),v(1.883,2.502,2.847),casing);
        block(v(-1.337,1.817,9.744),v(1.943,2.588,1.416),glass);
        V a=v(0,1.587,8.391),d=v(0,12.661,17.856);
        for(int side:{-1,1}){
            V T=X*side*.768f;
            beam(a+T,d+T,.331,.331,paint);
            beam(a+T+Z*1.64,d+T+Z*1.302,.307,.307,paint);
            beam(v(1.34*side,-2.49,10),v(1.21*side,-.75,17.15),.271,.293,paint);
            rod(v(1.21*side,-.75,17.15),d+T,.053,iron,6);
            rod(v(1.21*side,-.75,17.15),v(1.34*side,-4.81,8.99),.053,iron,6);
            for(int j=0;j<10;j++){
                V q=mix(a,d,.1*j)+T,w=mix(a,d,.1*(j+1))+T;
                beam(q+Z*(j%2?1.46:0),w+Z*(j%2?0:1.46),.187,.167,paint);
                if(detail)beam(q,q-2.f*T,.181,.163,paint);
            }
            rod(d+T,d+T-Z*11.514f,.043,iron,6);
        }
        block(d-Z*11.899f,v(3.31,2.513,2.026),red,.073*detail);
        if(detail)for(int j=-3;j<=3;j++)block(d+v(.46*j,0,-11.867),v(.088,2.582,1.93),red.tint(.83));
    });
    pair(K::Buoy,[&](bool detail){
        cyl(Z*.21,.719,.557,red,detail?15:8);
        cyl(Z*.538,.492,.341,cream,detail?12:6);
        rod(Z*.647,Z*2.288,.337,red,9,.093,true);
        ball(Z*2.357,.166,Mat(0xff8315,Lamp),detail?12:7,5);
        ring(Z*1.243,Z,.277,.081,cream,10,5);
    });
    watercraft();
}
}

