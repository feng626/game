#include "World.hpp"

namespace alley::venture {
namespace {
const Mat oldOak(0x764528,Timber,1.16f,.64f),pine(0xc28c50,Timber,.88f,.66f),
    fine(0xdaa161,Timber,.64f,.65f),chalk(0xffedbd,Chalk,.47f,.72f),
    chalkBlue(0x29484f,Chalk,.31f,.69f),sienna(0x965234,Brick,2.31f,.69f),
    honey(0xf2aa39,BoltPaint,.71f,.41f,.25f),enamel(0xb93f2f,Enamel,.66f,.43f,.13f),
    cream(0xfce8bb,Enamel,.43f,.33f,.1f),olive(0x416753,BoltPaint,1.44f,.46f,.24f),
    brass(0xd09145,BrightMetal,.74f,.34f,.67f),bronze(0x7f5834,WornSteel,.71f,.43f,.56f),
    zinc(0x577273,WornSteel,1.21f,.48f,.56f),steelblue(0x36555c,WornSteel,.7f,.47f,.39f),
    copper(0x9c5438,WornSteel,.85f,.47f,.44f),iron(0x323e3e,WornSteel,1.21f,.47f,.58f),
    bark(0x765339,Bark,.77f,.71f),roofing(0x824733,Roof,2.71f,.78f),
    window(0x53999b,Glass,1.2f,.24f,.28f),green(0x659348,Leaf,.81f,.66f),
    drape(0xffdda2,Weave,.93f,.54f),night(0xffc257,Lamp),line(0xf8efd9,Chalk,.44f,.67f);
#include "VentureGarden.inc"
constexpr int walls[]={0xe5c8a1,0xefd196,0x81bfb6,0xd6b888,0x9d7061,0xd5a475,0xc6af8c,0xf3c46e,0x547878,0x448088};
constexpr int colours[]={0x347467,0xb3432b,0xd24a31,0x2e7168,0x346670,0xf0a538,0x29585b,0xb35d35,0x408583,0x436d72};
constexpr int awnings[]={0xbd4031,0x418458,0x305c76,0xbf543c,0xc48038,0x7c3729,0xa74f33,0x62874d,0xc17944,0xd68756};
constexpr int floorTone[]={0xc59463,0xe7cc9d,0xd6974d,0xba6b45,0x9a8976,0xb69974,0xbcaa91,0xd1a15b,0x648989,0xc5b181};
struct BuilderBay {
    Scene& m;
    int n;
    Mat paint,wall,canvas;
    Random r;
    BuilderBay(Scene& scene,int group):m(scene),n(group),paint(colours[n],BoltPaint,.74f,.43f,.21f),
        wall(walls[n],(n==Foundry||n==Trains)?Brick:Plaster,2.27f,.73f),
        canvas(awnings[n],Weave,1.22f,.59f),r{34291u+1763u*unsigned(n)}{}
    // A polished brass stripe is the only continuous tram line. It
    // passes below the shutter, all the way from the kitchen to the reef.
    void floor(){
        int c=floorTone[n];
        auto material=n==Kitchen||n==Toys?Boards:
            n==Grocer?Plaster:n==School?Grit:n==Reef||n==Farm?Grit:n==Drain?WornSteel:Paving;
        Mat base(c,material,n==Kitchen?1.74f:n==Toys?1.76f:n==Reef?.81f:2.21f,
                n==Drain?.43f:n==Kitchen?.56f:.74f,n==Drain?.36f:0.f);
        m.block(v(0,6,-.122f),v(11.35f,12.f,.234f),base);
        if(n==Grocer){
            for(int i=0;i<12;i++)for(int j=0;j<14;j++){
                float x=(i-5.5f)*.84f,y=.42857f+j*.85714f;
                float z=-.001f;
                bool olive=(i+j)&1;
                auto tile=Mat(olive?0x8fab90:0xe6cc99,Glaze,1.4f,olive?.49f:.46f).edge(221.f/255.f);
                m.quad(v(x-.414f,y-.422f,z),v(x+.414f,y-.422f,z),v(x+.414f,y+.422f,z),v(x-.414f,y+.422f,z),tile);
            }
        }
        if(n==School){
            const Mat grass(0x317566,Grit,1.3f,.677f);
            m.block(v(0,6,-.009f),v(6.682f,9.42f,.012f),grass);
            m.block(v(0,7.783f,-.006f),v(2.344f,4.111f,.01f),base);
            for(float x:{-3.31f,3.31f})m.block(v(x,6,0),v(.045f,9.42f,.005f),line);
            for(float y:{1.32f,5.72f,10.684f})m.block(v(0,y,.001f),v(6.651f,.048f,.004f),line);
            for(float x:{-1.162f,1.162f})m.block(v(x,7.768f,.001f),v(.036f,4.101f,.003f),line);
            for(float a:{.49f,1.153f})m.ring(v(0,5.722f,-.006f),Z,a,.021f,line,34,4);
        }
        if(n==Foundry||n==Drain||n==Works){
            for(int s:{-1,1}){
                float x=s*1.711f;
                m.block(v(x,6,-.003f),v(.077f,11.91f,.009f),honey);
                m.block(v(x+s*.21f,6,-.003f),v(.023f,11.91f,.008f),cream);
                for(int j=0;j<21;j++)
                    m.at(trans(v(x+s*.332f,.644f+j*.521f,-.002f))*rz(s*.717f),[&]{
                        m.block(O,v(.346f,.119f,.007f),j%2?iron:honey);
                    });
                for(int j=0;j<3;j++){
                    float y=2.1f+j*3.72f;
                    m.block(v(s*3.58f,y,-.003f),v(.863f,1.633f,.01f),iron);
                    for(int k=-5;k<=5;k++)m.block(v(s*3.58f,y+k*.142f,0),v(.776f,.046f,.016f),zinc);
                }
            }
        }
        if(n==Trains){
            for(int i=-7;i<=7;i++)
                m.block(v(i*.573f,6.31f,-.036f),v(.21f,1.88f,.091f),oldOak);
            for(int s:{-1,1})m.block(v(0,6.31f+s*1.17f,.0f),v(9.84f,.163f,.009f),honey);
        }
        if(n==Farm){
            for(int j=0;j<5;j++){
                m.block(v(-3.76f+.39f*j,6.264f,.021f),v(.319f,5.164f,.069f),Mat(0x8e623e,Grit,.91f),.028f);
                for(int k=0;k<5;k++)sprout(v(-3.71f+j*.39f,4.351f+k*.758f,.039f),.37f+.11f*r.rnd());
            }
            for(int k=0;k<6;k++)m.block(v(3.823f,1.17f+k*1.71f,.002f),v(1.17f,1.62f,.036f),Mat(0x8e9d4c,Landscape,1.41f),.014f);
        }
        if(n==Reef)bed(m,r);
        for(float s:{-1.f,1.f}){
            float x=s*1.282f;
            for(float d:{-.031f,.031f})m.block(v(x+d,6,-.002f),v(.013f,11.995f,.013f),bronze);
            m.block(v(x,6,-.003f),v(.048f,12,.01f),brass);
            for(int i=0;i<17;i++){
                float y=.521f+i*.676f;
                m.block(v(x,y,.003f),v(.099f,.067f,.007f),bronze);
                m.cyl(v(x,y,.007f),.011f,.006f,cream,6);
            }
        }
        for(int k=0;k<2;k++){
            float y=1.314f+9.214f*k;
            for(int s:{-1,1}){
                m.beam(v(0,y+.135f,.003f),v(s*.109f,y+.059f,.003f),.033f,.005f,bronze);
                m.beam(v(0,y+.132f,.006f),v(s*.106f,y+.058f,.006f),.019f,.005f,brass);
            }
        }
    }
    void sprout(V pos,float h){
        for(int j=0;j<5;j++)m.at(trans(pos)*rz(j*2.38f)*scale(h),[&]{
            Mat leaf=j&1?green:green.tint(1.13f);
            V f=v(.234f+.046f*j,0,.244f+.031f*(j%3)),a=v(.095f,.101f,.325f);
            m.tri(O,f,a,leaf);m.tri(O,v(.071f,-.069f,.28f),f,leaf.tint(.88f));
        });
    }
    void windowBay(V pos,float width,float height,Mat tint){
        m.at(pos,[&]{
            m.block(O,v(width,.083f,height),tint);
            m.block(v(0,-.027f,-.479f*height),v(width+.215f,.271f,.114f),pine,.019f);
            for(float x:{-.5f,.5f})
                m.block(v(x*width,-.049f,0),v(.092f,.146f,height+.126f),paint);
            for(float z:{-.49f,.5f,.227f})
                m.block(v(.0f,-.068f,z*height),v(width+.044f,.097f,.093f),paint);
            for(int i=-1;i<=1;i++)m.block(v(i*.251f*width,-.071f,0),v(.038f,.087f,height),oldOak);
            for(int i:{-1,1}){
                m.beam(v(width*.392f*i,-.053f,-height*.29f),v(width*.175f*i,-.053f,height*.327f),.032f,.009f,tint.tint(1.33f));
                m.block(v(i*width*.079f,-.111f,-height*.018f),v(.117f,.077f,.054f),brass);
            }
        });
    }
    void canopy(float x,float y,float z,float width,float deep){
        int pieces=std::max(6,int(width/.32f));
        float dx=width/pieces;
        for(int i=0;i<pieces;i++){
            float a=x-.5f*width+i*dx,b=a+dx;
            Mat stripe=(i%2)?drape:canvas;
            m.quad(v(a,y,z),v(a,y-deep,z-.36f),v(b,y-deep,z-.36f),v(b,y,z),stripe);
            m.quad(v(a,y-deep,z-.48f),v(b,y-deep,z-.48f),v(b,y-deep,z-.36f),v(a,y-deep,z-.36f),stripe);
            m.tri(v(a,y-deep,z-.48f),v((a+b)*.5f,y-deep,z-.551f),v(b,y-deep,z-.48f),stripe);
        }
        for(float s:{-1.f,1.f})
            m.rod(v(x+s*width*.439f,y,z-.817f),v(x+s*width*.439f,y-deep,z-.374f),.027f,brass,7);
        m.rod(v(x-.51f*width,y-deep,z-.347f),v(x+.51f*width,y-deep,z-.347f),.027f,oldOak,8);
    }
    void sign(V p,float width,Label label,Mat base){
        float height=width*.262f;
        m.block(p,v(width+.124f,.117f,height+.134f),oldOak,.024f);
        m.block(p-Y*.063f,v(width,.055f,height),base,.014f);
        m.letteringPanel(p-Y*.094f,X*(width*.875f),Z*(height*.738f),label,0xffecb9);
        for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){
            V q=p+v(x*width*.458f,-.09f,z*height*.38f);
            m.rod(q,q-Y*.012f,.017f,brass,7,.014f,true);
        }
    }
    void railings(float span,float y,float z,Mat post){
        int count=int(span/.367f);
        for(int i=0;i<=count;i++)
            m.block(v((i/float(count)-.5f)*span,y,z+.46f),v(.066f,.081f,.912f),post);
        for(float h:{.17f,.842f})m.block(v(0,y,z+h),v(span+.164f,.112f,.136f),post.tint(1.09f),.01f);
    }
    void pendant(V cap,float reach){
        m.rod(cap,cap-Z*reach,.019f,iron,6);
        V p=cap-Z*reach;
        m.spin(p,{{.312f,-.071f},{.287f,-.015f},{.112f,.091f},{.071f,.112f},{.071f,.202f},{0,.202f}},paint,11);
        m.ball(p-Z*.066f,v(.113f,.113f,.106f),night,9,5);
        m.ring(p-Z*.056f,Z,.28f,.015f,brass,11,4);
    }
    void counter(float x,float z,int count,bool pantry){
        float w=2.92f;
        m.block(v(x,.149f,z+.141f),v(w,.367f,.242f),oldOak,.011f);
        for(int j=0;j<count;j++){
            float h=z+.079f+j*.224f;
            m.block(v(x,-.06f,h),v(w,.19f,.211f),j%2?pine:paint,.014f);
            for(int i=0;i<4;i++){
                float pos=x+(i-1.5f)*.696f;
                m.block(v(pos,-.183f,h),v(.632f,.074f,.178f),j%2?paint:pine,.016f);
                m.block(v(pos,-.232f,h),v(.161f,.046f,.039f),brass,.013f);
            }
        }
        float top=z+count*.224f+.038f;
        m.block(v(x,-.061f,top),v(w+.094f,.583f,.104f),pantry?cream:oldOak,.026f);
        if(pantry){
            for(float s:{-1.f,1.f}){
                float q=x+.877f*s;
                m.cyl(v(q,-.06f,top+.095f),.195f,.083f,iron,12);
                m.cyl(v(q,-.06f,top+.296f),.169f,.303f,s>0?enamel:paint,12,.032f);
                m.cyl(v(q,-.06f,top+.466f),.191f,.043f,brass,10);
                m.cyl(v(q,-.06f,top+.509f),.049f,.059f,iron,8);
            }
            m.rod(v(x-.447f,.196f,top+.863f),v(x+.471f,.195f,top+.863f),.022f,brass,7);
            for(int i=0;i<3;i++){
                V a=v(x+(i-1)*.245f,.148f,top+.54f-.078f*(i%2));
                m.rod(a,v(a.x,a.y,top+.845f),.023f,bronze,8);
                m.ball(a,v(.089f,.03f,.144f),i==1?brass:zinc,8,5);
            }
        }else{
            for(int i=0;i<6;i++){
                float q=x+(i-2.5f)*.414f;
                m.block(v(q,-.031f,top+.148f),v(.361f,.442f,.181f),pine,.01f);
                for(int j=0;j<3;j++){
                    V fruit=v(q+(j-1)*.089f,-.136f+.076f*(j%2),top+.251f);
                    m.ball(fruit,.079f,i%2?green:honey,7,4);
                }
            }
        }
    }
    void gable(float x,float z,float width){
        m.tri(v(x-width*.5f,0,z),v(x+width*.5f,0,z),v(x,0,z+.94f),wall);
        for(float s:{-1.f,1.f}){
            V a=v(x+s*width*.54f,0,z),b=v(x,0,z+1.14f);
            m.beam(a-Y*.433f,b-Y*.433f,.236f,.166f,oldOak);
            m.quad(a-Y*.476f,a+Y*1.682f,b+Y*1.682f,b-Y*.476f,roofing);
        }
    }
    void storefront(int s){
        // Front faces into the lane, negative local Y.
        bool teaching=n==School,market=n==Grocer,kitchen=n==Kitchen;
        const float windows=teaching?2.231f:kitchen?1.94f:1.76f;
        const float height=kitchen?4.51f:teaching?6.99f:4.953f;
        Mat trim=market?sienna:paint;
        m.block(v(0,.322f,height*.5f),v(11.903f,.25f,height),wall);
        m.block(v(0,.139f,.336f),v(11.979f,.145f,.663f),trim);
        m.block(v(0,.108f,.704f),v(11.948f,.189f,.106f),pine,.017f);
        for(int j=-1;j<=1;j++){
            float x=j*3.766f;
            if(j!=0||s<0){
                windowBay(v(x,.125f,windows),kitchen?2.611f:2.947f,kitchen?1.83f:1.744f,
                           window.tint(.94f+.094f*(j*s)));
                if(!kitchen)canopy(x,-.023f,windows+1.081f,3.488f,.756f);
                if(teaching)windowBay(v(x,.125f,5.196f),2.818f,1.92f,window.tint(.932f));
            }else if(teaching){
                m.block(v(x,.06f,1.907f),v(3.509f,.159f,1.978f),pine,.016f);
                m.block(v(x,-.04f,1.907f),v(3.33f,.079f,1.799f),Mat(0x264f45,Chalk,.68f));
                m.letteringPanel(v(x,-.083f,2.311f),X*1.761f,Z*.398f,SchoolSign,0xe8f1cc);
                for(int k=0;k<5;k++){
                    m.block(v(x-.718f,-.088f,1.976f-k*.138f),v(.98f+.32f*sinf(k*4.7f),.015f,.016f),line);
                }
                m.ring(v(x+.61f,-.102f,1.629f),Y,.344f,.014f,chalk,18,4);
                m.block(v(x+.721f,-.039f,1.017f),v(.54f,.261f,.049f),oldOak);
            }else{
                m.block(v(x,.151f,1.86f),v(3.149f,.163f,2.336f),oldOak);
                for(int j=0;j<4;j++){
                    float u=x+(j-1.5f)*.766f;
                    m.block(v(u,.016f,1.86f),v(.73f,.113f,2.19f),paint,.012f);
                    for(int z=0;z<2;z++){
                        m.block(v(u,-.042f,1.33f+z),v(.574f,.024f,.78f),paint.tint(.84f));
                        m.block(v(u,-.054f,1.33f+z),v(.463f,.03f,.643f),paint);
                    }
                    m.block(v(u+.221f,-.05f,1.936f),v(.053f,.133f,.178f),brass,.011f);
                }
                sign(v(0,-.057f,3.627f),2.37f,Label(KitchenSign+n),canvas);
            }
            if((kitchen||market)&&j)counter(x,0,kitchen?4:3,kitchen);
            if(n==Toys){
                for(int k=-2;k<=2;k++){
                    float w=.286f+.07f*(k&1);
                    m.block(v(x+k*.443f,-.07f,.324f),v(.411f,.325f,.602f),k%2?pine:enamel,.029f);
                    m.rod(v(x+k*.443f,-.247f,.367f),v(x+k*.443f,-.274f,.367f),w*.31f,k&1?brass:cream,7,w*.259f,true);
                }
            }
        }
        for(int j=-2;j<=1;j++){
            float x=(j+.5f)*3.749f;
            m.block(v(x,.019f,1.941f),v(.213f,.221f,3.894f),kitchen?oldOak:paint,.013f);
            m.block(v(x,0,.243f),v(.302f,.359f,.483f),stone(0xa78667),.021f);
        }
        m.block(v(0,.011f,3.93f),v(11.977f,.41f,.219f),oldOak);
        if(teaching)m.block(v(0,-.279f,3.767f),v(11.943f,.921f,.187f),stone(0xddd09e));
        if(!kitchen){
            m.block(v(0,-.184f,height-.09f),v(12.007f,.904f,.241f),oldOak);
            m.block(v(0,-.164f,height+.021f),v(12.007f,1.019f,.123f),roofing);
        }
    }
    void outdoor(int s){
        bool rail=n==Trains,farm=n==Farm;
        if(rail){
            m.block(v(0,.127f,.269f),v(11.76f,.321f,.497f),sienna);
            for(int j=-2;j<=2;j++){
                float x=j*2.323f;
                m.block(v(x,.088f,1.961f),v(.186f,.266f,3.998f),paint,.021f);
                for(float d:{-1.f,1.f})m.beam(v(x,.112f,2.461f),v(x+d*.974f,.108f,3.68f),.083f,.116f,zinc);
                if(j!=2){
                    m.block(v(x+1.146f,.085f,.83f),v(2.082f,.147f,.072f),oldOak);
                    m.block(v(x+1.146f,.098f,.567f),v(2.141f,.241f,.087f),pine);
                }
            }
            m.block(v(0,0,3.799f),v(11.97f,.284f,.229f),paint);
            for(float x:{-3.091f,2.59f})sign(v(x,.03f,2.16f),1.982f,SparrowSign,paint);
            return;
        }
        railings(11.617f,.076f,0,farm?oldOak:iron);
        if(farm){
            for(int i=-2;i<=2;i++){
                float x=i*2.133f;
                V root=v(x,1.26f,.0f);
                m.rod(root,root+v(.13f,.03f,1.676f),.108f,bark,7,.061f);
                m.rod(root+Z*.96f,root+v(-.637f,0,1.703f),.068f,bark,7,.021f);
                for(int j=-1;j<=1;j++)
                    m.ball(root+v(j*.511f,0,1.73f+.51f*(j==0)),v(.802f,.72f,.676f),green.tint(.92f+.083f*j),8,5);
                for(int k=0;k<5;k++)
                    m.ball(root+v(k*.33f-.683f,-.526f,1.62f+.231f*sinf(k*2.82f+i)),.094f,honey,7,4);
            }
            if(s<0){
                m.block(v(-1,4.71f,1.781f),v(6.69f,3.17f,3.54f),Mat(0xa1472c,Timber,1.54f).rotUV());
                m.at(v(-1,3.09f,0),[&]{gable(0,3.57f,6.98f);});
                for(float side:{-.81f,.81f})m.block(v(side-1.f,3.079f,1.058f),v(1.59f,.21f,2.131f),paint);
            }
        }else{
            for(int k=0;k<4;k++){
                float x=-5.12f+3.273f*k;
                for(float z:{1.953f,3.973f}){
                    m.block(v(x,.098f,z-1.012f),v(.138f,.164f,2.117f),zinc);
                    m.block(v(x,.011f,z-1.264f),v(.178f,.213f,.13f),honey);
                    if(k<3){
                        m.block(v(x+1.628f,0,z),v(3.348f,.342f,.096f),pine);
                        m.beam(v(x,.12f,z-1.973f),v(x+3.214f,.139f,z),.064f,.064f,iron);
                    }
                }
            }
            for(int i=-3;i<=3;i++)
                m.block(v(i*1.566f,.315f,1.012f),v(1.36f,.193f,.621f),i%2?honey:iron);
        }
    }
    void plant(int s){
        bool water=n==Drain;
        m.block(v(0,.394f,2.24f),v(11.993f,.26f,4.52f),wall);
        if(!water)for(int i=-1;i<=1;i++)windowBay(v(i*3.772f,.218f,2.39f),2.839f,1.962f,window.tint(.817f));
        for(float z:{.281f,.761f,3.646f}){
            m.rod(v(-5.992f,.079f,z),v(5.997f,.079f,z),.194f,z>.63f?zinc:copper,10);
            for(int k=-3;k<=3;k++)
                m.rod(v(k*1.812f-.039f,.079f,z),v(k*1.812f+.039f,.079f,z),.226f,iron,10,.226f,true);
        }
        for(int j=-1;j<=1;j++){
            float x=j*3.844f;
            m.block(v(x,0,2.039f),v(.153f,.218f,4.072f),steelblue);
            m.block(v(x,-.124f,2.039f),v(.302f,.044f,4.094f),iron);
            if(!water)continue;
            float a=x+1.156f;
            m.rod(v(a,.073f,.399f),v(a,.073f,3.371f),.205f,zinc,11);
            m.ring(v(a,-.212f,1.458f),Y,.359f,.049f,enamel,13,6);
            m.rod(v(a,.054f,1.458f),v(a,-.254f,1.458f),.128f,bronze,9,.112f,true);
            m.rod(v(a,-.212f,1.104f),v(a,-.212f,1.824f),.037f,enamel,7);
            m.rod(v(a-.354f,-.212f,1.458f),v(a+.354f,-.212f,1.458f),.037f,enamel,7);
            m.rod(v(a,0,2.63f),v(a,-.227f,2.63f),.287f,bronze,13,.306f,true);
            m.rod(v(a,-.228f,2.63f),v(a,-.241f,2.63f),.249f,cream,12,.249f,true);
            m.rod(v(a,-.255f,2.63f),v(a+.137f,-.255f,2.73f),.019f,iron,6);
        }
        if(!water&&s>0)sign(v(0,-.216f,2.13f),3.31f,MillSign,enamel);
    }
    void hull(int s){
        for(int j=-3;j<=3;j++){
            V root=v(j*1.68f,.168f,.079f);
            m.beam(root,root+v(.141f,.417f,1.81f+.7f*sinf(3.74f*j)),.18f,.241f,oldOak);
            for(int k=0;k<4;k++){
                if(j>1&&k>2)continue;
                m.block(root+v(0,.017f+.041f*k,.306f*k),v(1.672f,.166f,.287f),k%2?pine:oldOak);
            }
            m.at(trans(root-Y*.081f)*scale(1.41f+.127f*j),[&]{ribbons(m,7,j*.816f);});
            if((j+s)%2==0){
                V p=root+v(.53f,.017f,.61f);
                m.ring(p-Y*.119f,Y,.261f,.043f,bronze,17,5);
                m.rod(p,p-Y*.121f,.217f,window,17,.217f,true);
                for(int k=0;k<8;k++){
                    V stud=p+v(.251f*cosf(k*pi*.25f),-.167f,.251f*sinf(k*pi*.25f));
                    m.ball(stud,.017f,brass,5,3);
                }
            }
            m.ball(root+Z*.229f,v(.429f,.379f,.612f),Mat(0x657467,Grit,1.05f),8,5);
        }
        for(int k=-1;k<=1;k++){
            V p=v(k*3.644f,1.39f,.23f);
            m.rod(p,p+Z*4.143f,.354f,stone(0x6b998b),9,.27f);
            m.block(p+Z*4.125f,v(.947f,.828f,.38f),stone(0x7b9485));
            m.ring(p+Z*3.711f,Z,.338f,.061f,brass,13,4);
        }
        m.block(v(0,1.38f,4.689f),v(9.81f,.921f,.391f),stone(0x5b8283));
    }
    void enclosure(){
        floor();
        for(int s:{-1,1}){
            m.at(trans(v(s*4.929f,6,0))*rz(-s*pi*.5f),[&]{
                if(n<=School)storefront(s);
                else if(n==Foundry||n==Drain)plant(s);
                else if(n==Reef)hull(s);
                else outdoor(s);
            });
        }
        // A closed return wall for the kitchen only, with the brass
        // number plate appearing on the reverse side of every other gate.
        if(n==Kitchen){
            m.at(trans(v(0,-.164f,0))*rz(pi),[&]{
                m.block(v(0,.1f,2.178f),v(9.977f,.214f,4.371f),wall);
                for(int j:{-1,1})windowBay(v(j*2.939f,-.073f,1.871f),2.713f,1.81f,window);
                m.block(v(0,-.067f,1.376f),v(1.99f,.113f,2.748f),paint);
                sign(v(0,-.144f,2.213f),1.773f,TicketSign,enamel);
            });
        }
        if(n==Works){
            // An overhead travelling crane and guide pulleys. The main
            // cable hangs from its drum, with the cuttable pin at floor level.
            for(int s:{-1,1}){
                float x=4.47f*s;
                m.block(v(x,5.23f,1.885f),v(.184f,.434f,3.732f),honey);
                m.block(v(x,5.23f,.44f),v(.282f,.546f,.869f),iron);
                for(float y:{4.984f,5.484f})m.beam(v(x,y,2.268f),v(3.147f*s,y,3.461f),.141f,.102f,iron);
            }
            m.block(v(0,5.23f,3.596f),v(9.341f,.421f,.349f),honey);
            m.block(v(0,5.23f,3.411f),v(9.465f,.535f,.077f),iron);
            m.block(v(0,5.23f,3.297f),v(.953f,.672f,.421f),copper,.035f);
            for(float x:{-.414f,.414f})m.rod(v(x,4.801f,3.164f),v(x,5.571f,3.164f),.154f,iron,10,.148f,true);
        }
        if(n==Foundry){
            m.block(v(0,6.24f,3.644f),v(9.873f,.361f,.212f),zinc);
            m.block(v(-1.583f,6.59f,.641f),v(.141f,1.806f,1.24f),steelblue);
        }
        if(n==School){
            // Painted backboard is set behind the turnable hoop.
            m.block(v(0,9.171f,1.882f),v(1.473f,.132f,.878f),chalk,.027f);
            for(float z:{1.62f,2.12f})m.block(v(0,9.1f,z),v(.793f,.013f,.041f),enamel);
            for(float x:{-.376f,.376f})m.block(v(x,9.1f,1.871f),v(.044f,.013f,.513f),enamel);
        }
        if(n==Trains){
            for(int s:{-1,1}){
                m.rod(v(3.161f*s,4.17f,0),v(3.161f*s,4.17f,3.409f),.106f,steelblue,10);
                m.rod(v(3.161f*s,4.17f,2.884f),v(3.161f*s,3.954f,2.884f),.443f,brass,17,.446f,true);
                m.rod(v(3.161f*s,3.953f,2.884f),v(3.161f*s,3.931f,2.884f),.389f,cream,17,.389f,true);
                for(int j=0;j<12;j++){
                    V d=vec(ry(j*tau/12),Z);
                    m.block(v(3.161f*s,3.904f,2.884f)+d*.336f,v(.038f,.024f,.038f),iron);
                }
            }
        }
    }
    void ceiling(){
        if(n==Farm||n==Works||n==School||n==Reef){
            if(n==Reef){
                m.block(v(0,6,7.96f),v(34,20,.229f),Mat(0x62c0b6,Glaze,1.49f,.27f,.21f));
                for(int j=0;j<7;j++)
                    m.at(trans(v(j-3.172f,j*1.577f+.81f,5.67f))*rz(.34f*j),[&]{
                        m.block(O,v(2.621f,.248f,.196f),oldOak);
                    });
            }else for(int k:{1,2}){
                V prior=O;
                for(int j=-6;j<=6;j++){
                    V a=v(j*.816f,2.14f+5.521f*(k-1),3.98f+.012f*j*j);
                    if(j!=-6){
                        m.rod(prior,a,.013f,iron,5);
                        V b=mix(a,prior,.5f);
                        m.tri(b-X*.199f,b+X*.199f,b+v(.053f,.071f,-.379f),j%2?canvas:drape);
                    }
                    prior=a;
                }
            }
            return;
        }
        if(n==Drain){
            m.block(v(0,6,4.547f),v(10.667f,11.97f,.283f),steelblue);
            for(float x:{-2.389f,-1.396f,1.174f,2.461f})
                m.rod(v(x,.033f,4.078f),v(x,11.987f,4.078f),.209f,x>0?zinc:iron,10);
        }
        for(int j=0;j<4;j++){
            float y=.316f+j*3.754f;
            Mat girder=n==Trains||n==Foundry||n==Drain?steelblue:oldOak;
            m.block(v(0,y,3.793f),v(10.412f,.196f,.192f),girder);
            if(n!=Drain){
                for(float s:{-1.f,1.f}){
                    m.beam(v(0,y,5.432f),v(s*5.117f,y,3.841f),.153f,.165f,girder);
                    m.beam(v(s*1.56f,y,3.831f),v(s*2.581f,y,4.558f),.079f,.086f,girder);
                }
                m.block(v(0,y,4.571f),v(.136f,.165f,1.434f),girder);
            }
            if(j==1||j==2)for(int s:{-1,1})pendant(v(s*2.87f,y,3.771f),.68f);
        }
        if(n==Drain)return;
        for(float s:{-1.f,1.f}){
            for(int j=0;j<5;j++){
                V a=v(s*1.141f*j,0,5.52f-.353f*j);
                m.block(a+Y*6,v(.137f,11.986f,.179f),oldOak);
                // Roof lights are real openings. Opaque glass would cast
                // a solid shadow and lose the moving bands of daylight.
                if(j%3==1||j==2||j>=4)continue;
                m.quad(a,a+v(s*1.141f,0,-.353f),a+v(s*1.141f,11.965f,-.353f),a+Y*11.965f,roofing);
            }
        }
    }
#include "VentureFittings.inc"
    void threshold(){
        if(n==Kitchen)pantry();
        if(n==Grocer)for(int i:{-1,1})fruitScale(i);
        if(n==Toys){
            pinwheelKite(-3.361f,10.681f,2.356f,-.263f);
            pinwheelKite(3.61f,10.731f,2.044f,.228f);
            pinwheelKite(2.591f,9.031f,2.692f,-.47f);
        }
        bool outdoor=n==Farm||n==Works||n==School;
        bool flooded=n==Drain||n==Reef;
        float edge=bay-.159f;
        for(float s:{-1.f,1.f}){
            float dx=half+.21f-throat;
            V root=v(s*(throat+dx*.5f),edge,0);
            Mat jamb=n>=Foundry&&n!=Farm?zinc:oldOak;
            m.block(root+Z*1.888f,v(dx,.217f,3.791f),wall);
            m.block(root+v(0,-.088f,.389f),v(dx,.167f,.777f),n==Kitchen?paint:sienna);
            m.block(root+v(-s*dx*.5f,-.033f,1.547f),v(.163f,.419f,3.096f),jamb,.013f);
            m.block(root+v(-s*dx*.5f,-.051f,.244f),v(.271f,.497f,.489f),stone(0x8a7b62),.026f);
            m.block(root+v(-s*dx*.5f,-.051f,2.937f),v(.263f,.488f,.182f),pine,.026f);
            V globe=v(2.344f*s,edge-.199f,2.411f);
            m.rod(globe-Z*.102f,globe+v(0,-.21f,.221f),.031f,brass);
            m.ball(globe+v(0,-.17f,.215f),v(.126f,.134f,.177f),night,9,5);
            if(!flooded){
                windowBay(root+v(s*.161f,-.146f,1.741f),1.63f,1.438f,window.tint(.896f));
                if(n<=School)canopy(root.x+s*.173f,edge-.197f,2.912f,2.131f,.56f);
            }else{
                V p=root-Y*.279f+Z*1.761f;
                m.rod(p+Y*.149f,p,.837f,bronze,18,.785f,true);
                m.rod(p,p-Y*.011f,.653f,window,17,.647f,true);
                m.ring(p,Y,.719f,.059f,brass,18,6);
                for(int k=0;k<8;k++){
                    V q=p+v(.722f*sinf(.785f*k),-.076f,.722f*cosf(.785f*k));
                    m.ball(q,.044f,zinc,6,4);
                }
            }
            if(outdoor)sprout(root+v(s*.631f,-.437f,0),1.54f);
        }
        m.block(v(0,edge,3.418f),v(4.019f,.296f,1.136f),wall);
        m.block(v(0,edge-.154f,2.851f),v(4.416f,.329f,.177f),paint,.017f);
        m.block(v(0,edge,3.937f),v(10.352f,.621f,.226f),oldOak);
        m.block(v(0,edge-.321f,3.819f),v(10.303f,.276f,.099f),brass);
        if(n==Reef){
            // A short jetty outside the last gate gives the end seal a
            // bright horizon without ever exposing the end of the mesh.
            m.block(v(0,15.361f,-.099f),v(11.071f,6.829f,.181f),pine);
            for(int i=-2;i<=2;i++)
                m.ball(v(i*3.474f,20.59f,.37f),v(3.124f,2.317f,1.18f),Mat(0x528e85,Landscape),8,4);
        }
    }
    void plaque(){
        sign(v(0,bay-.437f,3.392f),2.433f,n==Reef?ReturnSign:Label(KitchenSign+n+1),paint);
        m.at(trans(v(0,bay+.172f,3.408f))*rz(pi),[&]{sign(O,2.071f,Label(KitchenSign+n),paint);});
        if(n==Reef)return;
        for(float dir:{-1.f,1.f}){
            V a=v(dir*1.784f,bay-.486f,3.381f);
            m.rod(a,a-Y*.061f,.221f,brass,14,.213f,true);
            m.rod(a-Y*.062f,a-Y*.088f,.184f,cream,14,.181f,true);
            int steps=1+n;
            for(int j=0;j<steps;j++){
                float phase=tau*j/std::max(1,steps);
                m.rod(a+v(.131f*cosf(phase),-.092f,.131f*sinf(phase)),
                      a+v(.131f*cosf(phase),-.106f,.131f*sinf(phase)),.027f,enamel,6,.026f,true);
            }
        }
    }
    void skyline(){
        for(int sign:{1,-1}){
            float side=float(sign);
            m.block(v(side*11.58f,6,-.426f),v(13.73f,12,.768f),n>=Drain?stone(0x766b51):Mat(0x92aa62,Landscape,1.5f));
            if(n==Works||n==School||n==Farm){
                for(int k=0;k<4;k++){
                    V a=v(side*(7.98f+1.05f*r.rnd()),1.233f+k*2.974f,0);
                    m.foliage(a,4.266f+r.rnd()*.997f,k%2?0x819d51:0x6f9441,87+n*16+5*k+sign,false);
                }
            }
            if(n==Reef||n==Drain){
                for(int i=0;i<4;i++){
                    m.ball(v(side*(11.674f+r.rnd()),1.46f+3.313f*i,.666f),v(3.212f,3.612f,.917f+3.141f*r.rnd()),Mat(0x497a79,Grit,2.4f),8,4);
                }
                continue;
            }
            for(int i=0;i<3;i++){
                float w=3.84f;
                float h=4.97f+r.rnd()*4.14f;
                m.at(trans(v(side*(12.565f+.656f*r.rnd()),1.997f+4.f*i,0))*rz(-side*.5f*pi),[&]{
                    m.block(v(0,1.45f,.5f*h),v(w,2.89f,h),wall.tint(.97f-.13f*(i%2)));
                    for(float x:{-.981f,0.f,.981f})for(float z:{h-1.371f,h-3.761f})
                        m.block(v(x,-.033f,z),v(.674f,.117f,1.268f),window);
                    m.block(v(0,0,h-.147f),v(w+.312f,.66f,.217f),oldOak);
                    m.rod(v(1.569f,1.21f,h),v(1.569f,1.21f,h+.814f),.173f,zinc,6);
                    m.rod(v(1.569f,1.21f,h+.823f),v(1.569f,1.21f,h+.957f),.239f,iron,7);
                    gable(0,h,w);
                });
            }
        }
    }
};
}
void Art::buildings(Scene& m){
    for(int i=0;i<stations;i++){
        BuilderBay builder(m,i);
        shell[i]=m.model([&]{builder.enclosure();});
        ceiling[i]=m.model([&]{builder.ceiling();});
        arch[i]=m.model([&]{builder.threshold();});
        nameplate[i]=m.model([&]{builder.plaque();});
        remote[i]=m.model([&]{builder.skyline();});
    }
}
}
