#include "Models.hpp"
#include "FinishArt.hpp"
namespace alley {
namespace {
const Mat ox=Mat(0x982c1d,WornSteel,1.62,.489,.271),navy=Mat(0x264960,WornSteel,2.81,.47,.36),
    white=Mat(0xf2deb6,Plaster,2.71,.74),blue=paint(0x29605b,1.383),black=tire(0x2b2727),
    brassMetal=brass(0xc09958),glass=window(0x234356),rail=steel(0xa8987e,.35),
    timber=wood(0x935f32,1.353),ivory=Mat(0xf1d597,Glaze),scarlet=Mat(0xd12c16,Straw,.862),
    gold=Mat(0xf0ad27,Enamel,1.52,.478,.48);

// The cross pin stays with the ship. Both cheeks, the rolled lip and the
// nine teeth belong to the existing moving part and share its exact axis.
void linerScoop(Builder& m,V pin,float bow,float deck){
    struct Rib {float y,half,sole,lip;};
    const float top=deck*.86f;
    const Rib sections[]={{pin.y,3.07f,1.46f,2.35f},{20.44f,3.27f,1.77f,top},
                    {22.36f,3.50f,1.89f,top},{23.62f,2.91f,2.06f,top},
                    {24.55f,1.70f,2.35f,top},{bow*1.138f,.46f,2.59f,top}};
    auto edge=[](Rib r,int d){return v(d*r.half,r.y,r.lip);};
    auto keel=[](Rib r,int d){return v(d*(r.half-.17f),r.y,r.sole);};
    V roll=Z*.137f;
    for(size_t i=1;i<std::size(sections);i++){
        Rib a=sections[i-1],b=sections[i];
        m.quad(edge(a,-1),edge(a,1),edge(b,1),edge(b,-1),ox);
        m.quad(keel(a,-1),keel(b,-1),keel(b,1),keel(a,1),navy);
        for(int d:{-1,1}){
            V p=edge(a,d),q=edge(b,d),u=keel(a,d),w=keel(b,d);
            V n=unit(crossp(w-u,p-roll-u))*d;
            if(d<0){std::swap(p,q);std::swap(u,w);}
            m.quad(u,w,q-roll,p-roll,ox,n);
            m.quad(p-roll,q-roll,q,p,brassMetal);
        }
    }
    for(int d:{-1,1}){
        Rib end=d<0?sections[0]:sections[std::size(sections)-1];
        V a=edge(end,d),b=edge(end,-d);
        m.quad(keel(end,d),keel(end,-d),b-roll,a-roll,ox);
        m.quad(a-roll,b-roll,b,a,brassMetal);
        V side=X*d;
        m.at(trans(pin+side*3.18f)*ry(d*pi*.5f),[&]{
            // Keep the bore inside the pin's apothem even between facets.
            m.spin(O,{{.377,-.23},{.629,-.23},{.629,.094}},navy,16);
            m.spin(O,{{.629,.094},{.572,.159},{.377,.159}},brassMetal,16);
            m.block(v(0,.496,.166),v(.199,.111,.053),ivory);
        });
    }
}

void linerBuoy(Builder& m,V center){
    // Sew the white bands into the ring so they can't sink into the red.
    for(int j=0;j<4;j++){
        M part=trans(center)*rx((j-.5f)*pi*.5f);
        m.at(part,[&]{m.ring(O,X,.284,.087,j%2?white:ox,4,5,pi*.5f);});
    }
}

void sternWinch(Builder& m,float deck,float bow){
    // Wound hawser, two cheeks and a fairlead. Readable above the ship's
    // name when the upper decks hide the forward end from the chase camera.
    V p=v(0,-bow+2.53f,deck+.883f);
    Mat line(0xe2af6d,Straw,.84,.73);
    m.block(p-Z*.724f,v(4.13,1.787,.352),blue,.077);
    for(int d:{-1,1}){
        V a=X*d;
        m.block(p+a*1.597f-Z*.342f,v(.337,.818,1.139),navy);
        m.rod(p+a*1.137f,p+a*1.392f,.781f,ox,14,-1,true);
        m.rod(p+a*1.389f,p+a*1.915f,.232f,brassMetal,10,-1,true);
    }
    for(int i=-3;i<3;i++){
        V q=p+X*(i*.383f);
        m.rod(q,q+X*.383f,.56f,i%2?line:line.tint(.82f),12);
    }
    V guide=v(0,-bow+.398f,deck+.245f);
    m.block(guide-Z*.107f,v(1.595,.544,.328),navy);
    m.rod(guide-X*.662f,guide+X*.662f,.154f,brassMetal,10,-1,true);
    m.rod(guide+Z*.189f,p-Y*.527f-Z*.065f,.102f,line,7);
}
}
void Models::watercraft(){
    for(K k:{K::Skiff,K::Junk,K::Tug,K::Launch,K::Dragon,K::Cargo,K::Liner}){
        bool tiny=k==K::Skiff,sail=k==K::Junk,tug=k==K::Tug,paddle=k==K::Launch,dragon=k==K::Dragon,cargo=k==K::Cargo,large=k==K::Liner;
        float l=tiny?5.46f:sail?10.65f:tug?12.1f:paddle?17.52f:dragon?19.77f:cargo?27.63f:44.f;
        float w=tiny?1.83f:sail?3.5f:tug?4.08f:paddle?5.34f:dragon?2.24f:cargo?8.65f:11.83f;
        float deck=tiny?.453f:sail?1.118f:tug?1.33f:paddle?1.83f:dragon?.79f:cargo?1.933f:3.56f;
        float bow=l*.5f,half=w*.5f;
        Mat body=dragon?gold:sail||tiny?timber:paddle?ox:navy;
        auto hull=[&](bool detail){
            int n=detail?30:12;
            auto frame=[&](float u,float r,float h){
                float taper=1-powf(u,4.84f);
                float width=.18f+.835f*powf(std::max(0.f,taper),.94f);
                width*=.764f+.236f*smooth(0,.107,u);
                return v(half*r*width,l*(u-.5f),deck*h+powf(u,4.55f)*deck*.353f*(h>.0f?h:0));
            };
            for(int j=0;j<n;j++){
                float a=float(j)/n,b=float(j+1)/n;
                for(int d:{-1,1}){
                    V2 f[]={{.063,-.619},{.717,-.39},{.92,.069},{.991,.721},{1,.858},{1,1}};
                    for(int i=0;i<5;i++){
                        auto at=[&](float t,int k){return frame(t,f[k].x*d,f[k].y);};
                        V q=at(a,i),r=at(b,i),s=at(b,i+1),p=at(a,i+1);
                        quad(q,r,s,p,i<=1?(tiny||sail?timber.tint(.52):ox):i==3?(dragon?ox:white):body,unit(crossp(r-q,p-q))*d);
                    }
                    if(detail){
                        V u=frame(a,d,1),v0=frame(b,d,1);
                        rod(u,v0,w*.011,dragon?ox:tiny?timber:rail,7);
                        if((large||tug||paddle)&&j%2==0){
                            V pos=frame(a,d,.54);
                            rod(pos-X*d*.05f,pos+X*d*.099f,w*.027,black,10,-1,true);
                            ring(pos+X*d*.099f,X,w*.029,w*.005,brassMetal,12,5);
                        }
                    }
                }
                quad(frame(a,-1,1),frame(a,1,1),frame(b,1,1),frame(b,-1,1),Mat(0xb0845a,Boards,2.834),Z);
                quad(frame(a,-.063,-.62),frame(a,.063,-.62),frame(b,.063,-.62),frame(b,-.063,-.62),navy,-Z);
            }
            for(int j:{0,1}){
                quad(frame(j,-.92,.015),frame(j,.92,.015),frame(j,1,1),frame(j,-1,1),body,j?Y:-Y);
                quad(frame(j,-.717,-.52),frame(j,.717,-.52),frame(j,.92,.015),frame(j,-.92,.015),ox,j?Y:-Y);
            }
            if(tiny){
                for(int i=0;i<11;i++){
                    float x=i*pi/11,y=(i+1)*pi/11;
                    auto roofEnd=[&](float a,int d){return v(.826*cosf(a),d*1.25-.413,deck+.273+1.147*sinf(a));};
                    quad(roofEnd(x,-1),roofEnd(x,1),roofEnd(y,1),roofEnd(y,-1),Mat(0x4c4840,Straw),unit(v(cosf(x),0,sinf(x))));
                    if(detail)for(int d:{-1,1})rod(roofEnd(x,d),roofEnd(y,d),.038,timber,6);
                }
                for(int s:{-1,1})rod(v(-1.046*s,1.09,.437),v(1.123*s,2.07,.786),.041,timber);
                return;
            }
            if(sail){
                for(int mast:{0,1}){
                    float height=mast?7.61:10.41;
                    V a=v(0,mast?2.831:-1.237,deck);
                    rod(a,a+Z*height,.138,timber,10,.081);
                    float f=mast?.34:-.16;
                    auto sailAt=[&](float u,float t){
                        float r=height*(.593f-.29f*t)*u;
                        return a+heading(f+pi*.5)*r+v(0,.791*sinf(pi*u),height*(.138+t*.818)-.261f*u);
                    };
                    for(int j=0;j<9;j++){
                        float t=j/9.f,b=(j+1)/9.f;
                        for(int i=0;i<3;i++){
                            float x=(i-1.5f)/3,y=(i-.5f)/3;
                            quad(sailAt(x,t),sailAt(y,t),sailAt(y,b),sailAt(x,b),Mat(mast?0xc7753b:0xb94828,Straw),unit(v(.231,-1,.178)));
                            rod(sailAt(x,t),sailAt(y,t),.039,timber,5);
                        }
                    }
                    for(int s:{-1,1})rod(a+Z*height*.838f,a+X*s*1.304f-Y*.385,.019,timber,5);
                }
                return;
            }
            if(dragon){
                for(int i=0;i<14;i++){
                    float y=-7.35f+i*1.044f;
                    block(v(0,y,deck+.067),v(1.85,.334,.139),timber,.027*detail);
                    for(int s:{-1,1}){
                        V a=v(.734*s,y,deck+.527),b=v(2.477*s,y-.584,.038);
                        rod(a,b,.042,ox,7);
                        beam(mix(a,b,.67),b,.237,.091,gold,0,Y);
                        if(detail)for(int j=0;j<3;j++)
                            ball(v(1.071*s,y+.226*j,deck*.539),v(.108,.226,.233),j%2?ox:blue,7,4);
                    }
                }
                rod(v(0,-7.71,deck),v(0,-9.66,3.148),.722,gold,14,.213,true);
                for(int i=-3;i<=3;i++){
                    V q=v(0,-9.117,2.41);
                    V d=v(i*.263f,-1.06f,1.1f-.229f*fabs(i));
                    rod(q,q+d,.249,i%2?ox:blue,8,.026,true);
                }
                V start=v(0,7.641,deck);
                V head=v(0,8.857,3.248);
                rod(start,head,.984,ox,14,.728,true);
                for(int i=0;i<6;i++){
                    V q=mix(start,head,i*.171f);
                    ball(q-Y*.599f,v(.844,.451,.268),i%2?gold:blue,10,5);
                }
                ball(head,v(.989,1.013,.884),gold,detail?24:10,detail?12:6);
                ball(head+Y*.981f,v(.624,.795,.428),gold,16,6);
                ball(head+v(0,1.09,-.421),v(.746,.873,.294),ox,15,7);
                for(int s:{-1,1}){
                    V eye=head+v(.652*s,.579,.273);
                    ball(eye,.332,ivory,14,7);
                    ball(eye+v(.132*s,.221,.083),.183,black,11,6);
                    ball(eye+v(.178*s,.334,.14),.068,white,7,5);
                    rod(eye+v(0,-.967,.27),eye+v(.337*s,-1.707,1.386),.173,ivory,9,.017,true);
                    rod(eye+v(.128*s,-1.294,.908),eye+v(.711*s,-1.399,1.33),.117,ivory,9,.022,true);
                    line({head+v(.416*s,1.507,.128),head+v(1.239*s,1.56,.277),head+v(1.897*s,1.918,.518),head+v(1.662*s,2.187,.937)},.049,gold,6);
                    ball(head+v(.313*s,1.619,.177),.132,blue,9,5);
                }
                if(detail)jaw(head+v(0,1.606,-.17),1.211,.322,6,true);
                cyl(v(0,5.24,1.452),.831,1.292,ox,15);
                cyl(v(0,5.24,2.107),.873,.133,ivory,17);
                return;
            }
            // Aft wheelhouse on the barge, stepped promenades on the passenger ships.
            int decks=cargo?1:tug?1:large?3:2;
            float cabHeight=large?2.458f:tug?1.913f:1.613f;
            for(int i=0;i<decks;i++){
                float length=l*(cargo?.221f:tug?.483f:.732f-i*.097f);
                float width=w*(tug?.671f:.815f-i*.041f);
                float y=cargo?-l*.334f:(i-.65f)*l*.045f;
                float z=deck+.093f+i*cabHeight;
                auto cabin=[&](V p,V dims,Mat m){
                    if(detail)shell(p,dims,.287,.044,m,4);
                    else block(p,dims,m);
                };
                cabin(v(0,y,z+.494*cabHeight),v(width,length,cabHeight),white);
                cabin(v(0,y,z+.967*cabHeight),v(width+.47,length+.421,.236),i%2?ox:blue);
                int windows=large?13-i*2:tug?4:cargo?3:7;
                for(int side:{-1,1}){
                    float pitch=length/windows;
                    for(int j=0;j<windows;j++){
                        V q=v(side*width*.5,y+(j+.5f)*pitch-.5f*length,z+cabHeight*.581);
                        // Keep each berth on its own circuit while the vessel
                        // turns. Both levels of detail use the same pane ID.
                        finishart::field(*this,q,v(.111,pitch*.742,cabHeight*.423),glass.edge(1.f),
                                         3*i+2*j+(side>0),false,detail?.048:0,true);
                    }
                    for(int j=-1;j<=1;j++){
                        V at=v(j*width*.271,y+side*length*.5,z+cabHeight*.581);
                        finishart::field(*this,at,v(width*.229,.122,cabHeight*.441),glass.edge(1.f),
                                         4+i+2*j+(side>0),false,detail?.038:0);
                        if(detail){
                            V stile=at+Y*(.067f*side);
                            block(stile,v(.039f,.028f,.434f*cabHeight),rail);
                            block(stile-Z*(.238f*cabHeight),v(width*.24f,.071f,.055f),brassMetal);
                        }
                    }
                    if(detail&&side<0){
                        V foot=v(0,y-length*.5f-.172f,z);
                        for(int k=-2;k<=2;++k){
                            V bottom=foot+X*(.209f*width*k);
                            rod(bottom,bottom+Z*.568f,.023f,rail,6);
                        }
                        for(float h:{.22f,.567f}){
                            V a=foot+Z*h,u=X*(.421f*width);
                            rod(a-u,a+u,h>.3f?.031f:.019f,h>.3f?brassMetal:rail,7);
                        }
                        if(i==0){
                            V hub=foot+v(0,-.051f,.329f);
                            ring(hub,Y,.254f,.078f,ox,20,6);
                            for(int k=0;k<4;++k)
                                this->at(trans(hub)*ry(tau*k*.25f),[&]{ring(O,Y,.254f,.085f,ivory,3,6,.432f);});
                        }
                    }
                    if(detail){
                        for(float h:{.31f,.55f,.837f}){
                            float x=(width*.5f+.185f)*side;
                            rod(v(x,y-length*.49,z+h),v(x,y+length*.49,z+h),.021,rail,6);
                        }
                        for(int q=0;q<windows*2;q++){
                            V at=v((width*.5+.185f)*side,y+(q+.17f)*pitch*.5-.5*length,z);
                            rod(at,at+Z*.858,.031,rail,7);
                            if(q%5==0){
                                if(large)linerBuoy(*this,at+Z*.617f);
                                else{
                                    ring(at+Z*.617,X,.284,.087,ox,14,5);
                                    ring(at+Z*.617,X,.287,.069,white,14,5,pi*.5);
                                }
                            }
                        }
                    }
                }
            }
            if(cargo){
                int colors[]={0x914b3b,0x48657b,0x9e5033,0xc99543,0x336457,0xd1b88b};
                for(int i=-1;i<=1;i++)for(int j=0;j<3;j++)for(int k=0;k<2;k++){
                    if(i==1&&j==2&&k)continue;
                    V c=v(i*2.307,-3.078+j*5.312,deck+1.242+k*2.307);
                    Mat hue=Mat(colors[(i+4*j+3*k+6)%6],WornSteel,3.672,.67);
                    block(c,v(2.261,5.247,2.242),hue,.061*detail);
                    if(detail)for(int h=-7;h<=7;h++)block(c+Y*h*.309f,v(2.293,.101,2.124),hue.tint(.869f));
                }
                return;
            }
            float cap=deck+cabHeight*decks;
            for(int d=0;d<(large?2:1);d++){
                V a=v(0,l*(large?-.121+d*.231:tug?-.145:-.12),cap);
                float r=large?1.517f:tug?.461f:.674f;
                float h=large?4.753f:tug?2.442f:3.21f;
                for(int j=0;j<5;j++){
                    V c=Z*(h*j*.20f)-Y*(h*j*.016f);
                    rod(a+c,a+c+Z*(h*.2f)-Y*(h*.016f),r,j==4?black:j==2?white:ox,detail?22:9,-1,true);
                }
                if(detail)ring(a+Z*h-Y*h*.08f,unit(Z-Y*.08f),r,r*.076f,black,21,6);
                if(detail)streak(a+v(0,-r-.16,h*.44),X*r*1.192f,Z*r*1.63f,Mat(0xffd070,BoltPaint));
            }
            for(int j:{-1,1}){
                V mast=v(0,(large?.369:.368)*l*j,deck+.087);
                float high=large?13.11f:tug?3.517f:6.446f;
                rod(mast,mast+Z*high,.097,brassMetal,9,.044,true);
                rod(mast+Z*high*.771-X*w*.232,mast+Z*high*.771+X*w*.232,.069,brassMetal,7);
                for(int s:{-1,1})rod(mast+Z*high*.728f,mast+X*w*.29*s,.019,rail,5);
                V flag=mast+Z*high;
                tri(flag,flag-Z*high*.166f,flag+v(.333,-high*.303,-high*.098),scarlet);
                if(detail)for(int side:{-1,1}){
                    V q=flag;
                    for(int n=1;n<=12;n++){
                        float t=n/12.f;
                        V a=mix(flag,v(.326*side*w,0,cap+.48),t)-Z*(t*(1-t)*high*.206f);
                        rod(q,a,.012,rail,5);
                        tri(q,a,mix(q,a,.45)-Z*(high*.05f),n%3?scarlet:gold);
                        q=a;
                    }
                }
            }
            if(large){
                if(detail){
                    sternWinch(*this,deck,bow);
                    V pin=v(0,bow*.832f,deck*.531f);
                    rod(pin-X*3.44f,pin+X*3.44f,.391f,rail,16,-1,true);
                }
                for(int j:{-1,1}){
                    // One plate on the detailed transom. Preserve the far mesh.
                    if(!detail||j<0){
                        block(v(0,-bow-.062,deck*.556),v(7.682,.2,1.991),navy);
                        letteringPanel(v(0,-bow-.174,deck*.596),X*5.618f,Z*1.407f,ClockFace,0x214c64);
                    }
                    for(int n=0;n<4;n++){
                        V p=v(j*half*.856,-10.72+n*5.141,deck+4.457);
                        ball(p,v(.741,2.331,.637),ox,12,6);
                        ball(p+Z*.331,v(.627,2.21,.418),white,11,5);
                        rod(p+Z*1.612,p+X*(-j*1.46)+Z*1.66,.059,rail,6);
                        for(float y:{-.964f,.964f})rod(p+Y*y,p+Y*y+Z*1.687,.047,rail,6);
                    }
                }
            }
            if(detail&&(large||paddle)){
                for(int d:{-1,1})for(int j=0;j<9;j++){
                    if(large){
                        // Odd stations sit between the portholes. Hang each tyre
                        // from the local rail and follow the narrowing bow.
                        float u=(7.f+2.f*j)/n;
                        V along=unit(xy(frame(u+1.f/n,d,1)-frame(u-1.f/n,d,1)));
                        V normal=crossp(along,Z)*d;
                        V q=frame(u,d*.991f,.721f)+normal*.078f;
                        ring(q,normal,.70f,.113f,black,12,5);
                        for(int side:{-1,1})
                            rod(q+along*(.302f*side)+Z*.623f,frame(u+.009f*side,d,1),.043f,rail,5);
                        continue;
                    }
                    V q=v(half*.96*d,(j-4)*l*.067,deck*.861);
                    ring(q,X,w*.067,w*.017,tire(),14,5);
                }
            }
        };
        objectID[int(k)]=model([&]{hull(true);});
        distantID[int(k)]=model([&]{hull(false);});
        Body hero=large?Body::Liner:paddle?Body::Launch:dragon?Body::Dragon:Body::Case;
        if(hero!=Body::Case){
            Rig& b=rig[int(hero)];
            b.length=l;b.base=objectID[int(k)];b.farID=distantID[int(k)];
            b.pivot=v(0,bow*.832f,deck*.531f);
            b.lid=model([&]{
                if(dragon){
                    ball(v(0,9.83,2.21),v(.941,1.342,.31),gold,18,8);
                    jaw(v(0,10.732,2.473),1.372,.47,7,false,.31);
                }else{
                    if(large)linerScoop(*this,b.pivot,bow,deck);
                    else shell(v(0,bow*.934,deck*.693),v(w*.593,l*.204,deck*.334),w*.162f,.141,ox);
                    jaw(v(0,bow*1.071,deck*.824),w*.512,deck*.436,9,false,w*.12);
                }
            });
        }
    }
}
}

