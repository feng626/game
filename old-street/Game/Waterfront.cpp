#include "World.hpp"
namespace alley {
void Scene::lowerStreet(){
    Mat iron=steel(0x594a39,.52),curb=stone(0xc2ae8b),old=paint(0x397065,.75f),
        pale=wood(0xcc9561,.58f),red=lacquer(0x982e1e,.47f),cream=lacquer(0xe1c997,.49f);
    int a=mark();
    // The stone balustrade runs all the way across the overlook. The bus travels below it.
    part([&]{
        V end=road(0,16.92);
        for(int j:{0,1}){
            block(end+Z*(.206f+j*.228f),v(1.78,.079,.077),curb,.0072);
        }
        for(int i=-3;i<=3;i++){
            block(end+v(i*.232,0,.317),v(.052,.064,.192),curb,.006);
        }
        block(end+v(0,-.049,.346),v(.483,.027,.215),iron,.009);
        block(end+v(0,-.064,.346),v(.468,.01,.20),cream,.004);
        letteringPanel(end+v(0,-.0694,.346),X*.421f,Z*.159f,RoadName,0xf2d589);
        for(int s:{-1,1}){
            at(trans(end+v(.211*s,-.071,.349))*rx(pi/2),[&]{bolts(O,.011,iron);});
        }
        for(int i=-2;i<=2;i++)block(road(i*.34,16.91,.041),v(.33,.13,.093),curb,.004);
    });
    gateID=link(K::Fence,road(0,16.92),v(1.78,.118,.58),a);
    a=mark();
    part([&]{
        // Bus flag and a route board set just behind the rail
        V mark=road(2.74,19.34);
        cyl(mark+Z*.076,.111,.149,iron,14);
        rod(mark,mark+Z*2.83,.038,iron,12);
        at(trans(mark+Z*2.624)*rx(pi/2),[&]{
            cyl(O,.372,.061,red,35,.015);
            cyl(Z*.031,.323,.023,cream,35);
            cyl(Z*.045,.298,.024,red,33);
            shell(v(0,.031,.061),v(.336,.262,.024),.055,.009,cream);
            shell(v(0,.058,.075),v(.273,.125,.011),.02,.005,old);
            for(float side:{-1.f,1.f}){
                cyl(v(side*.108,-.059,.08),.027,.011,old,12);
                block(v(side*.108,-.116,.066),v(.055,.072,.029),cream,.009);
            }
        });
        block(mark+v(0,-.027,1.844),v(.764,.057,.591),iron,.014);
        block(mark+v(0,-.057,1.844),v(.733,.011,.553),cream,.004);
        letteringPanel(mark+v(0,-.064,1.98),X*.686,Z*.224,StopName,0x24594e);
        // A shop-cut 07 like the stencil on the shuttle, below the station name.
        const Mat enamel(0x17433d,Glaze,.36f,.53f),ink(0xffefb7,Glaze,.39f,.52f);
        const Mat collar(0x455047,WornSteel,.51f,.69f,.29f),brassNut=steel(0xc09254,.57f);
        block(mark+v(-.214f,-.0635f,1.718f),v(.256f,.0034f,.22f),red);
        const V face=mark-Y*.065f-Y*.002f; // height of the original raised marks
        auto stamp=[&](float u,float h){
            return face+v(-.214f+.151f*u,0,1.718f+.158f*h);
        };
        V rim[]={stamp(-.72f,-.33f),stamp(-.56f,-.5f),stamp(-.23f,-.5f),stamp(-.07f,-.33f),
                 stamp(-.07f,.33f),stamp(-.23f,.5f),stamp(-.56f,.5f),stamp(-.72f,.33f)};
        V hole[]={stamp(-.53f,-.25f),stamp(-.47f,-.32f),stamp(-.32f,-.32f),stamp(-.26f,-.25f),
                  stamp(-.26f,.25f),stamp(-.32f,.32f),stamp(-.47f,.32f),stamp(-.53f,.25f)};
        for(int i=0;i<8;i++){
            int j=(i+1)%8;
            quad(rim[i],rim[j],hole[j],hole[i],ink,-Y);
        }
        quad(stamp(.06f,.32f),stamp(.72f,.32f),stamp(.72f,.5f),stamp(.06f,.5f),ink,-Y);
        quad(stamp(.13f,-.5f),stamp(.35f,-.5f),stamp(.72f,.32f),stamp(.51f,.32f),ink,-Y);

        // The coach pauses on each side of the road, with a turn at either end.
        // Paint the two directions separately. This side gets a red eyelet.
        auto map=[&](float x,float z){return mark+v(.148f+x,-.064f,1.718f+z);};
        for(float s:{-1.f,1.f}){
            V c=map(s*.117f,0);
            auto edge=[&](int i){float a=pi*(i/6.f-.5f);return s*(X*cosf(a)+Z*sinf(a));};
            for(int i=0;i<6;i++){
                V a=edge(i),d=edge(i+1);
                quad(c+a*.063f,c+d*.063f,c+d*.043f,c+a*.043f,enamel,-Y);
            }
            auto p=[&](float x,float z){return map(s*x,s*(.053f+z));};
            for(auto span:{uv(-.117f,-.094f),uv(.029f,.117f)})
                quad(p(span.x,-.010f),p(span.y,-.010f),p(span.y,.010f),p(span.x,.010f),enamel,-Y);
            tri(p(-.094f,.029f),p(-.094f,-.029f),p(-.044f,0),enamel,-Y);
            V stop=mark+v(.148f,-.0653f,1.718f+s*.053f);
            if(s<0)stop.y=face.y;
            auto ray=[&](int i){float a=(i%10)*tau/10;return X*cosf(a)+Z*sinf(a);};
            for(int i=0;i<10;i++){
                V a=ray(i),d=ray(i+1),u=stop+a*.015f,w=stop+d*.015f;
                V l=stop+a*(s<0?.040f:.032f),h=stop+d*(s<0?.040f:.032f);
                quad(l,h,w,u,s<0?red:enamel,-Y);
                if(s<0){
                    V seat=Y*.006f;
                    quad(l,l+seat,h+seat,h,red);
                    quad(u,w,w+seat,u+seat,red);
                    quad(l+seat,u+seat,w+seat,h+seat,red,Y);
                }
            }
        }

        // Two folded straps across the back terminate in cast, banded sockets.
        for(float end:{-1.f,1.f}){
            V tie=mark+Z*(1.844f+end*.243f);
            block(tie+Y*.0025f,v(.486f,.008f,.046f),collar);
            for(float x:{-.202f,.202f})
                block(tie+v(x,.010f,0),v(.031f,.012f,.030f),brassNut);
            V neck=tie+Z*(end*.044f)-Y*.0175f;
            block(neck,v(.135f,.049f,.112f),collar,.008f);
            block(neck+Z*(end*.031f),v(.144f,.051f,.020f),brassNut);
        }
    });
    link(K::Sign,road(2.74,19.34),v(.36,.27,2.98),a);
    a=mark();
    part([&]{
        // Faded shop lintel, power lines, gutters and an enamel street plate
        block(v(0,.229,2.949),v(3.61,.092,.552),pale,.015);
        block(v(0,.287,2.949),v(3.52,.061,.501),old,.012);
        letteringPanel(v(0,.32,2.949),-X*2.79,Z*.433,ShopLogo,0x235044);
        for(float s:{-1.f,1.f}){
            block(v(s*2.51,.229,1.5),v(.227,.225,3.13),wood(0x755132).rotUV(),.007);
            rod(v(s*2.402,.251,.27),v(s*2.402,.251,3.17),.038,iron,10);
            for(float h:{.51f,1.61f,2.71f})rod(v(s*2.402,.251,h),v(s*2.402,.251,h+.06),.046,cream);
        }
        at(trans(v(0,.369,3.383))*rx(-.236),[&]{
            block(O,v(6.41,1.018,.122),wood(0x734529,.64f),.006);
            for(int i=-19;i<=19;i++)
                rod(v(.162*i,-.48,.05),v(.162*i,.546,.05),.074,Mat(0x635343,Roof,1.29),9,.081,true);
        });
        block(v(-2.994,.224,1.66),v(.737,.073,.37),cream,.017);
        letteringPanel(v(-2.994,.263,1.66),-X*.711,Z*.341,RoadName,0x22577c);
    });
    link(K::Workshop,O,O,a,-1,shopID);
}
}
