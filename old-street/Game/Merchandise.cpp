#include "Models.hpp"
namespace alley {
namespace {
const Mat tin=steel(0xbdae96,.42),dark=steel(0x565045,.44),red=lacquer(0xaa3825,.46),honey=brass(0xe1af66),
 cream=Mat(0xf5d797,Straw,.97,.74),jade=paint(0x326b5f,.89),oak=wood(0xc0864b,.7),
 walnut=wood(0x865334,.84),ivory=lacquer(0xefd4aa,.42),black=tire(0x322822);
}
void Models::buildGoods(){
    auto add=[&](K k,auto emit){
        objectID[int(k)]=model([&]{emit(true);});
        distantID[int(k)]=model([&]{emit(false);});
    };
    add(K::Pail,[&](bool detail){
        spin(O,{{0,0},{.136,.0},{.188,.417},{.172,.424},{.137,.01},{0,.018}},Mat(0x9e9a88,WornSteel,.72,.57,.46),detail?20:8);
        if(detail){
            ring(Z*.416,Z,.184,.013,tin,21,6);
            ring(Z*.01,Z,.144,.009,tin,18,5);
            ring(Z*.342,Y,.178,.007,dark,18,5,pi);
            rod(v(-.07,0,.518),v(.07,0,.518),.019,walnut,11,-1,true);
            for(float x:{-.171f,.171f})ball(v(x,0,.342),.022,tin,9,5);
        }
    });
    // Each melon is one closed skin. Slot 0 is a free melon, 1..10 are on
    // the bed, 11..14 lift off on the first bite (Game::spillMarket).
    constexpr float pitch=.381f,rowPitch=.414f,bed=.901f,top=1.18f;
    auto melon=[&](V p,bool detail,int slot=0){
        if(!detail){
            ball(p,v(.191,.225,.191),Mat(0x548234,Skin,.97,.417),7,4);
            return;
        }
        const int around=slot?10:30,rows=slot?4:10;
        const float phase=slot*2.37f;
        const V radii=v(.191f,slot&&slot<=10?rowPitch*.5f:.225f,.191f);
        for(int j=0;j<=rows;j++){
            float t=float(j)/rows;
            float y=j==0?-1.f:j==rows?1.f:-cosf(pi*t);
            float r=sqrtf(std::max(0.f,1.f-y*y));
            for(int i=0;i<=around;i++){
                float a=tau*(i%around)/around;
                float wave=.108f*sinf(13.2f*t+phase)+.051f*sinf(27*t+phase+a*3);
                float u=a+wave*sinf(a);
                V n=v(-sinf(u)*r,y,cosf(u)*r);
                // At each diagonal support share a point halfway between
                // centres. No vertical shift when the upper layer scatters.
                if(slot&&(j&1)&&(i%5==1||i%5==4)){
                    n=v(copysignf(pitch*.25f,n.x),copysignf(rowPitch*.25f,n.y),
                        copysignf((top-bed)*.5f,n.z))/radii;
                }
                float stripe=.47f+.43f*cosf(5*a)+.095f*sinf(phase+3*a+19*t);
                // Section.inc classifies rind by green > red. This must also
                // hold at the field spot, which is deliberately yellow-green.
                int dye=blend(0x205331,0x90b44b,clamp(stripe));
                float field=smooth(.71f,.966f,dotp(n,v(.52f,-.47f,-.714f)));
                dye=blend(dye,0xa5ad54,field*.78f);
                if(j==0||j==rows)dye=j?0x6c8c35:0x536f2b;
                float ao=slot?.79f+.21f*smooth(-.79f,.22f,n.z):1.f;
                auto k=vertex(p+n*radii,unit(n/radii),uv(2.f*i/around,-t),Mat(dye,Skin,1,.548f),ao);
                if(!i||!j)continue;
                auto prev=k-around-1;
                if(j==1)triI(prev-1,k-1,k);
                else if(j==rows)triI(prev-1,k,prev);
                else quadI(prev-1,k-1,k,prev);
            }
        }
    };
    add(K::Melon,[&](bool detail){melon(Z*.191f,detail);});
    add(K::Pineapple,[&](bool detail){
        ball(v(0,0,.196),v(.151,.148,.196),Mat(0xe9a438,Skin),detail?15:7,detail?11:5);
        if(detail){
            for(int i=0;i<8;i++)for(int j=0;j<8;j++){
                V a=heading(j*pi*.25f+i*.294f);
                V q=a*(.148f*sinf((i+1)*pi/9))+Z*(.19f+.19f*cosf((i+1)*pi/9));
                // The lowest eyes rest against the skin, above the flat foot.
                if(i==7)q=a*.083f+Z*.034f;
                ball(q,v(.029,.028,.031),Mat((i+j)%3==1?0xb88127:0xcb8a1d,Skin),6,3);
            }
            for(int i=0;i<16;i++)blade(Z*.344f,heading(i*2.41f)*(.03f+.008f*i)+Z*(.276f-.01f*i),.045,i*.64f,Mat(0x66863e,Leaf));
        }else ball(v(0,0,.424),v(.086,.086,.141),Mat(0x506c2b),6,4);
    });
    add(K::Parcel,[&](bool detail){
        block(v(0,0,.161),v(.51,.409,.322),Mat(0xb48a59,Straw,.37,.87),detail?.015:0);
        for(int d:{-1,1})block(v(.139*d,0,.163),v(.037,.418,.331),cream);
        if(detail){
            block(v(0,-.088,.163),v(.514,.041,.331),cream);
            block(v(0,0,.329),v(.17,.124,.003),Mat(0xf6e5bb));
            for(int i=0;i<4;i++)block(v(.011,.025-i*.021,.331),v(.103,.009,.002),jade);
        }
    });
    add(K::Can,[&](bool detail){
        cyl(Z*.145,.097,.286,red,detail?22:8,detail?.017:.0);
        if(detail){
            for(float z:{.024f,.271f})ring(Z*z,Z,.094,.006,tin,24,5);
            cyl(Z*.29,.083,.009,tin,19,.002);
            ring(Z*.297,Z,.023,.006,dark,14,6);
            streak(v(0,-.098,.14),X*.112f,Z*.24f,cream);
        }
    });
    for(bool tall:{false,true})add(tall?K::Chair:K::Stool,[&](bool detail){
        Mat slat=detail?wood(tall?0x925936:0xb08347,.831):oak;
        for(int i:{-1,1})for(int j:{-1,1}){
            V foot=v(.218*i,.191*j,.009);
            float height=tall&&j==1?.933f:.436f;
            rod(foot,v(.178*i,.139*j,height),.028,slat,detail?10:5,.023,true);
        }
        block(Z*.451,v(.51,.436,.07),slat,detail?.019:0);
        if(detail){
            for(int j=-2;j<3;j++)block(v(0,.076*j,.49),v(.482,.069,.011),oak,.003);
            for(int d:{-1,1})rod(v(.209*d,-.174,.162),v(.209*d,.174,.162),.017,walnut);
        }
        if(tall){
            for(int j=0;j<3;j++)block(v(0,.173,.693+j*.098),v(.49,.04,.071),slat,.006*detail);
        }
    });
    add(K::Hydrant,[&](bool detail){
        int n=detail?16:7;
        spin(O,{{0,0},{.195,0},{.195,.151},{.142,.159},{.142,.844},{.177,.86},{.144,.941},{0,1.015}},red,n);
        rod(v(-.292,0,.586),v(.292,0,.586),.117,dark,n,-1,true);
        if(detail){
            for(float z:{.17f,.79f,.836f})ring(Z*z,Z,.151,.019,red,n,6);
            for(int d:{-1,1}){
                rod(X*(d*.266)+Z*.586,X*(d*.323)+Z*.586,.142,red,13,-1,true);
                rod(X*(d*.31)+Z*.586,X*(d*.376)+Z*.586,.065,honey,6,-1,true);
            }
            cyl(Z*1.013,.073,.083,tin,6);
        }
    });
    add(K::Marker,[&](bool detail){
        block(Z*.029,v(.414,.414,.06),black,.012*detail);
        for(int j=0;j<5;j++)rod(Z*(.051+j*.121),Z*(.051+(j+1)*.121),.172-j*.028,
            j%2==0?lacquer(0xd54816,.59):ivory,detail?14:7,.172-(j+1)*.028,j==4);
    });
    add(K::Scale,[&](bool detail){
        block(Z*.073,v(.55,.693,.131),jade,.013*detail);
        block(Z*.153,v(.47,.61,.064),tin,.013*detail);
        rod(v(0,.287,.061),v(0,.287,.971),.033,dark,7);
        at(trans(v(0,.217,.97))*rx(pi*.5f),[&]{
            cyl(O,.282,.16,jade,detail?26:9);
            cyl(Z*.091,.25,.031,ivory,detail?25:9);
            if(detail){
                for(int i=0;i<25;i++)at(rz(i*tau/25),[&]{block(v(0,.211,.109),v(.011,.034,.006),black);});
                beam(Z*.124,v(.118,.13,.124),.012,.016,red);
                cyl(Z*.13,.022,.016,honey,12);
            }
        });
    });
    add(K::Wheel,[&](bool detail){
        ring(Z*.123,Z,.232,.111,tire(),detail?28:12,detail?9:4);
        if(detail)for(int j=0;j<24;j++)at(rz(j*tau/24),[&]{block(v(0,.334,.117),v(.05,.033,.132),tire(0x3b3631),.005);});
    });
    auto stand=[&](bool detail,bool loose=false){
        // Keep the underside at .4985. Bring the bed up to the lower fruit
        // (.901 - .191), including the version left after the first bite.
        if(detail)block(Z*.60425f,v(2.116,1.031,.2115),wood(0x976139,.74f));
        else block(Z*.596,v(2.116,1.031,.195),oak);
        for(float side:{-1.f,1.f}){
            for(float end:{-1.f,1.f})block(v(.95*side,.46*end,.255),v(.095,.096,.546),walnut);
            block(v(1.013*side,0,.794),v(.086,1.04,.271),oak,.008*detail);
            if(side<0){
                block(v(0,-.493,.751),v(1.993,.058,.236),walnut);
                continue;
            }
            // The street sees +Y. Tile the face of the existing rail so the
            // paint splits with the wood, including on the opened stand.
            const V c=v(0,.493,.751),h=v(1.993,.058,.236)*.5f;
            V l=c-h,r=c+h;
            auto face=[&](float x,float z){return v(x,r.y,z);};
            auto strip=[&](float x0,float x1,Mat m){
                if(x0>x1)std::swap(x0,x1);
                quad(face(x0,l.z),face(x0,r.z),face(x1,r.z),face(x1,l.z),m,Y);
            };
            for(float s:{-1.f,1.f}){
                V u=c+X*(s*h.x),w=c+Z*(s*h.z),x=X*h.x,y=Y*h.y,z=Z*h.z;
                quad(u-y-z,u+y-z,u+y+z,u-y+z,walnut,X*s);
                quad(w-x-y,w+x-y,w+x+y,w-x+y,walnut,Z*s);
            }
            quad(l,v(r.x,l.y,l.z),v(r.x,l.y,r.z),v(l.x,l.y,r.z),walnut,-Y);
            Mat wash=wood(0xe5bd7d,.84f),leaf=wood(0x2b6748,.84f);
            for(float s:{-1.f,1.f}){
                strip(.89f*s,r.x*s,walnut);
                strip(.84f*s,.89f*s,leaf);
                strip(.376f*s,.84f*s,walnut);
                strip(.258f*s,.376f*s,wash);
            }
            if(!detail){strip(-.258f,.258f,wash);continue;}
            // A hand-painted cross section. The three pips are inset into
            // the flesh rather than placed on a second floating surface.
            Mat flesh=wood(0xc7432b,.84f),pith=wood(0xf8da9d,.84f);
            constexpr float curve[]={.039f,.097f,.142f,.177f,.191f,.188f,.173f,.14f,.096f,.039f};
            for(int k=0;k<9;k++){
                float a=.516f*k/9-.258f,b=.516f*(k+1)/9-.258f;
                auto band=[&](float u,float w,Mat m){
                    auto p=[&](float x,float f,float d){return face(x,.84f-f*d);};
                    quad(p(a,u,curve[k]),p(b,u,curve[k+1]),p(b,w,curve[k+1]),p(a,w,curve[k]),m,Y);
                };
                quad(face(a,.84f),face(a,r.z),face(b,r.z),face(b,.84f),wash,Y);
                if(k==2||k==4||k==6){
                    band(0,.24f,flesh);
                    V left=face(a,.84f-.24f*curve[k]),right=face(b,.84f-.24f*curve[k+1]);
                    V down=face(a,.84f-.50f*curve[k]),end=face(b,.84f-.50f*curve[k+1]);
                    V tip=mix(down,end,.5f),p=mix(left,right,.29f),q=mix(left,right,.71f);
                    quad(left,p,tip,down,flesh,Y);tri(p,q,tip,walnut.tint(.47f),Y);
                    quad(q,right,end,tip,flesh,Y);
                    band(.50f,.73f,flesh);
                }else band(0,.73f,flesh);
                band(.73f,.83f,pith);
                band(.83f,1,leaf);
                quad(face(a,l.z),face(a,.84f-curve[k]),face(b,.84f-curve[k+1]),face(b,l.z),wash,Y);
            }
        }
        for(int i=0;i<5;i++)for(int j=0;j<2;j++){
            V p=v((i-2)*pitch,(j-.5f)*rowPitch,bed);
            melon(p,detail,1+i*2+j);
        }
        if(!loose)for(int i=0;i<4;i++)melon(v((i-1.5f)*pitch,0,top),detail,11+i);
        if(detail){
            // Retain the old -Y extremum for the cut planes. Return the four
            // edges of the lettering into the rail and bed behind it.
            V c=v(0,-.533,.725),x=X*.781f,z=Z*.297f;
            letteringPanel(c,x,z,FruitShop,0x32594a);
            V corners[]={c-(x+z)*.5f,c+(x-z)*.5f,c+(x+z)*.5f,c-(x-z)*.5f};
            for(int k=0;k<4;k++){
                V a=corners[k],b=corners[(k+1)%4],d=Y*.024f;
                quad(a,a+d,b+d,b,oak);
            }
            quad(corners[3]+Y*.024f,corners[2]+Y*.024f,corners[1]+Y*.024f,corners[0]+Y*.024f,walnut,Y);
        }
    };
    add(K::Stand,stand);
    openStand=model([&]{stand(true,true);});
    pickups[FallenMelon]=objectID[int(K::Melon)];
    add(K::Parasol,[&](bool detail){
        cyl(Z*.059,.235,.121,stone(),9);
        rod(O,Z*2.39,.041,walnut,8);
        // Keep the same stripe seams on both sides of the detail switch.
        constexpr int n=16;
        if(detail)spin(O,{{.04f,1.786f},{.081f,1.815f},{.081f,1.852f},{.04f,1.878f}},honey,8);
        for(int i=0;i<n;i++){
            V a=heading(i*tau/n)*1.524f+Z*1.961f,b=heading((i+1)*tau/n)*1.524f+Z*1.961f;
            V apex=Z*2.413f;
            Mat hue=i%2?cream:Mat(0xce4722,Straw);
            tri(apex,b,a,hue);
            // A continuous sewn edge. Fan the valance down from its corners
            // to avoid a T-junction along the loaded edge of the panel.
            V l=a-Z*.077f,r=b-Z*.077f,m=(a+b)*.5f-Z*.183f;
            if(!detail){
                tri(a,b,m,hue);tri(a,m,l,hue);tri(b,r,m,hue);
                continue;
            }
            const V hem[]={l,mix(a,b,.21f)-Z*.154f,m,mix(a,b,.79f)-Z*.154f,r};
            const V welt=Z*.026f;
            Mat binding=i%2?Mat(0xb7522d,Straw):cream;
            tri(a,b,m+welt,hue);
            for(int k=0;k<4;k++){
                V u=hem[k],w=hem[k+1];
                tri(k<2?a:b,w+welt,u+welt,hue);
                quad(u+welt,w+welt,w,u,binding);
            }
            V hub=apex-Z*.021f,end=a-Z*.011f;
            rod(hub,end,.012,walnut,6);
            if(!(i&1))rod(Z*1.832f,mix(hub,end,.54f),.013f,walnut,4);
        }
        ball(Z*2.431,.069,tin,10,6);
    });
    add(K::Lamp,[&](bool detail){
        cyl(Z*.232,.161,.471,dark,10);
        rod(O,Z*4.129,.077,dark,10,.046);
        rod(Z*4.126f,v(0,-.632,4.309),.047,dark,8);
        ball(v(0,-.68,4.219),v(.185,.421,.136),jade,detail?14:7,detail?8:4);
        ball(v(0,-.68,4.145),v(.159,.379,.109),ivory,detail?14:7,detail?8:4);
        if(detail)for(float z:{.47f,.52f,3.889f})ring(Z*z,Z,.083,.028,tin,12,6);
    });
    add(K::Barrel,[&](bool detail){
        cyl(Z*.49,.327,.98,Mat(0x497372,WornSteel,.673),detail?17:8);
        if(detail)for(float z:{.021f,.275f,.719f,.968f})ring(Z*z,Z,.333,.024,dark,21,6);
    });
    add(K::Drum,[&](bool detail){
        for(int s:{-1,1})for(int t:{-1,1})block(v(.206*s,.206*t,.209),v(.062,.062,.418),walnut);
        spin(O,{{0,.289},{.349,.289},{.411,.572},{.36,.902},{0,.902}},red,detail?18:8);
        cyl(Z*.909,.347,.033,cream,detail?18:8);
        if(detail)for(int j=0;j<14;j++)ball(heading(j*tau/14)*.381f+Z*.831f,.029,honey,7,4);
    });
    add(K::BoatCrate,[&](bool detail){
        block(Z*.312,v(1.366,.862,.613),jade,.027*detail);
        block(Z*.561,v(1.289,.833,.172),Mat(0x70472e));
        if(detail){
            for(int i=-3;i<=3;i++)ball(v(.161*i,0,.612),v(.089,.327,.078),steel(0xb1b3a5),9,6);
            for(int s:{-1,1})for(int j=0;j<3;j++)block(v(0,s*.43,.27+j*.161),v(1.38,.042,.112),jade);
        }
    });
    for(K k:{K::Kiosk,K::News})add(k,[&](bool detail){
        bool tea=k==K::Kiosk;
        Mat color=tea?jade:red;float w=tea?3.24f:2.68f,l=tea?2.52f:2.21f;
        block(Z*.543,v(w,l,1.087),color,.021*detail);
        block(Z*1.083,v(w+.121,l+.14,.146),oak,.021*detail);
        for(int d:{-1,1})for(int s:{-1,1})block(v((w*.5-.103)*s,(l*.5-.109)*d,1.811),v(.114,.121,1.64),walnut);
        block(v(0,l*.5,1.81),v(w,.128,1.38),color);
        block(Z*2.48,v(w+.286,l+.211,.366),color,.023*detail);
        roof(Z*2.776,w+.56,l+.669,.48,tea?0x545945:0x74503c,false);
        // The counter ends at 1.156. Sink each base slightly into its support.
        constexpr float deck=1.149f;
        if(tea){
            // A light kettle against the shaded wall. Keep its open handle in the far mesh.
            V pot=v(-.9,-.89,deck);
            V root=pot+v(.251,-.022,.199),elbow=pot+v(.492,-.049,.303),lip=pot+v(.644,-.071,.541);
            ring(pot+Z*.504f,Y,.318,.044,honey,detail?20:8,detail?6:4);
            rod(root,elbow+unit(elbow-root)*.032f,.117,ivory,detail?11:5,.077,detail);
            if(detail){
                spin(pot,{{0,0},{.189,0},{.196,.034},{.312,.103},{.356,.224},{.332,.351},
                    {.248,.425},{.175,.441},{0,.441}},ivory,16);
                spin(pot,{{0,.431},{.208,.431},{.213,.459},{.148,.504},{.061,.523},{0,.523}},red,14);
                ball(pot+Z*.548f,v(.063,.063,.048),honey,10,5);
                at(along(elbow,lip),[&]{
                    float h=len(lip-elbow)*.5f;
                    spin(O,{{0,-h-.032f},{.084,-h-.032f},{.052,h-.058f},{.073,h-.021f},
                        {.073,h},{.048,h},{.036,h-.053f}},ivory,10);
                    spin(O,{{.036,h-.053f},{0,h-.053f}},dark,10);
                });
            }else{
                spin(pot,{{.192,0},{.353,.185},{.328,.348},{.206,.438}},ivory,6);
                spin(pot,{{.206,.438},{.151,.502},{0,.546}},red,6);
                rod(elbow,lip,.081,ivory,5,.064);
            }
            V tray=v(.935,-.824,deck);
            block(tray+Z*.034f,v(.728,.461,.068),walnut,.016*detail);
            for(int side:{-1,1}){
                V cup=tray+v(side*.197,-side*.056,.062);
                if(detail){
                    // The red rim and tea share edges with the cup for sealed cuts.
                    spin(cup,{{0,0},{.076,0},{.081,.037},{.134,.119},{.144,.165}},ivory,10);
                    spin(cup,{{.144,.165},{.147,.188},{.124,.19}},red,10);
                    spin(cup,{{.124,.19},{.113,.144}},ivory,10);
                    spin(cup,{{.113,.144},{0,.144}},lacquer(walnut.col,.42),10);
                }else spin(cup,{{.078,0},{.145,.185},{0,.162}},ivory,5);
            }
            V light=v(w*.41,-l*.5-.09,2.006);
            if(detail)lantern(light,.666,true);
            else spin(light,{{0,-.204},{.169,-.095},{.166,.099},{.041,.198},{.014,.319}},red,6);
        }else{
            // Lean two folded editions in the wooden ledge. The ink has no lettering.
            V ledge=v(.474,-.708,deck);
            block(ledge+Z*.034f,v(.838,.436,.068),walnut);
            at(trans(ledge+v(.013,-.114,.063))*rz(-.093)*rx(-.32),[&]{
                block(v(0,0,.211),v(.619,.071,.436),cream);
                block(v(0,-.036,.351),v(.515,.012,.062),red);
                if(detail){
                    block(v(-.066,.058,.239),v(.621,.058,.514),ivory);
                    block(v(-.148,-.036,.196),v(.217,.012,.173),jade);
                    for(int i=0;i<3;i++)block(v(.136,-.036,.246-i*.054),v(.247-.028*i,.012,.021),dark);
                }
            });
            if(detail)block(ledge+v(0,-.189,.079),v(.816,.055,.133),oak);
            // Two returnable soda bottles sit behind the low front rail of their carrier.
            V carrier=v(-.53,-.754,deck);
            block(carrier+Z*.042f,v(.95,.493,.084),walnut);
            if(detail){
                for(int s:{-1,1})block(carrier+v(.45*s,0,.124),v(.047,.487,.231),oak);
                block(carrier+v(0,-.225,.142),v(.924,.041,.132),jade);
            }
            auto soda=[&](V offset,float size,Mat glass,Mat cap){
                at(trans(carrier+offset)*scale(size),[&]{
                    int n=detail?12:6;
                    if(detail)spin(O,{{0,0},{.113,0},{.135,.037},{.133,.244}},glass,n);
                    else spin(O,{{.133,0},{.133,.244}},glass,n);
                    spin(O,{{.133,.244},{.133,.352}},ivory,n);
                    if(detail){
                        spin(O,{{.133,.352},{.133,.388},{.126,.444},{.069,.518},
                            {.052,.641},{.056,.718},{0,.718}},glass,n);
                        cyl(Z*.722,.069,.043,cap,10);
                    }else spin(O,{{.133,.352},{.062,.511},{.061,.726},{0,.726}},glass,n);
                });
            };
            soda(v(-.26,.129,.077),.742,lacquer(honey.col,.42),tin);
            soda(v(.28,-.047,.077),1,lacquer(jade.col,.42),red);
        }
        if(detail)letteringPanel(v(0,-l*.5-.11,2.483),X*(tea?.422f:1.323f),Z*.341,tea?Tea:Soda,tea?0x38604c:0x812a19);
    });
    for(auto pair:std::array<std::pair<K,int>,4>{{{K::Pot,treePot},{K::Bike,bike},{K::Box,crate},{K::Flask,thermos}}}){
        objectID[int(pair.first)]=pair.second;
        distantID[int(pair.first)]=model([&]{
            switch(pair.first){
                case K::Bike:
                    for(float d:{-1.f,1.f})ring(v(.533*d,0,.321),Y,.291,.033,tire(),12,4);
                    line({v(-.53,0,.32),v(-.134,0,.82),v(.353,0,.779),v(.533,0,.32)},.039,jade,5);
                    rod(v(.32,-.297,.896),v(.32,.297,.896),.031,black,5);break;
                case K::Box:block(Z*.18,v(.672,.512,.364),oak);break;
                case K::Pot:cyl(Z*.134,.171,.268,red,7);ball(Z*.459,v(.186,.189,.241),Mat(0x597731),7,4);break;
                default:cyl(Z*.227,.086,.454,jade,7);break;
            }
        });
    }
}
}
