#include "World.hpp"
namespace alley {
void Models::flower(V p,V right,V up,V normal,float size,int hue){
    for(int k=0;k<7;k++){
        float a=k*tau/7;
        V r=right*cosf(a)+up*sinf(a),b=crossp(normal,r);
        V c=p+r*size*.62f;
        for(int i=0;i<7;i++){
            auto f=[&](float t){return c+size*(.48f*r*cosf(t)+.32f*b*sinf(t));};
            tri(c,f(i*tau/7),f((i+1)*tau/7),Mat(hue),normal);
        }
    }
    ball(p+normal*.0005f,size*.34,Mat(0xf9bf42),8,5);
}
void Models::buildDecor(){
    const Mat old=wood(0xa56a3f,.68),light=wood(0xbd8758),
        rubber=tire(0x342f2b),wire=steel(0xb19e84,.37f),rim=steel(0xe0d6bd),
        nuts=steel(0x70513b),brassWire=brass(0xcf8552),
        mint=lacquer(0x78aea0),ivory=lacquer(0xfbe1ac),red=lacquer(0xc6331e);
    crate=model([&]{
        for(int d:{-1,1})for(int j:{-1,1})
            block(v(.266*d,.184*j,.183),v(.056,.053,.366),old.rotUV(),.0033);
        for(int s:{-1,1})for(int j=0;j<3;j++){
            float z=.058+j*.126;
            block(v(0,s*.221,z),v(.62,.027,.105),light.tint(.87+.1*j).pan(j*.12,j*.48),.0024);
            Mat end=old.tint(.95+.05*j);
            size_t start=indices.size();
            block(v(s*.309,0,z),v(.027,.416,.105),end,.0024);
            if(s<0 && j==1){
                // Tile the first face of block (-X) with an inset carrying strap.
                // Keep the four bevel edges and the bite plane exactly as built.
                auto a=vertices[indices[start]].p,c=vertices[indices[start+2]].p;
                indices.erase(indices.begin()+start,indices.begin()+start+6);
                auto p=[&](float y,float h){return v(a.x,y,h);};
                const V left=p(a.y,a.z),right=p(c.y,c.z);
                Mat tape(0xc5ac7e,Straw,.098f,.89f),web(0x5f7265,Straw,.098f,.90f);
                const V2 path[]={{-.11,.199},{-.088,.181},{-.056,.171},{-.012,.163},
                                 {.038,.165},{.079,.178},{.11,.199}};
                constexpr float seam[]={-.022f,-.015f,-.010f,-.003f,.003f,.011f,.015f};
                constexpr float roll[]={0,-.39f,-.12f,0,.11f,.41f};
                const Mat bands[]={end.tint(.52f),tape.tint(.71f),tape,web,tape,tape.tint(1.11f)};
                const V crown=p(0,.222f);
                for(size_t k=1;k<std::size(path);k++){
                    V2 l=path[k-1],r=path[k];
                    V up=Z+Y*((l.y-r.y)/(r.x-l.x));
                    auto edge=[&](V2 q,int i){return p(q.x,q.y+seam[i]);};
                    for(int i=0;i<6;i++)
                        quad(edge(l,i),edge(r,i),edge(r,i+1),edge(l,i+1),bands[i],unit(-X+up*roll[i]));
                    tri(k<=3?left:p(c.y,a.z),edge(r,0),edge(l,0),end,-X);
                    tri(crown,edge(l,6),edge(r,6),end,-X);
                }
                tri(left,p(c.y,a.z),p(path[3].x,path[3].y+seam[0]),end,-X);
                tri(right,p(a.y,c.z),crown,end,-X);
                // Peened brass studs. Match every cloth seam to the clip edge.
                Mat clip(0x3e5751,WornSteel,.24f,.61f,.32f),pin(0xbd9153,WornSteel,.12f,.53f,.47f);
                for(int d:{-1,1}){
                    float y=d*.11f,w=d*.158f,side=d<0?a.y:c.y;
                    V base=p(side,a.z),top=p(side,c.z),center=p(d*.134f,.1955f);
                    V rim[12];
                    for(int i=0;i<7;i++)rim[i]=p(y,path[d<0?0:6].y+seam[i]);
                    rim[7]=p(w,rim[6].z);rim[8]=p(w,.205f);rim[9]=p(w,.1955f);
                    rim[10]=p(w,.186f);rim[11]=p(w,rim[0].z);
                    tri(base,rim[0],rim[11],end,-X);
                    tri(rim[6],top,rim[7],end,-X);
                    tri(rim[6],crown,top,end,-X);
                    for(int i=7;i<11;i++)tri(top,rim[i+1],rim[i],end,-X);
                    tri(top,base,rim[11],end,-X);
                    for(int i=0;i<12;i++){
                        V u=rim[i]-center,t=rim[(i+1)%12]-center;
                        V l=center+unit(u)*.009f,r=center+unit(t)*.009f,n=unit(u+t);
                        quad(rim[i],rim[(i+1)%12],r,l,clip,unit(-X+n*.18f));
                        tri(center,l,r,pin,unit(-X+n*.49f));
                    }
                }
            }
            for(int d:{-1,1})for(float k:{-.029f,.029f})rod(v(d*.268,s*.233,z+k),v(d*.268,s*.237,z+k),.006,nuts,9,-1,true);
        }
        for(int i=-1;i<=1;i++)block(v(0,i*.135,.021),v(.609,.128,.032),light,.0014);
    });
    fruitCrate=model([&]{
        for(int i=-2;i<=2;i++)block(v(.123*i,0,.367),v(.12,.48,.031),old.pan(.2*i,.6*i),.0022);
    });
    thermos=model([&]{
        spin(O,{{0,0},{.079,0},{.095,.009},{.097,.024},{.088,.037},{.088,.339},{.092,.35},{.088,.365},{.063,.39},{.058,.409},{0,.41}},ivory,40);
        spin(O,{{.096,.008},{.097,.026},{.09,.034}},red,32);
        spin(O,{{.089,.345},{.097,.355},{.097,.364},{.082,.379},{.064,.387},{.061,.413},{.049,.42},{0,.422}},red,36);
        cyl(v(0,0,.449),.047,.064,rim,32,.0055);
        for(float z:{.039f,.331f,.415f,.444f})ring(Z*z,Z,z<.4?.0885:.048,.0023,brassWire,40,7);
        line({v(.084,0,.32),v(.134,0,.313),v(.14,0,.292),v(.139,0,.159),v(.087,0,.128)},.013,red,12);
        line({v(-.052,-.082,.123),v(0,-.091,.162),v(.039,-.083,.23)},.0022,Mat(0x525425));
        for(int i=0;i<7;i++){
            auto n=unit(v(.5*sinf(i*4.3),-1)),x=crossp(Z,n);
            V c=n*.0894f+Z*(.109+.026*i);
            tri(c-x*.03f,c+Z*.018f,c+x*.03f+Z*.025f,Mat(i%2?0x406132:0x738036),n);
        }
        flower(v(0,-.091,.229),X,Z,-Y,.041,0xdd321f);
        flower(v(.027,-.090,.154),X,Z,-Y,.024,0xf27538);
        flower(v(-.037,-.084,.276),X,Z,-Y,.018,0xbc2016);
    });
    // Mint enamel table fan. A separate rotor spins inside the wire cage.
    fanBody=model([&]{
        // The rolled foot has a rubber welt below the metal lip.
        spin(O,{{0,0},{.178,0},{.182,.018}},rubber,36);
        spin(O,{{.182,.018},{.178,.032},{.169,.040},{.164,.053},{.139,.067},{.091,.08},{.060,.095},{.055,.113},{.032,.165},{.027,.354},{.046,.361},{0,.39}},mint,36);
        ring(Z*.018f,Z,.18,.0041,wire,38);
        for(int k=-1;k<2;k++)cyl(v(.044*k,-.128,.067),.015,.023,k==1?red:ivory,12,.005);
        rod(v(0,-.088,.405),v(0,.138,.405),.081,mint,32,.065,true);
        at(trans(v(0,-.108,.405))*rx(pi/2),[&]{
            // Keep the rolled rim distinct from the duller, fine guard wires.
            Mat guard(0x9b886f,BrightMetal,.41f,.60f,.66f),lip(0xbda47e,BrightMetal,.41f,.51f,.72f);
            for(float d:{-.043f,-.031f,.012f})ring(v(0,0,d),Z,.286,.0055,lip,56);
            ring(v(0,0,.042),Z,.248,.0027,guard,48,6);
            ring(v(0,0,.077),Z,.164,.0028,guard,48,6);
            for(int j=0;j<34;j++){
                V d=heading(j*tau/34);
                line({d*.048f+Z*.091f,d*.164f+Z*.077f,d*.248f+Z*.042f,d*.286f+Z*.009f,d*.286f-Z*.043f,d*.066f-Z*.067f},.00215,guard,5);
            }
            // A winged enamel badge pressed onto the stationary cap.
            cyl(Z*.096f,.066,.016,lacquer(0x214e49,.52f),30,.006);
            ring(Z*.102f,Z,.061,.0041,brass(),36);
            cyl(Z*.107f,.024,.010,Mat(0xb8502d,BrightMetal,.41f,.55f,.55f),18,.003);
            for(float s:{-1.f,1.f}){
                auto p=[&](float x,float y){return v(s*x,y,.1055f);};
                Mat ink(0xf4d395,Solid,.2f,.72f);
                quad(p(.026,.001),p(.046,.005),p(.051,.018),p(.023,.014),ink,Z);
                quad(p(.021,-.016),p(.035,-.014),p(.043,-.002),p(.026,-.006),ink,Z);
            }
        });
    });
    fan=model([&]{
        for(int k=0;k<4;k++)at(rz(k*.5f*pi),[&]{
            for(int j=0;j<12;j++){
                float a=j*pi/24,b=a+pi/24;
                auto edge=[](float t,float s){float f=sinf(t);return v(.079*f+s*.085*sinf(t*1.8),.032+.213*f,.018*s*sinf(t*1.8));};
                quad(edge(a,-1),edge(a,1),edge(b,1),edge(b,-1),mint,unit(v(-.15,.1,1)));
            }
        });
        cyl(O,.047,.077,mint,20,.004);
    });
    bike=model([&]{
        auto blue=lacquer(0x254e58,.37);
        for(float sign:{-1.f,1.f}){
            V hub=v(.531*sign,0,.328);
            ring(hub,Y,.31,.019,rubber,54,10);
            ring(hub,Y,.286,.0098,rim,54,6);
            for(int i=0;i<32;i++)rod(hub+Y*((i%2==0?.035:-.035)),hub+v(.279*cos(i*tau/32),0,.279*sin(i*tau/32)),.0018,wire,5);
            rod(hub-Y*.049,hub+Y*.049,.020,wire,12,-1,true);
        }
        V front=v(.531,0,.328),back=v(-.531,0,.328),gear=v(-.079,0,.28),seat=v(-.223,0,.802),neck=v(.338,0,.8);
        for(int s:{-1,1}){
            line({seat,back+Y*s*.04f,gear},.013,blue,9);
            line({neck,front+Y*s*.04f},.016,blue);
            rod(back+Y*s*.032,back+v(-.03,s*.044,.38),.006,wire);
        }
        line({gear,seat,neck,gear},.021,blue,12);
        ring(gear-Y*.055,Y,.099,.011,wire,28,7);
        line({back-Y*.053+Z*.053,gear+v(0,-.055,.099),gear+v(0,-.055,-.099),back-Y*.053-Z*.049},.006,rubber);
        rod(gear-Y*.056,gear+v(.104,-.061,.104),.012,rim);
        block(gear+v(.104,-.1,.124),v(.073,.116,.025),rubber,.004);
        shell(v(-.546,0,.719),v(.379,.14,.027),.022,.006,wire,3);
        line({neck,neck+v(-.06,0,.21),neck+v(.051,0,.241)},.017,rim);
        line({v(.31,-.30,.96),v(.397,-.16,1.046),v(.397,.16,1.046),v(.31,.30,.96)},.015,rim);
        for(float s:{-1.f,1.f})rod(v(.31,.3*s,.96),v(.36,.2*s,1.012),.022,rubber,10,-1,true);
        ball(v(-.226,0,.861),v(.132,.082,.036),Mat(0x512b17,Rubber));
        rod(seat,seat+Z*.063,.017,wire);
    });
    treePot=model([&]{
        spin(O,{{0,0},{.104,0},{.159,.216},{.17,.218},{.173,.247},{.142,.247},{.142,.218},{0,.218}},Mat(0xb96b42,Paving,.4),20);
        cyl(Z*.224f,.147,.012,wood(0x48321d),14);
        for(int i=0;i<41;i++){
            V d=heading(i*2.4),o=Z*.226f+d*r.rnd(.0,.088);
            V a=o+Z*r.rnd(.07,.249)+d*r.rnd(.086,.183);
            V b=d*r.rnd(.10,.236)+Z*r.rnd(-.094,.198);
            Mat leaf=Mat(blend(0x294b24,0x92962a,r.rnd()),Leaf);
            rod(o,a,.004,leaf,5);
            blade(a,b,.058,r.rnd(-1.1,1.23),leaf);
            blade(mix(o,a,.77),rot(b,Z,1.47),.037,r.rnd(-1.03,1.34),leaf);
        }
    });
    ac=model([&]{
        block(O,v(.83,.35,.56),Mat(0xdecfb4,Enamel),.021);
        block(v(-.096,-.176,0),v(.54,.012,.536),tire(0x353936),.004);
        for(int j=0;j<7;j++)ring(v(-.096,-.187,0),Y,.05+.031*j,.0056,wire,32,5);
        for(int j=0;j<14;j++)rod(v(-.096,-.191,0),v(-.096+.252*cos(tau*j/14),-.191,.252*sin(tau*j/14)),.0038,ivory,5);
        for(int j=0;j<6;j++)block(v(.293,-.176,-.189+.021*j),v(.134,.012,.008),rubber);
        block(v(.284,-.176,.141),v(.146,.012,.055),red);
    });
}
}
