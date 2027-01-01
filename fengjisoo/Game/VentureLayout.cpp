#include "Venture.hpp"
#include "VentureFrame.hpp"
namespace alley::venture {
void State::layout(){
    using P=Part;
    props.clear();props.reserve(482);bits.clear();bits.reserve(144);
    for(int n=0;n<stations;n++){
        Stop& bayState=stops[n];bayState={};
        bayState.hook.fill(-1);bayState.first=int(props.size());
        auto& h=bayState.hook;
        // X and Y coordinates locate the base. The authored piles touch
        // exactly, including after their local axis rotates on the remix.
        float side=second?-1.f:1.f;
        auto make=[&](P part,float x,float y,float height=0,uint32_t flags=0,float yaw=0,float scale=1.f){
            auto& data=type(part);
            Prop b;b.part=part;b.zone=n;b.hp=data.bites;b.flags=flags;b.norm=scale;
            b.span=data.size*(scale*.5f);b.radius=len(b.span);
            b.at=b.initial=here(n,x*side,y,height+b.span.z);
            b.axes=pose(O,yaw*side);
            b.weight=data.grams*scale*scale*scale;
            props.push_back(b);
            return int(props.size())-1;
        };
        auto place=[&](P what,int parent,float x,float y,float gap=0,float yaw=0,float scale=1.f,uint32_t bits=0){
            int index=make(what,0,0,0,Rests|Cargo|bits,yaw,scale);
            auto& item=props[index];auto& base=props[parent];
            item.parent=parent;item.local=v(x*side,y,base.span.z+item.span.z+gap);
            item.at=item.initial=base.toWorld(item.local);item.axes=base.axes*item.axes;
            return index;
        };
        auto hidden=[&](int base,P what,int count){
            for(int j=0;j<count;j++){
                int id=make(what,0,0,0,Stowed|Secret|Cargo,.7f*j);
                auto& b=props[id];b.parent=base;
                b.initial=b.at=props[base].at+v((j%3-1)*.154f,-.11f,(j/3)*.217f);
            }
        };
        auto support=[&](int i,int group){
            props[i].slot=group;props[i].flags|=Support|Fixed;
        };
        auto perch=[&](int i,int group){props[i].slot=group;props[i].flags|=Weight|Fixed;};
        auto lean=[&](int id,V dir){
            auto& a=props[id];
            a.joint=unit(dir*v(side,1,0));
            a.pivot=a.at+a.joint*a.support(a.joint)-Z*a.span.z;
            a.flags|=Joint|Fixed;
        };
        auto tether=[&](int id,int parent,V point){
            auto& b=props[id];b.parent=parent;b.pivot=point;b.flags|=Joint|Fixed;
        };
        auto dots=[&](P a,P b,P c){
            constexpr float x[]={-.23f,.17f,.06f,-.36f,.26f};
            constexpr float y[]={1.8f,2.14f,2.49f,2.9f,3.28f};
            for(int i=0;i<5;i++){
                auto part=i==1||i==4?b:i==3?c:a;
                if(second&&i==1)part=n<4?P::Coin:P::Capsule;
                make(part,x[i]+random.rnd(-.04f,.04f),y[i],0,Loose,random.rnd(-.57f,.57f));
            }
        };
        // A separate pull chain on the right always offers an accessible
        // way back out, even if the moving props have rolled into a corner.
        int stamp=make(P::Star,0,10.94f,.22f,Prize|Stowed|NoPush);
        bayState.prize=stamp;
        switch(n){
        case Kitchen:{
            dots(P::Cookie,P::Orange,P::Cake);
            // Chopping board on four independent legs. Its three contact
            // points are enough to choose the edge it will tip over.
            for(int i=0;i<4;i++){
                h[i]=make(P::Leg,(i&1)?.782f:-.782f,(i&2)?5.16f:4.48f);
                support(h[i],0);
            }
            h[4]=make(P::Top,0,4.82f,.69f);perch(h[4],0);
            h[5]=place(P::Jam,h[4],-.59f,-.09f,0,-.19f,1.27f);
            place(P::Bottle,h[4],.06f,.02f);
            place(P::Orange,h[4],-.18f,.16f);
            place(P::Mug,h[4],.34f,-.206f,0,.23f);
            place(P::Pan,h[4],.691f,.01f,0,-.22f);
            h[6]=make(P::Fridge,-2.47f,6.71f,0,Fixed|Switch,.62f);
            hidden(h[6],P::Cake,3);hidden(h[6],P::Milk,2);
            h[7]=make(P::Drawer,2.54f,6.94f,0,Fixed|Switch,-.41f);
            hidden(h[7],P::Coin,4);
            h[8]=make(P::Bell,-1.386f,4.422f,0,Fixed|Button|Switch);
            for(int i=0;i<7;i++){
                int id=make(P::Brick,-1.392f-.054f*i,4.78f+i*.311f,0,Fixed,.014f,1.04f);
                auto& tile=props[id];
                tile.span=tile.span.zyx;
                tile.at.z=tile.initial.z=tile.span.z;
                lean(id,Y);
            }
            int board=make(P::Desk,2.28f,4.36f,0,Fixed,-.33f);
            place(P::Kettle,board,.232f,.01f);place(P::Pot,board,-.15f,0);
            make(P::Tap,2.77f,7.46f,0,Fixed);
            make(P::Ruler,.9f,3.24f,0,Loose,.17f);
            bayState.goal=h[0];
            break;
        }
        case Grocer:{
            dots(P::Milk,P::Juice,P::Can);
            for(int i=0;i<4;i++){
                h[i]=make(P::Shelf,-.19f,4.34f+i*1.315f,0,Fixed);
                lean(h[i],Y);
                auto carton=[](int k){
                    constexpr P stock[]={P::Bottle,P::Box,P::Can,P::Juice,P::Cereal,P::Milk};
                    return stock[k%6];
                };
                for(int j=-2;j<=2;j++){
                    place(carton(3*i+j+4),h[i],j*.271f,.047f,0,.135f*j,.92f);
                    float first=(joinery::shelves[1]-.481f)*type(P::Shelf).size.z;
                    place(carton(3*i+j+3),h[i],j*.27f,-.044f,first,.084f*j,.9f);
                }
                // Short stock on the two lower boards. Each piece has a
                // parent, friction, and its own trajectory when a rack tips.
                for(int k=0;k<7;k++){
                    int level=k<4?2:3,slot=k<4?k:k-4;
                    float gap=(joinery::shelves[level]-.481f)*type(P::Shelf).size.z;
                    float x=(slot-(level==2?1.5f:1.f))*.29f;
                    auto what=k<4?carton((k+3*i)%6):slot==1?P::Can:P::Box;
                    place(what,h[i],x,-.106f+(k%2)*.077f,gap,.079f*(slot-1),.85f);
                }
            }
            for(int j=0;j<3;j++){
                int r=make(P::Crate,j==1?-2.72f:2.48f,4.12f+1.857f*j,0,Fixed|Switch,-.37f+j*.13f,1.21f);
                hidden(r,j==0?P::Coin:P::Orange,3);
                for(int k=0;k<3;k++)place(j==2?P::Pear:P::Peach,r,.204f*(k-1),.06f,0,.91f*k);
            }
            bayState.goal=h[0];
            break;
        }
        case Toys:{
            dots(P::Capsule,P::Die,P::Wheel);
            h[0]=make(P::Wire,-.23f,4.48f,0,Fixed|Breakaway);
            h[1]=make(P::Balloon,-.23f,4.48f,1.07f,Fixed|Flies);
            tether(h[1],h[0],props[h[0]].at-Z*.54f);
            h[2]=make(P::Engine,.36f,5.31f,0,Fixed|Rolling);
            h[3]=make(P::Wagon,.36f,4.48f,0,Fixed|Rolling);
            place(P::Capsule,h[3],0,0);
            for(int i=0;i<4;i++)for(int j=0;j<5-i;j++){
                int id=make(i==3?P::Die:P::Brick,(j-2+i*.5f)*.37f,7.55f,.19f*i,Fixed|Breakaway);
                if(i==0&&j==2)h[4]=id;
            }
            h[5]=make(P::Teddy,-2.45f,7.44f,0,Switch,-.48f,1.63f);hidden(h[5],P::Coin,2);
            // One car is on display. Another is nestled between the seat
            // springs with two coins. Both have their own tiny trunk.
            h[6]=make(P::Car,1.82f,4.28f,0,Rolling|Switch,.24f,1.42f);
            hidden(h[6],P::SwiftPin,1);
            h[7]=make(P::Sofa,2.585f,7.23f,0,Fixed|Switch,.27f);
            hidden(h[7],P::Coin,2);
            h[8]=make(P::Car,2.585f,7.23f,.18f,Rolling|Switch|Secret|Stowed|Cargo,.27f,.84f);
            props[h[8]].parent=h[7];
            hidden(h[8],P::SwiftPin,1);
            make(P::Flag,-.08f,7.55f,.79f,Fixed|Breakaway);
            for(int j=0;j<5;j++)make(P::Paper,-2.22f+j*.14f,5.41f+j*.234f,0,Loose,-.6f);
            bayState.goal=h[0];break;
        }
        case School:{
            dots(P::Book,P::Chalk,P::RubberBall);
            h[0]=make(P::RubberBall,0,4.41f,0,Rolling,.61f,1.39f);
            h[1]=make(P::Bell,0,8.21f,0,Fixed|Button|Switch,0,1.74f);
            h[2]=make(P::Hoop,.0f,8.81f,1.51f,Fixed);
            make(P::Strut,.0f,9.09f,0,Fixed);
            for(int j=0;j<3;j++)for(int k:{-1,1}){
                int a=make(P::Desk,k*2.26f,4.2f+j*1.72f,0,Fixed|Switch,k*.125f);
                place(j==1?P::Stack:P::Book,a,-.21f,-.021f,0,.154f*j);
                place(j==0?P::Chalk:P::Paper,a,.167f,.027f,0,-.31f);
                if(j==2&&k<0)hidden(a,P::Coin,3);
            }
            make(P::Case,-1.26f,5.61f,0,Loose,-.77f);
            make(P::RubberBall,.73f,5.36f,0,Rolling);
            make(P::Ruler,-1.13f,6.55f,0,Loose,1.23f);
            bayState.goal=h[0];break;
        }
        case Foundry:{
            dots(P::Can,P::Coil,P::Gear);
            h[0]=make(P::Belt,.0f,6.08f,0,Fixed);
            for(int j=0;j<3;j++){
                h[1+j]=place(P::Drum,h[0],j==2?-.12f:.12f,-1.14f+j*1.15f);
                props[h[1+j]].flags|=Rolling;
            }
            h[4]=make(P::Gate,0,8.86f,0,Fixed|Switch);
            lean(h[4],Y);
            h[5]=make(P::Wire,-1.43f,5.67f,0,Fixed|Hot);
            h[6]=make(P::Gear,-1.53f,6.12f,.36f,Fixed|Rotates,1.57f,1.4f);
            h[7]=make(P::Gear,-1.53f,6.94f,.34f,Fixed|Rotates,1.57f,.97f);
            h[8]=make(P::Locker,2.33f,8.12f,0,Fixed|Switch,-.57f);hidden(h[8],P::Coil,2);
            make(P::Beam,1.97f,4.02f,0,Loose,.181f);
            h[9]=make(P::Hook,1.78f,6.24f,.41f,Fixed|Rotates);
            bayState.goal=h[1];break;
        }
        case Works:{
            dots(P::Traffic,P::Brick,P::Plank);
            // Hang from the crossbar. The three consecutive solids meet
            // at their ends. A cable passing inside the stone would kick
            // the load downwards on the very first free step.
            constexpr float loadHeight=.865f;
            float hookBase=loadHeight+type(P::Stone).size.z;
            float ropeBase=hookBase+type(P::Hook).size.z;
            h[0]=make(P::Wire,0,5.23f,ropeBase,Fixed|Breakaway,0,(3.215f-ropeBase)/type(P::Wire).size.z);
            h[1]=make(P::Stone,0,5.23f,loadHeight,Fixed|Weight);
            // The steel cable hangs down to a removable pin on the winch.
            h[2]=make(P::Wire,-.57f,4.32f,0,Fixed|Breakaway);
            h[3]=make(P::Hook,0,5.23f,hookBase,Fixed);
            h[4]=make(P::Bridge,0,5.23f,.34f,Fixed|Weight);perch(h[4],2);
            for(int j=0;j<2;j++){
                h[5+j]=make(P::Stone,j?1.06f:-1.06f,5.27f,0,Fixed,0,.37f);
                support(h[5+j],2);
            }
            // Cargo belongs to the bridge, not the ground below it.
            for(int k:{-1,1})place(P::Traffic,h[4],k*1.017f,.108f,0,.083f*k,.71f);
            for(int i=0;i<2;i++){
                int post=make(P::Strut,i?-2.49f:2.49f,7.87f,0,Fixed);
                support(post,3+i);
            }
            for(int i:{-1,1}){
                int top=make(P::Plank,i*1.72f,7.87f,1.82f,Fixed);
                perch(top,i<0?4:3);place(P::Traffic,top,.23f,0);place(P::Drum,top,-.33f,0);
            }
            for(int j=0;j<3;j++){
                int a=make(P::Lamp,-2.68f,4.58f+j*1.47f,0,Fixed|Light);
                lean(a,Y);
            }
            make(P::Traffic,1.2f,4.26f);
            int post=make(P::Pillar,2.54f,5.26f,0,Fixed|Breakaway);
            lean(post,Y);
            place(P::Can,post,0,0,0,0,.71f);
            bayState.goal=h[2];break;
        }
        case Trains:{
            dots(P::Tie,P::Wheel,P::Signal);
            h[0]=make(P::Engine,1.45f,6.31f,0,Fixed|Rolling,pi*.5f,1.24f);
            for(int j=1;j<=4;j++){
                h[j]=make(P::Wagon,1.45f-j*1.14f,6.31f,0,Fixed|Rolling,pi*.5f,1.31f);
                props[h[j]].parent=h[j-1];
                place(j%2?P::Box:P::Drum,h[j],0,.02f,0,-.07f,.81f);
                make(P::Wire,2.02f-j*1.14f,6.31f,0,Fixed|Breakaway,0,.291f);
            }
            h[5]=make(P::Signal,2.73f,6.34f,0,Fixed|Switch);
            for(int i=0;i<3;i++){
                float x=-1.84f+1.82f*i;
                for(float s:{-.54f,.54f})make(P::Rail,x,6.31f+s,0,Fixed,pi*.5f,.914f);
            }
            bayState.goal=h[3];break;
        }
        case Farm:{
            dots(P::Beet,P::Corn,P::Pear);
            h[0]=make(P::Tank,-.27f,4.94f,0,Fixed|Switch);
            h[1]=make(P::Valve,-.27f,4.28f,.12f,Fixed|Switch);
            h[2]=make(P::Melon,.31f,6.41f,0,Rolling,0,1.47f);
            h[3]=make(P::Gate,.28f,8.84f,0,Fixed|Switch);lean(h[3],Y);
            make(P::Tractor,2.61f,6.61f,0,Loose,.14f);
            for(int k=0;k<2;k++)for(int j=0;j<5;j++){
                make(k?P::Beet:P::Corn,-3.21f+k*.667f,4.42f+j*.747f,-.07f,Fixed,.715f*j,1.14f);
            }
            int bale=make(P::Hay,-1.81f,7.7f,0,Switch,-.11f,1.37f);hidden(bale,P::Coin,3);
            int basket=make(P::Bushel,2.35f,4.44f);
            place(P::Peach,basket,-.109f,0);place(P::Pear,basket,.071f,0);
            bayState.goal=h[1];break;
        }
        case Drain:{
            dots(P::Float,P::Can,P::Wheel);
            h[0]=make(P::Valve,0,4.54f,.03f,Fixed|Switch);
            h[1]=make(P::Tube,0,5.37f,0,Fixed|Switch);
            h[2]=make(P::Lid,0,7.31f,.01f,Fixed|Switch,0,1.32f);
            h[3]=make(P::Car,2.34f,5.67f,0,Loose,.73f,2.26f);
            hidden(h[3],P::Capsule,2);
            for(int k=0;k<4;k++){
                make(P::Tube,-2.36f,4.44f+k*1.37f,.15f,Fixed);
                make(P::Lamp,2.83f,7.38f+k*.71f,0,Fixed|Light,0,.68f);
            }
            make(P::Drum,-.97f,6.48f,0,Loose);make(P::Wire,-1.32f,5.7f,0,Fixed|Hot);
            bayState.goal=h[0];break;
        }
        case Reef:{
            dots(P::Starfish,P::FloatGlass,P::Pearl);
            h[0]=make(P::Mast,-.32f,4.81f,0,Fixed|Support);
            lean(h[0],Y);
            h[1]=make(P::Treasure,-.166f,6.724f,0,Fixed|Switch);hidden(h[1],P::Coin,6);
            h[2]=make(P::Anchor,.56f,5.64f,0,Fixed|Support,.48f);
            h[3]=make(P::Shell,-1.44f,5.12f,0,Fixed|Switch,-.65f,1.42f);hidden(h[3],P::Pearl,3);
            for(int j=0;j<7;j++){
                float k=(j&1)?-1:1;
                make(j==1||j==4?P::Ancient:P::SeaFan,k*(2.17f+.07f*j),3.81f+j*.743f,0,Fixed,.193f*j,1.14f);
                make(j%2?P::Starfish:P::FloatGlass,k*1.51f,3.47f+j*.841f,.081f,Floaty,.45f*j);
            }
            make(P::Barrel,1.71f,7.74f,0,Floaty);
            bayState.goal=h[0];break;
        }
        }
        if(n==route.start&&route.rule==Rule::Practice){
            // Two clear lanes beside the guided line. Every body can
            // practice in any room without an out-of-season collectible.
            for(int i=0;i<order.need+1;i++){
                float x=(i%2?-1.f:1.f)*(.824f+.157f*(i/2));
                float y=1.592f+(i/2)*.789f;
                float k=type(order.food).size.y>.52f?.714f:1.f;
                int extra=make(order.food,x,y,0,Cargo,.089f*i,k);
                if(order.food==P::Wire||order.food==P::Leg)props[extra].flags|=Fixed|Breakaway;
            }
        }
        if(n==route.start&&route.rule==Rule::Relay&&
           (order.type==Special||order.type==TrickCount||order.type==Heavy)){
            for(int i=0;i<order.need+2;i++){
                float x=(i%2?1.f:-1.f)*(.84f+.12f*(i/2));
                float y=1.47f+.66f*(i/2);
                auto item=order.type==Heavy?P::Coil:i%2?P::Can:P::Coin;
                make(item,x,y,0,Cargo,.214f*i,item==P::Coil?.52f:1.f);
            }
        }
        if(route.cellar==n&&second){
            auto trunk=make(P::Crate,1.357f,.702f,0,Fixed|Secret|Switch,.239f,.91f);
            hidden(trunk,P::Pearl,3);hidden(trunk,P::Coin,1);
            place(P::Shell,trunk,0,0,.005f,.31f,.85f,Secret);
        }
        if(second){
            int corner=make(P::Locker,3.53f,9.97f,0,Fixed|Switch|Secret,-.84f,.78f);
            hidden(corner,P::Coin,3);hidden(corner,P::Pearl,1);
            bayState.tip=corner;
            make(P::Balloon,-2.61f,9.06f,.62f,Fixed|Flies,.22f);
        }
        bayState.end=int(props.size());
        for(int i=bayState.first;i<bayState.end;i++)props[i].stamp=i;
    }
}
}
