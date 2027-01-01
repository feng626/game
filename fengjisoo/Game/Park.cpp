#include "Craft.hpp"
namespace alley {
void Craft::dialWheel(){
    Mat mint=Mat(0x68e3ce,Lamp);
    int count=14;
    for(int d:{-1,1}){
        float x=d*.167f;
        loop(X*x,X,1.f,.024,red,56);
        loop(X*x,X,.86f,.013,ivory,56);
        loop(X*x,X,.334,.015,red,36);
        for(int j=0;j<count;j++){
            float a=j*tau/count;
            V c=v(x,sinf(a),cosf(a)),h=v(x,sinf(a+pi/count),cosf(a+pi/count));
            V inner=v(x,sinf(a)*.335,cosf(a)*.335);
            tube(X*x,c,.015,ivory,-1,6);
            if(!detail)continue;
            tube(inner,h,.008,gold,-1,5);
            tube(h,mix(X*x,c,.872),.013,j%2?red:ivory,-1,5);
            tube(c,mix(X*x,h,.88),.013,j%2?yellow:red,-1,5);
            marble(c,.039,j%2?sun:mint);
            marble(h,.029,j%2?mint:sun);
            marble(inner,.029,sun);
        }
    }
    for(int j=0;j<count;j++){
        float a=j*tau/count;
        V c=v(0,sinf(a),cosf(a));
        tube(c-X*.261,c+X*.261,.021,red);
        if(!detail)soft(c-Z*.129,v(.232,.121,.144),j%2?aqua:red,.04);
    }
    disc(O,X,.155,.72,blue);
    for(int d:{-1,1}){
        disc(X*d*.338,X,.213,.045,red);
        disc(X*d*.378,X,.143,.047,yellow);
        disc(X*d*.409,X,.087,.047,sun);
    }
}
void Craft::pony(){
    // Each mount is its own draw so that it can rise and fall independently.
    Mat mane=paint(0xaa4a25,.31),seat=paint(0xc9322b,.42);
    ball(O,v(.49,.201,.251),ivory);
    at(v(.307,0,.221),ry(.372),[&]{ball(O,v(.17,.163,.384),ivory);});
    ball(v(.438,0,.483),v(.236,.174,.198),ivory);
    ball(v(.602,0,.433),v(.151,.148,.135),ivory);
    for(int j=0;j<5;j++)marble(v(.13+j*.058,0,.327+j*.082),.095,mane);
    for(int d:{-1,1}){
        marble(v(.492,.15*d,.524),.035,ink);
        marble(v(.69,.094*d,.453),.026,ink);
        tube(v(.324,.09*d,.598),v(.357,.141*d,.788),.079,ivory,.012);
        for(int k:{-1,1}){
            V joint=v(.234*k,.112*d,-.064);
            V knee=v(.466*k,.148*d,-.237+.077*d*k),hoof=knee+v(-.108,0,-.225);
            tube(joint,knee,.116,ivory,.075);
            tube(knee,hoof,.067,ivory,.049);
            disc(hoof,Z,.081,.091,ink);
        }
        box(v(-.042,.191*d,.033),v(.304,.053,.292),seat,.017);
        disc(v(-.067,.23*d,.023),Y,.086,.04,gold);
    }
    at(v(-.529,0,-.087),ry(.71f),[&]{ball(O,v(.094,.117,.371),mane);});
    soft(v(-.041,0,.193),v(.422,.46,.187),seat,.061,.031);
    loop(v(.614,0,.445),X,.134,.025,seat);
}
void Craft::rides(){
    switch(b){
        case Body::Cable:{
            soft(Z*.379,v(.894,.86,.563),red,.186,.074);
            soft(Z*.493,v(.932,.881,.342),glass,.177,.033);
            soft(Z*.314,v(.944,.897,.046),ivory,.171,.013);
            soft(Z*.102,v(.827,.836,.079),ink,.129,.031);
            soft(Z*.682,v(.968,.946,.111),ivory,.182,.026);
            for(int d:{-1,1}){
                for(float y:{-.322f,-.126f,.134f,.323f})
                    box(v(.443*d,y,.497),v(.043,.023,.343),red,.009);
                for(float x:{-.318f,0.f,.318f})box(v(x,.437*d,.481),v(.033,.034,.326),red,.006);
                box(v(.432*d,0,.19),v(.039,.014,.198),ink);
                for(float y:{-.066f,.066f})box(v(.468*d,y,.267),v(.022,.047,.019),chrome);
                tube(v(.281*d,-.231,.697),v(.16*d,.013,.883),.023,ink);
                tube(v(.281*d,.231,.697),v(.16*d,.013,.883),.023,ink);
                box(v(.16*d,.013,.893),v(.087,.321,.069),chrome,.012);
                for(float y:{-.114f,.114f})disc(v(.16*d,y,.938),X,.059,.08,ink);
                disc(v(0,.437*d,.227),Y,.09,.044,gold);
                disc(v(0,.462*d,.227),Y,.069,.036,ivory);
            }
            tube(v(-.199,0,.883),v(.199,0,.883),.026,steel());
            headlamps(.293,.41,.227);break;
        }
        case Body::Ferris:{
            soft(Z*.036,v(.949,.758,.074),jade,.098,.012);
            soft(Z*.068,v(.976,.78,.034),red,.12,.01);
            for(int d:{-1,1}){
                for(int s:{-1,1}){
                    V foot=v(d*.377,s*.288,.087),joint=v(d*.173,0,.536);
                    tube(foot,joint,.027,ivory,.019);
                    disc(foot,Z,.067,.046,red);
                    tube(foot,v(d*.29,-s*.17,.258),.012,red);
                    for(int z=0;z<8;z++)marble(mix(foot,joint,.079+z*.113),.025,sun);
                }
                tube(v(d*.295,-.175,.258),v(d*.295,.175,.258),.018,ivory);
            }
            tube(v(-.277,0,.536),v(.277,0,.536),.048,gold);
            if(!detail)at(Z*.536,scale(v(.4,.407,.347)),[&]{dialWheel();});
            break;
        }
        case Body::Carousel:{
            for(int j=0;j<3;j++){
                float r=.514-.027*j;
                disc(Z*(.016+.048*j),Z,r,.048,j==1?ivory:jade,40);
                loop(Z*(.038+.048*j),Z,r,.014,gold,48);
            }
            disc(Z*.407,Z,.161,.563,red,22);
            for(int j=0;j<10;j++)at(O,rz(j*tau/10),[&]{
                soft(v(0,.151,.437),v(.09,.037,.387),ivory,.016,.01);
                box(v(0,.177,.4),v(.065,.014,.186),aqua,.006);
                marble(v(0,.176,.548),.027,sun);
            });
            if(!detail){
                canopy(Z*.728,18,.491,.211,red,ivory);
                for(int j=0;j<8;j++){
                    V p=heading(tau*j/8)*.337;
                    tube(p+Z*.139,p+Z*.726,.011,gold);
                    ball(p+Z*.34,v(.097,.069,.103),ivory,8);
                }
            }
            break;
        }
        default:break;
    }
}
}
